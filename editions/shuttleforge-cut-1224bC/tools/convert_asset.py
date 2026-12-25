# Poly Haven CC0 glTF -> Shuttleforge .cfm (grid-cluster decimation, UV preserved)
import sys, os, struct
sys.path.insert(0, os.path.join(os.path.dirname(__file__),'pylibs'))
import numpy as np, trimesh
from PIL import Image

def cluster(verts, normals, uvs, faces, cell):
    if cell<=0: return verts,normals,uvs,faces
    keys=np.floor(verts/cell).astype(np.int64)
    # exact cell keys only: a 32-bit-style xor hash collides for distant
    # cells and merged them into one vertex, stretching faces across the
    # model (tree-crown spikes, fixed 2026-12-25). Never hash-merge cells.
    uniq, inv=np.unique(keys, axis=0, return_inverse=True)
    inv=np.asarray(inv).ravel()
    n=len(uniq)
    nv=np.zeros((n,3)); nn=np.zeros((n,3)); nu=np.zeros((n,2)); cnt=np.zeros(n)
    np.add.at(nv,inv,verts); np.add.at(nn,inv,normals); np.add.at(nu,inv,uvs); np.add.at(cnt,inv,1)
    nv/=cnt[:,None]; nn/=cnt[:,None]; nu/=cnt[:,None]
    ln=np.linalg.norm(nn,axis=1,keepdims=True); nn/=np.maximum(ln,1e-6)
    nf=inv[faces]
    keep=(nf[:,0]!=nf[:,1])&(nf[:,1]!=nf[:,2])&(nf[:,0]!=nf[:,2])
    return nv.astype(np.float32),nn.astype(np.float32),nu.astype(np.float32),nf[keep].astype(np.uint32)

def convert(aid, cells, texmap, out):
    sc=trimesh.load(f'assets-src/{aid}/{aid}_1k.gltf')
    groups=[]
    for i,(name,g) in enumerate(sc.geometry.items()):
        # apply node transform if scene graph has it
        verts=np.array(g.vertices,dtype=np.float64)
        normals=np.array(g.vertex_normals,dtype=np.float64)
        uvs=np.array(g.visual.uv,dtype=np.float64) if hasattr(g.visual,'uv') and g.visual.uv is not None else np.zeros((len(verts),2))
        faces=np.array(g.faces)
        cell=cells[i] if i<len(cells) else cells[-1]
        v,n,u,f=cluster(verts,normals,uvs,faces,cell)
        tex=texmap[i] if i<len(texmap) else texmap[-1]
        print(aid,name,'faces',len(faces),'->',len(f),'tex',tex)
        groups.append((tex,v,n,u,f))
    with open(out,'wb') as fh:
        fh.write(b'CFM1'); fh.write(struct.pack('<I',len(groups)))
        for tex,v,n,u,f in groups:
            tb=tex.encode(); fh.write(struct.pack('<I',len(tb))); fh.write(tb)
            fh.write(struct.pack('<II',len(v),len(f)))
            inter=np.zeros((len(v),8),dtype=np.float32)
            inter[:,:3]=v; inter[:,3:6]=n; inter[:,6:8]=u
            fh.write(inter.tobytes()); fh.write(f.astype(np.uint32).tobytes())
    print('wrote',out,os.path.getsize(out))

def tex_raw(src,name,size=512):
    im=Image.open(src).convert('RGB').resize((size,size),Image.LANCZOS)
    im.save(f'engine/assets/tex/{name}.raw') if False else open(f'engine/assets/tex/{name}.raw','wb').write(im.tobytes())
    print('tex',name,size)

if __name__=='__main__':
    convert('island_tree_02',[0.03,0.06,0.05],
            ['tree_trunk','tree_leaves','tree_branches'],'engine/assets/models/island_tree.cfm')
    convert('fern_02',[0.012]*4,['fern']*4,'engine/assets/models/fern.cfm')
    convert('boulder_01',[0.03],['boulder'],'engine/assets/models/boulder.cfm')
    tex_raw('assets-src/island_tree_02/textures/island_tree_02_diff_1k.jpg','tree_trunk')
    tex_raw('assets-src/island_tree_02/textures/island_tree_02_leaves_diff_1k.jpg','tree_leaves')
    tex_raw('assets-src/island_tree_02/textures/island_tree_02_branches_diff_1k.jpg','tree_branches')
    tex_raw('assets-src/fern_02/textures/fern_02_diff_1k.jpg','fern')
    tex_raw('assets-src/boulder_01/textures/boulder_01_diff_1k.jpg','boulder')
