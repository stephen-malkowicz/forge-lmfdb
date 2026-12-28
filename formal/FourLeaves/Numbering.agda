{-# OPTIONS --cubical --safe #-}
module Numbering where

open import Core
open import Calendar using (Digit; d0; d1; d2; d3; d4; digitValue; square; Table; ε; _∷ᵥ_)
open import Capacity using (Fin; Slot; fz; fs)

-- Number the squares by base-five digits, leftmost digit least significant.
-- This enumeration orders the sample space. It is independent of the order
-- in which the lessons are held. No listing of 5^16 values is necessary.

size : Nat → Nat
size zero = 1
size (suc n) = size n * 5

sixteen : size 16 ≡ 152587890625
sixteen = refl

private
  -- Fin ((suc m) * 5) has one more block of five than Fin (m * 5).
  step : {A : Set} → A → Slot (Slot (Slot (Slot (Slot A))))
  step i = fs (fs (fs (fs (fs i))))

  next : {A : Set} → Digit × A → Digit × Slot A
  next (d , i) = d , fs i

  first : {A : Set} → Digit → Slot (Slot (Slot (Slot (Slot A))))
  first d0 = fz
  first d1 = fs fz
  first d2 = fs (fs fz)
  first d3 = fs (fs (fs fz))
  first d4 = fs (fs (fs (fs fz)))

  join : (m : Nat) → Digit × Fin m → Fin (m * 5)
  join zero (_ , ())
  join (suc m) (d , fz)   = first d
  join (suc m) (d , fs i) = step (join m (d , i))

  split : (m : Nat) → Fin (m * 5) → Digit × Fin m
  split zero ()
  split (suc m) fz                        = d0 , fz
  split (suc m) (fs fz)                   = d1 , fz
  split (suc m) (fs (fs fz))              = d2 , fz
  split (suc m) (fs (fs (fs fz)))         = d3 , fz
  split (suc m) (fs (fs (fs (fs fz))))    = d4 , fz
  split (suc m) (fs (fs (fs (fs (fs i))))) = next (split m i)

  split-join : (m : Nat) (z : Digit × Fin m) → split m (join m z) ≡ z
  split-join zero (_ , ())
  split-join (suc m) (d0 , fz) = refl
  split-join (suc m) (d1 , fz) = refl
  split-join (suc m) (d2 , fz) = refl
  split-join (suc m) (d3 , fz) = refl
  split-join (suc m) (d4 , fz) = refl
  split-join (suc m) (d , fs i) = cong next (split-join m (d , i))

  join-split : (m : Nat) (i : Fin (m * 5)) → join m (split m i) ≡ i
  join-split zero ()
  join-split (suc m) fz = refl
  join-split (suc m) (fs fz) = refl
  join-split (suc m) (fs (fs fz)) = refl
  join-split (suc m) (fs (fs (fs fz))) = refl
  join-split (suc m) (fs (fs (fs (fs fz)))) = refl
  join-split (suc m) (fs (fs (fs (fs (fs i))))) = cong step (join-split m i)

rank : {n : Nat} → Table n → Fin (size n)
rank ε = fz
rank {suc n} (d ∷ᵥ t) = join (size n) (d , rank t)

unrank : {n : Nat} → Fin (size n) → Table n
unrank {zero} fz = ε
unrank {suc n} i = fst z ∷ᵥ unrank {n} (snd z)
  where z = split (size n) i

rank-unrank : {n : Nat} (i : Fin (size n)) → rank (unrank {n} i) ≡ i
rank-unrank {zero} fz = refl
rank-unrank {suc n} i =
  cong (λ j → join (size n) (fst z , j)) (rank-unrank {n} (snd z)) ∙ join-split (size n) i
  where z = split (size n) i

unrank-rank : {n : Nat} (t : Table n) → unrank {n} (rank t) ≡ t
unrank-rank ε = refl
unrank-rank {suc n} (d ∷ᵥ t) =
  cong (λ z → fst z ∷ᵥ unrank {n} (snd z)) (split-join (size n) (d , rank t))
  ∙ cong (d ∷ᵥ_) (unrank-rank t)

-- Fin proves cardinality but its constructors are unary. For working with
-- an actual square, compute its zero-based ordinal by Horner evaluation.
ordinal : (m : Nat) → Fin m → Nat
ordinal zero ()
ordinal (suc m) fz = 0
ordinal (suc m) (fs i) = suc (ordinal m i)

compactIndex : {n : Nat} → Table n → Nat
compactIndex ε = 0
compactIndex (d ∷ᵥ t) = digitValue d + compactIndex t * 5

private
  shift : (d : Digit) (k : Nat) → 5 + (digitValue d + k) ≡ digitValue d + (5 + k)
  shift d0 k = refl
  shift d1 k = refl
  shift d2 k = refl
  shift d3 k = refl
  shift d4 k = refl

  place : (m : Nat) (d : Digit) (i : Fin m) →
    ordinal (m * 5) (join m (d , i)) ≡ digitValue d + ordinal m i * 5
  place zero d ()
  place (suc m) d0 fz = refl
  place (suc m) d1 fz = refl
  place (suc m) d2 fz = refl
  place (suc m) d3 fz = refl
  place (suc m) d4 fz = refl
  place (suc m) d (fs i) = cong (5 +_) (place m d i) ∙ shift d (ordinal m i * 5)

compact-correct : {n : Nat} (t : Table n) → ordinal (size n) (rank t) ≡ compactIndex t
compact-correct ε = refl
compact-correct {suc n} (d ∷ᵥ t) =
  place (size n) d (rank t) ∙ cong (λ k → digitValue d + k * 5) (compact-correct t)

square-index : compactIndex square ≡ 87953341797
square-index = refl
