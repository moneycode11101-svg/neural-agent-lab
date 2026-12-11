#include "exp015.hpp"
#include <iostream>
#include <cmath>
using namespace d4::geom3d;
int main(){int pass=0,total=0;auto check=[&](const char*n,bool ok){++total;pass+=ok;std::cout<<n<<','<<(ok?"PASS":"FAIL")<<'\n';};
 const int n=8;std::vector<float> z(81);std::vector<uint8_t>w(64,1),f(64,1),o(64,0);HeightfieldView h;h.cols=h.rows=n;h.cell_size=1;h.vertex_heights_f32=z.data();h.walkable=w.data();h.cell_flags=f.data();
 check("flat_height_normal",h.height(3.2,2.7)==0&&h.triangle_gradient(3.2,2.7).length_squared()==0);
 for(int y=0;y<=n;++y)for(int x=0;x<=n;++x)z[y*9+x]=.25f*x+.125f*y;
 auto gr=h.triangle_gradient(3.2,2.7);check("continuous_ramp",std::abs(h.height(3.2,2.7)-1.1375)<1e-9&&gr.x==.25&&gr.y==.125);
 for(int y=0;y<=n;++y)for(int x=0;x<=n;++x)z[y*9+x]=2*x;check("steep_ramp",h.triangle_gradient(3.2,2.7).x==2);
 for(int y=0;y<=n;++y)for(int x=0;x<=n;++x)z[y*9+x]=float(x/2);check("staircase_plateau",h.height(2.1,3.2)==1&&h.height(4.1,3.2)==2);
 for(int y=0;y<=n;++y)for(int x=0;x<=n;++x)z[y*9+x]=x<4?0:10;check("cliff_preserved",h.height(2.5,2.5)==0&&h.height(4.5,2.5)==10&&h.triangle_gradient(3.5,2.2).x==10);
 std::vector<SparseColumn> columns(1);columns[0]={0,2,0};std::vector<VerticalInterval> iv={{-1,0,SURFACE_WALKABLE,2},{3,4,SURFACE_WALKABLE,3}};std::vector<uint32_t> indices(64,0);std::fill(o.begin(),o.end(),1);OverhangView view{o.data(),columns.data(),iv.data(),indices.data(),1,2};h.overhang_view=&view;
 double out=999;uint32_t sid=999;auto support=[&](uint32_t s,double zz,double ph){return h.resolve_overhang_support(3,3,s,zz,.5,.5,ph,.1,out,sid);};
 check("bridge_lower_support",support(2,0,1.8)&&sid==2&&out==0);
 check("bridge_upper_support",support(3,4,1.8)&&sid==3&&out==4);
 iv[1].z_min=1.5;check("low_ceiling_rejected",!support(2,0,1.8));iv[1].z_min=3;
 check("multilayer_no_teleport_between_floors",!support(3,2,1.8));
 iv[1]={.2,.4,SURFACE_WALKABLE,3};iv[0]={-1,0,0,2};check("valid_surface_transition",support(2,0,1.8)&&sid==3&&out==.4);
 iv[1].z_max=.8;check("step_height_enforced",!support(2,0,1.8));
 // Exact obstacle-distance contract used by the unchanged planner.
 D4Sim3DSceneDesc d{};d.cols=d.rows=n;d.cell_count=64;d.heights_f32=z.data();d.walkable=w.data();d.spawn[0]=d.spawn[1]=2.5;d.exit_xy[0]=d.exit_xy[1]=5.5;
 std::fill(w.begin(),w.end(),0);for(int y=0;y<n;++y)w[y*n+3]=1;d4exp14::Grid grid(d,o);check("narrow_corridor_clearance",std::abs(grid.clearance(3.5,3.5)-.5)<1e-12&&grid.clearance(3.2,3.5)<.45);
 // Triangle raycast exact analytic intersection, independent of terrain sampling.
 Ray ray;ray.origin={.25,.25,3};ray.direction={0,0,-1};RayHit hit;check("raycast_flat_triangle",HeightfieldView::triangle_hit(ray,{0,0,0},{1,0,0},{0,1,0},0,10,hit)&&std::abs(hit.t-3)<1e-12);
 std::cout<<"SUMMARY,"<<pass<<'/'<<total<<'\n';return pass==total?0:1;
}
