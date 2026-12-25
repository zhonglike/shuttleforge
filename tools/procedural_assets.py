#!/usr/bin/env python3
"""A5 procedural asset generator (2026-12-18). Deterministic, zero-budget,
self-made assets for the four M7 carriers. NOT formal art: procedural scope
only, ledgered in assets/procedural/MANIFEST.json. Re-running reproduces
byte-identical files (fixed seeds, no timestamps)."""
import hashlib, json, math, struct, wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent / "assets" / "procedural"
CARRIERS = {
    "racing":       dict(seed=11, base=(38, 38, 44),  accent=(232, 72, 48),  sfx=(220, 440)),
    "platformer2d": dict(seed=22, base=(64, 140, 72), accent=(250, 205, 70), sfx=(523, 784)),
    "full3d":       dict(seed=33, base=(70, 84, 110), accent=(90, 200, 230), sfx=(392, 587)),
    "arpg":         dict(seed=44, base=(52, 44, 66),  accent=(200, 60, 90),  sfx=(330, 262)),
}

def rng(seed):
    x = seed * 2654435761 & 0xFFFFFFFF
    while True:
        x ^= x << 13 & 0xFFFFFFFF; x ^= x >> 17; x ^= x << 5 & 0xFFFFFFFF
        yield x / 0xFFFFFFFF

def texture(cfg, size=256):
    """Checker + value-noise ground texture, binary PPM (P6)."""
    r = rng(cfg["seed"]); grid = [[next(r) for _ in range(17)] for _ in range(17)]
    out = bytearray(f"P6\n{size} {size}\n255\n".encode())
    for y in range(size):
        for x in range(size):
            gx, gy = x / size * 16, y / size * 16
            ix, iy = int(gx), int(gy); fx, fy = gx - ix, gy - iy
            n = (grid[iy][ix] * (1-fx) * (1-fy) + grid[iy][ix+1] * fx * (1-fy)
                 + grid[iy+1][ix] * (1-fx) * fy + grid[iy+1][ix+1] * fx * fy)
            checker = 0.92 if (x // 32 + y // 32) % 2 else 1.0
            k = (0.55 + 0.6 * n) * checker
            out += bytes(min(255, int(c * k)) for c in cfg["base"])
    return bytes(out)

def prop_obj(cfg):
    """Low-poly marker prop: tapered 8-gon prism (OBJ, meters, Y-up)."""
    lines = ["# Shuttleforge procedural prop, self-made, Apache-2.0"]
    for ring, (rad, h) in enumerate(((0.5, 0.0), (0.32, 1.2))):
        for i in range(8):
            a = i / 8 * 2 * math.pi
            lines.append(f"v {rad*math.cos(a):.6f} {h:.6f} {rad*math.sin(a):.6f}")
    lines.append("v 0.000000 1.600000 0.000000")
    for i in range(8):
        j = (i + 1) % 8
        lines += [f"f {i+1} {j+1} {j+9}", f"f {i+1} {j+9} {i+9}", f"f {i+9} {j+9} 17"]
    return ("\n".join(lines) + "\n").encode()

def sfx_wav(cfg, seconds=0.35, rate=48000):
    """Two-tone synth cue, 16-bit mono WAV, exp decay. Placeholder SFX."""
    frames = int(seconds * rate); buf = bytearray()
    for i in range(frames):
        f = cfg["sfx"][0] if i < frames // 2 else cfg["sfx"][1]
        v = math.sin(2 * math.pi * f * i / rate) * math.exp(-3 * i / frames) * 0.6
        buf += struct.pack("<h", int(v * 32767))
    import io
    bio = io.BytesIO()
    with wave.open(bio, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
        w.writeframes(bytes(buf))
    return bio.getvalue()

def main():
    manifest = {"scope": "PROCEDURAL_NOT_FORMAL_ART", "license": "Apache-2.0 (self-made)",
                "generator": "tools/procedural_assets.py", "assets": []}
    for name, cfg in CARRIERS.items():
        d = ROOT / name; d.mkdir(parents=True, exist_ok=True)
        files = {
            "ground_texture.ppm": texture(cfg),
            "marker_prop.obj": prop_obj(cfg),
            "cue_sfx.wav": sfx_wav(cfg),
            "ui_tokens.json": (json.dumps({
                "carrier": name, "accent_rgb": cfg["accent"], "base_rgb": cfg["base"],
                "font_scale": 1.0, "corner_radius_px": 6}, indent=2) + "\n").encode(),
        }
        for fn, data in sorted(files.items()):
            (d / fn).write_bytes(data)
            manifest["assets"].append({
                "carrier": name, "path": f"assets/procedural/{name}/{fn}",
                "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest(),
                "source": "procedural self-made", "formal_art": False})
    (ROOT / "MANIFEST.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"generated {len(manifest['assets'])} assets")

if __name__ == "__main__":
    main()
