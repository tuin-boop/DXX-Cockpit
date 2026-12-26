import json,struct,glob
b=open(glob.glob('quest/assets/cockpit/*glb')[0],'rb').read()
l,=struct.unpack_from('<I',b,12)
g=json.loads(b[20:20+l])
data=b[28+l:]
import sys,io

import numpy as np
from PIL import Image
def buf(i):
 v=g['bufferViews'][i]
 return data[v.get('byteOffset',0):][:v['byteLength']]
def read(i):
 a=g['accessors'][i]
 v=np.frombuffer(buf(a['bufferView']),{5126:'f',5123:'H',5125:'I',5121:'B'}[a['componentType']]).reshape(a['count'],-1)
 return v/65535 if a.get('normalized') else v
# Convert the supplied glTF into interleaved desktop OpenGL triangle batches.
from pathlib import Path
out=Path(sys.argv[1] if len(sys.argv)>1 else 'build/windows')
out.mkdir(parents=True,exist_ok=True)
batches={}
for n in g['nodes']:
 if n['name']=='EXT_HullCutter':continue
 for m in g['meshes'][n['mesh']]['primitives']:
  mat=m['material']
  if mat==12:continue
  a=m['attributes']
  p=read(a['POSITION'])*n.get('scale',[1]*3)+n.get('translation',[0]*3)
  normal=read(a['NORMAL'])
  uv=read(a['TEXCOORD_0']).copy() if 'TEXCOORD_0' in a else np.zeros((len(p),2))
  tex={9:7,10:8,11:9,6:5,7:6,0:1,2:1,1:2,5:2,4:3,8:4,13:4}.get(mat,0)
  if mat==0:
   # Project from the v31 art eye, 25 mm above and 75 mm behind the seat.
   # The live monitor texture is bottom-up, with a 320 x 200 art grid.
   depth=.075-p[:,2:]
   uv[:]=[.5,1-66.5625/200]+(p[:,:2]-[0,.025])/depth*[142/320,142/240]
  if mat==2:uv[:,1]=1-uv[:,1]
  light=np.clip(.69+normal@[.13,.37,.09],.32,1.12)[:,None]
  rgb=light*([.29,.33,.39] if not tex else [1,1,1])
  if tex==1:rgb[:]=1
  if 'COLOR_0' in a:rgb*=read(a['COLOR_0'])[:,:3]
  if tex in (4,7,8):rgb[:]=1
  if tex==9:rgb[:]=[.3,.32,.38]
  ix=read(m['indices']).flatten()
  batches.setdefault(tex,[]).append(np.hstack((uv,rgb,p,normal))[ix].astype('f'))
with open(out/'pyro.bin','wb') as f:
 f.write(b'PYR3')
 for i in [0,2,3]:
  img=Image.open(io.BytesIO(buf(g['images'][i]['bufferView']))).convert('RGBA')
  f.write(struct.pack('<II',*img.size));f.write(img.tobytes())
 for t in range(10):
  v=np.vstack(batches[t])
  print(t,len(v),v[:,:2].min(0),v[:,:2].max(0))
  f.write(struct.pack('<I',len(v)));f.write(v.tobytes())
