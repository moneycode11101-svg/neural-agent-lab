"use strict";
const materialSpec={
  vertex:'attribute vec3 pos;attribute vec3 norm;attribute vec2 uv;attribute vec3 tr;attribute vec4 rot;attribute vec3 scl;uniform vec3 mid,ax,ay,az,sc;uniform vec2 off; varying highp vec2 tex;varying highp vec3 wp;varying mediump vec3 normal;vec3 spin(vec3 v){return v+2.*cross(rot.xyz,cross(rot.xyz,v)+rot.w*v);}void main(){wp=spin(pos*scl)+tr;vec3 q=wp-mid;gl_Position=vec4(dot(q,ax)*sc.x+off.x,dot(q,ay)*sc.y+off.y,-dot(q,az)*sc.z,1.);normal=normalize(spin(norm/(sign(scl)*max(abs(scl),vec3(.00001)))));tex=uv;}',
  fragment:`precision mediump float;
uniform vec3 tint; uniform float pattern; uniform float textured; uniform sampler2D diffuse;
varying highp vec2 tex; varying highp vec3 wp; varying mediump vec3 normal;
float rnd(vec2 p){return fract(sin(dot(p,vec2(91.21,47.33)))*103.1);}
float noise2(vec2 p){vec2 f=fract(p),i=floor(p); f=f*f*(3.-2.*f);return mix(mix(rnd(i),rnd(i+vec2(1,0)),f.x),mix(rnd(i+vec2(0,1)),rnd(i+vec2(1,1)),f.x),f.y);}
vec3 stone(vec2 st,vec3 color){
 if(pattern<.5){float grit=noise2(st*5.)*.16+noise2(st*16.)*.1;return color*(.85+grit);}
 float horizontal=step(.70,abs(normal.z)); vec2 p=st*mix(vec2(.68,1.45),vec2(1.2,1.3),horizontal);
 p.x+=.5*mod(floor(p.y),2.);vec2 tile=floor(p);vec2 edge=min(fract(p),1.-fract(p));
 float rough=(noise2(st*10.)-.5)*.035;
 float mortar=smoothstep(.018,.07,min(edge.x,edge.y)+rough);float grit=noise2(st*6.)*.16+noise2(st*22.)*.10;
 return mix(color*.58,color*(.78+.24*rnd(tile)+grit),mortar);
}
void main(){
 vec3 n=normalize(normal), a=abs(n); a/=max(.001,a.x+a.y+a.z);
 vec3 col=stone(wp.yz,tint)*a.x+stone(wp.xz,tint)*a.y+stone(wp.xy,tint)*a.z;
 if(textured>.5){vec4 sampleColor=texture2D(diffuse,fract(tex));col=sampleColor.rgb;} else if(textured<-.5){col=tint;}
 float light=.48+.49*abs(dot(n,vec3(-.39,-.36,.85)));
 gl_FragColor=vec4(col*light,1.);
}`
};
class SharedDraws {
 constructor(gl){
  this.gl=gl;this.ext=gl.getExtension("ANGLE_instanced_arrays");this.index32=gl.getExtension("OES_element_index_uint");this.items=[];this.buffers=[];this.cache=new Map();this.capture=null;this.reset();
  if(!this.ext)return;
  const vs=shader(gl.VERTEX_SHADER,materialSpec.vertex), fs=shader(gl.FRAGMENT_SHADER,materialSpec.fragment);
  this.program=gl.createProgram();gl.attachShader(this.program,vs);gl.attachShader(this.program,fs);gl.linkProgram(this.program);
  if(!gl.getProgramParameter(this.program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(this.program));this.l={};
  for(const k of ["mid","ax","ay","az","sc","off","tint","pattern","textured","diffuse"])this.l[k]=gl.getUniformLocation(this.program,k);
  for(const k of ["pos","norm","uv","tr","rot","scl"])this.l[k]=gl.getAttribLocation(this.program,k);
  this.empty=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,this.empty);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,1,1,0,gl.RGBA,gl.UNSIGNED_BYTE,new Uint8Array([255,255,255,255]));
 }
 buffer(target,data){const gl=this.gl,b=gl.createBuffer();this.buffers.push(b);gl.bindBuffer(target,b);gl.bufferData(target,data,gl.STATIC_DRAW);return b}
 reset(){for(const b of this.buffers)this.gl.deleteBuffer(b);this.buffers=[];this.items=[];this.instances=this.placements=this.segments=this.triangles=this.assets=this.skipped=0;this.exactTextured=0;this.estimatedTextured=0;this.textureBatches=0;this.built=0;this.revision=(this.revision||0)+1}
 texture(id){
  if(typeof id!=="string"||!/^[0-9]+[a-z0-9_-]{0,64}\.(png|webp|jpe?g)$/i.test(id))return Promise.resolve(null);
  if(this.cache.has(id))return this.cache.get(id);
  const gl=this.gl,p=new Promise(resolve=>{const im=new Image();im.onload=()=>{
   const t=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,t);gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL,false);
   gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,im);
   gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR);
   gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);resolve(t)};
   im.onerror=()=>{this.cache.delete(id);resolve(null)};im.src="/api/textures/"+id});this.cache.set(id,p);return p
 }
 applyMaterial(b,key,material){
   if(!material.texture||!b.hasUV)return;
   const version=this.revision;this.texture(material.texture).then(t=>{if(!t||version!==this.revision)return;
    b.texture=t;b.exact=material.texture_verified===true&&material.uv_verified===true&&material.binding_verified===true;
    if(b.exact)this.exactTextured++;else this.estimatedTextured++;this.capture?.()});
 }
 add(d,pack){
  this.reset();const gl=this.gl,map=new Map(),materials=pack?.segments||{}, grouped=new Map();
  for(const m of d.markers){if(m.asset_group!==9||!vec(m.position)||!vec(m.rotation,4)||Math.abs(Math.hypot(...m.rotation)-1)>.002||!vec(m.scale)||m.scale.some(x=>!x))continue;if(!map.has(m.asset_sno))map.set(m.asset_sno,[]);map.get(m.asset_sno).push(m)}
  for(const a of d.mesh_assets||[]){
   const rows=map.get(a.appearance_sno),segs=(a.segments||[]).filter(s=>s.role==="draw"&&s.verified===true);
   if(!rows?.length||!segs.length)continue;this.placements+=rows.length;
   if(!this.ext)continue;let ok=0;const transforms=new Float32Array(rows.length*10);rows.forEach((m,i)=>{transforms.set(m.position,i*10);transforms.set(m.rotation,i*10+3);transforms.set(m.scale,i*10+7)});
   const instance=this.buffer(gl.ARRAY_BUFFER,transforms),n=a.name||"",tint=/pillar|column/i.test(n)?[.82,.71,.55]:/wall|arch|door/i.test(n)?[.77,.67,.53]:/terrain|cobble|floor/i.test(n)?[.47,.46,.43]:/stair/i.test(n)?[.63,.59,.48]:[.57,.51,.45],pattern=/rock|rubble|decal|stalag|soil|dirt/i.test(n)?0:1;
   for(const s of segs){
    const v=s.vertices,idx=s.indices;if(!isArr(v)||!v.length||!v.every(p=>vec(p))||!isArr(idx)||!idx.length||idx.length%3||!idx.every(i=>Number.isInteger(i)&&i>=0&&i<v.length)){this.skipped++;continue}
    const use32=v.length>65535;if(use32&&!this.index32){this.skipped++;continue}
    const key=[a.appearance_sno,s.chunk,s.subobject,s.segment].join(":"),mat={...s,...materials[key]},uv=mat.uvs||mat.uv;
    const flat=isArr(uv)&&uv.length===v.length*2&&uv.every(Number.isFinite),pair=isArr(uv)&&uv.length===v.length&&uv.every(p=>vec(p,2));
    const normal=new Float32Array(v.length*3),packed=new Float32Array(v.length*8);for(let j=0;j<idx.length;j+=3){const ia=idx[j],ib=idx[j+1],ic=idx[j+2],p=v[ia],b=v[ib],c=v[ic],x=b[0]-p[0],y=b[1]-p[1],z=b[2]-p[2],i=c[0]-p[0],k=c[1]-p[1],l=c[2]-p[2],nx=y*l-z*k,ny=z*i-x*l,nz=x*k-y*i;for(const id of [ia,ib,ic]){normal[3*id]+=nx;normal[3*id+1]+=ny;normal[3*id+2]+=nz}}
    for(let j=0;j<v.length;j++){packed.set(v[j],j*8);const x=normal[j*3],y=normal[j*3+1],z=normal[j*3+2],l=Math.hypot(x,y,z)||1;packed.set([x/l,y/l,z/l],j*8+3);if(flat){packed[j*8+6]=uv[j*2];packed[j*8+7]=uv[j*2+1]}if(pair)packed.set(uv[j],j*8+6)}
    const base={geo:this.buffer(gl.ARRAY_BUFFER,packed),idx:this.buffer(gl.ELEMENT_ARRAY_BUFFER,use32?Uint32Array.from(idx):Uint16Array.from(idx)),len:idx.length,type:use32?gl.UNSIGNED_INT:gl.UNSIGNED_SHORT,tint,pattern,hasUV:flat||pair};
    const looks=mat.material_by_look, defaultSno=mat.material_default??mat.default_material, bundles=new Map();
    for(let i=0;i<rows.length;i++){const lh=String(rows[i].raw?.look_hash??""),sno=looks?.[lh]??defaultSno??"",part=bundles.get(sno)||[];part.push(i);bundles.set(sno,part)}
    for(const [sno,selection] of bundles){const meta=pack?.materials?.[String(sno)],texture=pack?.textures?.[String(meta?.texture)],id=String(texture?.url||texture?.file||"").split("/").pop();
     const options={...mat,texture:id||mat.texture,texture_verified:!!(texture?.texture_verified===true||texture?.verified===true||texture?.confidence==="source_verified"),uv_verified:mat.uv_verified===true,binding_verified:meta?.confidence==="source_verified"&&mat.binding_verified===true};
     let ib=instance;
     if(selection.length!==rows.length){const ck=a.appearance_sno+":"+selection.join(",");ib=grouped.get(ck);if(!ib){const arr=new Float32Array(selection.length*10);selection.forEach((r,i)=>arr.set(transforms.subarray(r*10,r*10+10),i*10));ib=this.buffer(gl.ARRAY_BUFFER,arr);grouped.set(ck,ib)}}
     const b={...base,instance:ib,n:selection.length};this.items.push(b);if(options.texture&&b.hasUV){this.textureBatches++;this.applyMaterial(b,key,options);}
    }
    this.built+=bundles.size;this.segments++;this.triangles+=idx.length/3;ok++;
   }
   if(ok){this.instances+=rows.length;this.assets++}
  }
 }
 draw(f,bounds){const gl=this.gl,ext=this.ext,l=this.l;if(!this.items.length)return;gl.useProgram(this.program);
  for(const [k,v] of Object.entries({mid:bounds.center,ax:f.ax,ay:f.ay,az:f.az,sc:f.sc}))gl.uniform3fv(l[k],v);gl.uniform2fv(l.off,f.off);gl.enable(gl.DEPTH_TEST);gl.depthMask(true);gl.activeTexture(gl.TEXTURE0);gl.uniform1i(l.diffuse,0);for(const k of ["pos","norm","uv","tr","rot","scl"])gl.enableVertexAttribArray(l[k]);
  for(const k of ["tr","rot","scl"])ext.vertexAttribDivisorANGLE(l[k],1);
  for(const b of this.items){gl.uniform3fv(l.tint,b.tint);gl.uniform1f(l.pattern,b.pattern);gl.uniform1f(l.textured,vis.texture&&b.texture?1:vis.texture?0:-1);gl.bindTexture(gl.TEXTURE_2D,vis.texture&&b.texture?b.texture:this.empty);gl.bindBuffer(gl.ARRAY_BUFFER,b.geo);gl.vertexAttribPointer(l.pos,3,gl.FLOAT,false,32,0);gl.vertexAttribPointer(l.norm,3,gl.FLOAT,false,32,12);gl.vertexAttribPointer(l.uv,2,gl.FLOAT,false,32,24);
   gl.bindBuffer(gl.ARRAY_BUFFER,b.instance);gl.vertexAttribPointer(l.tr,3,gl.FLOAT,false,40,0);gl.vertexAttribPointer(l.rot,4,gl.FLOAT,false,40,12);gl.vertexAttribPointer(l.scl,3,gl.FLOAT,false,40,28);gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,b.idx);ext.drawElementsInstancedANGLE(gl.TRIANGLES,b.len,b.type,0,b.n)}
  for(const k of ["tr","rot","scl"])ext.vertexAttribDivisorANGLE(l[k],0);
  for(const k of ["pos","norm","uv","tr","rot","scl"])gl.disableVertexAttribArray(l[k]);
 }
}
