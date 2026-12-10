'use strict';
const el=id=>document.getElementById(id), world=el('world'), map=el('map');
const colors={collision:'#ffd272',teleport_ok:'#b89afa',teleport_blocked:'#ff7d87'};
const names={collision:'이동 제한',teleport_ok:'텔레포트 성공',teleport_blocked:'텔레포트 실패'};
let scene=null, live=false, pose=null, path=[], cursor=0, clock=0, speed=1, playing=false, prev=0, dirty=true, busy=false, epoch=0;
let orbit={yaw:-.8,pitch:.67,zoom:1}, drag=null, keys=new Set(), lastStep=0;
let lastAim=[1,0];
const terrainWorld=document.createElement('canvas'),terrainMap=document.createElement('canvas');let terrainKey='',mapKey='';
const clamp=(n,a,b)=>Math.max(a,Math.min(b,n));
const validPoint=p=>p&&['x','y','z','t'].every(k=>Number.isFinite(p[k]));
function install(d,mode){
  const v=d?.mesh?.vertices,f=d?.mesh?.faces,s=d?.source;
  if(!s||typeof s.engine!=='string'||!s.engine.trim()||typeof s.terrain!=='string'||!s.terrain.trim()||
     !Array.isArray(v)||!v.length||!Array.isArray(f)||!f.length||v.length>300000||f.length>500000||
     v.some(p=>!Array.isArray(p)||p.length!==3||p.some(x=>!Number.isFinite(x)))||
     f.some(tr=>!Array.isArray(tr)||tr.length!==3||tr.some(i=>!Number.isInteger(i)||i<0||i>=v.length)))throw Error('엔진·지형 정보 또는 3D 메시가 올바르지 않습니다.');
  const frames=d.frames??[];
  if(!Array.isArray(frames)||frames.length>100000||frames.some((p,i)=>!validPoint(p)||(i&&p.t<frames[i-1].t))||
    (d.pose!=null&&!validPoint(d.pose)))throw Error('엔진 포즈 또는 리플레이 시각이 올바르지 않습니다.');
  const lo=[Infinity,Infinity,Infinity],hi=[-Infinity,-Infinity,-Infinity];
  for(const p of v) for(let k=0;k<3;k++){lo[k]=Math.min(lo[k],p[k]);hi[k]=Math.max(hi[k],p[k]);}
  const center=hi.map((x,i)=>(x+lo[i])/2),span=Math.max(1,...hi.map((x,i)=>x-lo[i]));
  if(!Number.isFinite(span)||center.some(x=>!Number.isFinite(x)))throw Error('지형 좌표 범위가 올바르지 않습니다.');
  const surface=f.map((a,i)=>{
    const [p,q,r]=a.map(j=>v[j]), ab=q.map((x,k)=>x-p[k]), ac=r.map((x,k)=>x-p[k]);
    const n=[ab[1]*ac[2]-ab[2]*ac[1],ab[2]*ac[0]-ab[0]*ac[2],ab[0]*ac[1]-ab[1]*ac[0]];
    const light=Math.abs(n[0]*.22-n[1]*.34+n[2]*.914)/(Math.hypot(...n)||1);
    const hg=(p[2]+q[2]+r[2])/3;
    const k=clamp((hg-lo[2])/Math.max(.01,hi[2]-lo[2]),0,1);
    const blocked=!!d.mesh.blocked?.[i];
    const col=blocked?[49,38,50]:[24+27*k,54+47*k,69+44*k];
    return {a,fill:'rgb('+col.map(x=>Math.round(x*(.7+.46*light))).join(',')+')',blocked};
  });
  lastAim=[1,0];keys.clear();
  epoch++;scene={v,surface,frames,lo,hi,center,span,s,camera:d.camera}; live=mode==='live'&&d.controls===true;
  pose=frames[0]??d.pose??null;path=pose?[pose]:[];cursor=0;clock=frames[0]?.t??pose?.t??0;
  playing=false;orbit={yaw:-.8,pitch:.67,zoom:1};el('empty').hidden=true;
  el('source').textContent=s.engine+' / '+s.terrain+(s.id?' / '+s.id:'');
  el('play').disabled=frames.length<2;el('play').textContent='재생';el('seek').disabled=frames.length<2;
  el('seek').max=Math.max(0,frames.length-1);el('seek').value=0;
  el('tele').disabled=el('reset').disabled=!live;el('status').textContent=live?'실제 엔진으로 직접 조작':'파일 · 리플레이 전용';dirty=true;
}
function size(cv){const d=Math.min(2,window.devicePixelRatio||1);const w=Math.max(1,Math.round(cv.clientWidth*d)),h=Math.max(1,Math.round(cv.clientHeight*d));if(cv.width!==w||cv.height!==h){cv.width=w;cv.height=h}return [w,h];}
function project(w,h){const {center,span}=scene, {yaw,pitch,zoom}=orbit;
  const sy=Math.sin(yaw),cy=Math.cos(yaw),sp=Math.sin(pitch),cp=Math.cos(pitch),cam=span*1.56/zoom,foc=Math.min(w,h)*1.13;
  return ([x,y,z])=>{x-=center[0];y-=center[1];z-=center[2];const u=x*cy-y*sy,g=x*sy+y*cy;const depth=cam+g*cp-z*sp;
    return depth>span*.016?[w*.5+u*foc/depth,h*.52+(g*sp-z*cp)*foc/depth,depth]:null;};
}
function stroke(ctx,pts,c,w){ctx.beginPath();let seen=false;for(const p of pts){if(p){if(!seen)ctx.moveTo(p[0],p[1]);else ctx.lineTo(p[0],p[1]);seen=true;}else seen=false;}ctx.strokeStyle=c;ctx.lineWidth=w;ctx.stroke();}
function marker(ctx,p,color,r){if(!p)return;ctx.beginPath();ctx.arc(p[0],p[1],r,0,2*Math.PI);ctx.fillStyle=color;ctx.fill();}
function terrain(ctx,faces,pts,depth){let list=faces;
  if(depth) list=faces.map(o=>{const p=o.a.map(i=>pts[i]);return p.every(Boolean)?{...o,depth:p[0][2]+p[1][2]+p[2][2]}:null;}).filter(Boolean).sort((a,b)=>b.depth-a.depth);
  for(const o of list){const [a,b,c]=o.a.map(i=>pts[i]);if(!a||!b||!c)continue;ctx.beginPath();ctx.moveTo(a[0],a[1]);ctx.lineTo(b[0],b[1]);ctx.lineTo(c[0],c[1]);ctx.closePath();ctx.fillStyle=o.fill;ctx.fill();if(depth){ctx.strokeStyle='#8bb1d41c';ctx.lineWidth=.6;ctx.stroke();}}
}
function visuals(ctx,pr,detail){
  const xyz=p=>[p.x,p.y,p.z+scene.span*.005];
  const view=path.length>2000?path.slice(-2000):path;
  stroke(ctx,view.map((p,i)=>p.event==='teleport_ok'&&i?null:pr(xyz(p))),'#56e1bf',detail?2:1.5);
  view.forEach((p,i)=>{const event=p.event;if(event==='teleport_ok'&&i)stroke(ctx,[pr(xyz(view[i-1])),pr(xyz(p))],colors[event],detail?2:1.5);
    if(colors[event])marker(ctx,pr(xyz(p)),colors[event],detail?4:3);
  });
  if(pose){const pp=pr(xyz(pose));marker(ctx,pp,'#effffc',detail?6:4);marker(ctx,pp,'#56e1bf',detail?3:2);
    const cam=pose.camera??scene.camera;
    if(Array.isArray(cam?.corners)&&cam.corners.length>=3&&cam.corners.every(p=>Array.isArray(p)&&p.length===3&&p.every(Number.isFinite)))stroke(ctx,[...cam.corners,cam.corners[0]].map(pr),'#a7caff',1.25);
  }
}
function paint(){
  const [w,h]=size(world),ctx=world.getContext('2d');ctx.clearRect(0,0,w,h);
  const [mw,mh]=size(map),mc=map.getContext('2d');mc.clearRect(0,0,mw,mh);
  if(!scene)return;
  const pr=project(w,h),nextTerrainKey=[epoch,w,h,orbit.yaw,orbit.pitch,orbit.zoom].join('/');
  if(nextTerrainKey!==terrainKey){terrainWorld.width=w;terrainWorld.height=h;terrain(terrainWorld.getContext('2d'),scene.surface,scene.v.map(pr),true);terrainKey=nextTerrainKey;}
  ctx.drawImage(terrainWorld,0,0);visuals(ctx,pr,true);
  const {center,hi,lo}=scene,b=Math.min((mw-14)/Math.max(1,hi[0]-lo[0]),(mh-14)/Math.max(1,hi[1]-lo[1]));
  const mp=([x,y])=>[mw/2+(x-center[0])*b,mh/2-(y-center[1])*b],nextMapKey=[epoch,mw,mh].join('/');
  if(nextMapKey!==mapKey){terrainMap.width=mw;terrainMap.height=mh;terrain(terrainMap.getContext('2d'),scene.surface,scene.v.map(mp),false);mapKey=nextMapKey;}
  mc.drawImage(terrainMap,0,0);visuals(mc,mp,false);
  el('hud').textContent=pose?'XYZ  '+[pose.x,pose.y,pose.z].map(n=>n.toFixed(2)).join('  /  '):'지형 로드 완료 · 포즈 없음';
  el('time').textContent=(pose?.t??0).toFixed(2)+' s';
  el('eventLog').replaceChildren(...path.filter(p=>names[p.event]).slice(-6).reverse().map(p=>{const li=document.createElement('li');li.textContent=p.t.toFixed(2)+'s · '+names[p.event];li.style.color=colors[p.event];return li;}));
}
function seek(i){cursor=i;pose=scene.frames[i];path=scene.frames.slice(Math.max(0,i-1999),i+1);el('seek').value=i;dirty=true;}
function movementDirection(){
  return [
    Number(keys.has('d')||keys.has('arrowright'))-Number(keys.has('a')||keys.has('arrowleft')),
    Number(keys.has('w')||keys.has('arrowup'))-Number(keys.has('s')||keys.has('arrowdown'))
  ];
}
function teleport(){
  const current=movementDirection();
  if(current[0]||current[1])lastAim=current;
  const [x,y]=lastAim,k=.5/Math.hypot(x,y);
  return step(x*k,y*k,true);
}
function advance(ms){
  if(playing&&scene){const f=scene.frames;clock+=Math.min(.25,(ms-prev)/1000)*speed;
    let a=cursor,b=f.length-1;
    while(a<b){const m=Math.ceil((a+b)/2);if(f[m].t<=clock)a=m;else b=m-1;}
    if(a!==cursor)seek(a);if(cursor===f.length-1){playing=false;el('play').textContent='재생';}
  }
  prev=ms;
  if(live&&!playing&&ms-lastStep>85){
    const [dx,dy]=movementDirection();
    if(dx||dy){lastAim=[dx,dy];lastStep=ms;step(dx,dy,false);}
  }
  if(dirty){paint();dirty=false;}requestAnimationFrame(advance);
}
async function rpc(url,body){const r=await fetch(url,{method:body?'POST':'GET',cache:'no-store',headers:body?{'Content-Type':'application/json'}:{},body:body?JSON.stringify(body):undefined});if(!r.ok)throw Error('엔진 응답 HTTP '+r.status);return r.json();}
async function step(x,y,teleport){
  if(!live||busy)return;busy=true;const e=epoch;
  try{
    const ans=await rpc('/api/step',{move:[x,y],teleport});
    if(epoch!==e)return;if(!validPoint(ans.pose))throw Error('엔진 포즈 응답 오류');
    playing=false;el('play').textContent='재생';pose={...ans.pose,event:ans.event??ans.pose.event};path.push(pose);if(path.length>2000)path.shift();
    el('status').textContent='실제 엔진으로 직접 조작';dirty=true;
  }catch(err){if(epoch===e)el('status').textContent=err.message;}finally{busy=false;}
}
el('reset').onclick=async()=>{if(!live||busy)return;busy=true;const e=epoch;try{const ans=await rpc('/api/reset',{});if(e!==epoch)return;if(!validPoint(ans.pose))throw Error('리셋 포즈 응답 오류');playing=false;el('play').textContent='재생';pose=ans.pose;path=[pose];lastAim=[1,0];keys.clear();dirty=true;}catch(err){if(e===epoch)el('status').textContent=err.message;}finally{busy=false;}};
el('tele').onclick=teleport;
el('play').onclick=()=>{if(!scene||scene.frames.length<2)return;if(!playing){if(cursor===scene.frames.length-1)seek(0);clock=scene.frames[cursor].t;}playing=!playing;el('play').textContent=playing?'일시정지':'재생';};
el('seek').oninput=e=>{if(!scene)return;seek(Number(e.target.value));clock=pose.t;};
document.querySelectorAll('[data-speed]').forEach(b=>b.onclick=()=>{speed=Number(b.dataset.speed);document.querySelectorAll('[data-speed]').forEach(x=>x.setAttribute('aria-pressed',String(x===b)));});
el('home').onclick=()=>{orbit={yaw:-.8,pitch:.67,zoom:1};dirty=true;};
el('open').onchange=async e=>{const f=e.target.files[0];if(!f)return;try{if(f.size>100e6)throw Error('JSON 파일이 너무 큽니다. 지형을 작은 영역으로 내보내 주세요.');install(JSON.parse(await f.text()),'file');}catch(err){el('status').textContent=err.message;}finally{e.target.value='';}};
world.onpointerdown=e=>{drag=[e.clientX,e.clientY];world.setPointerCapture(e.pointerId);};
world.onpointermove=e=>{if(!drag)return;orbit.yaw+=(e.clientX-drag[0])*.008;orbit.pitch=clamp(orbit.pitch+(e.clientY-drag[1])*.008,.14,1.48);drag=[e.clientX,e.clientY];dirty=true;};
world.onpointerup=world.onpointercancel=()=>{drag=null;};
world.addEventListener('wheel',e=>{e.preventDefault();orbit.zoom=clamp(orbit.zoom*Math.exp(-e.deltaY*.001),.45,3.2);dirty=true;},{passive:false});
window.addEventListener('keydown',e=>{if(!live||/^(INPUT|SELECT|TEXTAREA)$/.test(e.target.tagName))return;const k=e.key.toLowerCase();if(k===' '){if(e.target.tagName==='BUTTON')return;e.preventDefault();if(!e.repeat)teleport();}else if(['w','a','s','d','arrowup','arrowdown','arrowleft','arrowright'].includes(k)){e.preventDefault();keys.add(k);}});
window.addEventListener('keyup',e=>keys.delete(e.key.toLowerCase()));window.addEventListener('blur',()=>keys.clear());window.addEventListener('resize',()=>{dirty=true;});
if(location.protocol!=='file:') rpc('/api/bootstrap').then(d=>{if(!scene)install(d,'live');}).catch(e=>{if(!scene)el('status').textContent='엔진 미연결 · '+e.message;});
requestAnimationFrame(advance);
