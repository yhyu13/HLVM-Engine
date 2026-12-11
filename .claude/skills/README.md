# HLVM-Engine Agent Skills

This directory is tracked (`.claude/*` is ignored, `!.claude/skills/` re-includes this tree). Skills are project content: they survive a fresh clone and are reviewed like code.

## Project-native skills

| Skill | Use |
|---|---|
| `vulkan-rhi` | Vulkan RHI implementation patterns |
| `hlvm-debug-workflow` | Engine debugging workflow, FNode/shared_from_this/path traps |
| `imgui-integration` | ImGui + NVRHI integration |
| `asset-manager` | Asset loading and lifetime |
| `plan-critique` | Critique a plan before execution |
| `md-to-html-vibe-folders` | Compile Markdown folders into a browsable HTML site |

## Workflow skills

| Skill | Use |
|---|---|
| `prompt-pro` | Turn a rough request into an executable brief |
| `skill-distill` | Decide what to distil after a unit of work |
| `truth-seeking-research` | Facts, citations, quantified claims |
| `systematic-debugging` | Root cause before fixes |
| `verification-before-completion` | Evidence before claiming done |
| `using-git-worktrees` | Isolate work in a worktree |
| `resolving-merge-conflicts` | Resolve an in-progress merge/rebase |
| `code-review` | Two-axis review (standards + spec) since a fixed point |
| `to-spec` | Turn the current conversation into a spec/issue |
| `to-tickets` | Break a spec into tracer-bullet tickets with blocking edges |

## Spec Kit skills (managed)

`speckit-constitution`, `speckit-specify`, `speckit-clarify`, `speckit-plan`, `speckit-tasks`, `speckit-analyze`, `speckit-checklist`, `speckit-implement`, `speckit-converge`.

Installed by `specify init --integration claude` (Spec Kit 1.3.2). Do not hand-edit these; refresh with:

```bash
specify integration upgrade claude
```

Artifacts live in `specs/`; machine-local state lives in `.specify/` (partly git-ignored).

## Legacy

`git-historian.md` is a loose skill file kept for history; it is not part of the table above.
