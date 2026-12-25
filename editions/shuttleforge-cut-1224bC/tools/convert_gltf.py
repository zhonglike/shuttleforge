import sys,os,struct
sys.path.insert(0,'tools/pylibs');sys.path.insert(0,'tools')
import numpy as np,trimesh
from PIL import Image
from convert_asset import cluster
def convert(name,path,cell):
    sc=trimesh.load(path)
    if isinstance(sc,trimesh.Trimesh):sc=trimesh.Scene(sc)
    groups=[]
    for node in sc.graph.nodes_geometry:
        T,geom_name=sc.graph[node]
        g=sc.geometry[geom_name]
        v=np.array(g.vertices,dtype=np.float64)
        v=np.hstack([v,np.ones((len(v),1))])@np.array(T).T
        v=v[:,:3]
        n=np.array(g.vertex_normals,dtype=np.float64)@np.array(T)[:3,:3].T
        ln=np.linalg.norm(n,axis=1,keepdims=True);n=n/np.maximum(ln,1e-9)
        u=np.array(g.visual.uv,dtype=np.float64) if hasattr(g.visual,'uv') and g.visual.uv is not None else np.zeros((len(v),2))
        f=np.array(g.faces)
        # texture
        texname=f"{name}_{len(groups)}"
        img=None
        try:
            mat=g.visual.material
            img=getattr(mat,'baseColorTexture',None) or getattr(mat,'image',None)
        except Exception:pass
        if img is not None:
            im=img.convert('RGB').resize((512,512),Image.LANCZOS)
            open(f'engine/assets/tex/{texname}.raw','wb').write(im.tobytes())
        else:
            col=np.array([200,200,200],dtype=np.uint8)
            try:
                c=g.visual.material.main_color
                col=np.array(c[:3],dtype=np.uint8)
            except Exception:pass
            im=Image.new('RGB',(64,64),tuple(int(x) for x in col))
            im=im.resize((512,512))
            open(f'engine/assets/tex/{texname}.raw','wb').write(im.tobytes())
        v2,n2,u2,f2=cluster(v,n,u,f,cell)
        print(name,geom_name,len(f),'->',len(f2),'bounds',np.round([v.min(0),v.max(0)],2).tolist())
        groups.append((texname,v2,n2,u2,f2))
    with open(f'engine/assets/models/{name}.cfm','wb') as fh:
        fh.write(b'CFM1');fh.write(struct.pack('<I',len(groups)))
        for tex,v,n,u,f in groups:
            tb=tex.encode();fh.write(struct.pack('<I',len(tb)));fh.write(tb)
            fh.write(struct.pack('<II',len(v),len(f)))
            inter=np.zeros((len(v),8),dtype=np.float32)
            inter[:,:3]=v;inter[:,3:6]=n;inter[:,6:8]=u
            fh.write(inter.tobytes());fh.write(f.astype(np.uint32).tobytes())
if __name__=='__main__':
    convert(sys.argv[1],sys.argv[2],float(sys.argv[3]))
