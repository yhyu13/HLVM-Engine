# Dependency Bracing — defer the refactor, contain the impact

Dated 2026-12-11. Companion to `docs/DEPENDENCY_MANAGEMENT_ANALYSIS.md`. The
dependency refactor (baseline + overrides, overlay ports, upstream vcpkg) is
deferred. This document is the *brace*: the minimum guardrails so that a
deferred upgrade cannot silently break the active AI-native feature slices.

## What is now pinned

`Engine/Scripts/deps/deps.lock.json` records the known-good dependency state:

- vcpkg submodule commit + date + branch (`hlvm_0709_2025`)
- pycmake / pyarg / mcp-framework submodule commits
- NVRHI fork git tag (the tag embedded in `Runtime_cmake.py`)
- `x64-linux` triplet sha256
- generator-input sha256 (`Runtime_cmake.py`, `Common_cmake.py`, `cmakecpp.py`)
- bundled compiler path + version (Clang 17.0.6)
- binary-cache location and entry count

## The doctor

```bash
Engine/Scripts/deps/deps_doctor.sh            # verify; exit 0 = matches lock
Engine/Scripts/deps/deps_doctor.sh --update   # re-capture after an intentional change
```

Default mode is read-only and fast (it does not walk the 5.3 GB cache). It fails
with `DRIFT DETECTED` and exit 1 when any pinned value moved. Verified behaviour:
a tampered vcpkg commit produced exit 1; restoring the lock returned exit 0.

## Policy while the refactor is deferred

1. *No dependency change inside a feature slice.* The S1/S2/… worktrees must not
   touch submodule pointers, `*_cmake.py`, `vcpkg.json`, the triplet, or the NVRHI
   tag. A dependency change is its own slice with its own worktree and evidence.
2. *Never upgrade on `main` or `dev`.* Branch from `dev`, upgrade in a throwaway
   worktree, and merge only after a clean configure + L1 build on both modules.
3. *Run the doctor before and after.* Before starting dep-adjacent work, and
   after any `git submodule update` / `git pull`. If it fails, stop and identify
   the drift instead of rebuilding blindly.
4. *One package per attempt.* Even though the version is global today, change
   only one thing per branch so a failure is attributable.

## Rollback playbook (when an upgrade or a pull breaks the build)

```bash
# 1. Return submodules to the pinned commits
git submodule update --init --recursive
git -C Engine/Source/Dependency/vcpkg checkout <locked commit>
git -C Engine/Scripts/pycmake checkout <locked commit>

# 2. Regenerate and clean (ABI mismatch is the usual cause of "worked in cache, fails now")
./GenerateCMakeProjects.sh
./Build.sh --Config=Debug --Rebuild --Test

# 3. Confirm you are back
Engine/Scripts/deps/deps_doctor.sh
```

The 5.3 GB `~/.cache/vcpkg/archives` is the rollback accelerator: the pinned
commits hit cache, so recovery is a rebuild-from-cache, not a rebuild-from-source.
Do not delete it without capturing a new lock first.

## Intentional upgrade procedure (when one is actually needed)

1. Isolated worktree from `dev`; `Engine/Scripts/deps/deps_doctor.sh` first.
2. Make the smallest change (one port / one override / one NVRHI tag).
3. `./GenerateCMakeProjects.sh`, then L1 build Common and Runtime separately.
4. If it works, `deps_doctor.sh --update`, review the lock diff, commit the lock
   *with* the change. If it fails, abandon the worktree; `dev` is untouched.

## Triggers that end the deferral

Stop deferring and do the Me 2 refactor (see the analysis) when any of these fire:

- a security advisory/CVE affects a pinned port and no fork patch exists;
- a needed engine feature requires a newer port that the `hlvm` branch cannot carry;
- fork rebases keep conflicting in `ports/`/`versions/` (repeated SOP failures);
- a dependency bug blocks a Phase-1 slice with no local workaround;
- two unrelated upgrades need to land in the same window (the "combined crash"
  pattern) — that is the signal the global-version model has to go.

## What is still unprotected (known gaps)

- The generated `vcpkg.json` manifests are git-ignored, so the *resolved* package
  set is reproduced only by re-running vcpkg with the pinned submodule; it is not
  itself hashed. The doctor pins the inputs, not the resolved output.
- Per-build `vcpkg_installed` trees are large and duplicated; the doctor does not
  verify them, only the binary cache's presence.
- NVRHI is pinned by tag in `Runtime_cmake.py` and patched by
  `nvrhi-rhi2.patch`; the doctor catches a tag change but not a patch that no
  longer applies. A NVRHI bump still needs a manual patch-apply check.

## 2026-12-12 update — resolved-version lock added; baseline blocked

- **Resolved lock.** `Engine/Scripts/deps/deps_resolved.py` + `deps.resolved.json`
  now pin the *installed* package set (<u>178 packages</u>, parsed from
  `vcpkg_installed/vcpkg/status`). `deps_doctor.sh` verifies both the input lock
  and the resolved lock; a tampered versions file produces exit 1. This closes
  the "resolved output not hashed" gap above. Regenerate intentionally with
  `deps_resolved.py --update` after a real dependency change.
- **`builtin-baseline` is blocked.** A scratch-manifest `vcpkg install --dry-run`
  with `"builtin-baseline": "543dcb5..."` failed:
  `bitserializer@0.65 does not have required feature msgpack-archive needed by common`.
  Root cause: `ports/bitserializer` is **0.80** but `versions/baseline.json` still
  says **0.65** — the fork's versions DB is stale relative to its ports. So the
  quick Me-2 baseline cannot be adopted until the fork's `versions/` DB is
  updated, or until the repo moves to upstream vcpkg + `overlay-ports/`.
- **Next deps step (not done):** either (a) update the fork's
  `versions/baseline.json` + version entries for the ports it changed, or
  (b) the larger You-1 migration to upstream vcpkg with a small overlay for the
  patched ports. The resolved lock now makes either migration auditable.

## Verification protocol for a dependency change

Use this for any upgrade. It is what the 2026-12-12 drill exercised.

1. **Invariant (no change):** `Engine/Scripts/deps/deps_doctor.sh` exits 0 —
   input lock (`deps.lock.json`) and resolved lock (`deps.resolved.json`) both
   match.
2. **Detect a change:** after an intentional edit, the doctor must exit 1 with
   `[deps] DRIFT` / `[deps-resolved] DRIFT`. If it stays green, the change was
   not actually applied.
3. **Resolution dry-run:** stage the new port/version (e.g., an overlay from
   upstream) and run `vcpkg install --dry-run` on a scratch manifest. This shows
   the intended version before any build.
4. **Real build:** configure/build through `./Build.sh` with
   `VCPKG_OVERLAY_PORTS` set; do not build the whole registry.
5. **Tests:** the targeted test at `--TestRepeatNum=2`, then the full Common
   suite. Runtime changes also need the Runtime Debug sweep.
6. **No collateral:** diff `deps.resolved.json` before/after; only the intended
   package (and its real transitive dependents) may change.
7. **Accept:** `deps_resolved.py --update`, then doctor exits 0.
8. **Rollback:** if any step fails, remove the overlay/install tree and rebuild
   without it; the doctor must return to 0 before the change is abandoned.

## Upgrade drill 2026-12-12 — magic-enum 0.9.5 → 0.10.0 (correctly rejected)

- Overlay from `upstream/master` resolved in a scratch `vcpkg install --dry-run`:
  `magic-enum:x64-linux@0.10.0`.
- Real build with `VCPKG_OVERLAY_PORTS` failed:
  `Engine/Source/Common/Public/Definition/EnumDefinition.h:7:10: fatal error:
  'magic_enum.hpp' file not found`. Upstream 0.10.0 moved the header to
  `include/magic_enum/magic_enum.hpp`.
- The partial rollback left a mixed install tree (headers from 0.10.0, manifest
  reinstalled 0.9.5); the **resolved lock caught it**:
  `CHANGED magic-enum: lock=0.9.5 current=0.10.0`.
- Clean reinstall (`rm -rf Build/Debug/vcpkg_installed` then rebuild with no
  overlay) restored 0.9.5; `TestUtility` passed twice and the doctor is OK.
- Conclusion: the system correctly prevents a breaking upgrade from landing, and
  rollback is verifiable. To adopt magic-enum 0.10.0, first adapt the include to
  `magic_enum/magic_enum.hpp` (and check `magic_enum::` API use).
- Next safe upgrade candidates (available upstream): `zstd` 1.5.5→1.6.0,
  `sol2` 3.3.1→3.5.0. Run the same protocol.
