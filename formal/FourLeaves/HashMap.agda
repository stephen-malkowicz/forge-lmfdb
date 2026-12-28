{-# OPTIONS --cubical --safe #-}
module HashMap where

open import Core
open import Glue
open import Calendar
open import Knowledge
open import Rosetta
open import Agda.Primitive.Cubical renaming (primIMin to _∧_)
open import Agda.Builtin.Maybe using (Maybe; nothing; just)
open import Agda.Builtin.Nat using (_==_)
open import Capacity using (Decision; yes; no)

-- The five buckets are the five residues printed in the square.
-- A collision retains both original keys. A bucket alone never identifies
-- a theorem. This function has no cryptographic purpose.
digest : Key → Digit
digest k = clock (day k)

BucketMap = Digit → List Key

insert : Key → BucketMap → BucketMap
insert k m b with digitValue (digest k) == digitValue b
... | true = k ∷ m b
... | false = m b

build : List Key → BucketMap
build [] _ = []
build (x ∷ xs) b = insert x (build xs) b

buckets : BucketMap
buckets = build (toList order)

-- Use a bounded cyclic hash for arbitrary natural-number queries, including
-- very large unregistered days. Checked hits still require their full key.
open import Agda.Builtin.Nat using (mod-helper)
index : Nat → Digit
index d = clock (mod-helper 0 4 d 4)

private
  data Unit : Set where star : Unit
  isZero : Nat → Set
  isZero zero = Unit
  isZero (suc n) = ⊥
  pred : Nat → Nat
  pred zero = 0
  pred (suc n) = n
  equal : (n m : Nat) → Decision (n ≡ m)
  equal zero zero = yes refl
  equal zero (suc _) = no (λ e → transport (cong isZero e) star)
  equal (suc _) zero = no (λ e → transport (cong isZero (sym e)) star)
  equal (suc n) (suc m) with equal n m
  ... | yes e = yes (cong suc e)
  ... | no f = no (λ e → f (cong pred e))

Hit : Nat → Set
Hit d = Σ Key (λ k → day k ≡ d)

seek : (d : Nat) → List Key → Maybe (Hit d)
seek d [] = nothing
seek d (k ∷ ks) with equal (day k) d
... | yes e = just (k , e)
... | no _ = seek d ks

find : (d : Nat) → Maybe (Hit d)
find d = seek d (buckets (index d))

strip : {d : Nat} → Maybe (Hit d) → Maybe Key
strip nothing = nothing
strip (just (k , _)) = just k

lookup : Nat → Maybe Key
lookup d = strip (find d)

-- Checked lookup returns the theorem family itself for a successful search.
query : Nat → Maybe Exercise
query d with lookup d
... | nothing = nothing
... | just k = just (lesson k)

-- Completeness is exhaustive over the closed key type. Each branch reduces
-- the actual hash, chain traversal, and the full date comparison.
complete : (k : Key) → lookup (day k) ≡ just k
complete k02 = refl
complete k04 = refl
complete k06 = refl
complete k09 = refl
complete k11 = refl
complete k14 = refl
complete k18 = refl
complete k22 = refl
complete k25 = refl
complete k27 = refl
complete k31 = refl
complete k36 = refl
complete k40 = refl
complete k42 = refl
complete k44 = refl
complete k47 = refl

fetch : (k : Key) → query (day k) ≡ just (lesson k)
fetch k02 = refl
fetch k04 = refl
fetch k06 = refl
fetch k09 = refl
fetch k11 = refl
fetch k14 = refl
fetch k18 = refl
fetch k22 = refl
fetch k25 = refl
fetch k27 = refl
fetch k31 = refl
fetch k36 = refl
fetch k40 = refl
fetch k42 = refl
fetch k44 = refl
fetch k47 = refl

-- A second presentation of the key, certified by its occupied bucket.
Address : Set
Address = Σ Digit (λ b → Σ Key (λ k → digest k ≡ b))

place : Key → Address
place k = digest k , k , refl

resolve : Address → Key
resolve x = fst (snd x)

place-resolve : (x : Address) → place (resolve x) ≡ x
place-resolve (b , k , p) i = p i , k , (λ j → p (i ∧ j))

storage : Key ≃ Address
storage = Inverse.equiv place resolve place-resolve (λ _ → refl)

address-read : (k : Key) → resolve (transport (ua storage) k) ≡ k
address-read k = cong resolve (β storage k)

read-through-glue : (k : Key) →
  query (day (resolve (transport (ua storage) k))) ≡ just (lesson k)
read-through-glue k = cong (λ t → query (day t)) (address-read k) ∙ fetch k

collision-chain : buckets d2 ≡ (k02 ∷ k22 ∷ k27 ∷ k42 ∷ k47 ∷ [])
collision-chain = refl

-- 52 belongs to the same bucket as the five keys above.
absent-same-bucket : lookup 52 ≡ nothing
absent-same-bucket = refl

absent-large : lookup 152587890625 ≡ nothing
absent-large = refl
