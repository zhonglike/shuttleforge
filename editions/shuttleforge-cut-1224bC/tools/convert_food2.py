#!/usr/bin/env python3
"""models-inbox Fab 免费食物 GLB -> .cfm + 512 raw 贴图
bread_roll_whplehh_high.glb / roasted_piglet_wdzmcjeaa_high.glb
源为厘米单位、节点变换 0.01；几何本地坐标 cm，乘 0.01 转米，
XZ 居中、Y 底面归零，聚类减面（UV 保留）。"""
import os, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), 'pylibs'))
sys.path.insert(0, os.path.dirname(__file__))
import numpy as np, trimesh
from PIL import Image
from convert_asset import cluster

ROOT = os.path.join(os.path.dirname(__file__), '..')

def convert(src, out_name, cell):
    sc = trimesh.load(os.path.join(ROOT, 'models-inbox', src))
    g = next(iter(sc.geometry.values()))
    v = np.array(g.vertices, dtype=np.float64) * 0.01
    n = np.array(g.vertex_normals, dtype=np.float64)
    uv = np.array(g.visual.uv, dtype=np.float64)
    f = np.array(g.faces)
    v[:, 0] -= (v[:, 0].min() + v[:, 0].max()) / 2
    v[:, 2] -= (v[:, 2].min() + v[:, 2].max()) / 2
    v[:, 1] -= v[:, 1].min()
    v2, n2, u2, f2 = cluster(v, n, uv, f, cell)
    print(src, 'faces', len(f), '->', len(f2),
          'size_m', np.round(v.max(0) - v.min(0), 3).tolist())
    tex = (out_name + '_0').encode()
    out = os.path.join(ROOT, 'engine/assets/models', out_name + '.cfm')
    with open(out, 'wb') as fh:
        fh.write(b'CFM1'); fh.write(struct.pack('<I', 1))
        fh.write(struct.pack('<I', len(tex))); fh.write(tex)
        fh.write(struct.pack('<II', len(v2), len(f2)))
        inter = np.zeros((len(v2), 8), dtype=np.float32)
        inter[:, :3] = v2; inter[:, 3:6] = n2; inter[:, 6:8] = u2
        fh.write(inter.tobytes()); fh.write(f2.astype(np.uint32).tobytes())
    print('wrote', out, os.path.getsize(out))
    im = g.visual.material.baseColorTexture.convert('RGB').resize((512, 512), Image.LANCZOS)
    tp = os.path.join(ROOT, 'engine/assets/tex', out_name + '_0.raw')
    open(tp, 'wb').write(im.tobytes())
    print('wrote', tp, os.path.getsize(tp))

convert('bread_roll_whplehh_high.glb', 'bread_roll', 0.003)
convert('roasted_piglet_wdzmcjeaa_high.glb', 'roasted_piglet', 0.006)
