"""Local-only Studio adapter; binaries and CASC packs supplied explicitly, never served."""
import ctypes as c
import json

class Exp013:
    def __init__(self, library, pack):
        d=self.d=c.CDLL(str(library))
        def f(n,res,*args):
            q=getattr(d,'x13_'+n);q.restype=res;q.argtypes=list(args);return q
        p=c.c_void_p
        self.new=f('new',p,p,c.c_int,c.c_uint64)
        self.drop=f('drop',None,p)
        self.bank_clear=f('bank_clear',None,p)
        self.raw_info=f('info',c.c_char_p,p)
        self.raw_walk=f('walk',c.POINTER(c.c_uint8),p)
        self.raw_height=f('heights',c.POINTER(c.c_float),p)
        self.raw_pose=f('pose',c.c_int,p,c.POINTER(c.c_double))
        self.raw_step=f('step',c.c_int,p,c.c_double,c.c_double,c.c_int)
        self.raw_reset=f('reset',c.c_int,p)
        self.bank=f('bank',p,c.c_char_p)(str(pack).encode())
        if not self.bank:raise ValueError('Could not load EXP-013 pack')
        self.active=None
    def close(self):
        if self.active:self.drop(self.active);self.active=None
        if self.bank:self.bank_clear(self.bank);self.bank=None
    def pose(self):
        b=(c.c_double*4)()
        if self.raw_pose(self.active,b):raise RuntimeError('native pose failed')
        return dict(zip('xyzt',b))
    def reset(self):
        if self.raw_reset(self.active):raise RuntimeError('native reset failed')
        return self.pose()
    def step(self,x,y,tp):
        val=self.raw_step(self.active,x,y,tp)
        if val<0:raise RuntimeError('native step failed')
        return {'pose':self.pose(),'event':[None,'collision','teleport_ok','teleport_blocked'][val]}
    def generate(self,floor,seed):
        nxt=self.new(self.bank,floor,seed)
        if not nxt:raise ValueError('Could not generate compatible layout')
        try:
            m=json.loads(self.raw_info(nxt));w,h=m['w'],m['h'];v=self.raw_height(nxt);mask=self.raw_walk(nxt)
            verts=[];faces=[];index={}
            for yy in range(h):
                for xx in range(w):
                    if not mask[yy*w+xx]:continue
                    def vertex(x,y):
                        k=y*(w+1)+x
                        if k not in index:index[k]=len(verts);verts.append([x,y,v[k]])
                        return index[k]
                    a,b,c0,d=(vertex(xx,yy),vertex(xx+1,yy),vertex(xx,yy+1),vertex(xx+1,yy+1))
                    faces.extend([[a,b,d],[a,d,c0]])
            if not faces:raise RuntimeError('empty walking mesh')
            result=dict(source=dict(engine='d4_sim3d C++17 · EXP-013',terrain='고대인의 길 (1층)' if floor==1 else '세계석 성채 (3층)',id=f'seed {seed} · '+m['hash']),
                        mesh=dict(vertices=verts,faces=faces),random_map=m,controls=True,frames=[])
        except Exception:self.drop(nxt);raise
        old,self.active=self.active,nxt
        if old:self.drop(old)
        result['pose']=self.pose()
        self.snapshot=result
        return result
