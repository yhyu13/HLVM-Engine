# v249 Mode Report — operator fills in after running `v249-recipe.sh`

**Run timestamp**: <YYYY-MM-DD HH:MM:SS>
**v243-recipe.sh exit code**: <0 / 10 / 11 / 12 / 30 / 50>
**Build artifacts**: <Debug binary path>, <Release binary path>
**Freshest dump group**: <Engine/Source/Runtime/Test/TestReSTIR_GI_Temporal_Data/dumps/YYYYMMDD_HHMMSS_*>

## Mode-by-mode pixel-statistics (from verify_v243.py output)

| Mode | Probe target | Expected | Actual mean RGB | Actual std | Actual unique/channel | Verdict |
|------|---------------|----------|------------------|------------|------------------------|---------|
| 20 | GBufferMaterial SRV read | non-zero spatial variance | <paste> | <paste> | <paste> | PASS/FAIL |
| 21 | GBufferNormal SRV read | non-zero spatial variance | <paste> | <paste> | <paste> | PASS/FAIL |
| 22 | GBufferWorldPos SRV read | non-zero spatial variance | <paste> | <paste> | <paste> | PASS/FAIL |
| 30 | GBufferMaterial sentinel | non-zero constant read | <paste> | <paste> | <paste> | PASS/FAIL |
| 31 | GBufferNormal sentinel | non-zero constant read | <paste> | <paste> | <paste> | PASS/FAIL |

## Validator output (validate_restir_gi.py)

| Check | Threshold | Actual | Verdict |
|-------|-----------|--------|---------|
| Black-pixel ratio | < 5% | <paste> | PASS/FAIL |
| Color variance | > floor | <paste> | PASS/FAIL |
| Temporal stability | < ceiling | <paste> | PASS/FAIL |
| Cell variance | > floor | <paste> | PASS/FAIL |

## Display vision (operator-side)

Open `dumps/YYYYMMDD_HHMMSS_*_display_frame*.png`:
- Recognizable Sponza geometry? <yes / no>
- Sane exposure? <yes / no — describe>
- Color balance correct? <yes / no — describe>

## Log scan

| Pattern | Expected | Actual count |
|---------|----------|--------------|
| `VUID` | 0 | <paste> |
| `VK_ERROR` | 0 | <paste> |
| `FATAL` | 0 | <paste> |
| `Invalidate` | 0 | <paste> |
| `Device lost` | 0 | <paste> |
| `CommandList.*error` | 0 | <paste> |

## Pre-flight finding (only if exit 50)

The 2026-08-16 v22 revert commit message:
```
<paste the relevant lines from `git log -p --follow FGIPass.cpp`>
```

Did the revert reasoning name a binding-broken bug NOT addressed by v140/v182/v210?
<yes / no — explain>

## Operator decision

| Outcome | Next action |
|---------|-------------|
| All modes PASS + validator PASS + display vision OK + 0 log errors | v249 closes ALL_KEEP; binding-fix verified at runtime |
| Mode 20 fails (exit 10) | v250 = image layout transition fix (hypothesis 2) |
| Other modes fail | v250 = per-mode investigation |
| Pre-flight found unaddressed binding-broken bug (exit 50) | operator-decision; possibly revert v248 |