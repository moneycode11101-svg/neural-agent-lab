"""Original geometric test fixture; no game assets or game-derived shape."""
import math,struct,sys
cols=[struct.pack('<4sI',b'DBA2',12)]
for floor in (1,3):
 for tile in range(6):
  w=16 if tile%2 else 20
  h=16 if floor==1 or not tile%2 else 12
  role=1 if tile==0 else 2 if tile==5 else 0
  walk=[];layer=[];height=[];low=[];high=[]
  for y in range(h):
   for x in range(w):
    width=4 if floor==1 else 3
    ok=(w//2-width<=x<w//2+width) or (h//2-width<=y<h//2+width)
    if floor==1 and 1<x<w-2 and 1<y<h-2:ok |= ((x-w//2)**2+(y-h//2)**2<49+tile*3)
    if tile==3 and x==w//2-2 and y==h//2-2:ok=False
    raised=tile==4 and y==h//2-3 and w//2-3<x<w//2
    elevation=.18*min(x-2,w-3-x,y-2,h-3-y) if tile==2 and 2<x<w-3 and 2<y<h-3 else 0
    walk.append(ok);layer.append(raised);height.append(elevation);low.append(-1. if raised else 0.);high.append(.1 if raised else 0.)
  cols.extend((struct.pack('<IBBHH',900000+100*floor+tile,floor,role,w,h),bytes(walk),bytes(layer)))
  cols.extend(struct.pack('<'+'f'*(w*h),*a) for a in (height,low,high))
open(sys.argv[1],'wb').write(b''.join(cols))
