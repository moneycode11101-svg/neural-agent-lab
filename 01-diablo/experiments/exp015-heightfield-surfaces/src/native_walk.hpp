#pragma once
#include "d4_geom3d.hpp"
#include "d4_sim3d.h"
#include <array>
#include <chrono>
#include <cmath>
#include <memory>
#include <queue>
#include <set>
#include <vector>
extern "C" int x14_world_to_content(D4Sim3DEnv*,double,double,double,double*);
namespace d4exp14 {
using d4::geom3d::Exp014Contact;
constexpr int dx[]={0,1,0,-1,1,1,-1,-1},dy[]={-1,0,1,0,-1,1,1,-1};
using P=std::array<double,3>;
struct Grid{
 D4Sim3DSceneDesc d;const std::vector<uint8_t>*over;std::vector<int> owner;int w,h,spawn,exit;
 Grid(D4Sim3DSceneDesc desc,const std::vector<uint8_t>&ov):d(desc),over(&ov),owner(d.cell_count,-1),w(d.cols),h(d.rows),spawn(int(d.spawn[1])*w+int(d.spawn[0])),exit(int(d.exit_xy[1])*w+int(d.exit_xy[0])){}
 bool floor(int x,int y)const{return x>=0&&y>=0&&x<w&&y<h&&d.walkable[y*w+x];}
 double z(int k,bool native=false)const{int x=k%w,y=k/w;auto*a=d.heights_f32;int i=y*(w+1)+x;
 return native?.5*(a[i]+a[i+w+2]):.25*(a[i]+a[i+1]+a[i+w+1]+a[i+w+2]);}
 double clearance(double x,double y)const{
  int cx=int(std::floor(x)),cy=int(std::floor(y));double m=std::min({4.0,x,y,w-x,h-y});
  if(m<0)return 0;for(int j=cy-4;j<=cy+4;++j)for(int i=cx-4;i<=cx+4;++i){if(floor(i,j))continue;
   double xx=std::max({i-x,0.,x-i-1}),yy=std::max({j-y,0.,y-j-1});m=std::min(m,std::sqrt(xx*xx+yy*yy));}
  return m;
 } // square-distance field capped to 4 WU. No proxy used as native collision truth.
};
using Edge=std::pair<int,int>;
inline std::vector<int> plan(const Grid&g,const std::set<Edge>&b,bool alt,double radius){
 using Q=std::pair<int,int>;std::priority_queue<Q,std::vector<Q>,std::greater<Q>> q;std::vector<int> dist(g.w*g.h,INT32_MAX),prev(g.w*g.h,-1);int w=g.w;
 dist[g.spawn]=0;prev[g.spawn]=g.spawn;q.emplace(0,g.spawn);
 while(!q.empty()){
  auto [c,i]=q.top();q.pop();if(c!=dist[i])continue;if(i==g.exit)break;
  for(int d=0;d<(alt?8:4);++d){int x=i%w+dx[d],y=i/w+dy[d];if(!g.floor(x,y))continue;int j=y*w+x;if(b.count({i,j}))continue;
   if(d>=4){
    if(!g.floor(x,i/w)||!g.floor(i%w,y))continue;
    double mx=(i%w+x+1)*.5,my=(i/w+y+1)*.5;
    if(g.clearance(mx,my)<radius+.025)continue;
   }
   int wall=0;for(int yy=y-1;yy<=y+1;++yy)for(int xx=x-1;xx<=x+1;++xx)wall+=!g.floor(xx,yy);
   int weight=(d>=4?142:100)+60*wall+int(210*std::abs(g.z(i)-g.z(j)))+((*g.over)[j]?200:0);
   if(c+weight<dist[j]){dist[j]=c+weight;prev[j]=i;q.emplace(dist[j],j);}
  }
 }
 if(prev[g.exit]<0)return{};std::vector<int> out;for(int i=g.exit;i!=g.spawn;i=prev[i])out.push_back(i);out.push_back(g.spawn);std::reverse(out.begin(),out.end());return out;
}
struct Mark{int a=-1,b=-1,first_kind=0;double x=0,y=0,z=0;Exp014Contact exact;uint32_t sid=0;};
struct Result{
 bool done=false;int steps=0,collisions=0,seams=0,attempted=0,blocked=0,replans=0;double seconds=0,stuck=0,max_error=0,min_clear=4;
 std::vector<int> route;std::vector<P> trace,way;std::vector<D4Sim3DAction> commands;Mark failure;
};
inline void pose(D4Sim3DEnv*e,D4Sim3DTruthState&t){d4_sim3d_env_get_truth(e,&t);}
inline Result follow(D4Sim3DEnv*e,uint64_t seed,const Grid&g,std::vector<int> route,bool traces, bool teleport=false){
 Result r;r.route=std::move(route);if(r.route.empty()||d4_sim3d_env_reset(e,seed,nullptr,0)!=D4_OK)return r;
 D4Sim3DTruthState t{};pose(e,t);if(traces)r.trace.push_back({t.player_xyz[0],t.player_xyz[1],t.player_xyz[2]});
 const int w=g.w;
 for(int i=1;i<int(r.route.size());++i){
  int k=r.route[i],old=r.route[i-1];bool seam=g.owner[k]!=g.owner[old];double x=k%w+.5,y=k/w+.5;bool arrived=false;Mark f;f.a=old;f.b=k;
  if(teleport){
   // A TP-only controller: choose reachable path targets with the native camera, do not count WALK fallback.
   int best=i;
   for(int j=i;j<int(r.route.size());++j){int n=r.route[j];double dist=std::hypot(n%w+.5-t.player_xyz[0],n/w+.5-t.player_xyz[1]);if(dist>5.8)break;if(dist>=1.)best=j;}
   k=r.route[best];x=k%w+.5;y=k/w+.5;
   for(int wait=0;wait<2&&(t.tp_charges==0||t.tp_lock_rem_ns||t.tp_burst_rem_ns);++wait){D4Sim3DAction idle{};idle.dt_ns=std::max({t.tp_charges?uint64_t(0):t.tp_cooldown_ns,t.tp_lock_rem_ns,t.tp_burst_rem_ns,uint64_t(1)});d4_sim3d_env_step(e,&idle);++r.steps;pose(e,t);}
   double uv[2];D4Sim3DAction a{};a.kind=D4_RIGHT_CLICK_TP_CONTENT;a.dt_ns=240000000;
   ++r.attempted;
   if(!x14_world_to_content(e,x,y,g.z(k,true),uv)||d4_sim3d_env_step(e,&(a.u=uv[0],a.v=uv[1],a))!=D4_OK){++r.blocked;break;}
   ++r.steps;D4Sim3DStepReport b{};d4_sim3d_env_get_last_report(e,&b);pose(e,t);if(traces)r.trace.push_back({t.player_xyz[0],t.player_xyz[1],t.player_xyz[2]});
   r.max_error=std::max(r.max_error,std::hypot(x-t.player_xyz[0],y-t.player_xyz[1]));r.min_clear=std::min(r.min_clear,g.clearance(t.player_xyz[0],t.player_xyz[1]));
   if(b.tp_outcome!=D4_TP_LANDED||std::hypot(x-t.player_xyz[0],y-t.player_xyz[1])>.7){++r.blocked;break;}
   i=best;if(i==int(r.route.size()-1))r.done=true;
   continue;
  }
  int stalled=0;
  for(int j=0;j<28;++j){double ax=x-t.player_xyz[0],ay=y-t.player_xyz[1],d=std::hypot(ax,ay);if(d<=.035){arrived=true;break;}
   D4Sim3DAction a{};a.kind=D4_MOVE_VELOCITY_XY;a.dt_ns=45000000;a.u=ax*std::min(3.5/d,1/.045);a.v=ay*std::min(3.5/d,1/.045);
   const auto px=t.player_xyz[0],py=t.player_xyz[1];if(traces)r.commands.push_back(a);if(d4_sim3d_env_step(e,&a)!=D4_OK)break;++r.steps;D4Sim3DStepReport b{};d4_sim3d_env_get_last_report(e,&b);pose(e,t);
   if(g.owner[k]!=g.owner[old]&&j==0)++r.attempted;
   r.collisions+=bool(b.collided);if(b.collided&&f.first_kind==0){f.first_kind=d4::geom3d::exp014_contact.kind;f.exact=d4::geom3d::exp014_contact;}
   if(std::hypot(px-t.player_xyz[0],py-t.player_xyz[1])<.001)++stalled;
   const double sx=old%w+.5,sy=old/w+.5, vx=x-sx,vy=y-sy, fproj=std::max(0.,std::min(1.,((t.player_xyz[0]-sx)*vx+(t.player_xyz[1]-sy)*vy)/(vx*vx+vy*vy)));
   r.max_error=std::max(r.max_error,std::hypot(t.player_xyz[0]-sx-fproj*vx,t.player_xyz[1]-sy-fproj*vy));
   if(traces)r.trace.push_back({t.player_xyz[0],t.player_xyz[1],t.player_xyz[2]});
  }
  r.min_clear=std::min(r.min_clear,g.clearance(t.player_xyz[0],t.player_xyz[1]));
  if(!arrived){r.stuck=stalled*.045;f.x=t.player_xyz[0];f.y=t.player_xyz[1];f.z=t.player_xyz[2];f.sid=t.active_surface_id;r.failure=f;break;}
  r.seams+=seam;if(i==int(r.route.size()-1))r.done=true;
 }
 r.seconds=double(t.time_ns)/1e9;return r;
}
inline std::vector<P> fine_plan(const Grid& g,double radius,bool avoid_layers){
 const int w=2*g.w,h=2*g.h;const int start=(2*(g.spawn/g.w)+1)*w+2*(g.spawn%g.w)+1,end=(2*(g.exit/g.w)+1)*w+2*(g.exit%g.w)+1;
 std::vector<int> parents(w*h,-1),cost(w*h,INT32_MAX);std::vector<float> clear(w*h,-1);
 auto point=[&](int i)->P{return {double(i%w)*.5,double(i/w)*.5,0};};
 auto getclear=[&](int i){float &v=clear[i];if(v<0){auto p=point(i);v=float(g.clearance(p[0],p[1]));}return v;};
 auto grad=[&](double x,double y){int ix=std::floor(x),iy=std::floor(y);const float*a=g.d.heights_f32;int i=iy*(g.w+1)+ix;
 double a00=a[i],a10=a[i+1],a01=a[i+g.w+1],a11=a[i+g.w+2];
 return y-iy<=x-ix?std::array<double,2>{a10-a00,a11-a10}:std::array<double,2>{a11-a01,a01-a00};};
 auto heur=[&](int i){int x=std::abs(end%w-i%w),y=std::abs(end/w-i/w);return 100*std::max(x,y)+41*std::min(x,y);};
 using Q=std::pair<int,int>;std::priority_queue<Q,std::vector<Q>,std::greater<Q>> q;
 q.emplace(heur(start),start);cost[start]=0;parents[start]=start;
 while(!q.empty()){auto [cc,i]=q.top();q.pop();if(cc!=cost[i]+heur(i))continue;if(i==end)break;
  auto a=point(i);for(int d=0;d<8;++d){int xx=i%w+dx[d],yy=i/w+dy[d];if(xx<=0||yy<=0||xx>=w||yy>=h)continue;
   int j=yy*w+xx;auto b=point(j);if(!g.floor(xx/2,yy/2)||getclear(j)<radius+0.015)continue;
   bool ok=true;int tilt=0,oh=0;
   for(double t:{.001,.249,.501,.751,.999}){
    double x=a[0]+(b[0]-a[0])*t,y=a[1]+(b[1]-a[1])*t;int nx=std::floor(x),ny=std::floor(y);
    if(!g.floor(nx,ny)||g.clearance(x,y)<radius+.008){ok=false;break;}
    bool layer=(*g.over)[ny*g.w+nx];if(layer){if(avoid_layers){ok=false;break;}oh+=1;}
    else{auto dgrad=grad(x,y);double ss=dgrad[0]*dgrad[0]+dgrad[1]*dgrad[1];
     if(ss>1.000000000001 && dgrad[0]*(b[0]-a[0])+dgrad[1]*(b[1]-a[1])>1e-12){ok=false;break;}tilt+=int(18*std::min(ss,4.));}
   }
   if(!ok)continue;int trial=cost[i]+(d<4?100:141)+tilt+25*oh+int(36*std::max(0.f,1.f-getclear(j)));
   if(trial<cost[j]){cost[j]=trial;parents[j]=i;q.emplace(trial+heur(j),j);}
  }
 }
 if(parents[end]<0)return{};std::vector<P> path;for(int i=end;i!=start;i=parents[i]){auto p=point(i);p[2]=g.z(int(p[1])*g.w+int(p[0]),true);path.push_back(p);}
 auto p=point(start);p[2]=g.z(g.spawn,true);path.push_back(p);std::reverse(path.begin(),path.end());return path;
}
inline Result follow_fine(D4Sim3DEnv*e,uint64_t seed,const Grid&g,std::vector<P> way,bool traces){
 Result r;r.way=std::move(way);if(r.way.empty()||d4_sim3d_env_reset(e,seed,nullptr,0)!=D4_OK)return r;
 D4Sim3DTruthState t{};pose(e,t);if(traces)r.trace.push_back({t.player_xyz[0],t.player_xyz[1],t.player_xyz[2]});
 for(int k=1;k<int(r.way.size());++k){P a=r.way[k-1],b=r.way[k];const int aa=int(a[1])*g.w+int(a[0]),bb=int(b[1])*g.w+int(b[0]);bool seam=g.owner[aa]!=g.owner[bb];r.attempted+=seam;bool arrived=false;Mark f;f.a=aa;f.b=bb;int stalled=0;
  for(int j=0;j<28;++j){double ax=b[0]-t.player_xyz[0],ay=b[1]-t.player_xyz[1],dist=std::hypot(ax,ay);if(dist<=.035){arrived=true;break;}D4Sim3DAction act{};act.kind=D4_MOVE_VELOCITY_XY;act.dt_ns=45000000;act.u=ax*std::min(3.5/dist,1/.045);act.v=ay*std::min(3.5/dist,1/.045);
   const auto px=t.player_xyz[0],py=t.player_xyz[1];if(traces)r.commands.push_back(act);if(d4_sim3d_env_step(e,&act)!=D4_OK)break;++r.steps;D4Sim3DStepReport q{};d4_sim3d_env_get_last_report(e,&q);pose(e,t);
   r.collisions+=bool(q.collided);if(q.collided&&f.first_kind==0){f.first_kind=d4::geom3d::exp014_contact.kind;f.exact=d4::geom3d::exp014_contact;}if(std::hypot(px-t.player_xyz[0],py-t.player_xyz[1])<.001)++stalled;
   double vx=b[0]-a[0],vy=b[1]-a[1],projection=std::clamp(((t.player_xyz[0]-a[0])*vx+(t.player_xyz[1]-a[1])*vy)/(vx*vx+vy*vy),0.,1.);
   r.max_error=std::max(r.max_error,std::hypot(t.player_xyz[0]-a[0]-projection*vx,t.player_xyz[1]-a[1]-projection*vy));if(traces)r.trace.push_back({t.player_xyz[0],t.player_xyz[1],t.player_xyz[2]});
  }
  r.min_clear=std::min(r.min_clear,g.clearance(t.player_xyz[0],t.player_xyz[1]));
  if(!arrived){r.stuck=stalled*.045;f.x=t.player_xyz[0];f.y=t.player_xyz[1];f.z=t.player_xyz[2];f.sid=t.active_surface_id;r.failure=f;break;}
  r.seams+=seam;if(k==int(r.way.size()-1))r.done=true;
 }
 r.seconds=double(t.time_ns)/1e9;return r;
}
struct Pair{Result base,improved,tp;int rejected=0,predicted_contacts=0;};
inline Pair compare(const Grid&g,uint64_t seed,bool traces,bool tp=true,int opt=0){
 using Scene=std::unique_ptr<D4Sim3DScene,decltype(&d4_sim3d_scene_destroy)>;using Env=std::unique_ptr<D4Sim3DEnv,decltype(&d4_sim3d_env_destroy)>;
 auto desc=g.d;std::vector<float> flat(desc.vertex_count);std::vector<uint8_t> mask;std::vector<D4Sim3DSpan> overlay_spans;
 if(opt==4){desc.heights_f32=flat.data();}
 if(opt==5){mask.assign(desc.cell_flags,desc.cell_flags+desc.cell_count);for(auto& f:mask)f&=~uint8_t(D4_CELL_MULTILAYER);desc.cell_flags=mask.data();desc.spans=nullptr;desc.span_count=0;}
 if(opt==6){desc.actors=nullptr;desc.actor_count=0;}
 // Same-map diagnostic intervention: smooth only vertices touching different placed tiles.
 // Keep path, cell masks, calibration and native C ABI fixed. Not a production geometry change.
 if(opt==7){
  flat.assign(desc.heights_f32,desc.heights_f32+desc.vertex_count);
  for(int y=1;y<g.h;++y)for(int x=1;x<g.w;++x){int s=(y-1)*g.w+x-1;
   int q[]={s,s+1,s+g.w,s+g.w+1};bool joint=false;
   for(int a:q)for(int b:q)if(g.owner[a]>=0&&g.owner[b]>=0&&g.owner[a]!=g.owner[b]&&desc.walkable[a]&&desc.walkable[b])joint=true;
   int j=y*(g.w+1)+x;
   if(joint)flat[j]=.25f*(desc.heights_f32[j-1]+desc.heights_f32[j+1]+desc.heights_f32[j-(g.w+1)]+desc.heights_f32[j+g.w+1]);
  }desc.heights_f32=flat.data();
 }
 // Diagnostic positive candidate only: current EXP-012/013 descriptor supplies lower span only.
 // Give each sparse column the heightfield-interpolated upper support ID 0. This is not raw
 // source geometry; it is an intervention, and never affects opt 0 or the production generator.
 if(opt==8){for(unsigned i=0;i<desc.span_count;++i){const auto&v=desc.spans[i];overlay_spans.push_back(v);
    if(i+1==desc.span_count||desc.spans[i+1].cell!=v.cell){const double z=g.z(v.cell,true);
     if(z>v.z_max+.05)overlay_spans.push_back({v.cell,0,D4_SURFACE_WALKABLE,z-.05,z});}}
   desc.spans=overlay_spans.data();desc.span_count=overlay_spans.size();
 }
 Scene sc(d4_sim3d_scene_create(&desc),d4_sim3d_scene_destroy);D4Sim3DCalibration cal{};d4_sim3d_calibration_real_v1(&cal);if(opt==1)cal.player_radius=.25;if(opt==2)cal.max_slope_radians=1.40;if(opt==3){cal.max_step_up=3;cal.max_step_down=4;}
 Env e(sc?d4_sim3d_env_create(sc.get(),&cal,seed):nullptr,d4_sim3d_env_destroy);
 Pair p;if(!e)return p;
 auto path=plan(g,{},false,cal.player_radius);
 p.base=follow(e.get(),seed,g,path,traces);if(opt)return p;
 if(tp)p.tp=follow(e.get(),seed,g,path,traces,true);
 p.improved=p.base;if(p.base.done)return p;
 // Candidate work is recorded as such. Original plan, contact and trajectory are never overwritten.
 std::set<Edge> forbidden; Result bad=p.base;
 for(int try_count=0;try_count<6;++try_count){
  if(bad.failure.a<0||!forbidden.emplace(bad.failure.a,bad.failure.b).second)break;
  auto q=plan(g,forbidden,true,cal.player_radius);if(q.empty())break;
  ++p.rejected;p.predicted_contacts+=bad.collisions;
  bad=follow(e.get(),seed,g,std::move(q),traces);
  p.improved=bad;
  if(bad.done)break;
 }
 if(!p.improved.done)for(bool avoid_layers:{true,false}){
  auto way=fine_plan(g,cal.player_radius,avoid_layers);if(way.empty())continue;
  p.predicted_contacts+=p.improved.collisions;++p.rejected;
  auto candidate=follow_fine(e.get(),seed,g,std::move(way),traces);
  if(candidate.done){p.improved=std::move(candidate);break;}
  p.predicted_contacts+=candidate.collisions;
 }
 p.improved.replans=p.rejected;return p;
}
}
