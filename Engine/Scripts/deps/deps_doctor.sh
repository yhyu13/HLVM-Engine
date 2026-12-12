#!/usr/bin/env bash
# Dependency state doctor for HLVM-Engine.
#
#   Engine/Scripts/deps/deps_doctor.sh            # verify current state vs deps.lock.json
#   Engine/Scripts/deps/deps_doctor.sh --update   # re-capture the lock after an intentional change
#
# Exit 0 = matches the recorded known-good state. Exit 1 = drift detected.
# Read-only in the default mode; never touches Build/, the cache, or submodules.
set -euo pipefail
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd "$SCRIPT_DIR/../../.." && pwd)
cd "$ROOT"
LOCK="$SCRIPT_DIR/deps.lock.json"

if python3 - "$LOCK" "$@" <<'PY'
import json, os, re, subprocess, sys, hashlib, datetime

lock_path = sys.argv[1]
args = set(sys.argv[2:])

def git(*a):
    return subprocess.check_output(["git", *a], text=True).strip()

def safe_sha(path):
    try:
        h = hashlib.sha256()
        with open(path, "rb") as f:
            for b in iter(lambda: f.read(65536), b""):
                h.update(b)
        return h.hexdigest()
    except OSError:
        return None

def compiler_version(path):
    if not path:
        return None
    try:
        out = subprocess.check_output([path, "--version"], text=True, stderr=subprocess.DEVNULL)
        return out.splitlines()[0].strip()
    except Exception:
        return None

def snapshot(record_cache_size=False):
    subs = {}
    for p in [
        "Engine/Source/Dependency/vcpkg",
        "Engine/Scripts/pycmake",
        "Engine/Scripts/pyarg",
        "Engine/Source/Plugin/mcp-framework",
    ]:
        try:
            subs[p] = git("-C", p, "rev-parse", "HEAD")
        except Exception:
            subs[p] = None
    vcpkg = subs.get("Engine/Source/Dependency/vcpkg")
    vcpkg_date = None
    if vcpkg:
        try:
            vcpkg_date = git("-C", "Engine/Source/Dependency/vcpkg", "log", "-1", "--format=%ci")
        except Exception:
            vcpkg_date = None
    pyc = subs.get("Engine/Scripts/pycmake")
    pyc_branch = None
    if pyc:
        try:
            pyc_branch = git("-C", "Engine/Scripts/pycmake", "branch", "--show-current")
        except Exception:
            pyc_branch = None
    nvrhi_tag = None
    try:
        txt = open("Engine/Source/Runtime/Runtime_cmake.py").read()
        m = re.search(r"git_tag='([0-9a-f]{7,40})'", txt)
        nvrhi_tag = m.group(1) if m else None
    except OSError:
        pass
    comp = "Binary/GNULinux-x64/Clang-17/clang++-17"
    if not os.path.exists(comp):
        comp = None
    cache = os.path.expanduser("~/.cache/vcpkg/archives")
    cache_info = None
    if os.path.isdir(cache):
        try:
            entries = sum(1 for _ in os.scandir(cache))
        except OSError:
            entries = 0
        size_gb = None
        if record_cache_size:
            total = 0
            for dp, _, fs in os.walk(cache):
                for f in fs:
                    try:
                        total += os.path.getsize(os.path.join(dp, f))
                    except OSError:
                        pass
            size_gb = round(total / 1e9, 2)
        cache_info = {"path": cache, "entries": entries, "size_gb": size_gb}
    return {
        "captured": datetime.date.today().isoformat(),
        "submodules": subs,
        "vcpkg": {"commit": vcpkg, "commit_date": vcpkg_date, "branch": "hlvm_0709_2025"},
        "pycmake": {"commit": pyc, "branch": pyc_branch},
        "nvrhi": {"repo": "https://github.com/yhyu13/NVRHI.git", "git_tag": nvrhi_tag},
        "triplet": {
            "path": "Engine/Source/Dependency/vcpkg/triplets/x64-linux.cmake",
            "sha256": safe_sha("Engine/Source/Dependency/vcpkg/triplets/x64-linux.cmake"),
        },
        "generator_inputs": {
            "Engine/Source/Runtime/Runtime_cmake.py": safe_sha("Engine/Source/Runtime/Runtime_cmake.py"),
            "Engine/Source/Common/Common_cmake.py": safe_sha("Engine/Source/Common/Common_cmake.py"),
            "Engine/Scripts/pycmake/PyCMake/cmakecpp.py": safe_sha("Engine/Scripts/pycmake/PyCMake/cmakecpp.py"),
        },
        "compiler": {"path": comp, "version": compiler_version(comp)},
        "conda_env": "hlvm",
        "binary_cache": cache_info,
    }

if "--update" in args:
    snap = snapshot(record_cache_size=True)
    with open(lock_path, "w") as f:
        json.dump(snap, f, indent=2)
        f.write("\n")
    print("[deps] wrote", os.path.relpath(lock_path))
    sys.exit(0)

lock = json.load(open(lock_path))
cur = snapshot(record_cache_size=False)
fails, warns = [], []

def cmp(label, a, b):
    if a != b:
        fails.append(f"{label}: lock={a!r} current={b!r}")

cmp("vcpkg commit", lock.get("vcpkg", {}).get("commit"), cur["vcpkg"]["commit"])
cmp("pycmake commit", lock.get("pycmake", {}).get("commit"), cur["pycmake"]["commit"])
cmp("nvrhí tag", lock.get("nvrhi", {}).get("git_tag"), cur["nvrhi"]["git_tag"])
cmp("triplet sha256", lock.get("triplet", {}).get("sha256"), cur["triplet"]["sha256"])
for f, h in (lock.get("generator_inputs") or {}).items():
    cmp(f"generator {f}", h, cur["generator_inputs"].get(f))
for p, sha in (lock.get("submodules") or {}).items():
    if sha:
        cmp(f"submodule {p}", sha, cur["submodules"].get(p))

lv = (lock.get("compiler") or {}).get("version") or ""
cv = (cur.get("compiler") or {}).get("version") or ""
if lv and cv and lv.split("(")[0].strip() != cv.split("(")[0].strip():
    fails.append(f"compiler version: lock={lv!r} current={cv!r}")
elif not cv:
    warns.append("bundled compiler not found at Binary/GNULinux-x64/Clang-17/")

cc = cur.get("binary_cache")
if cc is None:
    warns.append("vcpkg binary cache missing (~/.cache/vcpkg/archives) — first build will be slow")
elif (cc.get("entries") or 0) < 1:
    warns.append("vcpkg binary cache is empty — first build will be slow")

for p, v in cur["submodules"].items():
    if v is None:
        warns.append(f"submodule not initialized: {p}")

if fails:
    print("[deps] DRIFT DETECTED — do not upgrade inside a feature slice")
    for f in fails:
        print("  FAIL", f)
    for w in warns:
        print("  WARN", w)
    sys.exit(1)

print("[deps] OK — dependency state matches deps.lock.json")
for w in warns:
    print("  WARN", w)
PY
then
    :
else
    exit 1
fi

# Resolved-version lock (the installed package set), if captured.
if [ "${1:-}" != "--update" ]; then
    python3 "$SCRIPT_DIR/deps_resolved.py" --check || exit 1
fi
