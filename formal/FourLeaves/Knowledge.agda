{-# OPTIONS --cubical --safe #-}
module Knowledge where

-- Each identifier denotes a family of actual judgments, never a string
-- asserting that a theorem exists. The identical key indexes the concordance.
open import Core
open import Calendar
open import Glue
open import Schools
open import Numbering
open import Restatement
open import Agda.Builtin.Int using (negsuc)
import Board as B
import Least as G
import Capacity as C
import Recurrence as R
import Selection as S
import Seven as M

data Key : Set where
  k02 k04 k06 k09 k11 k14 k18 k22 k25 k27 k31 k36 k40 k42 k44 k47 : Key

order : Vec Key 16
order = k02 ∷ᵥ k04 ∷ᵥ k06 ∷ᵥ k09 ∷ᵥ k11 ∷ᵥ k14 ∷ᵥ k18 ∷ᵥ k22 ∷ᵥ
        k25 ∷ᵥ k27 ∷ᵥ k31 ∷ᵥ k36 ∷ᵥ k40 ∷ᵥ k42 ∷ᵥ k44 ∷ᵥ k47 ∷ᵥ ε

record Exercise : Set₁ where
  constructor problem
  field
    Context : Set
    Given Result : Context → Set
    forward : (x : Context) → Given x → Result x

  negative : (x : Context) → ¬ Result x → ¬ Given x
  negative x = cp (forward x)

  twice-negative : (x : Context) → ¬ (¬ Given x) → ¬ (¬ Result x)
  twice-negative x = twice (forward x)

  -- An answer in the reverse direction requires a separate inhabitant.
  Converse : Set
  Converse = (x : Context) → Result x → Given x

open Exercise public

-- The exercises do not all belong to one mathematical category. Each
-- translates a claim with its own hypotheses. Some add countermodels.
record Limit : Set where
  constructor bound-case
  field
    k m : Nat
    wanted : C.Fin k → Table 16
    produce : C.Fin m → Table 16
    select : C.Fin k → C.Fin m
  Acceptance = C.Injective wanted × C.Correct {k} {m} wanted produce select
  Enough = k C.≤ m
  count : Acceptance → Enough
  count (different , ok) = C.capacity {k} {m} wanted produce select different ok

-- Coefficient recovery is also an actual Glue change of coordinates.
module Coefficients {A : Set} (ops : R.Arithmetic A) where
  open R.Local ops
  local≃ : (A × A) ≃ (A × A)
  local≃ = Inverse.equiv readings infer readings-infer infer-readings
  observed : (v : A × A) → transport (ua local≃) v ≡ readings v
  observed = β local≃

data One : Set where only : One

private
  at16 = Experiment.ledgerN 16
  other16 = Experiment.ledgerS 16
  module E = Experiment 16
  module L = R.Local R.mod2
  module X = Examiner R.archive (λ f → R.hidden f 1)

lesson : Key → Exercise
-- Leaf I. The room, a designated answer, the products, the order.
lesson k02 = problem (B.Program 0 × B.Program 0)
  (λ z → fst z ≡ snd z)
  (λ z → B.value (fst z) ≡ B.value (snd z))
  (λ _ → cong B.value)
lesson k04 = problem Nat
  (λ n → Σ Nat (λ k → (k C.≤ n) × (B.value (B.write k) ≡ n)))
  (λ n → Σ Nat (λ k → (k C.≤ n) × Σ (B.Program k) (λ p → B.value p ≡ n)))
  (λ n h → fst h , fst (snd h) , B.write (fst h) , snd (snd h))
lesson k06 = problem (M.Row M.Signed × M.Row M.Signed)
  (λ _ → M.coefficients M.seven ≡ M.coefficients M.eight)
  (λ z → M.evaluate M.seven (fst z) (snd z) ≡ M.evaluate M.eight (fst z) (snd z))
  (λ z → M.apply-coefficients (fst z) (snd z))
lesson k09 = problem One (λ _ → B.add-first ≡ B.multiply-first)
  (λ _ → B.value B.add-first ≡ B.value B.multiply-first)
  (λ _ → cong B.value)

-- Leaf II. The bell, its timing, cardinality, the printed square.
lesson k11 = problem (Digit × Digit)
  (λ z → ring (fst z) (wait (fst z) (snd z)) ≡ snd z)
  (λ z → Σ Gap (λ g → ring (fst z) g ≡ snd z))
  (λ z h → wait (fst z) (snd z) , h)
lesson k14 = problem (Plan 16 × Plan 16)
  (λ z → encode (fst z) ≡ encode (snd z))
  (λ z → fst z ≡ snd z)
  (λ z → reflect {p = fst z} {q = snd z})
lesson k18 = problem (Table 16 × Table 16)
  (λ z → rank (fst z) ≡ rank (snd z))
  (λ z → fst z ≡ snd z)
  (λ z e → sym (unrank-rank (fst z)) ∙ cong (unrank {16}) e ∙ unrank-rank (snd z))
lesson k22 = problem (Plan 16)
  (λ p → encode p ≡ square)
  (λ p → det4 (transport (calendarPath 16) p) ≡ negsuc 17)
  (λ p e → cong det4 (reading p ∙ e) ∙ sym (cong det4 read-dates) ∙ determinant)

-- Leaf III. Preparation, the complete joint record, tests and capacity.
lesson k25 = problem (Plan 16 × Table 16)
  (λ z → encode (fst z) ≡ snd z)
  (λ z → E.north (fst z) ≡ E.south (snd z))
  (λ z → E.agree (fst z) (snd z))
lesson k27 = problem E.Ticket
  (λ i → plan-of i ≡ decode (unrank {16} i))
  (λ i → at16 i ≡ other16 i)
  (λ i e → cong E.north e ∙ E.agree (decode (unrank {16} i)) _ (encode-decode (unrank {16} i)))
  where plan-of = E.plan
lesson k31 = problem ((E.Ticket → E.Report) → Bool)
  (λ _ → at16 ≡ other16)
  (λ test → test at16 ≡ test other16)
  (λ test → cong test)
lesson k36 = problem Limit Limit.Acceptance Limit.Enough Limit.count

-- Leaf IV. A threshold, a new label, a budget, the examiner.
lesson k40 = problem Bool
  (λ r → S.Eventually (S.Hit r))
  (λ r → ¬ S.Unbounded (S.Failure (S.Hit r)))
  (λ r → S.exclude-losses {P = S.Hit r})
lesson k42 = problem ((Bool × Bool) × (Bool × Bool))
  (λ z → L.readings (fst z) ≡ L.readings (snd z))
  (λ z → L.series (fst z) ≡ L.series (snd z))
  (λ z → L.local-unique {p = fst z} {q = snd z})
lesson k44 = problem (Σ Nat (λ k → Nat × B.Program k))
  (λ z → fst z C.≤ fst (snd z))
  (λ z → ¬ (B.value (snd (snd z)) ≡ G.first-missing (fst (snd z))))
  (λ z le → G.first-excluded le (snd (snd z)))
lesson k47 = problem (R.Family × R.Family)
  (λ z → X.Solver × (R.archive (fst z) ≡ R.archive (snd z)))
  (λ z → R.hidden (fst z) 1 ≡ R.hidden (snd z) 1)
  (λ z h → X.sound (fst h) (fst z) (snd z) (snd h))

-- Worked cases. The two directions are provided only where justified.
different-orders : ¬ (B.add-first ≡ B.multiply-first)
different-orders = negative (lesson k09) only B.order-matters

any-signed : (x y : M.Row M.Signed) → Result (lesson k06) (x , y)
any-signed x y = forward (lesson k06) (x , y) M.all-coefficients

inverse14 : Converse (lesson k14)
inverse14 _ = cong encode

inverse25 : Converse (lesson k25)
inverse25 z = E.recover-answer (fst z) (snd z)

dated : Result (lesson k22) schedule
dated = forward (lesson k22) schedule read-bells

same-public-record : (i : E.Ticket) → Result (lesson k27) i
same-public-record i = forward (lesson k27) i refl

test-result : (q : (E.Ticket → E.Report) → Bool) → Result (lesson k31) q
test-result q = forward (lesson k31) q E.joint

cannot-win-forever : (r : Bool) → ¬ Given (lesson k40) r
cannot-win-forever r = negative (lesson k40) r (λ never → never (S.losses r))

examiner-denied : ¬ X.Solver
examiner-denied solve = negative (lesson k47) (R.left , R.right)
  (R.unseen-differs 0) (solve , R.same-archive)
