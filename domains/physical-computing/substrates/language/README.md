# language: Language and Institutions as Computing Media (provisional)

*Status: draft (2026-12-10): seven simulators (151 checks in 7 programs) on two new physis headers (27 checks); proposed, awaiting review (ADR 0218). Provisional: whether models of language and institutions belong in the physical-computing domain, or in the linguistics or sociology domain, is the user's to decide (ADR 0218, proposed).*

The family holds Tier IV of *Emerging Computing for Climate Changes*: chapters 62 to 67, suite EC12, with EC14 and EC15 where chapter 67 uses them. None of its substrates is a material. Each is a model of language or of an institution, which the monograph reads as a dynamical system. The family builds what has a definite model, reproduces EC12's numbers from it, and tests each theorem in three places: on cases its hypotheses cover, at their edges, and beyond them. Where a chapter is only metaphor, nothing is built, and the README says so (§5).

## 1. The Substrates

| Substrate | What it shows | Materials |
|---|---|---|
| Concepts as modes (ch. 62) | a hard-core Fock sector, merge operators, a four-state discourse chain | none: a model |
| Syntax (ch. 62) | word order lost by symmetrisation; headed Merge trees bound as tensors; pregroup reductions | none |
| Concept complexes (ch. 63) | the knowledge boom counted; gauge closure; melonic growth; silence; Hodge and sheaf readings | none |
| Belief across a translation ridge (ch. 64) | Laplace–Beltrami diffusion on a line with a bump metric; the ridge's lock-in | none |
| Framing as a connection (ch. 65) | SO(3) holonomy, Wilson loops, drift, sheaf obstructions, anchoring descent | none |
| Adoption coupled to carbon (ch. 66) | social tipping against a polarisation trap; naming games; domino between regions | none |
| Semantic bits and their energy (ch. 67) | four architectures in wall-plug accounts | none |

## 2. The Simulators

1. **`fock.hpp`: the hard-core semantic Fock sector and the discourse chain** (ch. 62; EC12 Part A).
   - Model: creation, number, silence and merge operators on the subsets of K concepts, and the four-state chain Q_lang.
   - Method: the chain's stationary law by physis's GTH algorithm and its relaxation by calx's expm.
   - Noise: none.
   - Stands on: physis `statistical_mechanics`, calx `linalg`.
   - Checks: 14.
2. **`grammar.hpp`: syntax.**
   - Model: the symmetriser built from permutations, with its surviving fraction ρ(d, n); headed Merge trees encoded as tensors and decoded; Smolensky's superposed binding; a free pregroup grammar, reduced by interval dynamic programming.
   - Source: Definition "Minimalist Lexical Merge Algebra", Lemma "Resource-Sensitive Tensor Binding Faithfulness" and Theorem "Bag-of-Words Compositional Collapse" of ch. 62.
   - Noise: none.
   - Checks: 16. The pregroup is marked provisional in the code, to move to morphe's formal grammars.
3. **`concept_complexes.hpp`: concept complexes** (ch. 63; EC12's boom table).
   - Model: the boom's closed forms against enumeration; flat labellings by gauge closure; the Fuss–Catalan melonic series and its critical point; the silence projector on truncated and hard-core spaces; guarded triggers.
   - Stands on: physis's Hodge Laplacian and sheaves; morphe's exact sheaf cohomology serves as the independent method.
   - Checks: 15.
4. **`belief_diffusion.hpp`: belief across a ridge** (ch. 64; EC12 Part B).
   - Model: Laplace–Beltrami diffusion with g = 1 + κ exp(−(x/σ)²), solved exactly in arc length by a cosine series.
   - Independent method: a conservative chain on physis's Hodge Laplacian, extrapolated by Richardson.
   - The ridge's lock-in law dθ/dτ = (s − θ) − rθe^{−θ} − uθ, with its folds by physis's continuation and its bottleneck passage time.
   - Integrator errors: the series is truncated at 600 modes; the chain has second order in Δx; RK4 is held to quadrature.
   - Checks: 23.
5. **`framing_holonomy.hpp`: framing as an SO(3) connection** (ch. 65; EC12 Part C).
   - Model: plaquette holonomies on physis's rotations, the Baker–Campbell–Hausdorff curvature, drift and alignment.
   - Link fields with gauge transformations, fundamental cycles and connection sheaves (physis `sheaves`).
   - Horn's quaternion Procrustes, and an anchoring descent with a lock term.
   - Noise: keyed Gaussian rotations, in the checks only.
   - Checks: 22.
6. **`social_tipping.hpp`: adoption coupled to carbon** (ch. 66; EC12 Part D).
   - The coupled law dx/dt = κx(1 − x)[(x − x_c) + γ(C/C₀ − η₀)], dC/dt = E₀(1 − βx) − λC:
     - by the engine's Euler with clipping, by RK4, and in logit coordinates;
     - its equilibria, regimes, separatrix and Hopf point, the last by physis's continuation;
     - ramps in x_c.
   - The naming game with a committed minority (Xie et al. 2011), in the mean field (its fold by continuation) and with agents.
   - The chapter's jump process by Gillespie's method, against its linear-noise covariance; escape from the trap by the exact gambler's-ruin sum.
   - Two regions joined by imitation.
   - Noise: keyed streams, in the jump process and the agents.
   - Checks: 40.
7. **`semantic_energy.hpp`: joules per semantic bit** (ch. 67; EC12, EC14's W12 column).
   - Model: the four architectures as `computer::WallPlugAccount`s per bit.
   - The weight-streaming bound as an `Affine` decode step, put against human deliberation by `crossover()`.
   - The hardware-sensitivity proposition's identity.
   - Landauer's floor from physis.
   - Noise: none.
   - Checks: 21.

## 3. The Tasks

Every simulator accepts `phenomenon` only, and describes itself through `describe()` as a model with no material substrate. No task is lowered onto the family: nothing in Tier IV has an encoding and a readout fixed in advance (theory note §1.1), so no square commutes here. The family audits claims; it does not compute for the pipeline.

## 4. The Foundations

Two headers were added to physis, each with its check:

- **`discretisation/sheaves.hpp`** (16 checks; on calx `linalg`): cellular sheaves on graphs with real stalks, their coboundary and sheaf Laplacian, H⁰ and the spectrum, diffusion, and harmonic extension. Connection sheaves are built from orthogonal transports. It overlaps morphe's exact `topology/sheaf.hpp`, which computes cohomology over ℚ; the two are kept apart (floating point and spectra against exact ranks), and the checks of ch. 63 use morphe's as the independent method.
- **`statistical_mechanics/threshold_cascades.hpp`** (11 checks; the standard library only): Granovetter's, Watts's and Centola and Macy's thresholds with a committed set, the least fixed point, the closed forms on the complete graph and the ring, and Granovetter's mean field.

Not general enough to stay here, though not yet moved:

- The pregroup reducer, marked provisional in the code (to morphe).
- Not marked in the code: Horn's quaternion Procrustes (to physis `geometry`), the exact one-dimensional Laplace–Beltrami series in arc length (to physis `analysis`), and the escape exponent of a birth–death chain with its large-deviation barrier (to physis `statistical_mechanics`).

## 5. How the Monograph's Claims Fared

### 5.1 Chapter 62

**Confirmed.**
- EC12 Part A's matrices are exact.
- The stationary law is exactly (69, 115, 171, 320)/675.
- The spectral gap is 0.258208.
- ρ(1000, 10) = 2.882e−7.

**Not confirmed.**
- The sector's modes commute: they are hard-core bosons, not the fermions the chapter names.
- No finite matrices satisfy [a, a†] = 1.
- The characteristic polynomial's coefficient is 0.4862, not 0.4889.
- Schnakenberg's entropy production is infinite, because of a one-way edge.
- At fixed d the bag-of-words collapse is geometric (ratio → 1/d), not super-exponential.
- Merge_L(α, β) and Merge_R(β, α) are one object by the Definition, yet the encoding sends them to orthogonal vectors.
- Smolensky's superposition loses the head.
- Pregroup typing does not carry polarity.

### 5.2 Chapter 63

**Confirmed.**
- The boom's table reproduces EC12 exactly.
- Gauge closure prunes by |G|^{−C(d,2)}.
- The melonic series has the stated critical point and square-root law.

**Not confirmed.**
- The claimed super-exponential lift does not occur: ln C(20M, 2M)/M → 6.502.
- On any truncated space the silence projector is a finite polynomial.
- The trigger conserves probability only in the Doi–Peliti normalisation, not as written.
- The harmonic flow does not localise on the hollow triangle.
- On frustrated sheaves H¹ falls with H⁰, contrary to the Proposition.

### 5.3 Chapter 64

**Confirmed.**
- The engine is reproduced to 7.4e−10.
- The span bounds hold on 15 cases; the upper bound is tight only slowly, its excess 2.5% at κ = 10⁴.
- Mixing slows by (L/2)² = 3.0955.
- The folds, ũ_c and the bottleneck law hold.

**What the engine's attenuation of 17.50 is made of.**
- Its numerator starts at x = 0.025.
- Its scheme is 2.8% off at κ = 14.
- It measures a coordinate fraction. The invariant (Riemannian) attenuation is 6.22; the coordinate one measured from 0 is 14.74.

**The chapter's erfc estimates.** They are the free-space term alone. With the reflection: 0.2433 against the exact 0.2433, and 0.0387 against 0.0391.

### 5.4 Chapter 65

**Confirmed.** Part C is confirmed to 4.7e−7, except the reversal: 0.882641, not 0.882555.

**Not confirmed.**
- The corollary's alignment is periodic (period 19.8 cycles, least −0.841 at m = 10), not secular.
- An abelian holonomy (the Klein four-group) gives H⁰ = 0: what lets the obstruction disappear is a shared axis, not commutativity.
- A single cycle never obstructs.
- δ_tol = 0.05 gives f₅ = 0.9844 < 0.99; reaching 0.99 needs Δ ≤ 0.0400.
- The anchoring descent converges, but it is not monotone once the lock is on.

### 5.5 Chapter 66

**Confirmed.**
- The engine's ledger table, all 36 entries.
- The avoided 40.2033 ppm.
- The saddle (0.295385, 148.0122) with eigenvalues +0.195309 and −0.009583.
- The peak of 145.8628 ppm at 5.20 yr, and the crossing below 145 ppm at 8.80 yr.
- Xie et al.'s tipping point, p_c = 0.0978891.
- The domino threshold κx_eff²/4 and the pinned root, with the pioneer held.
- The Kurtz proposition's linear noise: N·Var within 13.6% at N = 500 and 1.5% at N = 2000.

**Not confirmed.**
- *Clipping.* Without clipping, RK4 gives 159.9149 and 119.1238 ppm: the floor and ceiling at 0.01 and 0.99 belong to the engine, not to the law.
- *Regimes.* The Theorem's dichotomy omits a third regime inside its own hypotheses: x* > 1, a global trap (x_c = 0.95, γ = 0.10). Beyond γ = 75/88 there is a fourth, in which neither boundary is stable. There physis's continuation finds a Hopf point at x_c = 0.574780, and the attractor is a relaxation cycle of period 1126.6 yr whose excursions reach x ≈ 2e−29, absorption for any real population.
- *The basin criterion.* The separatrix at C = 145 is 0.2988339, by bisection and along the stable manifold alike, against the nullcline's 0.2990, so f₀ < 0 does not decide the basin.
- *Rate-induced tipping.* A +0.10 ramp traps only if shorter than 0.2486 yr (0.40 /yr, against the chapter's bound of 0.013–0.036 /yr). The chapter's three-year ramp does not abort the cascade; over three years it takes +0.120.
- *Centola's 25%.* It is an experimental committed minority, not this model's threshold. In Granovetter's mean field the minority ranges from 0 to 0.12 with the width of the thresholds around one median (held on K₈₀₀).
- *Escape.* The Freidlin–Wentzell quadratic barrier (0.2622 per N with σ frozen at x → 0) is not the chain's large-deviation barrier (0.2418 per N, reached by the exact sum at N = 10⁶ to 5e−6); the diffusion approximation gives 0.2079.
- *A free pioneer.* With the pioneer free to move, the domino needs 3.55% more coupling.
- *Year 30.* The gap is still widening at 1.59 ppm/yr, so "avoided equilibrium warming" applies ECS to a transient. In the model's own carbon box the avoided airborne carbon is 0.876 of the avoided emission, not 46%. The radiative arithmetic (0.5130 W/m²) is right as arithmetic.

### 5.6 Chapter 67

**Confirmed.** The engine's 0.0005, 0.50, 9.52 and 180 J/bit, and the ratios 360 and 3.6e5, follow from the declarations. Inference alone gives 19.05 and 19 048; the chapter rounds these through 9.52 to 19.04 and 19 040, and gives Γ as 18.91 where it is 18.90.

**The ratio of 360 compares mismatched boundaries.**
- The human figure is the brain alone: one boundary of seven, with five missing.
- The pipeline's figure has PUE, training and retries, its core share 0.217.
- With the whole body at 2000 kcal/day the ratio is 74.3.
- Over the chapter's own ranges of r_rag and r_retry the pipeline is 127–329 J/bit, the ratio 255–657.

**EC14's 360× for S13 over CMOS rests on the choice of baseline.** The cheapest CMOS program for W12, by the chapter's own figures, is the symbolic grammar. Against it, deliberation plus a symbolic audit has R = 0.000999.

**The weight-streaming "strict lower bound"** (2.083 J/bit at batch 1) holds per decode step, not per token. Above a batch of 4.45 it lies below human deliberation (0.45 J/bit at B = 5).

**The hardware-sensitivity proposition contradicts itself.** Its part 3 (memristors at 6.43 J/bit) lies below its part 1 floor of 26.28 J/bit. Removing all weight transport saves at most 2.27× on its parameters and 2.02× on the Theorem's, never 28×.

**Landauer's floor** (2.87e−21 J/bit) lies 1.7e17 below the cheapest figure, so the lemma's floor plays no part in the ratios.

**What no simulator can back.** Every semantic throughput (3·10⁴, 40, 1.2 bit/token) is a declaration; nothing here measures a semantic bit.

## 6. What Was Not Built, and Why

**Metaphor, with no definite model.**
- The MSRJD path integrals and the four-sector SUNFT action (ch. 62–67).
- The coloured group field theory read as physics (ch. 63); only its combinatorics is built.
- Turing-universality of language and the Hopf algebras of trees (ch. 62–63).
- The Landauer holonomy floor, the TUR and the SUNFT four-sector theorem of ch. 65. Correcting a known rotation is reversible, so the floor has nothing to bound.
- The thermodynamic uncertainty and ethics theorems and the governance protocols (ch. 66–67).
- The hermeneutic firewall, the cross-substrate resonance theorem and the grid, biome and roadmap propositions (ch. 67).

**A law the module does not hold, or the chapter does not state.**
- Varadhan's short-time asymptotics, the Cole–Hopf transform, Benamou–Brenier transport and front pinning (ch. 64): each states a known theorem without a model to test it on.
- Chain-of-thought blowup (ch. 67): it needs a KV-cache share, which the chapter does not declare.

**Declared tables, with no model behind them.** EC14 and EC15: only the W12 column's baseline is examined (§5.6).

## 7. Simulators Not Yet Written

None are planned. Candidates:

- The coupled social–climate jump process with its absorbing boundaries, run to absorption.
- Metapopulations of K regions sharing one carbon box.
- A naming game coupled to carbon salience.

## 8. References

Written from memory, to be checked.

- Granovetter, M. (1978). Threshold models of collective behavior. *American Journal of Sociology* 83, 1420–1443.
- Watts, D. J. (2002). A simple model of global cascades on random networks. *PNAS* 99, 5766–5771.
- Centola, D., Macy, M. (2007). Complex contagions and the weakness of long ties. *American Journal of Sociology* 113, 702–734.
- Centola, D., Becker, J., Brackbill, D., Baronchelli, A. (2018). Experimental evidence for tipping points in social convention. *Science* 360, 1116–1119.
- Xie, J., Sreenivasan, S., Korniss, G., Zhang, W., Lim, C., Szymanski, B. K. (2011). Social consensus through the influence of committed minorities. *Physical Review E* 84, 011130.
- Gillespie, D. T. (1977). Exact stochastic simulation of coupled chemical reactions. *Journal of Physical Chemistry* 81, 2340–2361.
- Kurtz, T. G. (1972). The relationship between stochastic and deterministic models for chemical reactions. *Journal of Chemical Physics* 57, 2976–2978.
- van Kampen, N. G. (2007). *Stochastic Processes in Physics and Chemistry*, 3rd ed. Elsevier.
- Smolensky, P. (1990). Tensor product variable binding and the representation of symbolic structures in connectionist systems. *Artificial Intelligence* 46, 159–216.
- Lambek, J. (1999). Type grammar revisited. In *Logical Aspects of Computational Linguistics*, LNCS 1582, 1–27.
- Horn, B. K. P. (1987). Closed-form solution of absolute orientation using unit quaternions. *JOSA A* 4, 629–642.
- Hansen, J., Ghrist, R. (2019). Toward a spectral theory of cellular sheaves. *Journal of Applied and Computational Topology* 3, 315–358.
- Keller, H. B. (1977). Numerical solution of bifurcation and nonlinear eigenvalue problems. In *Applications of Bifurcation Theory*, Academic Press, 359–384.
- Myhre, G., Highwood, E. J., Shine, K. P., Stordal, F. (1998). New estimates of radiative forcing due to well mixed greenhouse gases. *Geophysical Research Letters* 25, 2715–2718.
- Landauer, R. (1961). Irreversibility and heat generation in the computing process. *IBM Journal of Research and Development* 5, 183–191.
