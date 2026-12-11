#pragma once
#include "d4_sim3d.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <map>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace d4baal {
constexpr int N=32,W=5*N,C=N*N;
constexpr int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
struct RNG{uint64_t s;uint64_t next(){uint64_t z=(s+=0x9e3779b97f4a7c15ULL);z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;z=(z^(z>>27))*0x94d049bb133111ebULL;return z^(z>>31);}};
struct Tile{uint32_t sno; uint8_t floor,role,rot,mask;std::array<uint8_t,C> w,over;std::array<float,C> h,upper,lower;};
using Bank=std::vector<Tile>;
inline int edge(int e,int k){switch(e){case 0:return k;case 1:return k*N+N-1;case 2:return (N-1)*N+k;default:return k*N;}}
inline Bank read_bank(const char *file){
 std::ifstream f(file,std::ios::binary); auto rd=[&](void* p,size_t n){if(!f.read((char*)p,n))throw std::runtime_error("invalid tile pack");};
 char magic[4];rd(magic,4);if(memcmp(magic,"DBA1",4))throw std::runtime_error("wrong pack");uint32_t n; rd(&n,4);if(n>500)throw std::runtime_error("bad tile count");
 Bank out;for(unsigned i=0;i<n;++i){Tile b{};rd(&b.sno,4);rd(&b.floor,1);rd(&b.role,1); rd(b.w.data(),C);rd(b.over.data(),C);rd(b.h.data(),4*C);rd(b.upper.data(),4*C);rd(b.lower.data(),4*C);
 for(int r=0;r<4;++r){Tile t=b;t.rot=r;t.mask=0;
  for(int y=0;y<N;++y)for(int x=0;x<N;++x){int xx=x,yy=y;for(int j=0;j<r;++j){int tmp=xx;xx=yy;yy=N-1-tmp;}int a=y*N+x,o=yy*N+xx;t.w[a]=b.w[o];t.over[a]=b.over[o];t.h[a]=b.h[o];t.upper[a]=b.upper[o];t.lower[a]=b.lower[o];}
  for(int e=0;e<4;++e){int q=0;for(int k=0;k<N;++k)if(t.w[edge(e,k)] && ++q>=3){t.mask|=1u<<e;break;}else if(!t.w[edge(e,k)])q=0;}
  out.push_back(t);
 }}return out;
}
using P=std::pair<int,int>;
struct Placement{P pos;int mask=0,role=0;const Tile *tile=nullptr;};
inline bool seam(const Tile &a,const Tile &b,int d){int q=0; for(int k=0;k<N;++k){int aa=edge(d,k),bb=edge((d+2)%4,k);if(a.w[aa]&&b.w[bb]&&std::abs(a.h[aa]-b.h[bb])<=.5f){if(++q>=3)return true;}else q=0;}return false;}
struct Map{
 std::vector<Placement> tiles;
 std::vector<uint8_t> walk=std::vector<uint8_t>(W*W),over=walk,flags=walk;
 std::vector<float> verts=std::vector<float>((W+1)*(W+1));
 std::vector<D4Sim3DSpan> spans; std::array<D4Sim3DActor,2> actors{};
 int spawn=0,exit=0;
 bool connected()const{std::vector<uint8_t> reached(W*W);std::queue<int> q;if(!walk[spawn]||!walk[exit])return false;
 q.push(spawn);reached[spawn]=1;while(!q.empty()){int i=q.front();q.pop();int x=i%W,y=i/W;for(int d=0;d<4;++d){int nx=x+dx[d],ny=y+dy[d],j=ny*W+nx;if(nx>=0&&nx<W&&ny>=0&&ny<W&&walk[j]&&!reached[j]){reached[j]=1;q.push(j);}}}if(!reached[exit])return false;for(const auto &p:tiles){int n=0;for(int y=0;y<N;++y)for(int x=0;x<N;++x)n+=reached[(p.pos.second*N+y)*W+p.pos.first*N+x];if(n<4)return false;}return true;}
 D4Sim3DSceneDesc desc()const{D4Sim3DSceneDesc d{};d.abi_version=D4_SIM3D_ABI_VERSION;d.struct_size=sizeof(d);d.cols=W;d.rows=W;d.cell_size=1;d.spawn[0]=spawn%W+.5;d.spawn[1]=spawn/W+.5;d.entrance_xy[0]=d.spawn[0];d.entrance_xy[1]=d.spawn[1];d.exit_xy[0]=exit%W+.5;d.exit_xy[1]=exit/W+.5;d.goal_mask=3;d.vertex_count=verts.size();d.cell_count=walk.size();d.heights_f32=verts.data();d.walkable=walk.data();d.cell_flags=flags.data();d.actors=actors.data();d.actor_count=2;d.spans=spans.data();d.span_count=spans.size();return d;}
 uint64_t hash()const{uint64_t h=14695981039346656037ULL;auto put=[&](const void*p,size_t n){auto*b=(const uint8_t*)p;for(size_t i=0;i<n;++i)h=(h^b[i])*1099511628211ULL;};for(auto&t:tiles){put(&t.pos.first,4);put(&t.pos.second,4);put(&t.tile->sno,4);put(&t.tile->rot,1);}put(walk.data(),walk.size());put(over.data(),over.size());put(flags.data(),flags.size());put(verts.data(),4*verts.size());put(&spawn,4);put(&exit,4);for(auto& s:spans){put(&s.cell,4);put(&s.surface_id,4);put(&s.flags,4);put(&s.z_min,8);put(&s.z_max,8);}return h;}
};
inline Map make(const Bank&bank,int floor,uint64_t seed){
 RNG rng{seed^(uint64_t(floor)<<56)};
 for(int attempt=0;attempt<40;++attempt){
 Map m;const int sx=(rng.next()&1)?1:-1,ex=sx>0?4:0;int x=4-ex,y=4;std::array<int,8> moves{0,0,0,0,sx>0?1:3,sx>0?1:3,sx>0?1:3,sx>0?1:3};for(int i=7;i>0;--i)std::swap(moves[i],moves[rng.next()%(i+1)]);
 m.tiles.push_back({{x,y},0,1});for(int d:moves){m.tiles.back().mask|=1<<d;x+=dx[d];y+=dy[d];m.tiles.push_back({{x,y},1<<((d+2)%4),0});}m.tiles.back().role=2;
 auto idx=[&](P p){for(unsigned i=0;i<m.tiles.size();++i)if(m.tiles[i].pos==p)return int(i);return -1;};
 // Floor-specific topology priors (not original DRLG): broader cave versus corridor-like Keep.
 const int branch_votes=(floor==1?3:2);for(int v=0;v<branch_votes;++v)if(rng.next()%4!=0){
 for(int jj=0;jj<12;++jj){int i=1+int(rng.next()%7),d=int(rng.next()%4);auto [bx,by]=m.tiles[i].pos;P p{bx+dx[d],by+dy[d]};if(p.first<0||p.first>4||p.second<0||p.second>4||idx(p)>=0)continue;
 m.tiles[i].mask|=1<<d;m.tiles.push_back({p,1<<((d+2)%4),3});break;}}
 unsigned budget=18000;
 auto solve=[&](auto&& self,unsigned i)->bool{if(i==m.tiles.size())return true;if(!budget)return false;auto &p=m.tiles[i];std::vector<const Tile*> cand;
  for(auto &t:bank)if(t.floor==floor&&t.mask==p.mask&&(t.role==p.role||(p.role==3&&(t.role==0||t.role==2))))cand.push_back(&t);
  if(cand.empty()&&p.role==2)for(auto &t:bank)if(t.floor==floor&&t.mask==p.mask&&t.role==0)cand.push_back(&t);
  for(unsigned j=0;j<cand.size()&&budget;++j){--budget;std::swap(cand[j],cand[j+rng.next()%(cand.size()-j)]);auto*t=cand[j];bool ok=true;for(int d=0;d<4&&ok;++d)if((p.mask>>d)&1){int a=idx({p.pos.first+dx[d],p.pos.second+dy[d]});if(a>=0&&a<int(i))ok=seam(*t,*m.tiles[a].tile,d);}if(ok){p.tile=t;if(self(self,i+1))return true;}}
 return false;};if(!solve(solve,0))continue;
 std::vector<float> ht(W*W);
 for(auto& p:m.tiles){const auto&t=*p.tile;int X=p.pos.first*N,Y=p.pos.second*N;
  for(int j=0;j<C;++j){int xx=j%N,yy=j/N,o=(Y+yy)*W+X+xx;ht[o]=t.h[j];m.walk[o]=t.w[j];m.over[o]=t.over[j];m.flags[o]=t.w[j]?D4_CELL_WALKABLE:0;if(t.over[j]){m.flags[o]|=D4_CELL_MULTILAYER;float a=t.lower[j],b=t.upper[j];if(b>a+.05f)m.spans.push_back({uint32_t(o),uint32_t(2),D4_SURFACE_WALKABLE,double(a)-.05,double(a)});}}
 }
 // Suppress accidental openings on outside faces or unconnected neighbors. Keep compatible seam
 // cells only. This is a conservative fitted boundary, not a reconstructed original game seam.
 for(auto& p:m.tiles){int X=p.pos.first*N,Y=p.pos.second*N;for(int d=0;d<4;++d){
  int nb=idx({p.pos.first+dx[d],p.pos.second+dy[d]});for(int k=0;k<N;++k){int i=edge(d,k),o=(Y+i/N)*W+X+i%N;
   bool allow=nb>=0&&((p.mask>>d)&1);if(allow){int j=edge((d+2)%4,k);const auto& tile=*m.tiles[nb].tile;allow=tile.w[j]&&std::abs(p.tile->h[i]-tile.h[j])<=.5f;}
   if(!allow){m.walk[o]=0;m.flags[o]&=~uint8_t(D4_CELL_WALKABLE);}
  }
 }}
 for(int y=0;y<=W;++y)for(int x=0;x<=W;++x){float s=0;int n=0;for(int yy=y-1;yy<=y;++yy)for(int xx=x-1;xx<=x;++xx)if(xx>=0&&xx<W&&yy>=0&&yy<W&&m.walk[yy*W+xx]){s+=ht[yy*W+xx];++n;}m.verts[y*(W+1)+x]=n?s/n:0;}
 auto center=[&](const Placement&p){int ox=p.pos.first*N,oy=p.pos.second*N,best=100000,i=-1;for(int y=2;y<N-2;++y)for(int x=2;x<N-2;++x){int o=(oy+y)*W+ox+x;if(!m.walk[o]||m.over[o])continue;bool clear=true;for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)if(!m.walk[o+dy*W+dx])clear=false;int score=(x-16)*(x-16)+(y-16)*(y-16);if(clear&&score<best){best=score;i=o;}}return i;};
 m.spawn=center(m.tiles.front());m.exit=center(m.tiles[8]);if(m.spawn<0||m.exit<0||!m.connected())continue;
 std::sort(m.spans.begin(),m.spans.end(),[](auto&a,auto&b){return a.cell<b.cell;});
 for(int k=0;k<2;++k){auto &a=m.actors[k];int c=k?m.spawn:m.exit;double x=c%W+.5,y=c/W+.5,z=ht[c];a.id=k+1;a.kind=D4_RED_PORTAL;a.role=k?D4_ROLE_ENTRANCE:D4_ROLE_EXIT;a.opened=1;a.lo[0]=x-.25;a.hi[0]=x+.25;a.lo[1]=y-.25;a.hi[1]=y+.25;a.lo[2]=z;a.hi[2]=z+1.6;}
 return m;
 }throw std::runtime_error("no compatible CASC layout");
}
}
