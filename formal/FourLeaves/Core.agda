{-# OPTIONS --cubical --safe #-}
module Core where

-- All later equalities are cubical paths. The only imports in this project
-- outside its own modules are primitives and builtins shipped with Agda.
open import Agda.Primitive using (Level; _⊔_)
open import Agda.Primitive.Cubical public using (I; i0; i1)
  renaming (primINeg to ~_; primHComp to hcomp; primTransp to transp)
open import Agda.Builtin.Cubical.Path public using (_≡_; PathP)
open import Agda.Builtin.Nat public using (Nat; zero; suc; _+_; _*_)
open import Agda.Builtin.Bool public using (Bool; true; false)
open import Agda.Builtin.List public using (List; []; _∷_)
open import Agda.Builtin.Sigma public using (Σ; _,_; fst; snd)

private
  variable
    ℓ k : Level
    A : Set ℓ
    B : Set k

infixr 5 _×_
_×_ : Set ℓ → Set k → Set (ℓ ⊔ k)
A × B = Σ A (λ _ → B)

data ⊥ : Set where

infix 3 ¬_
¬_ : Set → Set
¬ A = A → ⊥

refl : {x : A} → x ≡ x
refl {x = x} _ = x

sym : {x y : A} → x ≡ y → y ≡ x
sym p i = p (~ i)

cong : (f : A → B) {x y : A} → x ≡ y → f x ≡ f y
cong f p i = f (p i)

infixr 30 _∙_
_∙_ : {x y z : A} → x ≡ y → y ≡ z → x ≡ z
_∙_ {x = x} p q i = hcomp (λ j → λ { (i = i0) → x ; (i = i1) → q j }) (p i)

transport : {A B : Set ℓ} → A ≡ B → A → B
transport p = transp (λ i → p i) i0
