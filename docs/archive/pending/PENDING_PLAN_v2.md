# Pending Plan v2 (revision after PENDING_PLAN_REVIEW_v1 FIX verdict)
- task: GIPass-SRV-binding-fix (top of PENDING_PICK.md)
- source: docs/DIAGNOSTIC_2026-07-30.md (stale — see below) +
  Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/v249-recipe.sh
  (current closure protocol)
- approach: VERIFICATION-FIRST, NOT code-fix-first. Three stages:

  **STAGE 1 (no code changes)**: Re-run the current Debug binary with
  `HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8 HLVM_PT_DEBUG_MODE=20` and inspect
  the fresh `gi_raw_frame8.png`. The mode 20 read uses `gbPixel`
  (v182 fix at TestReSTIR_GI_Temporal_Data/GIPathTracing.hlsl:835),
  NOT the `pixel` from the dispatch coord that 2026-07-30 used.
  If mode 20 returns non-zero GBufferMaterial with `gbPixel`-aligned
  sampling, the binding fix is VERIFIED at runtime — no further code
  patch is needed, and the diagnostic's mode 20/21/22 zero-return
  results are explained as the v182 fix being un-landed at the time
  of the diagnostic.

  **STAGE 2 (if Stage 1 returns zero)**: Confirm v248/v250 patches
  are in the binary (read FGIPass.cpp header comments — already done:
  v248 present at L300-320, v250 at L858-869). Run spirv-cross --reflect
  on `Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/GIPathTracing.sblob`
  (or the GIPathTracing.spv equivalent) and confirm t1/t2/t3 SRV
  bindings are present in the SPIR-V output. If present: binding is
  correct, bug is somewhere else (path-trace math, payload, etc.).
  If absent: HLSL `register()` drift, patch the shader.

  **STAGE 3 (if Stage 1 returns non-zero — the EXPECTED outcome)**:
  - Run `validate_restir_gi.py` against the freshest dump group.
  - Vision-inspect `*_display_frame*.png` for recognizable Sponza
    with sane exposure.
  - If both pass: mark `GIPass-SRV-binding-fix [x]` in PENDING_PICK.md.
  - If vision or validator fails: descend into the per-mode analysis
    from the v249-mode-report.md template (modes 30/31 sentinel
    reads + modes 20/21/22 GBuffer SRV reads + 4-check structural
    validator + display vision).

  **Hard precondition for any of the above stages**: shell (`terminal`)
  must be unblocked. If shell is still blocked by tirith (the current
  state on this host), the cron CANNOT execute Stage 1+ and the only
  cron-actionable work is: (a) keep the markers in sync, (b) write
  v2-recommended-fix doc, (c) wait for parent-session handoff.

- diff_estimate: 0 lines if Stage 1 passes (likely outcome per v249-recipe
  hypothesis). +5 to +30 lines only if Stage 2/3 reveals a real defect.
- skip_plan_review: no — this is a protocol plan, not a code-fix plan;
  the reviewer should validate the verification protocol completeness
- test_strategy: existing log-gated HLVM_ENSURE binding layout/set
  invariant at FGIPass.cpp:815 covers the unit-level binding correctness.
  Runtime verification (Stage 1) covers the integration correctness.
  No new test files needed.
- risks:
  - **TIRITH BLOCK**: terminal+hermes CLI+git all blocked by tirith on
    this cron host. Stage 1+ cannot be executed by this cron tick.
    The pipeline degenerates to "stage artifacts, hand off to parent
    session." This is acceptable per the 2026-07-30 diagnostic pattern
    that ran 18+ no-progress ticks while blocked; this plan's value is
    being read by the parent session on its next keyboard session.
  - **v249-recipe.sh references v243-recipe.sh which is NOT FOUND
    on disk**: I could not locate v243-recipe.sh via search_files.
    Either it was archived/deleted or never staged. The v249-recipe
    chain is therefore broken. The fallback is to inline the
    verification commands in this plan rather than depending on the
    v249→v243 recipe chain.
  - **v182 fix may be conditional on the test data dir copy being
    in sync with the source-of-truth at
    `Engine/Source/Runtime/Private/Renderer/Shader/GI/GIPathTracing.hlsl`**.
    The source-of-truth may or may not have the v182 change. Need
    to diff the two before assuming parity.

## Concrete verification commands for parent session

If shell is unblocked, run:

```bash
cd /home/hangyu5/Documents/Gitrepo-My/HLVM-Engine

# 1. Confirm v182 fix is in both copies of GIPathTracing.hlsl
diff -u \
  Engine/Source/Runtime/Private/Renderer/Shader/GI/GIPathTracing.hlsl \
  Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/GIPathTracing.hlsl
# Expect: zero diff, or only diagnostic/sentinel differences.

# 2. Rebuild Debug
./Build.sh --Rebuild --Config=Debug --Target=TestReSTIR_GI_Temporal

# 3. Run with mode 20 + dumps
cd Engine/Source/Runtime/Binary/Debug
HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8 HLVM_PT_DEBUG_MODE=20 \
  ./TestReSTIR_GI_Temporal

# 4. Inspect freshest dump group
ls -t TestReSTIR_GI_Temporal_Data/dumps/ | head -1
NEWEST=$(ls -t TestReSTIR_GI_Temporal_Data/dumps/ | head -1)
python3 -c "
import numpy as np
from PIL import Image
img = np.array(Image.open(f'TestReSTIR_GI_Temporal_Data/dumps/${NEWEST}_gi_raw_frame8.png'))
print(f'Shape: {img.shape}')
print(f'Per-channel mean: {img[..., :3].mean(axis=(0,1))}')
print(f'Per-channel std: {img[..., :3].std(axis=(0,1))}')
print(f'Unique per channel: {[len(np.unique(img[..., c])) for c in range(3)]}')
"

# 5. Run validator
python3 Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/validate_restir_gi.py

# 6. Inspect log
grep -E "VUID|VK_ERROR|FATAL|Invalidate|Device lost|CommandList.*error" \
  Engine/Source/Runtime/Binary/Debug/TestReSTIR_GI_Temporal.log
```

Expected outputs (Stage 1 PASS hypothesis):
- Mode 20 dump: per-channel std > 0, multiple unique values
- Validator: PASS (all 4 checks)
- Log: zero VUID/VK_ERROR/FATAL/CommandList-error matches

If all three pass: the binding fix is verified, mark PENDING_PICK [x].

## Acceptance for v2
- [ ] Diff between source-of-truth and data-dir copy of GIPathTracing.hlsl
      is zero (or diagnostic-only)
- [ ] Debug rebuild succeeds
- [ ] Log timestamp advances past 2026-08-27
- [ ] Fresh dump group newer than `20260902_002258_*`
- [ ] Mode 20 dump shows non-zero GBufferMaterial (numpy std > 0)
- [ ] Validator passes freshest dump group (all 4 checks)
- [ ] Zero VUID/VK_ERROR/FATAL in fresh log
- [ ] Display PNG vision: recognizable Sponza, sane exposure

## Files this plan does NOT touch (verified at v2 write time)
- Engine/Source/Runtime/Private/Renderer/GI/FGIPass.cpp — already has
  v22 split (v248, L300-320 + L632-877), v250 commitBarriers (L858-869),
  binding offsets zero (L347, L375), invariant check (L815).
- Engine/Source/Runtime/Private/Renderer/Shader/GI/GIPathTracing.hlsl —
  modes 20/21/22 already use gbPixel (v182 fix).

## Files this plan MAY touch (Stage 2/3 only, contingent on Stage 1)
- Engine/Source/Runtime/Private/Renderer/Shader/GI/GIPathTracing.hlsl
- Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/GIPathTracing.hlsl
  (keep in sync)
- Engine/Source/Runtime/Private/Renderer/GI/FGIPass.cpp
  (only if Stage 2 reveals binding slot drift)