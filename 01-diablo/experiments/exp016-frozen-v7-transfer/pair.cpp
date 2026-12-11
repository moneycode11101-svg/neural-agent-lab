#include "exp015.hpp"
#include <memory>
using namespace d4exp14;
extern "C" void x16_radius(D4Sim3DEnv*,double);
struct X16Case {
 d4exp13::Map m13;d4baal::Map m12;D4Sim3DSceneDesc desc{};
 std::unique_ptr<exp015::Converted> ec;
 D4Sim3DScene*sc=nullptr;D4Sim3DEnv*env=nullptr;
 ~X16Case(){if(env)d4_sim3d_env_destroy(env);if(sc)d4_sim3d_scene_destroy(sc);}
 uint64_t hash=0;
};
static d4exp13::Bank bank13;static d4baal::Bank bank12;
extern "C" int x16_load(const char*p13,const char*p12){try{bank13=d4exp13::load(p13);bank12=d4baal::read_bank(p12);return 1;}catch(...){return 0;}}
extern "C" X16Case* x16_case(int ver,int floor,uint64_t seed,int arm,int* m,const uint8_t**p,double radius,double min,double max){
 try {
  auto o=std::make_unique<X16Case>();
  if(ver==12){o->m12=d4baal::make(bank12,floor,seed);o->desc=o->m12.desc();o->hash=o->m12.hash();}
  else if(ver==13){o->m13=d4exp13::make(bank13,floor,seed);o->desc=o->m13.desc();o->hash=o->m13.hash();}
  else return nullptr;
  auto d=o->desc;
  if(arm==2){o->ec=std::make_unique<exp015::Converted>(d,ver==12?exp015::source(o->m12):exp015::source(o->m13),2);d=o->ec->d;}
  if(arm){
   o->sc=d4_sim3d_scene_create(&d);D4Sim3DCalibration c{};d4_sim3d_calibration_real_v1(&c);c.tp_min_world=min;c.tp_max_world=max;
   if(o->sc){o->env=d4_sim3d_env_create(o->sc,&c,seed);x16_radius(o->env,radius);}
  }
  m[0]=d.cols;m[1]=d.rows;m[2]=int(d.spawn[0]);m[3]=int(d.spawn[1]);m[4]=int(d.exit_xy[0]);m[5]=int(d.exit_xy[1]);m[6]=o->env!=nullptr;
  *p=d.walkable;return o.release();
 }catch(...){return nullptr;}
}
extern "C" D4Sim3DEnv* x16_env(X16Case*o){return o?o->env:nullptr;}
extern "C" uint64_t x16_hash(X16Case*o){return o?o->hash:0;}
extern "C" void x16_delete(X16Case*o){delete o;}
