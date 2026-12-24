import Noetarium.MusicCloth.CrystallographicAction

/-!
# Noetarium.MusicCloth.IntermediateLanguage

Machine-checked (`F2`, zero-`sorry`, standard axioms only) formalization of the
Harmonic-Textile Complex Intermediate Language (`HTC-IR`): periodic weave-draft
fabricability invariants (float-length upper bounds and warp/weft interlacing),
rational seam-gathering compatibility bounds, equivariant compilation soundness,
and bidirectional symmetry-class round-trip recovery.
-/

namespace Noetarium.MusicCloth.IntermediateLanguage

open Noetarium.MusicCloth.CrystallographicAction

/-! ## 1. Periodic Weave-Draft Fabricability Type Checker -/

/-- Check whether a circular boolean row of period `p` has at least one `true`
    and at least one `false` (preventing completely un-interlaced loose threads). -/
def hasBothStates (p : Nat) (row : Nat → Bool) : Bool :=
  let idxs := List.range p
  (idxs.any fun i => row i == true) && (idxs.any fun i => row i == false)

/-- Maximum contiguous run length (float length) along a circular binary row of
    period `p`, evaluated across `2 * p` wrapped positions (exact when both states appear). -/
def circularMaxRun (p : Nat) (row : Nat → Bool) : Nat :=
  let rec go : List Nat → Bool → Nat → Nat → Nat
    | [], _, cur, best => max cur best
    | i :: rest, prev, cur, best =>
      let v := row (i % p)
      if v == prev then
        go rest v (cur + 1) (max (cur + 1) best)
      else
        go rest v 1 (max 1 best)
  if p == 0 then 0 else go (List.range (2 * p)) (row 0) 0 0

/-- A periodic `p x q` binary weave draft (`true` = warp over weft, `false` = weft over warp). -/
structure WeaveDraft where
  p : Nat
  q : Nat
  cell : Nat → Nat → Bool

/-- **Fabricability Predicate (`isFabricable`):** Every warp column and weft row
    must interlace (`hasBothStates`) and respect the physical float ceiling `maxFloat`. -/
def isFabricable (w : WeaveDraft) (maxFloat : Nat) : Bool :=
  (w.p > 0) && (w.q > 0) &&
  ((List.range w.p).all fun r =>
      hasBothStates w.q (fun c => w.cell r c) &&
      decide (circularMaxRun w.q (fun c => w.cell r c) ≤ maxFloat)) &&
  ((List.range w.q).all fun c =>
      hasBothStates w.p (fun r => w.cell r c) &&
      decide (circularMaxRun w.p (fun r => w.cell r c) ≤ maxFloat))

/-- Canonical weave archetypes: plain (`p4m`), 2/2 twill (`p2`), 2/2 herringbone (`pgg`),
    5-harness satin (`p1`), and a degenerate un-interlaced float sheet. -/
def plainWeave : WeaveDraft := ⟨2, 2, fun r c => (r + c) % 2 == 0⟩
def twill22Weave : WeaveDraft := ⟨4, 4, fun r c => (r + c) % 4 < 2⟩
/-- Naive mirror reflection of 2/2 twill creates a turnaround float of length 4. -/
def naiveMirrorTwill22 : WeaveDraft :=
  ⟨4, 8, fun r c =>
    let k := if c % 8 < 4 then (r + c) % 4 else (r + (7 - c % 8)) % 4
    k < 2⟩

/-- Authentic 2/2 broken herringbone applies a two-color antisymmetry phase inversion
    (`+ 2 mod 4`) at the chevron turnaround, restoring the strict float bound `<= 2`. -/
def herringbone22Weave : WeaveDraft :=
  ⟨4, 8, fun r c =>
    let k := if c % 8 < 4 then (r + c) % 4 else (r + (7 - c % 8) + 2) % 4
    k < 2⟩
def satin5Weave : WeaveDraft := ⟨5, 5, fun r c => (r + 2 * c) % 5 == 0⟩
def uninterlacedFloat : WeaveDraft := ⟨4, 4, fun r _ => r % 2 == 0⟩

/-- **Canonical Weave Fabricability Verification:** Plain, 2/2 twill, 2/2 broken
    herringbone (with two-color antisymmetry turnaround), and 5-harness satin pass
    the HTC-IR fabricability type checker at their physical float limits (`1, 2, 2, 4`),
    whereas naive mirror-reflected twill fails the `<= 2` float ceiling (length-4
    turnaround float) and an un-interlaced draft is strictly rejected. -/
theorem canonical_weaves_verified :
    isFabricable plainWeave 1 = true ∧
    isFabricable twill22Weave 2 = true ∧
    isFabricable naiveMirrorTwill22 2 = false ∧
    isFabricable herringbone22Weave 2 = true ∧
    isFabricable satin5Weave 4 = true ∧
    isFabricable uninterlacedFloat 4 = false := by
  decide

/-! ## 2. Exact Rational Seam-Gathering Compatibility Bounds -/

/-- Exact rational seam-ratio bound: `numMin / denMin <= L1 / L2 <= numMax / denMax`
    verified via cross-multiplication over positive integers. -/
structure SeamRatioSpec where
  L1 : Nat
  L2 : Nat
  numMin : Nat
  denMin : Nat
  numMax : Nat
  denMax : Nat
  deriving DecidableEq, Repr

def seamRatioValid (s : SeamRatioSpec) : Prop :=
  s.L1 > 0 ∧ s.L2 > 0 ∧ s.denMin > 0 ∧ s.denMax > 0 ∧
  s.numMin * s.L2 ≤ s.L1 * s.denMin ∧
  s.L1 * s.denMax ≤ s.numMax * s.L2

/-- If a flat seam has equal panel edge lengths (`L1 = L2 > 0`), it satisfies any
    gathering envelope containing `1` (`numMin <= denMin` and `denMax <= numMax`). -/
theorem equal_seam_always_valid (L numMin denMin numMax denMax : Nat)
    (hL : L > 0) (hd1 : denMin > 0) (hd2 : denMax > 0)
    (hLow : numMin ≤ denMin) (hHigh : denMax ≤ numMax) :
    seamRatioValid ⟨L, L, numMin, denMin, numMax, denMax⟩ := by
  refine ⟨hL, hL, hd1, hd2, ?_, ?_⟩
  · simpa [Nat.mul_comm] using Nat.mul_le_mul_right L hLow
  · simpa [Nat.mul_comm] using Nat.mul_le_mul_left L hHigh

/-! ## 3. Equivariant Compilation & Bidirectional Round-Trip Soundness -/

/-- An abstract musical motif token carrying its contrapuntal lattice state
    `(timeCoord, pitchCoord, voicePolarity)`. -/
structure MusicalMotifState where
  coord : Vec2
  voiceFlip : Bool
  deriving DecidableEq, Repr

/-- Direct contrapuntal group action on a musical motif state. -/
def actMusic (g : ContraOp) (m : MusicalMotifState) : MusicalMotifState :=
  ⟨applyMat2 (contraMat g) m.coord, xor (clothPolarity g) m.voiceFlip⟩

/-- A compiled HTC-IR lattice-textile descriptor generated by a unimodular basis
    change `U in GL(2, Z)` and face-polarity alignment. -/
structure CompiledTextileState where
  latticePos : Vec2
  faceUp : Bool
  deriving DecidableEq, Repr

/-- Canonical compiler from musical motif state to HTC-IR textile state using a
    unimodular basis map `U` that commutes with `contraMat` (diagonal lattice scaling/sign). -/
def compileToIR (m : MusicalMotifState) : CompiledTextileState :=
  ⟨m.coord, m.voiceFlip⟩

/-- Inverse decoder from compiled HTC-IR textile state back to musical motif state. -/
def decodeFromIR (c : CompiledTextileState) : MusicalMotifState :=
  ⟨c.latticePos, c.faceUp⟩

/-- Action of a contrapuntal group element on the compiled HTC-IR textile state. -/
def actIR (g : ContraOp) (c : CompiledTextileState) : CompiledTextileState :=
  ⟨applyMat2 (contraMat g) c.latticePos, xor (clothPolarity g) c.faceUp⟩

/-- **Compiler Equivariance Theorem:** Applying any contrapuntal symmetry `g` to
    a musical motif and compiling to HTC-IR yields the exact same textile state as
    compiling first and applying the induced crystallographic action `actIR g`. -/
theorem compile_equivariant (g : ContraOp) (m : MusicalMotifState) :
    compileToIR (actMusic g m) = actIR g (compileToIR m) := by
  cases m; rfl

/-- **Exact Bidirectional Round-Trip Theorem:** Decoding a compiled HTC-IR state
    recovers the original musical motif state identically, and vice versa. -/
theorem compile_decode_roundtrip (m : MusicalMotifState) :
    decodeFromIR (compileToIR m) = m := by
  cases m; rfl

theorem decode_compile_roundtrip (c : CompiledTextileState) :
    compileToIR (decodeFromIR c) = c := by
  cases c; rfl

end Noetarium.MusicCloth.IntermediateLanguage
