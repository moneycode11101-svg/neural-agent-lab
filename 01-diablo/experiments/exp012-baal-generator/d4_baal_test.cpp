#include "d4_baal_generator.hpp"
#include <fstream>
#include <iostream>
#include <set>
#include <thread>
int main(int argc,char**argv){
 if(argc<2) return 1;
 auto bank=d4baal::read_bank(argv[1]);
 for(int floor:{1,3}){
  std::vector<uint64_t> serial(1000),parallel(1000); std::vector<int> status(1000);std::set<uint64_t> distinct; int native=0,branches=0;
  for(unsigned i=0;i<1000;++i){auto m=d4baal::make(bank,floor,i);serial[i]=m.hash();distinct.insert(serial[i]);if(m.tiles.size()>9) ++branches;if(!m.connected())return 2;
   auto desc=m.desc();auto *scene=d4_sim3d_scene_create(&desc);D4Sim3DCalibration cal{};d4_sim3d_calibration_real_v1(&cal);auto *env=scene?d4_sim3d_env_create(scene,&cal,i):nullptr;
   if(env){D4Sim3DTruthState truth{};D4Sim3DAction action{};action.dt_ns=16'666'667;auto rc=d4_sim3d_env_step(env,&action); auto tc=d4_sim3d_env_get_truth(env,&truth);if(rc==D4_OK&&tc==D4_OK&&truth.tick==1)++native; d4_sim3d_env_destroy(env);} if(scene)d4_sim3d_scene_destroy(scene);
  }
  std::vector<std::thread> ts; for(unsigned t=0;t<4;++t)ts.emplace_back([&,t]{for(unsigned i=t;i<1000;i+=4)try{parallel[i]=d4baal::make(bank,floor,i).hash();}catch(...){status[i]=1;}});for(auto &t:ts)t.join();
  if(serial!=parallel||native!=1000||distinct.size()<800) return 3;
  std::cout<<"floor="<<floor<<" connected=1000 native_reset_step="<<native<<" deterministic_1t_4t=1000 unique="<<distinct.size()<<" map_with_branch="<<branches<<std::endl;
  if(argc==3){auto m=d4baal::make(bank,floor,7);std::ofstream f(std::string(argv[2])+"/generated-floor"+std::to_string(floor)+".ppm",std::ios::binary);f<<"P6\n"<<d4baal::W<<" "<<d4baal::W<<"\n255\n";for(int y=0;y<d4baal::W;++y)for(int x=0;x<d4baal::W;++x){int i=y*d4baal::W+x; unsigned char a[3]={20,20,27};if(m.walk[i]){int h=std::min(90,std::max(0,int(m.verts[y*(d4baal::W+1)+x]*12+20)));a[0]=65+h;a[1]=115+h;a[2]=125+h;}if(abs(x-m.spawn% d4baal::W)<=1&&abs(y-m.spawn/d4baal::W)<=1){a[0]=55;a[1]=240;a[2]=60;} if(abs(x-m.exit%d4baal::W)<=1&&abs(y-m.exit/d4baal::W)<=1){a[0]=245;a[1]=110;a[2]=50;}f.write(reinterpret_cast<char*>(a),3);}}
 }
}