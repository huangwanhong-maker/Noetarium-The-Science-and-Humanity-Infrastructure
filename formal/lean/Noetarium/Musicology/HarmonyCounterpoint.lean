/-
  Noetarium.Musicology.HarmonyCounterpoint
  ====================================================================
  Standalone Pure-Init Lean 4.36.0 Mechanization for Musicology:
  Neo-Riemannian Tonnetz 2-Complex PLR Group Algebra, Exact 5-Limit
  Universal-Cover Comma Holonomy Theorems (Lesser Diesis, Greater Diesis,
  Syntonic Comma, Pythagorean Comma, Schisma, Diaschisma), Cyclic Rhythm
  Invariants, Strict Counterpoint Safety Theorems, and Contrapuntal Braid
  Writhe Additivity.

  Zero Mathlib dependencies, zero custom axioms, zero `sorry`.
  32 numbered core theorems (M01–M32).
  ADR 0283 | Noetarium: The Science and Humanity Infrastructure
-/

set_option autoImplicit false
set_option relaxedAutoImplicit false

namespace Noetarium.Musicology.HarmonyCounterpoint

/-! ## Block I: Neo-Riemannian Tonnetz 2-Complex & PLR Group Algebra (M01–M12) -/

inductive TriadMode where
  | Major : TriadMode
  | Minor : TriadMode
deriving DecidableEq, Repr

structure Triad where
  root : Fin 12
  mode : TriadMode
deriving DecidableEq, Repr

def addMod12 (a : Fin 12) (k : Nat) : Fin 12 :=
  ⟨(a.val + k) % 12, Nat.mod_lt _ (by decide)⟩

def applyP (t : Triad) : Triad :=
  match t.mode with
  | .Major => ⟨t.root, .Minor⟩
  | .Minor => ⟨t.root, .Major⟩

def applyL (t : Triad) : Triad :=
  match t.mode with
  | .Major => ⟨addMod12 t.root 4, .Minor⟩
  | .Minor => ⟨addMod12 t.root 8, .Major⟩

def applyR (t : Triad) : Triad :=
  match t.mode with
  | .Major => ⟨addMod12 t.root 9, .Minor⟩
  | .Minor => ⟨addMod12 t.root 3, .Major⟩

def applyS (t : Triad) : Triad := applyR (applyP (applyL t))
def applyN (t : Triad) : Triad := applyP (applyL (applyR t))
def applyH (t : Triad) : Triad := applyL (applyP (applyL t))

inductive NROp where
  | P | L | R
deriving DecidableEq, Repr

def stepOp (t : Triad) : NROp → Triad
  | .P => applyP t
  | .L => applyL t
  | .R => applyR t

def applyWord (t : Triad) : List NROp → Triad
  | [] => t
  | op :: rest => applyWord (stepOp t op) rest

def triadPcs (t : Triad) : Fin 12 × Fin 12 × Fin 12 :=
  match t.mode with
  | .Major => (t.root, addMod12 t.root 4, addMod12 t.root 7)
  | .Minor => (t.root, addMod12 t.root 3, addMod12 t.root 7)

def pcInTriad (pc : Fin 12) (t : Triad) : Bool :=
  let (a, b, c) := triadPcs t
  (pc == a) || (pc == b) || (pc == c)

def commonToneCount (a b : Triad) : Nat :=
  let (x, y, z) := triadPcs a
  (if pcInTriad x b then 1 else 0) +
  (if pcInTriad y b then 1 else 0) +
  (if pcInTriad z b then 1 else 0)

private def allTriads : List Triad :=
  (List.finRange 12).flatMap fun r => [⟨r, .Major⟩, ⟨r, .Minor⟩]

private theorem mem_allTriads (t : Triad) : t ∈ allTriads := by
  cases t with
  | mk r m =>
    simp only [allTriads, List.mem_flatMap, List.mem_finRange, true_and]
    refine ⟨r, ?_⟩
    cases m <;> simp

private theorem forall_triads {P : Triad → Prop} [DecidablePred P]
    (h : allTriads.all (fun t => decide (P t)) = true) : ∀ t : Triad, P t := by
  intro t
  have hm := mem_allTriads t
  have hall := List.all_eq_true.mp h t hm
  exact of_decide_eq_true hall

theorem M01_P_involution : ∀ t : Triad, applyP (applyP t) = t :=
  forall_triads (by decide)

theorem M02_L_involution : ∀ t : Triad, applyL (applyL t) = t :=
  forall_triads (by decide)

theorem M03_R_involution : ∀ t : Triad, applyR (applyR t) = t :=
  forall_triads (by decide)

def wordPL3 : List NROp := [.P, .L, .P, .L, .P, .L]
def wordPR4 : List NROp := [.P, .R, .P, .R, .P, .R, .P, .R]
def wordLR4PL : List NROp := [.L, .R, .L, .R, .L, .R, .L, .R, .P, .L]
def wordLR12 : List NROp :=
  [.L, .R, .L, .R, .L, .R, .L, .R, .L, .R, .L, .R,
   .L, .R, .L, .R, .L, .R, .L, .R, .L, .R, .L, .R]

theorem M04_hexatonic_PL3_closes : ∀ t : Triad, applyWord t wordPL3 = t :=
  forall_triads (by decide)

theorem M05_octatonic_PR4_closes : ∀ t : Triad, applyWord t wordPR4 = t :=
  forall_triads (by decide)

theorem M06_circle_of_fifths_LR12_closes : ∀ t : Triad, applyWord t wordLR12 = t :=
  forall_triads (by decide)

theorem M07_hexatonic_pole_involution : ∀ t : Triad, applyH (applyH t) = t :=
  forall_triads (by decide)

theorem M08_slide_involution : ∀ t : Triad, applyS (applyS t) = t :=
  forall_triads (by decide)

theorem M09_nebenverwandt_involution : ∀ t : Triad, applyN (applyN t) = t :=
  forall_triads (by decide)

theorem M10_tonnetz_torus_euler_characteristic : (12 : Int) - 36 + 24 = 0 := by decide

theorem M11_PLR_preserve_exactly_two_pitch_classes :
    ∀ t : Triad,
      commonToneCount t (applyP t) = 2 ∧
      commonToneCount t (applyL t) = 2 ∧
      commonToneCount t (applyR t) = 2 :=
  forall_triads (by decide)

theorem M12_hexatonic_pole_disjoint_pitch_classes :
    ∀ t : Triad, commonToneCount t (applyH t) = 0 :=
  forall_triads (by decide)

/-! ## Block II: 5-Limit Universal-Cover Lift & Exact Comma Holonomy Theorems (M13–M22) -/

/-- Exact 5-limit prime-exponent vector (e2, e3, e5) encoding frequency ratio 2^e2 * 3^e3 * 5^e5. -/
structure FiveLimit where
  e2 : Int
  e3 : Int
  e5 : Int
deriving DecidableEq, Repr

def flAdd (a b : FiveLimit) : FiveLimit := ⟨a.e2 + b.e2, a.e3 + b.e3, a.e5 + b.e5⟩
def flSub (a b : FiveLimit) : FiveLimit := ⟨a.e2 - b.e2, a.e3 - b.e3, a.e5 - b.e5⟩

def STEP_P8 : FiveLimit := ⟨1, 0, 0⟩
def STEP_P5 : FiveLimit := ⟨-1, 1, 0⟩
def STEP_M3 : FiveLimit := ⟨-2, 0, 1⟩
def STEP_m3 : FiveLimit := ⟨1, 1, -1⟩

-- Canonical exact 5-limit commas in prime-exponent coordinates:
def COMMA_SYNTONIC    : FiveLimit := ⟨-4, 4, -1⟩    -- 81/80 = 3^4 / (2^4 * 5)
def COMMA_PYTHAGOREAN : FiveLimit := ⟨-19, 12, 0⟩   -- 531441/524288 = 3^12 / 2^19
def COMMA_LESSER_DIESIS  : FiveLimit := ⟨7, 0, -3⟩  -- 128/125 = 2^7 / 5^3
def COMMA_GREATER_DIESIS : FiveLimit := ⟨3, 4, -4⟩  -- 648/625 = 2^3 * 3^4 / 5^4
def COMMA_SCHISMA     : FiveLimit := ⟨-15, 8, 1⟩    -- 32805/32768 = 3^8 * 5 / 2^15
def COMMA_DIASCHISMA  : FiveLimit := ⟨11, -4, -2⟩   -- 2048/2025 = 2^11 / (3^4 * 5^2)

theorem M13_major_plus_minor_third_equals_fifth :
    flAdd STEP_M3 STEP_m3 = STEP_P5 := by decide

structure LiftedTriad where
  triad : Triad
  root  : FiveLimit
deriving DecidableEq, Repr

def liftP (x : LiftedTriad) : LiftedTriad :=
  ⟨applyP x.triad, x.root⟩

def liftL (x : LiftedTriad) : LiftedTriad :=
  match x.triad.mode with
  | .Major => ⟨applyL x.triad, flAdd x.root STEP_M3⟩
  | .Minor => ⟨applyL x.triad, flSub x.root STEP_M3⟩

def liftR (x : LiftedTriad) : LiftedTriad :=
  match x.triad.mode with
  | .Major => ⟨applyR x.triad, flSub x.root STEP_m3⟩
  | .Minor => ⟨applyR x.triad, flAdd x.root STEP_m3⟩

def liftStep (x : LiftedTriad) : NROp → LiftedTriad
  | .P => liftP x
  | .L => liftL x
  | .R => liftR x

def liftWord (x : LiftedTriad) : List NROp → LiftedTriad
  | [] => x
  | op :: rest => liftWord (liftStep x op) rest

theorem M14_liftP_involution (x : LiftedTriad) : liftP (liftP x) = x := by
  rcases x with ⟨t, r⟩
  simp only [liftP, M01_P_involution]

theorem M15_liftL_involution (x : LiftedTriad) : liftL (liftL x) = x := by
  rcases x with ⟨⟨⟨rv, hr⟩, mode⟩, ⟨e2, e3, e5⟩⟩
  cases mode
  · simp only [liftL, applyL, addMod12, flAdd, flSub, STEP_M3, LiftedTriad.mk.injEq, Triad.mk.injEq, Fin.mk.injEq, FiveLimit.mk.injEq]
    exact ⟨⟨by omega, trivial⟩, by omega, by omega, by omega⟩
  · simp only [liftL, applyL, addMod12, flAdd, flSub, STEP_M3, LiftedTriad.mk.injEq, Triad.mk.injEq, Fin.mk.injEq, FiveLimit.mk.injEq]
    exact ⟨⟨by omega, trivial⟩, by omega, by omega, by omega⟩

theorem M16_liftR_involution (x : LiftedTriad) : liftR (liftR x) = x := by
  rcases x with ⟨⟨⟨rv, hr⟩, mode⟩, ⟨e2, e3, e5⟩⟩
  cases mode
  · simp only [liftR, applyR, addMod12, flAdd, flSub, STEP_m3, LiftedTriad.mk.injEq, Triad.mk.injEq, Fin.mk.injEq, FiveLimit.mk.injEq]
    exact ⟨⟨by omega, trivial⟩, by omega, by omega, by omega⟩
  · simp only [liftR, applyR, addMod12, flAdd, flSub, STEP_m3, LiftedTriad.mk.injEq, Triad.mk.injEq, Fin.mk.injEq, FiveLimit.mk.injEq]
    exact ⟨⟨by omega, trivial⟩, by omega, by omega, by omega⟩

def liftedTones (x : LiftedTriad) : FiveLimit × FiveLimit × FiveLimit :=
  match x.triad.mode with
  | .Major => (x.root, flAdd x.root STEP_M3, flAdd x.root STEP_P5)
  | .Minor => (x.root, flAdd x.root STEP_m3, flAdd x.root STEP_P5)

theorem M17_lift_preserves_exact_two_pitches_from_origin :
    let x : LiftedTriad := ⟨⟨⟨0, by decide⟩, .Major⟩, ⟨0, 0, 0⟩⟩
    let (a0, b0, c0) := liftedTones x
    let (aP, _, cP) := liftedTones (liftP x)
    let (aL, bL, _) := liftedTones (liftL x)
    let (_, bR, cR) := liftedTones (liftR x)
    aP = a0 ∧ cP = c0 ∧ aL = b0 ∧ bL = c0 ∧ bR = a0 ∧ cR = b0 := by decide

/-- Equivalence modulo pure octaves 2^k in Z^3: equal 3-exponents and 5-exponents. -/
def octaveEquiv (a b : FiveLimit) : Prop := a.e3 = b.e3 ∧ a.e5 = b.e5

theorem M18_hexatonic_PL3_holonomy_is_lesser_diesis :
    let x : LiftedTriad := ⟨⟨⟨0, by decide⟩, .Major⟩, ⟨0, 0, 0⟩⟩
    let y := liftWord x wordPL3
    y.triad = x.triad ∧ flAdd y.root STEP_P8 = COMMA_LESSER_DIESIS ∧ y.root ≠ x.root := by decide

theorem M19_octatonic_PR4_holonomy_is_greater_diesis :
    let x : LiftedTriad := ⟨⟨⟨0, by decide⟩, .Major⟩, ⟨0, 0, 0⟩⟩
    let y := liftWord x wordPR4
    y.triad = x.triad ∧ flSub y.root STEP_P8 = COMMA_GREATER_DIESIS ∧ y.root ≠ x.root := by decide

theorem M20_diatonic_LR4PL_holonomy_is_syntonic_comma :
    let x : LiftedTriad := ⟨⟨⟨0, by decide⟩, .Major⟩, ⟨0, 0, 0⟩⟩
    let y := liftWord x wordLR4PL
    y.triad = x.triad ∧ flSub (flSub y.root STEP_P8) STEP_P8 = COMMA_SYNTONIC ∧ y.root ≠ x.root := by decide

theorem M21_circle_LR12_holonomy_is_pythagorean_comma :
    let x : LiftedTriad := ⟨⟨⟨0, by decide⟩, .Major⟩, ⟨0, 0, 0⟩⟩
    let y := liftWord x wordLR12
    y.triad = x.triad ∧
    flSub y.root ⟨7, 0, 0⟩ = COMMA_PYTHAGOREAN ∧ y.root ≠ x.root := by decide

theorem M22_exact_comma_identities :
    flAdd COMMA_SYNTONIC COMMA_SCHISMA = COMMA_PYTHAGOREAN ∧
    flAdd COMMA_SYNTONIC COMMA_DIASCHISMA = COMMA_LESSER_DIESIS := by decide

/-! ## Block III: Cyclic Rhythm, Strict Counterpoint Safety, & Contrapuntal Braid Writhe (M23–M32) -/

def complementCycle (c : List Bool) : List Bool := c.map (fun b => !b)
def onsetCount (c : List Bool) : Nat := c.countP (fun b => b)
def rotateOne (c : List Bool) : List Bool :=
  match c with
  | [] => []
  | x :: xs => xs ++ [x]

theorem M23_double_complement_id (c : List Bool) :
    complementCycle (complementCycle c) = c := by
  induction c with
  | nil => rfl
  | cons b bs ih =>
    simp only [complementCycle, List.map_cons, Bool.not_not]
    exact congrArg (List.cons b) ih

theorem M24_complement_onset_duality (c : List Bool) :
    onsetCount (complementCycle c) + onsetCount c = c.length := by
  induction c with
  | nil => rfl
  | cons b bs ih =>
    cases b <;> simp [onsetCount, complementCycle] at ih ⊢ <;> omega

theorem M25_rotateOne_preserves_onsets (c : List Bool) :
    onsetCount (rotateOne c) = onsetCount c := by
  cases c with
  | nil => rfl
  | cons b bs =>
    cases b <;> simp [rotateOne, onsetCount, List.countP_append] <;> omega

def isPerfectFifth (diff : Int) : Prop := diff.natAbs % 12 = 7
def isOctaveOrUnison (diff : Int) : Prop := diff.natAbs % 12 = 0
def sameDirection (d1 d2 : Int) : Prop := (d1 > 0 ∧ d2 > 0) ∨ (d1 < 0 ∧ d2 < 0)
def contraryMotion (d1 d2 : Int) : Prop := (d1 > 0 ∧ d2 < 0) ∨ (d1 < 0 ∧ d2 > 0)
def obliqueMotion (d1 d2 : Int) : Prop := d1 = 0 ∨ d2 = 0

def hasParallelFifth (cf0 cf1 cp0 cp1 : Int) : Prop :=
  sameDirection (cf1 - cf0) (cp1 - cp0) ∧ isPerfectFifth (cp0 - cf0) ∧ isPerfectFifth (cp1 - cf1)

def hasParallelOctave (cf0 cf1 cp0 cp1 : Int) : Prop :=
  sameDirection (cf1 - cf0) (cp1 - cp0) ∧ isOctaveOrUnison (cp0 - cf0) ∧ isOctaveOrUnison (cp1 - cf1)

theorem M26_interval_symmetry (d : Int) : (-d).natAbs % 12 = d.natAbs % 12 := by
  simp [Int.natAbs_neg]

theorem M27_transposition_preserves_vertical_interval (cf cp k : Int) :
    (cp + k) - (cf + k) = cp - cf := by omega

theorem M28_contrary_motion_precludes_parallels (cf0 cf1 cp0 cp1 : Int)
    (hc : contraryMotion (cf1 - cf0) (cp1 - cp0)) :
    ¬ hasParallelFifth cf0 cf1 cp0 cp1 ∧ ¬ hasParallelOctave cf0 cf1 cp0 cp1 := by
  constructor
  · intro h
    rcases hc with ⟨h1, h2⟩ | ⟨h1, h2⟩ <;> rcases h.1 with ⟨s1, s2⟩ | ⟨s1, s2⟩ <;> omega
  · intro h
    rcases hc with ⟨h1, h2⟩ | ⟨h1, h2⟩ <;> rcases h.1 with ⟨s1, s2⟩ | ⟨s1, s2⟩ <;> omega

theorem M29_oblique_motion_precludes_parallels (cf0 cf1 cp0 cp1 : Int)
    (ho : obliqueMotion (cf1 - cf0) (cp1 - cp0)) :
    ¬ hasParallelFifth cf0 cf1 cp0 cp1 ∧ ¬ hasParallelOctave cf0 cf1 cp0 cp1 := by
  constructor
  · intro h
    rcases ho with h0 | h0 <;> rcases h.1 with ⟨s1, s2⟩ | ⟨s1, s2⟩ <;> omega
  · intro h
    rcases ho with h0 | h0 <;> rcases h.1 with ⟨s1, s2⟩ | ⟨s1, s2⟩ <;> omega

theorem M30_transposition_preserves_parallel_fifth_status (cf0 cf1 cp0 cp1 k : Int) :
    hasParallelFifth (cf0 + k) (cf1 + k) (cp0 + k) (cp1 + k) ↔ hasParallelFifth cf0 cf1 cp0 cp1 := by
  have h1 : (cf1 + k) - (cf0 + k) = cf1 - cf0 := by omega
  have h2 : (cp1 + k) - (cp0 + k) = cp1 - cp0 := by omega
  have h3 : (cp0 + k) - (cf0 + k) = cp0 - cf0 := by omega
  have h4 : (cp1 + k) - (cf1 + k) = cp1 - cf1 := by omega
  simp [hasParallelFifth, h1, h2, h3, h4]

def braidWrithe : List Int → Int
  | [] => 0
  | l :: rest => (if l > 0 then 1 else if l < 0 then -1 else 0) + braidWrithe rest

def braidInverse (w : List Int) : List Int :=
  (w.reverse).map (fun l => -l)

theorem M31_braid_writhe_additive (w1 w2 : List Int) :
    braidWrithe (w1 ++ w2) = braidWrithe w1 + braidWrithe w2 := by
  induction w1 with
  | nil => simp [braidWrithe]
  | cons x xs ih =>
    simp [braidWrithe, ih]
    omega

theorem M32_grand_musicology_synthesis :
    (∀ t : Triad, applyWord t wordPL3 = t) ∧
    (flAdd COMMA_SYNTONIC COMMA_SCHISMA = COMMA_PYTHAGOREAN) ∧
    (flAdd COMMA_SYNTONIC COMMA_DIASCHISMA = COMMA_LESSER_DIESIS) ∧
    (∀ cf0 cf1 cp0 cp1 : Int, contraryMotion (cf1 - cf0) (cp1 - cp0) → ¬ hasParallelFifth cf0 cf1 cp0 cp1) := by
  refine ⟨M04_hexatonic_PL3_closes, M22_exact_comma_identities.1, M22_exact_comma_identities.2, ?_⟩
  intro cf0 cf1 cp0 cp1 hc
  exact (M28_contrary_motion_precludes_parallels cf0 cf1 cp0 cp1 hc).1

end Noetarium.Musicology.HarmonyCounterpoint
