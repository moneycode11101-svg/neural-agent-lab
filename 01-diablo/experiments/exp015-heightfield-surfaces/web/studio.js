import makeEngine from './engine.mjs';
(() => {
 const $=id=>document.getElementById(id), cv=$('walkDebugCanvas');
 const ctx=cv.getContext('2d');let view=null,source=0,enginePromise,exp15=null;
 const engine=()=>enginePromise ||= makeEngine();
 $('localPack').onchange=async()=>{
  const file=$('localPack').files[0];if(!file)return;
  try{
   if(file.size>48*1024*1024)throw Error('팩 크기는 48 MB까지입니다.');
   const data=new Uint8Array(await file.arrayBuffer()), magic=String.fromCharCode(...data.slice(0,4));
   if(!['DBA1','DBA2'].includes(magic))throw Error('DBA1 또는 DBA2 팩이 아닙니다.');
   const mod=await engine();mod.FS.writeFile('/local.dba',data);source=magic==='DBA2'?1:2;
   $('packStatus').textContent='기기에서 읽은 '+magic+' 팩 · 이 탭의 메모리에만 보관';
   $('walkDebugSeed').value=source===1?'13-3-2082':'12-1-14';$('walkDebugSeed').onchange();await load();
  }catch(e){$('packStatus').textContent=e.message;}
 };
 $('resetPack').onclick=async()=>{if(source){try{(await engine()).FS.unlink('/local.dba');}catch{}}source=0;$('localPack').value='';$('packStatus').textContent='합성 타일 사용 중';$('walkDebugSeed').value='13-1-2002';$('walkDebugSeed').onchange();await load();};
 $('walkDebugSeed').onchange=()=>{const [v,f,s]=$('walkDebugSeed').value.split('-');$('floor').value=f;$('seed').value=s;};
 
 const set=(id,s)=>{$(id).textContent=s;};
 function draw(){
  if(!view)return;const r=view[$('walkDebugMode').value], ww=cv.clientWidth, hh=cv.clientHeight;
  cv.width=Math.max(1,Math.round(ww*devicePixelRatio));cv.height=Math.max(1,Math.round(hh*devicePixelRatio));
  ctx.setTransform(devicePixelRatio,0,0,devicePixelRatio,0,0);ctx.fillStyle='#101825';ctx.fillRect(0,0,ww,hh);
  const scale=Math.min((ww-32)/view.w,(hh-32)/view.h), x0=(ww-view.w*scale)/2,y0=(hh-view.h*scale)/2;
  const at=p=>[x0+p[0]*scale,y0+p[1]*scale];const mapmode=$('walkDebugLayer').value;
  const minZ=view.terrain.reduce((v,p)=>Math.min(v,p[2]),Infinity),maxZ=view.terrain.reduce((v,p)=>Math.max(v,p[2]),-Infinity);
  for(const p of view.terrain){let x=at(p); if(mapmode==='clearance')ctx.fillStyle=p[3]<view.radius?'#e8737a':p[3]<.7?'#d5a34d':p[3]<1.2?'#428598':'#34604f';
   else if(mapmode==='height'){let q=(p[2]-minZ)/Math.max(.05,maxZ-minZ);ctx.fillStyle='hsl('+String(210-175*q)+' 45% 52%)';}
   else if(mapmode==='slope'){ctx.fillStyle=p[6]>45?'#e47771':p[6]>25?'#bc965b':'#48718a';}
   else ctx.fillStyle=p[5]?'#a07ebf':'#38657b';ctx.fillRect(x[0]-scale,x[1]-scale,2*scale+1,2*scale+1);
  }
  function path(seq,color,width,dash=[]){if(seq.length<2)return;ctx.beginPath();for(let i=0;i<seq.length;++i){const q=at(seq[i]);i?ctx.lineTo(...q):ctx.moveTo(...q);}ctx.strokeStyle=color;ctx.lineWidth=width;ctx.setLineDash(dash);ctx.stroke();ctx.setLineDash([]);}
  if($('walkDebugSeams').checked)for(const seg of view.seams||[])path(seg,'#73d9ff',1.3);
  path(r.waypoints,'#ffcb69',1.4,[4,4]);path(r.trace,'#7ee4ad',2.25);
  if(r.contact){const c=r.contact;const xy=at(c.center),stop=at(c.stuck);ctx.strokeStyle='#e58ae0';ctx.lineWidth=2;ctx.beginPath();ctx.arc(xy[0],xy[1],Math.max(3,view.radius*scale),0,2*Math.PI);ctx.stroke();
   ctx.fillStyle='#ff6b74';ctx.beginPath();ctx.arc(stop[0],stop[1],4,0,2*Math.PI);ctx.fill();
   if(c.normal_type==='sweep response')path([c.center,[c.center[0]+2*c.normal[0],c.center[1]+2*c.normal[1]]],'#ffffff',2);}
  set('walkDebugResult',(r.done?'완주':'미완주')+' · 충돌 보고 '+r.collisions+' · 정지 '+r.stuck.toFixed(3)+'초 · 후보 재시도 '+r.replans+' · 실제 반경 '+view.radius+' WU'+(r.contact?' · 접촉 '+r.contact.source+' · 법선 '+(r.contact.normal_type==='sweep response'?'엔진 스윕 응답':'실물 법선 없음'):''));
 }

 function draw15(){
  if(!exp15)return;const c=$('section15'),ct=c.getContext('2d'),w=c.clientWidth,h=340;c.width=w*devicePixelRatio;c.height=h*devicePixelRatio;ct.scale(devicePixelRatio,devicePixelRatio);ct.fillStyle='#101825';ct.fillRect(0,0,w,h);
  const a=exp15.section.filter(p=>p[7]),zs=a.flatMap(p=>[p[1],p[2],p[3],p[4],p[5]]).concat([exp15.center[2],exp15.center[2]+exp15.height]);if(!a.length)return;
  const lo=Math.min(...zs)-.5,hi=Math.max(...zs)+1,left=a[0][0]-.5,right=a.at(-1)[0]+.5,sx=(w-60)/(right-left),sz=230/Math.max(2,hi-lo);
  const xy=(x,z,depth=0)=>[30+(x-left)*sx+depth*13,285-(z-lo)*sz-depth*9];
  const line=(pts,color,width=2)=>{ct.strokeStyle=color;ct.lineWidth=width;ct.beginPath();pts.forEach((p,i)=>i?ct.lineTo(...p):ct.moveTo(...p));ct.stroke();};
  for(const p of a){const x=p[0];for(const [k,color,depth] of [[2,'#81909d',0],[3,'#ffcb69',1]])line([xy(x-.5,p[k],depth),xy(x+.5,p[k],depth)],color,3);
   const pt=xy(x,p[1],.5);ct.fillStyle='#65eadb';ct.beginPath();ct.arc(...pt,3,0,7);ct.fill();const len=Math.hypot(p[8],p[9],1);line([xy(x,p[3],1),xy(x-.35*p[8]/len,p[3]+.35/len,1)],'#fff',1);
  }
  for(const p of exp15.spans){line([xy(p[0]-.48,p[2],1),xy(p[0]+.48,p[2],1)],'#c093ed',4);ct.fillStyle='#d1b8f3';ct.font='12px system-ui';ct.fillText('S'+p[3],...xy(p[0],p[2]+.1,1));}
  const [x,y,z]=exp15.center,base=xy(x,z,1),top=xy(x,z+exp15.height,1),rw=Math.max(5,exp15.radius*sx);ct.strokeStyle='#ed86bb';ct.lineWidth=2;ct.beginPath();ct.ellipse(...base,rw,5,0,0,7);ct.ellipse(...top,rw,5,0,0,7);ct.moveTo(base[0]-rw,base[1]);ct.lineTo(top[0]-rw,top[1]);ct.moveTo(base[0]+rw,base[1]);ct.lineTo(top[0]+rw,top[1]);ct.stroke();
  ct.fillStyle='#dce8ef';ct.font='14px system-ui';ct.fillText('X–Z 단면 · Y='+y.toFixed(1)+' · WU · 법선은 변환 삼각형 기준',18,24);
  const nearby=exp15.spans.filter(p=>Math.abs(p[0]-x)<.6&&p[1]>z+.001).map(p=>p[1]-z);const head=nearby.length?Math.min(...nearby):null;
  $('metrics15').textContent='원본 셀 중심 RMSE '+exp15.rmse.toFixed(4)+' WU · 45° 초과 셀 '+exp15.steepCells+' · 단면 머리 공간 '+(head===null?'상부 등록 형상 없음 (안전함의 증명 아님)':head.toFixed(3)+' WU')+' · WALK '+(exp15.candidate.done?'완주':'실패')+' · TP '+(exp15.tp.done?'완주':'실패')+' · 지지/경사 최초 거부 '+(exp15.candidate.contact?.source||'없음');
 }
 async function load15(){const mod=await engine();const run=mod.cwrap('studio_exp15','string',['number','number','number','number']);const raw=run(source,Number($('floor').value),Number($('seed').value),Number($('variant15').value));if(raw.startsWith('ERROR:')){$('status15').textContent=raw;return;}exp15=JSON.parse(raw);$('status15').textContent=(source?'로컬 CASC 기반 팩':'합성 타일')+' · '+String.fromCharCode(65+exp15.variant)+' · 동일 계획 경로/동일 제어기, 입력은 피드백에 따라 달라짐';draw15();}
 $('variant15').onchange=load15;window.addEventListener('resize',draw15);
 async function load(){
  const f=Number($('floor').value), s=Number($('seed').value);
  if(!Number.isInteger(s)||s<0||s>4294967295){set('walkDebugStatus','시드는 0~4294967295 정수여야 합니다.');return;}
  $('walkDebugLoad').disabled=true;set('walkDebugStatus','브라우저에서 계산 중…');
  try{await new Promise(requestAnimationFrame);const mod=await engine();const run=mod.cwrap('studio_run','string',['number','number','number']);const raw=run(source,f,s);if(raw.startsWith('ERROR:'))throw Error(raw.slice(7));view=JSON.parse(raw);await load15();set('walkDebugStatus',(source?'기기에서 읽은 팩':'합성 타일')+' · '+view.floor+'층 · 시드 '+view.seed+' · 맵 '+view.hash+' · WASM');draw();}
  catch(e){set('walkDebugStatus','재생 실패: '+e.message);}finally{$('walkDebugLoad').disabled=false;}
 }
 $('walkDebugLoad').onclick=load;
 for(const id of ['walkDebugMode','walkDebugLayer','walkDebugSeams'])$(id).onchange=draw;
 window.addEventListener('resize',draw);
 load();
})();
