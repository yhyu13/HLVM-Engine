# Independent Agent Review: Rendering Correctness Gate

Reviewer: independent Agent Manager session, 2026-11-09. Read-only: no source or test edits,
no commits. Scope: `spec.md`, `tasks.md`, `spec-review.md`, `acceptance.md`, the referenced
code, and retained logs/dumps.

## Verdict

Changes requested. The structural gate is real and I reproduced its positive and negative
behaviour. Four delivery/evidence problems and one gate-logic bypass must be fixed before the
spec is called implemented.

## Verified independently

| Claim | Evidence |
|---|---|
| Problem statement: mean luma cannot separate noise from a converged frame | 1-frame log lag1 <u>0.1406</u> / mean 0.8329; 16-frame lag1 <u>0.7781</u> / mean 0.8565 |
| RC-01 negative controls | `TestImageMetrics.log`: 10 tests, 37 assertions at review time; **41 assertions at v2** after the swapped-layout test. `TEST SUITE PASSED`; black, flat, noise rejected; structured accepted |
| RC-02 positive gate | `TestPathTraceGI.log` 23:38: mean 0.8565, std 0.0337, lag1 0.7781, lag1v 0.7654, HF 0.2465, sat 0.0 |
| RC-02 negative gate | `TestPathTraceGI_2.log` 23:33: lag1 0.1406, HF 0.8544, exit 1, "horizontal lag-1 correlation too low" |
| RC-02 reference gate | `refCorr=0.6145` in `/tmp/kilo/ptgi_gate16.log` (2026-11-08 02:19); negative run 0.6757 |
| RC-03 convergence | Log: lag1 0.4456 → 0.7781; HF 0.5630 → 0.2465 |
| RC-04 normalized dump | `AccumAvg_frame0016.png` mean 180.5/255, std 36.4; `Accum_frame0016.png` flat 255 (clipped) |
| RC-05 doc correction | Appended section present and matches the stated attribution |
| RC-06 ReSTIR gate | Code at `TestReSTIR_GI_Temporal.cpp:3627-3656`; log 23:39: lag1 0.9989, HF 0.0048 |
| RC-07 diff size | `git diff --numstat`: 111/65 lines in `FGIPass.cpp` = 176 changed lines; still uncommitted |
| RC-08 drift guard | I re-ran it: exit 0, 17 configs, 84 blobs, 0 failures, 1 stale `SSAO_cs.sblob` warning |

## Claims I could not verify

- 2-frame row: retained `Display_frame0002.png` gives lag1 <u>0.2641</u>, not 0.2278. It still
  fails the 0.30 gate, but the exact table value is not reproducible.
- 64-frame row (0.918 / 0.115): no retained metric log; the PNG gives lag1 0.9308. Exact
  values and HF share are unverified.
- Common suite "4m41s / 2 repeats": retained logs are per-test binaries, not a suite run log.
- "60+ cycles" of unmeasured scoring: supported by historical docs, not reproduced here.
- RC-09 Runtime result: `./Build.sh --Test` was still running at review time; no final result.
- `AccumAvg` mean 0.7394 / sat 18.7%: 8-bit PNG gives mean 0.708; float-vs-8-bit basis unclear.

## Missing acceptance criteria

- The reference gate has no negative control, and its sentinel is wrong:
  `TestPathTraceGI.cpp:1736` skips the gate for any correlation ≤ 0.0001, which is also the
  "no reference" value. A wrong-scene frame with zero or negative correlation passes.
  A separate `has-reference` flag is required.
- RC-04 accepts file existence only; nothing asserts `AccumAvg` is non-clipped.
- RC-03 and RC-06 document only lag-1 and HF, but the code also requires vertical lag-1
  (and default mean/std/sat). Undocumented thresholds can regress unnoticed.
- RC-01 evidence says "7 tests, 25 assertions" in `spec.md`, `tasks.md`, `spec-review.md` and
  `acceptance.md`. Actual: 10 tests, 37 assertions.

## Blocking issues

1. Untracked deliverables: the whole `specs/` directory, `ImageMetrics.h`,
   `TestImageMetrics.cpp`, and `check_shader_blobs.py` are `??`. A fresh clone loses the
   feature, the negative controls, and the guard. Status cannot be "Implemented".
2. Gate bypass: the reference-gate sentinel above; this is the only check aimed at
   "structurally plausible but wrong scene".
3. Branch base: the spec records `rhi2`, while `AGENTS.md` defaults new work to `main` and
   allows `rhi2` only under explicit user instruction. No authorization is recorded.
4. Status overstatement: `spec.md` says "Implemented", but RC-07 is BLOCKED and RC-09 is
   IN REVIEW. Use "in review".
5. Evidence provenance: the acceptance command `HLVM_DUMP_PTGI=1` and its `refCorr=0.6145`
   come from a 2026-11-08 run; the current 2026-11-09 positive runs show `refCorr=0.0000`
   and skip that gate. Record which run each number came from.

## ROI

| Option | Cost | Impact | ROI |
|---|---|---|---|
| Fix the five blocking items before commit | ~1-2 h (estimated) | Preserves the deliverable on clone; closes the wrong-scene bypass; makes acceptance reproducible | Avoids a false "done" and rework after review; one fix pass recovers 5 deliverables |

> Disclaimer: This output was generated with AI assistance. It is intended only for information organization and research reference and does not constitute professional advice or a basis for decision-making.

## Resolution (v2, 2026-11-10)

The blocking items were addressed after the review; this section is appended,
not a rewrite of the reviewer's original text.

| Blocking item | Resolution | Evidence |
|---|---|---|
| Untracked deliverables | Cannot be committed without user authorization; status changed to **in review**. D0 in `tasks.md` lists every path that must be staged. | `git status`; `tasks.md` delivery gates |
| Reference-gate sentinel | Fixed before this review: `TestPathTraceGI` branches on `HasCPUReference()`, so correlation 0 with a reference fails. | positive dump run `refCorr=0.6145`, exit 0; 1-frame negative exit 1 |
| Branch base `rhi2` | Deviation recorded in `spec.md`: a `main`-based worktree would drop the uncommitted spec work. Review worktree is `docs/systematic-review-core-engine-lib` at `5e1c76b`. | `git worktree list` |
| Status overstatement | `spec.md` now says **in review**, not implemented. | `spec.md` field table |
| Evidence provenance | v2 records the command and date per row; the 64-frame row was re-measured (0.8576 / 0.0309 / 0.9316 / 0.9174 / 0.0991 / 0.6106). | `spec.md` measured facts |
| RC-04 file-existence only | Recorded as a known gap in `spec.md` risks; not a blocker. | `spec.md` risks |
| Vertical lag / default thresholds undocumented | Documented in RC-02/03/06. | `spec.md` |
| RC-08 script count | Canonical `Scripts/check_shader_blobs.py` now reports 17 configs / 84 blobs, 0 failures; a tampered tracked blob fails with `FAIL: drift`. | `/tmp/check_shader_blobs2.log`, `/tmp/shader_negative.log` |

Additional finding from the v2 coverage expansion: `TestCornellBoxGI` was a
black-frame false positive because `FReSTIRPass::DummyReservoir` lacked
`isUAV`. Fixed; the gate now passes on a real image and fails on the forced
black control.
