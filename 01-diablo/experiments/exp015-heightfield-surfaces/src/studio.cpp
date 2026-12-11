#include "native_walk.hpp"
#ifndef LOCAL_DBA_PATH
#define LOCAL_DBA_PATH "/local.dba"
#endif
#include "d4_exp013.hpp"
#include "d4_baal_generator.hpp"
#include <iomanip>
#include <iostream>
#include <sstream>


using namespace d4exp14;
struct Id{int version,floor;uint64_t seed;};
const std::array<Id,14> frozen{{{12,1,14},{12,1,16},{12,1,1014},{12,1,1015},{13,1,2002},{13,1,2004},{13,1,2005},{13,1,2021},{13,1,2028},{13,1,2061},{13,1,2081},{13,1,2090},{13,1,2098},{13,3,2082}}};
struct Banks {d4baal::Bank old;d4exp13::Bank bank;};
template<class F> auto with(const Banks& v,Id a,F fun){
 if(a.version==12){auto m=d4baal::make(v.old,a.floor,a.seed);Grid g(m.desc(),m.over);for(unsigned j=0;j<m.tiles.size();++j){auto&p=m.tiles[j];for(int y=0;y<32;++y)for(int x=0;x<32;++x)g.owner[(p.pos.second*32+y)*g.w+p.pos.first*32+x]=j;}return fun(g,m.hash());}
 auto m=d4exp13::make(v.bank,a.floor,a.seed);Grid g(m.desc(),m.over);for(unsigned j=0;j<m.tiles.size();++j){auto&p=m.tiles[j];for(int y=0;y<p.t->h;++y)for(int x=0;x<p.t->w;++x)g.owner[(p.y+y)*g.w+p.x+x]=j;}return fun(g,m.hash());
}
static std::ostringstream out;
static std::string info(Mark f){switch(f.first_kind){case 1:return "wall_aabb";case 2:return "actor_aabb";case 3:return "world_bounds";case 4:return "slope_gradient";case 5:return "overhang_support";case 6:return "layer_exit_step";default:return "unknown_or_no_native_hit";}}
static void jsresult(const Grid&g,const Result&r){
 out<<"{\"done\":"<<r.done<<",\"collisions\":"<<r.collisions<<",\"blocked\":"<<r.blocked<<",\"replans\":"<<r.replans<<",\"seconds\":"<<r.seconds<<",\"stuck\":"<<r.stuck<<",\"clearance\":"<<r.min_clear<<",\"deviation\":"<<r.max_error<<",\"waypoints\":[";
 const char*sep="";for(int a:r.route){out<<sep<<"["<<a%g.w+.5<<","<<a/g.w+.5<<","<<g.z(a,true)<<"]";sep=",";}
 for(auto &p:r.way){out<<sep<<"["<<p[0]<<","<<p[1]<<","<<p[2]<<"]";sep=",";}
 out<<"],\"trace\":[";sep="";for(auto&p:r.trace){out<<sep<<"["<<p[0]<<","<<p[1]<<","<<p[2]<<"]";sep=",";}
 auto k=r.failure;auto f=k.exact;out<<"],\"contact\":";
 if(k.a<0)out<<"null";else out<<"{\"source\":\""<<info(k)<<"\",\"center\":["<<f.x<<","<<f.y<<","<<f.z<<"],\"stuck\":["<<k.x<<","<<k.y<<","<<k.z<<"],\"normal\":["<<f.nx<<","<<f.ny<<"],\"normal_type\":\""<<(f.kind>=1&&f.kind<=3?"sweep response":"not a physical surface normal")<<"\",\"tile_internal\":"<<((k.a>=0&&k.b>=0&&g.owner[k.a]==g.owner[k.b])?1:0)<<"}";
 out<<",\"commands\":[";sep="";for(const auto& a:r.commands){out<<sep<<"["<<a.dt_ns<<","<<a.u<<","<<a.v<<"]";sep=",";}out<<"]}";
}

static d4exp13::Bank synthetic(){
 d4exp13::Bank b;
 for(int f:{1,3})for(int k=0;k<6;++k){
  d4exp13::Tile t;t.floor=f;t.w=k%2?16:20;t.h=f==1?16:(k%2?12:16);t.sno=900000+f*100+k;t.role=k==0?1:k==5?2:0;
  int w=t.w,h=t.h,n=w*h;t.walk.assign(n,0);t.over.assign(n,0);t.z.assign(n,0);t.low.assign(n,0);t.high.assign(n,0);
  int width=f==1?4:3;for(int y=0;y<h;++y)for(int x=0;x<w;++x){
   bool open=(x>=w/2-width&&x<w/2+width)||(y>=h/2-width&&y<h/2+width);
   if(f==1&&x>1&&x<w-2&&y>1&&y<h-2)open|=(x-w/2)*(x-w/2)+(y-h/2)*(y-h/2)<(49+k*3);
   if(k==3&&x==w/2-2&&y==h/2-2)open=false;
   int i=y*w+x;t.walk[i]=open;
   if(x>2&&x<w-3&&y>2&&y<h-3){if(k==2)t.z[i]=0.18*std::min({x-2,w-3-x,y-2,h-3-y});if(k==4&&y==h/2-3&&x>w/2-3&&x<w/2){t.over[i]=1;t.low[i]=-1;t.high[i]=0.1;}}
  }
  for(int d=0;d<4;++d){int mid=(d%2?h:w)/2;t.sockets.push_back({d,mid-width,mid+width,width>=4});}b.push_back(std::move(t));
 }
 return b;
}
extern "C" const char *studio_run(int source,int floor,uint32_t seed){
 static std::string result;out.str("");out.clear();
 try{
 Id a{source==2?12:13,floor,seed};Banks b;
 if(source==0)b.bank=synthetic();else if(source==1)b.bank=d4exp13::load(LOCAL_DBA_PATH);else if(source==2)b.old=d4baal::read_bank(LOCAL_DBA_PATH);else throw std::runtime_error("Unknown pack");
 with(b,a,[&](const Grid&g,uint64_t h){auto p=compare(g,a.seed,true);
   out<<std::setprecision(14)<<"{\"version\":"<<a.version<<",\"floor\":"<<a.floor<<",\"seed\":"<<a.seed<<",\"hash\":\""<<std::hex<<h<<std::dec<<"\",\"radius\":0.45,\"w\":"<<g.w<<",\"h\":"<<g.h<<",\"base\":";jsresult(g,p.base);out<<",\"modified\":";jsresult(g,p.improved);out<<",\"teleport\":";jsresult(g,p.tp);
   out<<",\"terrain\":[";const char* sep="";const auto* hts=g.d.heights_f32;
   for(int y=0;y<g.h;y+=2)for(int x=0;x<g.w;x+=2)if(g.floor(x,y)){int i=y*g.w+x, j=y*(g.w+1)+x;double a=hts[j],b=hts[j+1],c=hts[j+g.w+1],d=hts[j+g.w+2];double s=std::atan(std::max(std::hypot(b-a,d-b),std::hypot(d-c,c-a)))*180/3.141592653589793;
    out<<sep<<"["<<x+.5<<","<<y+.5<<","<<g.z(i,true)<<","<<g.clearance(x+.5,y+.5)<<","<<g.owner[i]<<","<<int((*g.over)[i])<<","<<s<<"]";sep=",";}
   out<<"],\"seams\":[";sep="";for(int y=0;y<g.h;++y)for(int x=0;x<g.w;++x)if(g.floor(x,y)){
    int i=y*g.w+x,o=g.owner[i];if(g.floor(x+1,y)&&g.owner[i+1]!=o){out<<sep<<"[["<<x+1<<","<<y<<"],["<<x+1<<","<<y+1<<"]]";sep=",";}
    if(g.floor(x,y+1)&&g.owner[i+g.w]!=o){out<<sep<<"[["<<x<<","<<y+1<<"],["<<x+1<<","<<y+1<<"]]";sep=",";}
   }out<<"],\"rejected_contacts\":"<<p.predicted_contacts<<"}\n";return 0;});
 result=out.str();
 }catch(const std::exception& e){result=std::string("ERROR: ")+e.what();}catch(...){result="ERROR: simulator failed";}
 return result.c_str();
}

#include "exp015.hpp"
template<class M> static void exp15_map(M&m,uint64_t seed,int variant){
 auto s=exp015::source(m);auto d=m.desc();Grid g(d,m.over);g.owner=s.owner;D4Sim3DCalibration cal{};d4_sim3d_calibration_real_v1(&cal);auto route=plan(g,{},false,cal.player_radius);
 auto*sc=d4_sim3d_scene_create(&d);auto*e=d4_sim3d_env_create(sc,&cal,seed);if(!sc||!e)throw std::runtime_error("baseline scene rejected");auto original=follow(e,seed,g,route,true);d4_sim3d_env_destroy(e);d4_sim3d_scene_destroy(sc);
 exp015::Converted c(d,s,variant);Grid q(c.d,m.over);q.owner=s.owner;sc=d4_sim3d_scene_create(&c.d);e=d4_sim3d_env_create(sc,&cal,seed);if(!sc||!e)throw std::runtime_error("candidate scene rejected");auto r=follow(e,seed,q,route,true);auto tp=follow(e,seed,q,route,true,true);d4_sim3d_env_destroy(e);d4_sim3d_scene_destroy(sc);auto err=exp015::errors(c.d,s);
 int cx=g.spawn%g.w,cy=g.spawn/g.w;double cz=g.z(g.spawn,true);if(original.failure.a>=0){cx=std::clamp(original.failure.exact.ix>=0?original.failure.exact.ix:int(original.failure.x),0,g.w-1);cy=std::clamp(original.failure.exact.iy>=0?original.failure.exact.iy:int(original.failure.y),0,g.h-1);cz=original.failure.exact.z;}
 out<<std::setprecision(14)<<"{\"variant\":"<<variant<<",\"center\":["<<cx+.5<<','<<cy+.5<<','<<cz<<"],\"radius\":"<<cal.player_radius<<",\"height\":"<<cal.player_height<<",\"rmse\":"<<err.rmse<<",\"steepCells\":"<<err.steep<<",\"baseline\":";jsresult(g,original);out<<",\"candidate\":";jsresult(q,r);out<<",\"tp\":";jsresult(q,tp);
 out<<",\"section\":[";const char*sep="";for(int x=std::max(0,cx-8);x<std::min(g.w,cx+9);++x){int i=cy*g.w+x,v=cy*(g.w+1)+x;double gx=c.heights[v+1]-c.heights[v],gy=c.heights[v+g.w+2]-c.heights[v+1];out<<sep<<'['<<x+.5<<','<<s.z[i]<<','<<.5*(d.heights_f32[v]+d.heights_f32[v+g.w+2])<<','<<q.z(i,true)<<','<<s.lo[i]<<','<<s.hi[i]<<','<<int(m.over[i])<<','<<int(d.walkable[i])<<','<<gx<<','<<gy<<']';sep=",";}
 out<<"],\"spans\":[";sep="";for(auto&a:c.spans)if(int(a.cell)/g.w==cy&&std::abs(int(a.cell)%g.w-cx)<=8){out<<sep<<'['<<int(a.cell)%g.w+.5<<','<<a.z_min<<','<<a.z_max<<','<<a.surface_id<<']';sep=",";}out<<"]}";
}
extern "C" const char* studio_exp15(int source,int floor,uint32_t seed,int variant){static std::string result;out.str("");out.clear();try{if(variant<0||variant>3)throw std::runtime_error("invalid variant");if(source==2){auto b=d4baal::read_bank(LOCAL_DBA_PATH);auto m=d4baal::make(b,floor,seed);exp15_map(m,seed,variant);}else{auto b=source==0?synthetic():d4exp13::load(LOCAL_DBA_PATH);auto m=d4exp13::make(b,floor,seed);exp15_map(m,seed,variant);}result=out.str();}catch(const std::exception&e){result=std::string("ERROR: ")+e.what();}return result.c_str();}
extern "C" const char* studio_bench(int source,int floor,uint32_t seed,int mode){
 static std::string res;try{auto b=source==0?synthetic():d4exp13::load(LOCAL_DBA_PATH);auto m=d4exp13::make(b,floor,seed);auto s=exp015::source(m);auto d=m.desc();Grid g(d,m.over);D4Sim3DCalibration cal{};d4_sim3d_calibration_real_v1(&cal);auto*sc=d4_sim3d_scene_create(&d);auto*e=d4_sim3d_env_create(sc,&cal,seed);if(!sc||!e)throw std::runtime_error("bad scene");auto r=follow(e,seed,g,plan(g,{},false,cal.player_radius),true);d4_sim3d_env_destroy(e);d4_sim3d_scene_destroy(sc);exp015::Converted c(d,s,mode);sc=d4_sim3d_scene_create(&c.d);e=d4_sim3d_env_create(sc,&cal,seed);if(!sc||!e)throw std::runtime_error("bad candidate");Grid cg(c.d,m.over);auto delivery_start=std::chrono::steady_clock::now();auto delivered=follow(e,seed,cg,plan(cg,{},false,cal.player_radius),false);double delivery_s=std::chrono::duration<double>(std::chrono::steady_clock::now()-delivery_start).count();double sec=0;uint64_t steps=0;for(int repeat=0;repeat<100;++repeat){d4_sim3d_env_reset(e,seed,nullptr,0);auto start=std::chrono::steady_clock::now();for(auto&a:r.commands){if(d4_sim3d_env_step(e,&a)!=D4_OK)throw std::runtime_error("bad step");}sec+=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();steps+=r.commands.size();}std::ostringstream o;o<<std::setprecision(12)<<"{\"steps\":"<<steps<<",\"seconds\":"<<sec<<",\"step_only_sps\":"<<steps/sec<<",\"delivered_steps\":"<<delivered.steps<<",\"delivered_seconds\":"<<delivery_s<<",\"delivered_sps\":"<<delivered.steps/delivery_s<<"}";res=o.str();d4_sim3d_env_destroy(e);d4_sim3d_scene_destroy(sc);}catch(const std::exception&e){res=std::string("ERROR: ")+e.what();}return res.c_str();}
