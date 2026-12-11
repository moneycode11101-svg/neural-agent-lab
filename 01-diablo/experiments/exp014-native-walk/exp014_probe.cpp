#include "native_walk.hpp"
#include "d4_exp013.hpp"
#include "d4_baal_generator.hpp"
#include <iomanip>
#include <iostream>
#include <sstream>
#include <sys/resource.h>
#include <thread>
using namespace d4exp14;
struct Id{int version,floor;uint64_t seed;};
const std::array<Id,14> frozen{{{12,1,14},{12,1,16},{12,1,1014},{12,1,1015},{13,1,2002},{13,1,2004},{13,1,2005},{13,1,2021},{13,1,2028},{13,1,2061},{13,1,2081},{13,1,2090},{13,1,2098},{13,3,2082}}};
struct Banks {d4baal::Bank old;d4exp13::Bank bank;};
template<class F> auto with(const Banks& v,Id a,F fun){
 if(a.version==12){auto m=d4baal::make(v.old,a.floor,a.seed);Grid g(m.desc(),m.over);for(unsigned j=0;j<m.tiles.size();++j){auto&p=m.tiles[j];for(int y=0;y<32;++y)for(int x=0;x<32;++x)g.owner[(p.pos.second*32+y)*g.w+p.pos.first*32+x]=j;}return fun(g,m.hash());}
 auto m=d4exp13::make(v.bank,a.floor,a.seed);Grid g(m.desc(),m.over);for(unsigned j=0;j<m.tiles.size();++j){auto&p=m.tiles[j];for(int y=0;y<p.t->h;++y)for(int x=0;x<p.t->w;++x)g.owner[(p.y+y)*g.w+p.x+x]=j;}return fun(g,m.hash());
}
static std::string info(Mark f){switch(f.first_kind){case 1:return "wall_aabb";case 2:return "actor_aabb";case 3:return "world_bounds";case 4:return "slope_gradient";case 5:return "overhang_support";case 6:return "layer_exit_step";default:return "unknown_or_no_native_hit";}}
static void jsresult(const Grid&g,const Result&r){
 std::cout<<"{\"done\":"<<r.done<<",\"collisions\":"<<r.collisions<<",\"blocked\":"<<r.blocked<<",\"replans\":"<<r.replans<<",\"seconds\":"<<r.seconds<<",\"stuck\":"<<r.stuck<<",\"clearance\":"<<r.min_clear<<",\"deviation\":"<<r.max_error<<",\"waypoints\":[";
 const char*sep="";for(int a:r.route){std::cout<<sep<<"["<<a%g.w+.5<<","<<a/g.w+.5<<","<<g.z(a,true)<<"]";sep=",";}
 for(auto &p:r.way){std::cout<<sep<<"["<<p[0]<<","<<p[1]<<","<<p[2]<<"]";sep=",";}
 std::cout<<"],\"trace\":[";sep="";for(auto&p:r.trace){std::cout<<sep<<"["<<p[0]<<","<<p[1]<<","<<p[2]<<"]";sep=",";}
 auto k=r.failure;auto f=k.exact;std::cout<<"],\"contact\":";
 if(k.a<0)std::cout<<"null";else std::cout<<"{\"source\":\""<<info(k)<<"\",\"center\":["<<f.x<<","<<f.y<<","<<f.z<<"],\"stuck\":["<<k.x<<","<<k.y<<","<<k.z<<"],\"normal\":["<<f.nx<<","<<f.ny<<"],\"normal_type\":\""<<(f.kind>=1&&f.kind<=3?"sweep response":"not a physical surface normal")<<"\",\"tile_internal\":"<<((k.a>=0&&k.b>=0&&g.owner[k.a]==g.owner[k.b])?1:0)<<"}";
 std::cout<<",\"commands\":[";sep="";for(const auto& a:r.commands){std::cout<<sep<<"["<<a.dt_ns<<","<<a.u<<","<<a.v<<"]";sep=",";}std::cout<<"]}";
}
int main(int argc,char**argv){
 if(argc<4)return 1;std::string mode=argv[3];Banks b{d4baal::read_bank(argv[1]),d4exp13::load(argv[2])};
 if(mode=="determinism"){
  auto one=[&](int i){return with(b,{13,i<200?1:3,uint64_t(5000+i%200)},[&](const Grid&g,uint64_t h){
   auto p=compare(g,5000+i%200,true);std::ostringstream q;q<<std::setprecision(17)<<h<<",";
   for(auto*r:{&p.base,&p.improved,&p.tp})q<<r->done<<","<<r->steps<<","<<r->collisions<<","<<r->seams<<","<<r->min_clear<<","<<r->max_error<<","<<r->stuck<<","<<r->failure.first_kind<<","<<r->failure.x<<","<<r->failure.y<<";";
   std::string exact=q.str();
   auto bytes=[&](auto v){exact.append(reinterpret_cast<const char*>(&v),sizeof(v));};
   for(auto*r:{&p.base,&p.improved,&p.tp}){bytes(r->route.size());for(auto z:r->route)bytes(z);bytes(r->way.size());for(const auto&a:r->way)for(double z:a)bytes(z);bytes(r->trace.size());for(const auto&a:r->trace)for(double z:a)bytes(z);}
   return exact;});};
  std::vector<std::string> serial(400),parallel(400);for(int i=0;i<400;++i)serial[i]=one(i);
  std::vector<std::thread> ts;for(int j=0;j<4;++j)ts.emplace_back([&,j]{for(int i=j;i<400;i+=4)parallel[i]=one(i);});for(auto&t:ts)t.join();
  int same=0;for(int i=0;i<400;++i)same+=serial[i]==parallel[i];
  std::cout<<"deterministic layout/route/pose/metric signatures (1T vs 4T): "<<same<<"/400\n";return same==400?0:4;
 }
 if(mode=="bench"){
  if(argc!=5)return 2;bool exp=std::string(argv[4])=="modified";unsigned long long steps=0;double io=0,controller=0;int done=0;std::vector<double> gen;
  for(int f:{1,3})for(int i=5000;i<5200;++i){
   const auto gen0=std::chrono::steady_clock::now();
   auto m=d4exp13::make(b.bank,f,i);const auto gen1=std::chrono::steady_clock::now();
   gen.push_back(std::chrono::duration<double,std::milli>(gen1-gen0).count());Grid g(m.desc(),m.over);
   if(exp){auto p=compare(g,i,false,false);done+=p.improved.done;steps+=p.improved.steps;}else{
    const auto d=g.d;auto*sc=d4_sim3d_scene_create(&d);D4Sim3DCalibration cal{};d4_sim3d_calibration_real_v1(&cal);auto*env=d4_sim3d_env_create(sc,&cal,i);
    auto r=follow(env,i,g,plan(g,{},false,cal.player_radius),false);done+=r.done;steps+=r.steps;d4_sim3d_env_destroy(env);d4_sim3d_scene_destroy(sc);
   }
   controller+=std::chrono::duration<double>(std::chrono::steady_clock::now()-gen1).count();
  }
  std::sort(gen.begin(),gen.end());struct rusage ru{};getrusage(RUSAGE_SELF,&ru);
  std::cout<<argv[4]<<" maps=400 done="<<done<<" final_trajectory_steps="<<steps<<" planner_and_controller_wall_s="<<controller<<" delivered_step_per_s="<<steps/controller<<" generation_ms_median="<<(gen[199]+gen[200])/2<<" process_peak_rss_bytes="<<ru.ru_maxrss<<"\n";return 0;
 }
 if(mode=="dump"&&argc==7){
  Id a{atoi(argv[4]),atoi(argv[5]),strtoull(argv[6],nullptr,10)};
  if(std::none_of(frozen.begin(),frozen.end(),[&](auto&i){return i.version==a.version&&i.floor==a.floor&&i.seed==a.seed;}))return 2;
  return with(b,a,[&](const Grid&g,uint64_t h){auto p=compare(g,a.seed,true);
   std::cout<<std::setprecision(14)<<"{\"version\":"<<a.version<<",\"floor\":"<<a.floor<<",\"seed\":"<<a.seed<<",\"hash\":\""<<std::hex<<h<<std::dec<<"\",\"radius\":0.45,\"w\":"<<g.w<<",\"h\":"<<g.h<<",\"base\":";jsresult(g,p.base);std::cout<<",\"modified\":";jsresult(g,p.improved);std::cout<<",\"teleport\":";jsresult(g,p.tp);
   std::cout<<",\"terrain\":[";const char* sep="";const auto* hts=g.d.heights_f32;
   for(int y=0;y<g.h;y+=2)for(int x=0;x<g.w;x+=2)if(g.floor(x,y)){int i=y*g.w+x, j=y*(g.w+1)+x;double a=hts[j],b=hts[j+1],c=hts[j+g.w+1],d=hts[j+g.w+2];double s=std::atan(std::max(std::hypot(b-a,d-b),std::hypot(d-c,c-a)))*180/3.141592653589793;
    std::cout<<sep<<"["<<x+.5<<","<<y+.5<<","<<g.z(i,true)<<","<<g.clearance(x+.5,y+.5)<<","<<g.owner[i]<<","<<int((*g.over)[i])<<","<<s<<"]";sep=",";}
   std::cout<<"],\"seams\":[";sep="";for(int y=0;y<g.h;++y)for(int x=0;x<g.w;++x)if(g.floor(x,y)){
    int i=y*g.w+x,o=g.owner[i];if(g.floor(x+1,y)&&g.owner[i+1]!=o){std::cout<<sep<<"[["<<x+1<<","<<y<<"],["<<x+1<<","<<y+1<<"]]";sep=",";}
    if(g.floor(x,y+1)&&g.owner[i+g.w]!=o){std::cout<<sep<<"[["<<x<<","<<y+1<<"],["<<x+1<<","<<y+1<<"]]";sep=",";}
   }std::cout<<"],\"rejected_contacts\":"<<p.predicted_contacts<<"}\n";return 0;});
 }
 if(mode=="freeze"||mode=="ablate"){
  std::cout<<"version,floor,seed,scene_hash,baseline_pass,modified_pass,tp_pass,contact_type,cell_x,cell_y,tile_internal,native_surface,attempted_seams,walked_seams,stuck_s,original_contacts,modified_contacts,rejected_candidate_contacts,mode\n";
  for(auto a:frozen)with(b,a,[&](const Grid&g,uint64_t h){
   for(int opt=0;opt<(mode=="ablate"?9:1);++opt){auto p=compare(g,a.seed,false,true,opt);auto k=p.base.failure;
    std::cout<<a.version<<","<<a.floor<<","<<a.seed<<","<<std::hex<<h<<std::dec<<","<<p.base.done<<","<<p.improved.done<<","<<p.tp.done<<","<<info(k)<<","<<k.exact.ix<<","<<k.exact.iy<<","<<(k.a>=0&&k.b>=0&&g.owner[k.a]==g.owner[k.b])<<","<<k.sid<<","<<p.base.attempted<<","<<p.base.seams<<","<<p.base.stuck<<","<<p.base.collisions<<","<<p.improved.collisions<<","<<p.predicted_contacts<<","<<opt<<"\n";
   }return 0;});
  return 0;
 }
 if(mode=="holdout"||mode=="holdout2"){
 int first=mode=="holdout"?3400:5000;
 std::cout<<"floor,seed,scene_hash,point_connected,baseline,modified,tp,base_collisions,modified_collisions,rejected_contacts,base_stuck_s,modified_stuck_s,base_max_deviation,modified_max_deviation,base_clearance,modified_clearance,base_seams,modified_seams,tp_attempts,tp_rejected,wall_time_ms\n";
 for(int f:{1,3}){
  for(uint64_t i=first;i<first+200;++i){
   const auto start=std::chrono::steady_clock::now();
   try{with(b,{13,f,i},[&](const Grid&g,uint64_t h){auto p=compare(g,i,false);
     auto millis=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
     std::cout<<f<<","<<i<<","<<std::hex<<h<<std::dec<<",1,"<<p.base.done<<","<<p.improved.done<<","<<p.tp.done<<","<<p.base.collisions<<","<<p.improved.collisions<<","<<p.predicted_contacts<<","<<p.base.stuck<<","<<p.improved.stuck<<","<<p.base.max_error<<","<<p.improved.max_error<<","<<p.base.min_clear<<","<<p.improved.min_clear<<","<<p.base.seams<<","<<p.improved.seams<<","<<p.tp.attempted<<","<<p.tp.blocked<<","<<millis<<"\n";return 0;});
   }catch(const std::exception&e){std::cout<<f<<","<<i<<",none,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0\n";}
  }
 }struct rusage ru{};getrusage(RUSAGE_SELF,&ru);std::cerr<<"process_peak_rss="<<ru.ru_maxrss<<"\n";return 0;}
 return 3;
}
