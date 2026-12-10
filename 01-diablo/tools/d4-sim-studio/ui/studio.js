'use strict';
const el=id=>document.getElementById(id);
const world=el('world'), engine=el('engine'), overlay=el('engine-overlay'), freeOverlay=el('world-overlay');
const vector=(a,b,op)=>a.map((v,i)=>op(v,b[i]));
const add=(a,b)=>vector(a,b,(x,y)=>x+y), sub=(a,b)=>vector(a,b,(x,y)=>x-y);
const mul=(a,s)=>a.map(v=>v*s), dot=(a,b)=>a.reduce((s,v,i)=>s+v*b[i],0);
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
const norm=a=>mul(a,1/Math.hypot(...a)), clamp=(v,a,b)=>Math.max(a,Math.min(b,v));
const palette={blue:'#9abef0',mint:'#67e1c4',purple:'#c5a1ff',amber:'#ffcd77',red:'#ff8892'};
const engineGeometry={camera_offset:[9.5600004196167,9.5600004196167,14.5],
  look_offsets:[[.25,.25,-.20000000298023224],[.25,.25,-.20000000298023224],[.25,.25,.5]],
  near_depth:.05,far_depth:500,reference_aspect:16/9};
const clickNames=['NO_HIT','APPROACHING','OPENED','PERMANENT_OBSTACLE','ACTIVATED','WALK_TARGET'];
const tpNames=['NO_HIT','BLOCKED','LANDED','NOT_READY'];
const detectionNames=['GATE','ALTAR','RED_PORTAL','INTERACT_PROMPT','OBSTACLE'];
const stateNames=['IDLE','WALK','TP_CAST','TP_RECOVERY','ATTACK_LOCK'];
const keys=new Set(), movementKeys=['w','a','s','d','arrowup','arrowdown','arrowleft','arrowright'];
const initialOrbit=()=>({yaw:-.86,pitch:.82,zoom:1,pan:[0,0,0]});
let orbit=initialOrbit(), drag=null, data=null, frame=null, terrain=null, cameraView=null, worldView=null, aim=null;
let path=[], events=[], busy=false, checkpoint=null, dirty=true, dirtyFields=false, frameError=null;
let running=false, savedPath=[], savedEvents=[];
let lastStep=0, moving=false, stickSent=[0,0];
function geometry(s){
  const {cols,rows,origin,cell_size:cell,heights,walkable}=s;
  const out=new Float32Array(cols*rows*36), lo=[Infinity,Infinity,Infinity], hi=[-Infinity,-Infinity,-Infinity];
  let k=0;
  for(let y=0;y<rows;y++)for(let x=0;x<cols;x++){
    const i=y*(cols+1)+x, x0=origin[0]+x*cell, y0=origin[1]+y*cell;
    const a=[x0,y0,heights[i]], b=[x0+cell,y0,heights[i+1]];
    const c=[x0+cell,y0+cell,heights[i+cols+2]], d=[x0,y0+cell,heights[i+cols+1]];
    const walk=!!walkable[y*cols+x];
    const color=walk?[.23,.45,.50]:[.105,.128,.18];
    if(walk)for(const p of [a,b,c,d])for(let j=0;j<3;j++){lo[j]=Math.min(lo[j],p[j]);hi[j]=Math.max(hi[j],p[j]);}
    for(const tri of [[a,b,c],[a,c,d]]){
      const light=.69+.31*Math.abs(dot(norm(cross(sub(tri[1],tri[0]),sub(tri[2],tri[0]))),[.36,-.3,.883]));
      for(const p of tri){
        const gain=light*clamp(1+p[2]*.009,.66,1.38);
        out.set([...p,...mul(color,gain)],k);k+=6;
      }
    }
  }
  const center=mul(add(lo,hi),.5), span=Math.max(1,...sub(hi,lo));
  return {out,center,span};
}
function glView(canvas,vertices){
  const gl=canvas.getContext('webgl',{antialias:true,alpha:false});
  if(!gl)return null;
  const vertex=`attribute vec3 pos; attribute vec3 rgb; varying vec3 vColor;
uniform vec3 eye; uniform vec3 right; uniform vec3 up; uniform vec3 forward;
uniform vec2 halfTan; uniform vec2 planes; uniform vec2 viewport;
void main(){
  vec3 d=pos-eye; float z=dot(forward,d); float n=planes.x; float f=planes.y;
  gl_Position=vec4(dot(right,d)/halfTan.x,viewport.x*dot(up,d)/halfTan.y+viewport.y*z,((f+n)*z-2.0*f*n)/(f-n),z);
  vColor=rgb;
}`;
  const fragment=`precision mediump float; varying vec3 vColor;
void main(){gl_FragColor=vec4(vColor,1.0);}`;
  const program=gl.createProgram();
  for(const [kind,source] of [[gl.VERTEX_SHADER,vertex],[gl.FRAGMENT_SHADER,fragment]]){
    const shader=gl.createShader(kind);gl.shaderSource(shader,source);gl.compileShader(shader);
    if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(shader));
    gl.attachShader(program,shader);
  }
  gl.linkProgram(program);if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
  gl.useProgram(program);
  const buffer=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,buffer);gl.bufferData(gl.ARRAY_BUFFER,vertices,gl.STATIC_DRAW);
  for(const [key,offset] of [['pos',0],['rgb',12]]){
    const i=gl.getAttribLocation(program,key);
    gl.enableVertexAttribArray(i);gl.vertexAttribPointer(i,3,gl.FLOAT,false,24,offset);
  }
  const u=Object.fromEntries(['eye','right','up','forward','halfTan','planes','viewport'].map(k=>[k,gl.getUniformLocation(program,k)]));
  gl.enable(gl.DEPTH_TEST);
  return (camera,w,h)=>{
    gl.viewport(0,0,w,h);gl.clearColor(.038,.063,.092,1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
    for(const k of ['eye','right','up','forward'])gl.uniform3fv(u[k],camera[k]);
    gl.uniform2fv(u.halfTan,[camera.tx,camera.ty]);gl.uniform2fv(u.planes,[camera.near,camera.far]);
    gl.uniform2fv(u.viewport,[1-camera.title,-camera.title]);gl.drawArrays(gl.TRIANGLES,0,vertices.length/6);
  };
}
function camera(eye,target,tx,ty,near,far,title=0){
  const forward=norm(sub(target,eye)),right=norm(cross(forward,[0,0,1])),up=norm(cross(right,forward));
  const project=(p,w=1,h=1)=>{
    const rel=sub(p,eye),z=dot(forward,rel);
    return z<near||z>far?null:[(.5+dot(right,rel)/(2*z*tx))*w,
      (title+(.5-dot(up,rel)/(2*z*ty))*(1-title))*h];
  };
  const ray=(u,v)=>add(forward,add(mul(right,(2*u-1)*tx),mul(up,(1-2*v)*ty)));
  return {eye,forward,right,up,tx,ty,near,far,title,project,ray};
}
function calibrated(){
  const c=data.calibration, g=data.camera_geometry??engineGeometry;
  const player=frame.truth.player_xyz, o=frame.truth.observer_id, target=add(player,g.look_offsets[o]);
  const eye=add(c.pose_convention===0?player:target,mul(g.camera_offset,c.zoom[o]));
  const aspect=c.width/(c.frame_height-c.title_bar_pixels);
  const divisor=c.fov_convention===0?1:c.fov_convention===1?aspect:g.reference_aspect;
  const ty=Math.tan(c.fov_radians/2)/divisor;
  return camera(eye,target,ty*aspect,ty,g.near_depth,g.far_depth,c.title_bar_pixels/c.frame_height);
}
function free(w,h){
  const {yaw,pitch,zoom,pan}=orbit, p=Math.cos(pitch), radius=terrain.span*1.18/zoom;
  const center=add(terrain.center,pan);
  const offset=[Math.cos(yaw)*p,Math.sin(yaw)*p,Math.sin(pitch)];
  return camera(add(center,mul(offset,radius)),center,.43*w/h,.43,.05,Math.max(500,terrain.span*8));
}
function size(canvas){
  const d=Math.min(2,devicePixelRatio||1), w=Math.max(1,Math.round(canvas.clientWidth*d)), h=Math.max(1,Math.round(canvas.clientHeight*d));
  if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h;}
  return [w,h];
}
function lines(ctx,pts,color,width=1){
  ctx.beginPath();let started=false;
  for(const p of pts){if(!p){started=false;continue;}if(started)ctx.lineTo(p[0],p[1]);else ctx.moveTo(p[0],p[1]);started=true;}
  ctx.strokeStyle=color;ctx.lineWidth=width;ctx.stroke();
}
function point(ctx,p,r,color){
  if(!p)return;ctx.beginPath();ctx.arc(p[0],p[1],r,0,2*Math.PI);ctx.fillStyle=color;ctx.fill();
}
function label(ctx,t,x,y){ctx.fillStyle='#c3d4e8';ctx.fillText(t,x,y);}
function drawFree(cam,game,w,h){
  const ctx=freeOverlay.getContext('2d');ctx.clearRect(0,0,w,h);
  const project=p=>cam.project(p,w,h), p=frame.truth.player_xyz;
  lines(ctx,path.map(n=>project(n.xyz)),palette.mint,2);
  for(let i=1;i<path.length;i++)if(path[i].tp===2)lines(ctx,[project(path[i-1].xyz),project(path[i].xyz)],palette.purple,2.5);
  const corners=[[0,0],[1,0],[1,1],[0,1]].map(([u,v])=>add(game.eye,mul(game.ray(u,v),Math.hypot(...sub(game.eye,p)))));
  const eye=project(game.eye);
  for(const target of corners)lines(ctx,[eye,project(target)],'#9abef081',1);
  lines(ctx,[...corners,corners[0]].map(project),'#9abef081',1.5);
  point(ctx,eye,4,palette.blue);point(ctx,project(p),6,'#071316');point(ctx,project(p),4,palette.mint);
}
function drawSensors(cam,w,h){
  const ctx=overlay.getContext('2d'), o=frame.observation, valid=o.valid_mask, top=h*cam.title;
  const d=Math.min(2,devicePixelRatio||1);
  ctx.clearRect(0,0,w,h);ctx.font=`${11*d}px ui-monospace,monospace`;
  if(top>0){ctx.fillStyle='#172332';ctx.fillRect(0,0,w,top);if(top>=12*d)label(ctx,'FRAME',9*d,Math.min(top-2*d,13*d));}
  point(ctx,cam.project(frame.truth.player_xyz,w,h),4*d,palette.mint);
  if(valid&8)for(const {kind,frame_rect:r} of o.detections.slice(0,o.detection_count)){
    ctx.strokeStyle=palette.amber;ctx.lineWidth=d;ctx.strokeRect(r[0]*w,r[1]*h,(r[2]-r[0])*w,(r[3]-r[1])*h);
    label(ctx,detectionNames[kind]??kind,r[0]*w+3*d,Math.max(top+11*d,r[1]*h-3*d));
  }
  if(aim){
    const [x,y]=[aim[0]*w,aim[1]*h];ctx.strokeStyle=palette.purple;ctx.lineWidth=d;
    ctx.strokeRect(x-5*d,y-5*d,10*d,10*d);
  }
  if(!(valid&54))return;
  const n=Math.min(w*.22,h*.36), x=w-n-11*d, y=top+13*d, center=[x+n/2,y+n/2], px=n/84;
  ctx.fillStyle='#071018e8';ctx.fillRect(x-4*d,y-4*d,n+8*d,n+21*d);
  if(valid&48){
    ctx.fillStyle='#529999';
    for(let i=0;i<84*84;i++){
      const v=(valid&16)?o.floor_mask_bytes[i]:(o.floor_mask_bits[i>>3]>>(i&7))&1;
      if(v)ctx.fillRect(x+(i%84)*px,y+Math.floor(i/84)*px,px+.1,px+.1);
    }
  }
  const goal=(p,color)=>point(ctx,[center[0]+p[0]*n/2,center[1]+p[1]*n/2],3*d,color);
  if(valid&4){if(o.exit_valid)goal(o.exit_offset,palette.amber);if(o.entrance_valid)goal(o.entrance_offset,palette.purple);}
  if(valid&2){
    const b=n/data.calibration.minimap_span_px;
    ctx.save();ctx.beginPath();ctx.rect(x,y,n,n);ctx.clip();
    lines(ctx,[center,[center[0]+o.odom_dx_map*b,center[1]+o.odom_dy_map*b]],palette.amber,2*d);ctx.restore();
  }
  point(ctx,center,2.8*d,palette.mint);ctx.strokeStyle='#668395';ctx.lineWidth=d;ctx.strokeRect(x,y,n,n);
  label(ctx,'84 × 84',x,y+n+12*d);
}
function paint(){
  if(!frame)return;
  const [w,h]=size(world),[ew,eh]=size(engine);size(freeOverlay);size(overlay);
  const g=calibrated(), f=free(w,h);
  if(worldView)worldView(f,w,h);if(cameraView)cameraView(g,ew,eh);
  drawFree(f,g,w,h);drawSensors(g,ew,eh);
}
function reportEvents(r){
  return [r.click_outcome<clickNames.length&&('CLICK '+clickNames[r.click_outcome]),
    r.tp_outcome<tpNames.length&&('TP '+tpNames[r.tp_outcome]),r.collided&&'COLLISION',
    r.opened_actor_id>=0&&('OPENED '+r.opened_actor_id),r.activated_actor_id>=0&&('ACTIVATED '+r.activated_actor_id)].filter(Boolean);
}
function fields(){
  const o=frame.observation,t=frame.truth;
  el('position').textContent='XYZ '+t.player_xyz.map(n=>n.toFixed(2)).join(' / ');
  el('hud').textContent=`tick ${o.tick} · ${stateNames[o.exec_state]??o.exec_state} · TP ${o.tp_charges} / ${o.tp_cooldown_s.toFixed(2)} s · MAP ${o.map_open?'ON':'OFF'}`;
  el('sensor').textContent=`odom ${o.odom_dx_map.toFixed(2)}, ${o.odom_dy_map.toFixed(2)} px · 검출 ${o.detection_count}`;
  el('observer').value=String(t.observer_id);
  el('event').textContent=(reportEvents(frame.report).join(' · ')||'—')+' · #'+frame.state_hash;
  el('log').replaceChildren(...events.slice(-6).reverse().map(([tick,event])=>{
    const item=document.createElement('li');item.textContent=tick+' · '+event;return item;
  }));
  for(const key of ['action','truth','report','observation'])el(key).textContent=JSON.stringify(frame[key],null,2);
}
function receive(next,mode='step'){
  frame=next;
  if(mode==='reset'){path=[];events=[];aim=null;el('uv').textContent='UV —';}
  if(mode!=='keep'){
    if(path.length===1024)path.shift();path.push({xyz:next.truth.player_xyz,tp:next.report.tp_outcome});
    const event=reportEvents(next.report);
    if(event.length){if(events.length===64)events.shift();events.push([next.truth.tick,event.join(' · ')]);}
  }
  dirty=dirtyFields=true;
}
async function rpc(url,body){
  const r=await fetch(url,{method:body===undefined?'GET':'POST',cache:'no-store',
    headers:body===undefined?{}:{'Content-Type':'application/json'},body:body===undefined?undefined:JSON.stringify(body)});
  if(!r.ok){const d=await r.json().catch(()=>({}));throw Error(d.error??('HTTP '+r.status));}
  return r.json();
}
function status(t,bad=false){el('status').textContent=t;el('status').classList.toggle('bad',bad);}
function controls(){
  for(const id of ['tick','play','interact','toggle','observer','reset','snapshot','restore','replay'])el(id).disabled=!data||busy||(['restore','replay'].includes(id)&&!checkpoint);
}
async function command(path,body,mode,accept){
  if(!data||busy)return false;
  busy=true;controls();
  try{
    const result=await rpc('/api/'+path,body);
    if(result.frame)receive(result.frame,mode);
    const message=accept?.(result)??'엔진 연결';
    status(frameError??message,!!frameError);return true;
  }catch(e){status(e.message,true);return false;}
  finally{busy=false;controls();}
}
function action(name,u=0,v=0,extra={}){
  return command('step',{kind:data.action_kinds[name],dt_ns:100000000,u,v,flags:0,observer_id:0,reserved:0,...extra},'step');
}
function pointUV(e){
  const r=engine.getBoundingClientRect();return [clamp((e.clientX-r.left)/r.width,0,1),clamp((e.clientY-r.top)/r.height,0,1)];
}
engine.onpointermove=e=>{
  const p=pointUV(e);
  el('uv').textContent='UV '+p.map(v=>v.toFixed(4)).join(' / ');
};
engine.oncontextmenu=e=>e.preventDefault();
engine.onpointerdown=e=>{
  if(!data||busy||![0,2].includes(e.button))return;
  e.preventDefault();keys.clear();moving=false;stickSent=[0,0];
  aim=pointUV(e);dirty=true;action(e.button===2?'RIGHT_CLICK_TP_FRAME':'LEFT_CLICK_FRAME',...aim);
};
world.oncontextmenu=e=>e.preventDefault();
world.onpointerdown=e=>{drag=[e.clientX,e.clientY];world.setPointerCapture(e.pointerId);};
world.onpointermove=e=>{
  if(!drag||!terrain)return;
  const [x,y]=[e.clientX-drag[0],e.clientY-drag[1]];drag=[e.clientX,e.clientY];
  if(e.shiftKey||e.buttons===2){
    const f=free(world.clientWidth,world.clientHeight), speed=terrain.span/(orbit.zoom*world.clientHeight);
    orbit.pan=add(orbit.pan,add(mul(f.right,-x*speed),mul(f.up,y*speed)));
  }else{
    orbit.yaw-=x*.008;orbit.pitch=clamp(orbit.pitch+y*.008,.12,1.56);
  }
  dirty=true;
};
world.onpointerup=world.onpointercancel=world.onlostpointercapture=()=>{drag=null;};
world.addEventListener('wheel',e=>{e.preventDefault();orbit.zoom=clamp(orbit.zoom*Math.exp(-e.deltaY*.001),.35,14);dirty=true;},{passive:false});
window.addEventListener('resize',()=>{dirty=true;});
el('home').onclick=()=>{orbit=initialOrbit();dirty=true;};
el('play').onclick=()=>{running=!running;el('play').setAttribute('aria-pressed',String(running));};
el('tick').onclick=()=>action('NONE');
el('interact').onclick=()=>action('INTERACT_F');
el('toggle').onclick=()=>action('TOGGLE_MAP');
el('observer').onchange=e=>action('SET_OBSERVER',0,0,{observer_id:Number(e.target.value)});
el('reset').onclick=()=>command('reset',{},'reset',r=>{checkpoint=r.snapshot_hash;savedPath=path.slice();savedEvents=events.slice();keys.clear();moving=false;stickSent=[0,0];});
el('snapshot').onclick=()=>command('snapshot',{},'keep',r=>{
  checkpoint=r.snapshot_hash;savedPath=path.slice();savedEvents=events.slice();
  return '스냅샷 #'+checkpoint;
});
el('restore').onclick=()=>command('restore',{},'keep',r=>{path=savedPath.slice();events=savedEvents.slice();aim=null;return '복원 #'+r.frame.state_hash;});
el('replay').onclick=()=>command('replay',{},'keep',r=>{
  const steps=r.count??r.hashes.length;
  return `재실행 일치 · ${steps}단계 · #${r.frame.state_hash}`;
});
window.addEventListener('keydown',e=>{
  if(!data||/^(INPUT|SELECT|TEXTAREA|BUTTON)$/.test(e.target.tagName))return;
  const k=e.key.toLowerCase();
  if(movementKeys.includes(k)){e.preventDefault();keys.add(k);}
  if(!e.repeat&&k==='f'){e.preventDefault();action('INTERACT_F');}
  if(!e.repeat&&k==='m'){e.preventDefault();action('TOGGLE_MAP');}
});
window.addEventListener('keyup',e=>keys.delete(e.key.toLowerCase()));
window.addEventListener('blur',()=>keys.clear());
function animate(ms){
  if(data&&!busy&&ms-lastStep>=100){
    const x=Number(keys.has('d')||keys.has('arrowright'))-Number(keys.has('a')||keys.has('arrowleft'));
    const y=Number(keys.has('s')||keys.has('arrowdown'))-Number(keys.has('w')||keys.has('arrowup'));
    if(x||y||moving||running){
      lastStep=ms;
      if(stickSent[0]===x&&stickSent[1]===y){action('NONE');}
      else action('MOVE_VELOCITY_XY',x,y,{flags:1}).then(ok=>{if(ok){moving=!!(x||y);stickSent=[x,y];}});
    }
  }
  if(dirty){dirty=false;paint();}
  if(dirtyFields){dirtyFields=false;fields();}
  requestAnimationFrame(animate);
}
rpc('/api/bootstrap').then(d=>{
  terrain=geometry(d.scene);worldView=glView(world,terrain.out);cameraView=glView(engine,terrain.out);
  if(!worldView||!cameraView)frameError='WebGL을 사용할 수 없음';
  data=d;el('frame').style.aspectRatio=`${d.calibration.width} / ${d.calibration.frame_height}`;
  el('source').textContent='d4ml.sim3d / '+d.scene.name;receive(d.frame,'reset');checkpoint=d.snapshot_hash;
  el('calibration').textContent='real_v1 · mapScale '+d.calibration.map_scale;controls();
  status(frameError??'엔진 연결',!!frameError);
}).catch(e=>status(e.message,true));
requestAnimationFrame(animate);
