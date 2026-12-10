"use strict";
const by=id=>document.getElementById(id), canvas=by("grid"), ctx=canvas.getContext("2d");let bank,current;
function rows(id,items){const el=by(id);el.replaceChildren();for(const [key,value] of items){const row=document.createElement("div"),a=document.createElement("span"),b=document.createElement("b");row.className="metric";a.textContent=key;b.textContent=value;row.append(a,b);el.append(row)}}
async function read(path){const r=await fetch(path);if(!r.ok)throw Error("실제 학습 파일을 열 수 없습니다.");return r.json()}
function draw(){
 const data=current;if(!data)return;const {rows:height,cols:width}=data,s=Math.min(devicePixelRatio||1,2);canvas.width=Math.round(canvas.clientWidth*s);canvas.height=Math.round(canvas.clientHeight*s);const scale=Math.min(canvas.width/width,canvas.height/height)*.895,x=(canvas.width-width*scale)/2,y=(canvas.height-height*scale)/2;
 const r=document.createElement("canvas");r.width=width;r.height=height;const t=r.getContext("2d"),img=t.createImageData(width,height);
 for(let i=0;i<data.mask.length;i++){const val=data.mask[i];img.data.set(val?[70,130,116,255]:[30,44,56,255],i*4)}t.putImageData(img,0,0);ctx.imageSmoothingEnabled=false;ctx.drawImage(r,x,y,width*scale,height*scale);
 const tp=bank.tp.map_name===data.name?bank.tp:null;
 const line=(a,b,color)=>{ctx.strokeStyle=color;ctx.lineWidth=2*s;ctx.beginPath();ctx.moveTo(x+scale*(a[0]+.5),y+scale*(a[1]+.5));ctx.lineTo(x+scale*(b[0]+.5),y+scale*(b[1]+.5));ctx.stroke()};
 const point=(p,text,color,shift=0)=>{if(!p)return;const px=x+scale*(p[0]+.5),py=y+scale*(p[1]+.5);ctx.strokeStyle="#16202a";ctx.lineWidth=s*2;ctx.fillStyle=color;ctx.beginPath();ctx.arc(px,py,4.5*s,0,2*Math.PI);ctx.stroke();ctx.fill();ctx.font=11*s+"px -apple-system,sans-serif";const ww=ctx.measureText(text).width;const lx=Math.min(canvas.width-ww-18*s,px+9*s),ly=py+shift;ctx.fillStyle="#172228";ctx.fillRect(lx-3*s,ly-13*s,ww+7*s,18*s);ctx.fillStyle=color;ctx.fillText(text,lx,ly)};
 line(data.result.start_px,data.result.final_px,"#b0f0c7");
 point(data.result.start_px,"실제 리셋 시작","#caf4db",-9*s);
 point(data.result.final_px,"보행 3틱 후","#94dfb4",17*s);
 point(data.goal,"학습 목표 (출구 아님)","#e7ca7b");
 if(tp){line(tp.start_px,tp.final_px,"#accffc");point(tp.final_px,"고정 텔포 착지","#accffc",35*s)}
}
async function tile(id){const data=await read("/api/2d/"+id);current=data;const tp=bank.tp.map_name===data.name&&bank.tp;
 by("shape").textContent=data.cols+" × "+data.rows+" px";rows("details2d",[["타일",id],["실제 보행",data.result.distance_px.toFixed(2)+" px"],["학습 목표 도달",data.result.goal_terminated?"확인":"미검증"],["고정 텔포",tp?(tp.passed?"착지 · "+tp.distance_px.toFixed(2)+" px":"실패"):"이 타일 시험 없음"]]);draw()}
async function start(){bank=await read("/api/2d");rows("totals",[["네이티브 ABI",bank.abi],["로딩 / 리셋 / 이동",[bank.totals.load,bank.totals.reset,bank.totals.move].join(" / ")],["관측 격자",bank.observation.grid.join(" × ")],["스칼라",bank.observation.scalar]]);
 by("hash").textContent="NPZ SHA-256 "+bank.sha256;const sel=by("scene");for(const m of bank.tiles){const opt=document.createElement("option");opt.value=m.name.replace("casc_tile_","");opt.textContent=m.name;sel.append(opt)}sel.value=bank.tp.map_name.replace("casc_tile_","");await tile(sel.value);sel.onchange=()=>tile(sel.value).catch(e=>{by("sub").textContent=e.message})}
new ResizeObserver(draw).observe(by("gridstage"));start().catch(e=>{by("sub").textContent=e.message;console.error(e)});
