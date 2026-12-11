"""Aggregate evidence from local 2D replay metadata, never export windows/assets."""
from collections import Counter
from pathlib import Path
import argparse,json,csv,hashlib,math
import numpy as np
p=argparse.ArgumentParser();p.add_argument("manifest",type=Path);p.add_argument("stitched",type=Path);p.add_argument("out",type=Path)
a=p.parse_args();m=json.loads(a.manifest.read_text());wins=m['windows']; seen={}; splits={'train':set(m['train_sessions']),'holdout':set(m['holdout_sessions'])}
assert not splits['train']&splits['holdout'] and len(wins)==m['n_windows']
r=[]
for split,sessions in splits.items():
 w=[x for x in wins if x['split']==split];assert all(x['session'] in sessions for x in w)
 for x in w:
  f=a.stitched/Path(x['npz']).name
  if f.name not in seen:
   if not f.is_file():seen[f.name]={}
   else:
    with np.load(f,allow_pickle=False) as n:seen[f.name]={k:tuple(n[k].shape) for k in n.files}
 d=dict(split=split,sessions=len(sessions),windows=len(w),indices_3_ordered=sum(x['f0']<x['f1']<x['f2'] for x in w),relative_command_times=sum(bool(x['cmds']) and all(math.isfinite(t['dt_s']) and t['dt_s']>0 for t in x['cmds']) for x in w),screen_cursor=sum(bool(x['cmds']) and all(0<=t['cursor_nx']<=1 and 0<=t['cursor_ny']<=1 for t in x['cmds']) for x in w),walk_command=sum(any(t['walk_enabled'] for t in x['cmds']) for x in w),tp_command=sum(x['has_tp_cmd'] for x in w),observed_2d_jump=sum(x['observed_tp_jump'] for x in w),stitched_2d_positions=sum(bool(x['gt_pts']) and all(len(t)==3 for t in x['gt_pts']) and 'trajectory' in seen[Path(x['npz']).name] for x in w),stitched_2d_map=sum('walkable' in seen[Path(x['npz']).name] for x in w),labeled_contact_slide=sum(x['stratum']=='contact_slide' for x in w),window_camera_pose=sum('camera_pose' in x for x in w),independent_world_xyz=sum('world_xyz' in x for x in w),signed_registration=sum(all(k in x for k in ['casc_tile_id','casc_tile_rotation','casc_local_to_world','camera_pose','world_xyz']) for x in w))
 r.append(d)
with a.out.open('w',newline='') as f:
 w=csv.DictWriter(f,lineterminator="\n",fieldnames=list(r[0]));w.writeheader();w.writerows(r)
print(json.dumps({'manifest_sha256':hashlib.sha256(a.manifest.read_bytes()).hexdigest(),'candidate_count':m['total_candidates'],'exclusions':m['exclusion_counts'],'strata':m['stratum_counts'],'stitched_keysets':{','.join(sorted(v)):sum(v==q for q in seen.values()) for v in seen.values()},'rows':r},indent=2))
