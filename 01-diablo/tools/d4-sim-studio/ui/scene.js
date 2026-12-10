"use strict";
const exitStudy=location.pathname==="/physics-exits",physics=exitStudy||location.pathname==="/physics",tileVisual=location.pathname==="/visual";
const $=id=>document.getElementById(id), fmt=n=>Number(n).toLocaleString("en-US");
const specs={
 terrain:["보행 지형","#77ac99"],floor:["추정 바닥재 · 원본 보행 높이","#716454"],base:["비보행 지형","#425461"],estimate:["추정 경계 · 물리 적용 안 함","#c19edf"],
 collision:["원본 충돌 표면","#c8a77c"],wire:["충돌 삼각망","#f1c68a"],
 mesh:["원본 외형 (정점·인덱스)","#c0a1df"],marker:["원본 마커","#7badd2"],feature:["기둥 · 벽 · 문틀 등 식별점","#efc385"]};
const vis={texture:true,terrain:false,floor:true,base:false,estimate:true,collision:false,wire:false,mesh:true,marker:false,feature:false};
const field=(a,...keys)=>keys.map(k=>a?.[k]).find(v=>v!==undefined&&v!==null);
const rgb=s=>[1,3,5].map(i=>parseInt(s.slice(i,i+2),16)/255), vec=(v,n=3)=>Array.isArray(v)&&v.length===n&&v.every(Number.isFinite);
let materialPack=null,materialFrame=0,loadId=0,walk=null,stepIndex=0,anim=0,tileId=exitStudy?"232342":physics?"2590756":tileVisual?"242072":"",catalogStats={},tileList=[],support=[],shared,data,sha,groups={},names=[],counts={},current=null, topview=false, pan=[0,0], zoom=1, yaw=-.73, pitch=.76, bounds, frame,gl,program, locations, src, rendered=false;
const world=$("world"), overlay=$("overlay"), ctx=overlay.getContext("2d");
const isArr=Array.isArray;
const msg=(id,s)=>{$(id).textContent=s};
const text=v=>v==null?"":typeof v==="object"?JSON.stringify(v):String(v);
const trim=(s,n)=>s.length>n?s.slice(0,n-1)+"…":s;
function markerName(m){return String(field(m,"asset_name","name","marker_name","sno_name","target_name")??field(m.raw,"asset_name","name","marker_name","sno_name","target_name")??"")}
function markerCat(name){
 if(/pillar|column|기둥/i.test(name))return "기둥";
 if(/doorway|doorframe|gateframe/i.test(name))return "문틀";
 if(/door|gate|문짝/i.test(name))return "문";
 if(/wall|벽/i.test(name))return "벽";
 if(/start_location|startlocation|spawn_start/i.test(name))return "시작";
 if(/portal|포털/i.test(name))return "포털";
 return "";
}
function shader(type,s){const v=gl.createShader(type);gl.shaderSource(v,s);gl.compileShader(v);if(!gl.getShaderParameter(v,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(v));return v}
function prepareGL(){
 if(gl)return;gl=world.getContext("webgl",{antialias:true,alpha:false,preserveDrawingBuffer:false});
 if(!gl)throw Error("WebGL을 사용할 수 없습니다.");
 const vs=shader(gl.VERTEX_SHADER,'attribute vec3 p; attribute vec4 c; uniform vec3 mid; uniform vec3 ax; uniform vec3 ay; uniform vec3 az; uniform vec2 off; uniform vec3 sc; uniform float dots; varying lowp vec4 col; void main(){vec3 q=p-mid; gl_Position=vec4(dot(q,ax)*sc.x+off.x,dot(q,ay)*sc.y+off.y,-dot(q,az)*sc.z,1.); gl_PointSize=dots; col=c;}');
 const fs=shader(gl.FRAGMENT_SHADER,'precision mediump float; varying lowp vec4 col; uniform float pt; void main(){if(pt>0.5 && length(gl_PointCoord-vec2(.5))>.5)discard;gl_FragColor=col;}');
 program=gl.createProgram();gl.attachShader(program,vs);gl.attachShader(program,fs);gl.linkProgram(program);if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
 gl.useProgram(program);locations={};for(const k of ["mid","ax","ay","az","off","sc","dots","pt"])locations[k]=gl.getUniformLocation(program,k);
 for(const k of ["p","c"])locations[k]=gl.getAttribLocation(program,k);
 gl.enableVertexAttribArray(locations.p);gl.enableVertexAttribArray(locations.c);shared=new SharedDraws(gl);shared.capture=()=>{if(!materialFrame)materialFrame=requestAnimationFrame(()=>{materialFrame=0;materialStatus();render()})};
}
class Batch{
 constructor(mode){this.mode=mode;this.blocks=[];this.buf=new Float32Array(7*8192);this.i=0;this.n=0}
 point(p,c,a=1,f=1){if(this.i===this.buf.length){this.blocks.push(this.buf);this.buf=new Float32Array(7*8192);this.i=0}let i=this.i,b=this.buf;b[i++]=p[0];b[i++]=p[1];b[i++]=p[2];b[i++]=c[0]*f;b[i++]=c[1]*f;b[i++]=c[2]*f;b[i++]=a;this.i=i;this.n++}
 finish(){this.gpu=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,this.gpu);gl.bufferData(gl.ARRAY_BUFFER,this.n*28,gl.STATIC_DRAW);let off=0;for(const a of [...this.blocks,this.buf.subarray(0,this.i)]){if(a.length)gl.bufferSubData(gl.ARRAY_BUFFER,off,a);off+=a.byteLength}this.blocks=[];this.buf=null}
}
function triBatch(b,a,d,e,col,alpha=1){const ux=d[0]-a[0],uy=d[1]-a[1],uz=d[2]-a[2],vx=e[0]-a[0],vy=e[1]-a[1],vz=e[2]-a[2],nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx,l=Math.hypot(nx,ny,nz);
 if(l<1e-10)return;const f=.53+.47*Math.abs((-.39*nx-.36*ny+.85*nz)/l);b.point(a,col,alpha,f);b.point(d,col,alpha,f);b.point(e,col,alpha,f)}
function triWire(b,a,d,e,col){for(const p of [a,d,d,e,e,a])b.point(p,col,.28)}
function exactBox(g){
 const t=g.center,s=g.half_extents,q=g.rotation;
 if(!vec(t)||!vec(s)||s.some(x=>x<0)||!vec(q,4)||Math.abs(Math.hypot(...q)-1)>.002)return null;
 const [qx,qy,qz,w]=q;const vertices=[];
 for(let i=0;i<8;i++){const x=s[0]*((i&1)?1:-1),y=s[1]*((i&2)?1:-1),z=s[2]*((i&4)?1:-1),a=2*(qy*z-qz*y),b=2*(qz*x-qx*z),c=2*(qx*y-qy*x);vertices.push([t[0]+x+w*a+qy*c-qz*b,t[1]+y+w*b+qz*a-qx*c,t[2]+z+w*c+qx*b-qy*a]);}
 return {vertices,indices:[[0,1,3],[0,3,2],[4,6,7],[4,7,5],[0,4,5],[0,5,1],[2,3,7],[2,7,6],[0,2,6],[0,6,4],[1,5,7],[1,7,3]]}
}
function asTriples(a){if(!isArr(a)||!a.length)return [];if(isArr(a[0]))return a;if(a.length%3)return [];const out=[];for(let i=0;i<a.length;i+=3)out.push([a[i],a[i+1],a[i+2]]);return out}
function meshShape(g,k){
 let shape=g;if(g.kind==="obb"){shape=exactBox(g);if(!shape)return false}
 if(!shape.vertices||!shape.indices)return false;
 const v=asTriples(shape.vertices),ix=asTriples(shape.indices);
 if(!v.length||!ix.length||!v.every(p=>vec(p))||!ix.every(t=>t.length===3&&t.every(i=>Number.isInteger(i)&&i>=0&&i<v.length)))return false;
 const c=rgb(specs[k][1]),w=rgb(specs.wire[1]);for(const i of ix){const a=v[i[0]],b=v[i[1]],d=v[i[2]];triBatch(groups[k],a,b,d,c,k==="collision"?.83:1);if(k==="collision")triWire(groups.wire,a,b,d,w)}
 return true}
function geometry(d){
 const t=d.terrain;if(!t||!Number.isInteger(t.rows)||!Number.isInteger(t.cols)||t.rows<=0||t.cols<=0||!Number.isFinite(t.cell_size)||t.cell_size<=0||!vec(t.origin,2)||t.heights?.length!==(t.rows+1)*(t.cols+1)||t.walkable?.length!==t.rows*t.cols)throw Error("지형 셀·꼭짓점 개수가 계약과 다릅니다.");
 if(!isArr(d.markers)||!isArr(d.collision)||!isArr(d.unresolved))throw Error("원본 markers / collision / unresolved 배열이 없습니다.");
 for(const g of Object.values(groups))if(g.gpu)gl.deleteBuffer(g.gpu);
 groups={};for(const k of Object.keys(specs))groups[k]=new Batch(k==="wire"?gl.LINES:["marker","feature"].includes(k)?gl.POINTS:gl.TRIANGLES);
 const rc=t.rows,cc=t.cols,h=t.heights,step=t.cell_size,[x0,y0]=t.origin;
 const terrain=rgb(specs.terrain[1]),base=rgb(specs.base[1]);
 support=[];let lo=Infinity,hi=-Infinity,walk=0,valid=0;const stride=cc+1;
 for(let i=0;i<rc;i++){const y=y0+i*step;for(let j=0;j<cc;j++){const x=x0+j*step,id=i*stride+j,pass=t.walkable[i*cc+j];if(pass!==0&&pass!==1&&typeof pass!=="boolean")throw Error("보행 마스크 값 오류");
 const ha=h[id],hb=h[id+1],hc=h[id+stride],hd=h[id+stride+1];if(pass)walk++;if(![ha,hb,hc,hd].every(Number.isFinite))continue;valid++;
 const a=[x,y,ha],b=[x+step,y,hb],c=[x,y+step,hc],dd=[x+step,y+step,hd];lo=Math.min(lo,ha,hb,hc,hd);hi=Math.max(hi,ha,hb,hc,hd);
 const bucket=groups[pass?"terrain":"base"],color=pass?terrain:base;
 triBatch(bucket,a,b,dd,color);triBatch(bucket,a,dd,c,color);
 if(pass&&!physics){const f=(p)=>[p[0],p[1],p[2]-.025],seed=(a,b)=>((Math.imul(17389,a)^Math.imul(39139,b))>>>0)%103/103,
 tone=.82+.14*seed(i>>1,j>>1)+.06*seed(i,j),col=[.42*tone,.36*tone,.285*tone],ff=groups.floor;triBatch(ff,f(a),f(b),f(dd),col);triBatch(ff,f(a),f(dd),f(c),col)}
 if(pass){const add=(p,q)=>{support.push(p,q);if(!d.estimated_layers?.walls)return;const hh=d.estimated_layers.walls.nominal_display_height_wu;if(!Number.isFinite(hh))return;const pp=[p[0],p[1],p[2]+hh],qq=[q[0],q[1],q[2]+hh],col=[.67,.51,.76];triBatch(groups.estimate,p,q,qq,col,.43);triBatch(groups.estimate,p,qq,pp,col,.43)};
 if(i===0||!t.walkable[(i-1)*cc+j])add(a,b);if(i===rc-1||!t.walkable[(i+1)*cc+j])add(c,dd);if(j===0||!t.walkable[i*cc+j-1])add(a,c);if(j===cc-1||!t.walkable[i*cc+j+1])add(b,dd)}
 }}
 if(!valid)throw Error("높이가 있는 셀이 없습니다.");
 bounds={center:[x0+cc*step/2,y0+rc*step/2,(lo+hi)/2],span:[cc*step,rc*step,Math.max(hi-lo,4)]};
 let hit=0,boxes=0,tri=0,appearance=0;
 for(const g of d.collision){if(g&&["triangles","obb"].includes(g.kind)&&meshShape(g,"collision")){hit++;if(g.kind==="obb")boxes++;else tri++}}
 const visuals=d.visual_meshes||[];for(const g of visuals){if(g&&(g.verified===true||g.verification?.verified===true||g.provenance?.verified===true)&&meshShape(g,"mesh"))appearance++}
 names=[];const catcounts={};const colors={기둥:[.97,.78,.48],벽:[.88,.62,.42],문틀:[.96,.53,.51],문:[.9,.53,.51],시작:[.54,1,.79],포털:[.81,.67,.96]};
 for(const m of d.markers){const p=m.position;if(!vec(p))continue;
 const name=markerName(m),cat=markerCat(name),ident=field(m,"asset_sno","marker_id")??"",s=field(m,"scene_name","scene_sno")??"";
 const item={name,cat,id:ident,s,pos:p,raw:m};names.push(item);
 if(cat)catcounts[cat]=(catcounts[cat]||0)+1;
 groups[cat?"feature":"marker"].point(p,colors[cat]||rgb(specs.marker[1]),cat?.94:.52)
 }
 const axis=[0,1,2].map(i=>names.reduce((r,m)=>[Math.min(r[0],m.pos[i]),Math.max(r[1],m.pos[i])],[Infinity,-Infinity]));
 if(axis.every(a=>a.every(Number.isFinite))){bounds={center:axis.map(a=>(a[0]+a[1])/2),span:axis.map(a=>Math.max(a[1]-a[0],4))}}
 for(const b of Object.values(groups))b.finish();shared.add(d,materialPack);
 counts={walk,cells:rc*cc,hit,boxes,tri,appearance,visuals:visuals.length,catcounts,valid};
}
function setupFrame(){
 const px=Math.min(devicePixelRatio||1,2),W=Math.max(1,Math.round(world.clientWidth*px)),H=Math.max(1,Math.round(world.clientHeight*px));
 if(world.width!==W||world.height!==H){world.width=W;world.height=H;overlay.width=W;overlay.height=H}
 const co=Math.cos(yaw),si=Math.sin(yaw),li=topview?Math.PI/2:pitch,cl=Math.cos(li),sl=Math.sin(li),ax=[co,si,0],ay=[-si*sl,co*sl,cl],az=[si*cl,-co*cl,sl];
 const [sx,sy,sz]=bounds.span;const w=Math.abs(ax[0])*sx+Math.abs(ax[1])*sy,h=Math.abs(ay[0])*sx+Math.abs(ay[1])*sy+Math.abs(ay[2])*sz;
 let amin=Infinity,amax=-Infinity,bmin=Infinity,bmax=-Infinity;const mid=bounds.center;
 for(const p of [...names.map(m=>m.pos),...support]){const x=p[0]-mid[0],y=p[1]-mid[1],z=p[2]-mid[2],a=x*ax[0]+y*ax[1],b=x*ay[0]+y*ay[1]+z*ay[2];amin=Math.min(amin,a);amax=Math.max(amax,a);bmin=Math.min(bmin,b);bmax=Math.max(bmax,b)}
 if(!names.length&&!support.length){amin=-w/2;amax=w/2;bmin=-h/2;bmax=h/2}
 const scale=.83*Math.min(W/Math.max(amax-amin,1),H/Math.max(bmax-bmin,1))*zoom;
 return {W,H,px,ax,ay,az,sc:[2*scale/W,2*scale/H,1/(4*(sx+sy+sz))],off:[(2*pan[0]*px-(amin+amax)*scale)/W,(-2*pan[1]*px-(bmin+bmax)*scale)/H],sz:scale};}
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
function project(p){const q=p.map((v,i)=>v-bounds.center[i]);return [(1+dot(q,frame.ax)*frame.sc[0]+frame.off[0])*frame.W/2,(1-dot(q,frame.ay)*frame.sc[1]-frame.off[1])*frame.H/2]}
function label(p,word,color){
 const [x,y]=project(p),s=frame.px,cd=ctx;cd.font=(11*s)+'px -apple-system,sans-serif';const w=cd.measureText(word).width+12*s;
 let tx=x+9*s,ty=y-17*s;tx=Math.max(2*s,Math.min(tx,frame.W-w-2*s));ty=Math.max(16*s,Math.min(ty,frame.H-6*s));
 cd.strokeStyle=color;cd.lineWidth=s;cd.beginPath();cd.moveTo(x,y);cd.lineTo(tx,ty);cd.stroke();cd.fillStyle="#16212bef";cd.fillRect(tx,ty-13*s,w,19*s);cd.fillStyle=color;cd.fillText(word,tx+5*s,ty)}
function drawProbe(){
 if(!physics)return;const row=tileList.find(t=>String(t.id)===tileId),p=row?.probe; if(!p)return;
 if(vec(p.spawn_xyz))label(p.spawn_xyz,data.spawn_provenance==="estimated"?"추정 시작":"원본 시작","#a9efcb");
 if(p.tp_probe?.outcome==="landed"&&vec(p.tp_probe.after_xyz))label(p.tp_probe.after_xyz,"고정 클릭 텔포 착지","#a4c8f5");
 const e=data.exits?.find(x=>vec(x.position));if(e)label(e.position,e.provenance==="source"?"원본 출구 참조":e.target_tile_id?"추정 출구 → "+e.target_tile_id:"추정 출구","#d6b0e7")
}
function render(){
 if(!rendered)return; frame=setupFrame();const {W,H,px,ax,ay,az,sc,off}=frame;gl.viewport(0,0,W,H);gl.clearColor(.058,.089,.116,1);gl.clearDepth(1);gl.depthMask(true);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LEQUAL);gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);
 gl.useProgram(program);gl.enableVertexAttribArray(locations.p);gl.enableVertexAttribArray(locations.c);for(const [k,v] of Object.entries({mid:bounds.center,ax,ay,az,sc}))gl.uniform3fv(locations[k],v);gl.uniform2fv(locations.off,off);
 for(const k of ["base","floor","terrain","estimate","collision","mesh","wire","marker","feature"]){const b=groups[k];if(k==="mesh"&&vis.mesh){shared.draw(frame,bounds);gl.useProgram(program);gl.enableVertexAttribArray(locations.p);gl.enableVertexAttribArray(locations.c)}if(!vis[k]||!b.n)continue;const point=b.mode===gl.POINTS;
 if(point||k==="wire")gl.disable(gl.DEPTH_TEST);else gl.enable(gl.DEPTH_TEST);gl.uniform1f(locations.pt,point?1:0);gl.uniform1f(locations.dots,px*(k==="feature"?4.3:2.3));gl.bindBuffer(gl.ARRAY_BUFFER,b.gpu);gl.vertexAttribPointer(locations.p,3,gl.FLOAT,false,28,0);gl.vertexAttribPointer(locations.c,4,gl.FLOAT,false,28,12);gl.drawArrays(b.mode,0,b.n)}
 ctx.clearRect(0,0,W,H);drawWalk();drawProbe();if(!current){const marked=[];for(const [cat,sel] of [["기둥",/Throne_Pillar/i],["벽",/ThroneRoom_Wall_01/i],["문틀",/Doorway/i],["시작",/Start_Location/i]]){const m=names.find(v=>v.cat===cat&&sel.test(v.name)&&(cat!=="시작"||(v.raw.layer==="Game"&&data.scenes.find(s=>s.id===v.s)?.name.includes("N02"))));if(!m||walk&&cat==="시작")continue;const q=project(m.pos);if(marked.some(z=>Math.abs(z[0]-q[0])<65*px&&Math.abs(z[1]-q[1])<20*px))continue;marked.push(q);label(m.pos,cat==="시작"?"N02 원본 시작":cat+" · "+(cat==="문틀"?"Doorway":cat==="기둥"?"Pillar":"Wall"),cat==="시작"?"#a1eac3":"#efd1a7")}}const estimate=data.estimated_goals?.find(x=>vec(x.estimated_portal));if(estimate&&!current){label(estimate.estimated_portal,"추정 · 이벤트 포털","#d3a6e2")}if(current){label(current.pos,trim(current.name||String(current.id),42),"#ffdda1")}
}
function rows(id,entries){const target=$(id);target.replaceChildren();for(const [s,n] of entries){const row=document.createElement("div"),k=document.createElement("span"),v=document.createElement("b");row.className="metric";k.textContent=s;v.textContent=String(n);row.append(k,v);target.append(row)}}
function display(){
 const scenes=data.scenes||[],layers=scenes.flatMap(x=>x.layers||[]),declared=layers.reduce((n,x)=>n+(x.markers||0)+(x.instances||0),0);
 const issues=Object.fromEntries([...new Set(data.unresolved.map(x=>x.kind??"unknown"))].map(k=>[k,data.unresolved.filter(x=>(x.kind??"unknown")===k).length]));
 const n=r=>fmt(r||0),c=counts.catcounts,ti=tileList.find(t=>String(t.id)===tileId);
 const instanceCount=Math.max(layers.reduce((k,l)=>k+(l.instances||0),0),data.markers.filter(m=>m.record_type==="Instance"||m.record_type==="InstanceGroupInstance").length);
 msg("title",exitStudy?"185타일 출구 후보":physics?"185타일 물리 검사":tileVisual?"185타일 시각 검사":tileId?(ti?.name||scenes[0]?.name||tileId):"파괴의 왕좌");
 msg("sub",scenes.map(x=>x.name?.match(/N\d+_E\d+/)?.[0]||x.name||x.id).join("  +  ")+"   ·   CASC "+(data.sources?.build||"미상")+"   ·   원본 좌표 기반");
 if(physics)msg("sub",ti?.name+"  ·  "+tileId+"  ·  원본 충돌 / 저장된 네이티브 실행");
 msg("state",(data.unresolved.length?"부분 복원":"장면 로드")+"  /  "+sha.slice(0,8));
 rows("metrics",[["Scene / 배치 레이어",scenes.length+" / "+layers.length],["표시 가능 배치 / 소스 배치",n(names.length)+" / "+n(declared)],["기둥 / 벽 / 문틀 / 문¹",[c["기둥"],c["벽"],c["문틀"],c["문"]].map(n).join(" / ")],["충돌 형상 (상자 / 삼각망)",n(counts.boxes)+" / "+n(counts.tri)],["외형 배치 / 전체 인스턴스",n(shared.instances+counts.appearance)+" / "+n(instanceCount)],["미해결 항목",n(data.unresolved.length)]]);
 if(tileVisual){const v=catalogStats.visual_summary||{};msg("sub",ti?.name+" · "+tileId+" · "+(ti?.visual_label||"표시 범위 미확인"));
 rows("metrics",[["전체 타일",n(tileList.length)],["원본 메시·색상 일부",n(v.source_color_preview_tiles)+" 타일"],["표면·재질 추정",n(v.estimated_only_tiles)+" 타일"],["선택 타일 원본 외형",n(shared.instances)+" / "+n(instanceCount)],["선택 타일 미해결",n(data.unresolved.length)]]);}
 if(exitStudy){const v=catalogStats.tier_counts||{},e=data.exits?.[0],tier=ti?.exit_candidate_tier;
 const tiers={source_nav_seam_candidate:"추정 · 반대쪽 경계 맞춤",open_edge_candidate:"추정 · 열린 경계만",preserved_source:"원본 참조",preserved_estimated:"기존 추정"};
 msg("sub",ti?.name+" · "+tileId+" · "+(tiers[tier]||"분류 미확인"));
 rows("metrics",[["기존 원본 출구 참조",n(v.preserved_source)],["기존 추정 출구",n(v.preserved_estimated)],["반대편 보행 경계 매칭 · 추정",n(v.source_nav_seam_candidate)],["상대 타일 없는 열린 경계 · 추정",n(v.open_edge_candidate)],["선택 타일 후보",tiers[tier]||"—"],["후보 타일 번호",e?.target_tile_id??"—"],["원게임 World 전환","미검증"]]);}
 else if(physics){const p=ti?.probe,t=p?.tp_probe,c=catalogStats.native_counts||{},tp=catalogStats.tp_probe_counts||{},ex=catalogStats.exit_provenance_counts||{};
 rows("metrics",[["로드 / 시작 / 리셋 / 도보",Object.values(c).length&&new Set([c.load,c.spawn,c.reset,c.walk]).size===1?n(c.load)+"개씩 통과":[c.load,c.spawn,c.reset,c.walk].map(n).join(" / ")],["텔레포트 착지 / 차단",n(tp.landed)+" / "+n(tp.blocked)],["출구 원본 / 추정 / 미확인",[ex.source,ex.estimated,ex.unknown].map(n).join(" / ")],["현재 타일 보행 · 짧은 시험",p?String(p.walk_ticks)+"틱":"—"],["현재 타일 고정 텔포",t?.outcome==="landed"?"착지":t?.outcome==="blocked"?"차단":"미확인"],["충돌 상자 / 삼각망",n(counts.boxes)+" / "+n(counts.tri)]]);}
 const dom=$("layers");dom.replaceChildren();for(const [k,[title,color]] of Object.entries(specs)){if(k==="estimate"&&!data.estimated_layers?.walls||physics&&k==="floor")continue;const label=document.createElement("label"),toggle=document.createElement("input"),sw=document.createElement("i"),amount=document.createElement("span");toggle.type="checkbox";toggle.checked=vis[k];toggle.disabled=!groups[k].n&&!(k==="mesh"&&shared.instances);toggle.onchange=()=>{vis[k]=toggle.checked;render()};sw.className="swatch";sw.dataset.layer=k;label.className="layer";amount.textContent=k==="estimate"?n(groups[k].n/6)+" edges":k==="collision"?n(counts.hit):k==="mesh"?n(shared.instances+counts.appearance):k==="floor"?n(counts.walk)+" cells":k==="terrain"?n(counts.walk)+" cells":k==="base"?n(counts.cells-counts.walk)+" cells":k==="wire"?n(groups[k].n/2)+" edges":n(groups[k].n);label.append(toggle,sw,document.createTextNode(title),amount);dom.append(label)}
 msg("placement",data.placement?.confidence==="seam_aligned_not_World_proven"?"두 타일은 보행 경계를 맞춰 연결했습니다. World 원본이 정한 배치는 확인되지 않았습니다.":"배치 신뢰도: "+text(data.placement?.confidence||"미확인"));
 if(tileId)msg("placement","타일 하나의 로컬 좌표입니다. 다른 타일과의 World 연결은 복원하지 않았습니다. 네이티브 짧은 보행 시험: "+(ti?.native_walk===true?"통과":"미확인"));
 if(tileVisual)msg("placement",ti?.visual_label+" · 타일 로컬, 연결된 World 아님");
 if(exitStudy)msg("placement","보행 경계가 맞는 곳은 연결 후보입니다. 원게임 타일 인접·포털 작동·층 전환을 확인한 것은 아닙니다.");
 else if(physics)msg("placement","타일 로컬 좌표 · 출구 "+({source:"원본 마커",estimated:"추정",unknown:"미확인"}[ti?.exit?.provenance]||"미확인")+" · 작동·타일 전환 미검증");
 msg("identity",physics?"표시한 시험은 출구 도달이나 작동 시험이 아닙니다.":"¹ 이름 기준 배치 수. 문틀은 통과 가능한 문이나 출구를 뜻하지 않습니다. 충돌과 외형은 별도입니다.");
 const summary={scene_sha256:sha,source_build:data.sources?.build,placement:data.placement,source_scene:scenes.map(x=>({id:x.id,name:x.name,layers:x.layers?.map(l=>({sno:l.sno,name:l.name,markers:l.markers,instances:l.instances})),raw_nav:x.raw_nav?{rows:x.raw_nav.rows,cols:x.raw_nav.cols}:null})),derived_terrain:data.terrain.source,collision:{shown:counts.hit,exported:data.collision.length,player_blocking:"렌더링만으로 판정하지 않음"},visual_meshes:{verified_shown:counts.appearance,exported:counts.visuals,shared_segments:shared.segments,shared_placed:shared.instances,source_triangles:shared.triangles,texture:"not reconstructed"},unresolved:issues,examples:data.unresolved.slice(0,5)};
 msg("details",JSON.stringify(summary,null,2));list();materialStatus();
}
function list(){const q=$("search").value.trim().toLowerCase(),target=$("list");target.replaceChildren();const sorted=q?names.filter(m=>[m.name,m.cat,m.id,m.raw.layer,m.s].join(" ").toLowerCase().includes(q)):names.filter(m=>m.cat);
 for(const m of sorted.slice(0,60)){const b=document.createElement("button");b.type="button";b.textContent=(m.cat?"["+m.cat+"] ":"")+(m.name||m.id)+"　·　"+m.raw.layer+"　·　"+m.s;b.onclick=()=>{current=m;render()};target.append(b)}}
function reset(){pan=[0,0];zoom=1;yaw=.52;pitch=.72;topview=false;msg("view","위에서 보기");render()}
function errorMessage(s){rendered=false;$("empty").hidden=false;msg("empty",s);msg("state","표시 대기");ctx.clearRect(0,0,overlay.width,overlay.height);if(gl){gl.clearColor(.058,.089,.116,1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT)}}
async function load(){
 const token=++loadId;cancelAnimationFrame(anim);anim=0;walk=null;stepIndex=0;$("routebar").hidden=true;$("reload").disabled=true;try{const r=await fetch(tileId?(exitStudy?"/api/physics-exits/":physics?"/api/physics/":"/api/tiles/")+tileId:"/api/scene",{cache:"no-store"});if(!r.ok)throw Error(r.status===503?"아직 실제 장면 파일이 없습니다.":"장면을 열 수 없습니다: "+r.status);
 const d=await r.json();if(token!==loadId)return;if(physics){d.markers=[];d.placement={confidence:"tile-local only"};vis.collision=true;}
 const mr=physics?null:await fetch(tileId?"/api/materials-tiles":"/api/materials",{cache:"no-store"});materialPack=mr?.ok?await mr.json():null;if(token!==loadId)return;
 vis.terrain=physics;vis.estimate=!(d.mesh_assets||[]).some(x=>x.segments.some(y=>y.verified&&y.role==="draw"));if(d.schema!=="exp011.throne.scene.v1")throw Error("지원하지 않는 schema: "+d.schema);
 sha=r.headers.get("X-Scene-SHA256")||"미확인";prepareGL();geometry(d);data=d;current=null;rendered=true;display();$("empty").hidden=true;reset();if(gl.getError()!==gl.NO_ERROR)throw Error("GPU 표시 오류");if(!tileId)await attachWalk(token);
 }catch(e){if(token===loadId){errorMessage(e.message);console.error(e)}}finally{if(token===loadId)$("reload").disabled=false}}
$("reload").onclick=load;$("search").oninput=list;$("reset").onclick=reset;$("view").onclick=()=>{topview=!topview;msg("view",topview?"입체로 보기":"위에서 보기");render()};
let drag;world.onpointerdown=e=>{drag=[e.clientX,e.clientY];world.setPointerCapture(e.pointerId)};
world.onpointermove=e=>{if(!drag)return;const dx=e.clientX-drag[0],dy=e.clientY-drag[1];drag=[e.clientX,e.clientY];if(e.shiftKey){pan[0]+=dx;pan[1]+=dy}else{yaw-=.008*dx;pitch=Math.max(.12,Math.min(1.54,pitch+.008*dy))}render()};
world.onpointerup=world.onpointercancel=()=>{drag=null};world.addEventListener("wheel",e=>{e.preventDefault();zoom=Math.max(.35,Math.min(15,zoom*Math.exp(-e.deltaY*.0015)));render()},{passive:false});
function materialStatus(){
 const text=shared.built===0?"원본 외형 없음 · 추정 경계와 지형만 표시":!vis.texture?"무채색 보기":shared.exactTextured+shared.estimatedTextured?
  "저해상도 CASC · 매핑 추정 "+fmt(shared.estimatedTextured)+" / 절차 추정 "+fmt(shared.built-shared.exactTextured-shared.estimatedTextured):
  "현재 재질 전부 추정 · 원본 형상 유지";
 msg("material-status",text)
}
$("material").onchange=e=>{vis.texture=e.target.checked;materialStatus();render()};
async function attachWalk(token){
 try{const res=await fetch("/api/walk");if(!res.ok)return;const d=await res.json();if(token!==loadId||d.scene_sha!==sha||!isArr(d.positions)||!d.positions.length||!d.positions.every((p,i)=>vec(p.xyz)&&Number.isInteger(p.tick)&&(i===0||p.tick>d.positions[i-1].tick)))return;
 walk=d;stepIndex=walk.positions.length-1;$("walktick").max=String(stepIndex);$("walktick").value=String(stepIndex);$("routebar").hidden=false;msg("walkplay","경로 재생");render();
 }catch(e){console.warn("native trace unavailable")}}
function drawWalk(){
 if(!walk||!$("showwalk").checked)return;const p=walk.positions,px=frame.px;
 ctx.beginPath();for(let i=0;i<p.length;i++){const [x,y]=project(p[i].xyz);if(!i)ctx.moveTo(x,y);else ctx.lineTo(x,y)}ctx.strokeStyle="#122321";ctx.lineWidth=4.6*px;ctx.stroke();ctx.strokeStyle="#8de7c4";ctx.lineWidth=2.3*px;ctx.stroke();const q=project(p[stepIndex].xyz);ctx.beginPath();ctx.arc(q[0],q[1],4*px,0,Math.PI*2);ctx.fillStyle="#edfff5";ctx.fill();label(p[0].xyz,"N02 · 원본 시작","#a9efcb");
 msg("walkstat",p[stepIndex].tick+" / "+p[p.length-1].tick+"틱 · 추정 포털 접근점"+(walk.reached?" 도착":" 미도달")+" · 포털 작동 "+(walk.exit_activated?"확인":"미확인"))}
$("walktick").oninput=e=>{cancelAnimationFrame(anim);anim=0;msg("walkplay","경로 재생");stepIndex=Number(e.target.value);render()};
$("showwalk").onchange=render;$("walkplay").onclick=()=>{if(!walk)return;if(anim){cancelAnimationFrame(anim);anim=0;msg("walkplay","경로 재생");return}if(stepIndex>=walk.positions.length-1)stepIndex=0;const start=performance.now(),base=stepIndex;msg("walkplay","일시정지");const advance=time=>{if(!walk)return;stepIndex=Math.min(walk.positions.length-1,base+Math.floor((time-start)*.12));$("walktick").value=stepIndex;render();if(stepIndex<walk.positions.length-1)anim=requestAnimationFrame(advance);else{anim=0;msg("walkplay","경로 재생")}};anim=requestAnimationFrame(advance)};
function renderPicker(){
 const select=$("tiles"), filter=tileVisual?$("coverage").value:"",selection=tileList.filter(t=>!filter||t.visual_status?.startsWith(filter));
 if(physics||tileVisual)select.replaceChildren();else select.querySelector("optgroup")?.remove();
 const group=document.createElement("optgroup");group.label="개별 타일 "+fmt(selection.length)+"개 · "+(catalogStats.complete?"검증 목록":"생성 중");
 for(const t of selection){const o=document.createElement("option");o.value=String(t.id);o.textContent=(physics?"":t.visual_status?.startsWith("source")?"원본 일부 · ":t.visual_status?"추정 · ":t.visual?"외형 · ":"지형 · ")+t.name+" · "+t.id;group.append(o)}
 select.append(group);if(!selection.some(x=>String(x.id)===tileId)&&(physics||tileVisual))tileId=String(selection[0]?.id??"");
 select.value=tileId;select.disabled=!selection.length&&(physics||tileVisual);
}
async function populate(){
 try{const r=await fetch(exitStudy?"/api/physics-exits":physics?"/api/physics":"/api/tiles");const j=await r.json();catalogStats=j;tileList=j.tiles||[];const select=$("tiles");renderPicker();
 select.onchange=async()=>{tileId=select.value;select.disabled=true;try{await load()}finally{select.disabled=false}};
 if(tileVisual){$("coverage-filter").hidden=false;$("coverage").onchange=async()=>{const before=tileId;renderPicker();if(tileId&&before!==tileId)await load()}};
 }catch(e){console.warn("tile index unavailable")}
}
new ResizeObserver(render).observe($("stage"));
if(physics){$("switchview").href="/";msg("switchview","왕좌 시각 Studio");$("material").closest("label").hidden=true;$("material-status").hidden=true;msg("title","185타일 물리 검사");populate().then(load)}else if(tileVisual){$("switchvisual").href="/";msg("switchvisual","왕좌 Studio");populate().then(load)}else{load();populate()}
