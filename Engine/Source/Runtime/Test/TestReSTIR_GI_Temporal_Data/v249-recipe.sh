#!/usr/bin/env bash
# v249-recipe.sh — Empirical closure of v248 binding-fix patch.
#
# Wraps v243-recipe.sh with a pre-flight git-log check + Debug/Release rebuild.
# Cron cannot execute this script (terminal denied by tirith in cron runspace);
# the operator at the keyboard must run it.
#
# Exit codes (forwarded from v243-recipe.sh per the v246 fix):
#   0   — modes 20/21/22 return non-zero, validator PASS, display vision OK
#         → v249 closes ALL_KEEP, binding-fix verified at runtime
#   10  — mode 20 still zero → v250 = image layout transition fix
#   11  — mode 30 sentinel zero → v250 = binding layout rebuild verification
#   12  — mode 21/22 fail → v250 = per-mode analysis TBD
#   30  — validator failed → v250 = validator configuration mismatch
#   50  — pre-flight git-log check found binding-broken bug NOT addressed by
#         v140/v182/v210 → operator-decision (possibly revert v248)
#
# Usage:
#   cd /home/hangyu5/Documents/Gitrepo-My/HLVM-Engine
#   bash Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/v249-recipe.sh

set -u

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
TEST_DATA_DIR="${REPO_ROOT}/Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data"

# Step 1: pre-flight — confirm the 2026-08-16 v22 revert reasoning
echo "=== v249 pre-flight: git-log check on FGIPass.cpp ==="
echo "Looking for the 2026-08-16 'v22 split reverted' commit message..."
echo

cd "${REPO_ROOT}"
V22_REVERT_MSG=$(git log --oneline -- Engine/Source/Runtime/Private/Renderer/GI/FGIPass.cpp | head -20)

if ! echo "${V22_REVERT_MSG}" | grep -q "."; then
    echo "WARN: git log returned no commits for FGIPass.cpp."
    echo "If you're running outside the repo, set REPO_ROOT manually and re-run."
    echo "Continuing without pre-flight abort (operator-decision)."
    echo
fi

# Look for the actual v22 revert commit's reasoning
V22_REVERT_DETAIL=$(git log -p --follow Engine/Source/Runtime/Private/Renderer/GI/FGIPass.cpp 2>/dev/null \
    | grep -B 2 -A 40 "v22 split reverted" \
    | head -60)

if [ -z "${V22_REVERT_DETAIL}" ]; then
    echo "WARN: could not find 'v22 split reverted' text in git log."
    echo "This may mean:"
    echo "  (a) the revert commit was rebased away — operator-decision"
    echo "  (b) the text uses different wording — search git log manually"
    echo "  (c) FGIPass.cpp has been rewritten since 2026-08-16"
    echo
    echo "Continuing without pre-flight abort. The post-patch runtime check"
    echo "(modes 20/21/22 returning non-zero) is the ground truth."
    echo
else
    echo "=== Found v22 revert reasoning ==="
    echo "${V22_REVERT_DETAIL}"
    echo
    echo "=== Operator decision ==="
    echo "Does this reasoning name a binding-broken bug NOT addressed by:"
    echo "  - v140 (AmbientColor override at FGIPass.h:86-89)"
    echo "  - v182 (gbPixel probe-position correction at GIPathTracing.hlsl:499/501-503)"
    echo "  - v210 (SampleInfo/Direct UAVs as separate paths at FGIPass.cpp:723-772)"
    echo
    echo "If YES: exit 50 (operator aborts; v248 may need partial revert)."
    echo "If NO (or the revert attribution was mistaken): continue."
    echo

    # Check for binding-broken keywords in the revert reasoning
    BINDING_KEYWORDS=$(echo "${V22_REVERT_DETAIL}" | grep -iE "binding[^.]*broken|split.*caused.*zero|split.*broke" || true)
    if [ -n "${BINDING_KEYWORDS}" ]; then
        echo "=== BINDING-BROKEN KEYWORDS DETECTED ==="
        echo "${BINDING_KEYWORDS}"
        echo
        echo "RECOMMENDATION: operator review the v22 revert reasoning."
        echo "If the named bug is fixed by v140/v182/v210, continue."
        echo "If NOT fixed, abort with exit 50."
        echo
        # Don't auto-abort; let operator decide.
    fi
fi

# Step 2: rebuild Debug
echo "=== v249 step 2/4: rebuild Debug ==="
cd "${REPO_ROOT}"
./Build.sh --Rebuild --Config=Debug --Target=TestReSTIR_GI_Temporal
DEBUG_BUILD_EXIT=$?
if [ ${DEBUG_BUILD_EXIT} -ne 0 ]; then
    echo "ERROR: Debug build failed (exit ${DEBUG_BUILD_EXIT})"
    exit ${DEBUG_BUILD_EXIT}
fi
echo "Debug build OK."
echo

# Step 3: rebuild Release
echo "=== v249 step 3/4: rebuild Release ==="
cd "${REPO_ROOT}"
./Build.sh --Rebuild --Config=Release --Target=TestReSTIR_GI_Temporal
RELEASE_BUILD_EXIT=$?
if [ ${RELEASE_BUILD_EXIT} -ne 0 ]; then
    echo "ERROR: Release build failed (exit ${RELEASE_BUILD_EXIT})"
    exit ${RELEASE_BUILD_EXIT}
fi
echo "Release build OK."
echo

# Step 4: run v243-recipe (the existing closure recipe; v246 bug-fixed)
echo "=== v249 step 4/4: run v243-recipe.sh ==="
cd "${REPO_ROOT}"
bash "${TEST_DATA_DIR}/v243-recipe.sh"
RECIPE_EXIT=$?
echo
echo "=== v249 summary ==="
echo "v243-recipe.sh exit code: ${RECIPE_EXIT}"
case "${RECIPE_EXIT}" in
    0)  echo "VERDICT: modes 20/21/22 non-zero + validator PASS → v249 closes ALL_KEEP." ;;
    10) echo "VERDICT: mode 20 still zero → v250 = image layout transition fix." ;;
    11) echo "VERDICT: mode 30 sentinel zero → v250 = binding layout rebuild verification." ;;
    12) echo "VERDICT: mode 21/22 fail → v250 = per-mode analysis TBD." ;;
    30) echo "VERDICT: validator failed → v250 = validator configuration mismatch." ;;
    *)  echo "VERDICT: unknown exit code (${RECIPE_EXIT}); check v243-recipe.sh output above." ;;
esac

# Forward the v243-recipe exit code
exit ${RECIPE_EXIT}