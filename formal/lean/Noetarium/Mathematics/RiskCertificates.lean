import Noetarium.Mathematics.AreaCertificates

/-!
# Bounds for finite transport and upper tail decisions

A witness consists of nonnegative mass on origin–destination pairs. All
bounds below are on unnormalized loss, so no division at vanishing tail
mass enters the proofs. Lists count entries with multiplicity.
-/

set_option autoImplicit false
namespace Noetarium.Mathematics.FiniteCertificates
namespace Risk
open Bilateral
variable {I J K : Type}

/-- A finite pairing, also usable for costs rather than losses. -/
def score (xs : List I) (ys : List J) (m u : I → J → Rat) : Rat :=
  total xs (fun i => total ys (fun j => m i j * u i j))

def mass (xs : List I) (ys : List J) (m : I → J → Rat) : Rat :=
  total xs (fun i => total ys (m i))

structure Tail (xs : List I) (ys : List J) (p : I → Rat) (c : I → J → Rat)
    (α radius : Rat) (m : I → J → Rat) : Prop where
  nonneg : ∀ i ∈ xs, ∀ j ∈ ys, 0 ≤ m i j
  capacity : ∀ i ∈ xs, total ys (m i) ≤ p i
  normalized : mass xs ys m = α
  cost : score xs ys m c ≤ radius

variable {xs : List I} {ys : List J} {p : I → Rat} {c m : I → J → Rat} {α radius : Rat}

theorem monotone (positive : ∀ i ∈ xs, ∀ j ∈ ys, 0 ≤ m i j)
    {u v : I → J → Rat} (h : ∀ i ∈ xs, ∀ j ∈ ys, u i j ≤ v i j) :
    score xs ys m u ≤ score xs ys m v := by
  apply Aggregation.monotone
  intro i hi
  apply Aggregation.monotone
  intro j hj
  exact Rat.mul_le_mul_of_nonneg_left (h i hi j hj) (positive i hi j hj)

theorem Tail.project (law : I → J → Rat)
    (rows : ∀ i ∈ xs, total ys (law i) = p i)
    (budget : score xs ys law c ≤ radius)
    (toll : ∀ i ∈ xs, ∀ j ∈ ys, 0 ≤ c i j)
    (positive : ∀ i ∈ xs, ∀ j ∈ ys, 0 ≤ m i j)
    (subset : ∀ i ∈ xs, ∀ j ∈ ys, m i j ≤ law i j)
    (amt : mass xs ys m = α) : Tail xs ys p c α radius m := by
  refine ⟨positive, ?_, amt, Rat.le_trans ?_ budget⟩
  · intro i hi
    rw [← rows i hi]
    exact Aggregation.monotone _ _ _ (subset i hi)
  · apply Aggregation.monotone
    intro i hi
    apply Aggregation.monotone
    intro j hj
    exact Rat.mul_le_mul_of_nonneg_right (subset i hi j hj) (toll i hi j hj)

def incoming (xs : List I) (law : I → J → Rat) (j : J) : Rat :=
  total xs (fun i => law i j)

theorem marginal_score (xs : List I) (ys : List J) (m : I → J → Rat) (loss : J → Rat) :
    score xs ys m (fun _ => loss) = total ys (fun j => loss j * incoming xs m j) := by
  unfold score incoming
  rw [← Aggregation.exchange xs ys (fun i j => m i j * loss j)]
  apply Aggregation.congr
  intro j _
  rw [← Aggregation.scale]
  exact Aggregation.congr xs _ _ (fun i _ => by grind)

/-- Selecting a fraction of each column preserves the requested marginal.
Empty destinations have no mass to select. -/
theorem select_destination (law : I → J → Rat)
    (positive : ∀ i ∈ xs, ∀ j ∈ ys, 0 ≤ law i j)
    (rows : ∀ i ∈ xs, total ys (law i) = p i)
    (budget : score xs ys law c ≤ radius)
    (toll : ∀ i ∈ xs, ∀ j ∈ ys, 0 ≤ c i j)
    (selected : J → Rat)
    (subset : ∀ j ∈ ys, 0 ≤ selected j ∧ selected j ≤ incoming xs law j)
    (amt : total ys selected = α) :
    ∃ tail, Tail xs ys p c α radius tail ∧
      (∀ i ∈ xs, ∀ j ∈ ys, tail i j ≤ law i j) ∧
      (∀ j ∈ ys, incoming xs tail j = selected j) := by
  let rate := fun j => if 0 < incoming xs law j then selected j / incoming xs law j else 0
  have valid (j : J) (hj : j ∈ ys) :
      0 ≤ rate j ∧ rate j ≤ 1 ∧ rate j * incoming xs law j = selected j := by
    obtain ⟨h0,h1⟩ := subset j hj
    dsimp [rate]
    split
    · rename_i h
      have exactPart := Rat.div_mul_cancel (a := selected j) (Rat.ne_of_gt h)
      refine ⟨Rat.le_of_mul_le_mul_right ?_ h, Rat.le_of_mul_le_mul_right ?_ h, exactPart⟩ <;> grind
    · grind
  let tail := fun i j => rate j * law i j
  have sub (i : I) (hi : i ∈ xs) (j : J) (hj : j ∈ ys) : tail i j ≤ law i j := by
    have := Rat.mul_le_mul_of_nonneg_right (valid j hj).2.1 (positive i hi j hj)
    dsimp [tail]
    grind
  have cols (j : J) (hj : j ∈ ys) : incoming xs tail j = selected j := by
    unfold incoming
    dsimp [tail]
    rw [Aggregation.scale]
    exact (valid j hj).2.2
  refine ⟨tail, Tail.project law rows budget toll ?_ sub ?_, sub, cols⟩
  · exact fun i hi j hj => Rat.mul_nonneg (valid j hj).1 (positive i hi j hj)
  · unfold mass
    rw [← Aggregation.exchange xs ys tail]
    exact (Aggregation.congr ys _ selected cols).trans amt

/-- Distribute unused source mass using any zero-cost stochastic kernel. -/
def complete (ys : List J) (p : I → Rat) (m free : I → J → Rat) (i : I) (j : J) : Rat :=
  m i j + (p i - total ys (m i)) * free i j

theorem Tail.complete_law (h : Tail xs ys p c α radius m)
    (free : I → J → Rat) (pos : ∀ i ∈ xs, ∀ j ∈ ys, 0 ≤ free i j)
    (unit : ∀ i ∈ xs, total ys (free i) = 1)
    (zero : ∀ i ∈ xs, ∀ j ∈ ys, free i j * c i j = 0) :
    (∀ i ∈ xs, ∀ j ∈ ys, m i j ≤ complete ys p m free i j) ∧
    (∀ i ∈ xs, total ys (complete ys p m free i) = p i) ∧
    score xs ys (complete ys p m free) c = score xs ys m c := by
  unfold complete
  refine ⟨?_, ?_, ?_⟩
  · intro i hi j hj
    have le := h.capacity i hi
    have hl : 0 ≤ p i - total ys (m i) := by grind
    have := Rat.mul_nonneg hl (pos i hi j hj)
    grind
  · intro i hi
    rw [Aggregation.add, Aggregation.scale, unit i hi]
    grind
  · apply Aggregation.congr
    intro i hi
    apply Aggregation.congr
    intro j hj
    have := zero i hi j hj
    grind

/-- The threshold may be negative. Only the row slacks and the price
of transport have a sign constraint. -/
theorem Tail.dual (h : Tail xs ys p c α radius m)
    (loss : J → Rat) (threshold price : Rat) (slack : I → Rat)
    (hprice : 0 ≤ price) (hslack : ∀ i ∈ xs, 0 ≤ slack i)
    (bound : ∀ i ∈ xs, ∀ j ∈ ys, loss j ≤ threshold + slack i + price * c i j) :
    score xs ys m (fun _ => loss) ≤
      threshold * α + total xs (fun i => slack i * p i) + price * radius := by
  have step := monotone h.nonneg (u := fun _ => loss)
    (v := fun i j => threshold + slack i + price * c i j) bound
  have row (i : I) (hi : i ∈ xs) :
      total ys (fun j => m i j * (threshold + slack i + price * c i j)) ≤
        threshold * total ys (m i) + slack i * p i +
          price * total ys (fun j => m i j * c i j) := by
    have split : total ys (fun j => m i j * (threshold + slack i + price * c i j)) =
        total ys (fun j => threshold * m i j + slack i * m i j + price * (m i j * c i j)) := by
      apply Aggregation.congr
      intro j _
      grind
    rw [split, Aggregation.add, Aggregation.add, Aggregation.scale, Aggregation.scale,
        Aggregation.scale]
    have := Rat.mul_le_mul_of_nonneg_left (h.capacity i hi) (hslack i hi)
    grind
  have sums := Aggregation.monotone xs _ _ row
  rw [Aggregation.add, Aggregation.add, Aggregation.scale,
      Aggregation.scale xs (fun i => total ys (fun j => m i j * c i j))] at sums
  have priced := Rat.mul_le_mul_of_nonneg_left h.cost hprice
  have amount := h.normalized
  unfold mass at amount
  unfold score at priced step
  unfold score
  grind

private theorem cross (xs : List I) (zs : List K) (q : K → Rat) (f : K → I → Rat) :
    total zs (fun k => q k * total xs (f k)) =
      total xs (fun i => total zs (fun k => q k * f k i)) := by
  rw [Aggregation.exchange zs xs (fun k i => q k * f k i)]
  apply Aggregation.congr
  intro k _
  exact (Aggregation.scale xs (f k) (q k)).symm

/-- Average a family of supporting planes, then evaluate the adverse
allocation. This is linear in the vertex weights of the purchase. -/
theorem mixture (xs : List I) (ys : List J) (m : I → J → Rat)
    (zs : List K) (q : K → Rat) (plane : K → I → J → Rat) :
    score xs ys m (fun i j => total zs (fun k => q k * plane k i j)) =
      total zs (fun k => q k * score xs ys m (plane k)) := by
  unfold score
  rw [cross xs zs q (fun k i => total ys (fun j => m i j * plane k i j))]
  apply Aggregation.congr
  intro i _
  rw [cross ys zs q (fun k j => m i j * plane k i j)]
  apply Aggregation.congr
  intro j _
  rw [← Aggregation.scale]
  exact Aggregation.congr zs _ _ (fun k _ => by grind)

/-- A single feasible tail and a minorant per mass entry give a lower
bound at every capacity whose vertex weights satisfy the two last tests. -/
theorem Tail.minorant (h : Tail xs ys p c α radius m)
    (zs : List K) (q : K → Rat) (plane : K → I → J → Rat)
    (loss : J → Rat) (lower : Rat)
    (pos : ∀ k ∈ zs, 0 ≤ q k) (unit : total zs q = 1)
    (vertices : ∀ k ∈ zs, lower * α ≤ score xs ys m (plane k))
    (supports : ∀ i ∈ xs, ∀ j ∈ ys, total zs (fun k => q k * plane k i j) ≤ loss j) :
    lower * α ≤ score xs ys m (fun _ => loss) := by
  have lhs := Aggregation.monotone zs (fun k => lower * α * q k)
    (fun k => q k * score xs ys m (plane k)) (by
      intro k hk
      have := Rat.mul_le_mul_of_nonneg_left (vertices k hk) (pos k hk)
      grind)
  rw [Aggregation.scale, unit, ← mixture xs ys m zs q plane] at lhs
  refine Rat.le_trans ?_ (monotone h.nonneg (v := fun _ => loss) supports)
  grind

/-- If the global lower certificate and the dual for the selected
capacity meet, the certified policy minimizes worst-case tail loss.
Competitors include arbitrary continuous choices represented by `q`. -/
theorem minimax (h : Tail xs ys p c α radius m)
    (zs : List K) (plane : K → I → J → Rat)
    (chosen : J → Rat) (value threshold price : Rat) (slack : I → Rat)
    (hprice : 0 ≤ price) (hslack : ∀ i ∈ xs, 0 ≤ slack i)
    (bound : ∀ i ∈ xs, ∀ j ∈ ys, chosen j ≤ threshold + slack i + price * c i j)
    (dual : threshold * α + total xs (fun i => slack i * p i) + price * radius ≤ value * α)
    (vertices : ∀ k ∈ zs, value * α ≤ score xs ys m (plane k))
    (q : K → Rat) (other : J → Rat) (pos : ∀ k ∈ zs, 0 ≤ q k) (unit : total zs q = 1)
    (supports : ∀ i ∈ xs, ∀ j ∈ ys, total zs (fun k => q k * plane k i j) ≤ other j)
    (adversary : I → J → Rat) (ha : Tail xs ys p c α radius adversary) :
    score xs ys adversary (fun _ => chosen) ≤ value * α ∧
    value * α ≤ score xs ys m (fun _ => other) :=
  ⟨Rat.le_trans (ha.dual chosen threshold price slack hprice hslack bound) dual,
    h.minorant zs q plane other value pos unit vertices supports⟩

end Risk
end Noetarium.Mathematics.FiniteCertificates
