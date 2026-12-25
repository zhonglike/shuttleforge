#!/usr/bin/env python3
"""C6 platform capability probe + fallback decision (P4).

GPT 2026-12-16 05:06 PASS WITH CONDITIONS (BACKEND-07):
C5 software-sim sub-item CLOSED, overall OPEN, real device
NOT COVERED; C6 local fix accepted, overall CANDIDATE;
contract OVERALL CANDIDATE, not frozen (merge waits for
B50). Probes the CURRENT platform only (Ubuntu
leg run locally; the same script is the Windows VM leg when
run there -- see docs/design/M8_CONTRACT_C6_PLATFORM_FALLBACK.md
VM checklist; Windows values are NOT PROBED until then and
must not be filled in from Ubuntu results).

Fallback doctrine (C1.2/C4.5): flag-off named fallback
`existing_sky_water_path`, zero M8 allocation, never a
silent second render path; a software Vulkan device
(llvmpipe/SwiftShader/CPU type) is not a GPU and grants no
GPU claim; LUT sampling, when used, is LUT-BR-1.0.0 via the
domain-checked path or the named fallback on identity
failure. Exit 0 = probe completed (capability absence is a
finding, not a script failure).
"""
import argparse
import math
import os
import struct
import sys
# BACKEND-08: platform is optional in the embed subset too
# (absent entirely, or a supplement whose calls raise);
# absence degrades platform fields to named NOT_COVERED.
try:
    import platform
except Exception:                        # embed subset
    platform = None
# BATCH-05 P3 embed compatibility: the embed subset may lack
# subprocess/shutil. Absence degrades the Vulkan/tooling probe
# to a named NOT_COVERED -- never fabricated device values,
# never a crash at import time.
try:
    import subprocess
except ImportError:                      # embed subset
    subprocess = None
try:
    import shutil
except ImportError:                      # embed subset
    shutil = None
try:
    import json
    json.dumps({"probe": 1})  # embed stub may raise
except Exception:                        # embed subset
    json = None
try:
    import hashlib
    hashlib.sha256(b"probe").hexdigest()
except Exception:                        # embed stub raises
    hashlib = None

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "m8_sky_prototype"))
import mini_json  # noqa: E402  (BACKEND-07: embed may lack json)


def dumps_json(obj, indent=1):
    """Serialize evidence: stdlib json when present, else the
    bundled mini_json serializer. Returns (text, status);
    status names the degradation, values are never faked."""
    if json is not None:
        # No default=str: a non-serializable value must fail
        # named (caller degrades), never silently stringify.
        return json.dumps(obj, indent=indent), "stdlib_json"
    return mini_json.dumps(obj, indent=indent), \
        "NOT_COVERED (json module absent in embed; " \
        "mini_json serializer used)"


def parse_evidence_text(text):
    """Parse evidence text back; (obj, status).

    BACKEND-08: truncated / malformed / trailing-garbage
    evidence degrades to a named NOT_COVERED status with
    obj=None -- never an uncaught JSONDecodeError, never a
    partially fabricated object. Without stdlib json the
    embed has no parser (mini_json is serializer-only), so
    parsing itself is named NOT_COVERED there.
    """
    if json is None:
        return None, ("NOT_COVERED (json module absent in "
                      "embed; evidence parse not attempted, "
                      "mini_json is serializer-only)")
    if not isinstance(text, (str, bytes)):
        return None, ("NOT_COVERED (evidence parse input "
                      "type %s unsupported)"
                      % type(text).__name__)
    if not text or not text.strip():
        return None, "NOT_COVERED (evidence text empty)"
    try:
        return json.loads(text), "parsed_stdlib_json"
    except Exception as exc:  # noqa: BLE001 - named degrade
        return None, ("NOT_COVERED (evidence parse failed "
                      "named: %s: %s)"
                      % (type(exc).__name__, exc))


def vulkan_devices():
    if subprocess is None or shutil is None:
        return {"vulkaninfo": None, "devices": [],
                "status": "NOT_COVERED",
                "note": "subprocess/shutil unavailable in "
                        "this runtime (embed subset); Vulkan "
                        "probe NOT run, no device values "
                        "fabricated"}
    exe = shutil.which("vulkaninfo")
    if not exe:
        return {"vulkaninfo": None, "devices": [],
                "note": "vulkaninfo not on PATH"}
    try:
        out = subprocess.run([exe, "--summary"],
                             capture_output=True, text=True,
                             timeout=30).stdout
    except Exception as e:  # noqa: BLE001 - recorded
        return {"vulkaninfo": exe, "devices": [],
                "note": "vulkaninfo failed: %r" % (e,)}
    devices, cur = [], None
    for line in out.splitlines():
        s = line.strip()
        if s.startswith("GPU") and s.endswith(":"):
            cur = {}
            devices.append(cur)
        elif cur is not None and "=" in s:
            k, _, v = s.partition("=")
            if k.strip() in ("apiVersion", "deviceType",
                             "deviceName", "driverName",
                             "vendorID", "deviceID"):
                cur[k.strip()] = v.strip()
    for d in devices:
        name = (d.get("deviceName") or "").lower()
        d["software"] = (
            d.get("deviceType") == "PHYSICAL_DEVICE_TYPE_CPU"
            or any(t in name for t in
                   ("llvmpipe", "swiftshader", "software")))
    return {"vulkaninfo": exe, "devices": devices}


def float_digest():
    """Platform float behaviour fingerprint for cross-platform
    comparison (C6: platform-internal byte-identical;
    cross-platform tolerance with stated bound)."""
    vals = []
    for i in range(1, 65):
        x = i * 0.173
        vals.append(math.sin(x) * math.cos(x / 3.0)
                    + math.exp(-x / 7.0))
    if hashlib is None:
        return "NOT_COVERED (hashlib unavailable in embed)"
    return hashlib.sha256(
        b"".join(struct.pack("<d", v) for v in vals)
    ).hexdigest()


def adapter_fallback_probe():
    from adapter import M8Adapter
    a = M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                          "enabled": False})
    from datetime import datetime, timezone
    fb = a.update(datetime(2026, 12, 16, tzinfo=timezone.utc),
                  0.0)
    result = {"flag_off_live_resources": a.live_resources,
              "flag_off_fallback": fb}
    a.shutdown()
    return result


def lut_probe():
    # BACKEND-06 embed sim: frozen LUT chain may need modules
    # absent in the embed subset (hashlib); degrade named.
    try:
        return _lut_probe_inner()
    except Exception as exc:  # noqa: BLE001
        return {"lut_id": "LUT-BR-1.0.0",
                "status": "NOT_COVERED",
                "note": "LUT probe unavailable in this runtime "
                        "(%s); no values fabricated"
                        % type(exc).__name__}


def _lut_probe_inner():
    from lut_domain import Lut3DDomainChecked, LutDomainError
    from lut_residual_fix import REPAIR_AZS, VIEWS
    lut = Lut3DDomainChecked(VIEWS, REPAIR_AZS)
    zenith_exact = lut.sample(20.0, 90.0, 0.0) \
        == lut.sample(20.0, 90.0, 123.0)
    try:
        lut.sample(65.0, 30.0, 45.0)
        rejected = None
    except LutDomainError as e:
        rejected = e.code
    return {"lut_id": "LUT-BR-1.0.0",
            "memory_bytes": lut.memory_bytes,
            "zenith_az_independent_exact": zenith_exact,
            "out_of_domain_error": rejected}


def decide(vk):
    if vk.get("status") == "NOT_COVERED":
        return {"path": "probe_not_covered_named_fallback",
                "status": "Vulkan probe NOT_COVERED in this "
                          "runtime (embed subset, subprocess "
                          "absent); capability unknown, not "
                          "absent -- flag-off "
                          "existing_sky_water_path until a "
                          "full-runtime probe runs"}
    real = [d for d in vk["devices"] if not d["software"]]
    if real:
        return {"path": "gpu_candidate",
                "status": "GPU device present; equivalence to "
                          "CPU reference NOT VERIFIED (C5/C6), "
                          "LUT-BR-1.0.0 gate must be re-run "
                          "on device before any claim",
                "devices": [d.get("deviceName") for d in real]}
    if vk["devices"]:
        return {"path": "cpu_reference_named_fallback",
                "status": "software Vulkan only (%s); not a "
                          "GPU, no GPU claim; M8 runs CPU "
                          "reference or flag-off "
                          "existing_sky_water_path"
                          % ", ".join(d.get("deviceName", "?")
                                      for d in vk["devices"])}
    return {"path": "flag_off_named_fallback",
            "status": "no Vulkan device probed; flag-off "
                      "existing_sky_water_path, zero M8 "
                      "allocation, no second render path"}


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "m8-c6",
        "c6_platform_probe_local.json"))
    args = ap.parse_args(argv)
    vk = vulkan_devices()

    def safe(fn):
        # Embed subset: supplement platform.py may need the
        # missing subprocess module (VM run1 crash, retained);
        # degrade to named NOT_COVERED, never fabricate.
        try:
            return fn()
        except Exception as exc:  # noqa: BLE001
            return "NOT_COVERED (%s)" % type(exc).__name__

    result = {
        "authority": "GPT 2026-12-16 05:06 PASS WITH "
                     "CONDITIONS; BACKEND-07 P1; C6 local "
                     "fix accepted, overall CANDIDATE, "
                     "real embed NOT COVERED",
        "probed_platform": {
            "system": safe(lambda: platform.system()),
            "release": safe(lambda: platform.release()),
            "platform": safe(lambda: platform.platform()),
            "machine": safe(lambda: platform.machine()),
            "python_version": safe(lambda: platform.python_version()),
            "cpu_count": os.cpu_count(),
            "display_env": bool(os.environ.get("DISPLAY")),
            "dri_devices": sorted(os.listdir("/dev/dri"))
            if os.path.isdir("/dev/dri") else [],
        },
        "tooling": ({t: shutil.which(t) for t in
                     ("cc", "c++", "cl", "cmake", "ninja",
                      "vulkaninfo", "glxinfo", "powershell",
                      "pwsh")} if shutil is not None else
                    {"status": "NOT_COVERED",
                     "note": "shutil unavailable (embed "
                             "subset); tooling not probed"}),
        "probe_coverage": {
            "json_available": json is not None,
            "json_status": ("stdlib_json" if json is not None
                            else "NOT_COVERED (json absent; "
                                 "mini_json serializer)"),
            "platform_available": platform is not None,
            "subprocess_available": subprocess is not None,
            "shutil_available": shutil is not None,
            "vulkan": vk.get("status", "PROBED")},
        "vulkan": vk,
        "float_digest_sha256": float_digest(),
        "adapter_fallback": adapter_fallback_probe(),
        "lut": lut_probe(),
        "fallback_decision": decide(vk),
        "windows_leg": ("PROBED in this run (Windows)"
                        if safe(lambda: platform.system()) == "Windows"
                        else "NOT PROBED in this run; run "
                        "this script on the Windows VM per "
                        "the C6 checklist, do not copy "
                        "Ubuntu values"),
        "not_covered": ["real GPU behaviour / equivalence",
                        "real device loss (software sim only)",
                        "real embed runtime (simulated locally)",
                        "whole-contract freeze / VERIFIED"],
    }
    os.makedirs(os.path.dirname(os.path.abspath(
        args.json_out)), exist_ok=True)
    try:
        _, ser_status = dumps_json(result, indent=1)
        result["serialization"] = ser_status
        text, _ = dumps_json(result, indent=1)
    except (mini_json.MiniJsonError, TypeError,
            ValueError) as exc:
        # Named degradation: evidence file states the failure,
        # no values fabricated to force serialization.
        text = mini_json.dumps({
            "serialization": "NOT_COVERED (%s: %s)"
                             % (type(exc).__name__, exc),
            "authority": result["authority"]}, indent=1)
    # BACKEND-08 parse-back: evidence that does not parse
    # (truncated/malformed) degrades named, never shipped
    # as if valid. In json-absent embed parse is itself
    # NOT_COVERED and the mini_json text stands as-is.
    if json is not None:
        _obj, parse_status = parse_evidence_text(text)
        if _obj is None:
            text = mini_json.dumps({
                "serialization": parse_status,
                "authority": result["authority"]}, indent=1)
    with open(args.json_out, "w") as f:
        f.write(text + "\n")
    print(text)
    print("probe complete ->", args.json_out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
