#!/usr/bin/env python3
"""Generate the engine capability manifest (spec FR-009).

The manifest is a static, deterministic inventory of what an agent can drive:

  * ``operations.cvars``  — console variables declared with ``AUTO_CVAR_*``
  * ``operations.passes`` — render passes declared under Runtime/Public/Renderer
  * ``operations.tests``  — RECORD names declared under Common/Test and Runtime/Test

It is produced by scanning source text, so it needs no GPU, no built binary and
no network. Every ``source`` path is repository-relative; regeneration must not
depend on the machine, the clock, or the working directory.

Usage:
    python3 Scripts/ai_tools/gen_capabilities.py
    python3 Scripts/ai_tools/gen_capabilities.py --out /tmp/capabilities.json
    python3 Scripts/ai_tools/gen_capabilities.py --root <repo-root>
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

SCHEMA_VERSION = 1
GENERATOR = "Scripts/ai_tools/gen_capabilities.py"

# Default values are matched conservatively; a comma inside a quoted string
# default would need a smarter parser, which no current CVar uses.
CVAR_RE = re.compile(
    r"AUTO_CVAR_(?P<ref>REF_)?(?P<type>BOOL|INT|FLOAT|STRING)"
    r"\s*\(\s*(?P<name>[A-Za-z_][A-Za-z0-9_]*)\s*,\s*(?P<default>[^,]+?)\s*,"
    r'\s*"(?P<help>(?:[^"\\]|\\.)*)"'
)

TEST_RE = re.compile(r"\bRECORD(?:_BOOL|_INT)?\s*\(\s*(?P<name>[A-Za-z_][A-Za-z0-9_]*)")

PASS_RE = re.compile(
    r"^\s*class\s+(?:[A-Za-z0-9_]+_API\s+)?(?P<name>[FI][A-Za-z0-9_]*Pass)\b",
    re.MULTILINE,
)

EXCLUDED_DIR_PARTS = {"ThirdParty", "thirdparty", "vcpkg"}

CVAR_SCAN_DIRS = (
    "Engine/Source/Common/Public",
    "Engine/Source/Common/Private",
    "Engine/Source/Runtime/Public",
    "Engine/Source/Runtime/Private",
)
PASS_SCAN_DIRS = ("Engine/Source/Runtime/Public",)
TEST_SCAN_ROOTS = (
    ("Common", "Engine/Source/Common/Test"),
    ("Runtime", "Engine/Source/Runtime/Test"),
)


def is_scannable(path: Path) -> bool:
    return not any(part in EXCLUDED_DIR_PARTS for part in path.parts)


def iter_source_files(root: Path, relative_dir: str):
    base = root / relative_dir
    if not base.is_dir():
        return
    for suffix in ("*.h", "*.hpp", "*.cpp"):
        for path in sorted(base.rglob(suffix)):
            if is_scannable(path):
                yield path


def relative_source(root: Path, path: Path) -> str:
    return path.relative_to(root).as_posix()


def collect_cvars(root: Path) -> list[dict]:
    entries: dict[tuple[str, str], dict] = {}
    for relative_dir in CVAR_SCAN_DIRS:
        for path in iter_source_files(root, relative_dir):
            text = path.read_text(encoding="utf-8", errors="replace")
            for match in CVAR_RE.finditer(text):
                entry = {
                    "name": match.group("name"),
                    "type": match.group("type").lower(),
                    "default": match.group("default").strip(),
                    "help": match.group("help"),
                    "reference": bool(match.group("ref")),
                    "source": relative_source(root, path),
                }
                entries.setdefault((entry["name"], entry["source"]), entry)
    return sorted(entries.values(), key=lambda item: (item["name"], item["source"]))


def collect_passes(root: Path) -> list[dict]:
    entries: dict[tuple[str, str], dict] = {}
    for relative_dir in PASS_SCAN_DIRS:
        for path in iter_source_files(root, relative_dir):
            text = path.read_text(encoding="utf-8", errors="replace")
            for match in PASS_RE.finditer(text):
                # Skip forward declarations such as `class FBloomPass;` but keep
                # definitions whose opening brace sits on the next line.
                following = text[match.end() : match.end() + 200].lstrip()
                if following.startswith(";") or not (following.startswith("{") or following.startswith(":")):
                    continue
                entry = {
                    "name": match.group("name"),
                    "source": relative_source(root, path),
                }
                entries.setdefault((entry["name"], entry["source"]), entry)
    return sorted(entries.values(), key=lambda item: (item["name"], item["source"]))


def collect_tests(root: Path) -> list[dict]:
    entries: dict[tuple[str, str], dict] = {}
    for module, relative_dir in TEST_SCAN_ROOTS:
        base = root / relative_dir
        if not base.is_dir():
            continue
        for path in sorted(base.glob("*.cpp")):
            text = path.read_text(encoding="utf-8", errors="replace")
            for match in TEST_RE.finditer(text):
                entry = {
                    "name": match.group("name"),
                    "module": module,
                    "source": relative_source(root, path),
                }
                entries.setdefault((entry["name"], entry["source"]), entry)
    return sorted(entries.values(), key=lambda item: (item["name"], item["source"]))


def build_manifest(root: Path) -> dict:
    cvars = collect_cvars(root)
    passes = collect_passes(root)
    tests = collect_tests(root)
    return {
        "schema_version": SCHEMA_VERSION,
        "generator": GENERATOR,
        "operations": {
            "cvars": cvars,
            "passes": passes,
            "tests": tests,
        },
        "counts": {
            "cvars": len(cvars),
            "passes": len(passes),
            "tests": len(tests),
        },
    }


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate capabilities.json (schema version 1)")
    parser.add_argument(
        "--root",
        default=str(Path(__file__).resolve().parents[2]),
        help="repository root (default: derived from this script's location)",
    )
    parser.add_argument(
        "--out",
        default=None,
        help="output path (default: <root>/Scripts/ai_tools/capabilities.json)",
    )
    args = parser.parse_args()

    root = Path(args.root).resolve()
    if not (root / "Engine" / "Source").is_dir():
        print(f"error: {root} is not an HLVM-Engine root", file=sys.stderr)
        return 2

    output_path = (
        Path(args.out) if args.out else root / "Scripts" / "ai_tools" / "capabilities.json"
    )

    manifest = build_manifest(root)
    if not manifest["operations"]["cvars"] or not manifest["operations"]["tests"]:
        print("error: capability scan produced an empty cvars or tests group", file=sys.stderr)
        return 3

    output_path.parent.mkdir(parents=True, exist_ok=True)
    payload = json.dumps(manifest, indent=2, ensure_ascii=True) + "\n"
    output_path.write_text(payload, encoding="utf-8")

    counts = manifest["counts"]
    print(
        f"capabilities: schema={SCHEMA_VERSION} cvars={counts['cvars']} "
        f"passes={counts['passes']} tests={counts['tests']} -> {output_path}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
