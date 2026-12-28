{-# OPTIONS --cubical --safe #-}
module Glue where

open import Core
open import Agda.Primitive.Cubical renaming (primIMax to _∨_; primIMin to _∧_)
open import Agda.Builtin.Cubical.Sub using (inS)
open import Agda.Builtin.Cubical.HCompU using (module Helpers)
open Helpers using (fiber; hfill)
open import Agda.Builtin.Cubical.Glue public using (_≃_; isEquiv; equiv-proof; primGlue)

-- A two-sided computational inverse induces an actual equivalence.
-- We retract the fiber onto a based path type and give the contraction.
-- The path coordinate must also contract. No proof irrelevance is assumed.
module Inverse {A B : Set} (f : A → B) (g : B → A)
               (s : (y : B) → f (g y) ≡ y)
               (r : (x : A) → g (f x) ≡ x) where
  recover : {u v : B} → g u ≡ g v → u ≡ v
  recover {u} {v} q i =
    hcomp (λ j → λ { (i = i0) → s u j ; (i = i1) → s v j }) (f (q i))

  recover-law : {u v : B} (p : u ≡ v) → recover (cong g p) ≡ p
  recover-law {u} {v} p k i =
    hcomp (λ j → λ { (i = i0) → s u (k ∨ j)
                    ; (i = i1) → s v (k ∨ j)
                    ; (k = i1) → p i }) (s (p i) k)

  module At (y : B) where
    Based = Σ A (λ x → x ≡ g y)
    base : Based
    base = g y , refl

    shrink : (w : Based) → base ≡ w
    shrink (x , q) k = q (~ k) , λ i → q ((~ k) ∨ i)

    wall : (x : A) (p : f x ≡ y) (i j : I) → A
    wall x p i = hfill (λ j → λ { (i = i0) → r x j
                                 ; (i = i1) → g y }) (inS (g (p i)))

    project : fiber f y → Based
    project (x , p) = x , λ i → wall x p i i1

    rewind : (x : A) → x ≡ g y → g (f x) ≡ g y
    rewind x q i = hcomp (λ j → λ { (i = i0) → r x (~ j)
                                   ; (i = i1) → g y }) (q i)

    embed : Based → fiber f y
    embed (x , q) = x , recover (rewind x q)

    cancel : (x : A) (p : f x ≡ y) →
             rewind x (λ i → wall x p i i1) ≡ cong g p
    cancel x p k i =
      hcomp (λ j → λ { (i = i0) → r x ((~ j) ∧ (~ k))
                      ; (i = i1) → g y
                      ; (k = i1) → g (p i) }) (wall x p i (~ k))

    retract : (v : fiber f y) → embed (project v) ≡ v
    retract (x , p) i = x , (cong (recover {f x} {y}) (cancel x p) ∙ recover-law p) i

    contract : (v : fiber f y) → embed base ≡ v
    contract v = cong embed (shrink (project v)) ∙ retract v

  equiv : A ≃ B
  equiv .fst = f
  equiv .snd .equiv-proof y = At.embed y (At.base y) , At.contract y

identity : {A : Set} → A ≃ A
identity = Inverse.equiv (λ x → x) (λ x → x) (λ _ → refl) (λ _ → refl)

-- The change of coordinates is a line in the universe, built with Glue.
ua : {A B : Set} → A ≃ B → A ≡ B
ua {A} {B} e i = primGlue B {φ = (~ i) ∨ i}
  (λ { (i = i0) → A ; (i = i1) → B })
  (λ { (i = i0) → e ; (i = i1) → identity })

β : {A B : Set} (e : A ≃ B) (x : A) → transport (ua e) x ≡ fst e x
β {B = B} e x i = transp (λ _ → B) i (fst e x)
