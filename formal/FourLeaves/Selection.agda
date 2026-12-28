{-# OPTIONS --cubical --safe #-}
module Selection where

open import Core
open import Capacity using (_≤_; z≤n; s≤s)

-- Day 40. An archive can supply another successful examination after
-- every date without supplying a date after which all examinations pass.
-- An exhibited later failure carries more data than a negated tail.

Unbounded : (Nat → Set) → Set
Unbounded P = (b : Nat) → Σ Nat (λ n → (b ≤ n) × P n)

Eventually : (Nat → Set) → Set
Eventually P = Σ Nat (λ b → (n : Nat) → b ≤ n → P n)

Failure : (Nat → Set) → Nat → Set
Failure P n = ¬ P n

-- These two directions eliminate incompatible witnesses. Neither turns
-- an arbitrary negation into a choice of counterexample.
exclude-tail : {P : Nat → Set} → Unbounded (Failure P) → ¬ Eventually P
exclude-tail later (b , stable) with later b
... | n , after , fails = fails (stable n after)

exclude-losses : {P : Nat → Set} → Eventually P → ¬ Unbounded (Failure P)
exclude-losses stable later = exclude-tail later stable

private
  at : (n : Nat) → n ≤ n
  at zero = z≤n
  at (suc n) = s≤s (at n)

  one-more : (n : Nat) → n ≤ suc n
  one-more zero = z≤n
  one-more (suc n) = s≤s (one-more n)

  other : Bool → Bool
  other true = false
  other false = true

  data One : Set where
    star : One

  distinguish : Bool → Set
  distinguish true = One
  distinguish false = ⊥

  apart : (r : Bool) → ¬ (r ≡ other r)
  apart true p = transport (cong distinguish p) star
  apart false p = transport (cong distinguish (sym p)) star

-- The target alternates. The admissible rule class here consists of
-- exactly the two constant announcements. Allowing the announcement to
-- read n and evaluate required n would change the experiment.
required : Nat → Bool
required zero = true
required (suc n) = other (required n)

Hit : Bool → Nat → Set
Hit r n = r ≡ required n

-- Each threshold b comes with a complete two-date test. The choice of r
-- was already made. Observe that the upper bound is also witnessed.
Inside : (Nat → Set) → Nat → Set
Inside P b = Σ Nat (λ n → (b ≤ n) × (n ≤ suc b) × P n)

private
  choose : (r : Bool) (b : Nat) (x : Bool) → x ≡ required b → Inside (Hit r) b
  choose true  b true  p = b , at b , one-more b , p
  choose true  b false p = suc b , one-more b , at (suc b) , cong other p
  choose false b false p = b , at b , one-more b , p
  choose false b true  p = suc b , one-more b , at (suc b) , cong other p

win-in-two : (r : Bool) (b : Nat) → Inside (Hit r) b
win-in-two r b = choose r b (required b) refl

loss-in-two : (r : Bool) (b : Nat) → Inside (Failure (Hit r)) b
loss-in-two r b with win-in-two (other r) b
... | n , lo , hi , p = n , lo , hi , λ q → apart r (q ∙ sym p)

wins : (r : Bool) → Unbounded (Hit r)
wins r b with win-in-two r b
... | n , lo , hi , p = n , lo , p

losses : (r : Bool) → Unbounded (Failure (Hit r))
losses r b with loss-in-two r b
... | n , lo , hi , p = n , lo , p

never-settles : (r : Bool) → ¬ Eventually (Hit r)
never-settles r = exclude-tail (losses r)

-- Compare the locations of the existential quantifier.
pointwise : (n : Nat) → Σ Bool (λ r → Hit r n)
pointwise n = required n , refl

no-fixed-tail : ¬ Σ Bool (λ r → Eventually (Hit r))
no-fixed-tail (r , stable) = never-settles r stable

nonimplication : ((P : Nat → Set) → Unbounded P → Eventually P) → ⊥
nonimplication promote = never-settles true (promote (Hit true) (wins true))
