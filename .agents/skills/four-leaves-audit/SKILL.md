---
name: four-leaves-audit
description: Use when reviewing changes to Four Leaves proofs, testing a claimed converse, or checking constructive contrapositives, quantifiers and witness requirements.
---

# Audit a Four Leaves proof

Work from the repository root. Read the relevant change and `formal/FourLeaves/FourLeaves.agda`. Keep mathematical claims and their proof terms in safe Cubical Agda.

## Recover the claim

1. Identify the key in `formal/FourLeaves/Knowledge.agda`. Write down `Context`, `Given`, `Result` and the order of the quantifiers. Record which inputs and choices are fixed.
2. Compare the actual `forward` term with the wording in `Rosetta.agda`. For `A → B`, derive `¬ B → ¬ A` via `Restatement.cp`. The converse `B → A` needs another proof. A second contraposition yields `¬¬ A → ¬¬ B`. Identify stability of the result before removing a double negation.
3. Follow the closest worked case in `Practice.agda`. Try to falsify any stronger reading with a small witness.

| Claim under review | Decisive check |
| --- | --- |
| Too few messages, day 36 | `Practice.L2` refutes the conjunction. Keep correctness to extract a duplicate. Keep distinctness and decidable target equality to extract a specific miss via `Restatement.Budget.exhibit`. |
| Enough messages, day 36 | `Practice.L4` gives two messages and two answers. A constant decoder still fails for every routing. |
| Late successes, day 40 | `Practice.L5.cofinal-both` supplies arbitrarily late wins and losses for each fixed rule. |
| Identical ledgers, days 27 and 31 | `FourLeaves.two-readings` combines observational equality with a separating intervention at every positive length. Ledger equality alone cannot establish causal identity. |
| The first omission, day 44 | `Practice.L6.exact-gap` counts construction gates. Run `bash tools/four-leaves gap 3` to distinguish the maximum 16 from the first omission 7. The examiner's search has a separate cost. |

## Verify and report

Run `bash tools/four-leaves check` and `bash tools/four-leaves test`. For changes to lessons or projections, also run `bash tools/four-leaves build` and `bash tools/four-leaves verify`, then inspect the affected day or stage. Check each exit status.

Report findings in severity order with the file, declaration, failed implication and smallest reproducer. State which checks passed or were skipped. A clean run covers the formal statements in scope. Review any stronger prose separately.
