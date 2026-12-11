"""Archive v7 original-2D evaluation reproducer. Inference only."""
from pathlib import Path
import argparse,json
import torch
from d4ml.world_sim.train_ppo_v7 import evaluate_split_v7,load_cached_split,v7_eval_clean_config,v7_eval_hard_dr_config
from run_transfer import model_from
p=argparse.ArgumentParser();p.add_argument('--root',type=Path,required=True);p.add_argument('--checkpoint',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True);torch.set_num_threads(4)
model=model_from(a.checkpoint,'cpu');d=a.root/'cache.noindex/d4_minisim';device=torch.device('cpu')
with (a.out/'arm-a.log').open('w') as f:
 for name,cfg,n in [('eval_unseen_real',v7_eval_clean_config,1),('eval_baal13',v7_eval_clean_config,1),('eval_unseen_real',v7_eval_hard_dr_config,4),('eval_baal13',v7_eval_hard_dr_config,2)]:
  result=evaluate_split_v7(model,load_cached_split(d/(name+'.npz')),cfg(),device,seeds_per_map=n,base_seed=2026)
  print(name,json.dumps(result),file=f,flush=True)
torch.set_num_threads(3)
with (a.out/'arm-a-train.log').open('w') as f:
 z={}
 for m in load_cached_split(d/'train_v6_casc_p212.npz'):z.setdefault(m.zone,[]).append(m)
 selected=[m for _,rows in sorted(z.items()) for m in rows[:4]]
 print({k:len(v) for k,v in z.items()},file=f)
 print('train_deterministic_first_four_each_zone',json.dumps(evaluate_split_v7(model,selected,v7_eval_clean_config(),device)),file=f)
