"""Same exact policy actions for first 60 simulator ticks; private data stays local."""
import argparse,ctypes as C,json,math
from pathlib import Path
from contextlib import ExitStack
import numpy as np,torch
from run_transfer import getlib,FROZEN,U8,I,record,model_from,V7VecEnv,_grid_to_float,v7_eval_clean_config
p=argparse.ArgumentParser();p.add_argument('bridge',type=Path);p.add_argument('weights',type=Path);p.add_argument('pack13',type=Path);p.add_argument('pack12',type=Path)
a=p.parse_args()
torch.set_num_threads(4)
l=getlib(a.bridge); assert l.x16_load(bytes(a.pack13),bytes(a.pack12)); n=len(FROZEN)
cfg=v7_eval_clean_config(max_ticks=2700,enable_macro_aura=0,max_glare=0,max_pillars=0,max_mobs=0,max_doors=0)
model=model_from(a.weights,'cpu')
handles=[]
def prepare(stack,arm):
 env=stack.enter_context(V7VecEnv(n,4,2026,cfg,auto_load_noise_bank=False))
 hs=[];maps=[]
 for ver,f,seed in FROZEN:
  meta=(C.c_int*7)();p=U8()
  q=l.x16_case(ver,f,seed,arm,meta,C.byref(p),cfg.body_radius/2.5,cfg.tp_min_world_px/2.5,cfg.tp_max_world_px/2.5)
  assert q;hs.append(q);handles.append(q)
  w,h,sx,sy,gx,gy,_=meta;maps.append(record(l,w,h,(sx,sy),(gx,gy),p,(ver,f,seed),cfg))
 env.add_maps(maps);o=env.reset(np.arange(n,dtype=np.int32))
 if arm:
  for i,q in enumerate(hs):assert l.x16_bind(env.env._handle,i,l.x16_env(q))
 return env,o
try:
 with torch.inference_mode(), ExitStack() as st:
  pairs=[prepare(st,a) for a in range(3)];envs=[a[0] for a in pairs]
  g,s=pairs[0][1];assert len({(u[1][0].tobytes(),u[1][1].tobytes()) for u in pairs})==1
  h=torch.zeros((n,256));out=[dict(version=v,floor=f,seed=b,BC_pose_tick=None,CD_pose_tick=None,BC_first_changed_grid_or_scalar_tick=None,CD_first_changed_grid_or_scalar_tick=None,first_C_contact=None,first_D_contact=None) for v,f,b in FROZEN]
  for t in range(1,61):
   ts=torch.from_numpy(s);h=model.core(_grid_to_float(torch.from_numpy(g)),ts,h);lo,x,y,_=model.heads(h,ts)
   mo=lo.argmax(-1).cpu().numpy().astype(np.int32)
   act=model.u_to_action(x/(x+y)).cpu().numpy().astype(np.float32)
   states=[e.step(mo,act) for e in envs];g,s=states[0][:2]
   pos=np.array([e.get_positions() for e in envs]);mt=np.zeros((2,n,4),np.int32)
   for i in (1,2):l.x16_metrics(envs[i].env._handle, mt[i-1].ctypes.data_as(I))
   for i,row in enumerate(out):
    for a1,b1,ab in [(0,1,'BC'),(1,2,'CD')]:
     if row[ab+'_pose_tick'] is None and np.linalg.norm(pos[a1,i,:2]-pos[b1,i,:2])>1e-4:row[ab+'_pose_tick']=t
     if row[ab+'_first_changed_grid_or_scalar_tick'] is None and any(not np.array_equal(states[a1][j][i],states[b1][j][i]) for j in (0,1)):row[ab+'_first_changed_grid_or_scalar_tick']=t
    for arm,arr in zip('CD',mt):
     if row['first_'+arm+'_contact'] is None and arr[i,1]:row['first_'+arm+'_contact']=[t,int(arr[i,1])]
  print(json.dumps(out,indent=2))
finally:
 for q in handles:l.x16_delete(q)
