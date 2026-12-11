#include "d4_exp013.hpp"
#include <chrono>
#include <iostream>
#include <memory>
#include <set>
#include <thread>
using namespace d4exp13;
struct Report{int done=0,collide=0,untracked=0,reset=0,sa=0,sp=0;};
static bool walkit(const Map&m,Report&r,int ab=0){
 auto d=m.desc();std::unique_ptr<D4Sim3DScene,decltype(&d4_sim3d_scene_destroy)> sc(d4_sim3d_scene_create(&d),d4_sim3d_scene_destroy);D4Sim3DCalibration cal{};d4_sim3d_calibration_real_v1(&cal);if(ab==1)cal.player_radius=.25;
 std::unique_ptr<D4Sim3DEnv,decltype(&d4_sim3d_env_destroy)> en(sc?d4_sim3d_env_create(sc.get(),&cal,m.seed):nullptr,d4_sim3d_env_destroy);if(!en){++r.reset;return false;}
 int w=m.w,h=m.h;std::vector<int> prev(w*h,-1),dist(w*h,INT32_MAX),owner(w*h,-1);for(int i=0;i<int(m.tiles.size());++i){auto&p=m.tiles[i];for(int y=0;y<p.t->h;++y)for(int x=0;x<p.t->w;++x)owner[(p.y+y)*w+p.x+x]=i;}
 using Q=std::pair<int,int>;std::priority_queue<Q,std::vector<Q>,std::greater<Q>> q;dist[m.spawn]=0;prev[m.spawn]=m.spawn;q.emplace(0,m.spawn);
 auto z=[&](int i){int x=i%w,y=i/w;return .25*(m.verts[y*(w+1)+x]+m.verts[y*(w+1)+x+1]+m.verts[(y+1)*(w+1)+x]+m.verts[(y+1)*(w+1)+x+1]);};
 while(!q.empty()){auto [cost,i]=q.top();q.pop();if(cost!=dist[i])continue;if(i==m.exit)break;for(int d=0;d<4;++d){int x=i%w+dx[d],y=i/w+dy[d];if(x<0||x>=w||y<0||y>=h)continue;int j=y*w+x;if(!m.walk[j])continue;
 int wall=0;for(int yy=y-1;yy<=y+1;++yy)for(int xx=x-1;xx<=x+1;++xx)if(xx<0||xx>=w||yy<0||yy>=h||!m.walk[yy*w+xx])++wall;
 int weight=100+60*wall+int(210*std::abs(z(i)-z(j)))+(m.over[j]?200:0);if(cost+weight<dist[j]){dist[j]=cost+weight;prev[j]=i;q.emplace(dist[j],j);}
 }}
 if(prev[m.exit]<0){++r.untracked;return false;}std::vector<int> route;for(int i=m.exit;i!=m.spawn;i=prev[i])route.push_back(i);route.push_back(m.spawn);std::reverse(route.begin(),route.end());
 for(int i=1;i<int(route.size());++i){int j=route[i];bool seam=owner[j]!=owner[route[i-1]];r.sa+=seam;double xx=j%w+.5,yy=j/w+.5;bool arrived=false,hit=false;
 for(int run=0;run<28;++run){D4Sim3DTruthState t{};d4_sim3d_env_get_truth(en.get(),&t);double ax=xx-t.player_xyz[0],ay=yy-t.player_xyz[1],d=std::hypot(ax,ay);
 if(d<=.035){arrived=true;break;}D4Sim3DAction a{};a.kind=D4_MOVE_VELOCITY_XY;a.dt_ns=45000000;a.u=ax*std::min(3.5/d,1/.045);a.v=ay*std::min(3.5/d,1/.045);if(d4_sim3d_env_step(en.get(),&a)!=D4_OK)break;D4Sim3DStepReport b{};d4_sim3d_env_get_last_report(en.get(),&b);hit|=b.collided;
 }if(!arrived){if(hit)++r.collide;else ++r.untracked;return false;}r.sp+=seam;
 }
 ++r.done;return true;
}
#ifdef EXP013_PROBE
int main(int argc,char**argv){
 if(argc<2)return 2;Bank b=load(argv[1]);std::string mode=(argc>=3?argv[2]:"grid");unsigned count=(argc>=4?atoi(argv[3]):1000);
 if(mode=="walk"){for(int f:{1,3}){Report r;int gen_failed=0;for(uint64_t i=2000;i<2000+count;++i)try{auto m=make(b,f,i);if(!walkit(m,r))std::cout<<"walk_fail floor="<<f<<" seed="<<i<<"\n";}catch(const std::exception&e){++gen_failed;std::cout<<"gen_fail "<<f<<" "<<i<<" "<<e.what()<<"\n";}
 std::cout<<"WALK "<<f<<" "<<r.done<<"/"<<count<<" collision="<<r.collide<<" other="<<r.untracked<<" reset="<<r.reset<<" generation_fail="<<gen_failed<<" seams="<<r.sp<<"/"<<r.sa<<"\n";}return 0;}
 if(mode=="diagnostic"){for(uint64_t s:{14,16,1014,1015}){auto m=make(b,1,s);Report a,r;walkit(m,a);walkit(m,r,1);std::cout<<"EXP013_NEW_TOPOLOGY seed="<<s<<" full_radius="<<a.done<<" small_radius="<<r.done<<" hash="<<m.hash()<<"\n";}return 0;}
 for(int f:{1,3}){std::vector<uint64_t> serial(count),par(count);unsigned big=0,loops=0,branches=0,dead=0,main=0,poi=0,api=0,genfail=0;size_t maxcells=0,walkcells=0;std::set<uint64_t> u;auto start=std::chrono::steady_clock::now();
 for(unsigned i=0;i<count;++i){try{auto m=make(b,f,i);serial[i]=m.hash();u.insert(serial[i]);for(int j=0;j<(int)m.tiles.size();++j)for(int k=0;k<j;++k)if(overlap(m.tiles[j],m.tiles[k]))return 3;
 big+=std::any_of(m.tiles.begin(),m.tiles.end(),[](auto&p){return p.t->w*p.t->h>1024;});loops+=m.loops;branches+=m.branches;dead+=m.dead;main+=m.main;poi+=m.poi;maxcells=std::max(maxcells,m.walk.size());walkcells+=std::count(m.walk.begin(),m.walk.end(),1);
 auto d=m.desc();auto sc=d4_sim3d_scene_create(&d);D4Sim3DCalibration c{};d4_sim3d_calibration_real_v1(&c);auto en=sc?d4_sim3d_env_create(sc,&c,i):nullptr; D4Sim3DAction a{};a.dt_ns=16000000;if(en&&d4_sim3d_env_step(en,&a)==D4_OK)++api;if(en)d4_sim3d_env_destroy(en);if(sc)d4_sim3d_scene_destroy(sc);
 }catch(const std::exception&e){++genfail;if(genfail<=3)std::cerr<<f<<":"<<i<<" "<<e.what()<<"\n";}}
 double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
 std::vector<std::thread> ts;for(int t=0;t<4;++t)ts.emplace_back([&,t]{for(unsigned i=t;i<count;i+=4)try{par[i]=make(b,f,i).hash();}catch(...){}});for(auto&t:ts)t.join();
 std::cout<<"GRID floor="<<f<<" unique="<<u.size()<<"/"<<count<<" native="<<api<<"/"<<count<<" variable_footprint="<<big<<" gen_fail="<<genfail<<" bit_equal="<<std::equal(serial.begin(),serial.end(),par.begin())<<" main_edges="<<main<<" branches="<<branches<<" loops="<<loops<<" deadend="<<dead<<" POI="<<poi<<" max_grid_cells="<<maxcells<<" summed_walk_cells="<<walkcells<<" serial_s="<<seconds<<std::endl;
 if(api!=count||u.size()!=count||par!=serial)return 4;
 }return 0;}
#endif
