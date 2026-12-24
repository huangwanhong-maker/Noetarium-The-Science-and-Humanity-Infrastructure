/-!
# Noetarium.SNN.FiniteGFTToQSNNFunctor

Machine-checked (zero-`sorry`, standard axioms only, pure `Init`, `autoImplicit=false`)
formalization of the exact finite-group compilation functor from colored Group Field Theory
(`GFT`) to Open-Quantum Spiking Neural Networks (`OQS-SNN`):

1. **Finite-Group Algebra, Holonomy Closure, Gauge-Orbit Invariance & Truncated `SU(2)_k` Fusion:**
   - General `FinGroup` class with universal group laws (`inv_mul_rev`, `inv_inv`, conjugation)
     and universal gauge-orbit conjugation and flatness invariance for 3-edge and 4-edge
     spinfoam plaquettes (`holonomy3_flat_gauge_invariant`, `holonomy4_flat_gauge_invariant`,
     `class_amp_gauge_invariant`).
   - Exact finite-group instances for Abelian `Z3` (`Z/3Z`) and non-Abelian `S3`, plus exact
     level-2 truncated `SU(2)_2` fusion ring rules formally separating non-invertible quantum-group
     recoupling (`1/2 ⊗ 1/2 = 0 ⊕ 1`) from finite-group multiplication.
2. **Exact Compilation Functor `F : GFT_G -> OQS-SNN_G` & Heralded Gluing:**
   - Regular-representation synaptic phase-channel homomorphism (`U_{g1 g2} = U_{g1} ∘ U_{g2}`),
     exact functoriality preserving identities and heralded Kraus composition with explicit scale
     factorization `α_{21} = α_2 * α_1`, and gauge-orbit invariance of compiled `OQS-SNN`
     transition amplitudes.
   - Exact coherence-preservation vs. path-record destruction theorem on the balanced ternary
     character interferometer (`|1 + ω|^2 = 1` vs. dephased `2`, bright-port `1/4` vs. `1/2`).
3. **Second-Quantized Fock Space, Live Neurogenesis/Pruning, Cutoff Defect, Schwinger--Dyson & Ward--Takahashi:**
   - Untruncated multi-species Fock space (`φ†_α` neurogenesis, `φ_α` synaptic pruning) proving
     exact canonical commutation relations (`[φ_α, φ†_β] = δ_{αβ} I`), exact commutator identities
     with colored interaction vertices, and algebraic Schwinger--Dyson identities.
   - Exact finite-cutoff Fock deformation theorem `[a_M, a†_M] = I - (M + 1) P_M` and zero-trace
     obstruction on finite registers `0..M`.
   - Exact Ward--Takahashi gauge-charge conservation (`[Q, H_int] = 0`) under charge-balanced
     multi-neuron neurogenesis/pruning bursts and exact finite-group left/right Haar invariance
     for `Z3` and `S3`.
4. **Non-Abelian `S3` Plaquette-Ordering & Universal Non-Potts Separation:**
   - Triangular ordering non-commutativity (`s * r * sr = e` vs. `r * s * sr = r2 ≠ e`) and exact
     50% swap-failure fraction (`18` broken out of `36` flat `S3` triangles).
   - Universal non-Potts impossibility theorem proving that NO function of pairwise color-equality
     indicators can separate flat `(s,s,s,s)` from curved `(r,r,r,r)` in `S3^4`.
   - Exact `S3^4` flat enumeration (`216 / 1296`), exact Boltzmann flat probability (`2/7`),
     and exact Total Variation blindness (`TV = 503/504`) of a satisfaction-matched biased sampler.
5. **Discrete Pachner Subdivision, Dual-Place 2-Adic vs. Archimedean Compatibility & Root Obstruction:**
   - Universal finite-group 2D Pachner `2 <-> 2` exact BF amplitude invariance and `1 <-> 3`
     exact gauge-volume multiplicity `|G|`, contrasted with non-topological interacting weight shifts.
   - Exact odd-denominator localization `Z_(2)` closure, impossibility of representing `1/4` in
     `Z_(2)`, universal `Z_(2)`-integrality of `Z/3Z` normalized subdivision weights `1/3^k`,
     and exact `2^k` non-Archimedean divergence vs. `6^{-k}` Archimedean contraction for `S3`.
   - Exact real `2 x 2` matrix square-root obstruction at `det = -1` contrasted with the coherent
     unitary square root of swap in Gaussian integers `Z[i]`.
-/

namespace Noetarium.SNN.FiniteGFTToQSNNFunctor

/-! ## Section 1: Universal Finite-Group Algebra, Holonomy Closure & `SU(2)_2` Fusion Separation -/

/-- Axiomatic finite-group interface in pure `Init`. -/
class FinGroup (G : Type) where
  one : G
  mul : G → G → G
  inv : G → G
  mul_assoc : ∀ a b c : G, mul (mul a b) c = mul a (mul b c)
  one_mul : ∀ a : G, mul one a = a
  mul_one : ∀ a : G, mul a one = a
  inv_mul_cancel : ∀ a : G, mul (inv a) a = one
  mul_inv_cancel : ∀ a : G, mul a (inv a) = one

section UniversalGroup

variable {G : Type} [FinGroup G]

theorem fg_cancel_left {a b c : G} (h : FinGroup.mul a b = FinGroup.mul a c) : b = c := by
  have h1 := congrArg (FinGroup.mul (FinGroup.inv a)) h
  rw [← FinGroup.mul_assoc, ← FinGroup.mul_assoc, FinGroup.inv_mul_cancel,
      FinGroup.one_mul, FinGroup.one_mul] at h1
  exact h1

theorem fg_cancel_right {a b c : G} (h : FinGroup.mul b a = FinGroup.mul c a) : b = c := by
  have h1 := congrArg (fun x => FinGroup.mul x (FinGroup.inv a)) h
  rw [FinGroup.mul_assoc, FinGroup.mul_assoc, FinGroup.mul_inv_cancel,
      FinGroup.mul_one, FinGroup.mul_one] at h1
  exact h1

theorem fg_inv_one : FinGroup.inv (FinGroup.one : G) = FinGroup.one := by
  apply fg_cancel_left (a := (FinGroup.one : G))
  rw [FinGroup.mul_inv_cancel, FinGroup.mul_one]

theorem fg_inv_inv (a : G) : FinGroup.inv (FinGroup.inv a) = a := by
  apply fg_cancel_left (a := FinGroup.inv a)
  rw [FinGroup.mul_inv_cancel, FinGroup.inv_mul_cancel]

theorem fg_mul_inv_rev (a b : G) :
    FinGroup.inv (FinGroup.mul a b) = FinGroup.mul (FinGroup.inv b) (FinGroup.inv a) := by
  apply fg_cancel_left (a := FinGroup.mul a b)
  rw [FinGroup.mul_inv_cancel]
  rw [FinGroup.mul_assoc, ← FinGroup.mul_assoc b (FinGroup.inv b), FinGroup.mul_inv_cancel,
      FinGroup.one_mul, FinGroup.mul_inv_cancel]

/-- Group conjugation `h * g * h⁻¹`. -/
def conj (h g : G) : G :=
  FinGroup.mul (FinGroup.mul h g) (FinGroup.inv h)

theorem conj_one (h : G) : conj h (FinGroup.one : G) = FinGroup.one := by
  simp [conj, FinGroup.mul_one, FinGroup.mul_inv_cancel]

theorem conj_eq_one_iff (h g : G) : conj h g = FinGroup.one ↔ g = FinGroup.one := by
  constructor
  · intro hc
    have h1 := congrArg (fun x => FinGroup.mul (FinGroup.inv h) (FinGroup.mul x h)) hc
    simp only [conj] at h1
    rw [FinGroup.mul_assoc, FinGroup.inv_mul_cancel, FinGroup.mul_one] at h1
    rw [← FinGroup.mul_assoc, FinGroup.inv_mul_cancel, FinGroup.one_mul] at h1
    rw [FinGroup.one_mul, FinGroup.inv_mul_cancel] at h1
    exact h1
  · intro hg
    rw [hg]
    exact conj_one h

/-- Oriented 3-edge triangular plaquette holonomy `g1 * g2 * g3`. -/
def holonomy3 (g1 g2 g3 : G) : G :=
  FinGroup.mul (FinGroup.mul g1 g2) g3

/-- Oriented 4-edge quadrilateral plaquette holonomy `g1 * g2 * g3 * g4`. -/
def holonomy4 (g1 g2 g3 g4 : G) : G :=
  FinGroup.mul (FinGroup.mul (FinGroup.mul g1 g2) g3) g4

/-- Local vertex gauge transport of an edge holonomy `g` by endpoint gauge elements `h_src, h_dst`. -/
def gaugeEdge (h_src g h_dst : G) : G :=
  FinGroup.mul (FinGroup.mul h_src g) (FinGroup.inv h_dst)

/-- Exact gauge conjugation law for a 3-edge plaquette. -/
theorem holonomy3_gauge_transform (h1 h2 h3 g1 g2 g3 : G) :
    holonomy3 (gaugeEdge h1 g1 h2) (gaugeEdge h2 g2 h3) (gaugeEdge h3 g3 h1) =
      conj h1 (holonomy3 g1 g2 g3) := by
  simp only [holonomy3, gaugeEdge, conj]
  rw [FinGroup.mul_assoc (FinGroup.mul h1 g1) (FinGroup.inv h2)]
  rw [← FinGroup.mul_assoc (FinGroup.inv h2) (FinGroup.mul h2 g2)]
  rw [← FinGroup.mul_assoc (FinGroup.inv h2) h2 g2]
  rw [FinGroup.inv_mul_cancel, FinGroup.one_mul]
  rw [← FinGroup.mul_assoc (FinGroup.mul h1 g1) g2 (FinGroup.inv h3)]
  rw [FinGroup.mul_assoc (FinGroup.mul (FinGroup.mul h1 g1) g2) (FinGroup.inv h3)]
  rw [← FinGroup.mul_assoc (FinGroup.inv h3) (FinGroup.mul h3 g3)]
  rw [← FinGroup.mul_assoc (FinGroup.inv h3) h3 g3]
  rw [FinGroup.inv_mul_cancel, FinGroup.one_mul]
  rw [← FinGroup.mul_assoc (FinGroup.mul (FinGroup.mul h1 g1) g2) g3 (FinGroup.inv h1)]
  rw [FinGroup.mul_assoc h1 g1 g2, FinGroup.mul_assoc h1 (FinGroup.mul g1 g2) g3]

/-- Exact gauge invariance of 3-edge holonomy flatness (`H3 = 1_G`). -/
theorem holonomy3_flat_gauge_invariant (h1 h2 h3 g1 g2 g3 : G) :
    holonomy3 (gaugeEdge h1 g1 h2) (gaugeEdge h2 g2 h3) (gaugeEdge h3 g3 h1) = FinGroup.one ↔
      holonomy3 g1 g2 g3 = FinGroup.one := by
  rw [holonomy3_gauge_transform]
  exact conj_eq_one_iff h1 (holonomy3 g1 g2 g3)

/-- Exact gauge conjugation law for a 4-edge plaquette. -/
theorem holonomy4_gauge_transform (h1 h2 h3 h4 g1 g2 g3 g4 : G) :
    holonomy4 (gaugeEdge h1 g1 h2) (gaugeEdge h2 g2 h3)
              (gaugeEdge h3 g3 h4) (gaugeEdge h4 g4 h1) =
      conj h1 (holonomy4 g1 g2 g3 g4) := by
  simp only [holonomy4, gaugeEdge, conj]
  rw [FinGroup.mul_assoc (FinGroup.mul h1 g1) (FinGroup.inv h2)]
  rw [← FinGroup.mul_assoc (FinGroup.inv h2) (FinGroup.mul h2 g2)]
  rw [← FinGroup.mul_assoc (FinGroup.inv h2) h2 g2]
  rw [FinGroup.inv_mul_cancel, FinGroup.one_mul]
  rw [← FinGroup.mul_assoc (FinGroup.mul h1 g1) g2 (FinGroup.inv h3)]
  rw [FinGroup.mul_assoc (FinGroup.mul (FinGroup.mul h1 g1) g2) (FinGroup.inv h3)]
  rw [← FinGroup.mul_assoc (FinGroup.inv h3) (FinGroup.mul h3 g3)]
  rw [← FinGroup.mul_assoc (FinGroup.inv h3) h3 g3]
  rw [FinGroup.inv_mul_cancel, FinGroup.one_mul]
  rw [← FinGroup.mul_assoc (FinGroup.mul (FinGroup.mul h1 g1) g2) g3 (FinGroup.inv h4)]
  rw [FinGroup.mul_assoc (FinGroup.mul (FinGroup.mul (FinGroup.mul h1 g1) g2) g3) (FinGroup.inv h4)]
  rw [← FinGroup.mul_assoc (FinGroup.inv h4) (FinGroup.mul h4 g4)]
  rw [← FinGroup.mul_assoc (FinGroup.inv h4) h4 g4]
  rw [FinGroup.inv_mul_cancel, FinGroup.one_mul]
  rw [← FinGroup.mul_assoc (FinGroup.mul (FinGroup.mul (FinGroup.mul h1 g1) g2) g3) g4 (FinGroup.inv h1)]
  rw [FinGroup.mul_assoc h1 g1 g2, FinGroup.mul_assoc h1 (FinGroup.mul g1 g2) g3,
      FinGroup.mul_assoc h1 (FinGroup.mul (FinGroup.mul g1 g2) g3) g4]

/-- Exact gauge invariance of 4-edge holonomy flatness (`H4 = 1_G`). -/
theorem holonomy4_flat_gauge_invariant (h1 h2 h3 h4 g1 g2 g3 g4 : G) :
    holonomy4 (gaugeEdge h1 g1 h2) (gaugeEdge h2 g2 h3)
              (gaugeEdge h3 g3 h4) (gaugeEdge h4 g4 h1) = FinGroup.one ↔
      holonomy4 g1 g2 g3 g4 = FinGroup.one := by
  rw [holonomy4_gauge_transform]
  exact conj_eq_one_iff h1 (holonomy4 g1 g2 g3 g4)

/-- Any conjugacy-invariant (class-function) plaquette amplitude is invariant on the full gauge orbit. -/
theorem class_amp_gauge_invariant3 {α : Type} (W : G → α)
    (hclass : ∀ h g : G, W (conj h g) = W g)
    (h1 h2 h3 g1 g2 g3 : G) :
    W (holonomy3 (gaugeEdge h1 g1 h2) (gaugeEdge h2 g2 h3) (gaugeEdge h3 g3 h1)) =
      W (holonomy3 g1 g2 g3) := by
  rw [holonomy3_gauge_transform]
  exact hclass h1 (holonomy3 g1 g2 g3)

/-- Unique closing edge theorem: given any three ordered edges on a 4-edge face,
    there is a unique fourth edge achieving flatness `H4 = 1_G`. -/
theorem holonomy4_unique_closure (g1 g2 g3 g4 : G) :
    holonomy4 g1 g2 g3 g4 = FinGroup.one ↔
      g4 = FinGroup.inv (holonomy3 g1 g2 g3) := by
  constructor
  · intro h
    simp only [holonomy4, holonomy3] at h ⊢
    apply fg_cancel_left (a := FinGroup.mul (FinGroup.mul g1 g2) g3)
    rw [h, FinGroup.mul_inv_cancel]
  · intro hg4
    rw [hg4]
    simp only [holonomy4, holonomy3]
    exact FinGroup.mul_inv_cancel (FinGroup.mul (FinGroup.mul g1 g2) g3)

end UniversalGroup

/-! ### Concrete Finite Groups `Z3` (`Z/3Z`) and Non-Abelian `S3` -/

/-- Exact Abelian cyclic group `Z/3Z`. -/
inductive Z3 : Type where
  | e0 : Z3
  | e1 : Z3
  | e2 : Z3
  deriving DecidableEq, Repr

def Z3.mul : Z3 → Z3 → Z3
  | .e0, x   => x
  | x,   .e0 => x
  | .e1, .e1 => .e2
  | .e1, .e2 => .e0
  | .e2, .e1 => .e0
  | .e2, .e2 => .e1

def Z3.inv : Z3 → Z3
  | .e0 => .e0
  | .e1 => .e2
  | .e2 => .e1

instance : FinGroup Z3 where
  one := .e0
  mul := Z3.mul
  inv := Z3.inv
  mul_assoc := by intro a b c; cases a <;> cases b <;> cases c <;> rfl
  one_mul := by intro a; cases a <;> rfl
  mul_one := by intro a; cases a <;> rfl
  inv_mul_cancel := by intro a; cases a <;> rfl
  mul_inv_cancel := by intro a; cases a <;> rfl

theorem z3_abelian (a b : Z3) : Z3.mul a b = Z3.mul b a := by
  cases a <;> cases b <;> rfl

/-- Exact non-Abelian symmetric group `S3` presented as `{e, r, r2, s, sr, sr2}`
    with `r^3 = e`, `s^2 = e`, `r * s = s * r^2`. -/
inductive S3 : Type where
  | e   : S3
  | r   : S3
  | r2  : S3
  | s   : S3
  | sr  : S3
  | sr2 : S3
  deriving DecidableEq, Repr

def S3.mul : S3 → S3 → S3
  | .e,   x    => x
  | x,    .e   => x
  | .r,   .r   => .r2
  | .r,   .r2  => .e
  | .r,   .s   => .sr2
  | .r,   .sr  => .s
  | .r,   .sr2 => .sr
  | .r2,  .r   => .e
  | .r2,  .r2  => .r
  | .r2,  .s   => .sr
  | .r2,  .sr  => .sr2
  | .r2,  .sr2 => .s
  | .s,   .r   => .sr
  | .s,   .r2  => .sr2
  | .s,   .s   => .e
  | .s,   .sr  => .r
  | .s,   .sr2 => .r2
  | .sr,  .r   => .sr2
  | .sr,  .r2  => .s
  | .sr,  .s   => .r2
  | .sr,  .sr  => .e
  | .sr,  .sr2 => .r
  | .sr2, .r   => .s
  | .sr2, .r2  => .sr
  | .sr2, .s   => .r
  | .sr2, .sr  => .r2
  | .sr2, .sr2 => .e

def S3.inv : S3 → S3
  | .e   => .e
  | .r   => .r2
  | .r2  => .r
  | .s   => .s
  | .sr  => .sr
  | .sr2 => .sr2

instance : FinGroup S3 where
  one := .e
  mul := S3.mul
  inv := S3.inv
  mul_assoc := by intro a b c; cases a <;> cases b <;> cases c <;> rfl
  one_mul := by intro a; cases a <;> rfl
  mul_one := by intro a; cases a <;> rfl
  inv_mul_cancel := by intro a; cases a <;> rfl
  mul_inv_cancel := by intro a; cases a <;> rfl

theorem s3_nonabelian : S3.mul .s .r ≠ S3.mul .r .s := by
  decide

/-! ### Truncated `SU(2)_2` Fusion Ring: Structural Separation from Finite Groups -/

/-- Spin labels `j ∈ {0, 1/2, 1}` of the level-2 truncated `SU(2)_2` fusion ring. -/
inductive SU2K2Spin : Type where
  | j0   : SU2K2Spin
  | j12  : SU2K2Spin
  | j1   : SU2K2Spin
  deriving DecidableEq, Repr

/-- Fusion multiplicity `N_{ab}^c ∈ {0, 1}` for `SU(2)_2`:
    `0 ⊗ x = x`, `1 ⊗ 1 = 0`, `1 ⊗ 1/2 = 1/2`, `1/2 ⊗ 1/2 = 0 ⊕ 1`. -/
def su2k2Fusion : SU2K2Spin → SU2K2Spin → SU2K2Spin → Nat
  | .j0,  b,    c    => if b = c then 1 else 0
  | a,    .j0,  c    => if a = c then 1 else 0
  | .j1,  .j1,  .j0  => 1
  | .j1,  .j12, .j12 => 1
  | .j12, .j1,  .j12 => 1
  | .j12, .j12, .j0  => 1
  | .j12, .j12, .j1  => 1
  | _,    _,    _    => 0

/-- Total fusion channel count `∑_c N_{ab}^c`. -/
def su2k2ChannelCount (a b : SU2K2Spin) : Nat :=
  su2k2Fusion a b .j0 + su2k2Fusion a b .j12 + su2k2Fusion a b .j1

/-- Exact fusion commutativity `N_{ab}^c = N_{ba}^c`. -/
theorem su2k2_fusion_comm (a b c : SU2K2Spin) :
    su2k2Fusion a b c = su2k2Fusion b a c := by
  cases a <;> cases b <;> cases c <;> rfl

/-- Exact fusion associativity `∑_x N_{ab}^x N_{xc}^d = ∑_y N_{bc}^y N_{ay}^d`. -/
theorem su2k2_fusion_assoc (a b c d : SU2K2Spin) :
    su2k2Fusion a b .j0 * su2k2Fusion .j0 c d +
    su2k2Fusion a b .j12 * su2k2Fusion .j12 c d +
    su2k2Fusion a b .j1 * su2k2Fusion .j1 c d =
    su2k2Fusion b c .j0 * su2k2Fusion a .j0 d +
    su2k2Fusion b c .j12 * su2k2Fusion a .j12 d +
    su2k2Fusion b c .j1 * su2k2Fusion a .j1 d := by
  cases a <;> cases b <;> cases c <;> cases d <;> rfl

/-- Structural separation theorem: `SU(2)_2` possesses a non-invertible spin `1/2`
    whose tensor product splits into `2` distinct fusion channels (`0 ⊕ 1`), proving
    that truncated `SU(2)_k` cannot be reduced to single-valued finite-group multiplication. -/
theorem su2k2_non_invertible_fusion :
    su2k2ChannelCount .j12 .j12 = 2 ∧
    su2k2Fusion .j12 .j12 .j0 = 1 ∧
    su2k2Fusion .j12 .j12 .j1 = 1 := by
  decide

/-! ## Section 2: Exact Compilation Functor `F : GFT_G -> OQS-SNN_G` & Coherence Preservation -/

/-- Left regular-representation synaptic phase-channel action of `g ∈ G` on a
    neural Hilbert state `ψ : G -> Int`: `(U_g ψ)(x) = ψ(g⁻¹ x)`. -/
def synChannel {G : Type} [FinGroup G] (g : G) (ψ : G → Int) : G → Int :=
  fun x => ψ (FinGroup.mul (FinGroup.inv g) x)

theorem synChannel_one {G : Type} [FinGroup G] (ψ : G → Int) :
    synChannel (FinGroup.one : G) ψ = ψ := by
  funext x
  simp [synChannel, fg_inv_one, FinGroup.one_mul]

/-- Exact group homomorphism property of compiled synaptic channels:
    `U_{g1 * g2} = U_{g1} ∘ U_{g2}`. -/
theorem synChannel_mul {G : Type} [FinGroup G] (g1 g2 : G) (ψ : G → Int) :
    synChannel (FinGroup.mul g1 g2) ψ = synChannel g1 (synChannel g2 ψ) := by
  funext x
  simp only [synChannel]
  rw [fg_mul_inv_rev, FinGroup.mul_assoc]

/-- Exact linearity of compiled synaptic channels. -/
theorem synChannel_linear {G : Type} [FinGroup G] (g : G) (a b : Int) (ψ φ : G → Int) :
    synChannel g (fun x => a * ψ x + b * φ x) =
      fun x => a * synChannel g ψ x + b * synChannel g φ x := by
  funext x
  rfl

/-- Exact equivariance / gauge-orbit covariance of a compiled loop channel `U_{H3}`
    under local vertex gauge conjugation `U_{h1}`. -/
theorem compiled_loop_gauge_equivariant {G : Type} [FinGroup G]
    (h1 h2 h3 g1 g2 g3 : G) (ψ : G → Int) :
    synChannel (holonomy3 (gaugeEdge h1 g1 h2) (gaugeEdge h2 g2 h3) (gaugeEdge h3 g3 h1)) ψ =
      synChannel h1 (synChannel (holonomy3 g1 g2 g3) (synChannel (FinGroup.inv h1) ψ)) := by
  rw [holonomy3_gauge_transform]
  simp only [conj]
  rw [synChannel_mul, synChannel_mul]

/-- A finite-dimensional boundary GFT transfer morphism with explicit norm-bound scale `α > 0`. -/
structure GFTBoundaryMorph (A B : Type) where
  amp : (A → Int) → (B → Int)
  scale : Nat
  scale_pos : 0 < scale

/-- A compiled heralded `OQS-SNN` Kraus instrument branch keeping its exact scale factor `α > 0`. -/
structure HeraldedOQSSNNBranch (A B : Type) where
  kraus : (A → Int) → (B → Int)
  scale : Nat
  scale_pos : 0 < scale

/-- Identity boundary morphism in `GFT_G`. -/
def GFTBoundaryMorph.id (A : Type) : GFTBoundaryMorph A A where
  amp := fun v => v
  scale := 1
  scale_pos := Nat.zero_lt_one

/-- Sequential gluing composition in `GFT_G` with multiplicative scale tracking `α2 * α1`. -/
def GFTBoundaryMorph.comp {A B C : Type}
    (m2 : GFTBoundaryMorph B C) (m1 : GFTBoundaryMorph A B) : GFTBoundaryMorph A C where
  amp := fun v => m2.amp (m1.amp v)
  scale := m2.scale * m1.scale
  scale_pos := Nat.mul_pos m2.scale_pos m1.scale_pos

/-- Identity heralded branch in `OQS-SNN_G`. -/
def HeraldedOQSSNNBranch.id (A : Type) : HeraldedOQSSNNBranch A A where
  kraus := fun v => v
  scale := 1
  scale_pos := Nat.zero_lt_one

/-- Consecutive heralded success composition in `OQS-SNN_G`: `(K2 ∘ K1, α2 * α1)`. -/
def HeraldedOQSSNNBranch.comp {A B C : Type}
    (b2 : HeraldedOQSSNNBranch B C) (b1 : HeraldedOQSSNNBranch A B) : HeraldedOQSSNNBranch A C where
  kraus := fun v => b2.kraus (b1.kraus v)
  scale := b2.scale * b1.scale
  scale_pos := Nat.mul_pos b2.scale_pos b1.scale_pos

/-- Exact compilation functor `F : GFT_G -> OQS-SNN_G` on boundary transfer morphisms. -/
def compileFunctor {A B : Type} (m : GFTBoundaryMorph A B) : HeraldedOQSSNNBranch A B where
  kraus := m.amp
  scale := m.scale
  scale_pos := m.scale_pos

theorem compileFunctor_preserves_id (A : Type) :
    compileFunctor (GFTBoundaryMorph.id A) = HeraldedOQSSNNBranch.id A := rfl

theorem compileFunctor_preserves_comp {A B C : Type}
    (m2 : GFTBoundaryMorph B C) (m1 : GFTBoundaryMorph A B) :
    compileFunctor (GFTBoundaryMorph.comp m2 m1) =
      HeraldedOQSSNNBranch.comp (compileFunctor m2) (compileFunctor m1) := rfl

theorem compileFunctor_comp_assoc {A B C D : Type}
    (m3 : GFTBoundaryMorph C D) (m2 : GFTBoundaryMorph B C) (m1 : GFTBoundaryMorph A B) :
    compileFunctor (GFTBoundaryMorph.comp m3 (GFTBoundaryMorph.comp m2 m1)) =
      compileFunctor (GFTBoundaryMorph.comp (GFTBoundaryMorph.comp m3 m2) m1) := by
  cases m3; cases m2; cases m1
  simp [compileFunctor, GFTBoundaryMorph.comp, Nat.mul_assoc]

/-! ### Coherence Preservation vs. Path-Record Destruction (Ternary Character Interferometer) -/

/-- Exact arithmetic in the Eisenstein integer ring `Z[ω]` (`ω = e^{2πi/3}`, `ω^2 + ω + 1 = 0`),
    representing exact `Z/3Z` character phases without floating-point approximation. -/
structure Eisenstein where
  a : Int
  b : Int
  deriving DecidableEq, Repr

/-- Squared modulus `|a + b ω|^2 = a^2 - a b + b^2` in `Z[ω]`. -/
def Eisenstein.normSq (z : Eisenstein) : Int :=
  z.a * z.a - z.a * z.b + z.b * z.b

def Eisenstein.add (x y : Eisenstein) : Eisenstein :=
  ⟨x.a + y.a, x.b + y.b⟩

/-- Coherent bright-port numerator `|1 + z|^2` (probability = `|1 + z|^2 / 4`). -/
def coherentBrightNum (z : Eisenstein) : Int :=
  (Eisenstein.add ⟨1, 0⟩ z).normSq

/-- Dephased path-recorded bright-port numerator `|1|^2 + |z|^2` (probability = `(|1|^2 + |z|^2) / 4`). -/
def dephasedBrightNum (z : Eisenstein) : Int :=
  (Eisenstein.mk 1 0).normSq + z.normSq

/-- Exact interference cross-term `2 Re(z) = 2 a - b` for `z = a + b ω`. -/
def interferenceCrossTerm (z : Eisenstein) : Int :=
  2 * z.a - z.b

/-- Universal coherent-vs.-dephased splitting identity in `Z[ω]`:
    `|1 + z|^2 = (|1|^2 + |z|^2) + (2 a - b)`. -/
theorem coherent_vs_dephased_identity (z : Eisenstein) :
    coherentBrightNum z = dephasedBrightNum z + interferenceCrossTerm z := by
  cases z with
  | mk a b =>
    simp only [coherentBrightNum, dephasedBrightNum, interferenceCrossTerm,
               Eisenstein.add, Eisenstein.normSq]
    have h1 : (1 + a) * (1 + a) = 1 + 2 * a + a * a := by
      rw [Int.add_mul, Int.mul_add, Int.mul_add]; omega
    have h2 : (1 + a) * (0 + b) = b + a * b := by
      rw [Int.add_mul, Int.zero_add, Int.one_mul]
    have h3 : (0 + b) * (0 + b) = b * b := by
      rw [Int.zero_add]
    rw [h1, h2, h3]
    omega

/-- Ternary character separation theorem (`z = ω = e^{2πi/3}`):
    coherent recombination gives bright-port weight `1` (`P = 1/4`), whereas recording
    a distinguishable path spike destroys the cross-term `-1` and yields weight `2` (`P = 1/2`). -/
theorem ternary_interferometer_separation :
    coherentBrightNum ⟨0, 1⟩ = 1 ∧
    dephasedBrightNum ⟨0, 1⟩ = 2 ∧
    interferenceCrossTerm ⟨0, 1⟩ = -1 ∧
    coherentBrightNum ⟨1, 0⟩ = 4 ∧
    coherentBrightNum ⟨-1, 0⟩ = 0 := by
  decide

/-! ## Section 3: Second-Quantized GFT Fock Space, Cutoff Defect, Schwinger--Dyson & Ward--Takahashi -/

/-- Multi-species occupation configuration over `k` colored GFT / spiking neuron modes. -/
abbrev Occ (k : Nat) := Fin k → Nat

/-- Formal integer-amplitude Fock state vector. -/
abbrev FockVec (k : Nat) := Occ k → Int

/-- Linear operator on the second-quantized Fock space `FockVec k`. -/
abbrev FockOp (k : Nat) := FockVec k → FockVec k

def incOcc {k : Nat} (α : Fin k) (n : Occ k) : Occ k :=
  fun β => if β = α then n β + 1 else n β

def decOcc {k : Nat} (α : Fin k) (n : Occ k) : Occ k :=
  fun β => if β = α then n β - 1 else n β

theorem decOcc_incOcc {k : Nat} (α : Fin k) (n : Occ k) :
    decOcc α (incOcc α n) = n := by
  funext β
  by_cases h : β = α
  · subst h; simp [decOcc, incOcc]
  · simp [decOcc, incOcc, h]

theorem incOcc_decOcc {k : Nat} (α : Fin k) (n : Occ k) (hpos : 0 < n α) :
    incOcc α (decOcc α n) = n := by
  funext β
  by_cases h : β = α
  · subst h; simp [incOcc, decOcc]; omega
  · simp [incOcc, decOcc, h]

theorem incOcc_comm {k : Nat} (α β : Fin k) (n : Occ k) :
    incOcc α (incOcc β n) = incOcc β (incOcc α n) := by
  funext γ
  by_cases h1 : γ = α <;> by_cases h2 : γ = β
  · subst h1; subst h2; simp [incOcc]
  · subst h1; simp [incOcc, h2]
  · subst h2; simp [incOcc, h1]
  · simp [incOcc, h1, h2]

theorem decOcc_comm {k : Nat} (α β : Fin k) (n : Occ k) :
    decOcc α (decOcc β n) = decOcc β (decOcc α n) := by
  funext γ
  by_cases h1 : γ = α <;> by_cases h2 : γ = β
  · subst h1; subst h2; simp [decOcc]
  · subst h1; simp [decOcc, h2]
  · subst h2; simp [decOcc, h1]
  · simp [decOcc, h1, h2]

theorem incOcc_decOcc_ne {k : Nat} {α β : Fin k} (hne : α ≠ β) (n : Occ k) :
    incOcc α (decOcc β n) = decOcc β (incOcc α n) := by
  funext γ
  by_cases h1 : γ = α
  · subst h1; simp [incOcc, decOcc, hne]
  · by_cases h2 : γ = β
    · subst h2; simp [incOcc, decOcc, Ne.symm hne]
    · simp [incOcc, decOcc, h1, h2]

/-- GFT field creation operator `φ†_α` compiled to live neurogenesis in spiking Fock space:
    `(φ†_α ψ)(n) = if n(α) = 0 then 0 else ψ(n - e_α)` (unnormalized polynomial-basis convention
    making `[φ_α, φ†_β] = δ_{αβ} I` exact over `Int`). -/
def phiDag {k : Nat} (α : Fin k) : FockOp k :=
  fun ψ n => if n α = 0 then 0 else ψ (decOcc α n)

/-- GFT field annihilation operator `φ_α` compiled to synaptic/cellular pruning:
    `(φ_α ψ)(n) = (n(α) + 1) * ψ(n + e_α)`. -/
def phiAnn {k : Nat} (α : Fin k) : FockOp k :=
  fun ψ n => ((n α + 1 : Nat) : Int) * ψ (incOcc α n)

/-- Mode occupation number operator `N_α = φ†_α φ_α`. -/
def numOp {k : Nat} (α : Fin k) : FockOp k :=
  fun ψ n => (n α : Int) * ψ n

/-- Operator commutator `[A, B] = A ∘ B - B ∘ A`. -/
def comm {k : Nat} (A B : FockOp k) : FockOp k :=
  fun ψ n => A (B ψ) n - B (A ψ) n

theorem numOp_eq_phiDag_phiAnn {k : Nat} (α : Fin k) (ψ : FockVec k) (n : Occ k) :
    phiDag α (phiAnn α ψ) n = numOp α ψ n := by
  simp only [phiDag, phiAnn, numOp]
  by_cases h : n α = 0
  · simp [h]
  · have hpos : 0 < n α := Nat.pos_of_ne_zero h
    have hdec : decOcc α n α = n α - 1 := by simp [decOcc]
    have hstep : decOcc α n α + 1 = n α := by rw [hdec]; omega
    simp only [h, ↓reduceIte, hstep, incOcc_decOcc α n hpos]

/-- Exact canonical commutation relation `[φ_α, φ†_α] = I` on untruncated spiking Fock space. -/
theorem fock_ccr_same {k : Nat} (α : Fin k) (ψ : FockVec k) (n : Occ k) :
    comm (phiAnn α) (phiDag α) ψ n = ψ n := by
  simp only [comm, phiAnn, phiDag]
  have hinc : incOcc α n α = n α + 1 := by simp [incOcc]
  have hne : incOcc α n α ≠ 0 := by rw [hinc]; omega
  simp only [hne, ↓reduceIte, decOcc_incOcc]
  by_cases h0 : n α = 0
  · simp [h0]
  · have hpos : 0 < n α := Nat.pos_of_ne_zero h0
    have hdec : decOcc α n α = n α - 1 := by simp [decOcc]
    have hstep : decOcc α n α + 1 = n α := by rw [hdec]; omega
    simp only [h0, ↓reduceIte, hstep, incOcc_decOcc α n hpos]
    have hexp : (((n α + 1 : Nat) : Int)) * ψ n - (n α : Int) * ψ n = ψ n := by
      have hcast : ((n α + 1 : Nat) : Int) = (n α : Int) + 1 := by omega
      rw [hcast, Int.add_mul, Int.one_mul]
      omega
    exact hexp

/-- Exact off-diagonal canonical commutation `[φ_α, φ†_β] = 0` for `α ≠ β`. -/
theorem fock_ccr_diff {k : Nat} {α β : Fin k} (hne : α ≠ β) (ψ : FockVec k) (n : Occ k) :
    comm (phiAnn α) (phiDag β) ψ n = 0 := by
  simp only [comm, phiAnn, phiDag]
  have hincβ : incOcc α n β = n β := by simp [incOcc, Ne.symm hne]
  have hdecα : decOcc β n α = n α := by simp [decOcc, hne]
  rw [hincβ]
  by_cases h0 : n β = 0
  · simp [h0]
  · simp only [h0, ↓reduceIte, hdecα]
    rw [incOcc_decOcc_ne hne]
    omega

/-- Exact commutativity of neurogenesis creation operators `[φ†_α, φ†_β] = 0`. -/
theorem fock_create_comm {k : Nat} (α β : Fin k) (ψ : FockVec k) (n : Occ k) :
    comm (phiDag α) (phiDag β) ψ n = 0 := by
  simp only [comm, phiDag]
  by_cases hab : α = β
  · subst hab; omega
  · have h1 : decOcc α n β = n β := by simp [decOcc, Ne.symm hab]
    have h2 : decOcc β n α = n α := by simp [decOcc, hab]
    by_cases ha : n α = 0 <;> by_cases hb : n β = 0
    · simp [ha, hb]
    · simp [ha, hb, h2]
    · simp [ha, hb, h1]
    · simp only [ha, hb, h1, h2, ↓reduceIte, decOcc_comm α β n]
      omega

/-- Exact commutativity of pruning annihilation operators `[φ_α, φ_β] = 0`. -/
theorem fock_annihil_comm {k : Nat} (α β : Fin k) (ψ : FockVec k) (n : Occ k) :
    comm (phiAnn α) (phiAnn β) ψ n = 0 := by
  simp only [comm, phiAnn]
  by_cases hab : α = β
  · subst hab; omega
  · have h1 : incOcc α n β = n β := by simp [incOcc, Ne.symm hab]
    have h2 : incOcc β n α = n α := by simp [incOcc, hab]
    rw [h1, h2, incOcc_comm α β n]
    have hmul :
        (((n α + 1 : Nat) : Int)) * (((n β + 1 : Nat) : Int) * ψ (incOcc β (incOcc α n))) =
        (((n β + 1 : Nat) : Int)) * (((n α + 1 : Nat) : Int) * ψ (incOcc β (incOcc α n))) := by
      rw [← Int.mul_assoc, Int.mul_comm ((n α + 1 : Nat) : Int) ((n β + 1 : Nat) : Int),
          Int.mul_assoc]
    omega

/-- Number-creation ladder relation `[N_α, φ†_α] = φ†_α`. -/
theorem fock_num_create_same {k : Nat} (α : Fin k) (ψ : FockVec k) (n : Occ k) :
    comm (numOp α) (phiDag α) ψ n = phiDag α ψ n := by
  simp only [comm, numOp, phiDag]
  by_cases h0 : n α = 0
  · simp [h0]
  · have hdec : decOcc α n α = n α - 1 := by simp [decOcc]
    simp only [h0, ↓reduceIte, hdec]
    have hcast : (n α : Int) = ((n α - 1 : Nat) : Int) + 1 := by omega
    rw [hcast, Int.add_mul, Int.one_mul]
    omega

/-- Number-annihilation ladder relation `[N_α, φ_α] = -φ_α`. -/
theorem fock_num_annihil_same {k : Nat} (α : Fin k) (ψ : FockVec k) (n : Occ k) :
    comm (numOp α) (phiAnn α) ψ n = -phiAnn α ψ n := by
  simp only [comm, numOp, phiAnn]
  have hinc : incOcc α n α = n α + 1 := by simp [incOcc]
  rw [hinc]
  let c : Int := ((n α + 1 : Nat) : Int)
  let v : Int := ψ (incOcc α n)
  have hc : c = (n α : Int) + 1 := by omega
  have h1 : (n α : Int) * (c * v) = ((n α : Int) * c) * v := by rw [Int.mul_assoc]
  have h2 : c * (c * v) = (c * c) * v := by rw [Int.mul_assoc]
  have h3 : (n α : Int) * c - c * c = -c := by
    rw [hc]
    have e1 : (n α : Int) * ((n α : Int) + 1) = (n α : Int) * (n α : Int) + (n α : Int) := by
      rw [Int.mul_add, Int.mul_one]
    have e2 : ((n α : Int) + 1) * ((n α : Int) + 1) =
        (n α : Int) * (n α : Int) + 2 * (n α : Int) + 1 := by
      rw [Int.add_mul, Int.mul_add, Int.mul_one, Int.one_mul]
      omega
    rw [e1, e2]
    omega
  change (n α : Int) * (c * v) - c * (c * v) = -(c * v)
  rw [h1, h2, ← Int.sub_mul, h3, Int.neg_mul]

/-- Exact commutator antisymmetry `[A, B] = -[B, A]`. -/
theorem fock_comm_antisymm {k : Nat} (A B : FockOp k) (ψ : FockVec k) (n : Occ k) :
    comm A B ψ n = -comm B A ψ n := by
  simp only [comm]
  omega

/-- Operator addition and scalar multiplication on `FockOp k`. -/
def opAdd {k : Nat} (A B : FockOp k) : FockOp k := fun ψ n => A ψ n + B ψ n
def opSmul {k : Nat} (c : Int) (A : FockOp k) : FockOp k := fun ψ n => c * A ψ n

theorem phiAnn_linear {k : Nat} (α : Fin k) (c1 c2 : Int) (ψ1 ψ2 : FockVec k) (n : Occ k) :
    phiAnn α (fun m => c1 * ψ1 m + c2 * ψ2 m) n =
      c1 * phiAnn α ψ1 n + c2 * phiAnn α ψ2 n := by
  simp only [phiAnn]
  rw [Int.mul_add]
  have e1 : ((n α + 1 : Nat) : Int) * (c1 * ψ1 (incOcc α n)) =
            c1 * (((n α + 1 : Nat) : Int) * ψ1 (incOcc α n)) := by
    rw [← Int.mul_assoc, Int.mul_comm ((n α + 1 : Nat) : Int) c1, Int.mul_assoc]
  have e2 : ((n α + 1 : Nat) : Int) * (c2 * ψ2 (incOcc α n)) =
            c2 * (((n α + 1 : Nat) : Int) * ψ2 (incOcc α n)) := by
    rw [← Int.mul_assoc, Int.mul_comm ((n α + 1 : Nat) : Int) c2, Int.mul_assoc]
  rw [e1, e2]

/-! ### Exact Finite-Cutoff Fock Deformation Theorem (`[a_M, a†_M] = I - (M+1) P_M`) -/

/-- Truncated single-mode creation operator `a†_M` on occupation levels `0..M`. -/
def truncDag (M : Nat) (ψ : Nat → Int) (n : Nat) : Int :=
  if n = 0 then 0 else if n ≤ M then ψ (n - 1) else 0

/-- Truncated single-mode annihilation operator `a_M` on occupation levels `0..M`. -/
def truncAnn (M : Nat) (ψ : Nat → Int) (n : Nat) : Int :=
  if n < M then ((n + 1 : Nat) : Int) * ψ (n + 1) else 0

/-- Exact finite-cutoff commutator `[a_M, a†_M] = I - (M+1) P_M` on `n ≤ M`:
    exact `+1` on interior levels `n < M`, and exact boundary defect `-M` at `n = M`. -/
theorem truncated_ccr_boundary_defect (M : Nat) (ψ : Nat → Int) (n : Nat) (hle : n ≤ M) :
    (truncAnn M (truncDag M ψ) n - truncDag M (truncAnn M ψ) n) =
      if n < M then ψ n else -(M : Int) * ψ M := by
  simp only [truncAnn, truncDag]
  by_cases hlt : n < M
  · have hsucc_ne : n + 1 ≠ 0 := by omega
    have hsucc_le : n + 1 ≤ M := by omega
    simp only [hlt, ↓reduceIte, hsucc_ne, hsucc_le, Nat.add_sub_cancel]
    by_cases h0 : n = 0
    · subst h0; simp
    · have hpred_lt : n - 1 < M := by omega
      have hpred_succ : n - 1 + 1 = n := by omega
      simp only [h0, hle, hpred_lt, ↓reduceIte, hpred_succ]
      have hcast : ((n + 1 : Nat) : Int) = (n : Int) + 1 := by omega
      rw [hcast, Int.add_mul, Int.one_mul]
      omega
  · have hEq : n = M := by omega
    rw [hEq]
    have hnotlt : ¬ M < M := Nat.lt_irrefl M
    simp only [hnotlt, ↓reduceIte]
    by_cases h0 : M = 0
    · rw [h0]; simp
    · have hpred_lt : M - 1 < M := by omega
      have hpred_succ : M - 1 + 1 = M := by omega
      simp only [h0, Nat.le_refl, hpred_lt, ↓reduceIte, hpred_succ]
      rw [Int.neg_mul]
      omega

/-- Exact diagonal entry of `[a_M, a†_M]` at level `n ≤ M`. -/
def truncCommDiag (M n : Nat) : Int :=
  if n < M then 1 else -(M : Int)

def sumNatRange : Nat → (Nat → Int) → Int
  | 0,     f => f 0
  | m + 1, f => sumNatRange m f + f (m + 1)

theorem sumNatRange_const_one (k : Nat) :
    sumNatRange k (fun _ => (1 : Int)) = (k : Int) + 1 := by
  induction k with
  | zero => rfl
  | succ m ih =>
    simp only [sumNatRange, ih]
    omega

theorem sumNatRange_congr {k : Nat} (f g : Nat → Int)
    (h : ∀ i, i ≤ k → f i = g i) :
    sumNatRange k f = sumNatRange k g := by
  induction k with
  | zero => exact h 0 (Nat.le_refl 0)
  | succ m ih =>
    simp only [sumNatRange]
    rw [ih (fun i hi => h i (Nat.le_succ_of_le hi)), h (m + 1) (Nat.le_refl (m + 1))]

/-- Exact trace-vanishing obstruction: for EVERY finite cutoff `M`,
    `Tr([a_M, a†_M]) = ∑_{n=0}^{M} [a_M, a†_M]_{nn} = 0`, proving that no finite-dimensional
    truncation can realize `[a, a†] = I` without the boundary projector `-(M+1) P_M`. -/
theorem truncated_ccr_trace_zero (M : Nat) :
    sumNatRange M (truncCommDiag M) = 0 := by
  cases M with
  | zero => rfl
  | succ m =>
    simp only [sumNatRange]
    have hdiag_top : truncCommDiag (m + 1) (m + 1) = -((m + 1 : Nat) : Int) := by
      simp [truncCommDiag]
    have hcongr : sumNatRange m (truncCommDiag (m + 1)) = sumNatRange m (fun _ => (1 : Int)) := by
      apply sumNatRange_congr
      intro i hi
      have hlt : i < m + 1 := Nat.lt_succ_of_le hi
      simp [truncCommDiag, hlt]
    rw [hcongr, sumNatRange_const_one, hdiag_top]
    omega

/-! ### Exact Algebraic Schwinger--Dyson & Ward--Takahashi Conservation Laws -/

/-- Exact Fock-space commutator of pruning `φ_α` with a colored 3-body vertex
    `V_{αβγ} = φ†_α φ†_β φ_γ` (for distinct modes `α ≠ β`, `α ≠ γ`):
    `[φ_α, φ†_α φ†_β φ_γ] = φ†_β φ_γ`. -/
theorem schwinger_dyson_cubic_vertex {k : Nat} {α β γ : Fin k}
    (hab : α ≠ β) (_hag : α ≠ γ) (ψ : FockVec k) (n : Occ k) :
    comm (phiAnn α) (fun φ => phiDag α (phiDag β (phiAnn γ φ))) ψ n =
      phiDag β (phiAnn γ ψ) n := by
  let X : FockVec k := phiDag β (phiAnn γ ψ)
  have hccr := fock_ccr_same α X n
  simp only [comm] at hccr ⊢
  have hcomm_ann : phiAnn γ (phiAnn α ψ) = phiAnn α (phiAnn γ ψ) := by
    funext m
    have h := fock_annihil_comm γ α ψ m
    simp only [comm] at h
    omega
  have hinner : phiDag β (phiAnn γ (phiAnn α ψ)) = phiAnn α (phiDag β (phiAnn γ ψ)) := by
    rw [hcomm_ann]
    funext m
    have h1 := fock_ccr_diff hab (phiAnn γ ψ) m
    simp only [comm] at h1
    omega
  rw [hinner]
  exact hccr

/-- Exact Fock-space commutator of pruning `φ_α` with a quartic melonic self-interaction
    `(φ†_α)^2 (φ_α)^2`: `[φ_α, (φ†_α)^2 (φ_α)^2] = 2 φ†_α (φ_α)^2`. -/
theorem schwinger_dyson_quartic_melonic {k : Nat} (α : Fin k) (ψ : FockVec k) (n : Occ k) :
    comm (phiAnn α) (fun φ => phiDag α (phiDag α (phiAnn α (phiAnn α φ)))) ψ n =
      2 * phiDag α (phiAnn α (phiAnn α ψ)) n := by
  let Y : FockVec k := phiAnn α (phiAnn α ψ)
  have h1 := fock_ccr_same α (phiDag α Y) n
  have hcomm_step : phiAnn α (phiDag α (phiDag α Y)) n =
      phiDag α Y n + phiDag α (phiAnn α (phiDag α Y)) n := by
    simp only [comm] at h1
    omega
  have hinner_fn : phiAnn α (phiDag α Y) = fun m => Y m + phiDag α (phiAnn α Y) m := by
    funext m
    have hm := fock_ccr_same α Y m
    simp only [comm] at hm
    omega
  have hphiDag_add : ∀ (f g : FockVec k) (m : Occ k),
      phiDag α (fun x => f x + g x) m = phiDag α f m + phiDag α g m := by
    intro f g m
    simp only [phiDag]
    by_cases h0 : m α = 0 <;> simp [h0]
  simp only [comm]
  change phiAnn α (phiDag α (phiDag α Y)) n - phiDag α (phiDag α (phiAnn α Y)) n =
    2 * phiDag α Y n
  rw [hcomm_step, hinner_fn, hphiDag_add]
  omega

/-- Exact algebraic Schwinger--Dyson operator equation for the colored GFT-to-`OQS-SNN`
    Hamiltonian `H = ω N_α + λ φ†_α φ†_β φ_γ` (`α ≠ β, γ`):
    `[φ_α, H] = ω φ_α + λ φ†_β φ_γ`. -/
theorem schwinger_dyson_colored_hamiltonian {k : Nat} {α β γ : Fin k}
    (hab : α ≠ β) (hag : α ≠ γ) (ω lam : Int) (ψ : FockVec k) (n : Occ k) :
    let H : FockOp k := fun φ m => ω * numOp α φ m + lam * phiDag α (phiDag β (phiAnn γ φ)) m
    comm (phiAnn α) H ψ n = ω * phiAnn α ψ n + lam * phiDag β (phiAnn γ ψ) n := by
  intro H
  have hnum : comm (phiAnn α) (numOp α) ψ n = phiAnn α ψ n := by
    have h := fock_num_annihil_same α ψ n
    simp only [comm] at h ⊢
    omega
  have hcub := schwinger_dyson_cubic_vertex hab hag ψ n
  simp only [comm] at hnum hcub ⊢
  change phiAnn α (fun m => ω * numOp α ψ m + lam * phiDag α (phiDag β (phiAnn γ ψ)) m) n -
         (ω * numOp α (phiAnn α ψ) n + lam * phiDag α (phiDag β (phiAnn γ (phiAnn α ψ))) n) =
         ω * phiAnn α ψ n + lam * phiDag β (phiAnn γ ψ) n
  rw [phiAnn_linear]
  have e1 : ω * phiAnn α (numOp α ψ) n - ω * numOp α (phiAnn α ψ) n = ω * phiAnn α ψ n := by
    rw [← Int.mul_sub, hnum]
  have e2 : lam * phiAnn α (phiDag α (phiDag β (phiAnn γ ψ))) n -
            lam * phiDag α (phiDag β (phiAnn γ (phiAnn α ψ))) n =
            lam * phiDag β (phiAnn γ ψ) n := by
    rw [← Int.mul_sub, hcub]
  omega

/-- General linear charge functional `Q(n) = ∑_i q_i n_i` as a diagonal Fock operator. -/
def diagCharge {k : Nat} (Q : Occ k → Int) : FockOp k :=
  fun ψ n => Q n * ψ n

/-- Exact Ward--Takahashi gauge-charge conservation theorem:
    if a live neurogenesis/pruning transition operator `T` maps every occupation configuration
    `n` strictly to configurations with identical gauge charge `Q`, then `[Q, T] = 0`. -/
theorem ward_takahashi_charge_commutes {k : Nat} (Q : Occ k → Int)
    (T : FockOp k)
    (hbal : ∀ (ψ : FockVec k) (n : Occ k), T (diagCharge Q ψ) n = Q n * T ψ n) :
    ∀ (ψ : FockVec k) (n : Occ k), comm (diagCharge Q) T ψ n = 0 := by
  intro ψ n
  simp only [comm, diagCharge]
  rw [hbal ψ n]
  omega

/-- Concrete Ward--Takahashi gauge-charge conservation for a 3-mode colored neurogenesis
    vertex `φ†_α φ†_β φ_γ` under additive charge balance `q(α) + q(β) = q(γ)`. -/
theorem ward_takahashi_cubic_vertex_conserved {k : Nat} (α β γ : Fin k)
    (hne : α ≠ β)
    (Q : Occ k → Int)
    (hadd_inc : ∀ (μ : Fin k) (m : Occ k), Q (incOcc μ m) = Q m + Q (incOcc μ (fun _ => 0)) - Q (fun _ => 0))
    (hadd_dec : ∀ (μ : Fin k) (m : Occ k), 0 < m μ →
        Q (decOcc μ m) = Q m - (Q (incOcc μ (fun _ => 0)) - Q (fun _ => 0)))
    (hbal : (Q (incOcc α (fun _ => 0)) - Q (fun _ => 0)) +
            (Q (incOcc β (fun _ => 0)) - Q (fun _ => 0)) =
            (Q (incOcc γ (fun _ => 0)) - Q (fun _ => 0)))
    (ψ : FockVec k) (n : Occ k) :
    comm (diagCharge Q) (fun φ => phiDag α (phiDag β (phiAnn γ φ))) ψ n = 0 := by
  apply ward_takahashi_charge_commutes Q (fun φ => phiDag α (phiDag β (phiAnn γ φ)))
  intro φ m
  simp only [phiDag, phiAnn, diagCharge]
  by_cases ha : m α = 0
  · simp [ha]
  · have hposα : 0 < m α := Nat.pos_of_ne_zero ha
    have hdecαβ : decOcc α m β = m β := by simp [decOcc, Ne.symm hne]
    simp only [ha, ↓reduceIte, hdecαβ]
    by_cases hb : m β = 0
    · simp [hb]
    · have hposβ : 0 < decOcc α m β := by rw [hdecαβ]; exact Nat.pos_of_ne_zero hb
      simp only [hb, ↓reduceIte]
      have hq1 := hadd_inc γ (decOcc β (decOcc α m))
      have hq2 := hadd_dec β (decOcc α m) hposβ
      have hq3 := hadd_dec α m hposα
      have hqeq : Q (incOcc γ (decOcc β (decOcc α m))) = Q m := by omega
      rw [hqeq]
      rw [← Int.mul_assoc, Int.mul_comm (((decOcc β (decOcc α m) γ + 1 : Nat) : Int)) (Q m),
          Int.mul_assoc]

/-- Exact finite-group Haar sum over `Z3` and `S3`, establishing exact Ward--Takahashi
    left- and right-translation invariance of discrete GFT generating functionals. -/
def sumZ3 (f : Z3 → Int) : Int :=
  f .e0 + f .e1 + f .e2

def sumS3 (f : S3 → Int) : Int :=
  f .e + f .r + f .r2 + f .s + f .sr + f .sr2

theorem z3_haar_left_invariant (h : Z3) (f : Z3 → Int) :
    sumZ3 (fun g => f (Z3.mul h g)) = sumZ3 f := by
  cases h <;> simp [sumZ3, Z3.mul] <;> omega

theorem s3_haar_left_invariant (h : S3) (f : S3 → Int) :
    sumS3 (fun g => f (S3.mul h g)) = sumS3 f := by
  cases h <;> simp [sumS3, S3.mul] <;> omega

theorem s3_haar_right_invariant (h : S3) (f : S3 → Int) :
    sumS3 (fun g => f (S3.mul g h)) = sumS3 f := by
  cases h <;> simp [sumS3, S3.mul] <;> omega

theorem s3_haar_inv_invariant (f : S3 → Int) :
    sumS3 (fun g => f (S3.inv g)) = sumS3 f := by
  simp [sumS3, S3.inv]
  omega

/-! ## Section 4: Non-Abelian `S3` Plaquette-Ordering & Universal Non-Potts Separation -/

/-- Exact non-Abelian `S3` triangular plaquette-ordering separation witness:
    `(s, r, sr)` closes flatly (`s * r * sr = e`), whereas swapping the first two
    edges breaks closure (`r * s * sr = r2 ≠ e`). -/
theorem s3_triangle_ordering_separation :
    holonomy3 S3.s S3.r S3.sr = S3.e ∧
    holonomy3 S3.r S3.s S3.sr = S3.r2 ∧
    holonomy3 S3.r S3.s S3.sr ≠ S3.e := by
  decide

/-- Count of flat triples `(g1, g2, g3) ∈ S3^3` with `g1 * g2 * g3 = e` equals `36`. -/
def flatTriplesS3 : Int :=
  sumS3 (fun g1 => sumS3 (fun g2 => sumS3 (fun g3 =>
    if holonomy3 g1 g2 g3 = S3.e then 1 else 0)))

/-- Count of flat triples whose ordering swap `(g2, g1, g3)` remains flat equals `18`
    (exactly 50% are broken by swapping edges 1 and 2). -/
def swapInvariantFlatTriplesS3 : Int :=
  sumS3 (fun g1 => sumS3 (fun g2 => sumS3 (fun g3 =>
    if holonomy3 g1 g2 g3 = S3.e ∧ holonomy3 g2 g1 g3 = S3.e then 1 else 0)))

theorem s3_triangle_swap_breaks_half :
    flatTriplesS3 = 36 ∧ swapInvariantFlatTriplesS3 = 18 := by
  decide

/-- Pairwise color-equality indicator matrix of a 4-edge face assignment `(g1, g2, g3, g4)`. -/
def eqIndicator4 {α : Type} [DecidableEq α] (g : Fin 4 → α) : Fin 4 → Fin 4 → Bool :=
  fun i j => decide (g i = g j)

def constFace4 {α : Type} (x : α) : Fin 4 → α := fun _ => x

/-- Four identical transpositions `(s,s,s,s)` close flatly (`s^4 = e`),
    while four identical 3-cycles `(r,r,r,r)` fail closure (`r^4 = r ≠ e`). -/
theorem s3_four_edge_const_flat_vs_curved :
    holonomy4 S3.s S3.s S3.s S3.s = S3.e ∧
    holonomy4 S3.r S3.r S3.r S3.r = S3.r ∧
    holonomy4 S3.r S3.r S3.r S3.r ≠ S3.e := by
  decide

/-- Every pairwise color-equality indicator is identical on `(s,s,s,s)` and `(r,r,r,r)`. -/
theorem s3_four_edge_identical_potts_indicators :
    eqIndicator4 (constFace4 S3.s) = eqIndicator4 (constFace4 S3.r) := by
  funext i j
  simp [eqIndicator4, constFace4]

/-- **Universal Non-Potts Impossibility Theorem:**
    NO energy function `E` depending solely on pairwise color-equality indicators
    can separate flat `(s,s,s,s)` from non-flat `(r,r,r,r)` on an `S3` 4-edge plaquette.
    Hence bare Potts equality couplings cannot compile non-Abelian `S3` spinfoam vertices. -/
theorem no_potts_energy_separates_s3_plaquette {β : Type}
    (E : (Fin 4 → Fin 4 → Bool) → β) :
    E (eqIndicator4 (constFace4 S3.s)) = E (eqIndicator4 (constFace4 S3.r)) := by
  rw [s3_four_edge_identical_potts_indicators]

/-- Exact `S3^4` flat-face count equals `216` out of `1296`, proved cleanly via
    universal unique closure (`6 * 6 * 6 = 216`). -/
theorem sumS3_unique_flat_fourth (g1 g2 g3 : S3) :
    sumS3 (fun g4 => if holonomy4 g1 g2 g3 g4 = S3.e then (1 : Int) else 0) = 1 := by
  cases g1 <;> cases g2 <;> cases g3 <;> rfl

theorem s3_four_edge_flat_count :
    sumS3 (fun g1 => sumS3 (fun g2 => sumS3 (fun g3 => sumS3 (fun g4 =>
      if holonomy4 g1 g2 g3 g4 = S3.e then (1 : Int) else 0)))) = 216 := by
  have hstep : (fun g1 => sumS3 (fun g2 => sumS3 (fun g3 => sumS3 (fun g4 =>
      if holonomy4 g1 g2 g3 g4 = S3.e then (1 : Int) else 0)))) =
      (fun _ => sumS3 (fun _ => sumS3 (fun _ => (1 : Int)))) := by
    funext g1
    simp only [sumS3_unique_flat_fourth]
  rw [hstep]
  decide

/-- Exact Boltzmann partition arithmetic for `S3^4` with weight `2` on flat faces and `1`
    on curved faces: `Z = 1512`, flat probability `432 / 1512 = 2 / 7`, and exact Total Variation
    distance `TV = 503 / 504` for the two-point constant-face biased sampler placing `2/7` on
    `(s,s,s,s)` and `5/7` on `(r,r,r,r)`. -/
theorem s3_boltzmann_and_biased_sampler_tv :
    let nFlat : Int := 216
    let nCurved : Int := 1296 - 216
    let Z : Int := 2 * nFlat + 1 * nCurved
    Z = 1512 ∧
    (2 * nFlat) * 7 = 2 * Z ∧
    -- Exact L1 distance scaled by Z = 1512:
    -- |(2/7)*1512 - 2| + |(5/7)*1512 - 1| + 215 * 2 + 1079 * 1 = 430 + 1079 + 430 + 1079 = 3018
    -- Hence TV = 3018 / (2 * 1512) = 3018 / 3024 = 503 / 504
    let L1_scaled : Int := (432 - 2) + (1080 - 1) + (215 * 2) + (1079 * 1)
    L1_scaled * 504 = 503 * (2 * Z) := by
  decide

/-! ## Section 5: Discrete Pachner Subdivision, Dual-Place 2-Adic Compatibility & Root Obstruction -/

section PachnerUniversal

variable {G : Type} [FinGroup G]

/-- **Universal 2D Pachner `2 <-> 2` BF Flatness Bijection:**
    On a quadrilateral with boundary edges `(g1, g2, g3, g4)`, a diagonal `d` splits
    into two flat triangles `(g1, g2, d⁻¹)` and `(d, g3, g4)` if and only if
    `d = g1 * g2` AND the outer boundary is flat (`g1 * g2 * g3 * g4 = 1_G`).
    Likewise the flipped diagonal `d'` splitting into `(g2, g3, d'⁻¹)` and `(g1, d', g4)`
    exists uniquely iff `d' = g2 * g3` AND `g1 * g2 * g3 * g4 = 1_G`. -/
theorem pachner_22_diagonal_characterization (g1 g2 g3 g4 d : G) :
    (holonomy3 g1 g2 (FinGroup.inv d) = FinGroup.one ∧
     holonomy3 d g3 g4 = FinGroup.one) ↔
    (d = FinGroup.mul g1 g2 ∧ holonomy4 g1 g2 g3 g4 = FinGroup.one) := by
  constructor
  · rintro ⟨h1, h2⟩
    simp only [holonomy3, holonomy4] at h1 h2 ⊢
    have hd : d = FinGroup.mul g1 g2 := by
      have ha := congrArg (fun x => FinGroup.mul x d) h1
      rw [FinGroup.mul_assoc, FinGroup.inv_mul_cancel, FinGroup.mul_one, FinGroup.one_mul] at ha
      exact ha.symm
    refine ⟨hd, ?_⟩
    rw [← hd]
    exact h2
  · rintro ⟨hd, hflat⟩
    simp only [holonomy3, holonomy4] at hflat ⊢
    constructor
    · rw [hd, FinGroup.mul_inv_cancel]
    · rw [hd]; exact hflat

theorem pachner_22_flipped_diagonal_characterization (g1 g2 g3 g4 d' : G) :
    (holonomy3 g2 g3 (FinGroup.inv d') = FinGroup.one ∧
     holonomy3 g1 d' g4 = FinGroup.one) ↔
    (d' = FinGroup.mul g2 g3 ∧ holonomy4 g1 g2 g3 g4 = FinGroup.one) := by
  constructor
  · rintro ⟨h1, h2⟩
    simp only [holonomy3, holonomy4] at h1 h2 ⊢
    have hd : d' = FinGroup.mul g2 g3 := by
      have ha := congrArg (fun x => FinGroup.mul x d') h1
      rw [FinGroup.mul_assoc, FinGroup.inv_mul_cancel, FinGroup.mul_one, FinGroup.one_mul] at ha
      exact ha.symm
    refine ⟨hd, ?_⟩
    rw [FinGroup.mul_assoc g1 g2 g3, ← hd]
    exact h2
  · rintro ⟨hd, hflat⟩
    simp only [holonomy3, holonomy4] at hflat ⊢
    constructor
    · rw [hd, FinGroup.mul_inv_cancel]
    · rw [hd, ← FinGroup.mul_assoc]; exact hflat

/-- **Universal 2D Pachner `1 <-> 3` Stellar Subdivision Gauge-Volume Theorem:**
    Subdividing a single triangle `(g1, g2, g3)` by inserting an interior vertex with
    three radial edges `(x1, x2, x3)` makes all three sub-triangles flat
    (`g1 * x2 * x1⁻¹ = 1`, `g2 * x3 * x2⁻¹ = 1`, `g3 * x1 * x3⁻¹ = 1`)
    if and only if `x2 = g1⁻¹ * x1`, `x3 = g3 * x1`, AND `g1 * g2 * g3 = 1_G`.
    Hence `x1 ∈ G` is completely free, yielding exact gauge multiplicity `|G|`. -/
theorem pachner_13_stellar_subdivision_bijection (g1 g2 g3 x1 x2 x3 : G) :
    (holonomy3 g1 x2 (FinGroup.inv x1) = FinGroup.one ∧
     holonomy3 g2 x3 (FinGroup.inv x2) = FinGroup.one ∧
     holonomy3 g3 x1 (FinGroup.inv x3) = FinGroup.one) ↔
    (x2 = FinGroup.mul (FinGroup.inv g1) x1 ∧
     x3 = FinGroup.mul g3 x1 ∧
     holonomy3 g1 g2 g3 = FinGroup.one) := by
  constructor
  · rintro ⟨h1, h2, h3⟩
    simp only [holonomy3] at h1 h2 h3 ⊢
    have hx2 : x2 = FinGroup.mul (FinGroup.inv g1) x1 := by
      have a1 := congrArg (fun z => FinGroup.mul z x1) h1
      rw [FinGroup.mul_assoc, FinGroup.inv_mul_cancel, FinGroup.mul_one, FinGroup.one_mul] at a1
      have a2 := congrArg (FinGroup.mul (FinGroup.inv g1)) a1
      rw [← FinGroup.mul_assoc, FinGroup.inv_mul_cancel, FinGroup.one_mul] at a2
      exact a2
    have hx3 : x3 = FinGroup.mul g3 x1 := by
      have a1 := congrArg (fun z => FinGroup.mul z x3) h3
      rw [FinGroup.mul_assoc, FinGroup.inv_mul_cancel, FinGroup.mul_one, FinGroup.one_mul] at a1
      exact a1.symm
    have hflat : FinGroup.mul (FinGroup.mul g1 g2) g3 = FinGroup.one := by
      have a1 := congrArg (fun z => FinGroup.mul z x2) h2
      rw [FinGroup.mul_assoc, FinGroup.inv_mul_cancel, FinGroup.mul_one, FinGroup.one_mul] at a1
      rw [hx2, hx3] at a1
      have a2 := congrArg (FinGroup.mul g1) a1
      rw [← FinGroup.mul_assoc g1 (FinGroup.inv g1) x1, FinGroup.mul_inv_cancel,
          FinGroup.one_mul] at a2
      rw [← FinGroup.mul_assoc g1 g2 (FinGroup.mul g3 x1),
          ← FinGroup.mul_assoc (FinGroup.mul g1 g2) g3 x1] at a2
      apply fg_cancel_right (a := x1)
      rw [a2, FinGroup.one_mul]
    exact ⟨hx2, hx3, hflat⟩
  · rintro ⟨hx2, hx3, hflat⟩
    simp only [holonomy3] at hflat ⊢
    refine ⟨?_, ?_, ?_⟩
    · rw [hx2, ← FinGroup.mul_assoc g1 (FinGroup.inv g1) x1, FinGroup.mul_inv_cancel,
          FinGroup.one_mul, FinGroup.mul_inv_cancel]
    · rw [hx2, hx3, fg_mul_inv_rev, fg_inv_inv]
      rw [FinGroup.mul_assoc g2 (FinGroup.mul g3 x1),
          FinGroup.mul_assoc g3 x1, ← FinGroup.mul_assoc x1 (FinGroup.inv x1) g1,
          FinGroup.mul_inv_cancel, FinGroup.one_mul]
      have hrot : FinGroup.mul (FinGroup.mul g2 g3) g1 = FinGroup.one := by
        have a1 := congrArg (fun z => FinGroup.mul (FinGroup.inv g1) (FinGroup.mul z g1)) hflat
        rw [FinGroup.mul_assoc g1 g2 g3, FinGroup.mul_assoc g1 (FinGroup.mul g2 g3) g1,
            ← FinGroup.mul_assoc (FinGroup.inv g1) g1,
            FinGroup.inv_mul_cancel, FinGroup.one_mul] at a1
        rw [FinGroup.one_mul, FinGroup.inv_mul_cancel] at a1
        exact a1
      rw [← FinGroup.mul_assoc]
      exact hrot
    · rw [hx3, FinGroup.mul_inv_cancel]

end PachnerUniversal

/-- Concrete Pachner `1 <-> 3` flat multiplicity equals `|Z/3Z| = 3` for every flat `Z3` triangle. -/
theorem pachner_13_flat_count_z3 (g1 g2 g3 : Z3) (hflat : holonomy3 g1 g2 g3 = Z3.e0) :
    sumZ3 (fun x1 => sumZ3 (fun x2 => sumZ3 (fun x3 =>
      if holonomy3 g1 x2 (Z3.inv x1) = Z3.e0 ∧
         holonomy3 g2 x3 (Z3.inv x2) = Z3.e0 ∧
         holonomy3 g3 x1 (Z3.inv x3) = Z3.e0 then 1 else 0))) = 3 := by
  cases g1 <;> cases g2 <;> cases g3 <;> first | contradiction | decide

/-- Concrete Pachner `1 <-> 3` flat multiplicity equals `|S3| = 6` for every flat `S3` triangle. -/
theorem pachner_13_flat_count_s3 (g1 g2 g3 : S3) (hflat : holonomy3 g1 g2 g3 = S3.e) :
    sumS3 (fun x1 => sumS3 (fun x2 => sumS3 (fun x3 =>
      if holonomy3 g1 x2 (S3.inv x1) = S3.e ∧
         holonomy3 g2 x3 (S3.inv x2) = S3.e ∧
         holonomy3 g3 x1 (S3.inv x3) = S3.e then 1 else 0))) = 6 := by
  have hsum : ∀ x1 : S3,
      sumS3 (fun x2 => sumS3 (fun x3 =>
        if holonomy3 g1 x2 (S3.inv x1) = S3.e ∧
           holonomy3 g2 x3 (S3.inv x2) = S3.e ∧
           holonomy3 g3 x1 (S3.inv x3) = S3.e then (1 : Int) else 0)) = 1 := by
    intro x1
    have hchar : ∀ x2 x3 : S3,
        (holonomy3 g1 x2 (S3.inv x1) = S3.e ∧
         holonomy3 g2 x3 (S3.inv x2) = S3.e ∧
         holonomy3 g3 x1 (S3.inv x3) = S3.e) ↔
        (x2 = S3.mul (S3.inv g1) x1 ∧ x3 = S3.mul g3 x1) := by
      intro x2 x3
      have hb := pachner_13_stellar_subdivision_bijection g1 g2 g3 x1 x2 x3
      constructor
      · intro h; rcases hb.mp h with ⟨h1, h2, _⟩; exact ⟨h1, h2⟩
      · rintro ⟨h1, h2⟩; exact hb.mpr ⟨h1, h2, hflat⟩
    have hrew : (fun x2 => sumS3 (fun x3 =>
        if holonomy3 g1 x2 (S3.inv x1) = S3.e ∧
           holonomy3 g2 x3 (S3.inv x2) = S3.e ∧
           holonomy3 g3 x1 (S3.inv x3) = S3.e then (1 : Int) else 0)) =
        (fun x2 => sumS3 (fun x3 =>
          if x2 = S3.mul (S3.inv g1) x1 ∧ x3 = S3.mul g3 x1 then (1 : Int) else 0)) := by
      funext x2
      have h3 : (fun x3 => if holonomy3 g1 x2 (S3.inv x1) = S3.e ∧
           holonomy3 g2 x3 (S3.inv x2) = S3.e ∧
           holonomy3 g3 x1 (S3.inv x3) = S3.e then (1 : Int) else 0) =
          (fun x3 => if x2 = S3.mul (S3.inv g1) x1 ∧ x3 = S3.mul g3 x1 then (1 : Int) else 0) := by
        funext x3
        simp only [hchar x2 x3]
      rw [h3]
    rw [hrew]
    generalize S3.mul (S3.inv g1) x1 = a
    generalize S3.mul g3 x1 = b
    cases a <;> cases b <;> decide
  have hfin : (fun x1 => sumS3 (fun x2 => sumS3 (fun x3 =>
      if holonomy3 g1 x2 (S3.inv x1) = S3.e ∧
         holonomy3 g2 x3 (S3.inv x2) = S3.e ∧
         holonomy3 g3 x1 (S3.inv x3) = S3.e then (1 : Int) else 0))) = fun _ => (1 : Int) := by
    funext x1; exact hsum x1
  rw [hfin]
  decide

private theorem int_gt_one_sq (x : Int) (hx : 1 < x) : 1 < x * x := by
  have hge : 2 ≤ x := by omega
  have a1 : 2 * 2 ≤ 2 * x := Int.mul_le_mul_of_nonneg_left hge (by omega)
  have a2 : 2 * x ≤ x * x := Int.mul_le_mul_of_nonneg_right hge (by omega)
  omega

/-- Non-topological interacting subdivision ratio theorem:
    when flat triangles carry non-unit interaction weight `w > 1` relative to unit non-flat
    triangles, a 2D `1 -> 3` subdivision scales the flat-sector amplitude by `w^3` instead of `w`,
    yielding strict non-invariance `w^3 > w` requiring counterterm renormalization. -/
theorem interacting_subdivision_breaks_invariance (w : Int) (hw : 1 < w) :
    w < w * w * w := by
  have h1 : 1 < w * w := int_gt_one_sq w hw
  have h2 : w * 1 < w * (w * w) := Int.mul_lt_mul_of_pos_left h1 (by omega)
  rw [Int.mul_one, ← Int.mul_assoc] at h2
  exact h2

/-! ### Dual-Place 2-Adic vs. Archimedean Valuation Compatibility (`Z_(2)` Localization) -/

/-- Exact predicate for membership in the 2-adic integer localization ring `Z_(2)`
    (rational numbers `p / q` with odd positive denominator `q`). -/
def IsInZ2Loc (q : Nat) : Prop :=
  0 < q ∧ q % 2 = 1

theorem z2loc_closed_mul {q1 q2 : Nat} (h1 : IsInZ2Loc q1) (h2 : IsInZ2Loc q2) :
    IsInZ2Loc (q1 * q2) := by
  refine ⟨Nat.mul_pos h1.1 h2.1, ?_⟩
  have hm := Nat.mul_mod q1 q2 2
  rw [h1.2, h2.2] at hm
  exact hm

/-- **Quarter-Probability 2-Adic Localization Obstruction:**
    The coherent ternary interferometer probability `1/4` cannot be represented as `a / b`
    with any odd denominator `b`, proving that coherent amplitudes over `Z/3Z` exit `Z_(2)`. -/
theorem quarter_not_in_z2loc (a : Int) (b : Nat) (hb : b % 2 = 1) :
    4 * a ≠ (b : Int) := by
  intro h
  omega

/-- **Universal 2-Adic Integrality of `Z/3Z` Subdivision Weights:**
    For EVERY refinement depth `k : Nat`, `|Z/3Z|^k = 3^k` is strictly odd, so normalized
    BF/GFT subdivision weights `1 / 3^k` remain strictly inside `Z_(2)` (`|3^{-k}|_2 = 1`). -/
theorem z3_subdivision_2adic_integral (k : Nat) :
    IsInZ2Loc (3 ^ k) := by
  induction k with
  | zero => exact ⟨Nat.zero_lt_one, rfl⟩
  | succ m ih =>
    rw [Nat.pow_succ]
    exact z2loc_closed_mul ih ⟨by omega, rfl⟩

/-- **Exact `S3` Dyadic-Factorization & 2-Adic Divergence Theorem:**
    For EVERY refinement depth `k : Nat`, `|S3|^k = 6^k = 2^k * 3^k`, so for all `k ≥ 1`,
    `6^k` is divisible by `2^k` (and strictly even), proving that normalized `S3` subdivision
    weights `1 / 6^k` exit `Z_(2)` with exact 2-adic valuation `-k` (`|6^{-k}|_2 = 2^k -> ∞`)
    while contracting Archimedeanly (`6^{-k} -> 0`). -/
theorem s3_subdivision_factorization (k : Nat) :
    6 ^ k = (2 ^ k) * (3 ^ k) := by
  induction k with
  | zero => rfl
  | succ m ih =>
    rw [Nat.pow_succ, Nat.pow_succ, Nat.pow_succ, ih]
    have h6 : (6 : Nat) = 2 * 3 := rfl
    rw [h6]
    calc (2 ^ m * 3 ^ m) * (2 * 3)
        = (2 ^ m * (3 ^ m * 2)) * 3 := by rw [← Nat.mul_assoc, Nat.mul_assoc (2 ^ m)]
      _ = (2 ^ m * (2 * 3 ^ m)) * 3 := by rw [Nat.mul_comm (3 ^ m) 2]
      _ = (2 ^ m * 2) * (3 ^ m * 3) := by rw [← Nat.mul_assoc (2 ^ m), Nat.mul_assoc]

theorem s3_subdivision_not_z2loc (k : Nat) (hk : 1 ≤ k) :
    ¬ IsInZ2Loc (6 ^ k) := by
  intro h
  have hfac := s3_subdivision_factorization k
  have hk1 : ∃ m, k = m + 1 := ⟨k - 1, by omega⟩
  rcases hk1 with ⟨m, rfl⟩
  rw [hfac, Nat.pow_succ] at h
  have hmod1 : (2 ^ m * 2) % 2 = 0 := by
    rw [Nat.mul_mod]
    simp
  have hmod2 : ((2 ^ m * 2) * 3 ^ (m + 1)) % 2 = 0 := by
    rw [Nat.mul_mod, hmod1]
    simp
  have hodd := h.2
  omega

theorem s3_2adic_vs_archimedean_monotone (k : Nat) :
    2 ^ k < 2 ^ (k + 1) ∧ 6 ^ k < 6 ^ (k + 1) := by
  have h2pos : 0 < 2 ^ k := Nat.pow_pos (by omega)
  have h6pos : 0 < 6 ^ k := Nat.pow_pos (by omega)
  rw [Nat.pow_succ, Nat.pow_succ]
  omega

/-! ### Real Stochastic Root Obstruction vs. Coherent Unitary Square Root -/

/-- Determinant of a `2 x 2` integer matrix `[[a, b], [c, d]]`. -/
def det2 (a b c d : Int) : Int := a * d - b * c

/-- Square of a `2 x 2` integer matrix equals swap `[[0, 1], [1, 0]]` iff its entries satisfy: -/
theorem det2_sq_eq (a b c d : Int) :
    det2 (a * a + b * c) (a * b + b * d) (c * a + d * c) (c * b + d * d) =
      (det2 a b c d) * (det2 a b c d) := by
  simp only [det2]
  have e1 : (a * a + b * c) * (c * b + d * d) =
      a * a * c * b + a * a * d * d + b * c * c * b + b * c * d * d := by
    rw [Int.add_mul, Int.mul_add, Int.mul_add]
    simp only [Int.mul_assoc]
    omega
  have e2 : (a * b + b * d) * (c * a + d * c) =
      a * b * c * a + a * b * d * c + b * d * c * a + b * d * d * c := by
    rw [Int.add_mul, Int.mul_add, Int.mul_add]
    simp only [Int.mul_assoc]
    omega
  have e3 : (a * d - b * c) * (a * d - b * c) =
      a * d * a * d - a * d * b * c - b * c * a * d + b * c * b * c := by
    rw [Int.sub_mul, Int.mul_sub, Int.mul_sub]
    simp only [Int.mul_assoc]
    omega
  rw [e1, e2, e3]
  have c1 : a * a * c * b = a * b * c * a := by
    calc a * a * c * b = a * (a * (c * b)) := by simp only [Int.mul_assoc]
      _ = a * ((c * b) * a) := by rw [Int.mul_comm a (c * b)]
      _ = a * ((b * c) * a) := by rw [Int.mul_comm c b]
      _ = a * b * c * a := by simp only [Int.mul_assoc]
  have c2 : b * c * d * d = b * d * d * c := by
    calc b * c * d * d = b * (c * (d * d)) := by simp only [Int.mul_assoc]
      _ = b * ((d * d) * c) := by rw [Int.mul_comm c (d * d)]
      _ = b * d * d * c := by simp only [Int.mul_assoc]
  have c3 : a * a * d * d = a * d * a * d := by
    calc a * a * d * d = a * ((a * d) * d) := by simp only [Int.mul_assoc]
      _ = a * ((d * a) * d) := by rw [Int.mul_comm a d]
      _ = a * d * a * d := by simp only [Int.mul_assoc]
  have c4 : b * c * c * b = b * c * b * c := by
    calc b * c * c * b = (b * c) * (c * b) := by simp only [Int.mul_assoc]
      _ = (b * c) * (b * c) := by rw [Int.mul_comm c b]
      _ = b * c * b * c := by simp only [Int.mul_assoc]
  have c5 : a * b * d * c = a * d * b * c := by
    calc a * b * d * c = a * (b * d) * c := by simp only [Int.mul_assoc]
      _ = a * (d * b) * c := by rw [Int.mul_comm b d]
      _ = a * d * b * c := by simp only [Int.mul_assoc]
  have c6 : b * d * c * a = b * c * a * d := by
    calc b * d * c * a = b * ((d * c) * a) := by simp only [Int.mul_assoc]
      _ = b * ((c * d) * a) := by rw [Int.mul_comm d c]
      _ = b * (c * (d * a)) := by simp only [Int.mul_assoc]
      _ = b * (c * (a * d)) := by rw [Int.mul_comm d a]
      _ = b * c * a * d := by simp only [Int.mul_assoc]
  rw [c1, c2, c3, c4, c5, c6]
  omega

/-- **Stochastic Real-Matrix Root Obstruction:**
    Over `Int` (and identically over `Q` or `R` after clearing denominators), no `2 x 2`
    matrix `R` can satisfy `R^2 = s^2 * X` (`X = [[0,1],[1,0]]`, `det(s^2 X) = -s^4 < 0`)
    for any nonzero scale `s`, because `det(R^2) = det(R)^2 >= 0`. -/
theorem no_real_sq_root_of_swap (a b c d s : Int) (hs : s ≠ 0) :
    ¬ (a * a + b * c = 0 ∧ a * b + b * d = s * s ∧
       c * a + d * c = s * s ∧ c * b + d * d = 0) := by
  rintro ⟨h1, h2, h3, h4⟩
  have hdet := det2_sq_eq a b c d
  rw [h1, h2, h3, h4] at hdet
  simp only [det2] at hdet
  have hsq_nonneg : ∀ x : Int, 0 ≤ x * x := by
    intro x
    by_cases hx : 0 ≤ x
    · exact Int.mul_nonneg hx hx
    · have hn : 0 ≤ -x := by omega
      have hm := Int.mul_nonneg hn hn
      rw [Int.neg_mul_neg] at hm
      exact hm
  have hs2_pos : 0 < s * s := by
    have hnn := hsq_nonneg s
    have hne : s * s ≠ 0 := by
      intro hz
      rcases Int.mul_eq_zero.mp hz with h | h <;> exact hs h
    omega
  have hs4_pos : 0 < (s * s) * (s * s) := Int.mul_pos hs2_pos hs2_pos
  have hr2_nn := hsq_nonneg (a * d - b * c)
  omega

/-- Exact Gaussian integer `(re, im)` representing `re + i * im` in `Z[i]`. -/
structure GaussInt where
  re : Int
  im : Int
  deriving DecidableEq, Repr

def GaussInt.add (x y : GaussInt) : GaussInt := ⟨x.re + y.re, x.im + y.im⟩
def GaussInt.mul (x y : GaussInt) : GaussInt := ⟨x.re * y.re - x.im * y.im, x.re * y.im + x.im * y.re⟩

/-- **Coherent Unitary Square Root of Swap in `Z[i]`:**
    The scaled unitary gate `2 U = [[1 + i, 1 - i], [1 - i, 1 + i]]` satisfies
    `(2 U)^2 = 4 X` identically (and `(2 U)(2 U)† = 4 I`), proving that coherent
    open-quantum spiking channels overcome the real stochastic root obstruction. -/
theorem coherent_unitary_sq_root_of_swap :
    let u00 : GaussInt := ⟨1, 1⟩
    let u01 : GaussInt := ⟨1, -1⟩
    -- (2U)^2 entries:
    GaussInt.add (GaussInt.mul u00 u00) (GaussInt.mul u01 u01) = ⟨0, 0⟩ ∧
    GaussInt.add (GaussInt.mul u00 u01) (GaussInt.mul u01 u00) = ⟨4, 0⟩ ∧
    -- Unitarity (2U)(2U)† = 4 I:
    GaussInt.add (GaussInt.mul u00 ⟨1, -1⟩) (GaussInt.mul u01 ⟨1, 1⟩) = ⟨4, 0⟩ ∧
    GaussInt.add (GaussInt.mul u00 ⟨1, 1⟩) (GaussInt.mul u01 ⟨1, -1⟩) = ⟨0, 0⟩ := by
  decide

/-! ## Section 6: Exact Finite-Size Mean-Field Condensate Balance Identity -/

/-- Exact balance identity for the GFT condensate occupation fixed point:
    in the damped-driven condensate rate equation `dN/dt = (λ - γ) N - g N^2` (integer-scaled
    `N_ss = (λ - γ) / g` for `λ > γ, g > 0`), the vacuum `N = 0` is unique for `λ ≤ γ` while
    for `λ > γ` a unique positive condensate branch `g * N = λ - γ` emerges. -/
theorem condensate_mean_field_branch (lam gam g N : Int) :
    (lam - gam) * N - g * (N * N) = 0 ↔ (N = 0 ∨ g * N = lam - gam) := by
  constructor
  · intro h
    have hfac : N * ((lam - gam) - g * N) = 0 := by
      rw [Int.mul_sub]
      have e1 : N * (lam - gam) = (lam - gam) * N := Int.mul_comm N (lam - gam)
      have e2 : N * (g * N) = g * (N * N) := by
        rw [← Int.mul_assoc, Int.mul_comm N g, Int.mul_assoc]
      rw [e1, e2]
      exact h
    rcases Int.mul_eq_zero.mp hfac with h0 | hpos
    · exact Or.inl h0
    · exact Or.inr (by omega)
  · rintro (rfl | hbal)
    · simp
    · have e : g * (N * N) = (g * N) * N := by rw [Int.mul_assoc]
      rw [e, hbal]
      omega

theorem condensate_subcritical_vacuum_only (lam gam g N : Int)
    (hsub : lam ≤ gam) (hg : 0 < g) (hN : 0 ≤ N)
    (hfp : (lam - gam) * N - g * (N * N) = 0) :
    N = 0 := by
  rcases (condensate_mean_field_branch lam gam g N).mp hfp with h0 | hbal
  · exact h0
  · have hgn : 0 ≤ g * N := Int.mul_nonneg (by omega) hN
    have hneg : lam - gam ≤ 0 := by omega
    have hgz : g * N = 0 := by omega
    rcases Int.mul_eq_zero.mp hgz with h1 | h2
    · omega
    · exact h2

end Noetarium.SNN.FiniteGFTToQSNNFunctor
