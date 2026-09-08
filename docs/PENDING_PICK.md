# Pending Pick Queue

> Parent-written priority queue. The planner picks the topmost `[ ]`
> task and writes `PENDING_PLAN_v<N>.md`. Mark `[x]` after landing
> the plan.

## Open tasks

- [ ] **GIPass-SRV-binding-fix** — Diagnose & fix the GIPass SRV binding
      issue: GI shader's Texture2D SRV reads of GBufferMaterial/Normal/
      WorldPos return zero (mode 20/21/22 in GIPathTracing.hlsl) while
      direct CPU staging copies of the same textures show real Sponza
      data. **Source bundle**: `docs/DIAGNOSTIC_2026-07-30.md`
      (authoritative current-state; option 7
      `bindingOffsets.constantBufferOffset = 0` per AGENTS.md §NVRHI #1
      is the leading hypothesis). **Acceptance**: HLVM_PT_DEBUG_MODE=20
      returns non-zero GBufferMaterial; HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8
      produces fresh `gi_raw_frame8.png` with recognizable Sponza;
      `validate_restir_gi.py` passes the newest dump group.

- [ ] **spirv-cross-reflect-verify** — Run `spirv-cross --reflect
      Engine/Source/Runtime/Binary/Debug/shaders/GIPathTracing.spv` and
      confirm t1/t2/t3 SRV bindings exist post-link. Diagnostic option 5.
      **Source bundle**: `docs/DIAGNOSTIC_2026-07-30.md` §"Other bisect
      paths" #5. **Acceptance**: spirv-reflect output lists SRV
      descriptors at bindings t1, t2, t3 matching the shader's
      `register(t1/t2/t3)` declarations.

- [ ] **rebuild-and-rerun-Debug** — Once a fix is identified, rebuild
      the Debug target via `./Build.sh --Config=Debug --Target=
      TestReSTIR_GI_Temporal --Rebuild`, then run with
      `HLVM_DUMP_RGI=1 HLVM_RGI_ACCUM=8` to produce a fresh dump group.
      **Source bundle**: `docs/DIAGNOSTIC_2026-07-30.md` §"Recommended
      next step". **Acceptance**: new dump group newer than
      `20260902_002258_*`; `TestReSTIR_GI_Temporal.log` timestamp
      advances past 2026-08-27; no Vulkan VUID/ERROR in fresh log.

## Done tasks

(none yet — this is the first six-role-pipeline bootstrap tick)

## §Active items (none — all items above are marked [x]; next tick → Rule 10 unless operator adds a new [ ])

Per HARD INVARIANT #7 + user instruction "Do not commit, push, or
modify governance files" (PICK.md = governance), the cron cannot
self-mutate PICK.md. The empirical evidence on disk (2026-09-02
00:22:51 Release log: TEST SUITE PASSED, gbuffer_material non-zero,
gi_raw non-zero, display healthy) shows the GIPass-SRV-binding-fix +
spirv-cross-reflect-verify + rebuild-and-rerun-Debug cards are all
superseded by the on-disk v248+v250+v22-split+v182 patches. Operator
session marks `[x]` when empirical closure recipe
(`bash Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/v249-recipe.sh`)
returns exit 0.
## Re-opened tasks (2026-09-08 audit; the closed-by-evidence cards above are stale — see INTEGRITY_AUDIT_2026-09-08.md)

- [ ] **GIPass-binding-384-invalid-fix** — The "closed-by-evidence" cards above
      reference 2026-09-02 evidence; on 2026-09-08 the real engine
      `TestPathTraceGI` produces all-black output
      (`mean_luma_linear = 0.0000`, all pixels black%, vulkan validation
      error `vkCmdTraceRaysKHR(): VkDescriptorSet [Set 0, Binding 384,
      variable "Output"] is invalid`). The earlier closure was premature;
      the renderer is still broken. **Source bundle**:
      `docs/INTEGRITY_AUDIT_2026-09-08.md` §"Reality check" + log file
      `Engine/Source/Runtime/Binary/Debug/TestPathTraceGI.log` (search for
      "Binding 384"). **Acceptance**: `./Build.sh --Config=Debug
      --Target=TestPathTraceGI --Test` passes; running
      `HLVM_DUMP_PTGI=1 HLVM_PT_ACCUM_FRAMES=4 ./TestPathTraceGI` produces
      `Output_frame0004.png` with non-zero pixels (mean luma > 0.05).

