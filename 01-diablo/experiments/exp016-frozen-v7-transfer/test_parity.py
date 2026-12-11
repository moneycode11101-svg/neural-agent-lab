"""Command and observation boundary regression: adapter disabled is exactly archived v7."""
import argparse
from pathlib import Path
import numpy as np
from d4ml.world_sim import fast_sim as fs
from d4ml.world_sim.train_ppo_v7 import V7VecEnv,load_cached_split,v7_eval_clean_config
p=argparse.ArgumentParser();p.add_argument("original",type=Path);p.add_argument("bridge",type=Path);p.add_argument("maps",type=Path)
a=p.parse_args()
def fixture(path):
 fs.LIB_PATH=path
 maps=load_cached_split(a.maps)
 # Same commands exercise WALK, TP, HOLD, cooldown, signed aim and wrap angles.
 rows=[]; m=np.array([0,1,2,0,1,2,0,1],dtype=np.int32)
 rng=np.random.default_rng(58)
 with V7VecEnv(8,1,2026,v7_eval_clean_config(auto_reset=0)) as e:
  e.add_maps(maps);g,s=e.reset(np.arange(8,dtype=np.int32)); rows.append((g.copy(),s.copy()))
  for t in range(126):
   act=rng.uniform(-1,1,(8,3)).astype(np.float32);act[:,2]=(act[:,2]+1)/2
   r=e.step(np.roll(m,t%8),act)
   rows.append(tuple(x.copy() for x in r)+(e.get_positions().copy(),))
 return rows
l,r=fixture(a.original),fixture(a.bridge)
assert len(l)==len(r)==127
checks=0
for step,(a,b) in enumerate(zip(l,r)):
 for i,(x,y) in enumerate(zip(a,b)):
  assert x.shape==y.shape and x.dtype==y.dtype and x.tobytes()==y.tobytes(),(step,i)
  checks+=1
print("archived vs adapter-disabled observation/command/pose/termination parity:",checks,"array byte comparisons;",8*126,"environment decisions")
