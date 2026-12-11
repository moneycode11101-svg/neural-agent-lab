#ifndef D4_SIM3D_H
#define D4_SIM3D_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define D4_SIM3D_ABI_VERSION 1u
#define D4_SIM3D_MAX_DELAY 8u
#define D4_SIM3D_MAX_ACTORS 64u
#define D4_SIM3D_MAX_DET 128u
enum { D4_SIM3D_MODE_SWIFT_COMPAT, D4_SIM3D_MODE_CASC_3D };
enum { D4_NONE, D4_LEFT_CLICK_FRAME, D4_LEFT_CLICK_CONTENT, D4_RIGHT_CLICK_TP_FRAME,
       D4_RIGHT_CLICK_TP_CONTENT, D4_INTERACT_F, D4_MOVE_VELOCITY_XY, D4_TOGGLE_MAP, D4_SET_OBSERVER };
enum { D4_OBSERVER_EXPLORATION, D4_OBSERVER_COMBAT, D4_OBSERVER_THRONE };
enum { D4_POSE_EYE_OFFSET_FROM_PLAYER, D4_POSE_EYE_OFFSET_FROM_LOOK_AT };
enum { D4_FOV_VERTICAL, D4_FOV_HORIZONTAL, D4_FOV_HORIZONTAL_AT_REFERENCE_ASPECT };
enum { D4_SURFACE_WALKABLE=1, D4_SURFACE_OPAQUE=2, D4_SURFACE_TP_BLOCKING=4 };
enum { D4_IDLE, D4_WALK, D4_TP_CAST, D4_TP_RECOVERY, D4_ATTACK_LOCK };
enum { D4_SENSOR_HUD=1, D4_SENSOR_ODOM_MAP=2, D4_SENSOR_MINIMAP_GOAL=4,
       D4_SENSOR_DETECTIONS=8, D4_SENSOR_FLOOR_MASK_BYTES=16, D4_SENSOR_FLOOR_MASK_BITS=32 };
enum { D4_CLOSED_DOOR, D4_BREAKABLE_OBSTACLE, D4_PILLAR, D4_GATE, D4_ALTAR, D4_RED_PORTAL };
enum { D4_ROLE_NONE, D4_ROLE_EXIT, D4_ROLE_ENTRANCE };
enum { D4_CELL_VOID=0, D4_CELL_WALKABLE=1, D4_CELL_SOLID_WALL=2, D4_CELL_MULTILAYER=4 };
enum { D4_DET_GATE, D4_DET_ALTAR, D4_DET_RED_PORTAL, D4_DET_INTERACT_PROMPT, D4_DET_OBSTACLE };
enum { D4_NO_HIT, D4_APPROACHING, D4_OPENED, D4_PERMANENT_OBSTACLE, D4_ACTIVATED, D4_WALK_TARGET };
enum { D4_TP_NO_HIT, D4_TP_BLOCKED, D4_TP_LANDED, D4_TP_NOT_READY };
#define D4_NOT_EXECUTED UINT32_MAX
enum { D4_OK, D4_INVALID, D4_QUEUE_FULL, D4_BAD_SNAPSHOT, D4_RESOURCE_ERROR };

typedef struct D4Sim3DScene D4Sim3DScene;
typedef struct D4Sim3DEnv D4Sim3DEnv;
typedef struct D4Sim3DPool D4Sim3DPool;
typedef struct {
    uint64_t dt_ns;
    uint32_t kind, observer_id;
    double u, v; /* normalized UV, or persistent world velocity in units/s */
    uint32_t flags, reserved; /* zero; MOVE flag 1: normalized screen east/south stick */
} D4Sim3DAction;
typedef struct {
    int32_t id;
    uint32_t kind, role, opened;
    double lo[3], hi[3];
} D4Sim3DActor;
typedef struct {
    uint32_t cell, surface_id, flags; /* sorted by cell; walkable=1, opaque=2, TP blocking=4 */
    double z_min, z_max;
} D4Sim3DSpan;
typedef struct {
    uint32_t abi_version, struct_size, cols, rows;
    double origin[2], cell_size, spawn[2], exit_xy[2], entrance_xy[2];
    uint32_t goal_mask, spawn_surface_id; /* bit 0 exit, bit 1 entrance */
    uint64_t vertex_count, cell_count;
    const double *heights;
    const float *heights_f32;
    const uint8_t *walkable, *cell_flags;
    const D4Sim3DActor *actors;
    const D4Sim3DSpan *spans;
    uint32_t actor_count, span_count;
} D4Sim3DSceneDesc;

typedef struct {
    uint32_t abi_version, struct_size, mode, observer_id, pose_convention, fov_convention;
    double width, frame_height, title_bar_pixels, fov_radians, zoom[3];
    double map_scale, minimap_span_px, odom_noise_px;
    double tp_min_world, tp_max_world, tp_snap_world, walk_speed, player_radius, player_height;
    double interact_distance, prompt_distance, wall_height, max_slope_radians;
    double max_step_up, max_step_down, max_tp_height_delta;
    uint32_t tp_allows_wall_jump, tp_max_charges;
    uint64_t delay_min_ns, delay_max_ns, tp_cast_ns, tp_recovery_ns, tp_cooldown_ns;
    uint64_t tp_burst_ns, tp_lock_ns, attack_lock_ns, max_substep_ns;
} D4Sim3DCalibration;
typedef struct {
    double frame_rect[4]; /* min_u,min_v,max_u,max_v */
    uint32_t kind;
} D4Sim3DDetection;
typedef struct {
    uint32_t abi_version, valid_mask;
    uint64_t time_ns, tick;
    uint32_t tp_ready, tp_charges, map_open, observer_id, exec_state;
    double tp_cooldown_s, odom_dx_map, odom_dy_map;
    uint32_t exit_valid, entrance_valid;
    double exit_offset[2], entrance_offset[2];
    uint32_t detection_count;
    D4Sim3DDetection detections[D4_SIM3D_MAX_DET];
    uint8_t floor_mask_bytes[7056], floor_mask_bits[882];
} D4Sim3DObservation;

/* Evaluation/replay only. Never part of D4Sim3DObservation. */
typedef struct {
    uint64_t time_ns, tick;
    double player_xyz[3], walk_target[2], velocity[2];
    uint32_t active_surface_id, has_walk_target, observer_id, exec_state, map_open, tp_charges;
    uint64_t tp_cooldown_ns, tp_burst_rem_ns, tp_lock_rem_ns, exec_rem_ns;
    uint64_t opened_mask, activated_mask, doors_opened_total;
    uint32_t exit_activated, entrance_activated, pending_count;
    uint64_t latency_rng, sensor_rng;
} D4Sim3DTruthState;
typedef struct {
    uint32_t click_outcome, tp_outcome, collided, executed_actions;
    int32_t click_actor_id, activated_actor_id, opened_actor_id;
    uint32_t exit_activated, entrance_activated;
    uint64_t doors_opened_total, state_hash_fnv64;
    double player_xyz[3];
} D4Sim3DStepReport;

uint32_t d4_sim3d_abi_version(void);
/* sizes of Action, Calibration, SceneDesc, Actor, Span, Observation, Truth, Report in order */
size_t d4_sim3d_sizeof(uint32_t type);
void d4_sim3d_calibration_real_v1(D4Sim3DCalibration *out);
/* Scene borrows immutable height/walkable/flag buffers until all users are destroyed.
   Other descriptor fields are copied. Destroy environments before their scene.
   All handles require external synchronization with mutation/destruction. */
D4Sim3DScene *d4_sim3d_scene_create(const D4Sim3DSceneDesc *desc);
void d4_sim3d_scene_destroy(D4Sim3DScene *scene);
D4Sim3DEnv *d4_sim3d_env_create(const D4Sim3DScene *scene, const D4Sim3DCalibration *cal, uint64_t seed);
void d4_sim3d_env_destroy(D4Sim3DEnv *env);
/* Null xy uses scene spawn. Reset is a trusted scenario operation. */
int d4_sim3d_env_reset(D4Sim3DEnv *env, uint64_t seed, const double *xy, uint32_t surface_id);
/* dt_ns <= 60s, zero duration is allowed. At equal timestamps: finish existing
   timers, execute due FIFO commands in submission order, settle immediate events.
   Full FIFO returns D4_QUEUE_FULL without consuming randomness or advancing time.
   MOVE persists until replaced; NONE only advances time. TP spends one charge
   at cast start (also on failed landings); serial recharge plus minimum burst/lock
   intervals. Click/INTERACT opening a breakable enters the calibrated attack lock. */
int d4_sim3d_env_step(D4Sim3DEnv *env, const D4Sim3DAction *action);
int d4_sim3d_env_observe(const D4Sim3DEnv *env, uint32_t sensor_mask, D4Sim3DObservation *out);
int d4_sim3d_env_get_truth(const D4Sim3DEnv *env, D4Sim3DTruthState *out);
int d4_sim3d_env_get_last_report(const D4Sim3DEnv *env, D4Sim3DStepReport *out);
uint64_t d4_sim3d_env_state_hash(const D4Sim3DEnv *env);
/* Snapshot v1: LE magic/schema/ABI, scene/calibration fingerprints, canonical
   mutable fields (including pending inputs, timers, sensor samples and report),
   then 64-bit FNV-1a checksum. Exact size required. No pointers or ABI padding.
   Restore validates before committing. Bit equality assumes same binary/FP platform. */
size_t d4_sim3d_env_snapshot_size(void);
int d4_sim3d_env_snapshot_save(const D4Sim3DEnv *env, void *buf, size_t len);
int d4_sim3d_env_snapshot_restore(D4Sim3DEnv *env, const void *buf, size_t len);
D4Sim3DPool *d4_sim3d_pool_create(uint32_t num_envs, uint32_t num_threads);
/* Binds a distinct borrowed environment to the slot. Must outlive batch calls.
   Arrays passed to batch have num_envs elements. Invalid batch: no env advances. */
int d4_sim3d_pool_bind(D4Sim3DPool *pool, uint32_t slot, D4Sim3DEnv *env);
int d4_sim3d_pool_step_batch(D4Sim3DPool *pool, const D4Sim3DAction *actions, uint32_t sensor_mask,
                              D4Sim3DObservation *obs_out_nullable, D4Sim3DStepReport *reports_out_nullable);
/* Most recent per-slot validation results. Caller supplies exactly num_envs ints. */
int d4_sim3d_pool_get_status(const D4Sim3DPool *pool, int32_t *out, size_t count);
void d4_sim3d_pool_destroy(D4Sim3DPool *pool);
void d4_sim3d_debug_reset_alloc_count(void);
uint64_t d4_sim3d_debug_get_alloc_count(void);
#ifdef __cplusplus
}
#endif
#endif
