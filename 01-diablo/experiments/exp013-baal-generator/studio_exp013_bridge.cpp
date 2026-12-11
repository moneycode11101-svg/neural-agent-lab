#include "d4_exp013.hpp"
#include <iomanip>
#include <memory>
#include <sstream>
using namespace d4exp13;
namespace {struct Session{
 Map m;D4Sim3DScene*scene=nullptr;D4Sim3DEnv*env=nullptr;std::string info;
 ~Session(){if(env)d4_sim3d_env_destroy(env);if(scene)d4_sim3d_scene_destroy(scene);}
};}
extern "C" {
void* x13_bank(const char*p){try{return new Bank(load(p));}catch(...){return nullptr;}}
void x13_bank_clear(void*p){delete static_cast<Bank*>(p);}
void* x13_new(void*p,int floor,uint64_t seed){try{if(!p)return nullptr;auto s=std::make_unique<Session>();s->m=make(*static_cast<Bank*>(p),floor,seed);auto&m=s->m;auto d=m.desc();s->scene=d4_sim3d_scene_create(&d);if(!s->scene)return nullptr;D4Sim3DCalibration c{};d4_sim3d_calibration_real_v1(&c);s->env=d4_sim3d_env_create(s->scene,&c,seed);if(!s->env)return nullptr;
 std::ostringstream o;o<<"{\"floor\":"<<floor<<",\"seed\":\""<<seed<<"\",\"hash\":\""<<std::hex<<m.hash()<<std::dec<<"\",\"w\":"<<m.w<<",\"h\":"<<m.h<<",\"spawn\":["<<d.spawn[0]<<","<<d.spawn[1]<<"],\"exit\":["<<d.exit_xy[0]<<","<<d.exit_xy[1]<<"],\"topology\":{\"main\":"<<m.main<<",\"branches\":"<<m.branches<<",\"loops\":"<<m.loops<<",\"deadends\":"<<m.dead<<",\"poi\":"<<m.poi<<"},\"tiles\":[";
 const char* sep="";for(auto&t:m.tiles){o<<sep<<"{\"x\":"<<t.x<<",\"y\":"<<t.y<<",\"w\":"<<t.t->w<<",\"h\":"<<t.t->h<<",\"id\":"<<t.t->sno<<",\"rot\":"<<90*t.t->rot<<"}";sep=",";}o<<"],\"sockets\":[";sep="";
 for(auto&v:m.sockets){const auto&q=m.tiles[v.a];int b=(v.d==0?q.y:v.d==1?q.x+q.t->w:v.d==2?q.y+q.t->h:q.x);o<<sep<<(v.d%2?("[["+std::to_string(b)+","+std::to_string(v.lo)+"],["+std::to_string(b)+","+std::to_string(v.hi)+"]]"):("[["+std::to_string(v.lo)+","+std::to_string(b)+"],["+std::to_string(v.hi)+","+std::to_string(b)+"]]"));sep=",";}o<<"]}";s->info=o.str();return s.release();
 }catch(...){return nullptr;}}
void x13_drop(void*p){delete static_cast<Session*>(p);}
const char* x13_info(void*p){return static_cast<Session*>(p)->info.c_str();}
const float* x13_heights(void*p){return static_cast<Session*>(p)->m.verts.data();}
const uint8_t* x13_walk(void*p){return static_cast<Session*>(p)->m.walk.data();}
int x13_reset(void*p){auto&s=*static_cast<Session*>(p);return d4_sim3d_env_reset(s.env,s.m.seed,nullptr,0);}
int x13_pose(void*p,double*out){D4Sim3DTruthState t{};const auto r=d4_sim3d_env_get_truth(static_cast<Session*>(p)->env,&t);for(int i=0;i<3;++i)out[i]=t.player_xyz[i];out[3]=double(t.time_ns)/1e9;return r;}
int x13_step(void*p,double x,double y,int tp){auto &s=*static_cast<Session*>(p);D4Sim3DAction a{};a.dt_ns=tp?230000000:90000000;if(tp){a.kind=D4_RIGHT_CLICK_TP_CONTENT;a.u=.5+(x?x:.5)*.21;a.v=.5-y*.21;}else{a.kind=D4_MOVE_VELOCITY_XY;a.u=x*3.5;a.v=-y*3.5;}
 if(d4_sim3d_env_step(s.env,&a)!=D4_OK)return -1;D4Sim3DStepReport r{};d4_sim3d_env_get_last_report(s.env,&r);return tp?(r.tp_outcome==D4_TP_LANDED?2:3):(r.collided?1:0);
}
}
