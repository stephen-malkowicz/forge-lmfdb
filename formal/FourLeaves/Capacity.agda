{-# OPTIONS --cubical --safe #-}
module Capacity where

open import Core using (Nat ; zero ; suc ; Bool ; true ; false ; Σ ; _,_ ; fst ;
                       _≡_ ; refl ; cong ; sym ; _∙_ ; transport ; ⊥ ; ¬_)

-- The two schools, Day 36.  Count distinct successful squares, not copies
-- of their reports.  A square can have any type T.  No equality decision
-- for T is needed until we ask which of two conflicting answers is wrong.
--
-- The parameter m counts distinguishable announcements AFTER the target
-- is fixed.  Everything else available to the student has to be held
-- fixed in the function decode.  This is a bound on the image of a
-- function, not a lower bound on the cost of evaluating it.

-- Recursive indices avoid Cubical Agda's unsupported indexed matches.
data Slot (A : Set) : Set where
  fz : Slot A
  fs : A → Slot A

Fin : Nat → Set
Fin zero = ⊥
Fin (suc n) = Slot (Fin n)

private
  data Mark : Set where
    mark : Mark

  Le : Nat → Nat → Set
  Le zero m = Mark
  Le (suc k) zero = ⊥
  Le (suc k) (suc m) = Le k m

infix 4 _≤_ _<_
record _≤_ (k m : Nat) : Set where
  constructor bound
  field witness : Le k m

z≤n : {m : Nat} → zero ≤ m
z≤n = bound mark

s≤s : {k m : Nat} → k ≤ m → suc k ≤ suc m
s≤s (bound w) = bound w

_<_ : Nat → Nat → Set
m < k = suc m ≤ k

incompatible : {k m : Nat} → k ≤ m → m < k → ⊥
incompatible {zero} _ (bound ())
incompatible {suc k} {zero} (bound ()) _
incompatible {suc k} {suc m} (bound p) (bound q) =
  incompatible {k} {m} (bound p) (bound q)

private
  absurd : {A : Set} → ⊥ → A
  absurd ()

  tag : {A : Set} → Slot A → Set
  tag fz     = Mark
  tag (fs _) = ⊥

zero≠step : {A : Set} {i : A} → ¬ (fz ≡ fs i)
zero≠step p = transport (cong tag p) mark

private
  predOr : {A : Set} → A → Slot A → A
  predOr i fz     = i
  predOr _ (fs j) = j

step-inj : {A : Set} {i j : A} → fs i ≡ fs j → i ≡ j
step-inj {i = i} = cong (predOr i)

data Decision (P : Set) : Set where
  yes : P → Decision P
  no  : ¬ P → Decision P

Discrete : Set → Set
Discrete A = (x y : A) → Decision (x ≡ y)

fin-eq : {n : Nat} → Discrete (Fin n)
fin-eq {zero} ()
fin-eq {suc n} fz fz = yes refl
fin-eq {suc n} fz (fs j) = no zero≠step
fin-eq {suc n} (fs i) fz = no (λ p → zero≠step (sym p))
fin-eq {suc n} (fs i) (fs j) with fin-eq {n} i j
... | yes p = yes (cong fs p)
... | no  q = no (λ p → q (step-inj p))

Injective : {A B : Set} → (A → B) → Set
Injective f = ∀ {i j} → f i ≡ f j → i ≡ j

record Collision {k : Nat} {T : Set} (f : Fin k → T) : Set where
  constructor collision
  field
    left right : Fin k
    separate   : ¬ (left ≡ right)
    same       : f left ≡ f right

-- Remove one occupied position.  Re-insertion recovers any other position,
-- so a collision in the smaller problem really was a collision originally.
private
  insert : {n : Nat} → Fin (suc n) → Fin n → Fin (suc n)
  insert fz i = fs i
  insert {zero} (fs ()) _
  insert {suc n} (fs r) fz = fz
  insert {suc n} (fs r) (fs i) = fs (insert {n} r i)

  delete : {n : Nat} (r i : Fin (suc n)) → ¬ (i ≡ r) → Fin n
  delete fz fz ne = absurd (ne refl)
  delete fz (fs i) _ = i
  delete {zero} (fs ()) _ _
  delete {suc n} (fs r) fz _ = fz
  delete {suc n} (fs r) (fs i) ne =
    fs (delete {n} r i (λ p → ne (cong fs p)))

  recover : {n : Nat} (r i : Fin (suc n)) (ne : ¬ (i ≡ r)) →
            insert {n} r (delete {n} r i ne) ≡ i
  recover fz fz ne = absurd (ne refl)
  recover fz (fs i) _ = refl
  recover {zero} (fs ()) _ _
  recover {suc n} (fs r) fz _ = refl
  recover {suc n} (fs r) (fs i) ne =
    cong fs (recover {n} r i (λ p → ne (cong fs p)))

  data Found {n : Nat} (P : Fin n → Set) : Set where
    found  : (i : Fin n) → P i → Found {n} P
    absent : ((i : Fin n) → ¬ (P i)) → Found P

  search : {n : Nat} (P : Fin n → Set) →
           ((i : Fin n) → Decision (P i)) → Found P
  search {zero} P d = absent (λ ())
  search {suc n} P d with d fz
  ... | yes p = found fz p
  ... | no ne with search {n} (λ i → P (fs i)) (λ i → d (fs i))
  ...   | found i p = found (fs i) p
  ...   | absent miss = absent λ { fz → ne ; (fs i) → miss i }

  empty-fin : Fin zero → ⊥
  empty-fin ()

-- Constructive finite pigeonhole.  This returns two actual inputs and a
-- path between their images.  No negated existence is turned into a witness.
overflow : {k m : Nat} (f : Fin k → Fin m) → m < k → Collision {k} f
overflow {zero} f (bound ())
overflow {suc k} {zero} f _ = absurd (empty-fin (f fz))
overflow {suc k} {suc m} f (bound smaller)
  with search {k} (λ i → f (fs i) ≡ f fz) (λ i → fin-eq {suc m} (f (fs i)) (f fz))
... | found i p = collision fz (fs i) zero≠step (sym p)
... | absent ne
  with overflow {k} {m} (λ i → delete {m} (f fz) (f (fs i)) (ne i)) (bound smaller)
...   | collision i j sep eq =
  collision (fs i) (fs j) (λ p → sep (step-inj p))
    (sym (recover {m} (f fz) (f (fs i)) (ne i)) ∙
      (cong (insert {m} (f fz)) eq ∙ recover {m} (f fz) (f (fs j)) (ne j)))

private
  compare : (k m : Nat) → (¬ (m < k)) → k ≤ m
  compare zero m _ = z≤n
  compare (suc k) zero n = absurd (n (s≤s z≤n))
  compare (suc k) (suc m) n =
    s≤s (compare k m (λ p → n (s≤s p)))

pigeonhole : {k m : Nat} (f : Fin k → Fin m) → Injective f → k ≤ m
pigeonhole {k} {m} f inj = compare k m impossible
  where
  impossible : ¬ (m < k)
  impossible p with overflow f p
  ... | collision i j sep eq = sep (inj eq)

Correct : {k m : Nat} {T : Set} →
          (Fin k → T) → (Fin m → T) → (Fin k → Fin m) → Set
Correct target decode announce = ∀ i → decode (announce i) ≡ target i

-- On a list of distinct targets, correctness makes announcement injective.
faithful : {k m : Nat} {T : Set} (target : Fin k → T)
           (decode : Fin m → T) (announce : Fin k → Fin m) →
           Injective target → Correct target decode announce → Injective announce
faithful target decode announce distinct ok {i} {j} p =
  distinct (sym (ok i) ∙ (cong decode p ∙ ok j))

-- If the source is uniform on a nonempty set of size N, the success
-- fraction k/N is at most m/N.  Keep this inequality as exact counts.
capacity : {k m : Nat} {T : Set} (target : Fin k → T)
           (decode : Fin m → T) (announce : Fin k → Fin m) →
           Injective target → Correct target decode announce → k ≤ m
capacity target decode announce distinct ok =
  pigeonhole announce (faithful target decode announce distinct ok)

-- Restatements with different evidence.  Keeping the decoder correct
-- yields an explicit repeated target.  Keeping targets distinct rules out
-- perfect decoding.  With decidable equality we can exhibit a particular miss.
repeated-target : {k m : Nat} {T : Set} (target : Fin k → T)
                  (decode : Fin m → T) (announce : Fin k → Fin m) →
                  m < k → Correct target decode announce → Collision {k} target
repeated-target target decode announce p ok with overflow announce p
... | collision i j sep eq =
  collision i j sep (sym (ok i) ∙ (cong decode eq ∙ ok j))

no-perfect : {k m : Nat} {T : Set} (target : Fin k → T)
             (decode : Fin m → T) (announce : Fin k → Fin m) →
             Injective target → m < k → ¬ (Correct target decode announce)
no-perfect target decode announce distinct p ok =
  incompatible (capacity target decode announce distinct ok) p

missed-target : {k m : Nat} {T : Set} (target : Fin k → T)
                (decode : Fin m → T) (announce : Fin k → Fin m) →
                Discrete T → Injective target → m < k →
                Σ (Fin k) (λ i → ¬ (decode (announce i) ≡ target i))
missed-target target decode announce decide distinct p with overflow announce p
... | collision i j sep eq with decide (decode (announce i)) (target i)
...   | no miss = i , miss
...   | yes ok = j , λ good → sep (distinct (sym ok ∙ (cong decode eq ∙ good)))

-- Sharpness needs permission to choose the whole codebook.  It does not
-- follow that an already supplied decoder can hit every prescribed target.
record Plan {k : Nat} {T : Set} (target : Fin k → T) (m : Nat) : Set where
  constructor plan
  field
    decoder : Fin m → T
    routing : Fin k → Fin m
    correct : Correct target decoder routing

necessary : {k m : Nat} {T : Set} (target : Fin k → T) →
            Injective target → Plan target m → k ≤ m
necessary target distinct (plan d a ok) = capacity target d a distinct ok

private
  slot : {k m : Nat} → k ≤ m → Fin k → Fin m
  slot {zero} _ ()
  slot {suc k} {zero} (bound ()) _
  slot {suc k} {suc m} _ fz = fz
  slot {suc k} {suc m} (bound le) (fs i) = fs (slot {k} {m} (bound le) i)

  fill : {k m : Nat} {T : Set} → k ≤ m → T → (Fin k → T) → Fin m → T
  fill {zero} _ d t _ = d
  fill {suc k} {zero} (bound ()) _ _ _
  fill {suc k} {suc m} _ d t fz = t fz
  fill {suc k} {suc m} (bound le) d t (fs i) = fill {k} {m} (bound le) d (λ j → t (fs j)) i

  roundtrip : {k m : Nat} {T : Set} (le : k ≤ m) (d : T) (t : Fin k → T) →
              Correct t (fill le d t) (slot le)
  roundtrip {zero} _ d t ()
  roundtrip {suc k} {zero} (bound ()) _ _ _
  roundtrip {suc k} {suc m} _ d t fz = refl
  roundtrip {suc k} {suc m} (bound le) d t (fs i) = roundtrip {k} {m} (bound le) d (λ j → t (fs j)) i

realize : {k m : Nat} {T : Set} (target : Fin k → T) →
          T → k ≤ m → Plan target m
realize target defaultValue le =
  plan (fill le defaultValue target) (slot le) (roundtrip le defaultValue target)

-- Small normalization tests.  One fixed announcement gives the first of
-- two distinct answers.  The extracted miss must be the second answer.
module Examples where
  two : Fin 2 → Fin 2
  two i = i

  only : Fin 2 → Fin 1
  only _ = fz

  constant : Fin 1 → Fin 2
  constant _ = fz

  test-miss : fst (missed-target two constant only fin-eq (λ p → p)
                    (s≤s (s≤s z≤n))) ≡ fs fz
  test-miss = refl

  -- Three reports can all be correct if they repeat an answer.
  repeats : Fin 3 → Fin 2
  repeats _ = fz

  test-duplicate : Collision repeats
  test-duplicate = repeated-target repeats constant (λ _ → fz) (s≤s (s≤s z≤n)) (λ _ → refl)

  -- The recursive branch has to remove a singleton before finding the pair.
  later : Fin 3 → Fin 2
  later fz = fs fz
  later (fs _) = fz

  test-later : Collision.left (overflow later (s≤s (s≤s (s≤s z≤n)))) ≡ fs fz
  test-later = refl

  -- A change in the decoder can attain equality at the very same budget.
  tight : Plan two 2
  tight = realize two fz (s≤s (s≤s z≤n))
