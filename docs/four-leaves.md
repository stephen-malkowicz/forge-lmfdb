# Four Leaves

How much can an examiner infer from a complete set of records? A calendar and a square give a small example with an exact answer. The example also separates the cost of describing a program, searching for it and running it.

## Reproduce a result

Run from the repository root on Linux with Bash and GNU coreutils. The reference environment is Debian 13, Agda 2.6.4.3, jq 1.7 and the SQLite 3.46.1 CLI with `-safe` and `-json`. On that system the packages are `agda-bin jq sqlite3 make`. No Agda standard library, Python, GitHub credentials, live LMFDB access or C build is needed.

```sh
make leaves-check
make leaves-build
make leaves-verify
bash tools/four-leaves day 36
bash tools/four-leaves stage 4
bash tools/four-leaves deps 47
bash tools/four-leaves square
bash tools/four-leaves gap 3
make leaves-test
```

The four Make targets delegate to `bash tools/four-leaves check`, `build`, `verify` and `test`. The build includes a fresh proof check. Read commands emit JSON arrays. An absent day returns `[]`. Invalid arguments, a stale receipt or a failed proof check produce a nonzero exit status. The gap command checks the sources and computes directly in Agda. It works without SQLite.

## Follow one claim

Day 36 asks how many distinct correct answers one fixed decoder can deliver using *m* possible messages. Two different correct answers must come from different messages. Consequently the accepted set has at most *m* elements. On the uniform set of length-*n* squares the denominator is 5ⁿ. [Coverage.Rate.bound](../formal/FourLeaves/Coverage.agda) counts the numerator with an explicit listing and proves the integer inequality.

To see why a converse needs care, inspect [Practice.L4](../formal/FourLeaves/Practice.agda). Two messages suffice for two outputs if you can choose the decoder. A fixed constant decoder misses one output for every routing. At day 36, a budget violation refutes the joint premises. Assuming correctness still holds gives a duplicate target. Retaining distinctness and decidable equality gives an explicit miss.

## Read the square

The title and four headings begin with **FORGE**. The first words of the sixteen entries spell **READ THE DATES MOD V**. Reduce each day modulo five and read across the rows. These are exactly the four records of the `square` command.

| Leaf | Dates | Entries |
| --- | --- | --- |
| Of gifts | 2, 4, 6, 9 | 2, 4, 1, 4 |
| Regulations concerning the bell | 11, 14, 18, 22 | 1, 4, 3, 2 |
| Government of the two schools | 25, 27, 31, 36 | 0, 2, 1, 1 |
| Education of the examiner | 40, 42, 44, 47 | 0, 2, 4, 2 |

Each wait is one to five days. The same weekday requires a five-day wait. There are 152,587,890,625 legal schedules. Their coding is invertible. The determinant of the printed integer representatives is −18. The table has zero-based ordinal 87,953,341,797 when the first digit is least significant.

[Schools.Experiment.joint](../formal/FourLeaves/Schools.agda) aligns the two preparation orders using a common finite sample space. Every test of that ledger agrees. Seal a particular calendar before choosing the square and the first digit alone can supply a counterexample. The distinction depends on the permitted intervention.

## Run the arithmetic experiment

The registers start at zero and one. Each gate adds, multiplies or subtracts with truncation at zero. Both input ports can reuse any earlier register. Choosing the wires and selecting an output are free in this model.

| Gate budget | Maximum | First missing |
| --- | ---: | ---: |
| 0 | 1 | 2 |
| 1 | 2 | 3 |
| 2 | 4 | 5 |
| 3 | 16 | 7 |

[Board.sharp](../formal/FourLeaves/Board.agda) constructs the maximum. [Least.first-excluded](../formal/FourLeaves/Least.agda) rules out the first gap within budget. Since the predecessor is reachable, adding one shows that the gap costs exactly one additional gate. The exhaustive search to identify the gap has its own cost. The CLI bounds it at three gates. Use `Numbering.compactIndex` for the real square and avoid enumerating the full sample space.

## Proof map

All module links below refer to [formal/FourLeaves](../formal/FourLeaves/). Every lesson has a context, premise, conclusion and forward proof. The negative and twice-negative maps are computed from that proof. The converse has its own type.

| Modules | What to check |
| --- | --- |
| Core, Glue | Cubical paths, contractible fibers, the universe path and its computation rule |
| Calendar, Numbering, Schools | Gap bijection, ordinal round trips, observational coupling and intervention |
| Capacity, Coverage | Constructive collisions, actual distinct successes and counterexamples |
| Board, Least, Seven | Gate evaluation, the first omission and all 64 signed coefficients of the seven-product identity |
| Selection, Recurrence | Arbitrarily late successes and failures, recovery at a label, a countermodel at a new label |
| Restatement, Practice | Seven levels from basic contraposition through restrictions on observation |
| Knowledge, Rosetta, HashMap, SQLite | Proof-bearing lessons, date crosswalk, checked buckets and the derived query index |
| FourLeaves | Entry point, transported square, joint statement and bounded numerical experiment |

The recurrence countermodel assumes only a local recurrence. It gives no conclusion about globally constrained L-functions. The C pipeline processes measured data. An observation there does not become a theorem through an index join.

## Inspect or recover the index

The build checks a fresh copy, normalizes `SQLite.sqlite`, requires exactly one nonempty SQL string and builds a temporary database. It checks the schema version, integrity, foreign keys, counts and numerical fixtures before publication. The source and database hashes in `work/four-leaves/receipt.sha256` detect drift. The receipt is local and unsigned. Rebuild from a trusted checkout before relying on a copied index.

```sh
sqlite3 -readonly work/four-leaves/FourLeaves.sqlite \
  'SELECT day,anchor,scope FROM rosetta WHERE residue=2 ORDER BY slot;'
```

This bucket contains dates 2, 22, 27, 42 and 47. Date 52 misses. `prerequisites` contains reading suggestions. Agda imports govern type checking. If a build fails, inspect the first diagnostic and fix the source. Rebuild after an interruption between the database and receipt renames. Run a single writer per checkout.
