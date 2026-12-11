"""Bake existing D4 CASC surface data to a private/native test pack, not part of source control."""
import json,sys,struct,pathlib,numpy as np
manifest,path,out=map(pathlib.Path,sys.argv[1:]); m=json.loads(manifest.read_text()); data=np.load(path,allow_pickle=False)
tiles=[t for t in m['tiles'] if t['eligible'] and t['grid_shape']==[32,32] and t['category'] in ('iceCave','keep')]
with out.open('wb') as f:
 f.write(struct.pack('<4sI',b'DBA1',len(tiles)))
 for t in tiles:
  name=t['name']; floor={'iceCave':1,'keep':3}[t['category']]
  role=1 if '_Entrance_' in name else 2 if '_Arena_' in name else 0
  f.write(struct.pack('<IBB',t['sno_id'],floor,role))
  for key,dt in [('walkable','u1'),('overhang_mask','u1'),('floor_y','<f4'),('overhang_upper_y','<f4'),('overhang_lower_y','<f4')]:
   a=np.ascontiguousarray(data[t['key']+'_'+key],dtype=dt); assert a.shape==(32,32);f.write(a.tobytes())
print('pack tiles:',len(tiles))
