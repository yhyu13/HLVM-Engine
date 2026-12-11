## Summary

<One sentence: what this slice does and why.>

Issue: #<N>
Slice: <k> of <m> — <slice name>
Depends on: #<PR> | none
Refs #<N>

## Evidence

<!-- Required. A PR without evidence stays draft. Command → exit code → key output line; artifacts need byte size or path. -->

- `<command>` → exit 0, <key output line>
- L4 (render changes only): frame dump / screenshot at `<path>`

## Risk / rollback

Risk: <what breaks if this is wrong>
Rollback: revert this squash commit on `main`; <data migration? shader blob compatibility?>

## Scope check

- [ ] diff stays inside this slice's in-scope paths
- [ ] no keys / user data / absolute machine paths
- [ ] no `Binary/`, `Build/`, `Testing/`, `*.log` or frame dumps
- [ ] no generated `CMakeLists.txt`
- [ ] every changed `.hlsl` has its rebuilt `.sblob` in the same diff
- [ ] `docs/COMPETITION_*` / `BUILD_RESULT_*` noise not included
- [ ] issue slice table updated (status is not left at `pending`)
- [ ] no Closes/Fixes/Resolves keyword
