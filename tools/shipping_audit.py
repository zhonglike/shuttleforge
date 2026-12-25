#!/usr/bin/env python3
"""WEFTFORGE Shipping audit (WF-M4-008).

Verifies a Shipping package directory:
  1. Allowlist: only the game binary, LICENSE, manifest.json, and
     asset files with game-asset extensions may ship.
  2. Sensitive-string scan over extracted printable strings:
     development prompts, internal task/verdict markers, credentials,
     build-machine paths and editor identifiers must not appear.
  3. Module audit: the game binary must define no editor symbols.
  4. Manifest: manifest.json SHA-256 entries must match the files,
     and every shipped file must be listed.

Exit code 0 = clean. `--selftest` builds synthetic packages and
checks that clean packages pass and planted violations fail.
"""

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

ALLOWED_ROOT_FILES = {"weftforge_game", "LICENSE", "manifest.json"}
ALLOWED_ASSET_EXTENSIONS = {".glb", ".gltf", ".png", ".jpg", ".jpeg", ".json", ".bin",
                            ".ogg", ".wav", ".ttf", ".txt"}

SENSITIVE_PATTERNS = [
    rb"WF-M[0-9]-",                       # internal task ids
    rb"(?<![A-Za-z])GPT(?![A-Za-z])",     # review-channel markers
    rb"chatgpt",
    rb"TASK_QUEUE",
    rb"M[0-9]_VERDICT",
    rb"project_state",
    rb"STATE\.md",
    rb"DEVELOPMENT REPORT",
    rb"docs/reports",
    rb"/home/[a-z]",                      # build-machine paths
    rb"ghp_[A-Za-z0-9]",                  # GitHub tokens
    rb"AKIA[0-9A-Z]{16}",                 # AWS access keys
    rb"password\s*=",
    rb"BEGIN (RSA |EC |OPENSSH )?PRIVATE KEY",
    rb"ImGui",                            # editor UI library
    rb"weftforge_editor",
    rb"Dear ImGui",
]


def sha256_hex(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for chunk in iter(lambda: handle.read(65536), b""):
            digest.update(chunk)
    return digest.hexdigest()


def list_package_files(package_dir):
    files = []
    for root, _dirs, names in os.walk(package_dir):
        for name in names:
            full = os.path.join(root, name)
            files.append(os.path.relpath(full, package_dir))
    return sorted(files)


def generate_manifest(package_dir):
    manifest = {"format": "weftforge-package-manifest", "version": 1, "files": {}}
    for relpath in list_package_files(package_dir):
        if relpath == "manifest.json":
            continue
        manifest["files"][relpath] = sha256_hex(os.path.join(package_dir, relpath))
    with open(os.path.join(package_dir, "manifest.json"), "w") as handle:
        json.dump(manifest, handle, indent=2, sort_keys=True)
    return manifest


def extract_strings(data):
    return b"\n".join(re.findall(rb"[\x20-\x7e]{4,}", data))


def audit_package(package_dir):
    problems = []
    files = list_package_files(package_dir)

    for relpath in files:
        parts = relpath.split(os.sep)
        if len(parts) == 1 and relpath in ALLOWED_ROOT_FILES:
            pass
        elif parts[0] == "assets" and os.path.splitext(relpath)[1].lower() in ALLOWED_ASSET_EXTENSIONS:
            pass
        else:
            problems.append(f"allowlist: unexpected file {relpath}")

    for relpath in files:
        full = os.path.join(package_dir, relpath)
        with open(full, "rb") as handle:
            data = handle.read()
        strings = extract_strings(data)
        for pattern in SENSITIVE_PATTERNS:
            if re.search(pattern, strings):
                problems.append(f"sensitive string {pattern!r} in {relpath}")

    game_binary = os.path.join(package_dir, "weftforge_game")
    if os.path.exists(game_binary):
        symbol_lines = None
        nm_missing = False
        try:
            result = subprocess.run(
                ["nm", "-C", "--defined-only", game_binary],
                capture_output=True, text=True)
            if result.returncode == 0:
                symbol_lines = result.stdout.splitlines()
            else:
                problems.append("module audit: nm failed on game binary")
        except FileNotFoundError:
            nm_missing = True
        if symbol_lines is not None:
            for line in symbol_lines:
                if "wf::editor" in line or "ImGui" in line:
                    problems.append(f"editor symbol in game binary: {line.strip()}")
        elif nm_missing:
            # Windows: MSVC executables carry no COFF symbol table for nm;
            # scan the binary for MSVC-mangled editor/ImGui names instead
            # (RTTI and type names embed them when editor code is linked).
            with open(game_binary, "rb") as handle:
                blob = handle.read()
            for needle in (b"@editor@wf@@", b"@ImGui@@", b"ImGuiContext"):
                if needle in blob:
                    problems.append(
                        f"editor symbol in game binary: {needle.decode()}")
    else:
        problems.append("allowlist: weftforge_game missing")

    manifest_path = os.path.join(package_dir, "manifest.json")
    if not os.path.exists(manifest_path):
        problems.append("manifest: manifest.json missing")
    else:
        try:
            with open(manifest_path) as handle:
                manifest = json.load(handle)
            listed = manifest.get("files", {})
            for relpath, expected in listed.items():
                full = os.path.join(package_dir, relpath)
                if not os.path.exists(full):
                    problems.append(f"manifest: listed file missing {relpath}")
                elif sha256_hex(full) != expected:
                    problems.append(f"manifest: SHA-256 mismatch {relpath}")
            for relpath in files:
                if relpath != "manifest.json" and relpath not in listed:
                    problems.append(f"manifest: file not listed {relpath}")
        except json.JSONDecodeError as error:
            problems.append(f"manifest: invalid JSON ({error})")
    return problems


def make_package(directory, game_binary, extra_files=None, tamper_manifest=False):
    os.makedirs(directory, exist_ok=True)
    shutil.copy(game_binary, os.path.join(directory, "weftforge_game"))
    with open(os.path.join(directory, "LICENSE"), "w") as handle:
        handle.write("Apache License 2.0 (test copy)\n")
    if extra_files:
        for relpath, content in extra_files.items():
            full = os.path.join(directory, relpath)
            os.makedirs(os.path.dirname(full), exist_ok=True)
            with open(full, "wb") as handle:
                handle.write(content)
    generate_manifest(directory)
    if tamper_manifest:
        with open(os.path.join(directory, "manifest.json")) as handle:
            manifest = json.load(handle)
        manifest["files"]["weftforge_game"] = "0" * 64
        with open(os.path.join(directory, "manifest.json"), "w") as handle:
            json.dump(manifest, handle)


def run_selftest(game_binary):
    failures = []
    with tempfile.TemporaryDirectory() as tmp:
        clean = os.path.join(tmp, "clean")
        make_package(clean, game_binary)
        problems = audit_package(clean)
        if problems:
            failures.append(f"clean package should pass, got: {problems}")

        planted = os.path.join(tmp, "planted")
        make_package(planted, game_binary,
                     extra_files={"assets/notes.txt": b"internal WF-M4-008 prompt text"})
        if not audit_package(planted):
            failures.append("planted sensitive string should fail")

        extra = os.path.join(tmp, "extra")
        make_package(extra, game_binary, extra_files={"evil.sh": b"#!/bin/sh\necho hi\n"})
        if not audit_package(extra):
            failures.append("non-allowlisted file should fail")

        tampered = os.path.join(tmp, "tampered")
        make_package(tampered, game_binary, tamper_manifest=True)
        if not audit_package(tampered):
            failures.append("tampered manifest should fail")

    if failures:
        for failure in failures:
            print(f"SHIPPING_AUDIT_SELFTEST_FAIL {failure}")
        return 1
    print("SHIPPING_AUDIT_SELFTEST_OK")
    return 0


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--package")
    parser.add_argument("--selftest", action="store_true")
    parser.add_argument("--game-binary")
    args = parser.parse_args()
    if args.selftest:
        if not args.game_binary:
            print("--selftest requires --game-binary")
            return 2
        return run_selftest(args.game_binary)
    if not args.package:
        print("--package is required")
        return 2
    problems = audit_package(args.package)
    if problems:
        for problem in problems:
            print(f"SHIPPING_AUDIT_FAIL {problem}")
        return 1
    print("SHIPPING_AUDIT_OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
