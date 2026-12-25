import sys,os,struct
sys.path.insert(0,'tools/pylibs')
import numpy as np, trimesh
from PIL import Image
sys.path.insert(0,'tools')
from convert_asset import cluster
def convert(gltf,cell,texname,out,scale=1.0):
    sc=trimesh.load(gltf)
    geoms=sc.geometry.items() if hasattr(sc,'geometry') else [('m',sc)]
    groups=[]
    for name,g in geoms:
        v=np.array(g.vertices,dtype=np.float64)*scale;n=np.array(g.vertex_normals,dtype=np.float64)
        u=np.array(g.visual.uv,dtype=np.float64) if hasattr(g.visual,'uv') and g.visual.uv is not None else np.zeros((len(v),2))
        f=np.array(g.faces)
        v2,n2,u2,f2=cluster(v,n,u,f,cell)
        print(gltf,name,len(f),'->',len(f2),'bounds',np.round(g.bounds,2).tolist())
        groups.append((texname,v2,n2,u2,f2))
    with open(out,'wb') as fh:
        fh.write(b'CFM1');fh.write(struct.pack('<I',len(groups)))
        for tex,v,n,u,f in groups:
            tb=tex.encode();fh.write(struct.pack('<I',len(tb)));fh.write(tb)
            fh.write(struct.pack('<II',len(v),len(f)))
            inter=np.zeros((len(v),8),dtype=np.float32)
            inter[:,:3]=v;inter[:,3:6]=n;inter[:,6:8]=u
            fh.write(inter.tobytes());fh.write(f.astype(np.uint32).tobytes())
    print('wrote',out,os.path.getsize(out))
convert('assets-src/fab/boulder/Forest_Boulder_wgosajs_Mid.gltf',0.02,'boulder','engine/assets/models/boulder.cfm',scale=0.01)
convert('assets-src/fab/fern/wdvlditia_tier_2.gltf',0.008,'fern','engine/assets/models/fern.cfm')
im=Image.open('assets-src/fab/boulder/textures/Forest_Boulder_wgosajs_Mid_2K_albedo.jpeg').convert('RGB').resize((512,512),Image.LANCZOS)
open('engine/assets/tex/boulder.raw','wb').write(im.tobytes())
im=Image.open('assets-src/fab/fern/Textures/T_wdvlditia_2K_B.png').convert('RGBA').resize((512,512),Image.LANCZOS)
print('fern tex',im.size,'alpha range',im.getchannel('A').getextrema())
open('engine/assets/tex/fern.rgba','wb').write(im.tobytes())

# --- Lady Fern VarA: UE Z-up cm -> engine Y-up m, alpha texture ---
sc=trimesh.load('assets-src/fab/fern/wdvlditia_tier_2.gltf')
g=sc.geometry['SM_wdvlditia_VarA']
v=np.array(g.vertices,dtype=np.float64);n=np.array(g.vertex_normals,dtype=np.float64)
u=np.array(g.visual.uv,dtype=np.float64);f=np.array(g.faces)
zmin=v[:,2].min()
nv=np.stack([v[:,0]*0.01,(v[:,2]-zmin)*0.01,v[:,1]*0.01],axis=1)
nn=np.stack([n[:,0],n[:,2],n[:,1]],axis=1)
v2,n2,u2,f2=cluster(nv,nn,u,f,0.006)
print('fern VarA',len(f),'->',len(f2),'h',nv[:,1].max())
with open('engine/assets/models/fern.cfm','wb') as fh:
    fh.write(b'CFM1');fh.write(struct.pack('<I',1))
    tb=b'fern';fh.write(struct.pack('<I',len(tb)));fh.write(tb)
    fh.write(struct.pack('<II',len(v2),len(f2)))
    inter=np.zeros((len(v2),8),dtype=np.float32)
    inter[:,:3]=v2;inter[:,3:6]=n2;inter[:,6:8]=u2
    fh.write(inter.tobytes());fh.write(f2.astype(np.uint32).tobytes())
im=Image.open('assets-src/fab/fern/Textures/T_wdvlditia_2K_B-O.png').convert('RGBA').resize((512,512),Image.LANCZOS)
open('engine/assets/tex/fern.rgba','wb').write(im.tobytes())
print('fern rgba written')
