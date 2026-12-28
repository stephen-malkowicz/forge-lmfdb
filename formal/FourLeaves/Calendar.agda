{-# OPTIONS --cubical --safe #-}

module Calendar where

open import Core
open import Agda.Builtin.Int using (Int; pos; negsuc)

-- A gap records an actual wait of one to five days. A residue records
-- the day of the week. In particular, the residue 0 and a zero wait
-- are different notions. No constructor permits a zero wait.
data Gap : Set where
  g1 g2 g3 g4 g5 : Gap

data Digit : Set where
  d0 d1 d2 d3 d4 : Digit

infixr 5 _∷ᵥ_
data Vec (A : Set) : Nat → Set where
  ε    : Vec A 0
  _∷ᵥ_ : {n : Nat} → A → Vec A n → Vec A (suc n)

Plan Table : Nat → Set
Plan  = Vec Gap
Table = Vec Digit

gapDays : Gap → Nat
gapDays g1 = 1
gapDays g2 = 2
gapDays g3 = 3
gapDays g4 = 4
gapDays g5 = 5

digitValue : Digit → Nat
digitValue d0 = 0
digitValue d1 = 1
digitValue d2 = 2
digitValue d3 = 3
digitValue d4 = 4

mapVec : {A B : Set} {n : Nat} → (A → B) → Vec A n → Vec B n
mapVec f ε = ε
mapVec f (x ∷ᵥ xs) = f x ∷ᵥ mapVec f xs

-- The five-day clock. Rotation has a computational inverse.
private
  tick back : Digit → Digit
  tick d0 = d1
  tick d1 = d2
  tick d2 = d3
  tick d3 = d4
  tick d4 = d0

  back d0 = d4
  back d1 = d0
  back d2 = d1
  back d3 = d2
  back d4 = d3

  back-tick : (d : Digit) → back (tick d) ≡ d
  back-tick d0 = refl
  back-tick d1 = refl
  back-tick d2 = refl
  back-tick d3 = refl
  back-tick d4 = refl

  tick-back : (d : Digit) → tick (back d) ≡ d
  tick-back d0 = refl
  tick-back d1 = refl
  tick-back d2 = refl
  tick-back d3 = refl
  tick-back d4 = refl

advance : Nat → Digit → Digit
advance zero    d = d
advance (suc n) d = tick (advance n d)

retreat : Nat → Digit → Digit
retreat zero    d = d
retreat (suc n) d = retreat n (back d)

clock : Nat → Digit
clock n = advance n d0

private
  retreat-advance : (n : Nat) (d : Digit) → retreat n (advance n d) ≡ d
  retreat-advance zero d = refl
  retreat-advance (suc n) d =
    cong (retreat n) (back-tick (advance n d)) ∙ retreat-advance n d

  advance-retreat : (n : Nat) (d : Digit) → advance n (retreat n d) ≡ d
  advance-retreat zero d = refl
  advance-retreat (suc n) d =
    cong tick (advance-retreat n (back d)) ∙ tick-back d

  recover : Digit → Gap
  recover d0 = g5
  recover d1 = g1
  recover d2 = g2
  recover d3 = g3
  recover d4 = g4

  recover-clock : (g : Gap) → recover (clock (gapDays g)) ≡ g
  recover-clock g1 = refl
  recover-clock g2 = refl
  recover-clock g3 = refl
  recover-clock g4 = refl
  recover-clock g5 = refl

  clock-recover : (d : Digit) → clock (gapDays (recover d)) ≡ d
  clock-recover d0 = refl
  clock-recover d1 = refl
  clock-recover d2 = refl
  clock-recover d3 = refl
  clock-recover d4 = refl

  clock-value : (d : Digit) → clock (digitValue d) ≡ d
  clock-value d0 = refl
  clock-value d1 = refl
  clock-value d2 = refl
  clock-value d3 = refl
  clock-value d4 = refl

-- Reading a bell and prescribing its date are inverse operations at
-- every possible starting day, including the end of the week.
ring : Digit → Gap → Digit
ring d g = advance (digitValue d) (clock (gapDays g))

wait : Digit → Digit → Gap
wait d e = recover (retreat (digitValue d) e)

ring-wait : (d e : Digit) → ring d (wait d e) ≡ e
ring-wait d e =
  cong (advance (digitValue d)) (clock-recover (retreat (digitValue d) e))
  ∙ advance-retreat (digitValue d) e

wait-ring : (d : Digit) (g : Gap) → wait d (ring d g) ≡ g
wait-ring d g =
  cong recover (retreat-advance (digitValue d) (clock (gapDays g)))
  ∙ recover-clock g

encodeFrom : {n : Nat} → Digit → Plan n → Table n
encodeFrom d ε = ε
encodeFrom d (g ∷ᵥ gs) = ring d g ∷ᵥ encodeFrom (ring d g) gs

decodeFrom : {n : Nat} → Digit → Table n → Plan n
decodeFrom d ε = ε
decodeFrom d (e ∷ᵥ es) = wait d e ∷ᵥ decodeFrom e es

encode-decodeFrom : {n : Nat} (d : Digit) (t : Table n)
                  → encodeFrom d (decodeFrom d t) ≡ t
encode-decodeFrom d ε = refl
encode-decodeFrom d (e ∷ᵥ es) =
  cong (λ x → x ∷ᵥ encodeFrom x (decodeFrom e es)) (ring-wait d e)
  ∙ cong (e ∷ᵥ_) (encode-decodeFrom e es)

decode-encodeFrom : {n : Nat} (d : Digit) (p : Plan n)
                  → decodeFrom d (encodeFrom d p) ≡ p
decode-encodeFrom d ε = refl
decode-encodeFrom d (g ∷ᵥ gs) i =
  wait-ring d g i ∷ᵥ decode-encodeFrom (ring d g) gs i

encode : {n : Nat} → Plan n → Table n
encode = encodeFrom d0

decode : {n : Nat} → Table n → Plan n
decode = decodeFrom d0

encode-decode : {n : Nat} (t : Table n) → encode (decode t) ≡ t
encode-decode = encode-decodeFrom d0

decode-encode : {n : Nat} (p : Plan n) → decode (encode p) ≡ p
decode-encode = decode-encodeFrom d0

-- Link the cyclic representation to ordinary cumulative dates.
datesFrom : {n : Nat} → Nat → Plan n → Vec Nat n
datesFrom b ε = ε
datesFrom b (g ∷ᵥ gs) = (gapDays g + b) ∷ᵥ datesFrom (gapDays g + b) gs

private
  advance-tick : (n : Nat) (d : Digit) → advance n (tick d) ≡ tick (advance n d)
  advance-tick zero d = refl
  advance-tick (suc n) d = cong tick (advance-tick n d)

  rotations : (m n : Nat) (d : Digit) →
              advance m (advance n d) ≡ advance n (advance m d)
  rotations zero n d = refl
  rotations (suc m) n d =
    cong tick (rotations m n d) ∙ sym (advance-tick n (advance m d))

  advance-sum : (m n : Nat) (d : Digit) →
                advance (m + n) d ≡ advance m (advance n d)
  advance-sum zero n d = refl
  advance-sum (suc m) n d = cong tick (advance-sum m n d)

clock-step : (b : Nat) (g : Gap) → ring (clock b) g ≡ clock (gapDays g + b)
clock-step b g =
  rotations (digitValue (clock b)) (gapDays g) d0
  ∙ (cong (advance (gapDays g)) (clock-value (clock b))
     ∙ sym (advance-sum (gapDays g) b d0))

clock-law : {n : Nat} (b : Nat) (p : Plan n)
          → encodeFrom (clock b) p ≡ mapVec clock (datesFrom b p)
clock-law b ε = refl
clock-law b (g ∷ᵥ gs) =
  cong (λ x → x ∷ᵥ encodeFrom x gs) (clock-step b g)
  ∙ cong (clock (gapDays g + b) ∷ᵥ_) (clock-law (gapDays g + b) gs)

-- The compositor's bill. All three fixtures are written independently.
dates : Vec Nat 16
dates =
   2 ∷ᵥ  4 ∷ᵥ  6 ∷ᵥ  9 ∷ᵥ
  11 ∷ᵥ 14 ∷ᵥ 18 ∷ᵥ 22 ∷ᵥ
  25 ∷ᵥ 27 ∷ᵥ 31 ∷ᵥ 36 ∷ᵥ
  40 ∷ᵥ 42 ∷ᵥ 44 ∷ᵥ 47 ∷ᵥ ε

schedule : Plan 16
schedule =
  g2 ∷ᵥ g2 ∷ᵥ g2 ∷ᵥ g3 ∷ᵥ
  g2 ∷ᵥ g3 ∷ᵥ g4 ∷ᵥ g4 ∷ᵥ
  g3 ∷ᵥ g2 ∷ᵥ g4 ∷ᵥ g5 ∷ᵥ
  g4 ∷ᵥ g2 ∷ᵥ g2 ∷ᵥ g3 ∷ᵥ ε

square : Table 16
square =
  d2 ∷ᵥ d4 ∷ᵥ d1 ∷ᵥ d4 ∷ᵥ
  d1 ∷ᵥ d4 ∷ᵥ d3 ∷ᵥ d2 ∷ᵥ
  d0 ∷ᵥ d2 ∷ᵥ d1 ∷ᵥ d1 ∷ᵥ
  d0 ∷ᵥ d2 ∷ᵥ d4 ∷ᵥ d2 ∷ᵥ ε

dates-agree : datesFrom 0 schedule ≡ dates
dates-agree = refl

read-dates : mapVec clock dates ≡ square
read-dates = refl

read-bells : encode schedule ≡ square
read-bells = refl

recover-bells : decode square ≡ schedule
recover-bells = refl

-- Laplace expansion in row-major order. Keep the even and odd
-- permutation sums apart until the final subtraction.
private
  even3 odd3 : Nat → Nat → Nat → Nat → Nat → Nat → Nat → Nat → Nat → Nat
  even3 a b c d e f g h i = a * e * i + b * f * g + c * d * h
  odd3  a b c d e f g h i = c * e * g + b * d * i + a * f * h

  difference : Nat → Nat → Int
  difference a zero = pos a
  difference zero (suc b) = negsuc b
  difference (suc a) (suc b) = difference a b

  -- Eliminate one coordinate at a time, including on transported vectors.
  Args : Nat → Set
  Args zero = Nat
  Args (suc n) = Nat → Args n

  feed : {n : Nat} → Args n → Vec Nat n → Nat
  feed f ε = f
  feed f (a ∷ᵥ as) = feed (f a) as

even4 odd4 : Vec Nat 16 → Nat
even4 = feed {16} (λ a b c d e f g h i j k l m n o p →
  a * even3 f g h j k l n o p + b * odd3 e g h i k l m o p
  + c * even3 e f h i j l m n p + d * odd3 e f g i j k m n o)

odd4 = feed {16} (λ a b c d e f g h i j k l m n o p →
  a * odd3 f g h j k l n o p + b * even3 e g h i k l m o p
  + c * odd3 e f h i j l m n p + d * even3 e f g i j k m n o)

det4 : Table 16 → Int
det4 t = difference (even4 v) (odd4 v)
  where
  v = mapVec digitValue t

-- negsuc 17 is the signed integer −18.
determinant : det4 (mapVec clock dates) ≡ negsuc 17
determinant = refl

-- The two natural sums differ by 2 modulo 5, in the indicated order.
determinant-residue : clock (even4 (mapVec digitValue square))
                    ≡ advance 2 (clock (odd4 (mapVec digitValue square)))
determinant-residue = refl
