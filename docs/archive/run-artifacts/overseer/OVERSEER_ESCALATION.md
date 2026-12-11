# Overseer Escalation — 2026-08-28

## Reason
EC-039: Declared-vs-actual toolset discrepancy.

The cron's profile declares `enabled_toolsets: ["terminal", "file"]`,
but every `terminal` invocation this tick was rejected by tirith with
`pending_approval: tirith:unknown`. This is the exact failure mode
documented in the 2026-07-26 HLVM-Engine incident (836 audit-trail
markers without actual verification work) — the cron is faithfully
following its prompt, but the prompt's promise of terminal access is
structurally false on this host under tirith.

## Impact on card t_7b79c010
The tick's acceptance criteria require running shell commands:
- Debug build of TestReSTIR_GI_Temporal (Build.sh --Target=...)
- execution with `HLVM_PT_DEBUG_MODE=20` env var
- validator run on newest dump group
- vision inspection of fresh display PNG

None of these are achievable through file tools alone. The cron
cannot independently verify the card's pass/fail this tick.

## Parent-session decision required
Pick one of:
- (a) Reconfigure the cron profile so terminal is granted (drop
      tirith blocking or set `enabled_toolsets: ["file"]` only
      and accept file-only operation).
- (b) Restructure the work so the per-tick verification does not
      need shell (e.g., have the worker write a "verified" marker
      file with evidence, and the cron only inspects that file).
- (c) Pause the cron and run the verification interactively from
      this session before resuming cron scheduling.

Until the parent acts, this cron can only OBSERVE — it will not
fabricate a verification result, will not auto-complete the card,
and will not auto-comment beyond flagging that verification is
deferred to the parent.

## Do NOT
- keep ticking through this expecting it to self-heal (it cannot
  rewrite its own enabled_toolsets).
- silently log "no findings" as if the board were healthy
  (this would be the EC-039 silent-degrade antipattern).
- auto-resolve the card via R-BY-6 — the card body
  `AUTO_RESOLVE_DO_NOT: yes` exempts it from auto-resolve anyway
  (EC-037, body-exemption safety net).
