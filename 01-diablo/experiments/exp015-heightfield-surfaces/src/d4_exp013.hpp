#pragma once
#include "d4_sim3d.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <queue>
#include <set>
#include <tuple>
#include <vector>
#include <stdexcept>

namespace d4exp13 {
constexpr int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
struct RNG {uint64_t s;uint64_t operator()(){uint64_t z=(s+=0x9e3779b97f4a7c15ULL);z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;z=(z^(z>>27))*0x94d049bb133111ebULL;return z^(z>>31);}};
struct Socket{int side,lo,hi;int kind;}; // kinds inferred from run: 0 narrow, 1 wide
struct Tile{
 uint32_t sno=0;int floor=0,role=0,rot=0,w=0,h=0;
 std::vector<uint8_t> walk,over;
 std::vector<float> z,low,high;
 std::vector<Socket> sockets;
};
using Bank=std::vector<Tile>;
inline int edge(const Tile&t,int d,int k){switch(d){case 0:return k;case 1:return k*t.w+t.w-1;case 2:return (t.h-1)*t.w+k;default:return k*t.w;}}
inline Bank load(const char*path){
 std::ifstream in(path,std::ios::binary); auto rd=[&](auto* p,size_t n){if(!in.read(reinterpret_cast<char*>(p),n))throw std::runtime_error("invalid CASC pack");};
 char magic[4];rd(magic,4);if(memcmp(magic,"DBA2",4))throw std::runtime_error("not DBA2");uint32_t n=0;rd(&n,4);if(!n||n>189)throw std::runtime_error("bad count");
 Bank bank;for(unsigned i=0;i<n;++i){Tile orig;uint8_t fl,ro;uint16_t w,h;rd(&orig.sno,4);rd(&fl,1);rd(&ro,1);rd(&w,2);rd(&h,2);if(w<1||w>128||h<1||h>128||(fl!=1&&fl!=3))throw std::runtime_error("bad footprint");
 orig.floor=fl;orig.role=ro;orig.w=w;orig.h=h;size_t count=w*h;
 for(auto* v:{&orig.walk,&orig.over}){v->resize(count);rd(v->data(),count);}
 for(auto* v:{&orig.z,&orig.low,&orig.high}){v->resize(count);rd(v->data(),4*count);for(float z:*v)if(!std::isfinite(z))throw std::runtime_error("invalid heights");}
 for(int r=0;r<4;++r){Tile a=orig;a.rot=r;a.w=(r%2)?h:w;a.h=(r%2)?w:h;for(int y=0;y<a.h;++y)for(int x=0;x<a.w;++x){int ox=x,oy=y;switch(r){case 1:ox=y;oy=h-1-x;break;case 2:ox=w-1-x;oy=h-1-y;break;case 3:ox=w-1-y;oy=x;}int src=oy*w+ox,dst=y*a.w+x;
 a.walk[dst]=orig.walk[src];a.over[dst]=orig.over[src];a.z[dst]=orig.z[src];a.low[dst]=orig.low[src];a.high[dst]=orig.high[src];}
 for(int d=0;d<4;++d){int cap=d%2?a.h:a.w;for(int k=0;k<cap;){int b=k;while(k<cap&&a.walk[edge(a,d,k)])++k;if(k-b>=3)a.sockets.push_back({d,b,k,k-b>=8});if(k==b)++k;}}
 if(!a.sockets.empty())bank.push_back(std::move(a));
 }}
 if(in.peek()!=std::char_traits<char>::eof())throw std::runtime_error("trailing data");
 return bank;
}
struct P{const Tile*t;int x,y;};
struct Conn{int a,b,d,lo,hi;}; // world-coordinate portal aligned on shared edge
inline bool overlap(const P&a,const P&b){return a.x<b.x+b.t->w&&b.x<a.x+a.t->w&&a.y<b.y+b.t->h&&b.y<a.y+a.t->h;}
inline int shift(const P&p,int side){return side%2?p.y:p.x;}
inline P attach(const P&a,Socket sa,const Tile& b,Socket sb,int jitter){
 int k=shift(a,sa.side)+(sa.lo+sa.hi-sb.lo-sb.hi)/2+jitter;
 switch(sa.side){case 0:return {&b,k,a.y-b.h};case 1:return {&b,a.x+a.t->w,k};case 2:return {&b,k,a.y+a.t->h};default:return {&b,a.x-b.w,k};}
}
inline std::vector<Conn> links(const P&a,const P&b,int ai,int bi){
 int d=-1;if(a.y==b.y+b.t->h)d=0;else if(a.x+a.t->w==b.x)d=1;else if(a.y+a.t->h==b.y)d=2;else if(a.x==b.x+b.t->w)d=3;
 std::vector<Conn> out;if(d<0)return out;int od=(d+2)%4,as=shift(a,d),bs=shift(b,od);
 for(auto sa:a.t->sockets)if(sa.side==d)for(auto sb:b.t->sockets)if(sb.side==od){
 int lo=std::max(as+sa.lo,bs+sb.lo),hi=std::min(as+sa.hi,bs+sb.hi);
 // Width compatibility is geometric, not file metadata. Short incidental overlap is rejected.
 for(int k=lo;k<hi;){int j=k;auto equal=[&](int q){return std::abs(a.t->z[edge(*a.t,d,q-as)]-b.t->z[edge(*b.t,od,q-bs)])<=.5f;};
 while(k<hi&&equal(k))++k;if(k-j>=3)out.push_back({ai,bi,d,j,k});if(k==j)++k;}
 }
 return out;
}
struct Map{
 int w=0,h=0,spawn=-1,exit=-1,main=0,branches=0,loops=0,dead=0,poi=0;uint64_t seed=0;int floor=0;
 std::vector<P> tiles;std::vector<Conn> sockets;
 std::vector<uint8_t> walk,over,flags;std::vector<float> verts;std::vector<D4Sim3DSpan> spans;std::array<D4Sim3DActor,2> actors{};
 std::pair<int,std::vector<uint8_t>> reach(int start)const{std::vector<uint8_t> dist(w*h);std::queue<int> q;q.push(start);dist[start]=1;int total=0;while(!q.empty()){int i=q.front();q.pop();++total;int x=i%w,y=i/w;for(int d=0;d<4;++d){int xx=x+dx[d],yy=y+dy[d];if(xx<0||xx>=w||yy<0||yy>=h)continue;int n=yy*w+xx;if(walk[n]&&!dist[n]){dist[n]=1;q.push(n);}}}return {total,std::move(dist)};}
 D4Sim3DSceneDesc desc()const{D4Sim3DSceneDesc d{};d.abi_version=D4_SIM3D_ABI_VERSION;d.struct_size=sizeof(d);d.cols=w;d.rows=h;d.cell_size=1;d.spawn[0]=spawn%w+.5;d.spawn[1]=spawn/w+.5;d.entrance_xy[0]=d.spawn[0];d.entrance_xy[1]=d.spawn[1];d.exit_xy[0]=exit%w+.5;d.exit_xy[1]=exit/w+.5;
 d.goal_mask=3;d.vertex_count=verts.size();d.cell_count=walk.size();d.heights_f32=verts.data();d.walkable=walk.data();d.cell_flags=flags.data();d.spans=spans.data();d.span_count=spans.size();d.actors=actors.data();d.actor_count=2;return d;}
 uint64_t hash()const{uint64_t hsh=14695981039346656037ULL;auto add=[&](const void*p,size_t n){auto*b=(const uint8_t*)p;for(size_t i=0;i<n;++i)hsh=(hsh^b[i])*1099511628211ULL;};auto val=[&](auto q){add(&q,sizeof(q));};
 val(w);val(h);val(spawn);val(exit);val(floor);for(auto&p:tiles){val(p.t->sno);val(p.t->rot);val(p.x);val(p.y);}for(auto&c:sockets){val(c.a);val(c.b);val(c.d);val(c.lo);val(c.hi);}add(walk.data(),walk.size());add(over.data(),over.size());add(flags.data(),flags.size());add(verts.data(),4*verts.size());for(auto&a:spans){val(a.cell);val(a.surface_id);val(a.flags);val(a.z_min);val(a.z_max);}return hsh;}
};
inline bool assemble(Map&m){
 int minx=0,miny=0,maxx=0,maxy=0;for(auto&p:m.tiles){minx=std::min(minx,p.x);miny=std::min(miny,p.y);maxx=std::max(maxx,p.x+p.t->w);maxy=std::max(maxy,p.y+p.t->h);}
 m.w=maxx-minx;m.h=maxy-miny;if(m.w*m.h>120000)return false;
 for(auto&p:m.tiles){p.x-=minx;p.y-=miny;}for(auto&l:m.sockets){int q=l.d%2?miny:minx;l.lo-=q;l.hi-=q;}
 int w=m.w,h=m.h;m.walk.assign(w*h,0);m.over=m.flags=m.walk;m.verts.assign((w+1)*(h+1),0);std::vector<float> z(w*h);std::vector<int> owner(w*h,-1);std::vector<uint8_t> allowed(w*h,0);
 for(int i=0;i<int(m.tiles.size());++i){auto&p=m.tiles[i];auto&t=*p.t;for(int y=0;y<t.h;++y)for(int x=0;x<t.w;++x){int j=y*t.w+x,k=(p.y+y)*w+p.x+x;owner[k]=i;z[k]=t.z[j];m.walk[k]=t.walk[j];m.over[k]=t.over[j];}}
 auto index=[&](const P&p,int d,int q){auto&t=*p.t;int k=edge(t,d,q-shift(p,d));return (p.y+k/t.w)*w+p.x+k%t.w;};
 for(auto&c:m.sockets)for(int q=c.lo;q<c.hi;++q){allowed[index(m.tiles[c.a],c.d,q)]|=1<<c.d;allowed[index(m.tiles[c.b],(c.d+2)%4,q)]|=1<<((c.d+2)%4);}
 for(int i=0;i<int(m.tiles.size());++i){auto&p=m.tiles[i];auto&t=*p.t;for(int d=0;d<4;++d){int len=d%2?t.h:t.w;for(int q=0;q<len;++q){int k=index(p,d,q+shift(p,d));if(!(allowed[k]&(1<<d)))m.walk[k]=0;}}}
 for(int y=0;y<=h;++y)for(int x=0;x<=w;++x){float sum=0;int n=0;for(int yy=y-1;yy<=y;++yy)for(int xx=x-1;xx<=x;++xx)if(xx>=0&&xx<w&&yy>=0&&yy<h&&m.walk[yy*w+xx]){sum+=z[yy*w+xx];++n;}m.verts[y*(w+1)+x]=n?sum/n:0;}
 for(int i=0;i<w*h;++i)if(m.walk[i]){m.flags[i]=D4_CELL_WALKABLE;if(m.over[i]&&owner[i]>=0){auto&p=m.tiles[owner[i]];auto&t=*p.t;int j=(i/w-p.y)*t.w+i%w-p.x;float lo=t.low[j],hi=t.high[j];if(hi>lo+.05f){m.flags[i]|=D4_CELL_MULTILAYER;m.spans.push_back({uint32_t(i),2,D4_SURFACE_WALKABLE,double(lo)-.05,double(lo)});}}}
 auto center=[&](int n,const std::vector<uint8_t>*ok){auto&p=m.tiles[n];auto&t=*p.t;int best=999999,q=-1;for(int y=2;y<t.h-2;++y)for(int x=2;x<t.w-2;++x){int k=(p.y+y)*w+p.x+x;if(!m.walk[k]||m.over[k]||(ok&&!(*ok)[k]))continue;bool all=true;for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)all&=m.walk[k+dy*w+dx]!=0;int s=(2*x-t.w)*(2*x-t.w)+(2*y-t.h)*(2*y-t.h);if(all&&s<best){q=k;best=s;}}return q;};
 if((m.spawn=center(0,nullptr))<0)return false;auto r=m.reach(m.spawn);std::set<std::pair<int,int>> e;
 const int n=m.tiles.size();std::vector<std::vector<int>> adj(n);
 for(auto&c:m.sockets)if(e.emplace(c.a,c.b).second){adj[c.a].push_back(c.b);adj[c.b].push_back(c.a);}
 std::vector<int> depth(n,-1);std::queue<int> q;q.push(0);depth[0]=0;while(!q.empty()){int i=q.front();q.pop();for(int j:adj[i])if(depth[j]<0){depth[j]=depth[i]+1;q.push(j);}}
 int best=-1,exitn=-1;for(int i=0;i<n;++i){int c=center(i,&r.second);if(c<0)return false;int score=3*depth[i]+(m.tiles[i].t->role==2?5:0);if(i&&score>best){best=score;m.exit=c;exitn=i;}m.dead+=adj[i].size()==1;m.branches+=adj[i].size()>=3;m.poi+=m.tiles[i].t->role!=0;}
 if(exitn<0)return false;m.main=depth[exitn];m.loops=int(e.size())-n+1;
 for(int k=0;k<2;++k){auto&a=m.actors[k];int c=k?m.spawn:m.exit;double x=c%w+.5,y=c/w+.5;a.id=k+1;a.kind=D4_RED_PORTAL;a.role=k?D4_ROLE_ENTRANCE:D4_ROLE_EXIT;a.opened=1;a.lo[0]=x-.25;a.hi[0]=x+.25;a.lo[1]=y-.25;a.hi[1]=y+.25;a.lo[2]=z[c];a.hi[2]=z[c]+1.6;}
 return true;
}
inline Map make(const Bank& bank,int floor,uint64_t seed,int ablation=0){
 if(floor!=1&&floor!=3)throw std::invalid_argument("floor 1 or 3 only");
 RNG random{seed^(uint64_t(floor)<<57)};std::vector<const Tile*> pop,entry;
 for(auto&t:bank)if(t.floor==floor&&(!(ablation&1)||(t.w==32&&t.h==32))){pop.push_back(&t);if(t.role==1)entry.push_back(&t);}
 if(entry.empty())throw std::runtime_error("missing entrance");
 for(int attempt=0;attempt<96;++attempt){Map m;m.seed=seed;m.floor=floor;m.tiles.push_back({entry[random()%entry.size()],0,0});int desired=(floor==1?8:9)+random()%5;
  Map solved;unsigned nodes=18;
  auto search=[&](auto&&self,int depth)->bool{
   if(!nodes)return false;
   --nodes;
   if(depth>=desired){Map candidate=m;if(!assemble(candidate))return false;solved=std::move(candidate);return true;}
   struct Pick{P p;std::vector<Conn> c;int score;};std::vector<Pick> picks;
   int big=0;for(auto&p:m.tiles)big+=(p.t->w*p.t->h>1024);
   for(int tr=0;tr<120;++tr){int i=random()%m.tiles.size();const P&a=m.tiles[i];const auto& sa=a.t->sockets[random()%a.t->sockets.size()];
    const Tile&t=*pop[random()%pop.size()];if(t.role==1)continue;
    auto sb=t.sockets[random()%t.sockets.size()];if(sb.side!=(sa.side+2)%4)continue;
    auto p=attach(a,sa,t,sb,int(random()%7)-3);if(std::abs(p.x)>210||std::abs(p.y)>210)continue;
    bool cross=false;for(auto&old:m.tiles)if(overlap(p,old)){cross=true;break;}if(cross)continue;
    std::vector<Conn> c;for(int j=0;j<int(m.tiles.size());++j){auto v=links(m.tiles[j],p,j,depth);c.insert(c.end(),v.begin(),v.end());}
    if(std::none_of(c.begin(),c.end(),[&](auto&q){return q.a==i;}))continue;
    std::set<int> peers;for(auto&z:c)peers.insert(z.a);
    int score=(big?0:((t.w*t.h>1024)?50:0))+(peers.size()>1?(floor==1?20:10):0)+int(random()%32);
    if(floor==3)score+=i/2;
    picks.push_back({p,std::move(c),score});
   }
   std::stable_sort(picks.begin(),picks.end(),[](auto&a,auto&b){return a.score>b.score;});
   for(int i=0;i<std::min(3,int(picks.size()));++i){auto&q=picks[i];auto old=m.sockets.size();
    m.tiles.push_back(q.p);m.sockets.insert(m.sockets.end(),q.c.begin(),q.c.end());
    if(self(self,depth+1))return true;
    m.tiles.pop_back();m.sockets.resize(old);
   }
   if(picks.empty()&&depth>=7){Map candidate=m;if(assemble(candidate)){solved=std::move(candidate);return true;}}
   return false;
  };
  if(search(search,1))return solved;
 }
 throw std::runtime_error("layout constraints exhausted; no invalid layout emitted");
}
}
