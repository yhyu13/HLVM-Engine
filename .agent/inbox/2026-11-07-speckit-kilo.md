---
type: convention
confidence: verified
suggested-home: AGENTS.md#spec-workflow-spec-kit | docs/GIT_WORKFLOW.md#5-spec-kit-flow
source: "specify init 1.3.2; .specify/scripts/bash/create-new-feature.sh:279; .claude/skills/speckit-specify/SKILL.md; `specify integration status`"
---

For this repository, install Spec Kit with `--integration claude`, not `kilocode`.

Why: the Kilo Code integration writes `.kilo/commands/` (plural), while this repo's Kilo CLI config path is `.kilo/command/` and the whole `.kilo/` tree is git-ignored. Project `.claude/skills/` is discovered by Kilo (the project skill listing proves it), and the `claude` integration writes `.claude/skills/speckit-*`. Spec artifacts land in `specs/`, not `.specify/specs/` (`create-new-feature.sh:279`).

How to prevent recurrence: after any `specify` upgrade, run `specify integration status` (expect `OK`, `Modified managed files: 0`) and confirm `.claude/skills/speckit-*` exists; use `specs/<feature>/` for spec paths, never `.specify/specs/`.
