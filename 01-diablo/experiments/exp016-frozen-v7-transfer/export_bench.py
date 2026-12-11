import os,sys,time
import numpy as np
from pathlib import Path
import torch,onnxruntime as ort
from run_transfer import model_from
from d4ml.world_sim.train_ppo_v7 import D4VisionGRUPPO
weights=Path(sys.argv[1]);out=Path(sys.argv[2])
torch.set_num_threads(4);m=model_from(weights,'cpu');torch.manual_seed(49)
class Wrapper(torch.nn.Module):
 def __init__(self,m):super().__init__();self.m=m
 def forward(self,g,s,h):
  q=self.m.core(g,s,h,manual_gru=True); logits,a,b,_=self.m.heads(q,s)
  return q,logits,D4VisionGRUPPO.u_to_action(a/(a+b))
model=Wrapper(m).eval()
n=40;g=torch.rand(n,8,48,48);s=torch.randn(n,24);s[:,0]=torch.arange(n)%2;h=torch.randn(n,256)
inputs={'grid':g.numpy(),'scalar':s.numpy(),'state':h.numpy()}
with torch.inference_mode():
 expected=[p.numpy() for p in model(g,s,h)]
torch.onnx.export(model,(g,s,h),str(out),input_names=list(inputs.keys()),output_names=['next_state','mode_logits','actions'],dynamic_axes={k:{0:'batch'} for k in [*inputs,'next_state','mode_logits','actions']},dynamo=False,opset_version=17)
cpu_eps=['CPUExecutionProvider'];cores=[('CoreMLExecutionProvider',{'MLComputeUnits':'ALL','ModelFormat':'MLProgram','RequireStaticInputShapes':'0'}),'CPUExecutionProvider']
for provider in [cpu_eps,cores]:
 opts=ort.SessionOptions();opts.intra_op_num_threads=4;opts.inter_op_num_threads=1
 try:sess=ort.InferenceSession(str(out),sess_options=opts,providers=provider)
 except Exception as e:print('optional provider failed',type(e).__name__,str(e)[:160],flush=True);continue
 actual=sess.run(None,inputs)
 err={name:float(np.max(np.abs(a-b))) for name,a,b in zip(['state','logits','action'],expected,actual)}
 assert np.array_equal(expected[1].argmax(-1),actual[1].argmax(-1)),err
 start=time.perf_counter()
 for _ in range(70):sess.run(None,inputs)
 print(sess.get_providers(),err,'sps',n*70/(time.perf_counter()-start),flush=True)
with torch.inference_mode():
 start=time.perf_counter()
 for _ in range(70): model(g,s,h)
 print('Torch CPU','sps',n*70/(time.perf_counter()-start),flush=True)
