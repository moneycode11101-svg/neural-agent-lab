import csv,json,sys,struct,pathlib,numpy as np
manifest,source,output=map(pathlib.Path,sys.argv[1:4])
metadata=json.loads(manifest.read_text());data=np.load(source,allow_pickle=False); cats={'iceCave':1,'keep':3}
tiles=[t for t in metadata['tiles'] if t['eligible'] and t['category'] in cats]
with output.open('wb') as f:
 f.write(struct.pack('<4sI',b'DBA2',len(tiles)))
 for t in tiles:
  h,w=t['grid_shape']; name=t['name'];role=1 if '_Entrance_' in name else 2 if '_Arena_' in name else 0
  f.write(struct.pack('<IBBHH',t['sno_id'],cats[t['category']],role,w,h))
  for key,typ in [('walkable','u1'),('overhang_mask','u1'),('floor_y','<f4'),('overhang_lower_y','<f4'),('overhang_upper_y','<f4')]:
   a=np.ascontiguousarray(data[t['key']+'_'+key],dtype=typ);assert a.shape==(h,w);f.write(a.tobytes())
print(len(tiles))
