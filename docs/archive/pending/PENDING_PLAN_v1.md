# Pending Plan v1
- task: GIPass-SRV-binding-fix (top of PENDING_PICK.md)
- source: docs/DIAGNOSTIC_2026-07-30.md (authoritative current-state)
- approach: Apply diagnostic option 7 (`bindingOffsets.constantBufferOffset = 0`).
  Read FGIPass.cpp and confirm the binding offsets are already set to
  zero on the SRV layout AND the UAV layout. Per file evidence
  (FGIPass.cpp:347, :375), `SetBindingOffsets(0, 0, 0, 0)` is ALREADY
  applied to both layouts in v248 (2026-09-16). Therefore option 7 is
  NOT the fix — it's been in place for ~6 weeks. The actual fix candidate
  must be elsewhere. Re-rank the diagnostic's options against current code:
    - Option 1 (slangc dead-strip): unlikely; modes 20/21/22 use unique
      arithmetic that survives optimization.
    - Option 2 (image layout): addressed by v250 commitBarriers() at L869
      ("flush pending barriers before descriptor binds").
    - Option 3 (binding set dropped): unlikely; both sets create OK (per
      log "[v23-diag] SRV binding set created OK" patterns).
    - Option 4 (handle mismatch): definitively ruled out per repeated
      handle-id probes in DIAGNOSTIC.
    - Option 5 (spirv-cross reflect): NOT YET RUN — highest-value probe.
    - Option 6 (literal GBufferWorldPos[0,0] debug mode): NOT YET ADDED.
    - Option 7: APPLIED but did not fix (v248).

  Recommended approach: combine options 5 + 6. Add debug mode 23 that
  reads `GBufferWorldPos[int3(0,0,0)].rgb * 0.25 + 0.5` and a magic
  magenta sentinel if `!= 0`. Run spirv-cross --reflect on the
  GIPathTracing.spv in `Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/`
  (which is where the test data dir copy lives). Compare with the
  builder's binding layout description. If a mismatch is found, fix
  the HLSL `register()` declarations or the C++ `AddTextureSRV(N)`
  slot indices.
- diff_estimate: +15 / -5 lines in GIPathTracing.hlsl; +0 lines if reflect already matches
- skip_plan_review: no (the fix site depends on what the reflect probe shows)
- test_strategy: tester role #5 should add a unit test for the binding layout
  validation (similar to FBindingSetBuilder::ValidateAgainstLayout, which is
  already invoked at FGIPass.cpp:815). Existing log-gated validation is
  sufficient as a unit-level smoke test.
- risks:
  - spirv-cross binary may not be on the host PATH. If absent, fallback
    is nvrhi's `getDesc()` + manual layout/set comparison at log L797-812.
  - Adding debug mode 23 requires shader recompile (~0.6s with slangc).
  - The v22 split may itself be the problem — if the SRVBindingSet creates
    OK but the GI shader sees zero from t1/t2/t3, the SRVBindingSet may be
    binding to a SLOT that doesn't match the shader's register (e.g., a
    builder index drift from the AddMaterialTextures array insertion at
    L364-368 — the array is `slot=9, size=MaxMaterialTextures`, but does
    nvrhi consume 1 or `MaxMaterialTextures` slots in the binding set?).
    This is the highest-probability root cause given the v248 patch
    landed 6 weeks ago and SRV reads still return zero.
  - v22 split re-applied (comment L300-320) assumes the SRV binding set's
    descriptors and the layout's slots match — but if `MaxMaterialTextures`
    array consumes N descriptor slots and subsequent `SetTextureSRV(1)`/
    `SetTextureSRV(2)`/`SetTextureSRV(3)` collide with that range, the
    layout/set mismatch invariant at L815 should have fired
    (`HLVM_ENSURE(FBindingSetBuilder::ValidateAgainstLayout(...))`). The
    fact it didn't fire suggests the array insertion is between t8 and t9,
    but the SRV builder doesn't add any items at t9 itself — the array
    is added directly via `Builder.AddItem(MatTexArray)` at L367.

## Cross-reference to existing fixes

v22 split re-applied (v248, 2026-09-16): SRVBindingSet + UAVBindingSet
v250 (2026-10-08): commitBarriers() before descriptor binds
v182 (2026-??): gbPixel probe-position correction — per comment at L312-315,
   this is the fix that addressed the actual SRV-read-zero bug, NOT the
   binding layout itself.

If v182 fixed the issue, the diagnostic's mode 20/21/22 results from
2026-07-30 are STALE. The task is to:
1. Re-run HLVM_PT_DEBUG_MODE=20 with the current Debug binary
2. Confirm whether mode 20 now returns non-zero GBufferMaterial
3. If yes: bisect is complete; the v182 fix landed; nothing to patch
5. If no: proceed to spirv-cross reflect + add mode 23

This is the cheapest verification path. **No code patch required for
v1 of this plan — only verification runs.**

## Acceptance for v1
- [ ] Debug binary rebuild succeeds
- [ ] TestReSTIR_GI_Temporal.log timestamp advances past 2026-08-27
- [ ] Fresh dump group newer than `20260902_002258_*`
- [ ] `HLVM_PT_DEBUG_MODE=20 HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8` produces
      a fresh `gi_raw_frame8.png` whose `GBufferMaterial.Load(int3(p,0)).rgb`
      is non-zero (numpy: per-channel std > 0, multiple unique values)
- [ ] No Vulkan VUID/ERROR in fresh log
- [ ] validate_restir_gi.py passes the newest dump group

## Files this plan touches (predicted, may change after verification)
- Engine/Source/Runtime/Private/Renderer/Shader/GI/GIPathTracing.hlsl
  (potentially +5 for new debug mode 23)
- Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/GIPathTracing.hlsl
  (sync data-dir copy, same +5)
- Engine/Source/Runtime/Private/Renderer/GI/FGIPass.cpp
  (only if spirv-cross reflect reveals a binding slot mismatch)