# Working on Forge LMFDB

Start with [HANDOFF.md](HANDOFF.md) for an offline acceptance task. Follow [CONTRIBUTION.md](CONTRIBUTION.md) for review and testing. If a runner does not discover local skills automatically, read the relevant file directly.

- [Query Four Leaves](.agents/skills/four-leaves-query/SKILL.md) for a dated entry, exercise or dependency walk.
- [Audit Four Leaves](.agents/skills/four-leaves-audit/SKILL.md) for a proof change, stronger interpretation or failed implication.

## Boundaries

The C CLI reads archived observations and generated controls. The Four Leaves CLI checks Cubical Agda and queries its generated index. Keep those evidence types separate. Use one checkout per writer. Use the checked-in fixtures for offline work. Live collection is a separate operation.

The formal entry point is `formal/FourLeaves/FourLeaves.agda`. Preserve `--safe --cubical` and warnings as errors. Work in Agda for mathematical content and use the shell for orchestration. Edit `Rosetta.agda` or `Knowledge.agda` for content, then regenerate. Files in `work/` are disposable.

Check the current branch and diff before editing. Preserve unrelated changes. Report the command, exit status, revision and scope of results. Separate verified facts, experiments and open conjectures. Follow the active user's authorization for changes to GitHub.
