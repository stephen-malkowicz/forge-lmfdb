{-# OPTIONS --cubical --safe #-}
module Coverage where

open import Core
open import Calendar
open import Numbering
open import Schools
open import Capacity using (Fin; fz; fs; Decision; yes; no; Injective; _≤_; capacity; zero≠step; step-inj)

-- Count the actual success event instead of assuming a cardinality for it.
-- A listing enumerates every accepted index exactly once. Multiplicities
-- of proofs of acceptance (or of reports) never enter the numerator.
record Listing {n : Nat} (P : Fin n → Set) : Set where
  constructor list
  field
    total : Nat
    index : Fin total → Fin n
    unique : Injective index
    sound : (j : Fin total) → P (index j)
    covers : (i : Fin n) → P i → Σ (Fin total) (λ j → index j ≡ i)
open Listing public

private
  add-head : {k n : Nat} → (Fin k → Fin n) → Fin (suc k) → Fin (suc n)
  add-head f fz = fz
  add-head f (fs i) = fs (f i)

  add-distinct : {k n : Nat} (f : Fin k → Fin n) → Injective f →
                 Injective (add-head {k} {n} f)
  add-distinct f inj {fz} {fz} e = refl
  add-distinct f inj {fz} {fs j} e with zero≠step e
  ... | ()
  add-distinct f inj {fs i} {fz} e with zero≠step (sym e)
  ... | ()
  add-distinct f inj {fs i} {fs j} e = cong fs (inj (step-inj e))

  accept : {n : Nat} (P : Fin (suc n) → Set) → P fz →
           Listing {n} (λ i → P (fs i)) → Listing {suc n} P
  accept {n} P yes0 (list k f inj valid full) =
    list (suc k) (add-head {k} {n} f) (add-distinct {k} {n} f inj) ok all
    where
      ok : (j : Fin (suc k)) → P (add-head {k} {n} f j)
      ok fz = yes0
      ok (fs j) = valid j
      all : (i : Fin (suc n)) → P i → Σ (Fin (suc k)) (λ j → add-head {k} {n} f j ≡ i)
      all fz p = fz , refl
      all (fs i) p with full i p
      ... | j , e = fs j , cong fs e

  reject : {n : Nat} (P : Fin (suc n) → Set) → ¬ P fz →
           Listing {n} (λ i → P (fs i)) → Listing {suc n} P
  reject {n} P no0 (list k f inj valid full) =
    list k (λ j → fs (f j)) (λ e → inj (step-inj e)) valid all
    where
      all : (i : Fin (suc n)) → P i → Σ (Fin k) (λ j → fs (f j) ≡ i)
      all fz p with no0 p
      ... | ()
      all (fs i) p with full i p
      ... | j , e = j , cong fs e

enumerate : {n : Nat} (P : Fin n → Set) → ((i : Fin n) → Decision (P i)) → Listing {n} P
enumerate {zero} P decide = list 0 (λ ()) (λ { {()} }) (λ ()) (λ ())
enumerate {suc n} P decide with decide fz
... | yes p = accept {n} P p (enumerate {n} (λ i → P (fs i)) (λ i → decide (fs i)))
... | no ne = reject {n} P ne (enumerate {n} (λ i → P (fs i)) (λ i → decide (fs i)))

-- Any decoder, any schedule of messages, any length. An index means
-- one possible table, hence one equally weighted elementary outcome.
module Rate (n m : Nat) (read : Fin m → Table n) (send : Fin (size n) → Fin m) where
  open Experiment n
  succeeds : Ticket → Set
  succeeds i = read (send i) ≡ unrank {n} i

  hits : Listing {size n} succeeds
  hits = enumerate {size n} succeeds (λ i → table-eq _ _)

  numerator : Nat
  numerator = total hits
  fraction : Nat × Nat
  fraction = numerator , size n

  -- This is the division-free form of p ≤ m / 5^n for p = #hits / 5^n.
  bound : numerator ≤ m
  bound = capacity {numerator} {m} (λ i → unrank {n} (index hits i))
             read (λ i → send (index hits i))
             (λ e → unique hits (tables-distinct e)) (sound hits)

  above : ¬ (suc m ≤ numerator)
  above = conflict bound
    where
      open import Capacity using (incompatible)
      conflict : numerator ≤ m → ¬ (suc m ≤ numerator)
      conflict le gt = incompatible le gt

-- Exact worked cases at one position. The same two announcements can
-- give two hits or one, depending upon the decoder. A derangement gives 0.
module Test where
  two : Fin 2 → Table 1
  two fz = d0 ∷ᵥ ε
  two (fs _) = d1 ∷ᵥ ε
  send : Fin 5 → Fin 2
  send fz = fz
  send (fs _) = fs fz

  two-of-five : Rate.fraction 1 2 two send ≡ (2 , 5)
  two-of-five = refl
  one-of-five : Rate.fraction 1 2 (λ _ → d0 ∷ᵥ ε) send ≡ (1 , 5)
  one-of-five = refl
  zero-of-five : Rate.fraction 1 2 (λ i → alter (two i)) send ≡ (0 , 5)
  zero-of-five = refl
  five-of-five : Rate.fraction 1 5 (unrank {1}) (λ i → i) ≡ (5 , 5)
  five-of-five = refl
