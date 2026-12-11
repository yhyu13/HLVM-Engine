#!/usr/bin/env bash
# HLVM-Engine operator closure shim (REGENERATED v242, 2026-08-30, six-role pipeline)
# Regenerated because the v241 lineage's claimed regeneration did NOT persist.
# Locates the substantive recipe (v176-recipe.sh) via BASH_SOURCE so it works
# regardless of cwd. Forwards all 9 modes; mirrors the exit-code contract.
#
# Provenance: PENDING_PLAN_v241.md L8 + PENDING_COMMIT_v241.md L19
# Canonical design contract: 9 modes, exit codes 0-7.

set -uo pipefail

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
RECIPE="${SCRIPT_DIR}/Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/v176-recipe.sh"

if [[ ! -f "${RECIPE}" ]]; then
    echo "FATAL: recipe not found at ${RECIPE}" >&2
    echo "Expected: v176-recipe.sh regenerated alongside this shim." >&2
    echo "See PENDING_PLAN_v241.md for the inline recipe content." >&2
    exit 7  # ENV_FAIL
fi

# Usage:
#   _OPERATOR_RECIPE_v176.sh <mode>
#
# Modes (forwarded unchanged to v176-recipe.sh):
#   preflight  - check toolchain (vulkaninfo, ninja, python3, pillow, numpy)
#   build      - Build.sh --Config=Debug --Target=TestReSTIR_GI_Temporal --Rebuild
#   dump       - run binary with HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8
#   vulk       - grep latest log for VUID/ERROR
#   cmdl       - grep latest log for command-list errors
#   val        - run validate_restir_gi.py on freshest dump group
#   vision     - xdg-open freshest display PNG (operator-side eyeball check)
#   mode20     - HLVM_PT_DEBUG_MODE=20 dump + GBufferMaterial non-zero check
#   all        - preflight + build + dump + vulk + cmdl + val + vision + mode20
#
# Exit codes (mirrored from v176-recipe.sh; this shim returns recipe's exit):
#   0  PASS          all 7 gates passed
#   1  BUILD_FAIL    gate 1: Build.sh returned non-zero
#   2  DUMP_MISS     gate 2: no fresh PNGs produced
#   3  VULK          gate 3: VUID/ERROR found in log
#   4  CMDL          gate 4: command-list error found in log
#   5  VAL           gate 5: validator failed
#   6  M20           gate 7: mode-20 GBufferMaterial uniform zero
#   7  ENV           gate 0: preflight toolchain check failed

exec bash "${RECIPE}" "$@"
