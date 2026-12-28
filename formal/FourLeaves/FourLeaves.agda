{-# OPTIONS --cubical --safe #-}
module FourLeaves where

-- FOUR LEAVES FROM THE LESSER ARITHMETIC
-- Start here. The entire source is Cubical Agda. Only Agda builtins are
-- needed. Checked with Agda 2.6.4.3 in safe mode. From this directory run
--
--   agda --no-libraries --ignore-interfaces --safe --cubical -Werror FourLeaves.agda
--
-- Read Rosetta.gloss alongside Knowledge.lesson for the same key.
-- For the spoken argument use Knowledge.order.
-- For the exercise open Practice after reading Restatement.
-- For the reusable query use HashMap.find, HashMap.query and
-- HashMap.read-through-glue. A query returns a typed exercise, including
-- its forward map, negative map and twice-negated map. Its converse is
-- a type. Producing a term of that type is a separate task.
--
-- LEAF I     Board, Least and Seven. Execution, enumeration and bilinearity.
-- LEAF II    Core, Glue, Calendar and Numbering. Changing presentation.
-- LEAF III   Schools, Capacity and Coverage. Coupling and the sealed test.
-- LEAF IV    Selection, Recurrence and Restatement. What an examiner sees.
-- REGISTER   Knowledge, Rosetta, HashMap, Practice and SQLite.
--
-- A second reading is built in. Rosetta.signature checks the five
-- headings. Rosetta.instruction checks the first word at each date.
-- The dates also serve as bucket keys. The compositor uses them once.

open import Core
open import Glue
open import Calendar
open import Numbering
open import Schools
open import Knowledge
open import Rosetta
open import HashMap
open import Practice
open import SQLite public using (sqlite)
import Coverage
import Capacity as C
import Board
import Least
import Selection
import Recurrence
import Restatement
import Seven
open import Agda.Builtin.Int using (negsuc)
open import Agda.Builtin.Maybe using (just)

-- One verification through all the changes of presentation.
-- Address -> dated record -> printed square -> calendar -> determinant.
record Bill : Set₁ where
  field
    retrieve : (k : Key) →
      query (day (resolve (transport (ua storage) k))) ≡ just (lesson k)
    printed : transport (calendarPath 16) schedule ≡ mapVec clock register
    costed-once : det4 (transport (calendarPath 16) schedule) ≡ negsuc 17

paid : Bill
paid .Bill.retrieve = read-through-glue
paid .Bill.printed = printing ∙ sym printed-table
paid .Bill.costed-once = cong det4 (Bill.printed paid) ∙ bill

-- Worked whole-book reading. The first component is agreement of the
-- complete observational ledgers. The second gives a different answer
-- under a specific off-ledger test for every positive-length schedule.
two-readings : (n : Nat) →
  (Experiment.ledgerN (suc n) ≡ Experiment.ledgerS (suc n)) ×
  ((p : Plan (suc n)) →
    ¬ (Experiment.north (suc n) p ≡ Experiment.south (suc n) (alter (encode p))))
two-readings n = Experiment.joint (suc n) , intervention

-- The general bound specializes without executing a search over 5^16
-- tables. Rate.fraction holds the exact pair (hits, universe size).
school-bound : (m : Nat) (read : C.Fin m → Table 16)
  (send : C.Fin (size 16) → C.Fin m) → Coverage.Rate.numerator 16 m read send C.≤ m
school-bound m read send = Coverage.Rate.bound 16 m read send

-- Exercises for direct normalization at a small scale.
-- HashMap.lookup 52              gives nothing, despite five real collisions
-- HashMap.lookup 47              gives just k47
-- Numbering.compactIndex square  gives 87953341797, first digit least significant
-- Least.first-missing 3          gives 7. Board.ceiling 3 gives 16.
-- Do not expand unary rank on a large table or enumerate a large budget.
-- A proof of existence is not a performance prediction.
--
-- The index is disposable. From the repository root run
-- bash tools/four-leaves build
-- bash tools/four-leaves verify
-- The builder checks the full import closure before exporting SQLite.sqlite.
--
-- Example reads
-- SELECT day,forward,contrapositive,scope FROM rosetta ORDER BY position;
-- SELECT * FROM printed_square ORDER BY leaf;
-- SELECT * FROM stage ORDER BY level;
-- SELECT day FROM hash_map WHERE bucket=2 ORDER BY slot;
-- SELECT ancestor FROM prerequisites WHERE day=47 ORDER BY ancestor;
--
-- Prerequisites are suggested reading links. Agda imports and type
-- checking determine proof dependencies. The database is a generated
-- aid, outside the proof kernel. The integer statements avoid floating
-- point probabilities and do not assume that any sample was drawn.

-- A bounded numeric experiment for the command line. Both quantities
-- come from the Agda evaluators. The CLI limits exhaustive search to
-- budgets 0 through 3. The theorems accept an arbitrary natural number.
-- A comma-separated string keeps the JSON transport independent of Agda
-- pretty-printing conventions for lists and records.
gap-sample : Nat → String
gap-sample n = join (primShowNat n)
  (join (primShowNat (Board.ceiling n)) (primShowNat (Least.first-missing n)))
  where
    join : String → String → String
    join x y = x ++ ("," ++ y)
