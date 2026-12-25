#!/usr/bin/env python3
"""Tanky butterfly knife (Sketchfab, CC-BY-4.0, Biser Borislawow)
models-inbox/tanky_butterfly_knife/scene.gltf
-> engine/assets/models/butterfly_{blade,grip1,grip2}.cfm
   + engine/assets/tex/butterfly_{blade,grip}_0.raw (512)

源结构: Grip_01/Blade/Grip_02 + Rivet*/RubberGrip_*/Pin/Lockpin 分离节点,
几何烘焙在源坐标(约毫米, XY 平面, 厚度 Z), 无骨骼无动画。
双铰链: Grip_01 绕 H1=(0,31), Grip_02 绕 H2=(-14,17) (铆钉中心实测)。
拆三件各自以铰链为原点(米), 引擎逐件绕 Z 旋转做折叠/甩开动画,
禁止静态整把。铆钉/橡胶按到两握柄轴线距离归属; Pin 归刀身(tang),
Lockpin(闩)归 Grip_02 末端。
"""
import json, os, struct
import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(__file__), '..')
SRC = os.path.join(ROOT, 'models-inbox/tanky_butterfly_knife')
g = json.load(open(os.path.join(SRC, 'scene.gltf')))
blob = open(os.path.join(SRC, 'scene.bin'), 'rb').read()

DT = {5126: '<f4', 5123: '<u2', 5125: '<u4', 5121: 'u1'}
NC = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}

def accessor(i):
    a = g['accessors'][i]
    bv = g['bufferViews'][a['bufferView']]
    off = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
    n, c = a['count'], NC[a['type']]
    arr = np.frombuffer(blob, dtype=DT[a['componentType']],
                        count=n * c, offset=off).reshape(n, c)
    return arr.astype(np.float64) if a['componentType'] == 5126 else arr

# 节点名 -> mesh 下标 (父节点名即部件名, 子节点 defaultMaterial 带 mesh)
parts = {}
for n in g['nodes']:
    if 'children' in n and n.get('name') not in ('Sketchfab_model', 'Collada visual scene group'):
        for ci in n['children']:
            if 'mesh' in g['nodes'][ci]:
                parts[n['name']] = g['nodes'][ci]['mesh']
print('parts:', parts)

H1 = np.array([0.0, 31.0])    # Grip_01 铰链 (Rivet001 中心约 (-2.7,31.1))
H2 = np.array([-14.0, 17.0])  # Grip_02 铰链 (Rivet 中心约 (-13.8,17.0))
HB = (H1 + H2) / 2            # 刀身原点取双铰链中点
# 握柄轴线方向 (铰链 -> 橡胶握把中心)
AX1 = np.array([55.6, -4.8]) - H1
AX2 = np.array([66.8, 9.4]) - H2
AX1 /= np.linalg.norm(AX1); AX2 /= np.linalg.norm(AX2)

def mesh_data(mi):
    p = g['meshes'][mi]['primitives'][0]
    v = accessor(p['attributes']['POSITION'])
    n = accessor(p['attributes']['NORMAL'])
    uv = accessor(p['attributes']['TEXCOORD_0'])
    f = accessor(p['indices']).reshape(-1, 3).astype(np.uint32)
    return v, n, uv, f

def axis_dist(pt, hinge, ax):
    d = pt - hinge
    return abs(d[0] * ax[1] - d[1] * ax[0])

assign = {'blade': [], 'grip1': [], 'grip2': []}  # (mesh下标, 贴图名)
for name, mi in parts.items():
    if name == 'Blade' or name == 'Pin':
        assign['blade'].append((mi, 'butterfly_blade_0'))
    elif name == 'Grip_01' or name == 'RubberGrip_01':
        assign['grip1'].append((mi, 'butterfly_grip_0'))
    elif name in ('Grip_02', 'RubberGrip_002', 'Lockpin'):
        assign['grip2'].append((mi, 'butterfly_grip_0'))
    else:  # Rivet*: 按中心到两握柄轴线距离归属
        v, _, _, _ = mesh_data(mi)
        c = v[:, :2].mean(0)
        if axis_dist(c, H1, AX1) <= axis_dist(c, H2, AX2):
            assign['grip1'].append((mi, 'butterfly_grip_0'))
        else:
            assign['grip2'].append((mi, 'butterfly_grip_0'))
        print(name, 'center', c.round(1), '->',
              'grip1' if assign['grip1'][-1][0] == mi else 'grip2')

ORIGIN = {'blade': HB, 'grip1': H1, 'grip2': H2}
for part, items in assign.items():
    # 同贴图合并成一组
    by_tex = {}
    for mi, tex in items:
        by_tex.setdefault(tex, []).append(mi)
    out = os.path.join(ROOT, f'engine/assets/models/butterfly_{part}.cfm')
    with open(out, 'wb') as fh:
        fh.write(b'CFM1'); fh.write(struct.pack('<I', len(by_tex)))
        for tex, mis in by_tex.items():
            vs, ns, uvs, fs, base = [], [], [], [], 0
            for mi in mis:
                v, n, uv, f = mesh_data(mi)
                v = v.copy()
                v[:, 0] = (v[:, 0] - ORIGIN[part][0]) * 0.001
                v[:, 1] = (v[:, 1] - ORIGIN[part][1]) * 0.001
                v[:, 2] *= 0.001
                vs.append(v); ns.append(n); uvs.append(uv); fs.append(f + base)
                base += len(v)
            v = np.vstack(vs); n = np.vstack(ns)
            uv = np.vstack(uvs); f = np.vstack(fs)
            n = n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
            tb = tex.encode()
            fh.write(struct.pack('<I', len(tb))); fh.write(tb)
            fh.write(struct.pack('<II', len(v), len(f)))
            inter = np.zeros((len(v), 8), dtype=np.float32)
            inter[:, :3] = v; inter[:, 3:6] = n; inter[:, 6:8] = uv
            fh.write(inter.tobytes()); fh.write(f.astype(np.uint32).tobytes())
            print(part, tex, 'verts', len(v), 'faces', len(f),
                  'min', v.min(0).round(3), 'max', v.max(0).round(3))
    print('wrote', out, os.path.getsize(out))

for src, dst in [('Blade_baseColor.jpeg', 'butterfly_blade_0.raw'),
                 ('Grip_baseColor.jpeg', 'butterfly_grip_0.raw')]:
    im = Image.open(os.path.join(SRC, 'textures', src)).convert('RGB')
    im = im.resize((512, 512), Image.LANCZOS)
    tp = os.path.join(ROOT, 'engine/assets/tex', dst)
    open(tp, 'wb').write(im.tobytes())
    print('wrote', tp, os.path.getsize(tp))
