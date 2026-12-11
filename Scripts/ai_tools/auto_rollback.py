#!/usr/bin/env python3
"""AJ-94: auto-rollback hook.

Restores a git worktree to a base reference and removes untracked or ignored
files, then verifies the tree is clean. Used by ``patch_gate.py`` when a slice
verification fails, and runnable on its own for recovery.

The hook operates only on the repository path it is given. It never pushes,
never force-pushes, and never switches the caller's primary checkout; callers
pass a disposable clone or worktree (the patch gate passes a temp clone).

JSON result fields:
  invoked       true when a rollback ran
  base_ref      the ref the tree was restored to
  dirty_before  whether tracked/untracked changes existed before rollback
  head_before   HEAD before rollback
  head_after    HEAD after rollback
  clean_after   true when ``git status --porcelain`` is empty afterwards
  reset_ok      ``git reset --hard`` succeeded
  clean_ok      ``git clean -fdx`` succeeded
  output        combined git output, redacted of the repo path
"""

import argparse
import json
import os
import subprocess
import sys


def _git(repo, *args):
    return subprocess.run(
        ["git", "-C", repo, *args],
        capture_output=True,
        text=True,
    )


def _redact(text, repo):
    if not text:
        return ""
    return text.replace(repo, "<repo>").replace(os.path.abspath(repo), "<repo>")


class AutoRollbackHook:
    """Capture and restore a git worktree to a known base reference."""

    def __init__(self, repo):
        self.repo = os.path.abspath(repo)

    def head(self):
        result = _git(self.repo, "rev-parse", "HEAD")
        if result.returncode != 0:
            raise RuntimeError("cannot resolve HEAD in %s: %s" % (self.repo, result.stderr.strip()))
        return result.stdout.strip()

    def status(self):
        result = _git(self.repo, "status", "--porcelain")
        if result.returncode != 0:
            return "!!status-error!!"
        return result.stdout

    def is_clean(self):
        return self.status().strip() == ""

    def capture(self):
        status = self.status()
        return {
            "head": self.head(),
            "dirty": status.strip() != "",
            "status": _redact(status.strip(), self.repo),
        }

    def rollback(self, base_ref):
        before = self.capture()
        reset = _git(self.repo, "reset", "--hard", base_ref)
        clean = _git(self.repo, "clean", "-fdx")
        after = self.capture()
        return {
            "invoked": True,
            "base_ref": base_ref,
            "dirty_before": before["dirty"],
            "head_before": before["head"],
            "head_after": after["head"],
            "clean_after": self.is_clean(),
            "reset_ok": reset.returncode == 0,
            "clean_ok": clean.returncode == 0,
            "output": _redact(
                (reset.stdout + reset.stderr + clean.stdout + clean.stderr).strip(),
                self.repo,
            ),
        }


def _is_git_repo(repo):
    return _git(repo, "rev-parse", "--git-dir").returncode == 0


def main(argv=None):
    parser = argparse.ArgumentParser(description="Auto-rollback a git worktree to a base ref (AJ-94).")
    parser.add_argument("--repo", required=True, help="path to the disposable repo/worktree")
    parser.add_argument("--base", default="HEAD", help="ref to restore (default: HEAD)")
    parser.add_argument("--json-out", help="write the JSON result to this path")
    args = parser.parse_args(argv)

    if not _is_git_repo(args.repo):
        print(json.dumps({"error": "not a git repository", "repo": args.repo}), file=sys.stderr)
        return 2

    result = AutoRollbackHook(args.repo).rollback(args.base)
    text = json.dumps(result, indent=2, sort_keys=True)

    if args.json_out:
        with open(args.json_out, "w", encoding="utf-8") as handle:
            handle.write(text + "\n")

    print(text)
    return 0 if result["clean_after"] else 1


if __name__ == "__main__":
    sys.exit(main())
