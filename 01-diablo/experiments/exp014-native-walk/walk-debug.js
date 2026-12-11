'use strict';
(() => {
 const $=id=>document.getElementById(id), cv=$('walkDebugCanvas');
 const ctx=cv.getContext('2d');let view=null;
 const set=(id,s)=>{$(id).textContent=s;};
 function draw(){
  if(!view)return;const r=view[$('walkDebugMode').value], ww=cv.clientWidth, hh=cv.clientHeight;
  cv.width=Math.max(1,Math.round(ww*devicePixelRatio));cv.height=Math.max(1,Math.round(hh*devicePixelRatio));
  ctx.setTransform(devicePixelRatio,0,0,devicePixelRatio,0,0);ctx.fillStyle='#101825';ctx.fillRect(0,0,ww,hh);
  const scale=Math.min((ww-32)/view.w,(hh-32)/view.h), x0=(ww-view.w*scale)/2,y0=(hh-view.h*scale)/2;
  const at=p=>[x0+p[0]*scale,y0+p[1]*scale];const mapmode=$('walkDebugLayer').value;
  const minZ=Math.min(...view.terrain.map(p=>p[2])),maxZ=Math.max(...view.terrain.map(p=>p[2]));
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
 async function load(){
  const [v,f,s]=$('walkDebugSeed').value.split('-');$('walkDebugLoad').disabled=true;set('walkDebugStatus','네이티브 실험 재생 중…');
  try{const r=await fetch('/api/walk-debug',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({version:Number(v),floor:Number(f),seed:Number(s)})});if(!r.ok)throw Error('HTTP '+r.status);view=await r.json();set('walkDebugStatus','EXP-'+view.version+' · '+view.floor+'층 · 시드 '+view.seed+' · 동일 맵 '+view.hash);draw();}
  catch(e){set('walkDebugStatus','재생 실패: '+e.message);}finally{$('walkDebugLoad').disabled=false;}
 }
 $('walkDebugLoad').onclick=load;
 for(const id of ['walkDebugMode','walkDebugLayer','walkDebugSeams'])$(id).onchange=draw;
 window.addEventListener('resize',draw);
 fetch('/api/walk-debug-ready').then(r=>r.ok?r.json():{}).then(d=>{if(d.available)$('walkDebug').hidden=false;}).catch(()=>{});
})();
