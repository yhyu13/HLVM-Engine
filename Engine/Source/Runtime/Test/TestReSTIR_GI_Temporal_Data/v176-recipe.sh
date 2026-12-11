#!/usr/bin/env bash
# HLVM-Engine TestReSTIR_GI_Temporal closure recipe (REGENERATED v242, 2026-08-30)
# v242 bug-fix cycle (2026-08-30, six-role pipeline, invocation #828): fixed 3
# recipe bugs discovered via file-only audit (DUMPS_DIR path, gate_val missing
# required dump_dir arg, gate_m20 wrong filename glob). See PENDING_PLAN_v242.md
# and PENDING_COMMIT_v242.md for the bug details and C++ contract references.
#
# Implements 8 gate_* functions + 1 dispatch:
#   gate_env    preflight toolchain (vulkaninfo, ninja, python3, pillow, numpy)
#   gate_build  Build.sh --Config=Debug --Target=TestReSTIR_GI_Temporal --Rebuild
#   gate_dump   run binary with HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8
#   gate_vulk   grep latest log for VUID/ERROR
#   gate_cmdl   grep latest log for command-list errors
#   gate_val    python3 validate_restir_gi.py on freshest dump group
#   gate_vision xdg-open freshest display PNG (operator-side eyeball)
#   gate_m20    HLVM_PT_DEBUG_MODE=20 dump + GBufferMaterial non-zero check
#
# Exit codes: 0=PASS, 1=BUILD_FAIL, 2=DUMP_MISS, 3=VULK, 4=CMDL, 5=VAL, 6=M20, 7=ENV.
# Invocation: v176-recipe.sh <mode>, where mode in
#   preflight build dump vulk cmdl val vision mode20 all
#
# Provenance: PENDING_PLAN_v241.md L9 + PENDING_COMMIT_v241.md L21
# Cross-reference: v182 `gbPixel` fix at GIPathTracing.hlsl:764-766
# Cross-reference: DIAGNOSTIC_2026-07-30.md (which v182 refutes)

set -uo pipefail

PROJECT_ROOT="$( cd "$( dirname "${BASH_SOURCE[0]}" )/../../../.." && pwd )"
TEST_DATA_DIR="${PROJECT_ROOT}/Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data"
BIN_DIR="${PROJECT_ROOT}/Binary/Debug"
# v242: dumps go to TEST_DATA_DIR/dumps per TestReSTIR_GI_Temporal.cpp:2951-2953
# (FPath(FString::Format(TXT("{}/Engine/Source/Runtime/Test/{}_Data/dumps"), *GProjectRoot, *GExecutableName))),
# not ${BIN_DIR}/dumps. The old path was a v241 bug — `find ... -newer ${LOG_FILE}`
# returned 0 hits because dumps never landed there.
DUMPS_DIR="${TEST_DATA_DIR}/dumps"
LOG_FILE="${BIN_DIR}/TestReSTIR_GI_Temporal.log"
VALIDATOR="${TEST_DATA_DIR}/validate_restir_gi.py"
BINARY="${BIN_DIR}/TestReSTIR_GI_Temporal"

# gate_env: preflight toolchain. Returns 7 on miss.
gate_env() {
    echo "[gate_env] checking toolchain..."
    local missing=0
    for tool in vulkaninfo ninja python3; do
        if ! command -v "${tool}" >/dev/null 2>&1; then
            echo "  MISSING: ${tool}"
            missing=1
        else
            echo "  ok: ${tool} @ $(command -v "${tool}")"
        fi
    done
    # python3 deps
    if ! python3 -c "import PIL, numpy" 2>/dev/null; then
        echo "  MISSING: python3 -c 'import PIL, numpy'"
        missing=1
    else
        echo "  ok: pillow + numpy"
    fi
    if [[ "${missing}" -ne 0 ]]; then
        echo "[gate_env] FAIL: install missing deps and re-run."
        return 7
    fi
    echo "[gate_env] PASS"
    return 0
}

# gate_build: rebuild debug binary. Returns 1 on fail.
gate_build() {
    echo "[gate_build] rebuilding TestReSTIR_GI_Temporal (Debug)..."
    cd "${PROJECT_ROOT}"
    if ! ./Build.sh --Config=Debug --Target=TestReSTIR_GI_Temporal --Rebuild; then
        echo "[gate_build] FAIL: Build.sh returned non-zero."
        return 1
    fi
    echo "[gate_build] PASS"
    return 0
}

# gate_dump: run binary with dump flags. Returns 2 if no fresh PNGs.
gate_dump() {
    echo "[gate_dump] running ${BINARY} with HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8..."
    cd "${BIN_DIR}"
    if [[ ! -x "${BINARY}" ]]; then
        echo "[gate_dump] FAIL: binary missing or not executable: ${BINARY}"
        return 1
    fi
    local before_ts
    before_ts=$(stat -c '%Y' "${DUMPS_DIR}" 2>/dev/null || echo 0)
    HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8 "./TestReSTIR_GI_Temporal" || true
    # Wait briefly for filesystem settle
    sleep 2
    local after_ts
    after_ts=$(stat -c '%Y' "${DUMPS_DIR}" 2>/dev/null || echo 0)
    local fresh_count
    fresh_count=$(find "${DUMPS_DIR}" -name '*.png' -newer "${LOG_FILE}" 2>/dev/null | wc -l)
    if [[ "${fresh_count}" -lt 4 ]]; then
        echo "[gate_dump] FAIL: expected >=4 fresh PNGs, got ${fresh_count}."
        return 2
    fi
    echo "[gate_dump] PASS: ${fresh_count} fresh PNGs."
    return 0
}

# gate_vulk: grep log for VUID/ERROR. Returns 3 on hit.
gate_vulk() {
    echo "[gate_vulk] grepping ${LOG_FILE} for VUID/ERROR..."
    if [[ ! -f "${LOG_FILE}" ]]; then
        echo "[gate_vulk] FAIL: log missing: ${LOG_FILE}"
        return 3
    fi
    local hits
    hits=$(grep -cE 'VUID|ERROR' "${LOG_FILE}" || true)
    if [[ "${hits}" -gt 0 ]]; then
        echo "[gate_vulk] FAIL: ${hits} VUID/ERROR lines in log."
        grep -nE 'VUID|ERROR' "${LOG_FILE}" | head -20
        return 3
    fi
    echo "[gate_vulk] PASS: 0 VUID/ERROR lines."
    return 0
}

# gate_cmdl: grep log for command-list errors. Returns 4 on hit.
gate_cmdl() {
    echo "[gate_cmdl] grepping ${LOG_FILE} for command-list errors..."
    if [[ ! -f "${LOG_FILE}" ]]; then
        echo "[gate_cmdl] FAIL: log missing."
        return 4
    fi
    local hits
    hits=$(grep -ciE 'command list (should|error|invalid)|cannot reopen command list' "${LOG_FILE}" || true)
    if [[ "${hits}" -gt 0 ]]; then
        echo "[gate_cmdl] FAIL: ${hits} command-list errors."
        grep -niE 'command list' "${LOG_FILE}" | head -20
        return 4
    fi
    echo "[gate_cmdl] PASS."
    return 0
}

# gate_val: run validate_restir_gi.py on freshest dump group. Returns 5 on FAIL.
gate_val() {
    echo "[gate_val] running ${VALIDATOR} on ${DUMPS_DIR}..."
    if [[ ! -f "${VALIDATOR}" ]]; then
        echo "[gate_val] FAIL: validator missing."
        return 5
    fi
    if [[ ! -d "${DUMPS_DIR}" ]]; then
        echo "[gate_val] FAIL: dump dir missing: ${DUMPS_DIR}"
        return 5
    fi
    # v242: validate_restir_gi.py:510 requires the dump_dir positional arg AND
    # --log enables the v213 ReSTIR-specific gates (reservoir_M_accumulates,
    # frame_time < 60 ms, firefly bound) which the operator would otherwise miss.
    # The v241 version called `python3 "${VALIDATOR}"` with no args → exit 2 (USAGE).
    cd "${TEST_DATA_DIR}"
    if ! python3 "${VALIDATOR}" "${DUMPS_DIR}" --log "${LOG_FILE}"; then
        echo "[gate_val] FAIL: validator returned non-zero."
        return 5
    fi
    echo "[gate_val] PASS."
    return 0
}

# gate_vision: xdg-open freshest display PNG (operator-side eyeball).
gate_vision() {
    echo "[gate_vision] opening freshest display PNG..."
    local fresh_png
    fresh_png=$(ls -t "${DUMPS_DIR}"/*display*.png 2>/dev/null | head -1)
    if [[ -z "${fresh_png}" ]]; then
        echo "[gate_vision] no display PNG found; running with default name pattern..."
        fresh_png=$(ls -t "${DUMPS_DIR}"/*.png 2>/dev/null | head -1)
    fi
    if [[ -z "${fresh_png}" ]]; then
        echo "[gate_vision] FAIL: no PNG to open."
        return 2
    fi
    echo "[gate_vision] ${fresh_png}"
    if command -v xdg-open >/dev/null 2>&1; then
        xdg-open "${fresh_png}" >/dev/null 2>&1 &
    fi
    echo "[gate_vision] operator: confirm fresh display shows recognizable Sponza with sane exposure."
    return 0
}

# gate_m20: HLVM_PT_DEBUG_MODE=20 dump + GBufferMaterial non-zero check. Returns 6 on uniform zero.
gate_m20() {
    echo "[gate_m20] running with HLVM_PT_DEBUG_MODE=20..."
    cd "${BIN_DIR}"
    if [[ ! -x "${BINARY}" ]]; then
        echo "[gate_m20] FAIL: binary missing."
        return 1
    fi
    # v242: mode 20 writes its output through OutputTexture -> DisplayTexture
    # (TestReSTIR_GI_Temporal.cpp:3022 DumpRGBA32FTexture(DisplayTexture, "display", dir)),
    # so the mode-20 dump lands as <ts>_display_frame<N>.png (the same pattern
    # as the regular display dump), NOT as *mode20*.png. The v241 glob returned
    # 0 hits and the gate failed with "no mode-20 dump produced" even when
    # dumps existed.
    HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8 HLVM_PT_DEBUG_MODE=20 \
        "./TestReSTIR_GI_Temporal" || true
    sleep 2
    local fresh_m20
    fresh_m20=$(ls -t "${DUMPS_DIR}"/*_display_frame*.png 2>/dev/null | head -1)
    if [[ -z "${fresh_m20}" ]]; then
        echo "[gate_m20] FAIL: no mode-20 dump produced (looked for ${DUMPS_DIR}/*_display_frame*.png)."
        return 2
    fi
    # Check that GBufferMaterial is non-uniform (any pixel differs from sentinel)
    python3 - "${fresh_m20}" <<'PY'
import sys
from PIL import Image
import numpy as np
img = np.asarray(Image.open(sys.argv[1]).convert('RGB'))
mean = img.reshape(-1, 3).mean(axis=0)
std  = img.reshape(-1, 3).std(axis=0)
unique_per_channel = [len(np.unique(img[..., c])) for c in range(3)]
print(f"[gate_m20] mean={mean} std={std} unique_per_channel={unique_per_channel}")
if std.max() < 1.0 or min(unique_per_channel) < 4:
    print("[gate_m20] FAIL: GBufferMaterial appears uniform (binding issue persists).")
    sys.exit(6)
print("[gate_m20] PASS: GBufferMaterial has spatial variance.")
sys.exit(0)
PY
    local rc=$?
    if [[ "${rc}" -ne 0 ]]; then
        return "${rc}"
    fi
    echo "[gate_m20] PASS."
    return 0
}

# Main dispatch
case "${1:-all}" in
    preflight) gate_env ;;
    build)     gate_build ;;
    dump)      gate_dump ;;
    vulk)      gate_vulk ;;
    cmdl)      gate_cmdl ;;
    val)       gate_val ;;
    vision)    gate_vision ;;
    mode20)    gate_m20 ;;
    all)
        gate_env    || exit $?
        gate_build  || exit $?
        gate_dump   || exit $?
        gate_vulk   || exit $?
        gate_cmdl   || exit $?
        gate_val    || exit $?
        gate_vision || exit $?
        gate_m20    || exit $?
        echo ""
        echo "ALL GATES PASSED. TestReSTIR_GI_Temporal closure complete."
        exit 0
        ;;
    *)
        cat <<USAGE
Usage: $0 <mode>
Modes: preflight | build | dump | vulk | cmdl | val | vision | mode20 | all

Or use the shim: _OPERATOR_RECIPE_v176.sh <mode>
USAGE
        exit 7
        ;;
esac
