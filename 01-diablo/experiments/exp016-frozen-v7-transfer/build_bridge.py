"""Evaluation only: patch exact archived v7 sources in an isolated output directory."""
import argparse,hashlib,pathlib,subprocess
p=argparse.ArgumentParser()
p.add_argument('v7',type=pathlib.Path);p.add_argument('engine',type=pathlib.Path);p.add_argument('out',type=pathlib.Path)
a=p.parse_args()
a.out.mkdir(exist_ok=True,parents=True)
def replace(s,old,new):
 if s.count(old)!=1:raise ValueError(old)
 return s.replace(old,new)
src=a.v7/'native/d4_minisim/d4_minisim.cpp'
assert hashlib.sha256(src.read_bytes()).hexdigest()=='15898396687a7fa53d9f815409c2fccc4c3c634532e8534bcbcd3a29ad950019'
s=src.read_text()
s='#include "d4_sim3d.h"\nextern "C" int x16_do(D4Sim3DEnv*,int,double,double,double,double*);\nextern "C" int x16_truth(D4Sim3DEnv*,double*);\nextern "C" int x16_reset(D4Sim3DEnv*,double,double,uint64_t);\n'+s
s=replace(s,'struct EnvState {','''struct EnvState {
    D4Sim3DEnv* x16 = nullptr;
    int x16_contacts=0, x16_first=0, x16_kind=0;
''')
s=replace(s,'landed = find_nearest_tp_landing(m, tx, ty, r_land, cfg.tp_clamp_px, land_x, land_y,','''if (x16) {
                    double xyz[3]; int q=x16_do(x16,1,tp_delta.x/2.5,tp_delta.y/2.5,ctrl.dt_s,xyz);
                    landed=q==1; land_x=float(xyz[0]*2.5+7.5);land_y=float(xyz[1]*2.5+7.5);
                } else landed = find_nearest_tp_landing(m, tx, ty, r_land, cfg.tp_clamp_px, land_x, land_y,''')
s=replace(s,'if (!fizzle) {\n                    float dlen','if (!fizzle && !x16) {\n                    float dlen')
s=replace(s,'move_swept_disc(m, disp, std::max(0.0f, cfg.body_radius), std::max(0.0f, cfg.slide_friction), hit_door);','''if(x16){
                    double xyz[3]; int q=x16_do(x16,0,disp.x/2.5,disp.y/2.5,ctrl.dt_s,xyz);
                    pos_x=float(xyz[0]*2.5+7.5);pos_y=float(xyz[1]*2.5+7.5);
                    if(q>0){++x16_contacts;x16_kind=q;if(!x16_first)x16_first=q;}
                }else move_swept_disc(m, disp, std::max(0.0f, cfg.body_radius), std::max(0.0f, cfg.slide_friction), hit_door);''')
s=replace(s,'void d4_pool_set_map_markers(','''int x16_bind(void* handle,int idx,D4Sim3DEnv* env){
    auto*p=static_cast<SimPool*>(handle);if(!p||idx<0||idx>=p->num_envs||!env)return 0;
    auto&e=p->envs[idx];double xyz[3];if(!x16_reset(env,(e.pos_x-7.5)/2.5,(e.pos_y-7.5)/2.5,p->base_seed)||!x16_truth(env,xyz)||fabs((e.pos_x-7.5)/2.5-xyz[0])>1e-5||fabs((e.pos_y-7.5)/2.5-xyz[1])>1e-5)return 0;
    e.x16=env;e.x16_contacts=e.x16_first=e.x16_kind=0;return 1;
}
void x16_metrics(void* handle,int* values){
    auto*p=static_cast<SimPool*>(handle);
    for(const auto&e:p->envs){*values++=e.x16_contacts;*values++=e.x16_first;*values++=e.x16_kind;*values++=int(e.hist.last_mode);}
}
void d4_pool_set_map_markers(''')
(a.out/'minisim.cpp').write_text(s)
w=a.engine/'d4_sim3d.cpp'
s=w.read_text()+'''
extern "C" int x16_reset(D4Sim3DEnv*e,double x,double y,uint64_t seed){return e&&e->reset(seed,{x,y},0);}
extern "C" void x16_radius(D4Sim3DEnv*e,double r){if(e)e->c.player_radius=r;}
extern "C" int x16_truth(D4Sim3DEnv*env,double*out){
 if(!env)return 0;env->sync_geometry();
 for(int i=0;i<3;++i)out[i]=env->s.t.player_xyz[i];return 1;
}
extern "C" int x16_do(D4Sim3DEnv*e,int mode,double u,double v,double dt,double*out){
 g::exp014_contact={};
 int answer=0;
 if(mode==1){
  double uv[2];
  auto q=e->sim.player;
  if(x14_world_to_content(e,q.x+u,q.y+v,q.z,uv))answer=(e->sim.teleport(uv[0],uv[1],e->camera()).kind==g::TeleportOutcomeKind::Landed)?1:0;
 }else if(dt>0){
  auto&t=e->s.t;t.velocity[0]=u/dt;t.velocity[1]=v/dt;
  e->s.r.collided=0;
  double old=e->sim.rules.walk_speed_world_per_sec,cal=e->c.walk_speed;
  e->sim.rules.walk_speed_world_per_sec=e->c.walk_speed=std::hypot(u,v)/dt;
  auto remaining=std::max(uint64_t(1),uint64_t(dt*1e9+.5));int first=0;
  while(remaining){
   uint64_t n=std::min(remaining,e->c.max_substep_ns);
   if(e->sim.terrain.overhang_view&&e->c.walk_speed>0)n=std::min(n,std::max(uint64_t(1),uint64_t(2.5e8*e->sim.terrain.cell_size/e->c.walk_speed)));
   e->walk(n);remaining-=n;if(!first&&g::exp014_contact.kind)first=g::exp014_contact.kind;
  }
  e->sim.rules.walk_speed_world_per_sec=old;e->c.walk_speed=cal;
  answer=first?first:e->s.r.collided?7:0;
 }
 x16_truth(e,out);return answer;
}
'''
s=s.replace('g::TeleportOutcomeKind::Landed','g::TeleportOutcome::Landed') if False else s
(a.out/'sim3d.cpp').write_text(s)
subprocess.run(['clang++','-std=c++17','-O3','-fno-fast-math','-dynamiclib','-pthread','-I'+str(a.engine),str(a.out/'minisim.cpp'),str(a.out/'sim3d.cpp'),str(pathlib.Path(__file__).with_name('pair.cpp')),'-o',str(a.out/'libexp16.dylib')],check=True)
