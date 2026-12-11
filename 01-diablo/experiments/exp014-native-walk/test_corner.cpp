#include "native_walk.hpp"
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace d4exp14;
void expect(bool b,const char*s){if(!b)throw std::runtime_error(s);}
int main(){
 constexpr int w=10;std::vector<float> z((w+1)*(w+1));std::vector<uint8_t> walk(w*w,1),over(w*w);
 for(int y=0;y<w;++y)if(y!=4)walk[y*w+5]=0;
 D4Sim3DSceneDesc d{};d.abi_version=D4_SIM3D_ABI_VERSION;d.struct_size=sizeof(d);d.cols=d.rows=w;d.cell_size=1;d.spawn[0]=2.5;d.spawn[1]=4.5;d.exit_xy[0]=8.5;d.exit_xy[1]=4.5;
 d.goal_mask=1;d.vertex_count=z.size();d.cell_count=walk.size();d.walkable=walk.data();d.heights_f32=z.data();
 auto*s=d4_sim3d_scene_create(&d);expect(s,"scene");
 auto across=[&](double radius){D4Sim3DCalibration c{};d4_sim3d_calibration_real_v1(&c);c.player_radius=radius;auto* e=d4_sim3d_env_create(s,&c,1);expect(e,"spawn");D4Sim3DAction a{};a.kind=D4_MOVE_VELOCITY_XY;a.u=3.5;a.dt_ns=1'500'000'000;
 expect(d4_sim3d_env_step(e,&a)==D4_OK,"step");D4Sim3DTruthState t{};pose(e,t);int contact=d4::geom3d::exp014_contact.kind;d4_sim3d_env_destroy(e);return std::pair<double,int>{t.player_xyz[0],contact};};
 auto p=across(.45),q=across(.55);expect(p.first>6.,"narrow cylinder traverses one-cell gap");expect(q.first<5.0&&q.second==1,"wide cylinder stops at wall");
 D4Sim3DCalibration c{};d4_sim3d_calibration_real_v1(&c);auto* e=d4_sim3d_env_create(s,&c,1);double sp[]={4.3,2.5};expect(d4_sim3d_env_reset(e,1,sp,0)==D4_OK,"corner spawn");
 D4Sim3DAction a{};a.kind=D4_MOVE_VELOCITY_XY;a.u=2.;a.v=1.2;a.dt_ns=700000000;
 expect(d4_sim3d_env_step(e,&a)==D4_OK,"diagonal step");D4Sim3DTruthState t{};pose(e,t);expect(t.player_xyz[0]<=4.550001&&t.player_xyz[1]>3.05,"slide along wall without swallow");expect(d4::geom3d::exp014_contact.kind==1,"wall provenance");
 double hit[2]={5.5,2.5};expect(d4_sim3d_env_reset(e,1,hit,0)==D4_INVALID,"no reset into wall");
 std::cout<<"one-cell gap x(r=.45)="<<p.first<<" x(r=.55)="<<q.first<<" corner x,y="<<t.player_xyz[0]<<","<<t.player_xyz[1]<<" sweep_kind="<<d4::geom3d::exp014_contact.kind<<"\n";
 d4_sim3d_env_destroy(e);d4_sim3d_scene_destroy(s);
}
