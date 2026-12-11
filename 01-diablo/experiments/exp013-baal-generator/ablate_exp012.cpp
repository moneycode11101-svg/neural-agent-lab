#include "d4_baal_generator.hpp"
#include <iostream>
#include <memory>
using namespace d4baal;
int main(int argc,char**argv){if(argc<2||argc>4)return 1; bool safe=argc>=3; unsigned first=argc==4?1000:0; auto b=read_bank(argv[1]);for(int floor:{1,3}){int native=0,collided=0,diverged=0,reset_fail=0,seam_attempts=0,seam_pass=0;for(unsigned seed=first;seed<first+20;++seed){
 auto m=make(b,floor,seed);std::vector<int> prev(W*W,-1),dist(W*W,INT32_MAX);using Q=std::pair<int,int>;std::priority_queue<Q,std::vector<Q>,std::greater<Q>> q;std::queue<Q> bfs;auto push=[&](int c,int i){if(safe)q.emplace(c,i);else bfs.emplace(c,i);};dist[m.spawn]=0;prev[m.spawn]=m.spawn;push(0,m.spawn);
 auto z=[&](int i){int x=i%W,y=i/W;return .25*(m.verts[y*(W+1)+x]+m.verts[y*(W+1)+x+1]+m.verts[(y+1)*(W+1)+x]+m.verts[(y+1)*(W+1)+x+1]);};
 while(safe?!q.empty():!bfs.empty()){auto [cost,i]=safe?q.top():bfs.front();if(safe)q.pop();else bfs.pop();if(cost!=dist[i])continue;if(i==m.exit)break;for(int d=0;d<4;++d){int x=i%W+dx[d],y=i/W+dy[d];if(x<0||x>=W||y<0||y>=W)continue;int j=y*W+x;if(!m.walk[j])continue;int weight=100;
  if(safe){int wall=0;for(int y2=y-1;y2<=y+1;++y2)for(int x2=x-1;x2<=x+1;++x2)if(x2<0||x2>=W||y2<0||y2>=W||!m.walk[y2*W+x2])++wall;weight+=60*wall+int(210*std::abs(z(i)-z(j)))+(m.over[j]?200:0);}
  if(cost+weight<dist[j]){dist[j]=cost+weight;prev[j]=i;push(dist[j],j);}
 }}
 std::vector<int> path;for(int i=m.exit;i!=m.spawn;i=prev[i])path.push_back(i);path.push_back(m.spawn);std::reverse(path.begin(),path.end());
 auto d=m.desc(); std::vector<float> flat(m.verts.size());std::vector<uint8_t> stripped=m.flags;
 const std::string ab=std::getenv("D4_ABLATION")?std::getenv("D4_ABLATION"):"baseline";
 if(ab=="flat")d.heights_f32=flat.data();
 if(ab=="layers"){for(auto&f:stripped)f&=~uint8_t(D4_CELL_MULTILAYER);d.cell_flags=stripped.data();d.span_count=0;d.spans=nullptr;}
 d.goal_mask=0;if(ab!="actors")d.goal_mask=3;else{d.actor_count=0;d.actors=nullptr;}std::unique_ptr<D4Sim3DScene,decltype(&d4_sim3d_scene_destroy)> s(d4_sim3d_scene_create(&d),d4_sim3d_scene_destroy);D4Sim3DCalibration cal{};d4_sim3d_calibration_real_v1(&cal);
 if(ab=="radius")cal.player_radius=.25;
 if(ab=="slope")cal.max_slope_radians=1.40;
 if(ab=="step"){cal.max_step_up=3;cal.max_step_down=4;}
 std::unique_ptr<D4Sim3DEnv,decltype(&d4_sim3d_env_destroy)> e(s?d4_sim3d_env_create(s.get(),&cal,seed):nullptr,d4_sim3d_env_destroy);if(!e){++reset_fail;continue;}
 bool good=true;for(unsigned i=1;i<path.size();++i){int last=path[i-1],next=path[i];bool seam=(last%W/N!=next%W/N||last/W/N!=next/W/N);seam_attempts+=seam;D4Sim3DTruthState t{};d4_sim3d_env_get_truth(e.get(),&t);
 double x=next%W+.5,y=next/W+.5;D4Sim3DAction a{};a.kind=D4_MOVE_VELOCITY_XY;a.dt_ns=285714286;a.u=(x-t.player_xyz[0])*3.5;a.v=(y-t.player_xyz[1])*3.5;
 a.dt_ns=45000000; bool hit=false;int rc=D4_OK;bool arrived=false;
 for(int step=0;step<28;++step){double xx=x-t.player_xyz[0],yy=y-t.player_xyz[1],dist=std::hypot(xx,yy);if(dist<=.035){arrived=true;break;}
  a.u=xx*std::min(3.5/dist,1/.045);a.v=yy*std::min(3.5/dist,1/.045);
  D4Sim3DStepReport r{};rc=d4_sim3d_env_step(e.get(),&a);d4_sim3d_env_get_last_report(e.get(),&r);d4_sim3d_env_get_truth(e.get(),&t);hit|=bool(r.collided);if(rc!=D4_OK)break;}
 if(rc!=D4_OK||!arrived){if(hit)++collided;else ++diverged;std::cout<<"FAIL floor="<<floor<<" seed="<<seed<<" last="<<last<<" next="<<next<<" targetx="<<x<<" targety="<<y<<" seenx="<<t.player_xyz[0]<<" seeny="<<t.player_xyz[1]<<" surface="<<t.active_surface_id<<" seam="<<seam<<" collided="<<hit<<"\n";good=false;break;}
 seam_pass+=seam;
 }native+=good;
 }std::cout<<"first_seed="<<first<<" floor="<<floor<<(safe?" weighted_path_tracking=":" shortest_grid_path_tracking=")<<native<<"/20 collision_stops="<<collided<<" other_deviation_or_error="<<diverged<<" reset_failed="<<reset_fail<<" seams_reached="<<seam_pass<<"/"<<seam_attempts<<"\n";}}
