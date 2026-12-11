import sys,json,csv,numpy as np
from pathlib import Path
z=np.load(sys.argv[1]);m=json.load(open(sys.argv[2]));out=csv.writer(sys.stdout);out.writerow(['sno','category','raw_samples','coarse_center_rmse','triangulated_rmse','bilinear_rmse','raw_gradient_proxy_deg_rmse','multilayer_raw_cells','coarse_multilayer_cells','upper_primary_equal_raw','raw_layers_max','ground_truth_normals_available'])
for t in m['tiles']:
 k=t['key'];a=z[k+'_floor_y'];w=z[k+'_walkable']>0;r=z[k+'_floor_y_raw'];rw=z[k+'_walkable_raw']>0;h,wi=a.shape
 v=np.zeros((h+1,wi+1));n=np.zeros_like(v)
 for yy in (0,1):
  for xx in (0,1):v[yy:yy+h,xx:xx+wi]+=a*w;n[yy:yy+h,xx:xx+wi]+=w
 v/=np.maximum(n,1)
 Y,X=np.indices(r.shape);gx=(X+.5)/2;gy=(Y+.5)/2;ix=gx.astype(int);iy=gy.astype(int);u=gx-ix;b=gy-iy
 a00=v[iy,ix];a10=v[iy,ix+1];a01=v[iy+1,ix];a11=v[iy+1,ix+1]
 tri=np.where(b<=u,a00+u*(a10-a00)+b*(a11-a10),a00+u*(a11-a01)+b*(a01-a00));bil=(1-u)*(1-b)*a00+u*(1-b)*a10+(1-u)*b*a01+u*b*a11
 valid=rw&w[iy,ix];rmse=lambda x:float(np.sqrt(np.mean((x[valid]-r[valid])**2))) if valid.any() else 0
 ry,rx=np.gradient(r,.5);ty,tx=np.gradient(tri,.5);safe=valid.copy();safe[0]=safe[-1]=False;safe[:,0]=safe[:,-1]=False
 safe[1:-1,1:-1]&=rw[:-2,1:-1]&rw[2:,1:-1]&rw[1:-1,:-2]&rw[1:-1,2:]
 slope=np.rad2deg(np.arctan(np.hypot(rx,ry)));st=np.rad2deg(np.arctan(np.hypot(tx,ty)));se=float(np.sqrt(np.mean((st[safe]-slope[safe])**2))) if safe.any() else 0
 oh=z[k+'_overhang_mask_raw']>0;upper=z[k+'_overhang_upper_y_raw'];out.writerow([t['sno_id'],t['category'],int(valid.sum()),rmse(a[iy,ix]),rmse(tri),rmse(bil),se,int(oh.sum()),int((z[k+'_overhang_mask']>0).sum()),bool(np.array_equal(r[oh],upper[oh])),t['overhang_max_layers'],False])
