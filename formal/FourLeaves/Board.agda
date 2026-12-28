{-# OPTIONS --cubical --safe #-}
module Board where

open import Core using (Nat ; zero ; suc ; _+_ ; _*_ ; _×_ ; _,_ ; _≡_ ;
                       refl ; cong ; _∙_ ; transport ; ¬_ ; ⊥)
open import Capacity using (Fin ; fz ; fs ; _≤_ ; bound ; s≤s ; z≤n ; incompatible)
open import Agda.Builtin.Nat using () renaming (_-_ to _∸_)

-- Days 4, 9 and 44.  The room supplies two registers containing 0 and 1.
-- A gate chooses TWO earlier registers, possibly the same one twice.
-- Every old register remains available.  Count each gate exactly once.
-- Choosing the instructions, the wires and the output is free in this model.
-- Subtraction is truncated at zero.  There is no supplied large constant.

data Op : Set where
  plus times cut : Op

apply : Op → Nat → Nat → Nat
apply plus  = _+_
apply times = _*_
apply cut   = _∸_

Wire : Nat → Set
Wire s = Fin (suc (suc s))

record Gate (s : Nat) : Set where
  constructor gate
  field
    op : Op
    source₁ source₂ : Wire s

data Empty : Set where
  room : Empty

Wiring : Nat → Set
Wiring zero    = Empty
Wiring (suc s) = Wiring s × Gate s

record Program (s : Nat) : Set where
  constructor program
  field
    instructions : Wiring s
    output       : Wire s

run : (s : Nat) → Wiring s → Wire s → Nat
run zero room fz          = 0
run zero room (fs fz)     = 1
run zero room (fs (fs ()))
run (suc s) (w , gate op i j) fz = apply op (run s w i) (run s w j)
run (suc s) (w , g) (fs i) = run s w i

value : {s : Nat} → Program s → Nat
value {s} (program w i) = run s w i

share : {s : Nat} → Op → Program s → Program (suc s)
share op (program w i) = program (w , gate op i i) fz

one : Program 0
one = program room (fs fz)

-- Same initial constants, same two operations, same input ports at each
-- step.  Exchanging the order alone changes the answer.
add-first multiply-first : Program 2
add-first      = share times (share plus one)
multiply-first = share plus (share times one)

four : value add-first ≡ 4
four = refl

two : value multiply-first ≡ 2
two = refl

private
  data Unit : Set where
    unit : Unit

  inspect : Nat → Set
  inspect zero = Unit
  inspect (suc zero) = Unit
  inspect (suc (suc zero)) = ⊥
  inspect (suc (suc (suc _))) = Unit

order-matters : ¬ (value add-first ≡ value multiply-first)
order-matters p = transport (cong inspect p) unit

-- Exact maximum with s gates.  After the first addition, squaring the
-- largest register dominates adding any two registers, old or new.
ceiling : Nat → Nat
ceiling zero = 1
ceiling (suc zero) = 2
ceiling (suc (suc n)) = ceiling (suc n) * ceiling (suc n)

private
  reflexive : (a : Nat) → a ≤ a
  reflexive zero = z≤n
  reflexive (suc a) = s≤s (reflexive a)

  trans : {a b c : Nat} → a ≤ b → b ≤ c → a ≤ c
  trans {zero} _ _ = z≤n
  trans {suc a} {zero} (bound ()) _
  trans {suc a} {suc b} {zero} _ (bound ())
  trans {suc a} {suc b} {suc c} (bound p) (bound q) =
    s≤s (trans {a} {b} {c} (bound p) (bound q))

  weaken : {a b : Nat} → a ≤ b → a ≤ suc b
  weaken {zero} _ = z≤n
  weaken {suc a} {zero} (bound ())
  weaken {suc a} {suc b} (bound p) = s≤s (weaken {a} {b} (bound p))

  left : (a b : Nat) → a ≤ a + b
  left zero b = z≤n
  left (suc a) b = s≤s (left a b)

  right : (a b : Nat) → b ≤ a + b
  right zero b = reflexive b
  right (suc a) b = weaken (right a b)

  add : {a b c d : Nat} → a ≤ b → c ≤ d → a + c ≤ b + d
  add {zero} {b} {c} {d} _ q = trans q (right b d)
  add {suc a} {zero} (bound ()) _
  add {suc a} {suc b} (bound p) q = s≤s (add {a} {b} (bound p) q)

  mul : {a b c d : Nat} → a ≤ b → c ≤ d → a * c ≤ b * d
  mul {zero} _ _ = z≤n
  mul {suc a} {zero} (bound ()) _
  mul {suc a} {suc b} (bound p) q = add q (mul {a} {b} (bound p) q)

  shrink : (a b : Nat) → a ∸ b ≤ a
  shrink zero zero = z≤n
  shrink zero (suc b) = z≤n
  shrink (suc a) zero = reflexive (suc a)
  shrink (suc a) (suc b) = weaken (shrink a b)

  double : {c : Nat} → 2 ≤ c → c + c ≤ c * c
  double {c} ge = trans (add (reflexive c) (left c 0))
                        (mul ge (reflexive c))

  after-one : (n : Nat) → 2 ≤ ceiling (suc n)
  after-one zero = reflexive 2
  after-one (suc n) = trans (after-one n)
    (trans (left (ceiling (suc n)) (ceiling (suc n))) (double (after-one n)))

  ceiling-mono : {k s : Nat} → k ≤ s → ceiling k ≤ ceiling s
  ceiling-mono {zero} {zero} _ = reflexive 1
  ceiling-mono {zero} {suc s} _ = trans (s≤s z≤n) (after-one s)
  ceiling-mono {suc k} {zero} (bound ())
  ceiling-mono {suc zero} {suc s} _ = after-one s
  ceiling-mono {suc (suc k)} {suc zero} (bound ())
  ceiling-mono {suc (suc k)} {suc (suc s)} (bound p) =
    let le = ceiling-mono {suc k} {suc s} (bound p)
    in mul le le

  grows : (s : Nat) → ceiling s ≤ ceiling (suc s)
  grows s = ceiling-mono (weaken (reflexive s))

  charge : (s : Nat) (op : Op) {a b : Nat} →
           a ≤ ceiling s → b ≤ ceiling s → apply op a b ≤ ceiling (suc s)
  charge zero plus p q = add p q
  charge zero times p q = trans (mul p q) (s≤s z≤n)
  charge (suc n) plus p q = trans (add p q) (double (after-one n))
  charge (suc n) times p q = mul p q
  charge s cut {a} {b} p _ = trans (shrink a b) (trans p (grows s))

all-wires : (s : Nat) (w : Wiring s) (i : Wire s) → run s w i ≤ ceiling s
all-wires zero room fz = z≤n
all-wires zero room (fs fz) = reflexive 1
all-wires zero room (fs (fs ()))
all-wires (suc s) (w , gate op i j) fz =
  charge s op (all-wires s w i) (all-wires s w j)
all-wires (suc s) (w , g) (fs i) = trans (all-wires s w i) (grows s)

bounded : {k s : Nat} → k ≤ s → (p : Program k) → value p ≤ ceiling s
bounded {k} le (program w i) = trans (all-wires k w i) (ceiling-mono le)

-- The witness uses one addition, then reuses the newest wire in both
-- ports of every subsequent multiplication.
attain : (s : Nat) → Program s
attain zero = one
attain (suc zero) = share plus one
attain (suc (suc s)) = share times (attain (suc s))

sharp : (s : Nat) → value (attain s) ≡ ceiling s
sharp zero = refl
sharp (suc zero) = refl
sharp (suc (suc s)) = cong (λ x → x * x) (sharp (suc s))

-- The first integer ABOVE the reachable maximum is one explicit omission.
-- Gaps may occur earlier.  No search over all programs is needed for this
-- particular witness, and the next gate suffices to generate it.
omitted : Nat → Nat
omitted s = suc (ceiling s)

excluded : {k s : Nat} → k ≤ s → (p : Program k) → ¬ (value p ≡ omitted s)
excluded {s = s} le p eq =
  incompatible (transport (cong (λ n → n ≤ ceiling s) eq) (bounded le p))
               (reflexive (omitted s))

private
  original-one : (s : Nat) → Wire s
  original-one zero = fs fz
  original-one (suc s) = fs (original-one s)

  retained : (s : Nat) (w : Wiring s) → run s w (original-one s) ≡ 1
  retained zero room = refl
  retained (suc s) (w , g) = retained s w

increment : {s : Nat} → Program s → Program (suc s)
increment {s} (program w i) = program (w , gate plus (original-one s) i) fz

increment-law : {s : Nat} (p : Program s) → value (increment p) ≡ suc (value p)
increment-law {s} (program w i) = cong (λ x → x + run s w i) (retained s w)

next : (s : Nat) → Program (suc s)
next s = increment (attain s)

next-exact : (s : Nat) → value (next s) ≡ omitted s
next-exact s = increment-law (attain s) ∙ cong suc (sharp s)

-- Arbitrarily large answers remain constructible if the budget is removed.
write : (n : Nat) → Program n
write zero = program room fz
write (suc n) = increment (write n)

write-law : (n : Nat) → value (write n) ≡ n
write-law zero = refl
write-law (suc n) = increment-law (write n) ∙ cong suc (write-law n)

test-four-gates : value (attain 4) ≡ 256
test-four-gates = refl

test-five-gates : value (next 4) ≡ 257
test-five-gates = refl
