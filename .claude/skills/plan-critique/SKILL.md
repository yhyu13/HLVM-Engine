# Plan Critique Pattern

**Context**: Critique implementation plans before execution to catch errors early. Reduces rework and identifies missing components.

**When to Use**: Before starting any Vibe_Coding session, after reviewing a plan.md, or when migrating features from external sources (e.g., Donut).

---

## Overview

Plan critique is a structured review that examines:
- Technical correctness (shader syntax, API usage, bindings)
- Completeness (missing shaders, undefined structures)
- Architecture (phasing, dependencies, error handling)
- Risks (what could fail and how to mitigate)

---

## Critique Output Template

```markdown
# [Plan Title] Critique

## Overall Assessment
**Rating: X/10** - [Brief verdict]

---

## Critical Issues (Must Fix)
### [Issue Name]
[Description of the problem]

[Code snippet if applicable]
```

---

## Issue Classification

### Critical Issues (Rating ≤ 4)
- Missing shader types (no closest hit when needed)
- Undefined data structures (HitInfo, payloads)
- Shader syntax errors (missing braces, typos)
- Logic errors (shadow ray inverted)

### High Priority Issues (Rating 5-6)
- Missing API requirements (Vulkan extensions)
- Binding layout mismatches
- Unclear data flow (where does CameraPos come from?)
- No hit group specification

### Medium Priority Issues (Rating 7-8)
- Missing error handling strategy
- Undocumented edge cases
- Incomplete reference links

### Low Priority / Suggestions (Rating 9)
- Verification steps could be automated
- Minor clarity improvements
- Future extensibility notes

---

## Checklist by Plan Type

### RT Shadow Plans
- [ ] HitInfo/Payload struct defined
- [ ] Closest hit shader specified (even if empty)
- [ ] Shadow ray logic: hit = shadow or miss = shadow?
- [ ] Camera position source documented
- [ ] Vulkan extensions listed (VK_KHR_ray_tracing_pipeline, etc.)
- [ ] Hit group configuration explained
- [ ] Binding layout verified against NVRHI requirements

### Migration Plans (Donut → HLVM)
- [ ] All Donut bindings enumerated
- [ ] Consecutive vs sparse bindings noted
- [ ] Shift flags NOT used (per Donut pattern)
- [ ] Reference files listed with actual paths
- [ ] Phase approach: simple → complex

### GBuffer Plans
- [ ] MRT outputs defined (formats, order)
- [ ] Depth attachment handling (ClearDepthStencilAttachment)
- [ ] Render pass dependencies documented
- [ ] Blit/blend strategy specified

---

## Common Critique Targets

### Shader Code
| Issue | Why It Matters |
|-------|----------------|
| Missing closing braces | Compilation failure |
| Undefined structs | Compiler error |
| Wrong register bindings | Validation error |
| Inverted shadow logic | Wrong visual result |

### C++ Code
| Issue | Why It Matters |
|-------|----------------|
| Wrong binding offset | GPU validation error |
| Missing UpdateWorldTransform | Black screen |
| GExecutablePath misuse | Shader not found |
| Missing thread_done() | Memory leak |

### Architecture
| Issue | Why It Matters |
|-------|----------------|
| No error handling | Silent failures |
| Missing verification step | Bad build accepted |
| Wrong phasing | Complexity spike |

---

## Subfolder Convention

When dumping critique to a subfolder:

```
Vibe_Coding/<session>/<subfolder>/crush_critic/crush_critic.md
```

**Example**:
```
Vibe_Coding/20_RT_Shadow/claude_plan/crush_critic/crush_critic.md
```

---

## Risk Assessment Framework

| Risk Level | Criteria | Action |
|------------|----------|--------|
| **High** | Compiles but wrong result | Add verification step |
| **Medium** | May fail at integration | Add error handling |
| **Low** | Minor quality issue | Document for later |

---

## Success Criteria Template

```markdown
## Success Criteria

1. ✅ [Criteria 1 with checkbox]
2. ✅ [Criteria 2 with checkbox]
3. ⬜ [Unmet criteria]
```

---

## Example Critique (RT Shadow Plan)

### Critical Issues Found:
1. **HitInfo struct undefined** - Used in Miss shader but never declared
2. **Shadow logic inverted** - miss = shadowed, should be hit = shadowed
3. **CameraPos source unclear** - Not in constant buffer, not from dispatch

### High Priority:
4. **Vulkan extensions not listed** - Need VK_KHR_ray_tracing_pipeline
5. **No hit group specified** - Geometry won't connect to shaders
6. **"Forward" claim is wrong** - Plan describes screen-space ray tracing

### Recommended Fixes:
1. Define HitInfo before shader code
2. Clarify shadow ray semantics (hit vs miss)
3. Document CameraPos source
4. List required extensions
5. Add hit group explanation

---

## Quick Reference

| Plan Type | Key Questions |
|-----------|---------------|
| RT Shadow | Closest hit? HitInfo defined? Shadow logic correct? |
| GBuffer | MRT formats? Depth clear method? Render order? |
| Migration | Bindings consecutive? No shift flags? Reference files exist? |
| General | Error handling? Verification steps? Dependencies clear? |

---

## References

- `dual-agent-critique.md` - Self-review pattern
- `vulkan-ray-tracing-pipeline.md` - RT implementation details
- `nvrhi-api-integration.md` - NVRHI binding patterns
# Dual Agent Self-Critique Pattern

**Context**: This skill enables an agent to critique its own work through a structured Draft → Critique → Revise → Audit loop, catching errors before final output.

**When to Use**: Before completing any significant implementation, code change, or design decision.

---

## Core Pattern: Self-Critique Agent

### The Four-Phase Flow

```
Draft → Critique → Revise → Audit
```

Each phase has strict boundaries to prevent infinite loops and maintain quality.

### Phase 1: Draft (Generate)

Produce the initial response, code, or plan without self-criticism. Generate freely.

### Phase 2: Critique (Review Once)

Review the draft and produce a structured critique with:
- **Risks**: What could go wrong
- **Required Changes**: Specific, actionable items to fix

### Phase 3: Revise (Edit Only Listed Items)

Make changes ONLY to items listed in "required changes". Do not add new features or make unrelated changes.

### Phase 4: Audit (Verify)

Check that:
1. Revision stayed within required changes
2. No new facts or features were added
3. Quality improved

---

## Implementation for HLVM-Engine

### Self-Critique Prompt Template

Before finalizing any code, ask yourself:

```
## Self-Critique Check

**Draft Summary**: [What I produced]

**Risks**:
1. [Risk 1]
2. [Risk 2]

**Required Changes**:
1. [Change 1]
2. [Change 2]

**Did I stay within required changes?** [YES/NO]
**Quality improved?** [YES/NO]
```

### Dual Agent Review Pattern

When working alone, play two roles mentally:

**Agent A (Implementer)**: "I implemented X using approach Y because..."
**Agent B (Critic)**: "But approach Y has problem Z because..."
**Agent A**: "Fair point. Let me revise to address Z."

### Committee Review (For High-Risk Changes)

For significant changes, deploy multiple focused reviewers:

| Reviewer | Focus | Questions |
|----------|-------|-----------|
| Correctness | Does it work? | Edge cases, error handling, memory safety |
| Style | Does it fit HLVM? | Naming, patterns, conventions |
| Performance | Is it efficient? | Allocation, hot paths, threading |
| Security | Is it safe? | Input validation, resource cleanup |

---

## Code Review Specific Pattern

### Before Finalizing Code, Check:

```cpp
// CRITIQUE CHECKLIST for HLVM-Engine

// 1. Memory Safety
[ ] No memory leaks (MiMalloc2 thread_cleanup called?)
[ ] No use-after-free (shared_from_this on correct ownership?)
[ ] No double-delete (unique_ptr vs shared_ptr correct?)

// 2. NVRHI Correctness
[ ] bindingOffsets.constantBufferOffset = 0 set?
[ ] isConstantBuffer=true AND keepInitialState=true?
[ ] Depth clearing: ClearDepthStencilAttachment (not ClearDepthAttachment)?

// 3. Transform Hierarchy
[ ] UpdateWorldTransform() called after SetPosition/SetRotation/SetScale?
[ ] IsUpdating flag prevents infinite recursion?
[ ] Matrix copied before comparing (not reference)?

// 4. Logging
[ ] Using HLVM_LOG not HLVM_LOG_F?
[ ] Using spdlog::level::critical not 'crit'?

// 5. Build
[ ] Compiles without errors?
[ ] No new warnings?
[ ] Test passes?
```

### Red Flags That Need Critique

- Any `as any` or `@ts-ignore` → Flag for review
- Empty catch blocks → Flag for review
- Missing `thread_done()` on thread exit → Flag for review
- GExecutablePath used incorrectly → Flag for review

---

## Verified Reflection Pattern

For code tasks, verify through actual testing:

```
## Verified Reflection Loop

1. Write code
2. Run: ./Build.sh --Config=Debug --Target=<TestName> --Test
3. If fails:
   a. Run again to confirm
   b. Read error carefully
   c. Fix specific issue
   d. GOTO 2
4. If passes: Accept output
```

---

## Reflection Agent Template

When implementing complex features, use this reflection structure:

```python
class ReflectionResult:
    draft: str                    # Initial response
    critique: CritiqueResult      # Structured review
    revision: str                 # Improved response
    audit: AuditResult            # Verification

class CritiqueResult:
    risks: List[str]              # Potential issues
    required_changes: List[str]   # Must-fix items
    quality_score: int            # 1-10 rating

# Max iterations: 2 (critique + revise, then accept)
# Do NOT loop until perfect - one controlled revision only
```

---

## HLVM-Engine Specific Patterns

### Common Critique Targets

Based on project history, these areas commonly need critique:

1. **FNode Transform**: Did I call UpdateWorldTransform()?
2. **Matrix Operations**: Did I copy before comparing?
3. **Camera Setup**: Camera looks in -Z, is it positioned correctly?
4. **NVRHI Buffers**: Did I set both isConstantBuffer and keepInitialState?
5. **Shader Paths**: Using GExecutablePath correctly?

### Critique Before Committing

Always ask:
- Does this follow HLVM code style?
- Will this build on Linux (my environment)?
- Did I check the memory/journal for related learnings?
- Did I update documentation if needed?

---

## Quality Gates

Before accepting any output, verify:

| Gate | Criteria |
|------|----------|
| Correctness | Code compiles, tests pass, no validation errors |
| Style | Follows HLVM conventions (PascalCase, camelCase, UPPER_CASE macros) |
| Safety | No memory leaks, proper cleanup, thread-safe where needed |
| Documentation | Memory/journal updated with learnings |

---

## When to Use

**Use Self-Critique** for:
- New feature implementations
- Bug fixes requiring code changes
- Design decisions with multiple approaches
- Any output that affects production code

**Skip Self-Critique** for:
- Trivial one-line fixes
- Read-only exploration
- Quick questions with obvious answers

---

## References

- Self-Critique Agent Pattern: https://www.agentpatterns.tech/en/agent-patterns/self-critique-agent
- Reflection Pattern: https://hopx.ai/blog/ai-agents/reflection-pattern-self-correcting-ai/
- Committee Review Pattern: https://agentpatterns.ai/code-review/committee-review-pattern/
- HLVM-Engine Debugging Patterns: `.opencode/skills/hlvm-debugging-patterns.md`
---

# A/B Testing with #if 0 Macros for Crash Isolation

## Purpose
When a crash occurs during shutdown/destruction and the exact cause is unknown, use `#if 0` / `#if 1` macros to selectively disable code blocks. This allows systematic A/B testing to isolate the problematic code.

## Pattern

```cpp
// Wrap suspect code in #if blocks
#if 1 // Enable block A
void FRTShadowsGBufferPass::Render()
{
    // ... code that might be causing the crash ...
}
#endif

// Or use a single block with #if 0 to disable
#if 0 // DISABLED: suspect code
void FRTShadowsGBufferPass::Render()
{
    // This code is disabled
}
#endif
```

## Common Crash Locations to Disable

1. **Command list operations** - close, execute, clear states
2. **Resource destruction order** - textures, buffers, pipelines
3. **Binding cache clearing**
4. **Render pass shutdown sequence**
5. **Shader library destruction**
6. **Staging texture cleanup**

## Workflow

1. Identify suspect code blocks (usually in Shutdown() or Render())
2. Wrap each suspect block in `#if 0` / `#if 1`
3. Rebuild and test
4. Binary search: disable half, enable half, find which half crashes
5. Repeat until crash is isolated to specific operation

## Example - Isolating Shutdown Crash

```cpp
void FRTShadowsGBufferPass::Shutdown()
{
#if 1
    HLVM_LOG(LogTest, info, TXT("FRTShadowsGBufferPass::Shutdown"));
#endif

#if 1 // Suspect: binding cache clear
    BindingCache.Clear();
#endif

#if 1 // Suspect: command list release
    CommandList = nullptr;
#endif

#if 1 // Suspect: RT resources
    RTBindingLayout = nullptr;
    ShaderTable = nullptr;
    RTPipeline = nullptr;
#endif

    // ... more items ...
}
```

## Shader A/B Testing

For shader crashes, use separate shader files or entry point guards:

```hlsl
// In shader code
#if 0 // DISABLED: shadow ray logic
if (inShadow) {
    // ... potentially problematic code ...
}
#endif
```

## Build and Test After Each Change

```bash
./Engine/Source/Runtime/Build.sh --Config=Debug --Target=TestRTShadowsGBuffer --Test
```

## Success Criteria
- Test passes with a certain block disabled = that block contains the crash
- Test fails even with all blocks enabled = crash is in destruction order
- Test passes with all blocks disabled = crash is in something only enabled at runtime

---

