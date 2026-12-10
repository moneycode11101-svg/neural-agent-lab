import argparse, ctypes as c, functools, json, math
from http.server import SimpleHTTPRequestHandler, HTTPServer
from pathlib import Path
import numpy as np
from d4ml.world_sim.casc_heightfield import load_heightfield_dataset, build_sim_heightfield_from_tile

ROOT=Path(__file__).resolve().parent
p=argparse.ArgumentParser()
p.add_argument('--port',type=int,default=48641)
p.add_argument('--tile',default='Triad_B_ThroneRoom_N02_E03_DGN')
p.add_argument('--ui-dir',type=Path)
p.add_argument('--self-test',action='store_true')
p.add_argument('--export',type=Path,help='write actual simulated replay JSON locally, then exit')
a=p.parse_args()
if a.ui_dir and not (a.ui_dir/'index.html').is_file(): p.error('--ui-dir must contain index.html')
manifest,tiles=load_heightfield_dataset()
tile=tiles.get(a.tile)
if not tile or not tile.eligible: p.error('expected an eligible CASC tile')
if tile.overhang_mask.any(): p.error('tile has overhangs: single-layer adapter cannot represent them')
g=build_sim_heightfield_from_tile(tile.floor_y,tile.walkable,tile_cell_size=1.,sim_cell_size=1.)
h=np.ascontiguousarray(g['vertex_heights_f32'],dtype=np.float32)
w=np.ascontiguousarray(g['walkable_u8'],dtype=np.uint8)
rows,cols=w.shape
ox,oy=g['origin']; scale=g['cell_size']
candidates=np.argwhere(w[:,:-5]&w[:,1:-4]&w[:,2:-3]&w[:,3:-2]&w[:,4:-1]&w[:,5:])
if not len(candidates): p.error('no passable spawn with clear corridor')
j,i=map(int,candidates[0]); start=(ox+(i+.5)*scale,oy+(j+.5)*scale)
lib=c.CDLL(str(ROOT/'bridge.dylib'))
lib.studio_new.argtypes=[c.c_int,c.c_int]+[c.c_double]*3+[c.POINTER(c.c_float),c.POINTER(c.c_uint8)]+[c.c_double]*2
lib.studio_new.restype=c.c_void_p
for name in ['studio_drop','studio_reset']:
    f=getattr(lib,name); f.argtypes=[c.c_void_p]; f.restype=None
lib.studio_pose.argtypes=[c.c_void_p,c.POINTER(c.c_double)]
lib.studio_pose.restype=None
lib.studio_step.argtypes=[c.c_void_p,c.c_double,c.c_double,c.c_int]
lib.studio_step.restype=c.c_int
sim=lib.studio_new(rows,cols,ox,oy,scale,h.ctypes.data_as(c.POINTER(c.c_float)),w.ctypes.data_as(c.POINTER(c.c_uint8)),*start)
def pose():
    b=(c.c_double*4)(); lib.studio_pose(sim,b); return dict(zip('xyzt',b))
verts=[[ox+x*scale,oy+y*scale,float(h[y,x])] for y in range(rows+1) for x in range(cols+1)]
faces=[]; blocked=[]
for y in range(rows):
    for x in range(cols):
        k=y*(cols+1)+x; below=k+cols+1
        faces.extend([[k,k+1,below+1],[k,below+1,below]])
        blocked.extend([not w[y,x]]*2)
mesh=dict(vertices=verts,faces=faces,blocked=blocked)
source=dict(engine='d4_sim3d / Casc3D (single-layer; no actors)',terrain=tile.name,id=str(manifest['game_build']))
eventmap=[None,'collision','teleport_ok','teleport_blocked']
def sample_replay():
    frames=[pose()]
    try:
        for dx,dy,tp in [(1,0,0)]*3+[(.5,0,1)]+[(1,0,0)]*4+[(-1,0,0)]*4+[(0,0,1)]:
            e=lib.studio_step(sim,dx,dy,tp)
            frames.append(dict(pose(),event=eventmap[e]))
        return frames
    finally:
        lib.studio_reset(sim)
frames=sample_replay()
source['id'] += ' / engine-generated replay, not a game recording'
if a.export:
    a.export.write_text(json.dumps(dict(source=source,mesh=mesh,frames=frames,pose=pose(),controls=False),
                                  allow_nan=False,separators=(',',':')))
    lib.studio_drop(sim)
    raise SystemExit(0)
class Handler(SimpleHTTPRequestHandler):
    def send_json(self,status,body):
        data=json.dumps(body,allow_nan=False,separators=(',',':')).encode()
        self.send_response(status); self.send_header('Content-Type','application/json')
        self.send_header('Cache-Control','no-store')
        self.send_header('X-Content-Type-Options','nosniff')
        self.send_header('Content-Length',str(len(data))); self.end_headers(); self.wfile.write(data)
    def allowed(self,mutating=False):
        port=self.server.server_port
        host=self.headers.get('Host')
        if host not in (f'127.0.0.1:{port}',f'localhost:{port}'): return False
        origin=self.headers.get('Origin')
        return origin in (None,f'http://{host}') and self.headers.get('Sec-Fetch-Site') not in ('cross-site','same-site')
    def do_GET(self):
        if not self.allowed(): return self.send_json(403,{'error':'local requests only'})
        if self.path=='/api/bootstrap':
            return self.send_json(200,dict(source=source,mesh=mesh,frames=frames,pose=pose(),controls=True))
        if a.ui_dir and self.path in ('/','/index.html','/studio.js'):
            if self.path=='/': self.path='/index.html'
            return super().do_GET()
        return self.send_json(404,{'error':'not found'})
    def do_HEAD(self): self.send_error(405)
    def do_POST(self):
        if not self.allowed(True): return self.send_json(403,{'error':'local requests only'})
        if self.path not in ('/api/step','/api/reset'): return self.send_json(404,{'error':'not found'})
        if self.headers.get_content_type()!='application/json':
            return self.send_json(415,{'error':'JSON required'})
        try:
            length=int(self.headers.get('Content-Length','0'))
            if not 1<=length<=1024: raise ValueError()
            obj=json.loads(self.rfile.read(length))
            if not isinstance(obj,dict): raise ValueError()
            if self.path=='/api/reset':
                lib.studio_reset(sim); return self.send_json(200,{'pose':pose()})
            xy=obj['move']; tp=obj['teleport']
            if not isinstance(xy,list) or len(xy)!=2 or type(tp)!=bool or not all(type(v) in (int,float) and math.isfinite(v) and abs(v)<=1 for v in xy): raise ValueError()
        except (ValueError,KeyError,OverflowError):
            return self.send_json(400,{'error':'invalid input'})
        ev=lib.studio_step(sim,*xy,tp)
        return self.send_json(200,{'pose':pose(),'event':eventmap[ev]})
server=HTTPServer(('127.0.0.1',0 if a.self_test else a.port),functools.partial(Handler,directory=a.ui_dir or ROOT))
try:
    if a.self_test:
        from threading import Thread
        from urllib.request import Request,urlopen
        from urllib.error import HTTPError
        Thread(target=server.serve_forever,daemon=True).start()
        base=f'http://127.0.0.1:{server.server_port}'
        def request(path,data=None,extra=None):
            headers=dict(extra or {})
            if data is not None: headers['Content-Type']='application/json'
            with urlopen(Request(base+path,data=None if data is None else json.dumps(data).encode(),headers=headers)) as r:
                return json.load(r)
        b=request('/api/bootstrap'); spawn=b['pose']
        assert b['frames'][0]==spawn and any(x.get('event')=='teleport_ok' for x in b['frames'])
        assert b['frames'][-1]['t']>spawn['t']
        if a.ui_dir:
            with urlopen(base+'/') as r: assert b'studio.js' in r.read()
            with urlopen(base+'/studio.js') as r: assert b'/api/bootstrap' in r.read()
            try: urlopen(base+'/bridge.cpp')
            except HTTPError as e: assert e.code==404
            else: raise AssertionError('served an unlisted file')
        assert b['controls'] and len(b['mesh']['faces'])==len(b['mesh']['blocked'])
        q=request('/api/step',dict(move=[1,0],teleport=False)); assert q['pose']['x']>spawn['x']
        t=request('/api/step',dict(move=[.5,0],teleport=True)); assert t['event']=='teleport_ok',t
        assert request('/api/step',dict(move=[0,0],teleport=True))['event']=='teleport_blocked'
        assert request('/api/reset',{})['pose']==spawn
        try: request('/api/reset',{}, {'Origin':'https://example.com'})
        except HTTPError as e: assert e.code==403
        else: raise AssertionError('foreign origin accepted')
        print('PASS',b['source'],len(b['mesh']['faces']),q,t,flush=True)
        server.shutdown()
    else:
        print(f'D4 Sim Studio listening at http://127.0.0.1:{a.port}',flush=True); server.serve_forever()
finally:
    server.server_close(); lib.studio_drop(sim)
