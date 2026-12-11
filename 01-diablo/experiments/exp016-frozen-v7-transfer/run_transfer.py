"""Inference only. Pinned state_dict + archived v7 preprocessing. Mac CPU/MPS."""
import argparse,csv,ctypes as C,hashlib,json,math,sys,time
from pathlib import Path
import numpy as np
import cv2
import torch
from d4ml.world_sim import fast_sim as fs
from d4ml.world_sim.train_ppo_v7 import (D4VisionGRUPPO,V7VecEnv,v7_eval_clean_config,_grid_to_float)
U8=C.POINTER(C.c_uint8)
I=C.POINTER(C.c_int)
X=C.c_void_p
DP=C.POINTER(C.c_double)
SHA='448f1163ecc4ea14112e103f2980e18e04d7a2803d4c23f470dc3986e3d1a1c2'
FROZEN=[(12,1,s) for s in (14,16,1014,1015)]+[(13,1,s) for s in (2002,2004,2005,2021,2028,2061,2081,2090,2098)]+[(13,3,2082)]
FRESH=[(13,f,s) for f in (1,3) for s in range(9000,9200)]
def signature(*parts):
 return hashlib.sha256(b''.join(x.tobytes() for x in parts)).hexdigest()
def getlib(path):
 fs.LIB_PATH=path
 l=fs.load_lib()
 for name,r,args in [
 ('x16_load',C.c_int,[C.c_char_p,C.c_char_p]),('x16_case',X,[C.c_int,C.c_int,C.c_uint64,C.c_int,I,C.POINTER(U8),C.c_double,C.c_double,C.c_double]),('x16_env',X,[X]),('x16_truth',C.c_int,[X,DP]),('x16_bind',C.c_int,[X,C.c_int,X]),('x16_metrics',None,[X,I]),('x16_hash',C.c_uint64,[X]),('x16_delete',None,[X])]:
  fun=getattr(l,name);fun.restype=r;fun.argtypes=args
 return l
def record(l,w,h,xy,goal,p,ident,cfg):
 native=np.ctypeslib.as_array(p,shape=(w*h,)).copy().reshape(h,w)
 cells=np.pad((cv2.resize(native.astype(np.float32),(round(w*2.5),round(h*2.5)),interpolation=cv2.INTER_LINEAR)>=.5).astype(np.uint8),8)
 xy=tuple(round((v+.5)*2.5+7.5) for v in xy)
 goal=tuple(round((v+.5)*2.5+7.5) for v in goal)
 oracle,dist=fs.compute_dist_field(cells,xy,goal,cfg.tp_max_world_px,5.)
 empty=np.array([],dtype=np.int32)
 return fs.MapRecord(str(ident), 'ancientsWay' if ident[1]==1 else 'worldstoneKeep','same_CASC_projection',cells,dist,xy,goal,float(oracle),float(oracle),empty,empty,empty,empty)
def model_from(weight,device):
 assert hashlib.sha256(weight.read_bytes()).hexdigest()==SHA
 q=torch.load(weight,map_location='cpu',weights_only=True)
 assert (q['abi'],q['grid_c'],q['scalar_dim'],q['hidden'],q['arch'],q['meta']['global_step'])==(7,8,24,256,'D4VisionGRUPPO',100007936)
 m=D4VisionGRUPPO(8,24,256)
 m.load_state_dict(q['model'],strict=True);m.eval()
 return m.to(device)
@torch.inference_mode()
def rollout(lib, ids, arm, cfg, model, device, seed, traces, onnx=None):
 inputs=[];handles=[];rlist=[]
 try:
  start=time.perf_counter()
  for ver,f,seed_map in ids:
   p=U8();meta=(C.c_int*7)();handle=lib.x16_case(ver,f,seed_map,arm,meta,C.byref(p),cfg.body_radius/2.5,cfg.tp_min_world_px/2.5,cfg.tp_max_world_px/2.5)
   assert handle,(ver,f,seed_map)
   handles.append(handle)
   info=list(meta)
   w,h,sx,sy,gx,gy,native=info
   inputs.append(record(lib,w,h,(sx,sy),(gx,gy),p,(ver,f,seed_map),cfg))
   rlist.append(dict(version=ver,floor=f,map_seed=seed_map,policy_seed=seed,group='historical' if (ver,f,seed_map) in FROZEN else 'holdout',scene_hash=format(lib.x16_hash(handle),'x'),reset_ok=int(not arm or native),arm='BCD'[arm],spawn_x=inputs[-1].start[0],spawn_y=inputs[-1].start[1],goal_x=inputs[-1].goal[0],goal_y=inputs[-1].goal[1]))
  n=len(handles);elapsed_setup=time.perf_counter()-start
  with V7VecEnv(n, min(n,8), seed, cfg,auto_load_noise_bank=False) as env:
   env.add_maps(inputs);g,s=env.reset(fixed_map_ids=np.arange(n,dtype=np.int32))
   pose=env.get_positions()
   if arm:
    for i,o in enumerate(handles):
     v=lib.x16_env(o)
     rlist[i]['reset_ok']=int(v is not None and lib.x16_bind(env.env._handle,i,v)==1)
   for i,r in enumerate(rlist):r['initial_observation']=signature(g[i],s[i]);r['actual_spawn_x']=float(pose[i,0]);r['actual_spawn_y']=float(pose[i,1])
   dones=np.array([not r['reset_ok'] for r in rlist]);final=np.zeros((n,16),np.float32);end=np.zeros(n,dtype=np.int32)
   modes=np.zeros((n,3),dtype=np.int32);exe=modes.copy();loops=np.zeros(n,dtype=np.int32);visits=[set() for _ in ids]
   tp_counters=np.zeros((n,4),dtype=np.int32)
   h=np.zeros((n,256),dtype=np.float32) if onnx else torch.zeros((n,256),device=device);lat=0.;sim=0.;nsteps=0;t=0
   tr={i:[] for i in range(n) if traces and ((ids[i] in FROZEN) or i==0)}
   for t in range(1,int(cfg.max_ticks)+1):
    if dones.all():break
    valid=np.flatnonzero(~dones)
    begin=time.perf_counter()
    if onnx:
     ht,logits,ac=onnx.run(None,{'grid':g[valid].astype(np.float32)/np.float32(255), 'scalar':s[valid], 'state':h[valid]})
     mo=logits.argmax(axis=-1).astype(np.int32)
    else:
     tg=_grid_to_float(torch.from_numpy(g[valid]).to(device));ts=torch.from_numpy(s[valid]).to(device)
     ht=model.core(tg,ts,h[valid]); logits,alpha,beta,_=model.heads(ht,ts)
     hu=alpha/(alpha+beta); mo=logits.argmax(dim=-1).cpu().numpy().astype(np.int32); ac=model.u_to_action(hu).cpu().numpy().astype(np.float32)
    h[valid]=ht;lat+=time.perf_counter()-begin;nsteps+=len(valid)
    m=np.full(n,2,np.int32);m[valid]=mo;act=np.zeros((n,3),np.float32);act[valid]=ac
    modes[valid,mo]+=1
    for i in tr:
     if not dones[i] and (t<=60 or t%15==0):
      xyz=(C.c_double*3)()
      z=float(xyz[2]) if arm and lib.x16_truth(lib.x16_env(handles[i]),xyz) else None
      tr[i].append([t,float(pose[i,0]),float(pose[i,1]),int(m[i]),*[round(float(v),5) for v in act[i]],int(s[i,0]>=.5),float(s[i,14]),int(s[i,16]>=.5),int((g[i,0]>0).sum()),int((g[i,1]>0).sum()),z])
    begin=time.perf_counter();g,s,_,te,tu,info=env.step(m,act)
    lib.x16_metrics(env.env._handle,tp_counters.ctypes.data_as(I));pose=env.get_positions()
    sim+=time.perf_counter()-begin;exe[valid,np.clip(tp_counters[valid,3],0,2)]+=1
    if t%15==0:
     for i in valid:
      key=tuple(np.floor(pose[i,:2]/3).astype(int));loops[i]+=key in visits[i];visits[i].add(key)
    new=(~dones)&((te>0)|(tu>0));final[new]=info[new];end[new]=t;dones|=new
   active=~dones;final[active]=env.info[active];end[active]=int(cfg.max_ticks)
   for i,r in enumerate(rlist):
    ok=r['reset_ok'];r.update(ticks=int(end[i]) if ok else None,t_s=round(int(end[i])/15,4) if ok else None,success=int(final[i,0]>.5) if ok else None,length=float(final[i,2]) if ok else None,tp_land=int(final[i,3]) if ok else None,tp_fail=int(final[i,4]) if ok else None,stalls=int(final[i,5]) if ok else None,oracle_tp=float(final[i,7]) if ok else None,contact_ticks=int(tp_counters[i,0]) if ok and arm else None,first_contact=int(tp_counters[i,1]) if ok and arm else None,loop_revisits=int(loops[i]) if ok else None,walk=int(modes[i,0]),tp=int(modes[i,1]),hold=int(modes[i,2]),exec_walk=int(exe[i,0]),exec_tp=int(exe[i,1]),exec_hold=int(exe[i,2]),end_kind='success' if ok and final[i,0]>.5 else 'timeout' if ok else 'spawn_parity_blocked')
   return rlist,dict(arm='BCD'[arm],episodes=n,map_construction_s=elapsed_setup,inference_s=lat,step_s=sim,policy_decisions=nsteps,mean_inference_ms=lat/nsteps*1e3 if nsteps else None,end_to_end_decisions_s=nsteps/(lat+sim) if nsteps else None),[{k:v for k,v in rlist[i].items() if k not in ('initial_observation',)}|{'samples':tr[i]} for i in tr]
 finally:
  for o in handles:lib.x16_delete(o)
def main():
 p=argparse.ArgumentParser();p.add_argument('--bridge',type=Path,required=True);p.add_argument('--checkpoint',type=Path,required=True);p.add_argument('--pack13',type=Path,required=True);p.add_argument('--pack12',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--device',default='cpu');p.add_argument('--threads',type=int,default=4);p.add_argument('--ticks',type=int,default=2700);p.add_argument('--group',choices=('frozen','holdout','smoke'),default='holdout');p.add_argument('--batch',type=int,default=40);p.add_argument('--trace',action='store_true');p.add_argument('--onnx',type=Path);p.add_argument('--onnx-sha256')
 a=p.parse_args();torch.set_num_threads(a.threads);device=torch.device(a.device);a.out.mkdir(parents=True,exist_ok=True)
 lib=getlib(a.bridge);assert lib.x16_load(bytes(a.pack13),bytes(a.pack12))
 model=model_from(a.checkpoint,device);onnx=None
 if a.onnx:
  import onnxruntime as ort
  assert a.onnx_sha256 and hashlib.sha256(a.onnx.read_bytes()).hexdigest()==a.onnx_sha256
  opts=ort.SessionOptions();opts.intra_op_num_threads=a.threads;opts.inter_op_num_threads=1
  onnx=ort.InferenceSession(str(a.onnx),sess_options=opts,providers=['CPUExecutionProvider'])
 cfg=v7_eval_clean_config(max_ticks=a.ticks,enable_macro_aura=0,max_glare=0,max_pillars=0,max_mobs=0,max_doors=0)
 print('cfg', {k:getattr(cfg,k) for k in ['max_ticks','body_radius','tp_min_world_px','tp_max_world_px','official_start_prob','v7_grid_span_px','enable_macro_aura']},flush=True)
 ids={'frozen':FROZEN,'holdout':FRESH,'smoke':[(12,1,14),(13,3,2082),(13,1,9000),(13,3,9000)]}[a.group]
 for st in range(0,len(ids),a.batch):
  batch=ids[st:st+a.batch];parts=[]
  for arm in range(3):
   r,pf,traces=rollout(lib,batch,arm,cfg,model,device,2026,a.trace,onnx);parts.append(r)
   print(st,pf,'passes',sum(x['success'] or 0 for x in r),'valid',sum(x['reset_ok'] for x in r),flush=True)
   with (a.out/('metrics-'+str(st)+'-'+'BCD'[arm]+'.csv')).open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=list(r[0]));w.writeheader();w.writerows(r)
   (a.out/('throughput-'+str(st)+'-'+'BCD'[arm]+'.json')).write_text(json.dumps(pf))
   if traces:(a.out/('trace-'+str(st)+'-'+'BCD'[arm]+'.json')).write_text(json.dumps(traces))
  for b,c,d in zip(*parts):
   assert b['scene_hash']==c['scene_hash']==d['scene_hash']
   assert b['initial_observation']==c['initial_observation']==d['initial_observation']
   assert (b['actual_spawn_x'],b['actual_spawn_y'])==(c['actual_spawn_x'],c['actual_spawn_y'])==(d['actual_spawn_x'],d['actual_spawn_y'])
 print('verified scene, spawn and initial observation equality on all arms',flush=True)
if __name__=='__main__':main()
