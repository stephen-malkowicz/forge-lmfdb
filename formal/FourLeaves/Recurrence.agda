{-# OPTIONS --cubical --safe #-}
module Recurrence where

open import Core

-- Day 42. The coefficient rule for 1 / (1 − A z + B z²).
-- Only the two displayed algebraic laws are needed for reconstruction.
record Arithmetic (R : Set) : Set where
  field
    one : R
    mul sub : R → R → R
    right-unit : (x : R) → mul x one ≡ x
    cancel : (x y : R) → sub x (sub x y) ≡ y

module Local {R : Set} (ops : Arithmetic R) where
  open Arithmetic ops

  series : R × R → Nat → R
  series p zero = one
  series p (suc zero) = fst p
  series p (suc (suc n)) =
    sub (mul (fst p) (series p (suc n))) (mul (snd p) (series p n))

  recurrence : (p : R × R) (n : Nat) →
    series p (suc (suc n)) ≡
      sub (mul (fst p) (series p (suc n))) (mul (snd p) (series p n))
  recurrence p n = refl

  -- (A,B) ↔ (a₁,a₂). The inverse uses only a₁ and a₂.
  readings : R × R → R × R
  readings p = series p 1 , series p 2

  infer : R × R → R × R
  infer (u , v) = u , sub (mul u u) v

  readings-infer : (r : R × R) → readings (infer r) ≡ r
  readings-infer (u , v) = cong (u ,_)
    (cong (sub (mul u u)) (right-unit (sub (mul u u) v)) ∙ cancel (mul u u) v)

  infer-readings : (p : R × R) → infer (readings p) ≡ p
  infer-readings (a , b) = cong (a ,_)
    (cancel (mul a a) (mul b one) ∙ right-unit b)

  local-unique : {p q : R × R} → readings p ≡ readings q → series p ≡ series q
  local-unique {p} {q} e = cong series
    (sym (infer-readings p) ∙ cong infer e ∙ infer-readings q)

  -- Contrapositive with a concrete observed discrepancy at a later power.
  local-disagrees : {p q : R × R} (n : Nat) →
    ¬ (series p n ≡ series q n) → ¬ (readings p ≡ readings q)
  local-disagrees {p} {q} n bad e = bad (cong (λ f → f n) (local-unique {p} {q} e))

-- A small model over F₂. All local factors satisfy the same recurrence.
-- Labels are abstract. No cross-label arithmetic axiom is assumed.
private
  xor prod : Bool → Bool → Bool
  xor false y = y
  xor true false = true
  xor true true = false
  prod false y = false
  prod true y = y

mod2 : Arithmetic Bool
mod2 .Arithmetic.one = true
mod2 .Arithmetic.mul = prod
mod2 .Arithmetic.sub = xor
mod2 .Arithmetic.right-unit false = refl
mod2 .Arithmetic.right-unit true = refl
mod2 .Arithmetic.cancel false y = refl
mod2 .Arithmetic.cancel true false = refl
mod2 .Arithmetic.cancel true true = refl

Family : Set
Family = Nat → Bool × Bool

-- Supply every power at every positive label. Reserve label zero.
archive : Family → Nat → Nat → Bool
archive family i = Local.series mod2 (family (suc i))

hidden : Family → Nat → Bool
hidden family = Local.series mod2 (family zero)

left right : Family
left zero = false , false
left (suc i) = true , true
right zero = true , false
right (suc i) = true , true

same-archive : archive left ≡ archive right
same-archive = refl

private
  -- The hidden series are 1 and 1 + z + z² + ⋯ respectively.
  always-true : (n : Nat) → hidden right n ≡ true
  always-true zero = refl
  always-true (suc zero) = refl
  always-true (suc (suc n)) =
    cong (λ b → xor b false) (always-true (suc n))

  distinguish : Bool → Set
  distinguish false = Nat
  distinguish true = ⊥

  unequal : ¬ (false ≡ true)
  unequal p = transport (cong distinguish p) zero

unseen-differs : (n : Nat) → ¬ (hidden left (suc n) ≡ hidden right (suc n))
unseen-differs zero e = unequal e
unseen-differs (suc n) e = unequal (e ∙ always-true (suc (suc n)))

-- Correctness would force the hidden reading to be constant along each
-- fiber of archive. A single pair in one fiber refutes it at every
-- positive order, even if a different predictor is allowed at each order.
Predictor : Nat → Set
Predictor n = Σ ((Nat → Nat → Bool) → Bool)
  (λ predict → (family : Family) → predict (archive family) ≡ hidden family (suc n))

no-forecast : (n : Nat) → ¬ (Predictor n)
no-forecast n (predict , works) =
  unseen-differs n (sym (works left) ∙ cong predict same-archive ∙ works right)
