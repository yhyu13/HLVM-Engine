#!/usr/bin/env bash
# P0-115: intent-to-add helper.
#
# Untracked source files are invisible to `git diff` and review tooling, and a
# stray `git clean` deletes them silently. This script `git add -N`s every
# untracked *.cpp/*.h under Engine/ so they show up in diffs WITHOUT staging
# content. Docs/competition artifacts are deliberately excluded — intent-to-
# adding hundreds of pipeline docs would blow up every future diff.
#
# Usage: Scripts/itadd.sh [--verbose]
set -euo pipefail

REPO_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
cd "$REPO_ROOT"

count=0
while IFS= read -r path; do
    git add -N -- "$path"
    count=$((count + 1))
    if [ "${1:-}" = "--verbose" ]; then
        echo "intent-to-add: $path"
    fi
done < <(git status --porcelain -- Engine/ \
    | grep -E '^\?\? .+\.(cpp|h|hpp|tpp)$' \
    | sed 's/^?? //' || true)

echo "itadd: $count file(s) marked intent-to-add under Engine/"
