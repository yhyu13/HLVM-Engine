#!/usr/bin/env python3
"""Resolved-version lock for HLVM-Engine dependencies.

`deps.lock.json` pins the *inputs* (submodule commits, triplet, generator files).
This script pins the *resolved output*: the exact package versions vcpkg actually
installed, parsed from a manifest-mode `vcpkg_installed/vcpkg/status` file.

  deps_resolved.py --update   # capture the current resolved versions
  deps_resolved.py --check    # compare current install against deps.resolved.json (exit 1 on drift)

Read-only in --check mode. No dependency is changed.
"""
import argparse
import datetime
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
os.chdir(ROOT)
LOCK = "Engine/Scripts/deps/deps.resolved.json"
STATUS_CANDIDATES = [
    "Engine/Source/Common/Build/Debug/vcpkg_installed/vcpkg/status",
    "Engine/Source/Runtime/Build/Debug/vcpkg_installed/vcpkg/status",
    "Engine/Source/Common/Build/RelWithDebInfo/vcpkg_installed/vcpkg/status",
    "Engine/Source/Runtime/Build/RelWithDebInfo/vcpkg_installed/vcpkg/status",
    "Engine/Source/Common/Build/Release/vcpkg_installed/vcpkg/status",
    "Engine/Source/Runtime/Build/Release/vcpkg_installed/vcpkg/status",
]


def find_status():
    for p in STATUS_CANDIDATES:
        if os.path.isfile(p):
            return p
    return None


def parse_status(path):
    pkgs = {}
    cur = None
    with open(path, "r", errors="replace") as f:
        for line in f:
            line = line.rstrip("\n")
            if line.startswith("Package: "):
                cur = line.split(": ", 1)[1].strip()
            elif line.startswith("Version: ") and cur:
                ver = line.split(": ", 1)[1].strip()
                port = None
                pkgs[cur] = ver
            elif line.startswith("Port-Version: ") and cur and cur in pkgs:
                port = line.split(": ", 1)[1].strip()
                if port not in (None, "", "0"):
                    pkgs[cur] = f"{pkgs[cur]}#{port}"
    return pkgs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--update", action="store_true")
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()

    status = find_status()
    if not status:
        print("[deps-resolved] no vcpkg status file found (build Common or Runtime first)")
        return 2
    current = parse_status(status)

    if args.update:
        data = {
            "captured": datetime.date.today().isoformat(),
            "source": status,
            "packages": dict(sorted(current.items())),
        }
        with open(LOCK, "w") as f:
            json.dump(data, f, indent=2)
            f.write("\n")
        print(f"[deps-resolved] wrote {LOCK} ({len(current)} packages from {status})")
        return 0

    if not os.path.isfile(LOCK):
        print(f"[deps-resolved] no {LOCK}; run --update")
        return 2
    lock = json.load(open(LOCK))["packages"]

    missing = [k for k in lock if k not in current]
    changed = [(k, lock[k], current[k]) for k in lock if k in current and current[k] != lock[k]]
    added = [k for k in current if k not in lock]

    if missing or changed:
        print("[deps-resolved] DRIFT")
        for k in missing:
            print(f"  MISSING {k} (locked {lock[k]})")
        for k, a, b in changed:
            print(f"  CHANGED {k}: lock={a} current={b}")
        if added:
            print(f"  (plus {len(added)} newly installed package(s))")
        return 1

    print(f"[deps-resolved] OK — {len(lock)} resolved package versions match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
