#include "d4_geom3d.hpp"
using namespace d4::geom3d;
struct Studio {
  HeightfieldView terrain;
  GeometrySim game;
  Vec2 start;
  double t=0;
  void reset(){ game.init(terrain,nullptr,0,SimRules{},start,PhysicsMode::Casc3D); t=0; }
};
extern "C" {
Studio* studio_new(int rows,int cols,double ox,double oy,double scale,
 const float* h,const uint8_t* w,double x,double y){
 auto* s=new Studio;
 auto& v=s->terrain;
 v.rows=rows; v.cols=cols; v.origin={ox,oy}; v.cell_size=scale;
 v.vertex_heights_f32=h; v.walkable=w; s->start={x,y}; s->reset();
 return s;
}
void studio_drop(Studio* s){delete s;}
void studio_reset(Studio* s){s->reset();}
void studio_pose(Studio* s,double* p){
 auto a=s->game.player; p[0]=a.x; p[1]=a.y; p[2]=a.z; p[3]=s->t;
}
int studio_step(Studio* s,double x,double y,int tp){
 auto& game=s->game; auto before=game.player; const Vec2 raw{x,y};
 double n=raw.length();
 s->t+=0.1;
 if(n<1e-8) return tp ? 3 : 0;
 if(!tp) {
   game.step_walk(0.1,true,raw*(3.5/std::max(1.0,n)));
   return (game.player.xy()-before.xy()).length() < 1e-8 ? 1 : 0;
 }
 const Vec2 target=before.xy()+raw*(std::clamp(n*4.0,1.25,6.5)/n);
 Camera c; Vec2 uv;
 if(!c.build(before,CameraParams::make_default(Observer::Throne)) ||
    !c.project({target.x,target.y,s->terrain.height(target.x,target.y)},uv)) return 3;
 return game.teleport(uv.x,uv.y,c).kind==TeleportOutcomeKind::Landed ? 2 : 3;
}
}
