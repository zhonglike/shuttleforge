#!/usr/bin/env python3
"""models-inbox/karambit_knife.zip (Sketchfab, CC-BY-4.0, Mohammad Edi Irawan)
-> engine/assets/models/karambit_knife.cfm + engine/assets/tex/karambit_knife_0.raw

源 glTF 有两份完全相同的几何（重复节点），只取第一份。
源朝向：X 长轴（柄 +X、爪尖 -X），刃面 XZ，厚度 Y。
引擎刀具约定：Y 长轴（刃 +Y、柄 -Y），刃面 XY，厚度 Z。
变换 (x,y,z)->(-z,-x,y) 为真旋转（det=+1），法线同变换。
"""
import os, struct, sys, zipfile
sys.path.insert(0, os.path.join(os.path.dirname(__file__), 'pylibs'))
import numpy as np, trimesh
from PIL import Image

ROOT = os.path.join(os.path.dirname(__file__), '..')
TMP = '/tmp/karambit-convert'
os.makedirs(TMP + '/textures', exist_ok=True)
z = zipfile.ZipFile(os.path.join(ROOT, 'models-inbox/karambit_knife.zip'))
for n in ['scene.gltf', 'scene.bin']:
    open(os.path.join(TMP, n), 'wb').write(z.read(n))
open(os.path.join(TMP, 'textures/karambit.002_baseColor.png'), 'wb').write(
    z.read('textures/karambit.002_baseColor.png'))

sc = trimesh.load(os.path.join(TMP, 'scene.gltf'))
g = next(iter(sc.geometry.values()))  # 两份几何相同，只取一份
v = np.array(g.vertices, dtype=np.float64)
n = np.array(g.vertex_normals, dtype=np.float64)
uv = np.array(g.visual.uv, dtype=np.float64)
faces = np.array(g.faces, dtype=np.uint32)
def rot(a): return np.stack([-a[:, 2], -a[:, 0], a[:, 1]], axis=1)
v, n = rot(v), rot(n)
n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
print('verts', len(v), 'faces', len(faces),
      'min', v.min(0).round(3), 'max', v.max(0).round(3))

out = os.path.join(ROOT, 'engine/assets/models/karambit_knife.cfm')
tex = b'karambit_knife_0'
with open(out, 'wb') as fh:
    fh.write(b'CFM1'); fh.write(struct.pack('<I', 1))
    fh.write(struct.pack('<I', len(tex))); fh.write(tex)
    fh.write(struct.pack('<II', len(v), len(faces)))
    inter = np.zeros((len(v), 8), dtype=np.float32)
    inter[:, :3] = v; inter[:, 3:6] = n; inter[:, 6:8] = uv
    fh.write(inter.tobytes()); fh.write(faces.tobytes())
print('wrote', out, os.path.getsize(out))

im = Image.open(os.path.join(TMP, 'textures/karambit.002_baseColor.png')).convert('RGB')
im = im.resize((512, 512), Image.LANCZOS)
tp = os.path.join(ROOT, 'engine/assets/tex/karambit_knife_0.raw')
open(tp, 'wb').write(im.tobytes())
print('wrote', tp, os.path.getsize(tp))
