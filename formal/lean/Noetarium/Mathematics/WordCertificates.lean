import Std

/-!
# Certified normal forms for a finite ordered alphabet

Explain the shortlex order, the two critical configurations and the origins
of completed rules. The last example certifies the bicyclic monoid.
-/

set_option autoImplicit false
namespace Noetarium.Mathematics.FiniteCertificates
namespace Rewriting

variable {A : Type}

/-- A finite trace, including the empty trace. -/
inductive Trace (r : A → A → Prop) : A → A → Prop
  | done (x) : Trace r x x
  | next {x y z} (edge : r x y) (tail : Trace r y z) : Trace r x z

variable {r : A → A → Prop} {a b c : A}

theorem Trace.append (h : Trace r a b) (g : Trace r b c) : Trace r a c := by
  induction h with
  | done => exact g
  | next edge _ ih => exact .next edge (ih g)

def Terminal (r : A → A → Prop) (x : A) := ∀ y, ¬ r x y

def Join (r : A → A → Prop) (x y : A) :=
  ∃ z, Trace r x z ∧ Trace r y z

theorem Join.swap (h : Join r a b) : Join r b a := by
  obtain ⟨c,x,y⟩ := h
  exact ⟨c,y,x⟩

theorem Terminal.stays (h : Terminal r a) (path : Trace r a b) : a = b := by
  cases path with
  | done => rfl
  | next edge => exact (h _ edge).elim

/-- A terminating, locally confluent relation has a common terminal
descendant for every branch from x. The terminal descendant itself
is included in the assertion by using the empty trace. -/
theorem common_terminal (wf : WellFounded (fun x y => r y x))
    (localJoin : ∀ x y z, r x y → r x z → Join r y z) (x : A) :
    ∃ n, Terminal r n ∧ ∀ y, Trace r x y → Trace r y n := by
  induction x using wf.induction with
  | h x ih =>
    by_cases move : ∃ y, r x y
    · obtain ⟨y,xy⟩ := move
      obtain ⟨n,stop,branch⟩ := ih y xy
      refine ⟨n,stop,?_⟩
      intro z path
      cases path with
      | done => exact .next xy (branch y (.done _))
      | @next _ v _ xv vz =>
        obtain ⟨m,_,other⟩ := ih v xv
        obtain ⟨w,yw,vw⟩ := localJoin x y v xy xv
        have nm := stop.stays (other n (vw.append (branch w yw)))
        exact nm.symm ▸ other _ vz
    · have stop : Terminal r x := fun y e => move ⟨y,e⟩
      refine ⟨x,stop,?_⟩
      intro y path
      rw [stop.stays path]
      exact .done _

def Converts (r : A → A → Prop) := Trace (fun x y => r x y ∨ r y x)

/-- The normal form obtained from one word is also reached by every word
connected to it by forward or backward uses of the rules. -/
theorem normal_of_conversion (wf : WellFounded (fun x y => r y x))
    (localJoin : ∀ x y z, r x y → r x z → Join r y z)
    (conv : Converts r a b) (normal : Trace r a c) (stop : Terminal r c) :
    Trace r b c := by
  induction conv with
  | done => exact normal
  | @next x y z edge _ ih =>
    apply ih
    rcases edge with forward | backward
    · obtain ⟨n,_,branch⟩ := common_terminal wf localJoin x
      have cn := stop.stays (branch c normal)
      exact cn.symm ▸ branch y (.next forward (.done _))
    · exact .next backward normal

theorem Trace.toConversion (h : Trace r a b) : Converts r a b := by
  induction h with
  | done => exact .done _
  | next edge _ ih => exact .next (.inl edge) ih

theorem Converts.reverse (h : Converts r a b) : Converts r b a := by
  induction h with
  | done => exact .done _
  | next edge _ ih => exact ih.append (.next edge.symm (.done _))

theorem same_normal_iff (wf : WellFounded (fun x y => r y x))
    (localJoin : ∀ x y z, r x y → r x z → Join r y z)
    {d : A} (p : Trace r a c) (q : Trace r b d)
    (cstop : Terminal r c) (dstop : Terminal r d) :
    c = d ↔ Converts r a b := by
  constructor
  · rintro rfl
    exact p.toConversion.append q.toConversion.reverse
  · intro h
    obtain ⟨n,_,branch⟩ := common_terminal wf localJoin b
    have c' := normal_of_conversion wf localJoin h p cstop
    exact (cstop.stays (branch c c')).trans (dstop.stays (branch d q)).symm

abbrev Word (A : Type) := List A
abbrev Rules (A : Type) := Word A → Word A → Prop

/-- One rule applied between an arbitrary prefix and suffix. -/
def Step (R : Rules A) (x y : Word A) :=
  ∃ l r p s, R l r ∧ x = p ++ (l ++ s) ∧ y = p ++ (r ++ s)

variable {R : Rules A} {x y : Word A}

theorem Step.context (h : Step R x y) (p s : Word A) :
    Step R (p ++ (x ++ s)) (p ++ (y ++ s)) := by
  obtain ⟨l,r,q,t,rule,rfl,rfl⟩ := h
  exact ⟨l,r,p++q,t++s,rule,by simp,by simp⟩

theorem Trace.context (h : Trace (Step R) x y) (p s : Word A) :
    Trace (Step R) (p ++ (x ++ s)) (p ++ (y ++ s)) := by
  induction h with
  | done => exact .done _
  | next edge _ ih => exact .next (edge.context p s) ih

theorem Join.context (h : Join (Step R) x y) (p s : Word A) :
    Join (Step R) (p ++ (x ++ s)) (p ++ (y ++ s)) := by
  obtain ⟨z,xz,yz⟩ := h
  exact ⟨_,xz.context p s,yz.context p s⟩

/-- The two critical configurations, including a whole rule inside another.
The shared factor in the first test must be nonempty. -/
structure Critical (R : Rules A) : Prop where
  overlap : ∀ (p u s r v : Word A), u ≠ [] → R (p ++ u) r → R (u ++ s) v →
    Join (Step R) (r ++ s) (p ++ v)
  inside : ∀ (p u s r v : Word A), R (p ++ (u ++ s)) r → R u v →
    Join (Step R) r (p ++ (v ++ s))

private theorem disjoint {l r u v : Word A} (left : R l r) (right : R u v)
    (gap s : Word A) :
    Join (Step R) (r ++ (gap ++ (u ++ s))) ((l ++ gap) ++ (v ++ s)) := by
  refine ⟨r ++ (gap ++ (v ++ s)), .next ?_ (.done _), .next ?_ (.done _)⟩
  · exact ⟨u,v,r++gap,s,right,by simp,by simp⟩
  · exact ⟨l,r,[],gap++(v++s),left,by simp,by simp⟩

private theorem ordered_peak (crit : Critical R) {l r u v d a b : Word A}
    (left : R l r) (right : R u v) (eq : l ++ a = d ++ (u ++ b)) :
    Join (Step R) (r ++ a) (d ++ (v ++ b)) := by
  rcases List.append_eq_append_iff.mp eq with ⟨gap,rfl,rfl⟩ | ⟨m,rfl,e⟩
  · exact disjoint left right gap b
  · rcases List.append_eq_append_iff.mp e.symm with ⟨s,rfl,rfl⟩ | ⟨s,rfl,rfl⟩
    · by_cases empty : m = []
      · subst m
        simpa using disjoint left right [] b
      · simpa using (crit.overlap d m s r v empty left right).context [] b
    · simpa using (crit.inside d u s r v left right).context [] a

theorem Critical.localJoin (crit : Critical R) :
    ∀ x y z, Step R x y → Step R x z → Join (Step R) y z := by
  rintro x y z ⟨l,r,p,a,left,rfl,rfl⟩ ⟨u,v,q,b,right,eq,rfl⟩
  rcases List.append_eq_append_iff.mp eq with ⟨d,rfl,e⟩ | ⟨d,rfl,e⟩
  · simpa using (ordered_peak crit left right e).context p []
  · simpa using (ordered_peak crit right left e).swap.context q []

section
variable {k : Nat} {u v : Word (Fin k)}

/-- Positive digits in base k+1, with the most significant letter first. -/
def ordinal : Word (Fin k) → Nat
  | [] => 0
  | h :: t => (h.val + 1) * (k+1)^t.length + ordinal t

theorem ordinal_bound (w : Word (Fin k)) : ordinal w < (k+1)^w.length := by
  induction w with
  | nil => simp [ordinal]
  | cons a w ih =>
    simp only [ordinal, List.length_cons, Nat.pow_succ]
    rw [Nat.mul_comm _ (k+1)]
    have enough : a.val + 1 + 1 ≤ k + 1 := by omega
    apply Nat.lt_of_lt_of_le _ (Nat.mul_le_mul_right _ enough)
    rw [Nat.add_mul (a.val+1) 1, Nat.one_mul]
    exact Nat.add_lt_add_left ih _

theorem ordinal_append (w z : Word (Fin k)) :
    ordinal (w ++ z) = ordinal w * (k+1)^z.length + ordinal z := by
  induction w with
  | nil => simp [ordinal]
  | cons a w ih =>
    simp only [List.cons_append, ordinal, List.length_append, ih, Nat.pow_add,
      Nat.add_mul, Nat.mul_assoc, Nat.add_assoc]

theorem ordinal_lex (lex : List.Lex (fun a b : Fin k => a.val < b.val) u v)
    (eq : u.length = v.length) : ordinal u < ordinal v := by
  induction lex with
  | nil => simp at eq
  | @rel a x b y lt =>
    simp only [List.length_cons, Nat.succ.injEq] at eq
    simp only [ordinal, eq]
    have enough : a.val + 1 + 1 ≤ b.val + 1 := by omega
    apply Nat.lt_of_lt_of_le _ (Nat.le_trans (Nat.mul_le_mul_right _ enough) (Nat.le_add_right _ _))
    rw [Nat.add_mul (a.val+1) 1, Nat.one_mul]
    apply Nat.add_lt_add_left
    rw [← eq]
    exact ordinal_bound x
  | cons _ ih =>
    simp only [List.length_cons, Nat.succ.injEq] at eq
    simp only [ordinal, eq]
    exact Nat.add_lt_add_left (ih eq) _

def Shortlex (u v : Word (Fin k)) :=
  u.length < v.length ∨
  (u.length = v.length ∧ List.Lex (fun a b => a.val < b.val) u v)

theorem Shortlex.decreases (h : Shortlex u v) : ordinal u < ordinal v := by
  rcases h with shorter | ⟨eq,lex⟩
  · cases v with
    | nil => simp at shorter
    | cons head tail =>
      simp only [List.length_cons] at shorter
      have upper := Nat.pow_le_pow_right (Nat.succ_pos k) (Nat.le_of_lt_succ shorter)
      have lower := Nat.mul_le_mul_right ((k+1)^tail.length) (Nat.succ_le_succ (Nat.zero_le head.val))
      rw [Nat.one_mul] at lower
      exact Nat.lt_of_lt_of_le (ordinal_bound u) (Nat.le_trans upper
        (Nat.le_trans lower (Nat.le_add_right _ _)))
  · exact ordinal_lex lex eq

theorem Shortlex.context (h : Shortlex u v) (p s : Word (Fin k)) :
    ordinal (p ++ (u ++ s)) < ordinal (p ++ (v ++ s)) := by
  have len : u.length ≤ v.length := h.elim Nat.le_of_lt (fun e => Nat.le_of_eq e.1)
  simp only [ordinal_append, List.length_append]
  have pre := Nat.mul_le_mul_left (ordinal p)
    (Nat.pow_le_pow_right (Nat.succ_pos k) (Nat.add_le_add_right len s.length))
  have post := Nat.add_lt_add_right
    (Nat.mul_lt_mul_of_pos_right h.decreases (Nat.pow_pos (n:=s.length) (Nat.succ_pos k))) (ordinal s)
  exact Nat.add_lt_add_of_le_of_lt pre post

theorem shortlex_terminates (S : Rules (Fin k)) (ordered : ∀ l r, S l r → Shortlex r l) :
    WellFounded (fun x y => Step S y x) := by
  apply Subrelation.wf _ (InvImage.wf ordinal Nat.lt_wfRel.wf)
  rintro x y ⟨l,r,p,s,rule,rfl,rfl⟩
  exact (ordered l r rule).context p s
end

/-- A conversion of a subword can be replayed between any fixed
prefix and suffix, including backward steps. -/
theorem Converts.context (h : Converts (Step R) x y) (p s : Word A) :
    Converts (Step R) (p ++ (x ++ s)) (p ++ (y ++ s)) := by
  induction h with
  | done => exact .done _
  | next edge _ ih =>
    rcases edge with e | e
    · exact .next (.inl (e.context p s)) ih
    · exact .next (.inr (e.context p s)) ih

theorem Converts.simulate {T : Rules A} (h : Converts (Step R) x y)
    (simulate : ∀ l r, R l r → Converts (Step T) l r) : Converts (Step T) x y := by
  induction h with
  | done => exact .done _
  | next edge _ ih =>
    rcases edge with ⟨l,r,p,s,e,rfl,rfl⟩ | ⟨l,r,p,s,e,rfl,rfl⟩
    · exact ((simulate _ _ e).context p s).append ih
    · exact ((simulate _ _ e).context p s).reverse.append ih

/-- A peak in previously justified rules, reduced further on both sides,
justifies either orientation of the resulting equation. -/
theorem peak_origin {E : Rules A} {z u v : Word A}
    (sound : ∀ l r, R l r → Converts (Step E) l r)
    (left : Step R z x) (right : Step R z y)
    (px : Trace (Step R) x u) (py : Trace (Step R) y v) :
    Converts (Step E) u v ∧ Converts (Step E) v u := by
  have lu := (Trace.next left px).toConversion.simulate sound
  have rv := (Trace.next right py).toConversion.simulate sound
  exact ⟨lu.reverse.append rv,rv.reverse.append lu⟩

variable {n : Nat}

/-- Logical requirements on the completed rules S relative to the
presented equations E. Letters are numbered in the chosen order. -/
structure Certificate (E S : Rules (Fin n)) : Prop where
  ordered : ∀ l r, S l r → Shortlex r l
  critical : Critical S
  sound : ∀ l r, S l r → Converts (Step E) l r
  covered : ∀ l r, E l r → Join (Step S) l r

variable {E S : Rules (Fin n)}

/-- Existence and uniqueness of the irreducible descendant of every word. -/
theorem Certificate.normal (cert : Certificate E S) (w : Word (Fin n)) :
    ∃ z, Trace (Step S) w z ∧ Terminal (Step S) z ∧
      ∀ y, Trace (Step S) w y → Terminal (Step S) y → y = z := by
  obtain ⟨z,stop,branch⟩ :=
    common_terminal (shortlex_terminates _ cert.ordered) cert.critical.localJoin w
  exact ⟨z,branch w (.done _),stop,fun y wy hy => hy.stays (branch y wy)⟩

/-- Two replayed, irreducible outputs agree exactly when the original
words are interconvertible under the input equations, in context. -/
theorem Certificate.decides (cert : Certificate E S) {a b u v : Word (Fin n)}
    (au : Trace (Step S) a u) (bv : Trace (Step S) b v)
    (stopU : Terminal (Step S) u) (stopV : Terminal (Step S) v) :
    u = v ↔ Converts (Step E) a b := by
  rw [same_normal_iff (shortlex_terminates _ cert.ordered)
    cert.critical.localJoin au bv stopU stopV]
  constructor
  · exact fun conv => conv.simulate cert.sound
  · intro conv
    apply conv.simulate
    intro l r eq
    obtain ⟨z,lz,rz⟩ := cert.covered _ _ eq
    exact lz.toConversion.append rz.toConversion.reverse

/-- A single relation for the bicyclic monoid. The letters 0,1 have no
implicit inverses. In particular the equation is one-sided. -/
def bicyclic (x y : Word (Fin 2)) := x = [0,1] ∧ y = []

private theorem bicyclic_step : Step bicyclic [0,1] [] :=
  ⟨[0,1],[],[],[],⟨rfl,rfl⟩,rfl,rfl⟩

private theorem split_pair {p q : Word (Fin 2)} (h : p ++ q = [0,1]) :
    (p = [] ∧ q = [0,1]) ∨ (p = [0] ∧ q = [1]) ∨ (p = [0,1] ∧ q = []) := by
  rcases List.append_eq_cons_iff.mp h with whole | ⟨t,rfl,tail⟩
  · exact .inl whole
  · rcases List.append_eq_singleton_iff.mp tail.symm with ⟨rfl,rfl⟩ | ⟨rfl,rfl⟩
    · exact .inr (.inl ⟨rfl,rfl⟩)
    · exact .inr (.inr ⟨rfl,rfl⟩)

theorem bicyclic_certificate : Certificate bicyclic bicyclic := by
  constructor
  · rintro l r ⟨rfl,rfl⟩
    exact .inl (by decide)
  · constructor
    · rintro p u s r v ne ⟨e,rfl⟩ ⟨f,rfl⟩
      rcases split_pair e with ⟨rfl,rfl⟩ | ⟨rfl,rfl⟩ | ⟨rfl,rfl⟩
      · simp at f
        subst s
        exact ⟨[],.done _,.done _⟩
      · simp at f
      · exact (ne rfl).elim
    · rintro p u s r v ⟨e,rfl⟩ ⟨rfl,rfl⟩
      have h := congrArg List.length e
      simp at h
      have hp := List.eq_nil_of_length_eq_zero (l := p) (by omega)
      have hs := List.eq_nil_of_length_eq_zero (l := s) (by omega)
      subst p s
      exact ⟨[],.done _,.done _⟩
  · rintro l r ⟨rfl,rfl⟩
    exact .next (.inl bicyclic_step) (.done _)
  · rintro l r ⟨rfl,rfl⟩
    exact ⟨[],.next bicyclic_step (.done _),.done _⟩

theorem right_inverse_only :
    Converts (Step bicyclic) [0,1] [] ∧ ¬ Converts (Step bicyclic) [1,0] [] := by
  have normal : Terminal (Step bicyclic) [1,0] := by
    rintro y ⟨l,r,p,s,⟨rfl,rfl⟩,eq,_⟩
    have h := congrArg List.length eq
    simp at h
    have hp := List.eq_nil_of_length_eq_zero (l := p) (by omega)
    have hs := List.eq_nil_of_length_eq_zero (l := s) (by omega)
    subst p s
    simp at eq
  have empty : Terminal (Step bicyclic) [] := by
    rintro y ⟨l,r,p,s,⟨rfl,rfl⟩,eq,_⟩
    simp at eq
  exact ⟨.next (.inl bicyclic_step) (.done _),
    fun h => (by decide : ([1,0] : Word (Fin 2)) ≠ []) <|
    (bicyclic_certificate.decides (.done _) (.done _) normal empty).mpr h⟩

end Rewriting
end Noetarium.Mathematics.FiniteCertificates
