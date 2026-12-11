"""Produce public-safe per-episode metrics, aggregate summary, and private-site synthetic replay only."""
import argparse,csv,json,re
from collections import Counter
from pathlib import Path
import statistics as st
p=argparse.ArgumentParser();p.add_argument('root',type=Path);p.add_argument('out',type=Path);p.add_argument('--holdout-dir',default='holdout')
a=p.parse_args();d=a.root;o=a.out;o.mkdir(exist_ok=True,parents=True)
INT={'floor','map_seed','version','reset_ok','success','tp_land','tp_fail','stalls','contact_ticks','first_contact','walk','tp','hold','exec_walk','exec_tp','exec_hold','loop_revisits','ticks'}
FLOAT={'t_s','length','oracle_tp'}
KEYS=('version','floor','map_seed','arm','group','reset_ok','success','ticks','t_s','length','oracle_tp','tp_land','tp_fail','stalls','contact_ticks','first_contact','loop_revisits','walk','tp','hold','exec_walk','exec_tp','exec_hold','end_kind')
def cleaned(row):
 return {k:(None if row[k] in ('',None) else int(row[k])) if k in INT else (None if row[k] in ('',None) else float(row[k])) if k in FLOAT else row[k] for k in KEYS}
def group(g):
 r=[x for f in sorted((d/(a.holdout_dir if g=='holdout' else g)).glob('metrics-*.csv')) for x in csv.DictReader(f.open())]
 seen={}
 for x in r:
  k=(x['version'],x['floor'],x['map_seed']);seen.setdefault(k,[]).append(x)
 required=400 if g=='holdout' else 14;assert len(seen)==required and len(r)==3*required
 assert all({x['arm'] for x in z}==set('BCD') and all(len({x[k] for x in z})==1 for k in ('scene_hash','initial_observation','actual_spawn_x','actual_spawn_y','goal_x','goal_y','policy_seed')) for z in seen.values())
 if g=='holdout':assert set((int(f),int(i)) for _,f,i in seen)=={(f,i) for f in (1,3) for i in range(9000,9200)}
 return [cleaned(x) for x in r]
def describe(rows):
 n=[r for r in rows if r['reset_ok']];good=[r for r in n if r['success']]
 return {'success':len(good),'eligible':len(n),'total':len(rows),
 'mean_success_s':st.mean([r['t_s'] for r in good]) if good else None,
 'success_route_len_over_oracle':st.mean([r['length']/r['oracle_tp'] for r in good if r['oracle_tp']>0]) if any(r['oracle_tp']>0 for r in good) else None,
 **{'avg_'+k:st.mean([r[k] for r in n if r[k] is not None]) if any(r[k] is not None for r in n) else None for k in SUMCOL},
 'first_contact_counts':dict(Counter(r['first_contact'] for r in n if r['first_contact'])),
 'action_totals':{k:sum(r[k] for r in n) for k in ('walk','tp','hold','exec_walk','exec_tp','exec_hold')}}
def summary(rows):
 return {str(f):{arm:describe([r for r in rows if r['floor']==f and r['arm']==arm]) for arm in 'BCD'} for f in (1,3)}
def paired(rows):
 result={}
 for fl in (1,3):
  pairs={(r['version'],r['map_seed']):{a:next(x for x in rows if x['floor']==fl and (x['version'],x['map_seed'],x['arm'])==(r['version'],r['map_seed'],a)) for a in 'BCD'} for r in rows if r['floor']==fl}
  result[fl]={}
  for a,b in ('BC','CD','BD'):
   ps=[(z[a]['success'],z[b]['success']) for z in pairs.values() if z[a]['reset_ok'] and z[b]['reset_ok']]
   result[fl][a+b]={'eligible':len(ps),'loss':ps.count((1,0)),'gain':ps.count((0,1)),'both_pass':ps.count((1,1)),'both_fail':ps.count((0,0))}
 return result
def as_aggregate(data):
 return {k:data[k] for k in ('per_scenario','n_episodes','reached_count','reach_rate','mean_time_s','mean_time_reached_s','efficiency_vs_oracle','mean_tps','mean_tp_fails','mean_stalls','walk_frac','tp_frac','hold_frac')}
SUMCOL=('t_s','length','stalls','contact_ticks','tp_land','tp_fail','loop_revisits')
hold=group('holdout');historic=group('frozen')
with (o/'episode-metrics.csv').open('w',newline='') as f:
 w=csv.DictWriter(f,lineterminator="\n",fieldnames=KEYS);w.writeheader();w.writerows(hold+historic)
a_data=[as_aggregate(json.loads(s.split(' ',1)[1])) for s in (d/'arm-a.log').read_text().splitlines() if s.startswith('eval_')]
assert len(a_data)==4
a_out=dict(zip(('unseen_clean','baal13_clean','unseen_dr','baal13_dr'),a_data))
atext=(d/'arm-a-train.log').read_text()
for l in atext.splitlines():
 if l.startswith('train_deterministic_first_four_each_zone '):a_out['train_stratified_first_four_each_zone']=as_aggregate(json.loads(l.split(' ',1)[1]))
through={}
for group_name in ('holdout','frozen'):
 through[group_name]={}
 for arm in 'BCD':
  rows=[json.loads(f.read_text()) for f in (d/(a.holdout_dir if group_name=='holdout' else group_name)).glob('throughput-*-'+arm+'.json')]
  k=lambda col:sum(r[col] for r in rows)
  through[group_name][arm]={'sps':k('policy_decisions')/(k('inference_s')+k('step_s')),'inference_ms_per_decision':1000*k('inference_s')/k('policy_decisions'),'map_setup_s':k('map_construction_s'),'decisions':k('policy_decisions')}
reference={}
ref=[r for r in csv.DictReader((d/'reference-9000-private.csv').open()) if r['variant'] in ('A','C')]
assert len(ref)==800
for f in ('1','3'):
 reference[f]={}
 for variant in ('0','2'):
  r=[r for r in ref if r['floor']==f and r['variant']=={'0':'A','2':'C'}[variant]];assert len(r)==200
  reference[f][variant]={k:sum(int(x[k]) for x in r) for k in ('fixed_route_done','replanned_done','tp_done','exp014_controller_done','exp014_tp_done')}
fixture=[]
for i in (2,3): # only wholly synthetic seeds; excludes archived game-pack record at i=0
 for arm in 'BCD':
  f=d/'synthetic-final'/f'trace-{i}-{arm}.json'
  r=json.loads(f.read_text())[0];assert r['version']==13 and r['map_seed']==9000 and r['arm']==arm
  x=cleaned(r);x['samples']=r['samples'];fixture.append(x)
# Compare recorded first 60 controlled steps plus sparse one-second samples. This diagnoses divergence, not output parity in unseen frames.
div=[]
for t in sorted((d/'frozen').glob('trace-*-B.json')):
 rs=[[row for row in json.loads(t.with_name(t.name.replace('-B.json',f'-{a}.json')).read_text())] for a in 'BCD']
 for tri in zip(*rs):
  out={'floor':tri[0]['floor'],'seed':tri[0]['map_seed'],'version':tri[0]['version']}
  for i,j in ((0,1),(1,2)):
   a1,b1=({z[0]:z for z in t['samples']} for t in (tri[i],tri[j]))
   ticks=sorted(set(a1)&set(b1))
   def diff(lo,hi):
    return next((q for q in ticks if a1[q][lo:hi]!=b1[q][lo:hi]),None)
   s='BCD'[i]+'BCD'[j];out[s]={'pose':diff(1,3),'proposal':diff(3,7),'observable_summary':diff(7,12)}
  div.append(out)
stats={'A':a_out,'BCD':{'holdout':summary(hold),'historical':summary(historic)},'paired':{'holdout':paired(hold),'historical':paired(historic)},'throughput':through,'reference_only':reference,'historical_sampled_divergence':div}
(o/'aggregate.json').write_text(json.dumps(stats,indent=2,ensure_ascii=False))
def for_web(r):
 return {('seed' if k=='map_seed' else k):r[k] for k in ['floor','map_seed','arm','t_s','length','walk','tp','hold','tp_land','contact_ticks','first_contact','end_kind']+(['samples'] if 'samples' in r else [])}
web={k:[for_web(x) for x in z] for k,z in [('holdout',hold),('historical',historic),('fixture',fixture)]}
web['summary']={'holdout':summary(hold),'historical':summary(historic),'fixture':summary(fixture)}
web['a']='A · 원래 2D Mac 재실행: 미학습 고정 '+str(a_out['unseen_clean']['reached_count'])+'/8, Baal '+str(a_out['baal13_clean']['reached_count'])+'/13. 서로 다른 맵이어서 A→B는 물리만의 차이가 아닙니다.'
web['reference']= '별도 참조 · 기존 규칙 기반 WALK: 같은 새 맵에서 1층 '+str(reference['1']['0']['exp014_controller_done'])+'/200, 3층 '+str(reference['3']['0']['exp014_controller_done'])+'/200. 정책 추론이나 같은 신체 반경이 아닙니다.'
(o/'exp16-data.json').write_text(json.dumps(web,separators=(',',':'),ensure_ascii=False,allow_nan=False))
print(json.dumps({'a':{k:(v['reached_count'],v['n_episodes']) for k,v in stats['A'].items()},'bcd':{g:{f:{a:v['success'] for a,v in rs.items()} for f,rs in fs.items()} for g,fs in stats['BCD'].items()},'pair':stats['paired'],'ref':reference,'through':through},ensure_ascii=False))
