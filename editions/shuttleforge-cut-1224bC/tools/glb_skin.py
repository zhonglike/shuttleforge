import struct,json
import numpy as np
def load_glb(fn):
    d=open(fn,'rb').read()
    ln=struct.unpack('<I',d[12:16])[0]
    j=json.loads(d[20:20+ln])
    off=20+ln
    bln=struct.unpack('<I',d[off:off+4])[0]
    buf=d[off+8:off+8+bln]
    return j,buf
CT={5120:('b',1),5121:('B',1),5122:('h',2),5123:('H',2),5125:('I',4),5126:('f',4)}
NC={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
def accessor(j,buf,i):
    a=j['accessors'][i]; bv=j['bufferViews'][a['bufferView']]
    fmt,sz=CT[a['componentType']]; n=NC[a['type']]
    start=bv.get('byteOffset',0)+a.get('byteOffset',0)
    stride=bv.get('byteStride',sz*n)
    out=np.zeros((a['count'],n),dtype=np.float64 if fmt=='f' else np.int64)
    for k in range(a['count']):
        out[k]=struct.unpack_from('<'+fmt*n,buf,start+k*stride)
    return out
def quat_mat(q):
    x,y,z,w=q
    return np.array([
     [1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w),0],
     [2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w),0],
     [2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y),0],
     [0,0,0,1]],dtype=np.float64)
def node_local(n):
    if 'matrix' in n:
        return np.array(n['matrix'],dtype=np.float64).reshape(4,4).T
    m=np.eye(4)
    if 'scale' in n: m=m@np.diag([*n['scale'],1])
    if 'rotation' in n: m=quat_mat(n['rotation'])@m
    if 'translation' in n:
        t=np.eye(4);t[:3,3]=n['translation'];m=t@m
    return m
def world_mats(j,extra_rot=None):
    parent={}
    for i,n in enumerate(j['nodes']):
        for c in n.get('children',[]):parent[c]=i
    W={}
    def calc(i):
        if i in W:return W[i]
        m=node_local(j['nodes'][i])
        if extra_rot and i in extra_rot:
            m=m@extra_rot[i]
        if i in parent:m=calc(parent[i])@m
        W[i]=m;return m
    for i in range(len(j['nodes'])):calc(i)
    return W,parent
if __name__=='__main__':
    j,buf=load_glb('assets-src/mrtk/mrtk3_right.glb')
    W,p=world_mats(j)
    for i,n in enumerate(j['nodes']):
        print(i,n.get('name'),'parent',p.get(i),'pos',np.round(W[i][:3,3],3),
              'T',n.get('translation'),'R',np.round(n.get('rotation',[0,0,0,1]),2))
    prim=j['meshes'][0]['primitives'][0]
    pos=accessor(j,buf,prim['attributes']['POSITION'])
    print('verts',len(pos),'bounds',pos.min(0).round(3),pos.max(0).round(3))

def rot_axis(axis,ang):
    a=np.array(axis,dtype=np.float64);a=a/np.linalg.norm(a)
    K=np.array([[0,-a[2],a[1]],[a[2],0,-a[0]],[-a[1],a[0],0]])
    R=np.eye(3)+np.sin(ang)*K+(1-np.cos(ang))*(K@K)
    m=np.eye(4);m[:3,:3]=R;return m
def bake(fn,pose,out_cfm,texname):
    j,buf=load_glb(fn)
    names={n.get('name'):i for i,n in enumerate(j['nodes'])}
    extra={}
    for finger,angs in pose.items():
        for seg,ang in zip(['proximal','intermediate','distal'],angs):
            nm=f'{finger}_{seg}'
            if nm in names:extra[names[nm]]=rot_axis([1,0,0],ang)
    W,_=world_mats(j,extra)
    skin=j['skins'][0];joints=skin['joints']
    ibm=accessor(j,buf,skin['inverseBindMatrices']).reshape(-1,4,4)
    ibm=np.array([m.T for m in ibm])  # column-major -> row
    jm=np.array([W[joints[k]]@ibm[k] for k in range(len(joints))])
    prim=j['meshes'][0]['primitives'][0]
    pos=accessor(j,buf,prim['attributes']['POSITION'])
    nor=accessor(j,buf,prim['attributes']['NORMAL'])
    uv=accessor(j,buf,prim['attributes']['TEXCOORD_0'])
    ji=accessor(j,buf,prim['attributes']['JOINTS_0']).astype(int)
    jw=accessor(j,buf,prim['attributes']['WEIGHTS_0'])
    idx=accessor(j,buf,prim['indices']).flatten().astype(np.uint32)
    ph=np.hstack([pos,np.ones((len(pos),1))])
    out=np.zeros((len(pos),3));outn=np.zeros((len(pos),3))
    for k in range(4):
        m=jm[ji[:,k]]
        out+=jw[:,k:k+1]*np.einsum('nij,nj->ni',m,ph)[:,:3]
        outn+=jw[:,k:k+1]*np.einsum('nij,nj->ni',m[:,:3,:3],nor)
    outn/=np.maximum(np.linalg.norm(outn,axis=1,keepdims=True),1e-9)
    faces=idx.reshape(-1,3)
    with open(out_cfm,'wb') as fh:
        fh.write(b'CFM1');fh.write(struct.pack('<I',1))
        tb=texname.encode();fh.write(struct.pack('<I',len(tb)));fh.write(tb)
        fh.write(struct.pack('<II',len(out),len(faces)))
        inter=np.zeros((len(out),8),dtype=np.float32)
        inter[:,:3]=out;inter[:,3:6]=outn;inter[:,6:8]=uv
        fh.write(inter.tobytes());fh.write(faces.astype(np.uint32).tobytes())
    print(out_cfm,'verts',len(out),'faces',len(faces),'bounds',out.min(0).round(3),out.max(0).round(3))
