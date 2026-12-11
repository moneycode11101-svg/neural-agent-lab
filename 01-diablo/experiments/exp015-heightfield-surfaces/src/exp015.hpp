#pragma once
#include "native_walk.hpp"
#include "d4_exp013.hpp"
#include "d4_baal_generator.hpp"
namespace exp015 {
// Experimental conversions only. A never changes; no physics/calibration thresholds change.
struct Source {int w,h;std::vector<float> z,lo,hi;std::vector<int> owner;};
inline Source source(const d4exp13::Map&m){Source s{m.w,m.h};s.z.resize(m.w*m.h);s.lo=s.hi=s.z;s.owner.assign(m.w*m.h,-1);int id=0;for(auto&p:m.tiles){auto&t=*p.t;for(int y=0;y<t.h;++y)for(int x=0;x<t.w;++x){int i=(p.y+y)*m.w+p.x+x,j=y*t.w+x;s.z[i]=t.z[j];s.lo[i]=t.low[j];s.hi[i]=t.high[j];s.owner[i]=id;}++id;}return s;}
inline Source source(const d4baal::Map&m){Source s{160,160};s.z.resize(25600);s.lo=s.hi=s.z;s.owner.assign(25600,-1);int id=0;for(auto&p:m.tiles){auto&t=*p.tile;for(int y=0;y<32;++y)for(int x=0;x<32;++x){int i=(p.pos.second*32+y)*160+p.pos.first*32+x,j=y*32+x;s.z[i]=t.h[j];s.lo[i]=t.lower[j];s.hi[i]=t.upper[j];s.owner[i]=id;}++id;}return s;}
struct Converted {
 D4Sim3DSceneDesc d;std::vector<float> heights;std::vector<D4Sim3DSpan> spans;
 Converted(D4Sim3DSceneDesc a,const Source&s,int mode):d(a){
 heights.assign(a.heights_f32,a.heights_f32+a.vertex_count);if(a.span_count)spans.assign(a.spans,a.spans+a.span_count);
 if(mode&1){
 // Center-constrained diagonal reconstruction (experimental, not smoothing):
 // Project each native triangle-center residual onto its two diagonal vertices.
 // This reduces source-center error but can create oscillations; never auto-promoted.
 for(int pass=0;pass<8;++pass){std::vector<double> delta(heights.size()),weight(heights.size());
 for(int y=0;y<s.h;++y)for(int x=0;x<s.w;++x){int i=y*s.w+x;if(!a.walkable[i])continue;int v=y*(s.w+1)+x,u=v+s.w+2;double e=s.z[i]-.5*(heights[v]+heights[u]);delta[v]+=e;delta[u]+=e;weight[v]++;weight[u]++;}
 for(size_t i=0;i<heights.size();++i)if(weight[i])heights[i]+=float(.5*delta[i]/weight[i]);
 }
 }
 if(mode&2){
 // Source upper observed voxel surface, NOT the averaged terrain height.
 // Span underside thickness is absent from DBA packs: thin-sheet approximation,
 // hence experimental. Preserve lower surface and engine step/headroom checks.
 for(int i=0;i<s.w*s.h;++i)if(a.walkable[i]&&(a.cell_flags[i]&D4_CELL_MULTILAYER)&&s.hi[i]>s.lo[i]+.05f)
 spans.push_back({uint32_t(i),3,D4_SURFACE_WALKABLE,double(s.hi[i]),double(s.hi[i])});
 }
 std::stable_sort(spans.begin(),spans.end(),[](const auto&a,const auto&b){return a.cell<b.cell;});
 d.heights_f32=heights.data();d.spans=spans.data();d.span_count=spans.size();
 }
};
struct Errors {double rmse=0,max=0;int steep=0;};
inline Errors errors(const D4Sim3DSceneDesc&d,const Source&s){Errors e;int n=0;for(int y=0;y<s.h;++y)for(int x=0;x<s.w;++x){int i=y*s.w+x,v=y*(s.w+1)+x;if(!d.walkable[i])continue;auto*z=d.heights_f32;double err=.5*(z[v]+z[v+s.w+2])-s.z[i];e.rmse+=err*err;e.max=std::max(e.max,std::abs(err));double a=std::hypot(z[v+1]-z[v],z[v+s.w+2]-z[v+1]),b=std::hypot(z[v+s.w+2]-z[v+s.w+1],z[v+s.w+1]-z[v]);e.steep+=std::max(a,b)>1.;++n;}e.rmse=std::sqrt(e.rmse/std::max(n,1));return e;}
}
