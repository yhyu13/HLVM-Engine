#!/usr/bin/env bash
# v243 closure recipe — extends v176-recipe.sh
# Per docs/PENDING_TESTS_v243.md (v243 spec-complete, operator-executable).
#
# Exit codes (v246 bug-C reconciliation — match verify_v243.py's actual return values
# AND the recipe's case statement below). The header table and the case statement
# must agree; this v246 patch fixes the stale exit-code map that previously claimed
# codes 20/21/22/31 exist when they are NOT emitted by verify_v243.py.
#
# Emitted by verify_v243.py:
#   0  = all 5 modes PASS + validator PASS
#  10  = mode 20 fail (SRV universally broken — v244-class bug)
#  11  = mode 30 sentinel fail
#  12  = mode 31 fail OR any other mode fail (catch-all)
#  30  = validator regression (validate_restir_gi.py exits non-zero)
#
# Recoded by this recipe so operator sees a single exit code per outcome:
#  in 0 / 10 / 11 / 12 / 30 → out same number (recipe forwards)
#  in anything else → out same number (recipe forwards, `*)` fall-through)
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../../../.." && pwd)"
cd "$REPO_ROOT"

echo "=== v243: build (Debug) ==="
./Build.sh --Rebuild --Config=Debug --Target=TestReSTIR_GI_Temporal || exit 10

echo "=== v243: 5-mode debug run ==="
python3 "$SCRIPT_DIR/verify_v243.py"
RC=$?
case "$RC" in
    0)  echo "  verify_v243 PASS" ;;
    10) echo "  mode 20 SRV universally broken" ; exit 10 ;;
    11) echo "  mode 30 sentinel fail" ; exit 11 ;;
    12) echo "  mode 31 OR other mode fail" ; exit 12 ;;
    30) echo "  validator regression" ; exit 30 ;;
    *)  echo "  verify_v243 returned $RC" ; exit "$RC" ;;
esac

echo "=== v243: validator (fresh dump group) ==="
python3 "$SCRIPT_DIR/validate_restir_gi.py" \
    "$REPO_ROOT/Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/dumps/" --verbose || exit 30

echo "=== v243: PASS ==="
echo "Operator action: open the newest *_display_frame*.png in Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/dumps/ to perform gate 6 (vision check)."
exit 0
