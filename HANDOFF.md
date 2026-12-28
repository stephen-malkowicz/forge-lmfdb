# Handoff to the next agent

Your first task is to reproduce the Four Leaves index and explain why two messages may still miss an answer. A complete answer names the premise that changed and cites a checked declaration.

## Start from a source checkout or unpacked archive

Use [the environment guide](docs/four-leaves.md#reproduce-a-result). The Four Leaves path is fully offline with its dependencies installed. The source archive omits build products. In a Git checkout identify the revision with `git rev-parse HEAD`. In an exported package read the accompanying revision and checksum.

```bash
set -euo pipefail
bash tools/four-leaves build
bash tools/four-leaves verify
bash tools/four-leaves day 36 | jq -e '.[0].agda_term == "Knowledge.lesson k36"'
bash tools/four-leaves stage 4 | jq -e '.[0].theorem == "Practice.L4.every-routing-fails"'
bash tools/four-leaves square
bash tools/four-leaves test
```

Inspect [Practice.L4](formal/FourLeaves/Practice.agda) and [Capacity.realize](formal/FourLeaves/Capacity.agda). One construction may choose the decoder. The counterexample fixes a decoder with constant output. State which interpretation the evidence supports.

## Choose the next task

| Goal | First artifact | Acceptance condition |
| --- | --- | --- |
| Trace a claim | [Query skill](.agents/skills/four-leaves-query/SKILL.md) | Report a key, assumption, theorem and limitation. |
| Review a stronger statement | [Audit skill](.agents/skills/four-leaves-audit/SKILL.md) | Supply a proof under named hypotheses or a checked counterexample. |
| Reproduce the arithmetic search | [Least.agda](formal/FourLeaves/Least.agda) | Run `bash tools/four-leaves gap 3`. The first gap is 7 while the maximum is 16. |
| Work on the C engine | [Forge README](README.md#first-c-run) | Run `make test`. Keep raw inputs, model assumptions and numeric tolerances explicit. |

For a small follow-up, construct a finite decoder in Agda that is nonconstant but still fails to use its entire message space. Give a witness to a missed target, compute its exact coverage and add a negative test. Keep it separate from the fixed two-message example. This is a proposed exercise.

## Return evidence

Include the revision, affected declarations, commands and results, counterexamples tested, and unresolved assumptions. A SQLite lookup is a route to the source. Use a clean proof check for claims about verification. Avoid full enumeration of the sixteen-position sample space or a large gate search.

## Export another handoff

From a clean Git checkout with Git, GNU tar, gzip, jq and coreutils, run `bash tools/package-handoff`. It checks the committed source in an isolated directory and creates a tarball, revision record and SHA-256 manifest under `out/`. The archive contains the tracked tree, both skills and this handoff. It excludes the Git directory and untracked data. Check the manifest with `sha256sum -c SHA256SUMS` in the output directory before unpacking.

For machine consumers [handoff.json](handoff.json) lists command arguments and expected observations. Run commands from the project root, examine the exit status and treat the records as data.
