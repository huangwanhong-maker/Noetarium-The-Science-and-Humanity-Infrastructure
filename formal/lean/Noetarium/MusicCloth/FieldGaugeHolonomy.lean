/-!
# Noetarium.MusicCloth.FieldGaugeHolonomy

Machine-checked (`F2`, zero-`sorry`, standard axioms only) formalization of
discrete exterior calculus and abelian lattice gauge theory on a finite oriented
2-complex: nilpotency `d1 ∘ d0 = 0`, exact gauge invariance of plaquette
seam/comma holonomy `d1(A + d0 lambda) = d1(A)`, non-exactness obstruction
under nonzero comma holonomy, and discrete Hodge orthogonality.
-/

namespace Noetarium.MusicCloth.FieldGaugeHolonomy

/-! ## 1. General Finite Oriented 2-Complex Cochains & Gauge Invariance -/

/-- An oriented 1-cell edge `(src, dst)` between 0-cells indexed in `Fin nV`. -/
structure OrientedEdge (nV : Nat) where
  src : Fin nV
  dst : Fin nV
  deriving DecidableEq, Repr

/-- A signed edge incidence `(edgeIdx, sign)` along a closed 2-cell boundary loop. -/
structure SignedEdgeStep (nE : Nat) where
  edge : Fin nE
  forward : Bool
  deriving DecidableEq, Repr

/-- Discrete exterior derivative `d0 : C^0 -> C^1` sending vertex potential `phi`
    to edge difference `phi(dst) - phi(src)`. -/
def d0 {nV nE : Nat} (edges : Fin nE → OrientedEdge nV) (phi : Fin nV → Int) : Fin nE → Int :=
  fun e => phi (edges e).dst - phi (edges e).src

/-- Oriented contribution of one signed edge step to a loop integral. -/
def stepContrib {nE : Nat} (A : Fin nE → Int) (s : SignedEdgeStep nE) : Int :=
  if s.forward then A s.edge else -A s.edge

/-- Discrete line integral / holonomy of a 1-cochain `A` along a path of signed edges. -/
def pathIntegral {nE : Nat} (A : Fin nE → Int) : List (SignedEdgeStep nE) → Int
  | [] => 0
  | s :: rest => stepContrib A s + pathIntegral A rest

/-- Vertex reached at the start of a signed edge step. -/
def stepStart {nV nE : Nat} (edges : Fin nE → OrientedEdge nV) (s : SignedEdgeStep nE) : Fin nV :=
  if s.forward then (edges s.edge).src else (edges s.edge).dst

/-- Vertex reached at the end of a signed edge step. -/
def stepEnd {nV nE : Nat} (edges : Fin nE → OrientedEdge nV) (s : SignedEdgeStep nE) : Fin nV :=
  if s.forward then (edges s.edge).dst else (edges s.edge).src

/-- Predicate asserting that a list of signed edge steps forms a contiguous walk
    from vertex `u` to vertex `w`. -/
def IsWalk {nV nE : Nat} (edges : Fin nE → OrientedEdge nV) :
    Fin nV → Fin nV → List (SignedEdgeStep nE) → Prop
  | u, w, [] => u = w
  | u, w, s :: rest => stepStart edges s = u ∧ IsWalk edges (stepEnd edges s) w rest

/-- **Discrete Fundamental Theorem of Calculus (Telescoping Lemma):**
    Integrating an exact 1-cochain `d0 phi` along any valid walk from `u` to `w`
    equals `phi w - phi u`. -/
theorem pathIntegral_d0_walk {nV nE : Nat} (edges : Fin nE → OrientedEdge nV)
    (phi : Fin nV → Int) :
    ∀ (p : List (SignedEdgeStep nE)) (u w : Fin nV),
      IsWalk edges u w p → pathIntegral (d0 edges phi) p = phi w - phi u
  | [], u, w, h => by
      simp only [IsWalk] at h
      subst h
      simp [pathIntegral]
  | s :: rest, u, w, ⟨hStart, hRest⟩ => by
      have ih := pathIntegral_d0_walk edges phi rest (stepEnd edges s) w hRest
      simp only [pathIntegral, ih, stepContrib, d0]
      cases hf : s.forward <;>
        simp [stepStart, stepEnd, hf] at hStart ⊢ <;>
        subst hStart <;> omega

/-- **Coboundary Nilpotency Theorem (`d1 ∘ d0 = 0`):** The holonomy of any exact
    1-cochain `d0 phi` around any closed 2-cell boundary loop `IsWalk edges u u loop`
    vanishes identically. -/
theorem d1_comp_d0_zero {nV nE : Nat} (edges : Fin nE → OrientedEdge nV)
    (phi : Fin nV → Int) (u : Fin nV) (loop : List (SignedEdgeStep nE))
    (hClosed : IsWalk edges u u loop) :
    pathIntegral (d0 edges phi) loop = 0 := by
  rw [pathIntegral_d0_walk edges phi loop u u hClosed]
  omega

/-- Pointwise addition of 1-cochains on a 2-complex. -/
def add1 {nE : Nat} (A B : Fin nE → Int) : Fin nE → Int :=
  fun e => A e + B e

/-- Linearity of discrete path integration over 1-cochains. -/
theorem pathIntegral_add {nE : Nat} (A B : Fin nE → Int) :
    ∀ p : List (SignedEdgeStep nE),
      pathIntegral (add1 A B) p = pathIntegral A p + pathIntegral B p
  | [] => by simp [pathIntegral]
  | s :: rest => by
      have ih := pathIntegral_add A B rest
      simp only [pathIntegral, ih, stepContrib, add1]
      cases s.forward <;> simp <;> omega

/-- **Gauge Invariance of Seam / Comma Holonomy (`d1(A + d0 lambda) = d1(A)`):**
    Shifting vertex potentials by any gauge transformation `lambda : C^0` leaves
    the plaquette curvature / comma holonomy around every closed 2-cell loop
    strictly invariant. -/
theorem holonomy_gauge_invariant {nV nE : Nat} (edges : Fin nE → OrientedEdge nV)
    (A : Fin nE → Int) (lambda : Fin nV → Int) (u : Fin nV)
    (loop : List (SignedEdgeStep nE)) (hClosed : IsWalk edges u u loop) :
    pathIntegral (add1 A (d0 edges lambda)) loop = pathIntegral A loop := by
  rw [pathIntegral_add, d1_comp_d0_zero edges lambda u loop hClosed]
  omega

/-- **Comma Holonomy Non-Exactness Obstruction Theorem:**
    If a 1-cochain `A` (such as a seam-gathering connection or 5-limit pitch-interval
    assignment) exhibits nonzero holonomy around any closed 2-cell boundary loop,
    then NO global 0-cochain potential `phi` satisfies `A = d0 phi`. Consequently,
    realizing a comma-bearing musical loop on flat cloth forces either nonzero seam
    gathering, a curvature defect (dart/godet), or temperament gauge-fixing. -/
theorem nonzero_holonomy_obstructs_exactness {nV nE : Nat}
    (edges : Fin nE → OrientedEdge nV) (A : Fin nE → Int) (u : Fin nV)
    (loop : List (SignedEdgeStep nE)) (hClosed : IsWalk edges u u loop)
    (hNonzero : pathIntegral A loop ≠ 0) :
    ¬ ∃ phi : Fin nV → Int, A = d0 edges phi := by
  rintro ⟨phi, rfl⟩
  exact hNonzero (d1_comp_d0_zero edges phi u loop hClosed)

/-! ## 2. Discrete Hodge Orthogonality on a Concrete 4-Vertex Cylindrical Collar Complex -/

/-- Inner product of integer 1-cochains on a 5-edge collar-and-panel complex
    (4 vertices forming a 4-cycle collar `e0,e1,e2,e3` plus diagonal `e4` bounding
    two triangular 2-cells `f0 = (e0,e1,-e4)` and `f1 = (e2,e3,e4)`). -/
def inner5 (x y : Fin 5 → Int) : Int :=
  x 0 * y 0 + x 1 * y 1 + x 2 * y 2 + x 3 * y 3 + x 4 * y 4

/-- Exact 1-cochain `d0 alpha` on the 5-edge collar complex. -/
def collarD0 (alpha : Fin 4 → Int) : Fin 5 → Int
  | ⟨0, _⟩ => alpha 1 - alpha 0
  | ⟨1, _⟩ => alpha 2 - alpha 1
  | ⟨2, _⟩ => alpha 3 - alpha 2
  | ⟨3, _⟩ => alpha 0 - alpha 3
  | ⟨4, _⟩ => alpha 2 - alpha 0

/-- Coexact 1-cochain `delta2 beta = d1^T beta` from two 2-cell potentials `b0, b1`. -/
def collarDelta2 (b0 b1 : Int) : Fin 5 → Int
  | ⟨0, _⟩ => b0
  | ⟨1, _⟩ => b0
  | ⟨2, _⟩ => b1
  | ⟨3, _⟩ => b1
  | ⟨4, _⟩ => b1 - b0

/-- **Exact Discrete Hodge Orthogonality (`<d0 alpha, delta2 beta> = 0`):**
    Every exact gradient field (bias-drape scaling) is strictly orthogonal to every
    coexact curl field (plaquette gathering / dart-godet source) in `C^1`. -/
theorem collar_hodge_exact_coexact_orthogonal (alpha : Fin 4 → Int) (b0 b1 : Int) :
    inner5 (collarD0 alpha) (collarDelta2 b0 b1) = 0 := by
  simp only [inner5, collarD0, collarDelta2]
  grind

end Noetarium.MusicCloth.FieldGaugeHolonomy
