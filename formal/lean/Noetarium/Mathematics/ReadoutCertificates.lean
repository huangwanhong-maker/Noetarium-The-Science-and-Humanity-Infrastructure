import Std

/-! # Conditioning on Gaussian measurements -/

set_option autoImplicit false
namespace Noetarium.Mathematics.FiniteCertificates

section
variable {R : Type} [Lean.Grind.CommRing R]

/-- Bilinear correction for two readouts of covariance [[a,b],[b,c]].
The argument d witnesses an inverse of the determinant. A second cross
covariance gives the covariance correction. A residual gives the mean shift. -/
def readout_pair (a b c d x y u v : R) : R :=
  d * (c*x*u - b*(x*v + y*u) + a*y*v)

/-- Condition on the first readout and then on the residual of the second.
Here i is the inverse of a, and a*d is the inverse residual variance. -/
def readout_steps (a b i d x y u v : R) : R :=
  i*x*u + (a*d)*(y - b*i*x)*(v - b*i*u)

/-- Schur complement factorization, valid even for singular covariances. -/
theorem readout_schur (a b c x y u v : R) :
    a*(c*x*u - b*(x*v + y*u) + a*y*v) =
      (a*c - b*b)*x*u + (a*y - b*x)*(a*v - b*u) := by
  grind

theorem readout_pivot (a b c i d : R) (hi : i*a = 1) (hd : d*(a*c - b*b) = 1) :
    (a*d)*(c - b*i*b) = 1 := by
  grind

/-- A sequential update agrees with simultaneous conditioning. -/
theorem readout_steps_eq_pair (a b c i d x y u v : R)
    (hi : i*a = 1) (hd : d*(a*c - b*b) = 1) :
    readout_steps a b i d x y u v = readout_pair a b c d x y u v := by
  have hs := readout_schur a b c x y u v
  unfold readout_steps readout_pair
  grind

/-- The corrections agree in either order when both pivots are units. -/
theorem readout_order (a b c i j d x y u v : R)
    (hi : i*a = 1) (hj : j*c = 1) (hd : d*(a*c - b*b) = 1) :
    readout_steps a b i d x y u v = readout_steps c b j d y x v u := by
  have hd' : d*(c*a - b*b) = 1 := by grind
  rw [readout_steps_eq_pair a b c i d x y u v hi hd,
      readout_steps_eq_pair c b a j d y x v u hj hd']
  unfold readout_pair
  grind

/-- For a triangular factor L with rows (p,0) and (q,r), the joint
correction on L times two vectors is their ordinary dot product. -/
theorem readout_whitening (p q r d x y u v : R)
    (hd : d*((p*p)*(q*q+r*r) - (p*q)*(p*q)) = 1) :
    readout_pair (p*p) (p*q) (q*q+r*r) d
      (p*x) (q*x+r*y) (p*u) (q*u+r*v) = x*u + y*v := by
  unfold readout_pair
  grind

/-- A finite weighted sum over pairs of readouts. Each triple contains
a weight and the two coordinates of one observation. -/
def readout_sum : List (R × R × R) → (R → R → R) → R
  | [], _ => 0
  | (w,x,y) :: rest, f => w * f x y + readout_sum rest f

private theorem readout_expansion (t : List (R × R × R)) (p m n x y u v : R) :
    readout_sum t (fun r s => p + (m+x*r+y*s)*(n+u*r+v*s)) =
      (p+m*n) * readout_sum t (fun _ _ => 1) +
      (m*u+n*x) * readout_sum t (fun r _ => r) +
      (m*v+n*y) * readout_sum t (fun _ s => s) +
      x*u * readout_sum t (fun r _ => r*r) +
      (x*v+y*u) * readout_sum t (fun r s => r*s) +
      y*v * readout_sum t (fun _ s => s*s) := by
  induction t with
  | nil => simp only [readout_sum]; grind
  | cons t rest ih =>
    obtain ⟨w,r,s⟩ := t
    simp only [readout_sum, ih]
    grind

/-- For normalized, centered innovations with identity second moments,
averaging the posterior means and raw second moments recovers the prior.
The entry p may be an off-diagonal covariance. -/
theorem readout_total_moments (t : List (R × R × R)) (p m n x y u v : R)
    (h0 : readout_sum t (fun _ _ => 1) = 1)
    (hr : readout_sum t (fun r _ => r) = 0)
    (hs : readout_sum t (fun _ s => s) = 0)
    (hrr : readout_sum t (fun r _ => r*r) = 1)
    (hrs : readout_sum t (fun r s => r*s) = 0)
    (hss : readout_sum t (fun _ s => s*s) = 1) :
    readout_sum t (fun r s => m+x*r+y*s) = m ∧
    readout_sum t (fun r s => (p - (x*u + y*v)) +
      (m+x*r+y*s)*(n+u*r+v*s)) = p + m*n := by
  constructor
  · have h := readout_expansion t 0 m 1 x y 0 0
    have eq : (fun r s : R => 0 + (m+x*r+y*s)*(1+0*r+0*s)) =
        (fun r s : R => m+x*r+y*s) := by
      funext r s
      grind
    rw [eq, h0, hr, hs, hrr, hrs, hss] at h
    grind
  · rw [readout_expansion, h0, hr, hs, hrr, hrs, hss]
    grind

end

section
variable {R : Type} [Lean.Grind.CommRing R]

/-- The scalar innovation update written in precision coordinates.
Here p and r are prior and noise precisions, and d inverts the
innovation variance for an observation y of h times the unknown.
The last two equations account for the Gaussian likelihood factors. -/
theorem readout_precision (a p b r h y m d : R)
    (hp : p*a = 1) (hr : r*b = 1) (hd : d*(b+h*a*h) = 1) :
    (p+r*h*h)*(a-a*h*d*h*a) = 1 ∧
    (p+r*h*h)*(m+a*h*d*(y-h*m)) = p*m+r*h*y ∧
    (p+r*h*h)*(m+a*h*d*(y-h*m))*(m+a*h*d*(y-h*m)) + d*(y-h*m)*(y-h*m) =
      p*m*m+r*y*y ∧
    (p+r*h*h)*d = p*r := by
  grind

/-- Coefficients of the quadratic P z² − 2Q z + S, and the product W
of the precisions contributing to the Gaussian normalization. -/
structure ReadoutScore (R : Type) where
  P : R
  Q : R
  S : R
  W : R

/-- Collect observations with independent errors. Each triple holds
an observation coefficient, a noise precision and the observation. -/
def readout_information : List (R × R × R) → R → R → R → R → ReadoutScore R
  | [], p, q, s, w => ⟨p,q,s,w⟩
  | (h,r,y) :: t, p, q, s, w =>
    readout_information t (p+r*h*h) (q+r*h*y) (s+r*y*y) (w*r)

theorem readout_information_perm {t u : List (R × R × R)} (perm : t.Perm u)
    (p q s w : R) : readout_information t p q s w = readout_information u p q s w := by
  induction perm generalizing p q s w with
  | nil => rfl
  | cons a _ ih =>
    obtain ⟨h,r,y⟩ := a
    exact ih (p+r*h*h) (q+r*h*y) (s+r*y*y) (w*r)
  | swap a b t =>
    obtain ⟨h,r,y⟩ := a
    obtain ⟨k,v,z⟩ := b
    simp only [readout_information]
    congr 1 <;> grind
  | trans _ _ ih₁ ih₂ => exact (ih₁ p q s w).trans (ih₂ p q s w)

/-- A sequence of scalar innovation updates on the same static quantity.
The indices after the observations are prior variance and mean, posterior
variance and mean, the sum of squared standardized innovations and the
product of inverse innovation variances. -/
inductive ReadoutTrace : List (R × R × R) → R → R → R → R → R → R → Prop where
  | done (a m : R) : ReadoutTrace [] a m a m 0 1
  | step {h r y a m x n e g : R} {t : List (R × R × R)}
      (b d : R) (hr : r*b = 1) (hd : d*(b+h*a*h) = 1)
      (rest : ReadoutTrace t (a-a*h*d*h*a) (m+a*h*d*(y-h*m)) x n e g) :
      ReadoutTrace ((h,r,y) :: t) a m x n (d*(y-h*m)*(y-h*m)+e) (d*g)

/-- The innovation recursion realizes the accumulated information.
Use s = 0 and w = 1 for a fresh experiment. -/
theorem readout_trace_sound {t : List (R × R × R)} {a m x n e g : R}
    (trace : ReadoutTrace t a m x n e g) (p : R) (hp : p*a = 1) (s w : R) :
    let score := readout_information t p (p*m) (s+p*m*m) (w*p)
    score.P*x = 1 ∧ score.P*n = score.Q ∧
    score.P*n*n+(s+e) = score.S ∧ score.P*(w*g) = score.W := by
  induction trace generalizing p s w with
  | done a m =>
    simp only [readout_information]
    grind
  | @step h r y a m x n e g t b d hr hd _ ih =>
    obtain ⟨hu,hv,he,hg⟩ := readout_precision a p b r h y m d hp hr hd
    have hs : (s+d*(y-h*m)*(y-h*m)) + (p+r*h*h)*(m+a*h*d*(y-h*m))*(m+a*h*d*(y-h*m)) =
        (s+p*m*m)+r*y*y := by grind
    have hw : (w*d)*(p+r*h*h) = w*p*r := by grind
    have hrest := ih (p+r*h*h) hu (s+d*(y-h*m)*(y-h*m)) (w*d)
    rw [hs, hv, hw] at hrest
    simp only [readout_information]
    grind

/-- Any two valid orders yield the same final variance and mean and
the same two factors of the Gaussian marginal likelihood. -/
theorem readout_trace_perm {t u : List (R × R × R)} {a m x n e g z l f k : R}
    (first : ReadoutTrace t a m x n e g) (second : ReadoutTrace u a m z l f k)
    (perm : t.Perm u) (p : R) (hp : p*a = 1) :
    x = z ∧ n = l ∧ e = f ∧ g = k := by
  have hf := readout_trace_sound first p hp 0 1
  have hs := readout_trace_sound second p hp 0 1
  rw [readout_information_perm perm] at hf
  grind

/-- Weighted squared residuals at a trial value z. -/
def readout_residual : List (R × R × R) → R → R
  | [], _ => 0
  | (h,r,y) :: t, z => r*(y-h*z)*(y-h*z) + readout_residual t z

private theorem readout_information_residual (t : List (R × R × R)) (p q s w z : R) :
    let score := readout_information t p q s w
    score.P*z*z - 2*score.Q*z + score.S = p*z*z - 2*q*z + s + readout_residual t z := by
  induction t generalizing p q s w with
  | nil =>
    simp only [readout_information, readout_residual]
    grind
  | cons a t ih =>
    obtain ⟨h,r,y⟩ := a
    have rest := ih (p+r*h*h) (q+r*h*y) (s+r*y*y) (w*r)
    simp only [readout_information, readout_residual]
    grind

/-- Completing the square after any finite sequence gives the sum of
squared standardized innovations at the posterior mean. -/
theorem readout_trace_residual {t : List (R × R × R)} {a m x n e g : R}
    (trace : ReadoutTrace t a m x n e g) (p : R) (hp : p*a = 1) :
    ∃ q : R, q*x = 1 ∧ ∀ z : R,
      p*(z-m)*(z-m) + readout_residual t z = q*(z-n)*(z-n) + e := by
  have sound := readout_trace_sound trace p hp 0 1
  refine ⟨_, sound.1, ?_⟩
  intro z
  have coeff := readout_information_residual t p (p*m) (0+p*m*m) (1*p) z
  grind

end

end Noetarium.Mathematics.FiniteCertificates
