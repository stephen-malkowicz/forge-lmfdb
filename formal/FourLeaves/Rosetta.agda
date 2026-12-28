{-# OPTIONS --cubical --safe #-}
module Rosetta where

open import Core
open import Calendar
open import Knowledge
open import Agda.Builtin.String public using (String; primStringToList; primStringFromList; primShowNat)
  renaming (primStringAppend to _++_)
open import Agda.Builtin.Char using (Char)
open import Agda.Builtin.Int using (negsuc)

-- A concordance for reading the formal development in either direction.
-- Every card has both a stable key and a mathematical exercise at that key.
-- The sentences are reading aids. Only terms in their types are proofs.
record Card : Set where
  constructor card
  field
    dayNo : Nat
    incipit image notion anchor : String
    level : Nat
    requires : List Key
    positive negativeText limit : String
open Card public

gloss : Key → Card
gloss k02 = card 2 "Readers" "The room"
  "Inputs and choices" "Board.run" 1 ([])
  "An identical zero-gate program gives an identical value."
  "Different outputs refute identity of the selected program."
  "The two constants do not select the requested output wire."
gloss k04 = card 4 "Each" "The designated number"
  "Construction versus designation" "Board.write-law" 2 (k02 ∷ [])
  "An explicit writer that emits n within budget certifies a program for n."
  "If no program in the budget emits n then the proposed writer cannot do so."
  "One successor per gate is sufficient. This gives no minimum."
gloss k06 = card 6 "Among" "The visiting mathematician"
  "Bilinear coefficients" "Seven.all-coefficients" 1 (k04 ∷ [])
  "Agreement on all 64 signed coefficients gives agreement of all four contractions."
  "One unequal output on any inputs would refute coefficient agreement."
  "All coefficients agree. This does not bound the effort of discovering the formula."
gloss k09 = card 9 "During" "The exemption"
  "Instruction order" "Board.order-matters" 1 (k02 ∷ k06 ∷ [])
  "Equal programs compute equal values."
  "The computed values 4 and 2 exclude equality of the two programs."
  "The same two operations in different order need not agree."
gloss k11 = card 11 "The" "The five-day week"
  "Positive gap and residue" "Calendar.ring-wait" 1 (k02 ∷ [])
  "A correct wait formula supplies a legal gap reaching the chosen residue."
  "An unreachable residue would refute the wait formula there."
  "A repeated weekday uses five days. No zero wait is admitted."
gloss k14 = card 14 "Here" "The silent days"
  "Inverse calendar reading" "Calendar.decode-encode" 1 (k11 ∷ [])
  "If the readouts agree then the schedules agree."
  "Different schedules force different readouts."
  "This converse uses the bounded positive gaps. Counting rings drops their timing."
gloss k18 = card 18 "Every" "The register"
  "Ordinal representation" "Numbering.rank-unrank" 1 (k14 ∷ [])
  "Equal ticket numbers identify equal tables."
  "Distinct tables must have distinct ticket numbers."
  "There are exactly 5^n tickets. The first entry is the least significant digit."
gloss k22 = card 22 "During" "The compositor"
  "Transport of the actual witness" "Schools.printing" 3 (k14 ∷ k18 ∷ [])
  "A schedule encoding the printed square transports to a table with determinant -18."
  "Any other determinant excludes that reading."
  "Equal determinants alone do not identify a square."
gloss k25 = card 25 "At" "The two schools"
  "Coupling of preparation orders" "Schools.Experiment.agree" 1 (k14 ∷ [])
  "Compatible choices give exactly the same pair of dates and entries."
  "Different reports refute compatibility of those choices."
  "Projection to the second component proves the converse."
gloss k27 = card 27 "To" "The commission"
  "Joint ledger" "Schools.Experiment.joint" 3 (k18 ∷ k25 ∷ [])
  "Pairing the same ticket by the inverse schedule gives equal reports."
  "A mismatch at that ticket would rule out the proposed pairing."
  "The ticket bijections cover the complete uniform experiment."
gloss k31 = card 31 "Even" "The accomplished student"
  "Extensional observation" "Schools.Experiment.audit" 3 (k27 ∷ [])
  "Equal ledgers agree under every fixed Boolean audit of the complete ledger."
  "A distinguishing audit would refute ledger equality."
  "The order of preparation is outside the published record."
gloss k36 = card 36 "Seal" "The almanac"
  "Distinct-target capacity" "Coverage.Rate.bound" 4 (k18 ∷ k25 ∷ k31 ∷ [])
  "Distinct targets with correct decoding through m messages have count at most m."
  "A strict excess excludes the two premises together. Under correctness find a duplicate. Under distinctness and decidable equality find a miss."
  "Uniform coverage uses distinct targets over 5^n. Only the exact integer bound is needed."
gloss k40 = card 40 "Many" "The selected archive"
  "Order of quantifiers" "Selection.never-settles" 5 (k36 ∷ [])
  "Eventual success excludes later failures beyond every threshold."
  "Witnessed failures beyond every threshold refute eventual success."
  "For either constant rule there are also arbitrarily late wins."
gloss k42 = card 42 "Of" "The new index"
  "Local arithmetic recurrence" "Recurrence.Local.local-disagrees" 1 (k14 ∷ k40 ∷ [])
  "Two equal initial readings determine the same sequence at one label."
  "One unequal later coefficient refutes equality of the local readings."
  "The Boolean countermodel leaves an unseen label free. This concerns formal local factors alone."
gloss k44 = card 44 "Do" "The first omission"
  "Finite program search" "Least.first-excluded" 4 (k04 ∷ k09 ∷ k36 ∷ [])
  "A program with at most s gates cannot emit the least missing number at budget s."
  "Producing that number rules out having at most s gates."
  "An explicit successor construction needs exactly s+1 gates. The search for it is priced separately."
gloss k47 = card 47 "Visitors" "The examiner outside"
  "Information surviving an observation" "Restatement.Examiner.obstruction" 6 (k22 ∷ k31 ∷ k40 ∷ k42 ∷ k44 ∷ [])
  "A correct solver given equal observations must supply equal answers."
  "A pair with equal observations and unequal answers excludes a solver using only those observations."
  "A section makes fiber invariance sufficient. The section is extra data."

day : Key → Nat
day k = dayNo (gloss k)

toList : {A : Set} {n : Nat} → Vec A n → List A
toList ε = []
toList (x ∷ᵥ xs) = x ∷ toList xs

initial : String → Char
initial s with primStringToList s
... | [] = '?'
... | c ∷ cs = c

initials : {n : Nat} → Vec String n → String
initials words = primStringFromList (toList (mapVec initial words))

titles : Vec String 5
titles = "Four Leaves from the Lesser Arithmetic" ∷ᵥ "Of gifts" ∷ᵥ
  "Regulations concerning the bell" ∷ᵥ "Government of the two schools" ∷ᵥ
  "Education of the examiner" ∷ᵥ ε

signature : initials titles ≡ "FORGE"
signature = refl

instruction : initials (mapVec (λ k → incipit (gloss k)) order) ≡ "READTHEDATESMODV"
instruction = refl

register : Vec Nat 16
register = mapVec day order

calendar-linked : register ≡ dates
calendar-linked = refl

printed-table : mapVec clock register ≡ square
printed-table = cong (mapVec clock) calendar-linked ∙ read-dates

bill : det4 (mapVec clock register) ≡ negsuc 17
bill = cong det4 printed-table ∙ sym (cong det4 read-dates) ∙ determinant

-- The crosswalk packs the actual formal lesson next to its reading.
entry : Key → Card × Exercise
entry k = gloss k , lesson k
