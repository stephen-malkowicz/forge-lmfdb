{-# OPTIONS --cubical --safe #-}
module Practice where

-- The worked exercise. Read one type at a time, cover its defining
-- term and construct an inhabitant. Then compare terms. Every solution
-- is a new use of the rule at the indicated level.
open import Core
open import Calendar
open import Numbering
open import Schools
open import Restatement
open import Knowledge
open import Rosetta
import Capacity as C
import Recurrence as R
import Board as B
import Least as G
import Selection as S

-- 0. Write the contrapositive of a given proof. Iterate it. Restore the
-- original conclusion from the negative reading ONLY where stable.
module L0 (k : Key) (x : Context (lesson k)) where
  A = Given (lesson k) x
  D = Result (lesson k) x
  forward-reading : A → D
  forward-reading = forward (lesson k) x
  back : ¬ D → ¬ A
  back = cp forward-reading
  twice-back : ¬ (¬ A) → ¬ (¬ D)
  twice-back = cp back
  restore : C.Decision D → (¬ D → ¬ A) → A → D
  restore d = recover-positive (decidable-stable d)

-- 1. A disagreement of detector outputs does not need a detector inverse.
-- A disagreement of plans does need injectivity to infer unequal tables.
module L1 {n : Nat} (p q : Plan n) where
  push : ¬ (p ≡ q) → ¬ (encode p ≡ encode q)
  push = other-direction {p = p} {q}
  pull : ¬ (encode p ≡ encode q) → ¬ (p ≡ q)
  pull = read-refutation {p = p} {q}

-- 2. Name the extra premise that allows one to assign blame.
module L2 (z : Limit) where
  open Limit z
  valid-and-unique : ¬ Enough → ¬ Acceptance
  valid-and-unique = negative (lesson k36) z
  bad-decoder : ¬ Enough → C.Injective wanted →
                ¬ (C.Correct {k} {m} wanted produce select)
  bad-decoder ne distinct ok = valid-and-unique ne (distinct , ok)
  duplicated : m C.< k → C.Correct {k} {m} wanted produce select → C.Collision {k} wanted
  duplicated = Budget.duplicate {k} {m} wanted produce select

-- 3. Refute an earlier assertion through two intermediate identifications.
-- The role of the common date vector is explicit. The printed matrix is
-- read independently from the card text and the prescribed waits.
module L3 where
  open import Agda.Builtin.Int using (negsuc)
  refute-dates : ¬ (det4 (mapVec clock register) ≡ negsuc 17) → ¬ (register ≡ dates)
  refute-dates =
    backward (cong (mapVec clock)) (cong det4) (λ p → p ∙ determinant)
  refute-waits : ¬ (det4 (mapVec clock register) ≡ negsuc 17) →
                 ¬ (register ≡ datesFrom 0 schedule)
  refute-waits no e = refute-dates no (e ∙ dates-agree)

-- 4. Capacity is attainable if one can choose the decoder. It does not
-- certify a particular decoder. The same two-message budget admits both.
module L4 where
  open C.Examples using (two; tight)
  enough : 2 C.≤ 2
  enough = C.s≤s (C.s≤s C.z≤n)
  freely-chosen : C.Plan two 2
  freely-chosen = tight
  fixed : C.Fin 2 → C.Fin 2
  fixed _ = C.fz
  every-routing-fails : (send : C.Fin 2 → C.Fin 2) →
                        ¬ (C.Correct {2} {2} two fixed send)
  every-routing-fails send ok = C.zero≠step (ok (C.fs C.fz))

-- 5. Compare the locations of the quantifiers. A single counterexample
-- refutes a universal statement. A cofinal family refutes a tail.
module L5 where
  per-target : (t : Table 16) → Σ (Plan 16) (λ p → encode p ≡ t)
  per-target = Experiment.retrospective 16
  fixed-before-target : ¬ (Σ (Plan 16) (λ p → (t : Table 16) → encode p ≡ t))
  fixed-before-target = no-seal 15
  changing-rule : (n : Nat) → Σ Bool (λ r → S.Hit r n)
  changing-rule = S.pointwise
  cofinal-both : (r : Bool) → S.Unbounded (S.Hit r) × S.Unbounded (S.Failure (S.Hit r))
  cofinal-both r = S.wins r , S.losses r
  no-single-tail : ¬ (Σ Bool (λ r → S.Eventually (S.Hit r)))
  no-single-tail = S.no-fixed-tail

-- 6. Make the examiner pay for what the examiner can see. The two
-- model families have equal public histories. The desired quantity
-- is different, so no function on that history supplies it uniformly.
module L6 where
  denied : (n : Nat) → ¬ R.Predictor n
  denied = archive-obstruction
  -- Enriching the observation changes the decision problem.
  revealed : (n : Nat) →
    Examiner.Solver (λ f → R.archive f , R.hidden f (suc n)) (λ f → R.hidden f (suc n))
  revealed n = snd , λ _ → refl
  -- The first omission is a different examination. A search can
  -- designate it, yet no arrangement inside the budget can emit it.
  exact-gap : (s : Nat) → G.Produces (suc s) (G.first-missing s) ×
                          (¬ G.Produces s (G.first-missing s))
  exact-gap s = G.first-next s , λ hit → G.first-excluded (le s) (fst hit) (snd hit)
    where
    le : (n : Nat) → n C.≤ n
    le zero = C.z≤n
    le (suc n) = C.s≤s (le n)

-- These are also the rows exported to the exercise index.
record Stage : Set where
  constructor stage
  field
    title question answer guard source : String
open Stage public

stages : Vec Stage 7
stages =
  stage "Negate" "What follows after twice reversing a proof?"
    "A map from double-negated premise to double-negated result."
    "Recover a positive result only with stability." "Practice.L0.restore" ∷ᵥ
  stage "Reflect" "Why does disagreement travel in both directions here?"
    "Use congruence once and the explicit calendar inverse once."
    "A general function can collapse different arguments." "Practice.L1.push" ∷ᵥ
  stage "Separate premises" "What does a budget violation refute?"
    "The conjunction. With correctness retained, extract a duplicate."
    "The bare refutation does not select the failed premise." "Practice.L2.duplicated" ∷ᵥ
  stage "Trace dependencies" "How would a bad determinant propagate?"
    "Pull the contradiction back along the clock and date identifications."
    "A matching determinant alone cannot reconstruct a date." "Practice.L3.refute-waits" ∷ᵥ
  stage "Test the converse" "Does sufficient space validate a fixed decoder?"
    "Two answers fit two messages, yet a constant decoder fails on one."
    "Allowing a different decoder changes the quantifier." "Practice.L4.every-routing-fails" ∷ᵥ
  stage "Move the quantifier" "Is a win past every threshold an eventual guarantee?"
    "No. Both constant rules win and lose in every consecutive pair."
    "Do not extract a threshold from an arbitrary negation." "Practice.L5.cofinal-both" ∷ᵥ
  stage "Restrict the examiner" "What rules out reconstruction from public history?"
    "Two equal records with incompatible required answers."
    "Supplying the missing coordinate is a new experiment." "Practice.L6.denied" ∷ᵥ ε
