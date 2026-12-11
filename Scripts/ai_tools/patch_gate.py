#!/usr/bin/env python3
"""AI-MISS-4: prompt-to-patch sandbox gate.

Applies a patch to a disposable clone of a repository, runs a verification
command, classifies the failure (compile / render / logic / timing), and rolls
the clone back to its base commit on failure. The source repository is never
written to, never checked out, and never pushed to.

Usage:
  patch_gate.py --repo <path> --patch <file> --verify <command> [--base <ref>]
                [--timeout <seconds>] [--json-out <file>] [--keep]

Exit codes:
  0  gate passed
  1  gate failed (verification failed, patch did not apply, or setup failed)
  2  invalid arguments / not a git repository

The JSON result schema is ``hlvm.patch-gate/1``. Absolute machine paths are
redacted so the result can be attached to a repro capsule or an issue.
"""

import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from auto_rollback import AutoRollbackHook  # noqa: E402

SCHEMA = "hlvm.patch-gate/1"

COMPILE_MARKERS = (
    "error:",
    "fatal error:",
    "errors generated",
    "error generated",
    "undefined reference",
    "syntaxerror",
    "syntax error",
    "compilation failed",
    "compile error",
    "linker command failed",
    "ld returned",
    "cannot find -l",
    "expected ';'",
    "expected token",
)

RENDER_MARKERS = (
    "vulkan",
    "device lost",
    "devicelost",
    "swapchain",
    "swap chain",
    "shader compilation",
    "pipeline creation",
    "out of device memory",
    "gpu crash",
    "render pass failed",
)

TIMING_MARKERS = (
    "timed out",
    "timeout",
    "deadline exceeded",
    "took too long",
)

LOGIC_MARKERS = (
    "expect failed",
    "assertion failed",
    "assert failed",
    "tests failed",
    "test failed",
    "checksum mismatch",
    "verification failed",
    "repro divergence",
)


def _git(repo, *args):
    return subprocess.run(["git", "-C", repo, *args], capture_output=True, text=True)


def _redact(text, replacements):
    if not text:
        return ""
    for needle, label in replacements:
        if needle:
            text = text.replace(needle, label)
    return text


def classify_failure(exit_code, output, timed_out):
    """Map a verification outcome onto the failure taxonomy."""
    lowered = (output or "").lower()
    if timed_out:
        return "timing"
    if any(marker in lowered for marker in COMPILE_MARKERS):
        return "compile"
    if any(marker in lowered for marker in RENDER_MARKERS):
        return "render"
    if any(marker in lowered for marker in TIMING_MARKERS):
        return "timing"
    if any(marker in lowered for marker in LOGIC_MARKERS):
        return "logic"
    if exit_code != 0:
        return "logic"
    return "none"


def _decode(value):
    if value is None:
        return ""
    if isinstance(value, bytes):
        return value.decode("utf-8", errors="replace")
    return value


def _tail(text, limit=4000):
    text = text or ""
    if len(text) <= limit:
        return text
    return text[-limit:]


def _result_template():
    return {
        "schema": SCHEMA,
        "passed": False,
        "failure_class": "environment",
        "applied": False,
        "rolled_back": False,
        "rollback": {"invoked": False, "clean_after": False},
        "source_unchanged": False,
        "exit_code": None,
        "timed_out": False,
        "duration_seconds": 0.0,
        "log_tail": "",
    }


def run_gate(repo, patch, verify, base="HEAD", timeout=300.0, keep=False):
    result = _result_template()

    repo = os.path.abspath(repo)
    patch = os.path.abspath(patch)

    if _git(repo, "rev-parse", "--show-toplevel").returncode != 0:
        result["error"] = "not a git repository"
        return result

    base_proc = _git(repo, "rev-parse", base)
    if base_proc.returncode != 0:
        result["error"] = "cannot resolve base ref: " + base
        return result
    base_commit = base_proc.stdout.strip()

    source_head_before = _git(repo, "rev-parse", "HEAD").stdout.strip()
    source_status_before = _git(repo, "status", "--porcelain").stdout

    gate_root = tempfile.mkdtemp(prefix="hlvm-patch-gate-")
    work = os.path.join(gate_root, "repo")
    replacements = [(gate_root, "<gate>"), (repo, "<repo>"), (work, "<work>")]

    hook = None
    try:
        clone = subprocess.run(
            ["git", "clone", "--no-hardlinks", "--quiet", repo, work],
            capture_output=True,
            text=True,
        )
        if clone.returncode != 0:
            result["error"] = "clone failed"
            result["log_tail"] = _redact(clone.stderr.strip(), replacements)
            return result

        if _git(work, "checkout", "--quiet", "--detach", base_commit).returncode != 0:
            result["error"] = "checkout failed"
            return result

        hook = AutoRollbackHook(work)

        check = _git(work, "apply", "--check", patch)
        if check.returncode != 0:
            result["error"] = "patch does not apply"
            result["failure_class"] = "environment"
            result["log_tail"] = _redact((check.stdout + check.stderr).strip(), replacements)
            result["source_unchanged"] = (
                _git(repo, "rev-parse", "HEAD").stdout.strip() == source_head_before
                and _git(repo, "status", "--porcelain").stdout == source_status_before
            )
            return result

        apply_proc = _git(work, "apply", patch)
        if apply_proc.returncode != 0:
            result["error"] = "patch apply failed"
            result["failure_class"] = "environment"
            result["log_tail"] = _redact((apply_proc.stdout + apply_proc.stderr).strip(), replacements)
            return result
        result["applied"] = True

        exit_code = 124
        timed_out = False
        output = ""
        started = time.time()
        try:
            proc = subprocess.run(
                verify,
                shell=True,
                cwd=work,
                capture_output=True,
                text=True,
                timeout=timeout,
            )
            exit_code = proc.returncode
            output = _decode(proc.stdout) + _decode(proc.stderr)
        except subprocess.TimeoutExpired as exc:
            timed_out = True
            exit_code = 124
            output = _decode(exc.stdout) + _decode(exc.stderr)
        duration = time.time() - started

        result["exit_code"] = exit_code
        result["timed_out"] = timed_out
        result["duration_seconds"] = round(duration, 3)
        result["passed"] = (not timed_out) and exit_code == 0
        result["failure_class"] = (
            "none" if result["passed"] else classify_failure(exit_code, output, timed_out)
        )

        if not result["passed"]:
            rollback = hook.rollback(base_commit)
            result["rolled_back"] = True
            result["rollback"] = rollback
        else:
            result["rollback"] = {
                "invoked": False,
                "clean_after": hook.is_clean(),
            }

        result["source_unchanged"] = (
            _git(repo, "rev-parse", "HEAD").stdout.strip() == source_head_before
            and _git(repo, "status", "--porcelain").stdout == source_status_before
        )
        result["log_tail"] = _redact(_tail(output), replacements)
        return result
    finally:
        if keep and hook is not None:
            result["worktree"] = work
        elif not keep:
            shutil.rmtree(gate_root, ignore_errors=True)


def main(argv=None):
    parser = argparse.ArgumentParser(description="Apply a patch in an isolated clone and gate it.")
    parser.add_argument("--repo", required=True, help="source repository (never modified)")
    parser.add_argument("--patch", required=True, help="patch file to apply")
    parser.add_argument("--verify", required=True, help="verification command run in the clone")
    parser.add_argument("--base", default="HEAD", help="base ref to branch the clone from")
    parser.add_argument("--timeout", type=float, default=300.0, help="verification timeout in seconds")
    parser.add_argument("--json-out", help="write the JSON result to this path")
    parser.add_argument("--keep", action="store_true", help="keep the disposable clone for inspection")
    args = parser.parse_args(argv)

    result = run_gate(args.repo, args.patch, args.verify, args.base, args.timeout, args.keep)
    text = json.dumps(result, indent=2, sort_keys=True)

    if args.json_out:
        with open(args.json_out, "w", encoding="utf-8") as handle:
            handle.write(text + "\n")

    print(text)
    return 0 if result.get("passed") else 1


if __name__ == "__main__":
    sys.exit(main())
