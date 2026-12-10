import zipfile,struct,json,numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
import sys; from pathlib import Path; src=Path(sys.argv[1]); f=src.open('rb'); h=f.read(20); n=struct.unpack('<IIIII',h)[3]; j=json.loads(f.read(n)); bh=f.read(8); b=f.read();
def arr(i):
 a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]; dt={5126:'<f4',5125:'<u4',5123:'<u2'}[a['componentType']]; k={'SCALAR':1,'VEC3':3,'VEC2':2,'VEC4':4}[a['type']]; return np.frombuffer(b,dtype=dt,count=a['count']*k,offset=v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,k)
p=arr(24); t=arr(29).reshape(-1,3); _,inv=np.unique(np.round(p,4),axis=0,return_inverse=True); q=inv[t]; edges=np.concatenate([q[:,[0,1]],q[:,[1,2]],q[:,[2,0]]]); _,lab=connected_components(coo_matrix((np.ones(len(edges)),(edges[:,0],edges[:,1])),shape=(inv.max()+1,)*2),directed=False); labels=lab[q[:,0]]
for l in np.unique(labels):
 a=p[t[labels==l]].reshape(-1,3); print(l,len(a)//3,np.round(a.min(0),2),np.round(a.max(0),2))
import copy
prim=j['meshes'][4]['primitives'][0]; new=copy.deepcopy(prim)
curtain_material = copy.deepcopy(j['materials'][new['material']])
curtain_material['name'] = 'CurtainMaterial'
j['materials'].append(curtain_material)
new['material'] = len(j['materials']) - 1
# Keep all original vertex attributes and split only index buffers, preserving UVs and materials.
extra=bytearray()
for target,mask in [(prim,labels!=3),(new,labels==3)]:
 a=t[mask].astype('<u4').ravel(); offset=len(b)+len(extra); extra.extend(a.tobytes()); vi=len(j['bufferViews']); j['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':a.nbytes,'target':34963}); ai=len(j['accessors']); j['accessors'].append({'bufferView':vi,'componentType':5125,'count':len(a),'type':'SCALAR','min':[int(a.min())],'max':[int(a.max())]}); target['indices']=ai
mi=len(j['meshes']); j['meshes'].append({'name':'EntranceCurtain','primitives':[new]}); ni=len(j['nodes']); j['nodes'].append({'name':'EntranceCurtain','mesh':mi}); j['nodes'][3]['children'].append(ni); j['buffers'][0]['byteLength']=len(b)+len(extra)
s=json.dumps(j,separators=(',',':')).encode(); s+=b' '*(-len(s)%4); total=12+8+len(s)+8+len(b)+len(extra)
# small patch script avoids downloading 333 MB again
out=src.with_name('castle_byers_interactive.glb')
with out.open('wb') as g:
 g.write(struct.pack('<III',0x46546c67,2,total)); g.write(struct.pack('<II',len(s),0x4e4f534a)); g.write(s); g.write(struct.pack('<II',len(b)+len(extra),0x004e4942)); g.write(b); g.write(extra)
print('Created',out)
