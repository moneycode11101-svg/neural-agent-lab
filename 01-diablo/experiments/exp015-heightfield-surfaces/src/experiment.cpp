#include "exp015.hpp"
#include <iostream>
#include <iomanip>
using namespace d4exp14;
extern "C" int x15_set_initial_pose(D4Sim3DEnv*,const D4Sim3DTruthState*);
struct Id{int ver,floor;uint64_t seed;};
const Id frozen[]={{12,1,14},{12,1,16},{12,1,1014},{12,1,1015},{13,1,2002},{13,1,2004},{13,1,2005},{13,1,2021},{13,1,2028},{13,1,2061},{13,1,2081},{13,1,2090},{13,1,2098},{13,3,2082}};
template<class M> void run(M&m,Id id){auto s=exp015::source(m);auto d=m.desc();Grid g(d,m.over);g.owner=s.owner;
 D4Sim3DCalibration cal{};d4_sim3d_calibration_real_v1(&cal);auto path=plan(g,{},false,cal.player_radius);
 auto*sc=d4_sim3d_scene_create(&d);auto*env=d4_sim3d_env_create(sc,&cal,id.seed);if(!sc||!env)throw std::runtime_error("invalid baseline scene");auto base=follow(env,id.seed,g,path,true);D4Sim3DTruthState init{};d4_sim3d_env_reset(env,id.seed,nullptr,0);pose(env,init);d4_sim3d_env_destroy(env);d4_sim3d_scene_destroy(sc);
 for(int mode=0;mode<4;++mode){exp015::Converted c(d,s,mode);Grid q(c.d,m.over);q.owner=s.owner;sc=d4_sim3d_scene_create(&c.d);env=d4_sim3d_env_create(sc,&cal,id.seed);
 if(!sc||!env)throw std::runtime_error("invalid candidate scene");
 auto start=std::chrono::steady_clock::now();auto fixed=follow(env,id.seed,q,path,false);auto replan=follow(env,id.seed,q,plan(q,{},false,cal.player_radius),false);auto tp=follow(env,id.seed,q,path,false,true);
 d4_sim3d_env_reset(env,id.seed,nullptr,0);D4Sim3DTruthState t{};pose(env,t);double initdz=t.player_xyz[2]-init.player_xyz[2];if(x15_set_initial_pose(env,&init)!=D4_OK)throw std::runtime_error("cannot fix initial pose");
 double maxdiv=0;int collisions=0;auto ps=std::chrono::steady_clock::now();size_t j=0;
 for(auto&a:base.commands){d4::geom3d::exp014_contact={};d4_sim3d_env_step(env,&a);pose(env,t);collisions+=d4::geom3d::exp014_contact.count;++j;if(j<base.trace.size())maxdiv=std::max(maxdiv,std::hypot(t.player_xyz[0]-base.trace[j][0],t.player_xyz[1]-base.trace[j][1]));}
 double physics_s=std::chrono::duration<double>(std::chrono::steady_clock::now()-ps).count();double wall=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();auto err=exp015::errors(c.d,s);auto inherited=compare(q,id.seed,false);
 std::cout<<id.ver<<','<<id.floor<<','<<id.seed<<','<<std::hex<<m.hash()<<std::dec<<','<<char('A'+mode)<<','<<fixed.done<<','<<replan.done<<','<<tp.done<<','<<fixed.failure.first_kind<<','<<fixed.collisions<<','<<fixed.stuck<<','<<fixed.seams<<','<<fixed.attempted<<','<<err.rmse<<','<<err.max<<','<<err.steep<<','<<base.commands.size()<<','<<maxdiv<<','<<collisions<<','<<initdz<<','<<physics_s<<','<<wall<<','<<inherited.improved.done<<','<<inherited.tp.done<<'\n';
 d4_sim3d_env_destroy(env);d4_sim3d_scene_destroy(sc);
 }
}
int main(int argc,char**argv){if(argc<4)return 1;auto old=d4baal::read_bank(argv[1]);auto b=d4exp13::load(argv[2]);std::cout<<std::setprecision(12)<<"version,floor,seed,baseline_hash,variant,fixed_route_done,replanned_done,tp_done,first_reject,collisions,stuck_s,seams,attempted_seams,source_center_rmse,source_center_max,over45deg_cells,replayed_commands,xy_max_divergence,replay_contacts,initial_z_change,physics_replay_s,total_eval_s,exp014_controller_done,exp014_tp_done\n";if(std::string(argv[3])=="frozen"){for(auto i:frozen){if(i.ver==12){auto m=d4baal::make(old,i.floor,i.seed);run(m,i);}else{auto m=d4exp13::make(b,i.floor,i.seed);run(m,i);}}}else{int start=atoi(argv[3]);for(int f:{1,3})for(int seed=start;seed<start+200;++seed){auto m=d4exp13::make(b,f,seed);run(m,{13,f,uint64_t(seed)});}}}
