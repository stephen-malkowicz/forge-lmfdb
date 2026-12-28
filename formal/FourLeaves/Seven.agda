{-# OPTIONS --cubical --safe #-}
module Seven where

open import Core
open import Agda.Builtin.Int using (Int; pos; negsuc)

-- Day 6. In each operand use row-major coordinates 11, 12, 21, 22.
-- A grid stores all sixteen coefficients of Σᵢⱼ Bᵢⱼ Xᵢ Yⱼ.
-- A pair (p,n) counts positive and negative copies of a monomial.
Signed : Set
Signed = Nat × Nat

data Row (A : Set) : Set where
  row : A → A → A → A → Row A

Grid : Set
Grid = Row (Row Signed)

private
  map : {A B : Set} → (A → B) → Row A → Row B
  map f (row a b c d) = row (f a) (f b) (f c) (f d)

  zip : {A B C : Set} → (A → B → C) → Row A → Row B → Row C
  zip f (row a b c d) (row e u g h) = row (f a e) (f b u) (f c g) (f d h)

  plus minus times : Signed → Signed → Signed
  plus  (a , b) (c , d) = a + c , b + d
  minus (a , b) (c , d) = a + d , b + c
  times (a , b) (c , d) = a * c + b * d , a * d + b * c

  cancel : Nat → Nat → Signed
  cancel a zero = a , zero
  cancel zero (suc b) = zero , suc b
  cancel (suc a) (suc b) = cancel a b

  net : Signed → Signed
  net (p , n) = cancel p n

  z u : Signed
  z = 0 , 0
  u = 1 , 0

  -- The same four basis selectors work on the left and on the right.
  a b c d : Row Signed
  a = row u z z z
  b = row z u z z
  c = row z z u z
  d = row z z z u

  infixl 6 _⊞_ _⊟_ _⊕_ _⊖_
  infixl 7 _⊗_
  _⊞_ _⊟_ : Row Signed → Row Signed → Row Signed
  _⊞_ = zip plus
  _⊟_ = zip minus

  _⊕_ _⊖_ : Grid → Grid → Grid
  _⊕_ = zip (zip plus)
  _⊖_ = zip (zip minus)

  -- Multiplying two linear forms creates their outer product.
  _⊗_ : Row Signed → Row Signed → Grid
  x ⊗ y = map (λ s → map (times s) y) x

-- Seven shared products, written once each.
m1 m2 m3 m4 m5 m6 m7 : Grid
m1 = (a ⊞ d) ⊗ (a ⊞ d)
m2 = (c ⊞ d) ⊗ a
m3 = a ⊗ (b ⊟ d)
m4 = d ⊗ (c ⊟ a)
m5 = (a ⊞ b) ⊗ d
m6 = (c ⊟ a) ⊗ (a ⊞ b)
m7 = (b ⊟ d) ⊗ (c ⊞ d)

seven11 seven12 seven21 seven22 : Grid
seven11 = m1 ⊕ m4 ⊖ m5 ⊕ m7
seven12 = m3 ⊕ m5
seven21 = m2 ⊕ m4
seven22 = m1 ⊖ m2 ⊕ m3 ⊕ m6

-- Two direct products in each of four entries.
eight11 eight12 eight21 eight22 : Grid
eight11 = a ⊗ a ⊕ b ⊗ c
eight12 = a ⊗ b ⊕ b ⊗ d
eight21 = c ⊗ a ⊕ d ⊗ c
eight22 = c ⊗ b ⊕ d ⊗ d

canon : Grid → Grid
canon = map (map net)

-- Each proof reduces all sixteen coefficients. No sampled input is used.
c11 : canon seven11 ≡ canon eight11
c11 = refl

c12 : canon seven12 ≡ canon eight12
c12 = refl

c21 : canon seven21 ≡ canon eight21
c21 = refl

c22 : canon seven22 ≡ canon eight22
c22 = refl

seven eight : Row Grid
seven = row seven11 seven12 seven21 seven22
eight = row eight11 eight12 eight21 eight22

coefficients : Row Grid → Row Grid
coefficients = map canon

all-coefficients : coefficients seven ≡ coefficients eight
all-coefficients i = row (c11 i) (c12 i) (c21 i) (c22 i)

-- Contract the coefficient grids with arbitrary signed scalar inputs.
-- This specifies numerical meaning, without charging the contraction
-- as an implementation of the seven-product schedule.
private
  asInt : Signed → Int
  asInt (p , n) with cancel p n
  ... | (k , zero) = pos k
  ... | (_ , suc k) = negsuc k

  dot : Row Signed → Row Signed → Signed
  dot x y with zip times x y
  ... | row i j k l = plus (plus i j) (plus k l)

  contract : Row Signed → Row Signed → Grid → Int
  contract x y g = asInt (dot x (map (dot y) g))

evaluate : Row Grid → Row Signed → Row Signed → Row Int
evaluate gs x y = map (contract x y) (map canon gs)

apply-coefficients : (x y : Row Signed) → coefficients seven ≡ coefficients eight →
                     evaluate seven x y ≡ evaluate eight x y
apply-coefficients x y = cong (map (contract x y))

numeric-result : (x y : Row Signed) → evaluate seven x y ≡ evaluate eight x y
numeric-result x y = apply-coefficients x y all-coefficients
