#!/usr/bin/env python3
"""Shuttleforge dual-scene whitebox prep (software-side data only).

Scenes (docs/design/SCENE_PRESELECT.md SS5/SS6, APPROVED_DIRECTION /
NOT_STARTED, engine delivery gate first -- this prep does NOT start the
formal scenes):
  1. saltflat_road   500x500m wet salt-flat + diagonal wet asphalt road,
                     concrete poles every 25m with catenary wires,
                     bus stop + emissive vending machine anchor.
  2. diamond_beach   black sand + scattered ice chunks, dusk light,
                     wet-sand reflection, ice SSS/refraction approx params.

Deterministic (fixed seeds), zero-budget procedural, Apache-2.0.
Outputs JSON scene data + material params + music briefs under
assets/scene_prep/.  Whitebox layout data only: no formal art, no
runtime import claim, real GPU NOT_VERIFIED.
"""
import hashlib
import json
import math
import os
import random
import sys

OUT = os.path.join(os.path.dirname(__file__), "..", "..", "assets", "scene_prep")


def dump(name, obj):
    path = os.path.normpath(os.path.join(OUT, name))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    text = json.dumps(obj, indent=1, sort_keys=True) + "\n"
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)
    return name, len(text.encode()), hashlib.sha256(text.encode()).hexdigest()


def catenary(p0, p1, sag, segments=16):
    pts = []
    for i in range(segments + 1):
        t = i / segments
        # parabola approx of catenary, sag max at midpoint
        y = p0[1] + (p1[1] - p0[1]) * t - sag * 4.0 * t * (1.0 - t)
        pts.append([round(p0[0] + (p1[0] - p0[0]) * t, 3), round(y, 3),
                    round(p0[2] + (p1[2] - p0[2]) * t, 3)])
    return pts


def saltflat_road():
    rng = random.Random(20261217)
    # Road along diagonal (-250,-250)->(250,250), width 7m, offset poles 6m.
    d = math.sqrt(0.5)
    road_len = 500.0 * math.sqrt(2.0)
    poles = []
    n = int(road_len // 25)
    for i in range(n + 1):
        s = -road_len / 2 + i * 25.0
        cx, cz = s * d, s * d
        px, pz = cx - 6.0 * d, cz + 6.0 * d  # perpendicular offset
        poles.append({"id": i, "pos": [round(px, 3), 0.0, round(pz, 3)],
                      "height_m": 9.0, "crossarm_y_m": 8.2,
                      "jitter_deg": round(rng.uniform(-0.6, 0.6), 3)})
    wires = []
    for a, b in zip(poles, poles[1:]):
        for side in (-1.1, 0.0, 1.1):
            pa = [a["pos"][0] + side * d, a["crossarm_y_m"], a["pos"][2] + side * d]
            pb = [b["pos"][0] + side * d, b["crossarm_y_m"], b["pos"][2] + side * d]
            wires.append({"from_pole": a["id"], "to_pole": b["id"],
                          "offset_m": side, "sag_m": 0.9,
                          "points": catenary(pa, pb, 0.9)})
    grass = []
    for i in range(240):  # sparse dry-grass silhouettes near road edge
        s = rng.uniform(-road_len / 2, road_len / 2)
        off = rng.choice([-1, 1]) * rng.uniform(4.2, 9.0)
        grass.append({"pos": [round(s * d - off * d, 3), 0.0,
                              round(s * d + off * d, 3)],
                      "height_m": round(rng.uniform(0.25, 0.55), 3),
                      "lean_deg": round(rng.uniform(-8, 8), 2)})
    return {
        "scene": "saltflat_road", "status": "WHITEBOX_PREP_NOT_STARTED",
        "extent_m": [500, 500],
        "terrain": {"base": "wet_saltflat_shallow_water", "height_amp_m": 0.15,
                    "water_depth_m": 0.02},
        "road": {"from": [-250, -250], "to": [250, 250], "width_m": 7.0,
                 "surface": "wet_asphalt", "centerline_dash_m": [3.0, 4.5]},
        "poles": poles, "wires": wires,
        "bus_stop": {"pos": [4.5, 0.0, -4.5], "size_m": [4.2, 2.6, 1.6],
                     "frame": "metal", "panels": "glass"},
        "vending_machine": {"pos": [6.8, 0.0, -6.8], "size_m": [1.1, 1.9, 0.7],
                            "emissive_anchor": True,
                            "emissive_color_srgb": [0.75, 0.92, 1.0],
                            "emissive_intensity": 6.0},
        "grass_tufts": grass,
        "sun": {"elevation_deg": 5.0, "azimuth_deg": 262.0},
        "fog": {"type": "distance", "start_m": 180.0, "end_m": 520.0},
        "camera_anchors": [
            {"name": "day1_first_render", "pos": [-38, 3.2, 30],
             "look_at": [6.8, 1.4, -6.8], "fov_deg": 55},
            {"name": "road_vanishing", "pos": [-120, 1.7, -120],
             "look_at": [120, 2.0, 120], "fov_deg": 50}],
    }


def diamond_beach():
    rng = random.Random(20261218)
    ice = []
    for i in range(140):
        # denser near waterline z~0, scattered on black sand z<0, surf z>0
        x = rng.uniform(-160, 160)
        z = rng.gauss(0, 14)
        scale = round(rng.lognormvariate(-0.4, 0.75), 3)  # ~0.2..2.5m
        ice.append({"id": i, "pos": [round(x, 3), round(scale * rng.uniform(0.15, 0.45), 3),
                                     round(z, 3)],
                    "scale_m": scale,
                    "rot_deg": [round(rng.uniform(0, 360), 1) for _ in range(3)],
                    "burial_frac": round(rng.uniform(0.1, 0.6), 3),
                    "in_surf": z > 2.0,
                    "noise_seed": rng.randrange(1 << 30)})
    return {
        "scene": "diamond_beach", "status": "WHITEBOX_PREP_NOT_STARTED",
        "extent_m": [400, 200],
        "terrain": {"base": "black_sand", "waterline_z_m": 0.0,
                    "sand_slope_deg": 2.5, "wet_band_m": 18.0},
        "ocean": {"direction_deg": 180.0, "wave_amp_m": 0.35,
                  "foam_band_m": 6.0},
        "ice_chunks": ice,
        "sun": {"elevation_deg": 4.0, "azimuth_deg": 248.0},
        "fog": {"type": "distance", "start_m": 150.0, "end_m": 460.0},
        "camera_anchors": [
            {"name": "ice_closeup", "pos": [3.5, 0.8, -6.0],
             "look_at": [0, 0.5, 0], "fov_deg": 48},
            {"name": "beach_wide", "pos": [-60, 6.0, -55],
             "look_at": [40, 1.0, 10], "fov_deg": 55}],
    }


MATERIALS = {
    "status": "PARAMS_ONLY_NOT_VERIFIED",
    "note": "Highest-standard targets; gaps vs current pipeline recorded, "
            "no silent downgrade. Real GPU NOT_VERIFIED.",
    "saltflat_road": {
        "wet_saltflat": {"albedo_srgb": [0.82, 0.78, 0.74], "roughness": 0.32,
                         "metallic": 0.0, "clearcoat_water_film": 0.85,
                         "reflection": "planar_or_ssr_target"},
        "wet_asphalt": {"albedo_srgb": [0.09, 0.09, 0.10], "roughness": 0.28,
                        "metallic": 0.0, "wet_specular_boost": 1.6,
                        "puddle_frac": 0.18},
        "concrete_pole": {"albedo_srgb": [0.55, 0.54, 0.52], "roughness": 0.9},
        "wire": {"albedo_srgb": [0.05, 0.05, 0.05], "roughness": 0.6,
                 "radius_m": 0.018},
        "bus_stop_glass": {"transmission": 0.85, "roughness": 0.08,
                           "ior": 1.52},
        "vending_emissive": {"emissive_srgb": [0.75, 0.92, 1.0],
                             "intensity": 6.0, "bloom_target": True},
        "dry_grass": {"albedo_srgb": [0.45, 0.38, 0.22], "roughness": 1.0,
                      "alpha_card": True},
    },
    "diamond_beach": {
        "black_sand_dry": {"albedo_srgb": [0.045, 0.045, 0.05],
                           "roughness": 0.95},
        "black_sand_wet": {"albedo_srgb": [0.03, 0.03, 0.035],
                           "roughness": 0.18, "reflection": "mirror_band_target"},
        "ice": {"ior": 1.31, "transmission": 0.72, "roughness": 0.12,
                "sss_approx": {"color_srgb": [0.35, 0.65, 0.85],
                               "radius_m": 0.35, "thickness_driven": True},
                "bubble_density": 0.35, "crack_density": 0.25,
                "wet_specular": 1.8,
                "gap": "true refraction/SSS need 1.0 pipeline; approx until then"},
        "ocean": {"albedo_srgb": [0.05, 0.12, 0.18], "roughness": 0.08,
                  "foam_albedo_srgb": [0.9, 0.93, 0.95]},
    },
    "atmosphere_both": {"model": "rayleigh_mie", "sun_elevation_deg": [4.0, 5.0],
                        "palette": "pink_violet_to_warm_orange",
                        "fog": "distance", "volumetric": "NOT_AVAILABLE_gap_recorded"},
}

MUSIC_BRIEFS = {
    "status": "BRIEF_ONLY_NO_AUDIO", "listening_verdict": "owner_only",
    "saltflat_road": {
        "title": "Saltflat Road (working)", "bpm": [60, 80],
        "genre": "ambient_vaporwave",
        "instruments": ["electric_piano", "warm_pad", "sub_bass_sine",
                        "tape_hiss_low"],
        "reverb": "heavy_hall", "key_suggest": "D_major_lydian",
        "structure": "sparse_intro->pad_swell->ep_motif->long_tail",
        "story": "empty road at dusk, one lit vending machine, nobody coming",
        "emotion": "lonely_calm_dreamcore",
        "render_route": "audio-lab (separate, not included)_song_brief_fluidsynth_sequencer_capture"},
    "diamond_beach": {
        "title": "Diamond Beach (working)", "bpm": [52, 68],
        "genre": "ambient_cinematic_higher_standard_than_road",
        "instruments": ["felt_piano", "glass_harmonics_synth", "warm_pad",
                        "low_strings_swell", "field_wave_noise_shaped"],
        "reverb": "cathedral_long", "key_suggest": "A_major_add9",
        "structure": "wave_pulse_intro->ice_glint_motif->strings_swell->dusk_fade",
        "story": "ice diamonds on black sand, last light through the ice",
        "emotion": "cold_awe_quiet_grief",
        "render_route": "audio-lab (separate, not included)_song_brief_fluidsynth_sequencer_capture"},
}


def main():
    entries = []
    for name, obj in [("saltflat_road.json", saltflat_road()),
                      ("diamond_beach.json", diamond_beach()),
                      ("materials.json", MATERIALS),
                      ("music_briefs.json", MUSIC_BRIEFS)]:
        entries.append(dump(name, obj))
    manifest = {"status": "WHITEBOX_PREP_NOT_STARTED",
                "formal_scene_started": False, "formal_art": False,
                "real_gpu": "NOT_VERIFIED",
                "files": [{"path": n, "bytes": b, "sha256": h}
                          for n, b, h in entries]}
    dump("MANIFEST.json", manifest)
    for n, b, h in entries:
        print(f"{n} {b} {h[:12]}")
    print("SCENE_PREP_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
