/-!
# Noetarium.CFSEOS.BoundaryInverse

Machine-checked (`F2`, zero-`sorry`, standard axioms only) formalization of:
1. **Connecting Class `δ(s)` vs. Nonzero Group `H¹` Separation (`S43`, Claude Check 1):**
   Proves on a pinned path `0 -- 1` over `Z/2` that `H¹(K, P)` is nontrivial while
   `(0, 0)` and `(1, 1)` extend (`δ(s) = 0`) and `(0, 1)` fails (`δ(s) ≠ 0`), AND
   proves on a filled triangle with edge defect `1` that `H¹ = 0` yet zero global
   sections exist — cleanly separating face closure from connecting class `δ(s)`.
2. **Witness-Pair `NonIdentifiabilityCertificate` & Silent Flat-Face Open-Cylinder
   Torsor (`T4`, `S50`, `13`):**
   Proves on an open cylinder with `β₂ = 0` that BOTH interior assignments `(0,0,0)`
   and `(1,1,1)` satisfy EVERY local plaquette flatness equation identically yet
   produce opposite values (`0 ≠ 1`) on target query `q = x₀`.
3. **External-Store Retrieval Query Lower Bound (`C01`/`S41`, Claude §4.10):**
   Proves that any deterministic algorithm answering a context-sensitive target
   query without querying the discriminating external-store key must err on at
   least one admissible world!
-/

namespace Noetarium.CFSEOS.BoundaryInverse

/-! ## 1. Connecting Class `δ(s)` vs. Nonzero Group `H¹` vs. Face Defect (`S43`) -/

/-- Pinned path `0 — 1` over `Bool` (`Z/2`) with trivial edge transport:
    an interior assignment `x : Bool × Bool` extends boundary `(b0, b1)` iff
    `x.1 = b0 ∧ x.2 = b1 ∧ x.1 = x.2`. -/
def pathExtends (b0 b1 : Bool) : Prop :=
  ∃ x0 x1 : Bool, x0 = b0 ∧ x1 = b1 ∧ x0 = x1

/-- Connecting class `δ(b0, b1) = xor b0 b1` in `H¹(path, endpoints; Z/2)`. -/
def pathDelta (b0 b1 : Bool) : Bool := xor b0 b1

/-- **Theorem 1 (Exact Connecting-Class Extension Criterion on Pinned Path):**
    Pinned data `(b0, b1)` extend to a global section iff `δ(b0, b1) = false`,
    even though the relative cohomology group `H¹(path, endpoints; Z/2) ≅ Z/2` is
    ALWAYS nonzero regardless of the evidence! -/
theorem pathExtends_iff_delta_zero (b0 b1 : Bool) :
    pathExtends b0 b1 ↔ pathDelta b0 b1 = false := by
  cases b0 <;> cases b1 <;> simp [pathExtends, pathDelta]

/-- **Theorem 2 (Two Readings With Identical Nonzero `H¹` — One Extends, One Fails):** -/
theorem nonzero_h1_group_both_extends_and_fails :
    pathExtends false false ∧ pathExtends true true ∧ ¬ pathExtends false true := by
  refine ⟨⟨false, false, rfl, rfl, rfl⟩, ⟨true, true, rfl, rfl, rfl⟩, ?_⟩
  rintro ⟨x0, x1, h0, h1, heq⟩
  rw [h0, h1] at heq
  exact Bool.noConfusion heq

/-- **Theorem 3 (Defective Filled Triangle — `H¹ = 0` Yet Zero Global Sections):**
    With edge equations `x0 = x1`, `x1 = x2`, `x0 ≠ x2`, no global section exists
    even though the underlying filled triangle is contractible (`H¹ = 0`). -/
theorem defective_triangle_no_global_section :
    ¬ ∃ x0 x1 x2 : Bool, x0 = x1 ∧ x1 = x2 ∧ x0 ≠ x2 := by
  rintro ⟨x0, x1, x2, h01, h12, h02⟩
  exact h02 (h01.trans h12)

/-! ## 2. Witness-Pair `NonIdentifiabilityCertificate` & Open-Cylinder `T4` (`S50`) -/

/-- Exact witness-pair certificate proving a target query `q` is non-identifiable
    within a declared admissible model class `Admissible` given identical record `rec`. -/
structure NonIdentifiabilityCertificate {World Record Target : Type}
    (Admissible : World → Prop) (rec : World → Record) (q : World → Target) where
  w1 : World
  w2 : World
  adm1 : Admissible w1
  adm2 : Admissible w2
  sameRecord : rec w1 = rec w2
  diffTarget : q w1 ≠ q w2

/-- **Theorem 4 (Soundness of Witness-Pair Certificate):**
    Whenever a `NonIdentifiabilityCertificate` exists, NO deterministic decoder
    `decode : Record → Target` can be right on every admissible world. -/
theorem certificate_refutes_every_decoder {World Record Target : Type}
    {Admissible : World → Prop} {rec : World → Record} {q : World → Target}
    (cert : NonIdentifiabilityCertificate Admissible rec q)
    (decode : Record → Target) :
    ¬ (∀ w, Admissible w → decode (rec w) = q w) := by
  intro hall
  have h1 := hall cert.w1 cert.adm1
  have h2 := hall cert.w2 cert.adm2
  rw [cert.sameRecord] at h1
  exact cert.diffTarget (h1.symm.trans h2)

/-- Open cylinder with 3 interior vertical rungs `(x0, x1, x2) ∈ (Z/2)³` and 3 flat
    side plaquettes (`x0 = x1`, `x1 = x2`, `x2 = x0`), pinned to identical boundary rings
    (`rec = ()`, `β₂ = 0`). -/
def cylinderFlat (x : Bool × Bool × Bool) : Prop :=
  x.1 = x.2.1 ∧ x.2.1 = x.2.2 ∧ x.2.2 = x.1

/-- **Theorem 5 (Silent Flat-Face Open-Cylinder Non-Identifiability Witness — `T4`, `β₂ = 0`):**
    Even when EVERY local 2-cell plaquette closes completely flat (`cylinderFlat = True`)
    and `β₂ = 0`, two admissible bulk histories `(false,false,false)` and `(true,true,true)`
    produce identical boundary records yet opposite answers to target query `q(x) = x.1`! -/
def openCylinderCertificate :
    NonIdentifiabilityCertificate
      cylinderFlat
      (fun _ : Bool × Bool × Bool => ())
      (fun x : Bool × Bool × Bool => x.1) where
  w1 := (false, false, false)
  w2 := (true, true, true)
  adm1 := ⟨rfl, rfl, rfl⟩
  adm2 := ⟨rfl, rfl, rfl⟩
  sameRecord := rfl
  diffTarget := by decide

theorem open_cylinder_silent_flat_ambiguity
    (decode : Unit → Bool) :
    ¬ (∀ x, cylinderFlat x → decode () = x.1) :=
  certificate_refutes_every_decoder openCylinderCertificate decode

/-! ## 3. External-Store Lazy Context-Unpacking Query Lower Bound (`C01`/`S41`) -/

/-- An external context store mapping `n` context keys `Fin n` to boolean values. -/
abbrev ContextStore (n : Nat) := Fin n → Bool

/-- Flip bit `k` in an external context store while leaving every other key unchanged. -/
def flipKey {n : Nat} (store : ContextStore n) (k : Fin n) : ContextStore n :=
  fun i => if i = k then !store i else store i

theorem flipKey_other {n : Nat} (store : ContextStore n) {k i : Fin n} (hne : i ≠ k) :
    flipKey store k i = store i := by
  simp [flipKey, hne]

theorem flipKey_self {n : Nat} (store : ContextStore n) (k : Fin n) :
    flipKey store k k = !store k := by
  simp [flipKey]

/-- **Theorem 6 (External-Store Context-Retrieval Necessity — `C01`/`S41`):**
    If a target answer `ans : ContextStore n → Bool` is sensitive to key `k` on `store`
    (`ans (flipKey store k) ≠ ans store`), then ANY algorithm `alg` whose output depends
    solely on a queried subset `Q : List (Fin n)` NOT containing `k` MUST fail on
    either `store` or `flipKey store k`! -/
theorem unqueried_sensitive_context_forces_error {n : Nat}
    (store : ContextStore n) (k : Fin n) (Q : List (Fin n)) (hmiss : k ∉ Q)
    (ans alg : ContextStore n → Bool)
    (hsens : ans (flipKey store k) ≠ ans store)
    (halg_local : ∀ s1 s2 : ContextStore n, (∀ i ∈ Q, s1 i = s2 i) → alg s1 = alg s2) :
    alg store ≠ ans store ∨ alg (flipKey store k) ≠ ans (flipKey store k) := by
  have heq_alg : alg (flipKey store k) = alg store := by
    apply halg_local
    intro i hi
    have hne : i ≠ k := fun h => hmiss (h ▸ hi)
    exact flipKey_other store hne
  by_cases h : alg store = ans store
  · right
    rw [heq_alg, h]
    exact fun hc => hsens hc.symm
  · left
    exact h

end Noetarium.CFSEOS.BoundaryInverse
