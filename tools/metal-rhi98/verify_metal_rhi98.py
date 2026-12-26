#!/usr/bin/env python3
"""Static verifier for the X4 native Metal RHI first step.

Runs on any OS (the preparation VM is Linux, no Mac/Metal):
  1. the data-model header exists, includes no Metal/Cocoa/
     Vulkan header, and keeps the caliber fields false
     (kMetalDeviceCreatedOnMac / kRealMacRunVerified /
     kRealGpuVerified) with NOT_VERIFIED wording;
  2. the .mm skeleton guards every Objective-C/Metal use
     behind #if defined(__APPLE__), defines the named
     MetalRhiNativeUnavailableNonApple refusal on the
     non-Apple branch, and in the APPLE branch creates a
     device/queue/uncommitted command buffer only -- no
     commit, no presentDrawable, no encoder creation;
  3. the single-TU test exists, includes the .mm only on
     non-Apple, and asserts the named unavailable refusal;
  4. no file claims a Mac run, a presented drawable or a
     verified real GPU.

This is static evidence only. Compiling the APPLE branch
and running it on a real Mac stays NOT_VERIFIED until a
real Mac build executes it; real GPU stays NOT_VERIFIED.
"""

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
HEADER = REPO / "include/weftforge/render/metal_rhi98.h"
SKELETON = REPO / "src/render/metal_rhi98.mm"
TEST = REPO / "tests/test_metal_rhi98.cpp"

failures = []
checks = 0


def check(ok, label):
    global checks
    checks += 1
    print("%s %s" % ("ok  " if ok else "FAIL", label))
    if not ok:
        failures.append(label)


def main():
    for path, label in [
            (HEADER, "metal_rhi98.h exists"),
            (SKELETON, "metal_rhi98.mm exists"),
            (TEST, "test_metal_rhi98.cpp exists")]:
        check(path.is_file(), label)
    if failures:
        print("metal_rhi98 static: %d/%d" %
              (checks - len(failures), checks))
        return 1

    header = HEADER.read_text()
    skeleton = SKELETON.read_text()
    test = TEST.read_text()

    # 1. Pure data-model header.
    for bad in ("#import", "<Metal/", "<Cocoa/", "<vulkan/"):
        check(bad not in header,
              "header includes no %s" % bad)
    for field in ("kMetalDeviceCreatedOnMac = false",
                  "kRealMacRunVerified = false",
                  "kRealGpuVerified = false"):
        check(field in header, "header caliber: %s" % field)
    check("NOT_VERIFIED" in header,
          "header carries NOT_VERIFIED wording")
    for token in ("select_device", "plan_queues",
                  "CommandBufferModel",
                  "QueueSubmissionModel",
                  "ResourceRegistry",
                  "probe_native_metal_device_queue"):
        check(token in header, "header declares %s" % token)

    # 2. APPLE-guarded skeleton.
    check("#if defined(__APPLE__)" in skeleton,
          "skeleton guards on __APPLE__")
    check("#import <Metal/Metal.h>" in skeleton,
          "skeleton imports Metal (APPLE branch)")
    check(skeleton.index("#import <Metal/Metal.h>") <
          skeleton.index("#else"),
          "Metal import sits before the non-Apple branch")
    check("MetalRhiNativeUnavailableNonApple" in skeleton,
          "non-Apple branch refuses by name")
    for token in ("MTLCreateSystemDefaultDevice",
                  "newCommandQueueWithDescriptor",
                  "maxCommandBufferCount",
                  "[queue commandBuffer]"):
        check(token in skeleton,
              "APPLE branch uses %s" % token)
    # The skeleton must not submit or present anything.
    for bad in ("commit]", "presentDrawable:",
                "[command_buffer presentDrawable",
                "renderCommandEncoder",
                "computeCommandEncoder",
                "blitCommandEncoder", "nextDrawable"):
        check(bad not in skeleton,
              "skeleton never calls %s" % bad)
    check("command_buffer_committed = false" in skeleton,
          "skeleton reports committed=false explicitly")
    check("NOT_VERIFIED" in skeleton,
          "skeleton carries NOT_VERIFIED wording")

    # 3. Single-TU test wiring.
    check('#include "../src/render/metal_rhi98.mm"' in test,
          "test includes the .mm (non-Apple single TU)")
    check("#if !defined(__APPLE__)" in test,
          "test .mm include is non-Apple only")
    check("NativeUnavailableNonApple" in test,
          "test asserts the named unavailable refusal")

    # 4. No overclaim anywhere.
    for label, text in (("header", header),
                        ("skeleton", skeleton),
                        ("test", test)):
        for bad in ("Mac run verified", "real GPU verified",
                    "presented on a Mac",
                    "kRealGpuVerified = true",
                    "kRealMacRunVerified = true"):
            check(bad not in text,
                  "%s does not claim: %s" % (label, bad))

    print("metal_rhi98 static: %d/%d" %
          (checks - len(failures), checks))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
