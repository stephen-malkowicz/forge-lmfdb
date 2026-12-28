{-# OPTIONS --cubical --safe #-}
module Restatement where

open import Core
open import Glue
open import Calendar
open import Schools
open import Selection using (Unbounded; Eventually; Failure; exclude-tail)
import Capacity as C
import Recurrence as R

-- Exercises are solved transformations. Their inputs are the assumptions
-- one must supply. Empty type is refutation, and a Sigma supplies a witness.
-- No excluded middle, choice, proof irrelevance or general DNE is imported.

-- L0. Pull a refutation against an arrow. Two such steps act on double
-- negations. Returning to the original conclusion needs stability there.
cp : {A B : Set} → (A → B) → ¬ B → ¬ A
cp f nb a = nb (f a)

twice : {A B : Set} → (A → B) → ¬ (¬ A) → ¬ (¬ B)
twice f = cp (cp f)

Stable : Set → Set
Stable B = ¬ (¬ B) → B

recover-positive : {A B : Set} → Stable B → (¬ B → ¬ A) → A → B
recover-positive stable backwards a = stable (λ nb → backwards nb a)

decidable-stable : {B : Set} → C.Decision B → Stable B
decidable-stable (C.yes b) _ = b
decidable-stable (C.no nb) nnb with nnb nb
... | ()

-- A valid forward arrow need not reverse. Taking A empty and B = Nat
-- refutes both the unrestricted converse and the inverse.
no-converse : ((A B : Set) → (A → B) → B → A) → ⊥
no-converse rev = rev ⊥ Nat (λ ()) 0

no-inverse : ((A B : Set) → (A → B) → ¬ A → ¬ B) → ⊥
no-inverse inv = inv ⊥ Nat (λ ()) (λ x → x) 0

-- L1. The first arrow is reversible here because the calendar has an
-- explicit inverse. This is additional data, independent of cp.
read-refutation : {n : Nat} {p q : Plan n} →
                   ¬ (encode p ≡ encode q) → ¬ (p ≡ q)
read-refutation = cp (cong encode)

reflect : {n : Nat} {p q : Plan n} → encode p ≡ encode q → p ≡ q
reflect {p = p} {q} h = sym (decode-encode p) ∙ cong decode h ∙ decode-encode q

other-direction : {n : Nat} {p q : Plan n} →
                   ¬ (p ≡ q) → ¬ (encode p ≡ encode q)
other-direction {p = p} {q} = cp (reflect {p = p} {q})

-- A predicate travels with the actual glued reading. An excluded
-- reading is excluded at the same plan, across both presentations.
transfer : {A B : Set} (e : A ≃ B) (P : B → Set) (x : A) →
           P (transport (ua e) x) → P (fst e x)
transfer e P x = transport (cong P (β e x))

exclude-reading : {A B : Set} (e : A ≃ B) (P : B → Set) (x : A) →
                  ¬ P (fst e x) → ¬ P (transport (ua e) x)
exclude-reading e P x = cp (transfer e P x)

-- L2. Multiple premises fail jointly. One can identify the failed side
-- if the other premise is supplied. A decision also gives a tagged side.
data Either (A B : Set) : Set where
  first : A → Either A B
  second : B → Either A B

joint-failure : {A B D : Set} → (A → B → D) → ¬ D → ¬ (A × B)
joint-failure f nd (a , b) = nd (f a b)

blame-right : {A B D : Set} → (A → B → D) → ¬ D → A → ¬ B
blame-right f nd a = cp (f a) nd

split-failure : {A B D : Set} → C.Decision A → (A → B → D) → ¬ D → Either (¬ A) (¬ B)
split-failure (C.yes a) f nd = second (blame-right f nd a)
split-failure (C.no na) f nd = first na

-- L3. Failure propagates against the order of a dependency chain.
backward : {A B D E : Set} → (A → B) → (B → D) → (D → E) → ¬ E → ¬ A
backward f g h ne = cp f (cp g (cp h ne))

-- Instantiation at an arbitrary ledger test, without assuming equality
-- of the underlying orders of preparation.
test-disagrees : {n : Nat} {O : Set} (f : Plan n × Table n → O)
                 (p : Plan n) (t : Table n) →
                 ¬ (f (Experiment.north n p) ≡ f (Experiment.south n t)) →
                 ¬ (p ≡ decode t)
test-disagrees {n} f p t =
  backward (λ e → cong encode e ∙ encode-decode t)
           (Experiment.agree n p t) (cong f)

-- L4. Overspending the distinct-answer budget has two separate readings.
-- The positive premises are kept explicit. Removing either changes scope.
module Budget {k m : Nat} {T : Set} (answers : C.Fin k → T)
              (read : C.Fin m → T) (send : C.Fin k → C.Fin m) where
  Good = C.Correct {k} {m} answers read send
  Distinct = C.Injective answers
  positive : Distinct → Good → k C.≤ m
  positive = C.capacity {k} {m} answers read send
  over : m C.< k → ¬ (Distinct × Good)
  over small = joint-failure positive (λ le → C.incompatible le small)
  fail : m C.< k → Distinct → ¬ Good
  fail small distinct ok = over small (distinct , ok)
  duplicate : m C.< k → Good → C.Collision {k} answers
  duplicate = C.repeated-target {k} {m} answers read send
  exhibit : m C.< k → Distinct → C.Discrete T →
            Σ (C.Fin k) (λ i → ¬ (read (send i) ≡ answers i))
  exhibit small d eq = C.missed-target {k} {m} answers read send eq d small

-- L5. A negated Sigma is pointwise refutation. A negated dependent
-- product is weaker than the data of a selected counterexample in general.
module Quantifiers {A : Set} (P : A → Set) where
  to-all : ¬ (Σ A P) → (a : A) → ¬ P a
  to-all ne a p = ne (a , p)
  from-all : ((a : A) → ¬ P a) → ¬ (Σ A P)
  from-all all (a , p) = all a p
  witness : Σ A (λ a → ¬ P a) → ¬ ((a : A) → P a)
  witness (a , np) all = np (all a)

-- A uniform eventual obstruction supplies a refutation of an unbounded
-- family. The converse would require turning a negation into a threshold.
tail-blocks : {P : Nat → Set} → Eventually (Failure P) → ¬ Unbounded P
tail-blocks (b , blocked) hit with hit b
... | n , ge , h = blocked n ge h

at-every-scale : {P Q : Nat → Set} → ((n : Nat) → P n → Q n) →
                 Unbounded P → Unbounded Q
at-every-scale f hits b with hits b
... | n , ge , h = n , ge , f n h

refute-route : {P Q : Nat → Set} → ((n : Nat) → P n → Q n) →
               ¬ Unbounded Q → ¬ Unbounded P
refute-route {P} {Q} f = cp (at-every-scale {P} {Q} f)

-- L6. Observations, sections, and the examiner. A reliable answer must
-- be constant on observation fibers. Given a section, that condition is
-- sufficient. There is no general right to choose representatives here.
module Examiner {X O Y : Set} (see : X → O) (answer : X → Y) where
  Solver = Σ (O → Y) (λ solve → (x : X) → solve (see x) ≡ answer x)
  Invariant = (x z : X) → see x ≡ see z → answer x ≡ answer z

  sound : Solver → Invariant
  sound (solve , ok) x z e = sym (ok x) ∙ cong solve e ∙ ok z

  obstruction : (x z : X) → see x ≡ see z → ¬ (answer x ≡ answer z) → ¬ Solver
  obstruction x z e bad s = bad (sound s x z e)

  reconstruct : (choose : O → X) → ((o : O) → see (choose o) ≡ o) → Invariant → Solver
  reconstruct choose section inv =
    (λ o → answer (choose o)) , λ x → inv (choose (see x)) x (section (see x))

archive-obstruction : (n : Nat) → ¬ R.Predictor n
archive-obstruction n =
  Examiner.obstruction R.archive (λ f → R.hidden f (suc n))
    R.left R.right R.same-archive (R.unseen-differs n)
