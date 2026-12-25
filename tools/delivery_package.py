#!/usr/bin/env python3
"""B17-01 per-carrier DELIVERED package builder/verifier.

Builds one deterministic delivery package per VERIFIED
carrier (racing / platformer_2d / arpg / full_3d):
carrier sources, resource manifest (sha256+size),
README, KNOWN_LIMITS, core-smoke evidence line, and a
PACKAGE_MANIFEST.json carrying the ten-item delivery
checklist (WF-M7-BATCH16-REVIEW-001). Items 9-10
(real-hardware baseline, platform/asset/audio coverage)
stay NOT VERIFIED, so DELIVERED is never self-judged
here; each carrier is applied for individually.

Usage:
  delivery_package.py build --out DIR --version V \
      --smoke-evidence FILE
  delivery_package.py verify --out DIR
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import sys

CARRIERS = {
    "racing": {
        "verdict": "Q6 batch6 VERIFIED/CLOSED (five-loop scope)",
        "sources": ["include/weftforge/framework/racing.h",
                    "src/framework/racing.cpp"],
        "limits": ["per-class Shipping NOT VERIFIED",
                   "Win32 visible window per class NOT VERIFIED",
                   "real-hardware baseline NOT VERIFIED",
                   "formal assets/audio NOT VERIFIED"],
    },
    "platformer_2d": {
        "verdict": "WF-M7-BATCH10 RUNTIME_CARRIER_VERIFIED",
        "sources": ["include/weftforge/framework/platformer2d.h",
                    "src/framework/platformer2d.cpp"],
        "limits": ["per-class Shipping NOT VERIFIED",
                   "rendering/audio NOT VERIFIED",
                   "real-hardware baseline NOT VERIFIED"],
    },
    "arpg": {
        "verdict": "WF-M7-BATCH11 RUNTIME_CARRIER_VERIFIED",
        "sources": ["include/weftforge/framework/arpg.h",
                    "src/framework/arpg.cpp",
                    "include/weftforge/framework/rpg.h",
                    "src/framework/rpg.cpp"],
        "limits": ["per-class Shipping NOT VERIFIED",
                   "rendering/audio/networking NOT VERIFIED",
                   "real-hardware baseline NOT VERIFIED"],
    },
    "full_3d": {
        "verdict": "WF-M7-BATCH12 RUNTIME_CARRIER_VERIFIED",
        "sources": ["include/weftforge/framework/full3d.h",
                    "src/framework/full3d.cpp"],
        "limits": ["per-class Shipping NOT VERIFIED",
                   "rendering quality NOT VERIFIED",
                   "audio/networking NOT VERIFIED",
                   "real-hardware baseline NOT VERIFIED"],
    },
}

# Ten-item delivery checklist; status is evidence-bound.
CHECKLIST = [
    ("01_five_loop_verified", "VERIFIED"),
    ("02_clean_dir_independent_build", "EVIDENCE_IN_REPORT"),
    ("03_resource_manifest", "IN_PACKAGE"),
    ("04_delivery_package", "IN_PACKAGE"),
    ("05_package_hash", "IN_PACKAGE"),
    ("06_core_smoke", "IN_PACKAGE"),
    ("07_docs", "IN_PACKAGE"),
    ("08_known_limits", "IN_PACKAGE"),
    ("09_real_hardware_baseline", "NOT_VERIFIED"),
    ("10_platform_asset_audio", "NOT_VERIFIED"),
]


# B94: standalone entry per carrier. racing exercises
# the real public API; others include their header so
# the package at least compiles/links standalone.
# B152: platformer_2d also exercises the real public
# API (default level session driven to the win phase).
# B154: full_3d likewise (default level: forward run,
# periodic jump + interact, all beacons, exit gate).
# B155: arpg likewise (default level: chase nearest
# alive enemy, melee attack, clear quest to won).
STANDALONE_MAIN = {
    "arpg": '''#include <cmath>
#include <cstdio>
#include "weftforge/framework/arpg.h"
int main() {
  using namespace wf::framework;
  auto created = ArpgSession::create(arpg_default_level());
  if (!created.ok()) { std::printf("CREATE_FAIL\\n"); return 1; }
  auto s = created.value();
  for (int i = 0; i < 60 * 120 &&
       s.phase() == ArpgPhase::Playing; ++i) {
    double mx = 0.0, my = 0.0, best = 1e30;
    for (const auto& e : s.enemies()) {
      if (!e.alive) continue;
      double dx = e.x - s.player_x();
      double dy = e.y - s.player_y();
      double d = std::sqrt(dx * dx + dy * dy);
      if (d < best) { best = d; mx = dx; my = dy; }
    }
    if (best > 1.0 && best < 1e29) { mx /= best; my /= best; }
    else { mx = 0.0; my = 0.0; }
    if (!s.frame(mx, my, true).ok()) {
      std::printf("FRAME_FAIL\\n");
      return 1;
    }
  }
  auto p = s.player_state();
  std::printf("ARPG_STANDALONE_OK phase=%s steps=%llu "
              "kills=%lld hp=%lld hash=%llu\\n",
              to_string(s.phase()),
              (unsigned long long)s.steps(),
              (long long)s.kills(),
              p.ok() ? (long long)p.value().hp : -1LL,
              (unsigned long long)s.state_hash());
  return s.phase() == ArpgPhase::Won ? 0 : 1;
}
''',
    "full_3d": '''#include <cstdio>
#include "weftforge/framework/full3d.h"
int main() {
  using namespace wf::framework;
  auto created =
      Full3dSession::create(full3d_default_level());
  if (!created.ok()) { std::printf("CREATE_FAIL\\n"); return 1; }
  auto s = created.value();
  for (int i = 0; i < 60 * 60 &&
       s.phase() == Full3dPhase::Playing; ++i) {
    Full3dInput input;
    input.move_z = 1.0;
    input.interact = true;
    input.jump = (i % 45 == 0);
    if (!s.frame(input).ok()) {
      std::printf("FRAME_FAIL\\n");
      return 1;
    }
  }
  std::printf("FULL_3D_STANDALONE_OK phase=%s "
              "steps=%llu x=%.3f hp=%.1f "
              "collected=%lld/%lld hash=%llu\\n",
              to_string(s.phase()),
              (unsigned long long)s.steps(),
              s.player_x(), s.hp(),
              (long long)s.collected(),
              (long long)s.beacon_total(),
              (unsigned long long)s.state_hash());
  return s.phase() == Full3dPhase::Won ? 0 : 1;
}
''',
    "platformer_2d": '''#include <cstdio>
#include "weftforge/framework/platformer2d.h"
int main() {
  using namespace wf::framework;
  auto created =
      Platformer2dSession::create(platformer2d_default_level());
  if (!created.ok()) { std::printf("CREATE_FAIL\\n"); return 1; }
  auto s = created.value();
  for (int i = 0; i < 60 * 60 &&
       s.phase() == Platformer2dPhase::Playing; ++i) {
    if (!s.frame(1.0, i % 90 == 0).ok()) {
      std::printf("FRAME_FAIL\\n");
      return 1;
    }
  }
  std::printf("PLATFORMER_2D_STANDALONE_OK phase=%s "
              "steps=%llu x=%.3f hash=%llu\\n",
              to_string(s.phase()),
              (unsigned long long)s.steps(),
              s.player_state().x,
              (unsigned long long)s.state_hash());
  return s.phase() == Platformer2dPhase::Won ? 0 : 1;
}
''',
    "racing": '''#include <cstdio>
#include "weftforge/framework/racing.h"
int main() {
  using namespace wf::framework;
  Vehicle vehicle{VehicleTuning{}};
  DriverInput input{};
  input.throttle = 1.0;
  for (int i = 0; i < 240; ++i) {
    auto r = vehicle.step(input, 1.0 / 60.0);
    if (!r.ok()) { std::printf("STEP_FAIL\\n"); return 1; }
  }
  std::printf("RACING_STANDALONE_OK steps=240 speed=%.3f\\n",
              vehicle.state().speed_mps());
  return vehicle.state().speed_mps() > 0.0 ? 0 : 1;
}
''',
}

INCLUDE_RE = re.compile(r'#include\s*"(weftforge/[^"]+)"')


def dependency_closure(root, sources):
    """B94 fix: B93 proved flat basename packaging broke
    include paths and dropped dependency headers
    (weftforge/core/result.h). Resolve the quoted
    weftforge/... include closure under include/, plus
    the matching src/<...>.cpp for each header when it
    exists. Unresolved includes fail the build loudly."""
    seen = []
    queue = list(sources)
    while queue:
        rel = queue.pop(0)
        if rel in seen:
            continue
        full = os.path.join(root, rel)
        if not os.path.exists(full):
            raise SystemExit(f"missing package file {rel}")
        seen.append(rel)
        with open(full, errors="replace") as f:
            for inc in INCLUDE_RE.findall(f.read()):
                queue.append(os.path.join("include", inc))
        if rel.startswith("include/weftforge/") and \
                rel.endswith(".h"):
            cpp = "src/" + rel[len("include/weftforge/"):-2] + ".cpp"
            if os.path.exists(os.path.join(root, cpp)):
                queue.append(cpp)
    return sorted(seen)


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def build(out, version, smoke_path, root):
    smoke = {}
    if smoke_path:
        with open(smoke_path) as f:
            for line in f:
                if line.startswith("SMOKE17 "):
                    parts = line.strip().split(" ", 2)
                    if len(parts) == 3:
                        smoke[parts[1]] = parts[2]
    summary = {}
    for name, spec in sorted(CARRIERS.items()):
        if name not in smoke:
            raise SystemExit(f"missing SMOKE17 evidence for {name}")
        pkg = os.path.join(out, name)
        if os.path.exists(pkg):
            shutil.rmtree(pkg)
        os.makedirs(os.path.join(pkg, "files"))
        # B94: preserve repo layout under files/ and ship
        # the full include dependency closure.
        closure = dependency_closure(root, spec["sources"])
        resources = []
        for rel in closure:
            src = os.path.join(root, rel)
            dst = os.path.join(pkg, "files", rel)
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            shutil.copyfile(src, dst)
            resources.append({"path": rel,
                              "package_file": "files/" + rel,
                              "sha256": sha256(src),
                              "bytes": os.path.getsize(src)})
        header = [s for s in spec["sources"]
                  if s.endswith(".h")][0]
        main_src = STANDALONE_MAIN.get(name) or (
            '#include <cstdio>\n#include "'
            + header[len("include/"):] + '"\n'
            'int main() { std::printf("'
            + name.upper() + '_STANDALONE_OK\\n"); return 0; }\n')
        with open(os.path.join(pkg, "files",
                               "standalone_main.cpp"), "w") as f:
            f.write(main_src)
        cpps = [r for r in closure if r.endswith(".cpp")]
        build_cmd = ("g++ -std=c++20 -I files/include "
                     "files/standalone_main.cpp "
                     + " ".join("files/" + c for c in cpps)
                     + f" -o {name}_demo")
        with open(os.path.join(pkg, "RESOURCE_MANIFEST.json"), "w") as f:
            json.dump({"carrier": name, "resources": resources},
                      f, indent=2, sort_keys=True)
            f.write("\n")
        with open(os.path.join(pkg, "README.md"), "w") as f:
            f.write(f"# {name} carrier delivery package\n\n"
                    f"- Version: {version}\n"
                    f"- VERIFIED basis: {spec['verdict']}\n"
                    f"- Core smoke: {smoke[name]}\n"
                    "- Standalone build (package files only, "
                    "no repo needed):\n"
                    f"  {build_cmd}\n"
                    f"  ./{name}_demo\n"
                    "- DELIVERED is not self-judged: checklist "
                    "items 09/10 remain NOT VERIFIED; this "
                    "carrier is applied for individually.\n")
        with open(os.path.join(pkg, "KNOWN_LIMITS.md"), "w") as f:
            f.write(f"# {name} known limits\n\n")
            for limit in spec["limits"]:
                f.write(f"- {limit}\n")
            f.write("- GPU performance NOT VERIFIED\n")
        with open(os.path.join(pkg, "SMOKE_EVIDENCE.txt"), "w") as f:
            f.write(f"SMOKE17 {name} {smoke[name]}\n")
        files = {}
        for dirpath, _dirs, names in os.walk(pkg):
            for fn in sorted(names):
                full = os.path.join(dirpath, fn)
                rel = os.path.relpath(full, pkg)
                files[rel] = {"sha256": sha256(full),
                              "bytes": os.path.getsize(full)}
        manifest = {
            "carrier": name,
            "version": version,
            "verdict_basis": spec["verdict"],
            "checklist": [{"item": k, "status": v}
                          for k, v in CHECKLIST],
            "delivered_self_judged": False,
            "files": files,
        }
        with open(os.path.join(pkg, "PACKAGE_MANIFEST.json"), "w") as f:
            json.dump(manifest, f, indent=2, sort_keys=True)
            f.write("\n")
        summary[name] = sha256(os.path.join(pkg, "PACKAGE_MANIFEST.json"))
        print(f"PACKAGE17 {name} manifest_sha256={summary[name]} "
              f"files={len(files) + 1} resources={len(resources)}")
    return summary


def verify(out):
    ok = True
    for name in sorted(CARRIERS):
        carrier_ok = True
        pkg = os.path.join(out, name)
        with open(os.path.join(pkg, "PACKAGE_MANIFEST.json")) as f:
            manifest = json.load(f)
        for rel, info in sorted(manifest["files"].items()):
            full = os.path.join(pkg, rel)
            if not os.path.exists(full) or sha256(full) != info["sha256"]:
                print(f"VERIFY17 {name} MISMATCH {rel}")
                ok = carrier_ok = False
        if manifest["delivered_self_judged"]:
            print(f"VERIFY17 {name} SELF_JUDGED_DELIVERED")
            ok = carrier_ok = False
        print(f"VERIFY17 {name} {'OK' if carrier_ok else 'FAIL'} "
              f"manifest_sha256="
              f"{sha256(os.path.join(pkg, 'PACKAGE_MANIFEST.json'))}")
    return ok


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("command", choices=["build", "verify"])
    ap.add_argument("--out", required=True)
    ap.add_argument("--version", default="dev")
    ap.add_argument("--smoke-evidence")
    ap.add_argument("--root", default=".")
    args = ap.parse_args()
    if args.command == "build":
        build(args.out, args.version, args.smoke_evidence, args.root)
    else:
        sys.exit(0 if verify(args.out) else 1)


if __name__ == "__main__":
    main()
