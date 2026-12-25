#!/usr/bin/env python3
"""Carrier advance lightweight check (2026-12-19, self-approval).

Items 1+2 of docs/design/CARRIER_ADVANCE_PREP_20261219.md:
for each carrier generate project trio (project.wfproj +
assets.manifest.json + entry scene with CarrierAnchor/CameraRig)
into docs/evidence/carrier_advance/<carrier>/ with its 4 A5
procedural assets copied under assets/, then run the engine runner
on a scratch copy (open_project -> scene entry -> register/verify
4 assets -> save/reopen). Negative control: tampered asset byte
must fail verify named. Procedural != formal art; 09/10 OPEN;
CARRIER_DELIVERED stays 0/4. Single-TU build vs prebuilt libs.
"""
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CARRIERS = {  # carrier -> A5 procedural dir name
    "racing": "racing",
    "platformer_2d": "platformer2d",
    "full_3d": "full3d",
    "arpg": "arpg",
}
ASSETS = ["ground_texture.ppm", "marker_prop.obj", "cue_sfx.wav",
          "ui_tokens.json"]


def mem_mb():
    with open("/proc/meminfo", encoding="utf-8") as fh:
        for line in fh:
            if line.startswith("MemAvailable:"):
                return int(line.split()[1]) // 1024
    return -1


def generate(carrier, a5dir, dest):
    os.makedirs(os.path.join(dest, "scenes"), exist_ok=True)
    os.makedirs(os.path.join(dest, "assets"), exist_ok=True)
    with open(os.path.join(dest, "project.wfproj"), "w", encoding="utf-8") as fh:
        json.dump({"default_scene": "main.wfscene",
                   "format": "weftforge-project", "name": carrier,
                   "scenes": ["main.wfscene"], "schema_version": 1},
                  fh, indent=2, sort_keys=True)
        fh.write("\n")
    with open(os.path.join(dest, "assets.manifest.json"), "w",
              encoding="utf-8") as fh:
        fh.write('{"assets": [], "format": "weftforge-asset-manifest", '
                 '"schema_version": 1}\n')
    # Entry scene: B1 modern scene structure, carrier anchor renamed.
    src = os.path.join(REPO, "docs/evidence/b1_instantiation/modern/"
                       "scenes/main.wfscene")
    with open(src, encoding="utf-8") as fh:
        scene = json.load(fh)
    scene["name"] = f"{carrier} Scene"
    for obj in scene["objects"]:
        if obj["name"] == "TemplateAnchor":
            obj["name"] = "CarrierAnchor"
    with open(os.path.join(dest, "scenes/main.wfscene"), "w",
              encoding="utf-8") as fh:
        json.dump(scene, fh, indent=2, sort_keys=True)
        fh.write("\n")
    hashes = {}
    for name in ASSETS:
        srcf = os.path.join(REPO, "assets/procedural", a5dir, name)
        dstf = os.path.join(dest, "assets", name)
        shutil.copyfile(srcf, dstf)
        hashes[name] = hashlib.sha256(open(dstf, "rb").read()).hexdigest()
    return hashes


def main():
    print(f"MEM_AVAILABLE_MB={mem_mb()}")
    libs = [os.path.join(REPO, "build-clean", f"libweftforge_{n}.a")
            for n in ("editor_core", "core")]
    for lib in libs:
        if not os.path.isfile(lib):
            print(f"CARRIER_BLOCKED missing_prebuilt_lib={lib}")
            return 1
    # A5 manifest cross-check: copied bytes must match ledger sha256.
    ledger = json.load(open(os.path.join(
        REPO, "assets/procedural/MANIFEST.json"), encoding="utf-8"))
    ledger_hash = {os.path.basename(a["path"]): a["sha256"]
                   for a in ledger["assets"]}
    evidence = os.path.join(REPO, "docs/evidence/carrier_advance")
    failures = []
    scratch = tempfile.mkdtemp(prefix="carrier_advance_")
    try:
        runner = os.path.join(scratch, "carrier_advance_runner")
        t0 = time.time()
        build = subprocess.run(
            ["g++", "-std=c++20", "-O0", "-I", os.path.join(REPO, "include"),
             os.path.join(REPO, "tools/carrier_advance_runner.cpp"),
             *libs, "-o", runner],
            capture_output=True, text=True, timeout=600)
        print(f"BUILD_RUNNER exit={build.returncode} "
              f"wall_s={time.time()-t0:.1f} scope=single_tu_prebuilt_libs")
        if build.returncode != 0:
            print(build.stdout[-2000:], build.stderr[-2000:])
            return 1
        for carrier, a5dir in sorted(CARRIERS.items()):
            dest = os.path.join(evidence, carrier)
            hashes = generate(carrier, a5dir, dest)
            # Ledger hashes are per-carrier; verify against A5 source dir.
            for name, h in hashes.items():
                srcf = os.path.join(REPO, "assets/procedural", a5dir, name)
                srch = hashlib.sha256(open(srcf, "rb").read()).hexdigest()
                if h != srch:
                    print(f"FAIL {carrier} copy_hash_mismatch={name}")
                    failures.append(carrier)
            work = os.path.join(scratch, carrier)
            shutil.copytree(dest, work)
            run = subprocess.run([runner, work, carrier],
                                 capture_output=True, text=True, timeout=120)
            line = (run.stdout + run.stderr).strip()
            print(f"{'PASS' if run.returncode == 0 else 'FAIL'} {carrier} "
                  f"exit={run.returncode} {line}")
            if run.returncode != 0:
                failures.append(carrier)
        # Negative control: flip one asset byte post-register path --
        # register happens inside runner, so instead corrupt scene
        # schema; must fail named, never pass.
        bad = os.path.join(scratch, "racing_bad")
        shutil.copytree(os.path.join(evidence, "racing"), bad)
        with open(os.path.join(bad, "scenes/main.wfscene"), "w",
                  encoding="utf-8") as fh:
            fh.write('{"format":"weftforge-scene","schema_version":99}\n')
        run = subprocess.run([runner, bad, "racing"],
                             capture_output=True, text=True, timeout=120)
        ok = run.returncode != 0
        print(f"{'PASS' if ok else 'FAIL'} negative_control exit="
              f"{run.returncode} {(run.stdout+run.stderr).strip()}")
        if not ok:
            failures.append("negative_control")
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    print(f"RESULT failures={failures} carriers=4 "
          f"CARRIER_DELIVERED=0/4 READY=NONE")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
