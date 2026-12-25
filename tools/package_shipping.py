#!/usr/bin/env python3
"""Assembles the WEFTFORGE Shipping package and audits it.

The package contains only the game binary (runtime libraries are
statically linked), the LICENSE, and a SHA-256 manifest. Packaging
fails when the shipping audit finds a problem.
"""

import argparse
import os
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import shipping_audit


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--binary", required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--license", required=True)
    args = parser.parse_args()

    if os.path.exists(args.out):
        shutil.rmtree(args.out)
    os.makedirs(args.out)
    game_path = os.path.join(args.out, "weftforge_game")
    shutil.copy(args.binary, game_path)
    os.chmod(game_path, 0o755)
    shutil.copy(args.license, os.path.join(args.out, "LICENSE"))

    manifest = shipping_audit.generate_manifest(args.out)
    problems = shipping_audit.audit_package(args.out)
    if problems:
        for problem in problems:
            print(f"SHIPPING_AUDIT_FAIL {problem}")
        return 1
    for relpath, digest in sorted(manifest["files"].items()):
        print(f"package_file {relpath} sha256={digest}")
    print(f"PACKAGE_OK dir={args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
