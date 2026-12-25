#!/usr/bin/env python3
"""C5 real Vulkan device-loss admission + fault-injection
probe and executable test plan (BACKEND-07 P0).

GPT 2026-12-16 05:06 PASS WITH CONDITIONS: C5 software-sim
sub-item CLOSED, overall OPEN, real device NOT COVERED;
contract OVERALL CANDIDATE, not frozen. This script talks
to the real Vulkan loader via ctypes (no vulkaninfo, no
subprocess): enumerates instance version, physical devices
(name/type/vendor/driver/api), device extensions relevant
to fault diagnosis/injection (VK_EXT_device_fault,
VK_EXT_debug_utils is instance-level, robustness exts),
instance layers (validation), and applies the admission
rule: a software device (PHYSICAL_DEVICE_TYPE_CPU or
llvmpipe/SwiftShader/softpipe name) is NOT ADMITTED and
never substitutes for real hardware. With no admitted
device every loss/recovery plan step is reported
NOT COVERED, as-is.

Execution of the loss plan is gated three ways: an admitted
device, --execute-on-real-device, and an explicit
--trigger choice whose risk the owner has confirmed
(hang-shader TDR / driver reset can destabilise the host;
this script never picks one silently). Even then, step
execution requires the native RHI binding (real
VK_ERROR_DEVICE_LOST callback), which this preparation
branch does not contain: the script refuses named rather
than fabricating execution. What IS executable here, on
any host, is enumeration + admission + fault-surface
probe + the gated plan with per-step timeouts/criteria.

Exit 0 = probe completed (NOT ADMITTED is a finding).
Exit 3 = --require-admitted given but no device admitted.
Exit 1 = probe itself failed (loader missing etc.),
recorded named in the evidence JSON.
"""
import argparse
import ctypes as C
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))

DEVICE_TYPES = {0: "OTHER", 1: "INTEGRATED_GPU",
                2: "DISCRETE_GPU", 3: "VIRTUAL_GPU", 4: "CPU"}
SOFTWARE_NAME_TOKENS = ("llvmpipe", "swiftshader", "softpipe",
                        "lavapipe", "software")
FAULT_EXTENSIONS = ("VK_EXT_device_fault",)
DEBUG_INSTANCE_EXTENSIONS = ("VK_EXT_debug_utils",
                             "VK_EXT_debug_report")
ROBUSTNESS_EXTENSIONS = ("VK_EXT_robustness2",
                         "VK_KHR_robustness2",
                         "VK_EXT_image_robustness",
                         "VK_EXT_pipeline_robustness")
VK_SUCCESS = 0
VK_ERROR_DEVICE_LOST = -4


class _AppInfo(C.Structure):
    _fields_ = [("sType", C.c_uint32), ("pNext", C.c_void_p),
                ("pApp", C.c_char_p), ("appVer", C.c_uint32),
                ("pEng", C.c_char_p), ("engVer", C.c_uint32),
                ("apiVer", C.c_uint32)]


class _InstCI(C.Structure):
    _fields_ = [("sType", C.c_uint32), ("pNext", C.c_void_p),
                ("flags", C.c_uint32),
                ("pApp", C.POINTER(_AppInfo)),
                ("layerCount", C.c_uint32),
                ("ppLayers", C.POINTER(C.c_char_p)),
                ("extCount", C.c_uint32),
                ("ppExts", C.POINTER(C.c_char_p))]


class _Props(C.Structure):
    # VkPhysicalDeviceProperties head; limits/sparse tail is
    # opaque padding (only the head fields are read).
    _fields_ = [("apiVer", C.c_uint32),
                ("driverVer", C.c_uint32),
                ("vendorID", C.c_uint32),
                ("deviceID", C.c_uint32),
                ("deviceType", C.c_uint32),
                ("deviceName", C.c_char * 256),
                ("uuid", C.c_uint8 * 16),
                ("_tail", C.c_uint8 * 2048)]


class _ExtProps(C.Structure):
    _fields_ = [("name", C.c_char * 256),
                ("specVer", C.c_uint32)]


class _LayerProps(C.Structure):
    _fields_ = [("name", C.c_char * 256),
                ("specVer", C.c_uint32),
                ("implVer", C.c_uint32),
                ("desc", C.c_char * 256)]


def _ver(v):
    return "%d.%d.%d" % (v >> 22, (v >> 12) & 0x3FF, v & 0xFFF)


def load_loader():
    names = ("libvulkan.so.1", "libvulkan.so",
             "vulkan-1.dll", "libvulkan.dylib")
    errors = []
    for name in names:
        try:
            return C.CDLL(name), name, None
        except OSError as e:
            errors.append("%s: %s" % (name, e))
    return None, None, "; ".join(errors)


def enumerate_all(vk):
    out = {}
    ver = C.c_uint32(0)
    rc = vk.vkEnumerateInstanceVersion(C.byref(ver))
    out["instance_api_version"] = _ver(ver.value) if rc == 0 \
        else "NOT_COVERED (rc=%d)" % rc
    api = ver.value if rc == 0 else (1 << 22)
    app = _AppInfo(0, None, b"weftforge-c5-admission", 1,
                   b"weftforge", 1, api)
    ci = _InstCI(1, None, 0, C.pointer(app), 0, None, 0, None)
    inst = C.c_void_p(0)
    rc = vk.vkCreateInstance(C.byref(ci), None, C.byref(inst))
    if rc != VK_SUCCESS:
        out["instance_create"] = "FAILED rc=%d" % rc
        return out, None, []
    out["instance_create"] = "ok"
    try:
        # instance extensions (debug/fault-diagnosis surface)
        n = C.c_uint32(0)
        vk.vkEnumerateInstanceExtensionProperties(
            None, C.byref(n), None)
        exts = (_ExtProps * n.value)()
        vk.vkEnumerateInstanceExtensionProperties(
            None, C.byref(n), exts)
        inst_ext = sorted(e.name.decode(errors="replace")
                          for e in exts)
        out["instance_extension_count"] = len(inst_ext)
        out["debug_instance_extensions"] = {
            e: (e in inst_ext)
            for e in DEBUG_INSTANCE_EXTENSIONS}
        # layers (validation = fault observation surface)
        n = C.c_uint32(0)
        vk.vkEnumerateInstanceLayerProperties(C.byref(n), None)
        layers = (_LayerProps * n.value)() if n.value else []
        if n.value:
            vk.vkEnumerateInstanceLayerProperties(
                C.byref(n), layers)
        layer_names = sorted(
            l.name.decode(errors="replace") for l in layers)
        out["instance_layers"] = layer_names
        out["validation_layer_available"] = (
            "VK_LAYER_KHRONOS_validation" in layer_names)
        # physical devices
        n = C.c_uint32(0)
        rc = vk.vkEnumeratePhysicalDevices(
            inst, C.byref(n), None)
        handles = (C.c_void_p * n.value)() if n.value else []
        if n.value:
            vk.vkEnumeratePhysicalDevices(
                inst, C.byref(n), handles)
        devices = []
        for h in handles:
            p = _Props()
            vk.vkGetPhysicalDeviceProperties(h, C.byref(p))
            name = p.deviceName.decode(errors="replace")
            en = C.c_uint32(0)
            vk.vkEnumerateDeviceExtensionProperties(
                h, None, C.byref(en), None)
            dexts = (_ExtProps * en.value)()
            vk.vkEnumerateDeviceExtensionProperties(
                h, None, C.byref(en), dexts)
            dnames = sorted(e.name.decode(errors="replace")
                            for e in dexts)
            software = (
                p.deviceType == 4
                or any(t in name.lower()
                       for t in SOFTWARE_NAME_TOKENS))
            admitted = (not software
                        and p.deviceType in (1, 2, 3))
            devices.append({
                "device_name": name,
                "device_type": DEVICE_TYPES.get(
                    p.deviceType, str(p.deviceType)),
                "vendor_id": hex(p.vendorID),
                "device_id": hex(p.deviceID),
                "api_version": _ver(p.apiVer),
                "driver_version_raw": hex(p.driverVer),
                "software_device": software,
                "admission": ("ADMITTED" if admitted else
                              "NOT ADMITTED (software/CPU "
                              "device; never substitutes "
                              "for real hardware)"
                              if software else
                              "NOT ADMITTED (device type "
                              "not GPU-class)"),
                "device_extension_count": len(dnames),
                "fault_extensions": {
                    e: (e in dnames)
                    for e in FAULT_EXTENSIONS},
                "robustness_extensions": {
                    e: (e in dnames)
                    for e in ROBUSTNESS_EXTENSIONS},
                "_handle": h,
            })
        out["physical_device_count"] = len(devices)
        return out, inst, devices
    except Exception:
        vk.vkDestroyInstance(inst, None)
        raise


# Executable loss/recovery plan. Each step: id, action,
# timeout, pass criterion. Steps run ONLY on an admitted
# device under --execute-on-real-device with an owner-
# confirmed --trigger; otherwise reported NOT COVERED.
PLAN = [
    ("S1_baseline", "create logical device + graphics queue; "
     "submit 60 empty frames, fence-wait each; record frame "
     "times, resource counts, LUT-BR-1.0.0 identity, "
     "generation", 60, "60/60 fences signalled, no "
     "VK_ERROR_DEVICE_LOST"),
    ("S2_inflight_loss", "submit long-running work, fire "
     "owner-confirmed trigger mid-flight; every in-flight "
     "job reaches exactly one terminal state, failure named "
     "DEVICE_LOST", 120, "single terminal per job, named "
     "failure, no hang (watchdog)"),
    ("S3_fault_query", "if VK_EXT_device_fault present, "
     "vkGetDeviceFaultInfoEXT after loss; else record "
     "extension absent named", 30, "fault info captured or "
     "absence named; never fabricated"),
    ("S4_old_generation_invalid", "old-generation handles "
     "invalidated; stale reads named stale error; validation "
     "layer log zero errors", 60, "no double-free, no stale "
     "success"),
    ("S5_unrecovered_named", "render/update/submit before "
     "recover return named DEVICE_LOST; no crash, no silent "
     "frame, no auto-rebuild masking state loss", 60,
     "named errors only"),
    ("S6_repeat_idempotent", "repeat loss callbacks during "
     "lost state are idempotent", 60, "no secondary release/"
     "cascade"),
    ("S7_concurrent_callbacks", "loss callback racing "
     "complete/cancel/shutdown on native threads", 180,
     "no double-free, no generation pollution, no deadlock"),
    ("S8_recover_rebuild", "explicit recover: recreate "
     "device/resources into new generation, rebind LUT + "
     "verify identity; first frame vs CPU reference under "
     "C4.4 dual gate (abs<=1e-3 or ref>=0.01 & rel<=3%)",
     120, "new generation renders, dual gate passes"),
    ("S9_recover_failure_retry", "force rebuild failure "
     "(resource cap): named error, zero residue, retry "
     "succeeds, repeat S8", 120, "named + retryable"),
    ("S10_long_soak", "loss->recover loop >=20 cycles; "
     "resource counts return to baseline, no leak growth",
     1800, "counts at baseline, no sustained frame-time "
     "degradation"),
]

TRIGGERS = {
    "hang_shader_tdr": "GPU hang compute shader forcing "
        "driver TDR/reset; host may freeze seconds; owner "
        "confirmation required",
    "driver_reset_tool": "vendor/driver reset utility; "
        "availability probed, never assumed",
    "vm_gpu_hot_unplug": "VM GPU passthrough hot-unplug; "
        "only where passthrough exists",
    "none": "no trigger selected; plan not executable",
}


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--json-out", default=os.path.join(
        REPO, "docs", "reports", "backend07",
        "c5_real_device_admission.json"))
    ap.add_argument("--require-admitted", action="store_true",
                    help="exit 3 if no real device admitted")
    ap.add_argument("--execute-on-real-device",
                    action="store_true",
                    help="run plan steps; requires admitted "
                         "device + owner-confirmed trigger")
    ap.add_argument("--trigger", choices=sorted(TRIGGERS),
                    default="none")
    ap.add_argument("--owner-confirmed-trigger",
                    action="store_true")
    args = ap.parse_args(argv)
    t0 = time.time()
    vk, loader_name, loader_err = load_loader()
    result = {
        "authority": "GPT 2026-12-16 05:06 PASS WITH "
                     "CONDITIONS; BACKEND-07 P0; C5 software "
                     "sub-item CLOSED, overall OPEN, real "
                     "device NOT COVERED",
        "loader": loader_name,
        "trigger_catalogue": TRIGGERS,
        "trigger_selected": args.trigger,
        "plan": [{"id": s[0], "action": s[1],
                  "timeout_s": s[2], "pass_criterion": s[3],
                  "status": "NOT COVERED"}
                 for s in PLAN],
    }
    if vk is None:
        result["verdict"] = "NOT ADMITTED"
        result["probe_failure"] = ("Vulkan loader not "
                                   "loadable: " + loader_err)
        result["not_covered"] = ["all plan steps S1-S10",
                                 "real device enumeration"]
        _write(args.json_out, result)
        print("loader NOT COVERED:", loader_err)
        return 1
    enum, inst, devices = enumerate_all(vk)
    result.update(enum)
    admitted = [d for d in devices
                if d["admission"] == "ADMITTED"]
    for d in devices:
        d.pop("_handle", None)
    result["devices"] = devices
    result["admitted_device_count"] = len(admitted)
    result["verdict"] = ("ADMITTED" if admitted
                         else "NOT ADMITTED")
    result["fault_injection_surface"] = {
        "VK_EXT_device_fault_on_admitted": (
            [d["fault_extensions"] for d in admitted]
            or "NOT COVERED (no admitted device)"),
        "validation_layer": enum.get(
            "validation_layer_available"),
        "debug_instance_extensions": enum.get(
            "debug_instance_extensions"),
        "note": "VK_EXT_device_fault is diagnostic query "
                "(vkGetDeviceFaultInfoEXT), not an injector; "
                "loss triggers are host-level (TDR/driver "
                "reset/hot-unplug) and need owner "
                "confirmation; none is fired by default",
    }
    if args.execute_on_real_device:
        if not admitted:
            result["execution"] = (
                "REFUSED: no admitted real device; software "
                "device never substitutes; steps remain "
                "NOT COVERED")
        elif args.trigger == "none" or \
                not args.owner_confirmed_trigger:
            result["execution"] = (
                "REFUSED: trigger not owner-confirmed; "
                "steps remain NOT COVERED")
        else:
            result["execution"] = (
                "NOT COVERED in this build: gated path "
                "requires the native RHI binding (device-"
                "lost callback from real VK_ERROR_DEVICE_"
                "LOST) which this preparation branch does "
                "not contain; admission + plan only, no "
                "fabricated execution")
    else:
        result["execution"] = ("not requested; admission + "
                               "plan only")
    result["not_covered"] = [
        "real GPU/driver device loss and recovery (S1-S10)",
        "native RHI device-lost callback",
        "GPU equivalence of post-recovery render",
        "whole-contract freeze / VERIFIED / merge to main "
        "(waits for B50)"]
    result["elapsed_s"] = round(time.time() - t0, 3)
    if inst:
        vk.vkDestroyInstance(inst, None)
    _write(args.json_out, result)
    print("loader", loader_name, "instance api",
          enum.get("instance_api_version"),
          "devices", len(devices), "admitted", len(admitted),
          "verdict", result["verdict"])
    for d in devices:
        print(" ", d["device_name"], d["device_type"],
              d["admission"])
    print("evidence ->", args.json_out)
    if args.require_admitted and not admitted:
        return 3
    return 0


def _write(path, result):
    os.makedirs(os.path.dirname(os.path.abspath(path)),
                exist_ok=True)
    with open(path, "w") as f:
        json.dump(result, f, indent=1)
        f.write("\n")


if __name__ == "__main__":
    sys.exit(main())
