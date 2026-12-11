#include "d4_sim3d.h"
#include "d4_geom3d.hpp"

#include <array>
#include <atomic>
#include <condition_variable>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <new>
#include <thread>
#include <tuple>
#include <vector>

namespace g = d4::geom3d;
namespace {
std::atomic<uint64_t> allocations{0};
void *allocate(size_t n, size_t alignment = 0) {
    void *p = nullptr;
    if (alignment) {
        if (posix_memalign(&p, alignment, n ? n : 1)) throw std::bad_alloc();
    } else if (!(p = std::malloc(n ? n : 1))) throw std::bad_alloc();
    allocations.fetch_add(1, std::memory_order_relaxed);
    return p;
}
}
// Count real C++ allocations in this library (including pool workers and aligned new).
void *operator new(size_t n) { return allocate(n); }
void *operator new[](size_t n) { return allocate(n); }
void *operator new(size_t n, std::align_val_t a) { return allocate(n, size_t(a)); }
void *operator new[](size_t n, std::align_val_t a) { return allocate(n, size_t(a)); }
void operator delete(void *p) noexcept { std::free(p); }
void operator delete[](void *p) noexcept { std::free(p); }
void operator delete(void *p, size_t) noexcept { std::free(p); }
void operator delete[](void *p, size_t) noexcept { std::free(p); }
void operator delete(void *p, std::align_val_t) noexcept { std::free(p); }
void operator delete[](void *p, std::align_val_t) noexcept { std::free(p); }
void operator delete(void *p, size_t, std::align_val_t) noexcept { std::free(p); }
void operator delete[](void *p, size_t, std::align_val_t) noexcept { std::free(p); }

namespace {
constexpr uint64_t basis = 14695981039346656037ULL, prime = 1099511628211ULL;
uint64_t fnv(const uint8_t *p, size_t n, uint64_t h = basis) {
    while (n--) h = (h ^ *p++) * prime;
    return h;
}

// One field schema drives sizing, serialization and deserialization. Never copy ABI padding.
struct Sink {
    uint8_t *dst = nullptr;
    size_t n = 0;
    uint64_t h = basis;
    template<class T> void one(T x) {
        using Bits = std::conditional_t<sizeof(T)==8, uint64_t, uint32_t>;
        static_assert(sizeof(T)==sizeof(Bits));
        Bits b; std::memcpy(&b, &x, sizeof b);
        for (size_t i=0; i<sizeof b; ++i, b>>=8) {
            auto c = uint8_t(b);
            if (dst) dst[n] = c;
            ++n; h = (h ^ c) * prime;
        }
    }
    template<class... T> void operator()(T... xs) { (one(xs), ...); }
};
struct Source {
    const uint8_t *p;
    template<class T> void one(T &x) {
        using Bits = std::conditional_t<sizeof(T)==8, uint64_t, uint32_t>;
        Bits b = 0;
        for (size_t i=0; i<sizeof b; ++i) b |= Bits(*p++) << (8*i);
        std::memcpy(&x, &b, sizeof b);
    }
    template<class... T> void operator()(T&... xs) { (one(xs), ...); }
};
void calibration_fields(Sink &w, const D4Sim3DCalibration &c) {
    w(c.mode,c.observer_id,c.pose_convention,c.fov_convention,c.width,c.frame_height,c.title_bar_pixels,
      c.fov_radians,c.zoom[0],c.zoom[1],c.zoom[2],c.map_scale,c.minimap_span_px,c.odom_noise_px,
      c.tp_min_world,c.tp_max_world,c.tp_snap_world,c.walk_speed,c.player_radius,c.player_height,
      c.interact_distance,c.prompt_distance,c.wall_height,c.max_slope_radians,c.max_step_up,c.max_step_down,
      c.max_tp_height_delta,c.tp_allows_wall_jump,c.tp_max_charges,c.delay_min_ns,c.delay_max_ns,c.tp_cast_ns,
      c.tp_recovery_ns,c.tp_cooldown_ns,c.tp_burst_ns,c.tp_lock_ns,c.attack_lock_ns,c.max_substep_ns);
}
bool bounded(double x, double lo, double hi) { return x >= lo && x <= hi; }
bool valid_cal(const D4Sim3DCalibration &c) {
    g::Viewport v;
    for (auto z : c.zoom) if (!bounded(z,0.01,100)) return false;
    for (auto x : {c.map_scale,c.minimap_span_px,c.walk_speed,c.player_radius,c.player_height,
                   c.interact_distance,c.prompt_distance,c.wall_height})
        if (!bounded(x,1e-5,1e5)) return false;
    for (auto x : {c.odom_noise_px,c.tp_min_world,c.tp_max_world,c.tp_snap_world,c.max_step_up,
                   c.max_step_down,c.max_tp_height_delta})
        if (!bounded(x,0,1e6)) return false;
    return c.abi_version==1 && c.struct_size==sizeof c && c.mode<=1 && c.observer_id<3 &&
           c.pose_convention<=1 && c.fov_convention<=2 && c.tp_allows_wall_jump<=1 &&
           g::Viewport::make(c.width,c.frame_height,c.title_bar_pixels,v) &&
           bounded(v.aspect(),0.001,1000) && bounded(c.fov_radians,0.001,3.14) &&
           bounded(c.max_slope_radians,0.0001,g::kPi/2) && c.tp_max_world>=c.tp_min_world+0.1 &&
           c.tp_max_charges>0 && c.tp_max_charges<=64 && c.delay_min_ns<=c.delay_max_ns &&
           c.delay_max_ns<=UINT32_MAX && c.max_substep_ns>=1000;
}
g::Vec2 v2(const double *p) { return {p[0],p[1]}; }
g::Vec3 v3(const double *p) { return {p[0],p[1],p[2]}; }
uint64_t mix(uint64_t x) {
    x = (x ^ (x>>30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x>>27)) * 0x94d049bb133111ebULL;
    return x ^ (x>>31);
}
uint32_t pcg(uint64_t &s, uint64_t inc) {
    const auto old=s;
    s = old*6364136223846793005ULL + inc;
    uint32_t x=uint32_t(((old>>18)^old)>>27), r=uint32_t(old>>59);
    return (x>>r) | (x<<((-r)&31));
}
}

struct D4Sim3DScene {
    g::HeightfieldView terrain{};
    g::OverhangView overhang{};
    std::vector<uint8_t> mask;
    std::vector<uint32_t> indices;
    std::vector<g::SparseColumn> columns;
    std::vector<g::VerticalInterval> intervals;
    std::array<g::Actor,64> actors{};
    std::array<uint32_t,64> role{};
    uint32_t count=0, goals=0, surface=0;
    g::Vec2 spawn{}, goal[2]{};
    uint64_t hash=0;

    bool init(const D4Sim3DSceneDesc &d) {
        if (d.abi_version!=1 || d.struct_size!=sizeof d || !d.cols || !d.rows ||
            d.cols>1000000 || d.rows>1000000 || d.cell_count!=uint64_t(d.cols)*d.rows ||
            d.cell_count>UINT32_MAX || d.vertex_count!=uint64_t(d.cols+1)*(d.rows+1) ||
            !d.walkable || bool(d.heights)==bool(d.heights_f32) || !bounded(d.cell_size,1e-3,1e5) ||
            d.actor_count>64 || (d.actor_count && !d.actors) || (d.span_count && !d.spans) ||
            d.goal_mask>3) return false;
        terrain.cols=int32_t(d.cols); terrain.rows=int32_t(d.rows); terrain.origin=v2(d.origin);
        terrain.cell_size=d.cell_size; terrain.walkable=d.walkable; terrain.cell_flags=d.cell_flags;
        terrain.vertex_heights=d.heights; terrain.vertex_heights_f32=d.heights_f32;
        spawn=v2(d.spawn); goal[0]=v2(d.exit_xy); goal[1]=v2(d.entrance_xy);
        goals=d.goal_mask; surface=d.spawn_surface_id; count=d.actor_count;
        if (!bounded(terrain.origin.x,-1e9,1e9) || !bounded(terrain.origin.y,-1e9,1e9) ||
            !bounded(terrain.max_x(),-1e9,1e9) || !bounded(terrain.max_y(),-1e9,1e9)) return false;
        if (!terrain.is_walkable_world(spawn) || !goal[0].is_finite() || !goal[1].is_finite()) return false;
        Sink w;
        w(d.cols,d.rows,d.origin[0],d.origin[1],d.cell_size,spawn.x,spawn.y,goals,
          goal[0].x,goal[0].y,goal[1].x,goal[1].y,surface,uint32_t(!!d.cell_flags));
        w.h=fnv(d.walkable,d.cell_count,w.h);
        if (d.cell_flags) w.h=fnv(d.cell_flags,d.cell_count,w.h);
        for (size_t i=0;i<d.vertex_count;++i) {
            double z=d.heights ? d.heights[i] : double(d.heights_f32[i]);
            if (!bounded(z,-1e9,1e9)) return false;
            w(z);
        }
        w(count);
        for (uint32_t i=0;i<count;++i) {
            const auto &a=d.actors[i]; g::AABB box;
            if (a.kind>D4_RED_PORTAL || a.role>D4_ROLE_ENTRANCE || a.opened>1 || a.id<0 ||
                !g::AABB::make(v3(a.lo),v3(a.hi),box)) return false;
            for (uint32_t j=0;j<i;++j) if (actors[j].id==a.id) return false;
            actors[i]=g::Actor::make(a.id,g::ActorKind(a.kind),box,bool(a.opened));
            role[i]=a.role;
            w(a.id,a.kind,a.role,a.opened,a.lo[0],a.lo[1],a.lo[2],a.hi[0],a.hi[1],a.hi[2]);
        }
        w(d.span_count);
        if (d.span_count) {
            mask.resize(d.cell_count); indices.resize(d.cell_count,UINT32_MAX);
            for (uint32_t i=0;i<d.span_count;++i) {
                const auto &s=d.spans[i];
                if (s.cell>=d.cell_count || (i && s.cell<d.spans[i-1].cell) || s.flags>7 ||
                    !std::isfinite(s.z_min) || !std::isfinite(s.z_max) || s.z_min>s.z_max) return false;
                if (!mask[s.cell]) {
                    indices[s.cell]=uint32_t(columns.size()); mask[s.cell]=1;
                    columns.push_back({i,0,0});
                }
                if (columns.back().interval_count==UINT16_MAX) return false;
                ++columns.back().interval_count;
                intervals.push_back({s.z_min,s.z_max,s.flags,s.surface_id});
                w(s.cell,s.surface_id,s.flags,s.z_min,s.z_max);
            }
            overhang={mask.data(),columns.data(),intervals.data(),indices.data(),
                      uint32_t(columns.size()),d.span_count};
            terrain.overhang_view=&overhang;
        }
        hash=w.h; return true;
    }
};

namespace {
struct Command {
    uint64_t due=0;
    uint32_t kind=0, observer=0;
    double u=0,v=0;
};
struct State {
    D4Sim3DTruthState t{};
    D4Sim3DStepReport r{};
    Command queue[D4_SIM3D_MAX_DELAY]{};
    double cast_u=0, cast_v=0, odom_x=0, odom_y=0;
};
void clear_report(D4Sim3DStepReport &r) {
    r={}; r.click_outcome=r.tp_outcome=D4_NOT_EXECUTED;
    r.click_actor_id=r.activated_actor_id=r.opened_actor_id=-1;
}
template<class IO,class S> void state_fields(IO &io,S &s) {
    auto &t=s.t; auto &r=s.r;
    io(t.time_ns,t.tick,t.player_xyz[0],t.player_xyz[1],t.player_xyz[2],t.walk_target[0],t.walk_target[1],
       t.velocity[0],t.velocity[1],t.active_surface_id,t.has_walk_target,t.observer_id,t.exec_state,
       t.map_open,t.tp_charges,t.tp_cooldown_ns,t.tp_burst_rem_ns,t.tp_lock_rem_ns,t.exec_rem_ns,
       t.opened_mask,t.activated_mask,t.doors_opened_total,t.exit_activated,t.entrance_activated,
       t.pending_count,t.latency_rng,t.sensor_rng,s.cast_u,s.cast_v,s.odom_x,s.odom_y);
    for (auto &q:s.queue) io(q.due,q.kind,q.observer,q.u,q.v);
    io(r.click_outcome,r.tp_outcome,r.collided,r.executed_actions,r.click_actor_id,r.activated_actor_id,r.opened_actor_id);
    // Remaining report fields are derived from truth (including the hash).
}
}
struct alignas(64) D4Sim3DEnv {
    const D4Sim3DScene *scene;
    D4Sim3DCalibration c;
    uint64_t config_hash;
    g::Viewport vp;
    std::array<g::Actor,64> actors{};
    g::GeometrySim sim{};
    State s{};

    D4Sim3DEnv(const D4Sim3DScene *sc,const D4Sim3DCalibration &cal):
        scene(sc), c(cal), vp{c.width,c.frame_height,c.title_bar_pixels} {
        Sink w; calibration_fields(w,c); config_hash=w.h;
    }
    void sync_geometry() {
        auto &t=s.t;
        t.player_xyz[0]=sim.player.x; t.player_xyz[1]=sim.player.y; t.player_xyz[2]=sim.player.z;
        t.walk_target[0]=sim.walk_target.x; t.walk_target[1]=sim.walk_target.y;
        t.active_surface_id=sim.active_surface_id; t.has_walk_target=sim.has_walk_target;
    }
    bool multilayer(g::Vec2 xy) const {
        const auto &h=scene->terrain;
        return h.is_overhang_cell(int32_t(std::floor((xy.x-h.origin.x)/h.cell_size)),
                                  int32_t(std::floor((xy.y-h.origin.y)/h.cell_size)));
    }
    bool reset(uint64_t seed,g::Vec2 xy,uint32_t surface) {
        if (!scene->terrain.is_walkable_world(xy)) return false;
        g::SimRules rules;
        rules.walk_speed_world_per_sec=c.walk_speed; rules.player_radius=c.player_radius;
        rules.player_height=c.player_height; rules.terrain_wall_height=c.wall_height;
        rules.prompt_distance=c.prompt_distance; rules.interact_distance=c.interact_distance;
        rules.teleport_min_world=c.tp_min_world; rules.teleport_max_world=c.tp_max_world;
        rules.teleport_snap_world=c.tp_snap_world; rules.teleport_allows_wall_jump=c.tp_allows_wall_jump;
        rules.max_slope_radians=c.max_slope_radians; rules.max_step_up=c.max_step_up;
        rules.max_step_down=c.max_step_down; rules.max_tp_height_delta=c.max_tp_height_delta;
        // Validate candidate before changing live state.
        g::GeometrySim candidate;
        auto initial=scene->actors;
        candidate.init(scene->terrain,initial.data(),scene->count,rules,xy,g::PhysicsMode(c.mode),surface);
        if (!candidate.is_cylinder_standable(xy) ||
            (surface && (!multilayer(xy) || candidate.active_surface_id!=surface))) return false;
        for (uint32_t o=0;o<3;++o) {
            g::Camera cam;
            if (!cam.build(candidate.player,camera_params(o))) return false;
        }
        actors=initial; sim=candidate; sim.actors=actors.data(); s=State{}; clear_report(s.r);
        auto &t=s.t;
        t.tp_charges=c.tp_max_charges; t.observer_id=c.observer_id;
        t.latency_rng=mix(seed+1); t.sensor_rng=mix(seed+2);
        for (uint32_t i=0;i<scene->count;++i) if (actors[i].opened) t.opened_mask|=1ULL<<i;
        sync_geometry(); return true;
    }
    g::CameraParams camera_params(uint32_t o) const {
        return g::CameraParams::make_default(g::Observer(o),vp.aspect(),g::FovConvention(c.fov_convention),
            16.0/9.0,g::PoseConvention(c.pose_convention),c.fov_radians,c.zoom[o]);
    }
    g::Camera camera() const {
        g::Camera cam;
        cam.build(sim.player,camera_params(s.t.observer_id));
        return cam;
    }
    bool ready() const {
        const auto &t=s.t;
        return t.tp_charges && t.exec_state<=D4_WALK && !t.tp_burst_rem_ns && !t.tp_lock_rem_ns;
    }
    // Reject before any mutation, including delay sampling. dt is bounded to 60s per call.
    int validate(const D4Sim3DAction &a) const {
        if (a.kind>D4_SET_OBSERVER || a.dt_ns>60000000000ULL ||
            UINT64_MAX-s.t.time_ns<std::max(a.dt_ns,c.delay_max_ns) || s.t.tick==UINT64_MAX ||
            a.reserved || a.flags>uint32_t(a.kind==D4_MOVE_VELOCITY_XY) ||
            !bounded(a.u,-1e9,1e9) || !bounded(a.v,-1e9,1e9) ||
            (a.kind==D4_SET_OBSERVER && a.observer_id>2)) return D4_INVALID;
        if (a.kind && s.t.pending_count==D4_SIM3D_MAX_DELAY) return D4_QUEUE_FULL;
        return D4_OK;
    }
    void submit(const D4Sim3DAction &a) {
        if (!a.kind) return;
        auto &t=s.t;
        uint64_t delay=c.delay_min_ns;
        if (delay<c.delay_max_ns) delay+= (uint64_t(pcg(t.latency_rng,55))*(c.delay_max_ns-delay+1))>>32;
        Command q{t.time_ns+delay,a.kind,a.observer_id,a.u,a.v};
        if (q.kind==D4_LEFT_CLICK_FRAME || q.kind==D4_RIGHT_CLICK_TP_FRAME) {
            g::Vec2 uv;
            vp.frame_to_content({q.u,q.v},uv); q.u=uv.x; q.v=uv.y; ++q.kind;
        } else if (q.kind==D4_MOVE_VELOCITY_XY && a.flags) {
            auto vel=(g::kEastWorld2D*q.u+g::kSouthWorld2D*q.v)*
                     (c.walk_speed/std::max(1.,std::hypot(q.u,q.v)));
            q.u=vel.x; q.v=vel.y;
        }
        if (t.pending_count) q.due=std::max(q.due,s.queue[t.pending_count-1].due);
        s.queue[t.pending_count++]=q;
    }
    void stop() {
        sim.has_walk_target=false; s.t.velocity[0]=s.t.velocity[1]=0;
    }
    void click_result(const g::ClickOutcome &res) {
        auto &t=s.t; auto &r=s.r;
        r.click_outcome=uint32_t(res.kind); r.click_actor_id=res.actor_id;
        for (uint32_t i=0;i<scene->count;++i) if (actors[i].id==res.actor_id) {
            if (r.click_outcome==D4_OPENED) {
                t.opened_mask |= 1ULL<<i; r.opened_actor_id=res.actor_id;
                if (actors[i].kind==g::ActorKind::ClosedDoor) ++t.doors_opened_total;
                if (actors[i].kind==g::ActorKind::BreakableObstacle) {
                    t.exec_state=D4_ATTACK_LOCK; t.exec_rem_ns=c.attack_lock_ns;
                }
            } else if (r.click_outcome==D4_ACTIVATED) {
                r.activated_actor_id=res.actor_id; t.activated_mask |= 1ULL<<i;
                if (scene->role[i]==D4_ROLE_EXIT) t.exit_activated=1;
                if (scene->role[i]==D4_ROLE_ENTRANCE) t.entrance_activated=1;
            }
            break;
        }
    }
    void execute(const Command &q) {
        auto &t=s.t; ++s.r.executed_actions;
        if (q.kind==D4_SET_OBSERVER) { t.observer_id=q.observer; return; }
        if (q.kind==D4_TOGGLE_MAP) { t.map_open^=1; return; }
        if (q.kind==D4_RIGHT_CLICK_TP_CONTENT) {
            if (!ready()) { s.r.tp_outcome=D4_TP_NOT_READY; return; }
            // Charge spent on acceptance, even on failed landing; recharge serially.
            stop(); s.cast_u=q.u; s.cast_v=q.v;
            t.exec_state=D4_TP_CAST; t.exec_rem_ns=c.tp_cast_ns;
            if (t.tp_charges--==c.tp_max_charges) t.tp_cooldown_ns=c.tp_cooldown_ns;
            t.tp_lock_rem_ns=c.tp_lock_ns; t.tp_burst_rem_ns=c.tp_burst_ns; return;
        }
        if (t.exec_state>D4_WALK) return;
        if (q.kind==D4_MOVE_VELOCITY_XY) {
            sim.has_walk_target=false; t.velocity[0]=q.u; t.velocity[1]=q.v;
        } else if (q.kind==D4_LEFT_CLICK_CONTENT) {
            t.velocity[0]=t.velocity[1]=0; click_result(sim.click(q.u,q.v,camera()));
        } else if (q.kind==D4_INTERACT_F) {
            g::ClickOutcome res{};
            if (sim.interact_nearest(res)) stop();
            click_result(res);
        }
    }
    void settle() {
        auto &t=s.t;
        if (!t.exec_rem_ns && t.exec_state==D4_TP_CAST) {
            s.r.tp_outcome=uint32_t(sim.teleport(s.cast_u,s.cast_v,camera()).kind);
            t.exec_state=D4_TP_RECOVERY; t.exec_rem_ns=c.tp_recovery_ns;
        }
        if (!t.exec_rem_ns && (t.exec_state==D4_TP_RECOVERY || t.exec_state==D4_ATTACK_LOCK))
            t.exec_state=D4_IDLE;
        if (t.tp_charges<c.tp_max_charges && !t.tp_cooldown_ns) {
            if (!c.tp_cooldown_ns) t.tp_charges=c.tp_max_charges;
            else if (++t.tp_charges<c.tp_max_charges) t.tp_cooldown_ns=c.tp_cooldown_ns;
        }
        if (t.exec_state<=D4_WALK)
            t.exec_state=(sim.has_walk_target || t.velocity[0] || t.velocity[1]) ? D4_WALK : D4_IDLE;
    }
    void walk(uint64_t ns) {
        auto vel=v2(s.t.velocity); const bool direct=vel.x || vel.y;
        const auto start=sim.player.xy();
        const double dt=double(ns)*1e-9;
        const auto delta=direct ? vel : sim.walk_target-start;
        const double n=delta.length();
        const double len=direct ? dt*std::min(n,c.walk_speed) : std::min(n,c.walk_speed*dt);
        double expected=len;
        if (c.mode && n>1e-12) {
            const auto grad=sim.terrain.triangle_gradient(start.x,start.y);
            const double slope=grad.dot(delta/n);
            expected/=std::sqrt(1+slope*slope);
        }
        const bool layers=c.mode && sim.terrain.overhang_view;
        const auto old=sim.player;
        const auto sid=sim.active_surface_id;
        const bool had_target=sim.has_walk_target;
        sim.step_walk(dt,direct,vel);
        // Step B resolves support inside sparse columns. At the seam back to the
        // single-valued heightfield, do not silently drop from an upper deck.
        if (layers && multilayer(start) && !multilayer(sim.player.xy())) {
            const double dz=sim.player.z-old.z;
            if (dz>c.max_step_up+1e-9 || dz < -c.max_step_down-1e-9) {
                g::exp014_record(6,-1,-1,-1,sim.player.x,sim.player.y,sim.player.z,0,0,0);
                sim.player=old; sim.active_surface_id=sid; sim.has_walk_target=had_target;
                s.r.collided=1;
            } else sim.active_surface_id=0;
        }
        // Compare to the unobstructed movement including slope attenuation, not raw speed.
        if (expected>1e-7 && (direct || n>1e-4) &&
            (sim.player.xy()-start-delta*(expected/n)).length()>1e-8) s.r.collided=1;
    }
    void step(const D4Sim3DAction &a) {
        auto &t=s.t;
        const auto start=sim.player.xy(); const auto end=t.time_ns+a.dt_ns;
        clear_report(s.r); submit(a);
        for (;;) {
            settle();
            while (t.pending_count && s.queue[0].due==t.time_ns) {
                auto q=s.queue[0];
                for (uint32_t i=1;i<t.pending_count;++i) s.queue[i-1]=s.queue[i];
                s.queue[--t.pending_count]={}; execute(q); settle();
            }
            if (t.time_ns==end) break;
            auto ns=end-t.time_ns;
            if (t.exec_state==D4_WALK) {
                ns=std::min(ns,c.max_substep_ns);
                if (c.mode && sim.terrain.overhang_view) {
                    // Resolve support at least four times per cell along the path.
                    const double limit=2.5e8*sim.terrain.cell_size/sim.rules.walk_speed_world_per_sec;
                    if (limit<double(ns)) ns=std::max(uint64_t(1),uint64_t(limit));
                }
            }
            if (t.pending_count) ns=std::min(ns,s.queue[0].due-t.time_ns);
            for (auto timer : {t.exec_rem_ns,t.tp_cooldown_ns}) if (timer) ns=std::min(ns,timer);
            if (t.exec_state==D4_WALK) walk(ns);
            for (auto p : {&t.exec_rem_ns,&t.tp_cooldown_ns,&t.tp_lock_rem_ns,&t.tp_burst_rem_ns})
                *p-=std::min(*p,ns);
            t.time_ns+=ns;
        }
        auto d=sim.player.xy()-start;
        s.odom_x=d.dot(g::kEastWorld2D)*c.map_scale; s.odom_y=d.dot(g::kSouthWorld2D)*c.map_scale;
        if (c.odom_noise_px) {
            const double u=(pcg(t.sensor_rng,77)+0.5)*0x1p-32, v=(pcg(t.sensor_rng,77)+0.5)*0x1p-32;
            const double radius=std::sqrt(-2*std::log(u))*c.odom_noise_px;
            s.odom_x+=radius*std::cos(2*g::kPi*v); s.odom_y+=radius*std::sin(2*g::kPi*v);
        }
        ++t.tick; sync_geometry();
    }
};

namespace {
constexpr uint32_t magic=0x33533444, schema=1, all_sensors=63;
void encode(const D4Sim3DEnv &e,Sink &w) {
    w(magic,schema,D4_SIM3D_ABI_VERSION,e.scene->hash,e.config_hash);
    state_fields(w,e.s);
}
bool valid_state(const D4Sim3DEnv &e,const State &s) {
    const auto &t=s.t;
    if (t.pending_count>D4_SIM3D_MAX_DELAY || t.observer_id>2 || t.exec_state>D4_ATTACK_LOCK ||
        t.has_walk_target>1 || t.map_open>1 || t.exit_activated>1 || t.entrance_activated>1 ||
        t.tp_charges>e.c.tp_max_charges || !v3(t.player_xyz).is_finite() ||
        !bounded(t.player_xyz[0],e.sim.terrain.origin.x,e.sim.terrain.max_x()) ||
        !bounded(t.player_xyz[1],e.sim.terrain.origin.y,e.sim.terrain.max_y()) || !v2(t.velocity).is_finite() ||
        !v2(t.walk_target).is_finite() || !std::isfinite(s.odom_x) || !std::isfinite(s.odom_y) ||
        !std::isfinite(s.cast_u) || !std::isfinite(s.cast_v)) return false;
    uint64_t last=t.time_ns;
    for (uint32_t i=0;i<t.pending_count;++i) {
        const auto &q=s.queue[i];
        if (q.due<last || !q.kind || q.kind>D4_SET_OBSERVER || !std::isfinite(q.u) ||
            !std::isfinite(q.v) || (q.kind==D4_SET_OBSERVER && q.observer>2)) return false;
        last=q.due;
    }
    return true;
}
void observe(const D4Sim3DEnv &e,uint32_t m,D4Sim3DObservation &o) {
    std::memset(&o,0,sizeof o); o.abi_version=1; o.valid_mask=m;
    const auto &t=e.s.t;
    if (m&D4_SENSOR_HUD) {
        o.time_ns=t.time_ns; o.tick=t.tick; o.tp_ready=e.ready(); o.tp_charges=t.tp_charges;
        o.tp_cooldown_s=t.tp_cooldown_ns*1e-9; o.map_open=t.map_open; o.observer_id=t.observer_id;
        o.exec_state=t.exec_state;
    }
    if (m&D4_SENSOR_ODOM_MAP) { o.odom_dx_map=e.s.odom_x; o.odom_dy_map=e.s.odom_y; }
    if (m&D4_SENSOR_MINIMAP_GOAL) {
        for (unsigned i=0;i<2;++i) if (e.scene->goals & (1u<<i)) {
            auto d=(e.scene->goal[i]-e.sim.player.xy())*(2*e.c.map_scale/e.c.minimap_span_px);
            if (d.length_squared()>1.) continue;
            auto *p=i ? o.entrance_offset : o.exit_offset;
            (i ? o.entrance_valid : o.exit_valid)=1;
            p[0]=d.dot(g::kEastWorld2D); p[1]=d.dot(g::kSouthWorld2D);
        }
    }
    if (m&D4_SENSOR_DETECTIONS) {
        g::Detection det[D4_SIM3D_MAX_DET];
        o.detection_count=e.sim.detect_visible_objects(e.camera(),&e.vp,det,D4_SIM3D_MAX_DET);
        for (unsigned i=0;i<o.detection_count;++i) {
            const auto &r=det[i].rect;
            auto &b=o.detections[i];
            b.frame_rect[0]=r.min_u; b.frame_rect[1]=r.min_v; b.frame_rect[2]=r.max_u; b.frame_rect[3]=r.max_v;
            b.kind=uint32_t(det[i].kind);
        }
        if (e.c.mode==D4_SIM3D_MODE_CASC_3D)
            std::sort(o.detections,o.detections+o.detection_count,[](const auto &a,const auto &b) {
                auto key=[](const auto &v) { return std::tie(v.kind,v.frame_rect[0],v.frame_rect[1],
                                                                     v.frame_rect[2],v.frame_rect[3]); };
                return key(a)<key(b);
            });
    }
    if (m&D4_SENSOR_FLOOR_MASK_BYTES)
        e.sim.render_raw_floor_mask_bytes(84,e.c.minimap_span_px,e.c.map_scale,o.floor_mask_bytes);
    if (m&D4_SENSOR_FLOOR_MASK_BITS)
        e.sim.render_raw_floor_mask_bits(84,e.c.minimap_span_px,e.c.map_scale,o.floor_mask_bits);
}
}

struct D4Sim3DPool {
    std::vector<D4Sim3DEnv*> envs;
    std::vector<int32_t> status;
    std::vector<std::thread> workers;
    std::mutex mu;
    std::condition_variable start, finished;
    uint64_t generation=0;
    uint32_t threads, remaining=0;
    bool stopping=false;
    const D4Sim3DAction *actions=nullptr;
    D4Sim3DObservation *obs=nullptr;
    D4Sim3DStepReport *reports=nullptr;
    uint32_t mask=0;

    D4Sim3DPool(uint32_t n,uint32_t nt):envs(n,nullptr),status(n,D4_INVALID),threads(nt) {}
    void run(uint32_t rank) {
        size_t lo=envs.size()*rank/threads, hi=envs.size()*(rank+1)/threads;
        for (size_t i=lo;i<hi;++i) {
            auto &e=*envs[i]; e.step(actions[i]);
            if (obs) observe(e,mask,obs[i]);
            if (reports) d4_sim3d_env_get_last_report(&e,&reports[i]);
        }
    }
    void launch() {
        for (uint32_t rank=1;rank<threads;++rank) workers.emplace_back([this,rank] {
            uint64_t seen=0;
            std::unique_lock<std::mutex> lk(mu);
            for (;;) {
                start.wait(lk,[&]{ return stopping || generation!=seen; });
                if (stopping) return;
                seen=generation; lk.unlock(); run(rank); lk.lock();
                if (--remaining==0) finished.notify_one();
            }
        });
    }
    void batch() {
        if (threads==1) { run(0); return; }
        {
            std::lock_guard<std::mutex> lk(mu);
            remaining=threads-1; ++generation;
        }
        start.notify_all(); run(0);
        std::unique_lock<std::mutex> lk(mu);
        finished.wait(lk,[&]{ return !remaining; });
    }
    ~D4Sim3DPool() {
        { std::lock_guard<std::mutex> lk(mu); stopping=true; }
        start.notify_all();
        for (auto &w:workers) w.join();
    }
};

extern "C" {
uint32_t d4_sim3d_abi_version() { return D4_SIM3D_ABI_VERSION; }
size_t d4_sim3d_sizeof(uint32_t i) {
    constexpr size_t sizes[]={sizeof(D4Sim3DAction),sizeof(D4Sim3DCalibration),sizeof(D4Sim3DSceneDesc),
        sizeof(D4Sim3DActor),sizeof(D4Sim3DSpan),sizeof(D4Sim3DObservation),sizeof(D4Sim3DTruthState),
        sizeof(D4Sim3DStepReport)};
    return i<8 ? sizes[i] : 0;
}
void d4_sim3d_calibration_real_v1(D4Sim3DCalibration *out) {
    if (!out) return;
    // Camera/map measurements; timing and collision defaults are configurable model parameters.
    *out={1,sizeof(*out),D4_SIM3D_MODE_CASC_3D,0,0,0,1280,754,27,g::kFovRadians,
          {g::kObserverScale[0],g::kObserverScale[1],g::kObserverScale[2]},2.388,135,0,
          2.24/2.388,6.5,0.5,3.5,0.45,1.8,2.4,3,4,g::kPi/4,1,2,6,0,2,
          0,0,80000000,120000000,2500000000,150000000,120000000,100000000,50000000};
}
D4Sim3DScene *d4_sim3d_scene_create(const D4Sim3DSceneDesc *d) {
    if (!d) return nullptr;
    try {
        auto sc=std::make_unique<D4Sim3DScene>();
        return sc->init(*d) ? sc.release() : nullptr;
    } catch (...) { return nullptr; }
}
void d4_sim3d_scene_destroy(D4Sim3DScene *s) { delete s; }
D4Sim3DEnv *d4_sim3d_env_create(const D4Sim3DScene *s,const D4Sim3DCalibration *c,uint64_t seed) {
    if (!s || !c || !valid_cal(*c)) return nullptr;
    try {
        auto e=std::make_unique<D4Sim3DEnv>(s,*c);
        return e->reset(seed,s->spawn,s->surface) ? e.release() : nullptr;
    } catch (...) { return nullptr; }
}
void d4_sim3d_env_destroy(D4Sim3DEnv *e) { delete e; }
int d4_sim3d_env_reset(D4Sim3DEnv *e,uint64_t seed,const double *xy,uint32_t sid) {
    return e && e->reset(seed,xy ? v2(xy) : e->scene->spawn,xy ? sid : e->scene->surface) ? D4_OK : D4_INVALID;
}
int d4_sim3d_env_step(D4Sim3DEnv *e,const D4Sim3DAction *a) {
    if (!e || !a) return D4_INVALID;
    g::exp014_contact={}; int rc=e->validate(*a); if (!rc) e->step(*a); return rc;
}
int d4_sim3d_env_observe(const D4Sim3DEnv *e,uint32_t mask,D4Sim3DObservation *out) {
    if (!e || !out || (mask & ~all_sensors)) return D4_INVALID;
    observe(*e,mask,*out); return D4_OK;
}
int d4_sim3d_env_get_truth(const D4Sim3DEnv *e,D4Sim3DTruthState *out) {
    if (!e || !out) return D4_INVALID;
    *out=e->s.t; return D4_OK;
}
int d4_sim3d_env_get_last_report(const D4Sim3DEnv *e,D4Sim3DStepReport *out) {
    if (!e || !out) return D4_INVALID;
    *out=e->s.r;
    const auto &t=e->s.t;
    out->doors_opened_total=t.doors_opened_total;
    out->exit_activated=t.exit_activated; out->entrance_activated=t.entrance_activated;
    std::copy_n(t.player_xyz,3,out->player_xyz);
    out->state_hash_fnv64=d4_sim3d_env_state_hash(e); return D4_OK;
}
uint64_t d4_sim3d_env_state_hash(const D4Sim3DEnv *e) {
    if (!e) return 0;
    Sink w; encode(*e,w); return w.h;
}
size_t d4_sim3d_env_snapshot_size() {
    static const size_t n=[] {
        Sink w; State s{}; state_fields(w,s);
        return w.n+3*4+2*8+8; // header and trailing FNV-1a checksum
    }();
    return n;
}
int d4_sim3d_env_snapshot_save(const D4Sim3DEnv *e,void *buf,size_t len) {
    if (!e || !buf || len!=d4_sim3d_env_snapshot_size()) return D4_INVALID;
    Sink w{static_cast<uint8_t*>(buf)}; encode(*e,w); w(w.h); return D4_OK;
}
int d4_sim3d_env_snapshot_restore(D4Sim3DEnv *e,const void *buf,size_t len) {
    if (!e || !buf || len!=d4_sim3d_env_snapshot_size()) return D4_BAD_SNAPSHOT;
    auto p=static_cast<const uint8_t*>(buf);
    Source rd{p}; uint32_t m,ver,abi; uint64_t scene,config,checksum;
    rd(m,ver,abi,scene,config);
    if (m!=magic || ver!=schema || abi!=1 || scene!=e->scene->hash || config!=e->config_hash)
        return D4_BAD_SNAPSHOT;
    State next{}; state_fields(rd,next); rd(checksum);
    if (fnv(p,len-8)!=checksum || !valid_state(*e,next)) return D4_BAD_SNAPSHOT;
    e->s=next; const auto &t=next.t;
    e->sim.player=v3(t.player_xyz); e->sim.walk_target=v2(t.walk_target);
    e->sim.has_walk_target=t.has_walk_target; e->sim.active_surface_id=t.active_surface_id;
    for (uint32_t i=0;i<e->scene->count;++i) e->actors[i].opened=(t.opened_mask>>i)&1;
    return D4_OK;
}
D4Sim3DPool *d4_sim3d_pool_create(uint32_t n,uint32_t nt) {
    if (!nt || nt>n || nt>1024 || n>1000000) return nullptr;
    try {
        auto p=std::make_unique<D4Sim3DPool>(n,nt); p->launch(); return p.release();
    } catch (...) { return nullptr; }
}
int d4_sim3d_pool_bind(D4Sim3DPool *p,uint32_t slot,D4Sim3DEnv *e) {
    if (!p || !e || slot>=p->envs.size()) return D4_INVALID;
    for (size_t i=0;i<p->envs.size();++i) if (i!=slot && p->envs[i]==e) return D4_INVALID;
    p->envs[slot]=e; return D4_OK;
}
int d4_sim3d_pool_step_batch(D4Sim3DPool *p,const D4Sim3DAction *a,uint32_t mask,
                             D4Sim3DObservation *o,D4Sim3DStepReport *r) {
    if (!p || !a || (mask & ~all_sensors)) return D4_INVALID;
    int error=D4_OK;
    for (size_t i=0;i<p->envs.size();++i) {
        p->status[i]=p->envs[i] ? p->envs[i]->validate(a[i]) : int(D4_INVALID);
        if (!error) error=p->status[i];
    }
    if (error) return error;
    p->actions=a; p->obs=o; p->reports=r; p->mask=mask; p->batch(); return D4_OK;
}
int d4_sim3d_pool_get_status(const D4Sim3DPool *p,int32_t *out,size_t n) {
    if (!p || !out || n!=p->envs.size()) return D4_INVALID;
    std::copy(p->status.begin(),p->status.end(),out); return D4_OK;
}
void d4_sim3d_pool_destroy(D4Sim3DPool *p) { delete p; }
void d4_sim3d_debug_reset_alloc_count() { allocations.store(0,std::memory_order_relaxed); }
uint64_t d4_sim3d_debug_get_alloc_count() { return allocations.load(std::memory_order_relaxed); }
}

extern "C" int x14_world_to_content(D4Sim3DEnv*e,double x,double y,double z,double*uv){
 if(!e||!uv)return 0;const auto c=e->camera();const auto p=g::Vec3{x,y,z}-c.position;const double d=c.forward.dot(p);if(d<=c.near_depth)return 0;
 uv[0]=c.params.principal_u + c.right.dot(p)/(2*c.tan_half_x*d);
 uv[1]=c.params.principal_v - c.up.dot(p)/(2*c.tan_half_y*d);
 return uv[0]>=0&&uv[0]<=1&&uv[1]>=0&&uv[1]<=1;
}

// Experiment-only exact initial-pose replay hook. Not exported by the Site WASM.
// Does not change rules or validate a candidate as traversable.
extern "C" int x15_set_initial_pose(D4Sim3DEnv*e,const D4Sim3DTruthState*t){
 if(!e||!t||e->s.t.tick!=0)return D4_INVALID;
 e->sim.player={t->player_xyz[0],t->player_xyz[1],t->player_xyz[2]};
 e->sim.active_surface_id=t->active_surface_id;
 for(int i=0;i<3;++i)e->s.t.player_xyz[i]=t->player_xyz[i];
 e->s.t.active_surface_id=t->active_surface_id;return D4_OK;
}
