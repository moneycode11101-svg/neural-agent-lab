#include "d4_exp013.hpp"
#include "d4_baal_generator.hpp"
#include <chrono>
#include <iostream>
#include <sys/resource.h>
template<class A> void run(A&b,int f){
 auto d=b.desc();auto s=d4_sim3d_scene_create(&d);D4Sim3DCalibration c{};d4_sim3d_calibration_real_v1(&c);auto e=s?d4_sim3d_env_create(s,&c,7):nullptr; if(!e)throw std::runtime_error("bad benchmark scene");
 D4Sim3DAction a{};a.dt_ns=16666667;constexpr unsigned warm=50000,trial=250000;
 for(unsigned i=0;i<warm;++i)if(d4_sim3d_env_step(e,&a)!=D4_OK)throw std::runtime_error("warm step");
 double times[5];
 for(int k=0;k<5;++k){auto start=std::chrono::steady_clock::now();for(unsigned i=0;i<trial;++i)if(d4_sim3d_env_step(e,&a)!=D4_OK)throw std::runtime_error("timed step");times[k]=trial/std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();}
 std::sort(times,times+5);rusage stat{};getrusage(RUSAGE_SELF,&stat);
 std::cout<<"floor="<<f<<" seed=7 SPS_median="<<int(times[2])<<" range="<<int(times[0])<<":"<<int(times[4])<<" process_peak_rss_bytes="<<stat.ru_maxrss<<" scene_cells="<<d.cell_count<<" height_vertices="<<d.vertex_count<<" spans="<<d.span_count<<"\n";
 d4_sim3d_env_destroy(e);d4_sim3d_scene_destroy(s);
}
int main(int argc,char**argv){if(argc!=4)return 2;int f=atoi(argv[2]);if(std::string(argv[1])=="12"){auto db=d4baal::read_bank(argv[3]);auto m=d4baal::make(db,f,7);run(m,f);}else{auto db=d4exp13::load(argv[3]);auto m=d4exp13::make(db,f,7);run(m,f);}}
