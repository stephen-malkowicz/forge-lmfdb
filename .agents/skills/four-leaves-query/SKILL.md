---
name: four-leaves-query
description: Use when looking up a Four Leaves day, exercise, reading dependency, or printed square and tracing the result to its Cubical Agda source.
---

# Look up a Four Leaves claim

Run commands from the repository root. On a fresh checkout or after a source change, run `bash tools/four-leaves build`. Run `bash tools/four-leaves verify` before relying on the index. If either step fails, report the failure and inspect the sources directly. An existing database could be stale.

## Choose the narrowest query

Each read command emits a JSON array. Check the exit status before interpreting the rows.

| Question | Command | What to inspect |
| --- | --- | --- |
| What does the almanac establish? | `bash tools/four-leaves day 36` | One lesson with its premises, contrapositive and scope |
| Does the converse hold? | `bash tools/four-leaves stage 4` | The fixed-decoder counterexample and its boundary |
| What should I read before the examiner? | `bash tools/four-leaves deps 47` | Suggested prior readings. Use Agda imports for proof dependencies. |
| Which numbers were printed? | `bash tools/four-leaves square` | Four rows in leaf order. Read cells a through d. |

Use the date as the lesson key. Dates 2, 22, 27, 42 and 47 share a hash bucket. An absent date such as 52 supplies no lesson, even though it hashes to the same bucket.

## Follow the proof

1. Find the returned `agda_term` in `formal/FourLeaves/Knowledge.agda` and the matching `gloss` in `Rosetta.agda` in that directory.
2. Open the declaration named by `anchor`. For day 36, compare `Knowledge.Limit.count` with `Coverage.Rate.bound`. The first counts distinct correctly decoded targets. The second bounds the actual success count over all tables.
3. Return the day, named declaration, exact claim and one limitation. Distinguish index lookup from a fresh proof check. For a verification request, run `bash tools/four-leaves check` and report its result.

The generated database at `work/four-leaves/FourLeaves.sqlite` is disposable. Correct source data in Agda and regenerate it. For the 16-cell square use `Numbering.compactIndex`. Avoid expanding its unary rank or enumerating all tables.
