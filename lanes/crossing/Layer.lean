import Std
set_option autoImplicit false
namespace ForgeLayer
/- One cost per ordered label pair. A missing pair can be given any cost
   above every active threshold. Weights are scaled nonnegative integers. -/
def cdf (h : Nat) : List Nat → Nat
  | [] => 0
  | c::xs => (if c ≤ h then 1 else 0) + cdf h xs

def mass (w : Nat → Nat) : List Nat → Nat
  | [] => 0
  | c::xs => w c + mass w xs

def weight (base : Nat) (d : Nat → Nat) : List Nat → Nat → Nat
  | [], _ => base
  | h::hs, c => (if c ≤ h then d h else 0) + weight base d hs c

theorem lower (w : Nat → Nat) (mono : ∀ i j, i ≤ j → w j ≤ w i)
    (h : Nat) (xs : List Nat) : w h * cdf h xs ≤ mass w xs := by
  induction xs with
  | nil => simp [cdf, mass]
  | cons c xs ih =>
    simp only [cdf, mass, Nat.mul_add]
    apply Nat.add_le_add _ ih
    split
    · rename_i he
      simpa using mono c h he
    · simp

theorem step (h : Nat) (hs : List Nat) (base : Nat) (d : Nat → Nat)
    (xs : List Nat) :
    mass (weight base d (h::hs)) xs =
    d h * cdf h xs + mass (weight base d hs) xs := by
  induction xs with
  | nil => simp [cdf, mass]
  | cons c xs ih =>
    simp only [cdf, mass, Nat.mul_add, ih]
    rw [weight]
    split <;> simp <;> omega

theorem layers (base : Nat) (d : Nat → Nat) (hs xs : List Nat) :
    mass (weight base d hs) xs =
    base * xs.length + (hs.map fun h => d h * cdf h xs).sum := by
  induction hs with
  | nil =>
    simp only [List.map_nil, List.sum_nil, Nat.add_zero]
    induction xs with
    | nil => simp [mass]
    | cons c xs ih =>
      simp only [mass, List.length_cons, Nat.mul_succ, ih]
      rw [weight]
      omega
  | cons h hs ih =>
    rw [step, ih, List.map_cons, List.sum_cons]
    omega

theorem one_budget (base : Nat) (d w : Nat → Nat) (hs xs : List Nat)
    (K : Nat) (baseBound : base * xs.length ≤ K)
    (increments : ∀ h ∈ hs, d h ≤ w h)
    (excess : (hs.length + 1) * K < mass (weight base d hs) xs) :
    ∃ h ∈ hs, K < w h * cdf h xs := by
  apply Classical.byContradiction
  intro none
  have each : ∀ h ∈ hs, d h * cdf h xs ≤ K := by
    intro h hh
    have le : w h * cdf h xs ≤ K :=
      Nat.le_of_not_lt (fun lt => none ⟨h,hh,lt⟩)
    exact Nat.le_trans (Nat.mul_le_mul_right _ (increments h hh)) le
  have total : ∀ l : List Nat, (∀ h ∈ l, d h * cdf h xs ≤ K) →
      (l.map fun h => d h * cdf h xs).sum ≤ l.length * K := by
    intro l
    induction l with
    | nil => simp
    | cons h l ih =>
      intro cond
      have a := cond h (by simp)
      have b := ih (fun i hi => cond i (by simp [hi]))
      simp only [List.map_cons, List.sum_cons, List.length_cons, Nat.succ_mul]
      omega
  have b := total hs each
  rw [layers, Nat.add_mul, Nat.one_mul] at excess
  omega
#print axioms one_budget
#print axioms lower
end ForgeLayer
