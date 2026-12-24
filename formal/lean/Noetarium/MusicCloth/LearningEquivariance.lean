import Noetarium.MusicCloth.CrystallographicAction

/-!
# Noetarium.MusicCloth.LearningEquivariance

Machine-checked (`F2`, zero-`sorry`, standard axioms only) formalization of
learning music-to-cloth transformations under crystallographic equivariance and
Gauss-Bonnet topological constraints: subspace closure of equivariant maps,
exact Reynolds group-averaging projection for the contrapuntal group `V4`,
and affine Gauss-Bonnet budget preservation under projected gradient updates.
-/

namespace Noetarium.MusicCloth.LearningEquivariance

open Noetarium.MusicCloth.CrystallographicAction

/-! ## 1. Equivariant Linear Hypothesis Space Closure -/

/-- A `2 x 2` integer linear transformation `T` is `V4`-equivariant if it intertwines
    every contrapuntal point-group matrix `contraMat g`. -/
def IsV4Equivariant (T : IntMat2) : Prop :=
  ∀ g : ContraOp, mulMat2 T (contraMat g) = mulMat2 (contraMat g) T

def addMat2 (M N : IntMat2) : IntMat2 :=
  ⟨M.a + N.a, M.b + N.b, M.c + N.c, M.d + N.d⟩

def scaleMat2 (k : Int) (M : IntMat2) : IntMat2 :=
  ⟨k * M.a, k * M.b, k * M.c, k * M.d⟩

/-- Closure of the `V4`-equivariant hypothesis class under linear addition. -/
theorem equivariant_add_closed {M N : IntMat2}
    (hM : IsV4Equivariant M) (hN : IsV4Equivariant N) :
    IsV4Equivariant (addMat2 M N) := by
  intro g
  have hm := hM g
  have hn := hN g
  cases M; cases N; cases g <;>
    simp only [mulMat2, addMat2, contraMat, IntMat2.mk.injEq] at hm hn ⊢ <;>
    omega

/-- Closure of the `V4`-equivariant hypothesis class under scalar multiplication. -/
theorem equivariant_scale_closed (k : Int) {M : IntMat2} (hM : IsV4Equivariant M) :
    IsV4Equivariant (scaleMat2 k M) := by
  intro g
  have hm := hM g
  cases M; cases g <;>
    simp only [mulMat2, scaleMat2, contraMat, IntMat2.mk.injEq] at hm ⊢ <;>
    rcases hm with ⟨h1, h2, h3, h4⟩ <;>
    refine ⟨?_, ?_, ?_, ?_⟩ <;> grind

/-- Closure of the `V4`-equivariant hypothesis class under composition. -/
theorem equivariant_comp_closed {M N : IntMat2}
    (hM : IsV4Equivariant M) (hN : IsV4Equivariant N) :
    IsV4Equivariant (mulMat2 M N) := by
  intro g
  have hm := hM g
  have hn := hN g
  cases M; cases N; cases g <;>
    simp only [mulMat2, contraMat, IntMat2.mk.injEq] at hm hn ⊢ <;>
    rcases hm with ⟨m1, m2, m3, m4⟩ <;>
    rcases hn with ⟨n1, n2, n3, n4⟩ <;>
    refine ⟨?_, ?_, ?_, ?_⟩ <;> grind

/-! ## 2. Exact Reynolds Group-Averaging Projection Operator -/

/-- Exact unnormalized Reynolds operator `R(T) = sum_{g in V4} g^{-1} T g`
    (since `|V4| = 4` and every element of `V4` is self-inverse). -/
def reynoldsV4 (T : IntMat2) : IntMat2 :=
  addMat2
    (addMat2 (mulMat2 (contraMat .id) (mulMat2 T (contraMat .id)))
             (mulMat2 (contraMat .retro) (mulMat2 T (contraMat .retro))))
    (addMat2 (mulMat2 (contraMat .inv) (mulMat2 T (contraMat .inv)))
             (mulMat2 (contraMat .retroInv) (mulMat2 T (contraMat .retroInv))))

/-- **Reynolds Projection Theorem:** For EVERY unconstrained learned matrix `T`,
    the Reynolds projection `reynoldsV4 T` is strictly `V4`-equivariant. -/
theorem reynoldsV4_always_equivariant (T : IntMat2) :
    IsV4Equivariant (reynoldsV4 T) := by
  intro g
  cases T; cases g <;>
    simp only [reynoldsV4, addMat2, mulMat2, contraMat, IntMat2.mk.injEq] <;>
    omega

/-- **Characterization Theorem:** A `2 x 2` linear map `T` is `V4`-equivariant
    if and only if its off-diagonal cross-coupling entries vanish (`b = 0` and `c = 0`),
    precisely characterizing the 2-parameter anisotropic scaling family learned by
    Group-Equivariant Projected Variational Learning (`GE-PVL`). -/
theorem v4_equivariant_iff_diagonal (T : IntMat2) :
    IsV4Equivariant T ↔ T.b = 0 ∧ T.c = 0 := by
  cases T with
  | mk a b c d =>
    constructor
    · intro h
      have hr := h .retro
      simp only [mulMat2, contraMat, IntMat2.mk.injEq] at hr ⊢
      omega
    · rintro ⟨hb, hc⟩ g
      cases g <;>
        simp only [mulMat2, contraMat, IntMat2.mk.injEq] at hb hc ⊢ <;>
        omega

/-! ## 3. Exact Gauss-Bonnet Hyperplane Projection Preservation -/

/-- Scaled projection of an `n`-vertex proposed curvature allocation vector `k`
    onto the affine Gauss-Bonnet budget hyperplane `sum_i k_i = B`.
    To stay in exact integer arithmetic without division rounding error, we work
    in `n`-scaled units where the target budget is `n * B` and each projected
    component is `n * k_i - (sum k - B)`. -/
def sumFin {n : Nat} (f : Fin n → Int) : Int :=
  (List.finRange n).foldl (fun acc i => acc + f i) 0

private theorem foldl_add_const {α : Type} (l : List α) (f : α → Int) (c init : Int) :
    l.foldl (fun acc x => acc + (f x + c)) init =
      l.foldl (fun acc x => acc + f x) init + Int.ofNat l.length * c := by
  induction l generalizing init with
  | nil => simp
  | cons x xs ih =>
    simp only [List.foldl, List.length_cons]
    rw [ih]
    have hShift : ∀ (m : List α) (a b : Int),
        m.foldl (fun acc y => acc + f y) (a + b) =
          m.foldl (fun acc y => acc + f y) a + b := by
      intro m
      induction m with
      | nil => intro a b; simp
      | cons y ys ihy =>
        intro a b
        simp only [List.foldl]
        have h1 : a + b + f y = (a + f y) + b := by omega
        rw [h1, ihy]
    have hAssoc : init + (f x + c) = (init + f x) + c := by omega
    rw [hAssoc, hShift]
    have hNat : Int.ofNat (xs.length + 1) = Int.ofNat xs.length + 1 := rfl
    rw [hNat]
    grind

private theorem foldl_scale {α : Type} (l : List α) (f : α → Int) (s init : Int) :
    l.foldl (fun acc x => acc + s * f x) (s * init) =
      s * l.foldl (fun acc x => acc + f x) init := by
  induction l generalizing init with
  | nil => simp
  | cons x xs ih =>
    simp only [List.foldl]
    have h : s * init + s * f x = s * (init + f x) := by grind
    rw [h, ih]

/-- **Exact Gauss-Bonnet Projected-Learning Conservation Theorem:**
    For any vertex count `n`, any unconstrained neural/gradient curvature proposal
    `k : Fin n -> Int`, and any topological Gauss-Bonnet budget `B : Int`, the
    orthogonal hyperplane projection `k_proj(i) = n * k(i) + (B - sum k)` satisfies
    `sum_i k_proj(i) = n * B` identically. Hard topological realizability is therefore
    preserved across every learning iteration with zero drift. -/
theorem gauss_bonnet_projection_exact {n : Nat} (k : Fin n → Int) (B : Int) :
    sumFin (fun i => Int.ofNat n * k i + (B - sumFin k)) = Int.ofNat n * B := by
  unfold sumFin
  rw [foldl_add_const]
  have hLen : (List.finRange n).length = n := List.length_finRange
  rw [hLen]
  have hScale := foldl_scale (List.finRange n) k (Int.ofNat n) 0
  have hZ : Int.ofNat n * (0 : Int) = 0 := by grind
  rw [hZ] at hScale
  rw [hScale]
  grind

end Noetarium.MusicCloth.LearningEquivariance
