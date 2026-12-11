"""Apply read-only telemetry changes to a copy of the original engine, not to production."""
import pathlib,shutil,sys
src,dst=map(pathlib.Path,sys.argv[1:]);dst.mkdir(parents=True,exist_ok=True)
def one(s,a,b):
 if s.count(a)!=1:raise ValueError(a[:90])
 return s.replace(a,b)
for n in ['d4_sim3d.h','d4_sim3d.cpp','d4_geom3d.hpp']:shutil.copyfile(src/n,dst/n)
p=dst/'d4_geom3d.hpp';s=p.read_text()
s=one(s,'namespace d4::geom3d {','''namespace d4::geom3d {
struct Exp014Contact { int kind=0,ix=-1,iy=-1,actor=-1,count=0;double x=0,y=0,z=0,nx=0,ny=0,t=0; };
inline thread_local Exp014Contact exp014_contact;
inline void exp014_record(int kind,int ix,int iy,int actor,double x,double y,double z,double nx,double ny,double t) noexcept {
 auto &c=exp014_contact;if (!c.count) c={kind,ix,iy,actor,1,x,y,z,nx,ny,t};else ++c.count;
}''')
i=s.index('    bool first_swept_collision(');j=s.index('    void step_walk(',i);w=s[i:j]
w=w.replace('out = SweepHit{s0, -seg_dp.unit()};','out = SweepHit{s0, -seg_dp.unit()};\n                            exp014_record(5,mx,my,-1,a_xy.x,a_xy.y,seg_z,out.normal_xy.x,out.normal_xy.y,s0);',2)
for name in ['-grad.unit()','grad.unit()']:
 w=one(w,'out = SweepHit{s0, '+name+'};','out = SweepHit{s0, '+name+'};\n                            exp014_record(4,mx,my,-1,a_xy.x,a_xy.y,seg_z,out.normal_xy.x,out.normal_xy.y,s0);')
w=one(w,'Vec2 best_normal = Vec2::zero();','Vec2 best_normal = Vec2::zero();\n            int cause=3, hit_x=-1, hit_y=-1, hit_actor=-1;')
w=one(w,'best_normal = hit.normal_xy;\n                        }','best_normal = hit.normal_xy; cause=1; hit_x=ix; hit_y=iy;\n                        }')
w=one(w,'best_normal = hit.normal_xy;\n                }','best_normal = hit.normal_xy; cause=2; hit_actor=int(ai);hit_x=hit_y=-1;\n                }')
w=one(w,'out = SweepHit{global_t, best_normal};','out = SweepHit{global_t, best_normal};\n                const auto p=a_xy+(b_xy-a_xy)*best_local_t;\n                exp014_record(cause,hit_x,hit_y,hit_actor,p.x,p.y,a_z+(b_z-a_z)*best_local_t,best_normal.x,best_normal.y,global_t);')
p.write_text(s[:i]+w+s[j:])
p=dst/'d4_sim3d.cpp';s=p.read_text()
s=one(s,'int rc=e->validate(*a); if (!rc) e->step(*a); return rc;','g::exp014_contact={}; int rc=e->validate(*a); if (!rc) e->step(*a); return rc;')
s=one(s,'sim.player=old; sim.active_surface_id=sid; sim.has_walk_target=had_target;','''g::exp014_record(6,-1,-1,-1,sim.player.x,sim.player.y,sim.player.z,0,0,0);
                sim.player=old; sim.active_surface_id=sid; sim.has_walk_target=had_target;''')
s+='''\nextern "C" int x14_world_to_content(D4Sim3DEnv*e,double x,double y,double z,double*uv){
 if(!e||!uv)return 0;const auto c=e->camera();const auto p=g::Vec3{x,y,z}-c.position;const double d=c.forward.dot(p);if(d<=c.near_depth)return 0;
 uv[0]=c.params.principal_u + c.right.dot(p)/(2*c.tan_half_x*d);
 uv[1]=c.params.principal_v - c.up.dot(p)/(2*c.tan_half_y*d);
 return uv[0]>=0&&uv[0]<=1&&uv[1]>=0&&uv[1]<=1;
}
''';p.write_text(s)
