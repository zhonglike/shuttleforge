#!/usr/bin/env python3
"""GLB reference-chain regression test (B100).

Codifies B98/B99 sample checks as repeatable automation:
positive sample reference chain + negative inputs must raise
named errors (no silent downgrade). Exit 0 = all pass.
Usage: glb_regression_test.py [path-to-glb]
"""
import hashlib, json, struct, sys

def parse(data):
    if len(data) < 12:
        raise ValueError("truncated_header")
    magic, version, length = struct.unpack("<III", data[:12])
    if magic != 0x46546C67:
        raise ValueError("bad_magic")
    if length != len(data):
        raise ValueError("length_mismatch")
    off, gltf, bin_len = 12, None, 0
    while off + 8 <= len(data):
        clen, ctype = struct.unpack("<II", data[off:off+8])
        chunk = data[off+8:off+8+clen]
        if ctype == 0x4E4F534A:
            gltf = json.loads(chunk)
        elif ctype == 0x004E4942:
            bin_len = clen
        off += 8 + clen
    return gltf, bin_len

def check_refs(g, bin_len):
    errs = []
    bvs = g.get("bufferViews", [])
    for i, bv in enumerate(bvs):
        end = bv.get("byteOffset", 0) + bv["byteLength"]
        if end > bin_len:
            errs.append(f"bufferView{i}_oob")
    for i, acc in enumerate(g.get("accessors", [])):
        if acc["bufferView"] >= len(bvs):
            errs.append(f"accessor{i}_bad_bv")
    for i, tex in enumerate(g.get("textures", [])):
        if tex.get("source", 0) >= len(g.get("images", [])):
            errs.append(f"texture{i}_bad_image")
    for mi, mesh in enumerate(g.get("meshes", [])):
        for pi, prim in enumerate(mesh["primitives"]):
            for name, ai in prim.get("attributes", {}).items():
                if ai >= len(g.get("accessors", [])):
                    errs.append(f"mesh{mi}prim{pi}_{name}_bad_accessor")
            if "indices" in prim and prim["indices"] >= len(g.get("accessors", [])):
                errs.append(f"mesh{mi}prim{pi}_indices_bad")
            if "material" in prim and prim["material"] >= len(g.get("materials", [])):
                errs.append(f"mesh{mi}prim{pi}_material_bad")
    for ni, node in enumerate(g.get("nodes", [])):
        if "mesh" in node and node["mesh"] >= len(g.get("meshes", [])):
            errs.append(f"node{ni}_bad_mesh")
    ext = [b.get("uri") for b in g.get("buffers", [])] + \
          [im.get("uri") for im in g.get("images", [])]
    return errs, ext

def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "assets/models/DamagedHelmet.glb"
    data = open(path, "rb").read()
    print(f"file {path} bytes {len(data)} sha256 {hashlib.sha256(data).hexdigest()[:16]}")
    g, bin_len = parse(data)
    print(f"bin_bytes {bin_len} meshes {len(g.get('meshes',[]))} "
          f"accessors {len(g.get('accessors',[]))} bufferViews {len(g.get('bufferViews',[]))} "
          f"materials {len(g.get('materials',[]))} textures {len(g.get('textures',[]))} "
          f"images {len(g.get('images',[]))} nodes {len(g.get('nodes',[]))} "
          f"scenes {len(g.get('scenes',[]))}")
    errs, ext = check_refs(g, bin_len)
    print("reference_errors", "NONE" if not errs else errs)
    print("external_uris", ext)
    fails = 0
    cases = [("truncated", data[:len(data)//2], "length_mismatch"),
             ("bad_magic", b"XXXX" + data[4:], "bad_magic"),
             ("empty", b"", "truncated_header")]
    for name, blob, expect in cases:
        try:
            parse(blob)
            print(f"neg {name} NO_ERROR expected {expect} FAIL"); fails += 1
        except ValueError as e:
            ok = str(e) == expect
            print(f"neg {name} raised ValueError {e} expected {expect} {'ok' if ok else 'FAIL'}")
            fails += 0 if ok else 1
    print("neg valid ok")
    ok = not errs and all(u is None for u in ext) and fails == 0
    print("GLB_REGRESSION", "PASS" if ok else "FAIL")
    return 0 if ok else 1

if __name__ == "__main__":
    sys.exit(main())
