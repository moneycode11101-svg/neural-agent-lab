"""Offline localization template only; no map matching and no real coordinates inferred."""
import argparse,json,math,pathlib
import numpy as np

def rotated(x,y,w,h,quarter_turns):
    for _ in range(quarter_turns%4):
        x,y,w,h=h-y,x,h,w
    return x,y,w,h

def export(manifest,archive,sno,output):
    m=json.loads(pathlib.Path(manifest).read_text()); t=next(q for q in m['tiles'] if int(q['sno_id'])==sno and q['category'] in ('iceCave','keep'))
    with np.load(archive,allow_pickle=False) as a:
        mask=a[t['key']+'_walkable'].astype(bool); over=a[t['key']+'_overhang_mask'].astype(bool); z=a[t['key']+'_floor_y'].astype(np.float32)
    h,w=mask.shape; clear=np.zeros((h,w),np.float32)
    # Exact distance at cell centre to a nonwalkable unit square within 4 WU, capped; not clinical/global EDT.
    for y,x in np.argwhere(mask):
        best=min(4.,x+.5,y+.5,w-x-.5,h-y-.5)
        for i in range(max(0,y-4),min(h,y+5)):
            for j in range(max(0,x-4),min(w,x+5)):
                if not mask[i,j]:best=min(best,math.hypot(max(0.,abs(x-j)-.5),max(0.,abs(y-i)-.5)))
        clear[y,x]=best
    q=pathlib.Path(output)
    # Template coordinate units are WU, local top/left edges at x=y=0; rows increase south.
    metadata=dict(tile_sno=sno,asset_build=m['game_build'],shape=[h,w],unit='WU',cell_size=1.,
                  coordinates='continuous tile XY; x east, y south; cell centre i+0.5; clockwise rotation then translation',
                  z='source floor, not measured player or independent camera truth',
                  limits='clearance capped 4 WU; unresolved outside tile; do not consume as independent 3D labels')
    for x,y in [(0,0),(w,h),(.5,.5),(w-.5,h-.5)]:
        for angle in range(4):
            a,b,c,d=rotated(x,y,w,h,angle);r=rotated(a,b,c,d,-angle)
            assert r==(x,y,w,h)
    with q.open('xb') as f:np.savez_compressed(f,walkable=mask,z=z,overhang=over,clearance=clear,metadata_json=json.dumps(metadata))
    return q,metadata

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('manifest');p.add_argument('archive');p.add_argument('sno',type=int);p.add_argument('output');a=p.parse_args()
    print(export(a.manifest,a.archive,a.sno,a.output)[1])
