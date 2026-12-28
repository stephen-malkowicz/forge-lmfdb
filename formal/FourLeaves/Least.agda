{-# OPTIONS --cubical --safe #-}
module Least where

open import Core using (Nat ; zero ; suc ; Σ ; _,_ ; fst ; snd ; _+_ ; _×_ ;
                        _≡_ ; refl ; sym ; cong ; _∙_ ; transport ; ¬_ ; ⊥)
open import Board using (Program ; program ; Op ; plus ; times ; cut ; Gate ;
                         gate ; Wire ; Wiring ; Empty ; room ; value ; omitted ;
                         excluded ; increment ; increment-law)
open import Capacity using (Slot ; fz ; fs ; Fin ; Decision ; yes ; no ;
                            _≤_ ; bound ; _<_ ; z≤n ; s≤s)

-- Day 44.  The first gap may lie below the maximum.  Keep the examiner's
-- exhaustive search separate from the arithmetic programs being examined.
-- It has no claim to run within the student's budget.

Produces : Nat → Nat → Set
Produces s x = Σ (Program s) (λ p → value p ≡ x)

private
  absurd : {A : Set} → ⊥ → A
  absurd ()

  -- A finite search returns either a witness or a refutation of every
  -- candidate.  No lists of programs, external lookup or choice principle.
  Search : Set → Set₁
  Search A = (P : A → Set) → ((a : A) → Decision (P a)) → Decision (Σ A P)

  pair : {A B : Set} → Search A → Search B → Search (A × B)
  pair {A} {B} sa sb P d with sa (λ a → Σ B (λ b → P (a , b)))
    (λ a → sb (λ b → P (a , b)) (λ b → d (a , b)))
  ... | yes (a , b , p) = yes ((a , b) , p)
  ... | no n = no (λ { ((a , b) , p) → n (a , b , p) })

  -- A retraction suffices to transport a search procedure.
  through : {A B : Set} (f : A → B) (g : B → A) →
            ((b : B) → f (g b) ≡ b) → Search A → Search B
  through f g law sa P d with sa (λ a → P (f a)) (λ a → d (f a))
  ... | yes (a , p) = yes (f a , p)
  ... | no n = no (λ { (b , p) → n (g b , transport (cong P (sym (law b))) p) })

  extend : {A : Set} → Search A → Search (Slot A)
  extend sa P d with d fz
  ... | yes p = yes (fz , p)
  ... | no n with sa (λ a → P (fs a)) (λ a → d (fs a))
  ...   | yes (a , p) = yes (fs a , p)
  ...   | no m = no λ { (fz , p) → n p ; (fs a , p) → m (a , p) }

  finite : (n : Nat) → Search (Fin n)
  finite zero P d = no (λ { (() , _) })
  finite (suc n) = extend (finite n)

  operations : Search Op
  operations P d with d plus
  ... | yes p = yes (plus , p)
  ... | no a with d times
  ...   | yes p = yes (times , p)
  ...   | no b with d cut
  ...     | yes p = yes (cut , p)
  ...     | no c = no λ { (plus , p) → a p ; (times , p) → b p ; (cut , p) → c p }

  wire : (s : Nat) → Search (Wire s)
  wire s = finite (suc (suc s))

  gates : (s : Nat) → Search (Gate s)
  gates s = through (λ { (o , i , j) → gate o i j })
                     (λ { (gate o i j) → o , i , j })
                     (λ _ → refl) (pair operations (pair (wire s) (wire s)))

  empty-room : Search Empty
  empty-room P d with d room
  ... | yes p = yes (room , p)
  ... | no n = no (λ { (room , p) → n p })

  wirings : (s : Nat) → Search (Wiring s)
  wirings zero = empty-room
  wirings (suc s) = pair (wirings s) (gates s)

  boards : (s : Nat) → Search (Program s)
  boards s = through (λ { (w , i) → program w i })
                     (λ { (program w i) → w , i })
                     (λ _ → refl) (pair (wirings s) (wire s))

  tag : Nat → Set
  tag zero = Empty
  tag (suc _) = ⊥

  pred : Nat → Nat
  pred zero = zero
  pred (suc n) = n

  nat-eq : (x y : Nat) → Decision (x ≡ y)
  nat-eq zero zero = yes refl
  nat-eq zero (suc n) = no (λ p → transport (cong tag p) room)
  nat-eq (suc n) zero = no (λ p → transport (cong tag (sym p)) room)
  nat-eq (suc x) (suc y) with nat-eq x y
  ... | yes p = yes (cong suc p)
  ... | no n = no (λ p → n (cong pred p))

decide-output : (s x : Nat) → Decision (Produces s x)
decide-output s x = boards s (λ p → value p ≡ x) (λ p → nat-eq (value p) x)

-- We can inspect exactly s slots.  A shorter program pads them with unused
-- additions and selects its original answer, now one register farther back.
private
  eq-le : (n : Nat) → n ≤ n
  eq-le zero = z≤n
  eq-le (suc n) = s≤s (eq-le n)

  pad : {k x : Nat} → Produces k x → Produces (suc k) x
  pad (program w i , eq) = program (w , gate plus i i) (fs i) , eq

  -- A comparison already known to hold is strict or an equality.
  data Split (i n : Nat) : Set where
    earlier : i < n → Split i n
    same    : i ≡ n → Split i n

  split : {i n : Nat} → i ≤ n → Split i n
  split {zero} {zero} _ = same refl
  split {zero} {suc n} _ = earlier (s≤s z≤n)
  split {suc i} {zero} (bound ())
  split {suc i} {suc n} (bound p) with split {i} {n} (bound p)
  ... | earlier l = earlier (s≤s l)
  ... | same q = same (cong suc q)

  within : {k s x : Nat} → k ≤ s → Produces k x → Produces s x
  within {k} {zero} {x} le pr with split le
  ... | earlier (bound ())
  ... | same p = transport (cong (λ n → Produces n x) p) pr
  within {k} {suc s} {x} le pr with split le
  ... | earlier (bound q) = pad (within {k} {s} (bound q) pr)
  ... | same p = transport (cong (λ n → Produces n x) p) pr

  Prefix : Nat → Nat → Set
  Prefix s n = (i : Nat) → i < n → Produces s i

  append : {s n : Nat} → Prefix s n → Produces s n → Prefix s (suc n)
  append {s} {n} old hit i (bound p) with split {i} {n} (bound p)
  ... | earlier l = old i l
  ... | same eq = transport (cong (Produces s) (sym eq)) hit

  record Gap (s : Nat) : Set where
    constructor gap
    field
      number : Nat
      outside : ¬ (Produces s number)
      below : Prefix s number

  data Scan (s n : Nat) : Set where
    missing : Gap s → Scan s n
    full    : Prefix s n → Scan s n

  scan : (s n : Nat) → Scan s n
  scan s zero = full (λ { i (bound ()) })
  scan s (suc n) with scan s n
  ... | missing g = missing g
  ... | full p with decide-output s n
  ...   | yes pr = full (append p pr)
  ...   | no ne = missing (gap n ne p)

  -- Board.excluded gives a finite search horizon, independently of
  -- whether the preceding values are all attainable.
  first : (s : Nat) → Gap s
  first s with scan s (suc (omitted s))
  ... | missing g = g
  ... | full p = absurd (excluded (eq-le s) (fst w) (snd w))
    where
    w = p (omitted s) (eq-le (suc (omitted s)))

first-missing : Nat → Nat
first-missing s = Gap.number (first s)

first-excluded : {k s : Nat} → k ≤ s → (p : Program k) → ¬ (value p ≡ first-missing s)
first-excluded {s = s} le p eq = Gap.outside (first s) (within le (p , eq))

all-below : (s n : Nat) → n < first-missing s → Produces s n
all-below s = Gap.below (first s)

-- One more gate always reaches the first gap by adding one to its
-- predecessor.  The zero case is impossible because zero is supplied.
private
  bridge : {s : Nat} (g : Gap s) → Produces (suc s) (Gap.number g)
  bridge {s} (gap zero ne below) =
    absurd (ne (within {zero} {s} z≤n (program room fz , refl)))
  bridge (gap (suc n) ne below) with below n (eq-le (suc n))
  ... | p , q = increment p , (increment-law p ∙ cong suc q)

first-next : (s : Nat) → Produces (suc s) (first-missing s)
first-next s = bridge (first s)

-- Small full searches. Larger runs are unnecessary for the general proofs.
test-initial-gap : first-missing 0 ≡ 2
test-initial-gap = refl

test-one-gate : first-missing 1 ≡ 3
test-one-gate = refl

test-two-gates : first-missing 2 ≡ 5
test-two-gates = refl
