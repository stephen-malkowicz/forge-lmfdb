# Contribution requirements

The public project combines a C numerical engine and a Cubical Agda companion. Use a focused branch and a pull request into `main`. Keep commits small enough for the reviewer to replay independently. Explain changes in behavior, any new assumption and the smallest input exposing the issue.

## Required evidence

| Changed area | Checks to report |
| --- | --- |
| Agda, dated lessons, index or CLI | `make leaves-check`, `make leaves-build`, `make leaves-verify`, `make leaves-test` and a representative query |
| C reader, capture, arithmetic or knowledge-base adapter | `make test` and the relevant `make fuzz` and `make sanitize` checks. Record any missing dependency or unrun case. |
| Performance | Same input and precision before and after, compiler flags, machine limits, repetitions, elapsed time and memory. Separate cold setup from steady state. |
| Documentation, skills or handoff | Run the documented entry points from a clean directory, check relative paths and explain any skipped example. |

Run `git diff --check` on the changes. Keep generated databases, receipts, interfaces, object files and private captures out of Git. For new data, record the public source, acquisition method, normalization and redistribution terms. Never put credentials or private identifiers into commits, issue text or logs.

## Mathematical review

- Keep formal statements and witnesses in safe Cubical Agda. Import the module from the top-level checker. Exclude unsolved metas, new axioms, unchecked termination and foreign proof shortcuts.
- State which inputs are fixed, when choices are made, what precision is used and what is charged. Include a negative test or a small separating example for a stronger claim.
- Separate contraposition from reversing an arrow. Justify stability, decidability, witness selection or a section wherever the proof uses it.
- Update the typed lesson and its reading together. Explain changes to date order, the table, the index schema or a tested invariant. Preserve the distinction between a reading link and a proof dependency.
- Keep numerical claims tied to their exact data and error model. Record synthetic controls separately from observations.

## Review and merge

Review the full change against the current base. List blocking findings first, each with a reproducer and the affected path. Resolve those findings and rerun affected checks. Record the reviewed head revision, the tests that actually ran and residual limitations. Honor the repository's current merge rules. Verify the merged tree on `main` before reporting publication.
