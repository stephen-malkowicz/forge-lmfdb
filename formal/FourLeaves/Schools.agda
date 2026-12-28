{-# OPTIONS --cubical --safe #-}
module Schools where

open import Core
open import Calendar
open import Numbering
open import Glue
import Capacity as C

-- Two presentations of a finite witness. The path computes the calendar
-- reading itself, so replacing the presentation also moves actual data.
calendar≃ : (n : Nat) → Plan n ≃ Table n
calendar≃ n = Inverse.equiv encode decode encode-decode decode-encode

calendarPath : (n : Nat) → Plan n ≡ Table n
calendarPath n = ua (calendar≃ n)

reading : {n : Nat} (p : Plan n) → transport (calendarPath n) p ≡ encode p
reading {n} = β (calendar≃ n)

printing : transport (calendarPath 16) schedule ≡ square
printing = reading schedule ∙ read-bells

ordinal≃ : (n : Nat) → Table n ≃ C.Fin (size n)
ordinal≃ n = Inverse.equiv rank (unrank {n}) (rank-unrank {n}) unrank-rank

numbered : (n : Nat) → Plan n ≡ C.Fin (size n)
numbered n = calendarPath n ∙ ua (ordinal≃ n)

-- A plan and a table have a common finite sample space, enumerated
-- without repeats. A uniform draw from either is coupled by this change
-- of coordinates. No sampling axiom or numerical probability is needed.
module Experiment (n : Nat) where
  Ticket = C.Fin (size n)
  Report = Plan n × Table n
  plan : Ticket → Plan n
  plan i = decode (unrank {n} i)
  ticket : Plan n → Ticket
  ticket p = rank (encode p)

  plan-ticket : (p : Plan n) → plan (ticket p) ≡ p
  plan-ticket p = cong decode (unrank-rank (encode p)) ∙ decode-encode p

  ticket-plan : (i : Ticket) → ticket (plan i) ≡ i
  ticket-plan i = cong rank (encode-decode (unrank {n} i)) ∙ rank-unrank {n} i

  fair : Ticket ≃ Plan n
  fair = Inverse.equiv plan ticket plan-ticket ticket-plan

  north : Plan n → Report
  north p = p , encode p
  south : Table n → Report
  south t = decode t , t

  -- Different orders of preparation become the same published ledger.
  ledgerN ledgerS : Ticket → Report
  ledgerN i = north (plan i)
  ledgerS i = south (unrank {n} i)

  joint : ledgerN ≡ ledgerS
  joint j i = plan i , encode-decode (unrank {n} i) j

  -- Even a test on the entire finite ledger receives equal arguments.
  audit : {R : Set} (test : (Ticket → Report) → R) →
          test ledgerN ≡ test ledgerS
  audit test = cong test joint

  no-verdict : {R : Set} (test : (Ticket → Report) → R) {a b : R}
             → ¬ (a ≡ b) → test ledgerN ≡ a → test ledgerS ≡ b → ⊥
  no-verdict test diff left right = diff (sym left ∙ audit test ∙ right)

  -- Freezing both proposed inputs lets us compare the interventions.
  agree : (p : Plan n) (t : Table n) → encode p ≡ t → north p ≡ south t
  agree p t e j = (sym (decode-encode p) ∙ cong decode e) j , e j
  recover-answer : (p : Plan n) (t : Table n) → north p ≡ south t → encode p ≡ t
  recover-answer p t = cong snd

  -- For each selected table, a scheduler can arrange all dates.
  retrospective : (t : Table n) → Σ (Plan n) (λ p → encode p ≡ t)
  retrospective t = decode t , encode-decode t

  -- Sealing the schedule leaves exactly one target. This also supplies
  -- its ticket. The numerator for one sealed plan is exactly one.
  one-hit : (p : Plan n) → Σ Ticket (λ i → (unrank {n} i ≡ encode p)
                    × ((j : Ticket) → unrank {n} j ≡ encode p → j ≡ i))
  one-hit p = ticket p , unrank-rank (encode p) ,
              (λ j h → sym (rank-unrank {n} j) ∙ cong rank h)

  tables-distinct : C.Injective (unrank {n})
  tables-distinct {i} {j} e = sym (rank-unrank {n} i) ∙ cong rank e ∙ rank-unrank {n} j

  -- No enumeration or reduction of a 152-billion-element datatype.
  limited : {m : Nat} (read : C.Fin m → Table n) (send : Ticket → C.Fin m) →
            C.Correct {k = size n} {m = m} (unrank {n}) read send → size n C.≤ m
  limited {m} read send = C.capacity {k = size n} {m = m} (unrank {n}) read send tables-distinct

  table-eq : C.Discrete (Table n)
  table-eq t u with C.fin-eq {size n} (rank t) (rank u)
  ... | C.no ne = C.no (λ p → ne (cong rank p))
  ... | C.yes p = C.yes (sym (unrank-rank t) ∙ cong (unrank {n}) p ∙ unrank-rank u)

  failure : {m : Nat} (read : C.Fin m → Table n) (send : Ticket → C.Fin m) →
            m C.< size n → Σ Ticket (λ i → ¬ (read (send i) ≡ unrank {n} i))
  failure {m} read send =
    C.missed-target {k = size n} {m = m} (unrank {n}) read send table-eq tables-distinct

-- The examiner is moved outside the room. A single fixed schedule fails
-- against a specific alternative target at every positive length.
private
  data Unit : Set where star : Unit
  startsZero : Digit → Set
  startsZero d0 = Unit
  startsZero _  = ⊥
  hd : {n : Nat} → Table n → Digit
  hd ε = d0
  hd (x ∷ᵥ _) = x
  change : Digit → Digit
  change d0 = d1
  change _  = d0
  different : (x : Digit) → ¬ (x ≡ change x)
  different d0 e = transport (cong startsZero e) star
  different d1 e = transport (cong startsZero (sym e)) star
  different d2 e = transport (cong startsZero (sym e)) star
  different d3 e = transport (cong startsZero (sym e)) star
  different d4 e = transport (cong startsZero (sym e)) star

alter : {n : Nat} → Table n → Table n
alter ε = ε
alter (x ∷ᵥ xs) = change x ∷ᵥ xs

private
  Positive : Nat → Set
  Positive zero = ⊥
  Positive (suc n) = Unit
  changed : {n : Nat} (t : Table n) → Positive n → ¬ (t ≡ alter t)
  changed ε ()
  changed (x ∷ᵥ xs) _ e = different x (cong hd e)

altered : {n : Nat} (t : Table (suc n)) → ¬ (t ≡ alter t)
altered t = changed t star

miss : {n : Nat} (p : Plan (suc n)) → Σ (Table (suc n)) (λ t → ¬ (encode p ≡ t))
miss p = alter (encode p) , altered (encode p)

no-seal : (n : Nat) → ¬ (Σ (Plan (suc n)) (λ p → (t : Table (suc n)) → encode p ≡ t))
no-seal n (p , all) = snd (miss p) (all (fst (miss p)))

empty-seal : Σ (Plan 0) (λ p → (t : Table 0) → encode p ≡ t)
empty-seal = ε , λ t → cong (unrank {0}) (sole (rank t)) ∙ unrank-rank t
  where
    sole : (i : C.Fin 1) → C.fz ≡ i
    sole C.fz = refl
    sole (C.fs ())

-- One intervention separates the two mechanisms even though joint holds.
intervention : {n : Nat} (p : Plan (suc n)) →
  ¬ (Experiment.north (suc n) p ≡ Experiment.south (suc n) (alter (encode p)))
intervention {n} p e =
  altered (encode p) (Experiment.recover-answer (suc n) p (alter (encode p)) e)
