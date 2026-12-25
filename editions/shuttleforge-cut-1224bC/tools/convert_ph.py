import sys,os,struct,glob
sys.path.insert(0,'tools/pylibs');sys.path.insert(0,'tools')
import numpy as np,trimesh
from PIL import Image
from convert_asset import cluster
def convert(name,cell,alpha=False):
    base=f'assets-src/polyhaven/{name}'
    sc=trimesh.load(f'{base}/{name}.gltf')
    groups=[]
    for gname,g in sc.geometry.items():
        v=np.array(g.vertices,dtype=np.float64);n=np.array(g.vertex_normals,dtype=np.float64)
        u=np.array(g.visual.uv,dtype=np.float64) if hasattr(g.visual,'uv') and g.visual.uv is not None else np.zeros((len(v),2))
        f=np.array(g.faces)
        v2,n2,u2,f2=cluster(v,n,u,f,cell)
        print(name,gname,len(f),'->',len(f2),'bounds',np.round(g.bounds,2).tolist())
        groups.append((name,v2,n2,u2,f2))
    out=f'engine/assets/models/{name}.cfm'
    with open(out,'wb') as fh:
        fh.write(b'CFM1');fh.write(struct.pack('<I',len(groups)))
        for tex,v,n,u,f in groups:
            tb=tex.encode();fh.write(struct.pack('<I',len(tb)));fh.write(tb)
            fh.write(struct.pack('<II',len(v),len(f)))
            inter=np.zeros((len(v),8),dtype=np.float32)
            inter[:,:3]=v;inter[:,3:6]=n;inter[:,6:8]=u
            fh.write(inter.tobytes());fh.write(f.astype(np.uint32).tobytes())
    diff=glob.glob(f'{base}/textures/*_diff_*.jpg')+glob.glob(f'{base}/textures/*diffuse*.jpg')
    if diff:
        im=Image.open(diff[0])
        if alpha or im.mode=='RGBA':
            im=im.convert('RGBA').resize((512,512),Image.LANCZOS)
            open(f'engine/assets/tex/{name}.rgba','wb').write(im.tobytes())
            print(' tex rgba',diff[0])
        else:
            im=im.convert('RGB').resize((512,512),Image.LANCZOS)
            open(f'engine/assets/tex/{name}.raw','wb').write(im.tobytes())
            print(' tex raw',diff[0])
convert('grass_medium_02',0.01,alpha=True)
convert('rock_moss_set_01',0.02)
convert('tree_stump_01',0.015)
convert('food_apple_01',0.004)
convert('nettle_plant',0.01,alpha=True)
convert('dead_tree_trunk',0.03)
