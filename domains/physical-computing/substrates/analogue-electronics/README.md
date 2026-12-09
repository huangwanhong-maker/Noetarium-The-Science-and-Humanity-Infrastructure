# analogue-electronics: Analogue Computers, Programmable Arrays and Oscillators

*Status: draft (2026-12-10; ADR 0076): simulators 1, 3 and 4 written, with a fourth check program (48 checks), on physis's phase oscillators (its decision 0030); proposed, awaiting review (ADR 0218).* Modes: analogue, reservoir, programmed. **Breadth:** the broadest of all families, since Shannon's general-purpose analogue computer generates exactly the solutions of polynomial ODEs (theory note §1.6). Priority: first.

## 1. The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| Analogue computers: integrators, summers, multipliers, coefficients | any polynomial dynamics within ±1 machine unit, chaos among it | silicon and copper; reusable, programmed by patching; low power |
| Field-programmable analogue arrays (Hasler 2020) | the same netlists, routed by switches | as above; reprogrammed electrically |
| CMOS oscillators; oscillator-based Ising machines (Wang and Roychowdhury 2019) | synchronisation; phases binarised by second-harmonic injection to solve Ising problems | standard CMOS |
| Analogue recurrent networks of leaky integrators | fading memory, from contraction to self-generated chaos; reservoirs | standard CMOS |

## 2. The Simulators

Headers are in `include/physical_computing/analogue/`, checks in `tests/`. Each simulator is a `runtime::Backend` (describe, reset, apply, read, provenance).

### 2.1 The Analogue Computer (`analogue_computer.hpp`)

**Model.** Shannon's machine as a netlist in machine units ($|X| \le 1$): summing integrators $\tau\,\dot X_i = \sum_k w_{ik} S_k$, multipliers and the reference. A polynomial system (physis `chemistry::PolynomialSystem`) is compiled with declared bounds $|x_i| \le b_i$ and a speed $\alpha$: $w_m = \tau\alpha c_m \prod_j b_j^{e_{mj}}/b_i$, products shared, and the fastest speed whose weights all lie within the largest gain $G$ is $\alpha_{\max} = G/\max_m|\tau c_m \prod b^e/b_i|$ (amplitude and time scaling after Ulmann 2022).

**Non-idealities,** each derived in the header from the op-amp's equations, each off by default:
- finite DC gain $A_0$: a leak $d_i = \sum_k|w_{ik}|/A_0$ and a slower clock $\tau' = \tau(1 + 1/A_0)$;
- finite gain–bandwidth: a first-order lag of $(1 + \sum|w|)/(2\pi\,\mathrm{GBW})$;
- input offsets, integrated with the noise gain;
- multipliers' gain error and offset;
- component tolerance, drawn once per seed;
- the rails, every clipped step counted;
- the Johnson noise of the input resistors, whose stationary variance on an integrator closed on itself is $k_BT/C$.

It stands on physis `dynamics` (flows of runtime dimension, Lyapunov spectra) and `chemistry::dual_rail`, calx's streams.

**Checks** (13, `check_analogue_computer`):
- the compiled Lorenz machine runs, ideal, as the direct integration (1e-9) and is invariant under rescaling (1e-10);
- the harmonic oscillator decays as $e^{-dt/\tau'}$ at frequency $1/\tau'$ (1e-8 over thirty periods);
- the sum of the Lyapunov exponents equals the leaky divergence, and ideal $-(\sigma + 1 + b)$ (1e-7);
- $\lambda_1$ lies within 0.02 of the monograph's 0.912278;
- the error falls as 1/GBW (slope −1.03);
- saturation is counted; an offset ramps as $ot/\tau$;
- the thermal variance is the scheme's, which is $kT/C$ to its first-order bias.

### 2.2 The Oscillator Ising Machine (`oscillator_ising.hpp`)

**Model.** The phase model of Wang and Roychowdhury (2019) on physis `dynamics::PhaseNetwork`:
$$\dot\theta_i = \Delta\omega_i - K\sum_j J_{ij}\sin(\theta_i - \theta_j) - K h_i \sin\theta_i - K_s(t)\sin 2\theta_i + \sqrt{2D}\,\xi_i.$$
With $\Delta\omega = 0$ it descends $E$, which equals $K H(s) - N K_s/2$ at the vertices. The protocol is the monograph's (ch. 37): random phases; an optional hold at $K_s = 0$; a linear ramp to $1.5\,K D_{\max}$; settling; readout by the sign of $\cos\theta_i$.

**Noise and non-idealities:** detunings drawn once (a frequency spread); white phase noise. The step is $2/\lambda_{\max}$ unless declared, $\lambda_{\max} = 2K_s + 2KD_{\max}$ bounding the Hessian (Gershgorin).

**What it adds:**
- thresholds at a vertex: the Gershgorin ceiling, the exact one ($-\lambda_{\min}(H_0)/2$) and the monograph's one-flip bound;
- the Adler margin and the locked shift $H^{-1}\Delta\omega$;
- QUBO with one reference oscillator, decoded by $x_i = (1 + s_i s_0)/2$;
- the sign cochain, fundamental cycles and a frustration-free state by a spanning forest;
- the $q = 3$ Potts network;
- $N_{99}$ and ETS₉₉ as a wall-plug account (`computer/wallplug.hpp`).

physis gained, for it, `phase_hessian` and `equilibrium_near` (Newton's method on the field).

**Checks** (24, `check_oscillator_ising`):
- MAX-CUT on four random graphs of 12 vertices against the exact cut: the ramp beats a constant injection from the start (two-proportion z > 5); every anneal ends locked at a strict local minimum; a spread within the Adler margin leaves every anneal locked;
- thresholds over all $2^{10}$ vertices of a signed instance with fields: all are minima above $KD_{\max}$; the exact threshold does not exceed it; every vertex that is not a one-flip minimum is unstable below the one-flip bound;
- detuning:
  - the locked shift's residual has slope 3 in $|\Delta\omega|$;
  - the Adler box is positively invariant from all 256 corners at 0.95 of the margin, with a stable equilibrium inside;
  - a single biased oscillator slips no slower than $\sqrt{\Delta\omega^2 - (K_s + K|h|)^2}$ (60 detunings, quadrature of the period);
  - its simulated mean frequency matches the quadrature;
- noise: Euler–Maruyama occupation of the vertices' quadrants matches $e^{-E/D}$ by quadrature ($|z| < 4.5$); as $K_s/D$ grows the masses approach the Ising law at $\beta = K/D$, the Laplace law with $\det H^{-1/2}$ closer at every $K_s$;
- the grammar: cycle parity invariant (144 cycles × 256 states); frustration-free ⟺ every fundamental cycle even ⟺ the spanning forest succeeds (200 graphs); $H(s) = -\sum|J_e|(1 - 2u_e) - \sum h_i s_i$;
- QUBO: the energy identity at all $2^8$ vertices for both signs of the reference; the best of 40 anneals is the exact optimum;
- Potts $q = 3$: the affine identity at every vertex; only the 3 uniform colourings are equilibria; the equilibrium near a vertex is $f/(3K_3) + O(K_3^{-2})$;
- ETS₉₉: the monograph's example reproduced (10 µJ).

### 2.3 The Programmable Array

Not written (§6).

### 2.4 The Analogue Reservoir (`chaotic_reservoir.hpp`)

**Model.** $N$ leaky integrators with saturating amplifiers, $\tau\dot x = -x + \tanh(Wx + W_{\mathrm{in}}u + b)$, inputs held per sample. $W$ is sparse Gaussian scaled to a spectral radius $\rho$ (calx's general eigenvalues). It runs either as the analogue network (Runge–Kutta, substeps per sample) or as its Euler step, the leaky echo-state map that the monograph's EC17 runs ($\alpha = \Delta/\tau = 0.35$). It answers:
- the conditional and autonomous largest Lyapunov exponents (tangent dynamics alongside);
- its linear twin (tanh removed).

Readouts, NARMA, memory capacity and the comparison are tyche's (`tyche/learning/readout.hpp`).

**Checks** (8, `check_chaotic_reservoir`):
- $\rho$ as declared (1e-10);
- the cube $[-1, 1]^N$ is invariant;
- Runge–Kutta converges to the linear twin's exact zero-order-hold solution at fourth order (ratio 17.6 as substeps double);
- with no input the exponent is $(\max\mathrm{Re}\,\lambda(W) - 1)/\tau$ (2e-4);
- copies driven alike converge at the conditional exponent where it is negative (2%) and part where it is positive;
- memory capacity at most $N$.

**Checks** (3, `check_reservoir_lorenz`, EC17 Part B):
- the Lorenz exponent within 2% of 0.9056 (got 0.9014);
- VAR(4) loses the trajectory within one Lyapunov time from all 19 starts;
- the conditional exponent is negative at all seven of the monograph's radii, for both the map and the analogue network.

## 3. Tasks and their Lowering

- **Flows** (simulator 1): the netlist; the scaling is to machine units.
- **Filters** (simulator 4; simulator 1 as a reservoir): the input held at the integrators' summing nodes; a linear readout fitted by tyche.
- **Energy** (simulator 2): $J$ and $h$ to couplings and biases, QUBO through a reference oscillator; the readout is the phase binarised.
- **Phenomena:** a bifurcation crossed by a coefficient (simulator 1); the transition of a reservoir to chaos as $\rho$ grows (simulator 4).

## 4. What the Foundations Gained

physis:
- `statistical_mechanics/ising.hpp` (exact laws, ground states, QUBO, single-site dynamics);
- `langevin.hpp`;
- `dynamics/phase_oscillators.hpp`: phase networks with bias, sub-harmonic injection and its ramp, and noise; the vertex Hessian; Adler's equation; since this round the Hessian at any phases and Newton's method for equilibria; the field evaluated with 2N trigonometric calls instead of N².

calx and tyche were used as they stand: tyche's readouts, NARMA, capacity and `compare`; calx's eigenvalues, `expm` and streams.

## 5. The Monograph's Claims

### 5.1 Chapter 37: Oscillator Ising Machines and Coupled-Phase Grammars

**The proposition on SHIL ramping.**
- *Part 1 (freezing above $KD_{\max}$):* holds. The ceiling is conservative: on the test instance the exact threshold is 0.573 of it.
- *Part 3 (the one-flip bound):* holds; it reaches at most 0.881 of the exact threshold.
- *The ramp's role:* holds. Over 240 anneals the ramp found the maximum cut in 94 (39.2%), a constant injection from the start in 1. The frozen start's mean cut ratio (0.70–0.72) is that of a random cut (0.68–0.69); the ramp's is 0.93–0.97.

**The theorem on locking.**
- *The Adler margin:* holds. The margin is sufficient, not necessary: a spread whose largest detuning (2.69) exceeds the margin (2.47) still left every anneal locked. At σ = 10K every anneal ended slipping, yet the snapshot's cut ratio was still 0.970.
- *The locked shift $H^{-1}\Delta\omega + O(|\Delta\omega|^3)$:* holds (slope 3.000), because $E$ is even about a vertex.
- *The Boltzmann law on the torus at $\beta = K/D$:* holds as stated, its curvature correction mattering. The total variation from the Ising law falls from 0.0239 to 0.0027 as $K_s/D$ goes from 8 to 64; from the Laplace law, from 0.0028 to below 1e-4.
- *The slip bound:* checked only for one oscillator against a held reference, where it holds.

**The grammar theorem.**
- *Cycle parity, and frustration-free ⟺ $[\sigma_J] = 0$:* hold.
- *QUBO with one reference oscillator:* holds exactly. The machine found the optimum of an 8-variable QUBO in 10 of 40 anneals.

**The Potts theorem.** The affine identity at the vertices holds. "Every $q$-phase-locked vertex is an exact equilibrium" is **false** for $q = 3$:
- the coupling's field at a vertex is $-K\sum_j J_{ij}\sin(2\pi(c_i - c_j)/3)$;
- only the 3 uniform colourings of 729 are equilibria;
- each equilibrium lies at $f/(3K_3)$ from its vertex, so a readout by the nearest locking phase still works once $K_3 \gg K$.

**ETS₉₉.** Its formula is implemented as a wall-plug account. Its example (100 mW, 50 anneals of 2 µs) gives 10 µJ, all at the core, with three boundaries carrying no figure (conversion, cooling, consumables). Against its own digital figures (0.2–5 mJ) the advantage would be 20× to 10⁵×, not the 11–22× it states. Its stated range does not follow from its figures without host and I/O terms it does not quantify. On MAX-CUT of 12 vertices, success 0.392 per anneal gives $N_{99} = 10$.

### 5.2 Chapter 80 and EC17

**Part A (Lorenz's spectrum).** Reproduced by the ideal compiled machine: (0.9098, −0.0082, −14.568), $D_{KY} = 2.062$, against the monograph's (0.912278, −0.010238, −14.568604). With finite op-amp gain, $\lambda_1$ falls (0.910 at $A_0 = 10^4$, 0.884 at $10^3$). At $A_0 = 10^2$ chaos is destroyed ($\lambda_1 = -0.12$).

**Part B (the edge-of-chaos reservoir): not supported.** The set-up is the monograph's with 60 nodes (its run has 160; a run at 100 nodes, not kept as a check for its time, gave the same ordering). Mean closed-loop horizon over 19 starts, in Lyapunov times:

| $\rho$ | 0.35 | 0.65 | 0.85 | 0.96 | 1.05 | 1.25 | 1.55 |
|---|---|---|---|---|---|---|---|
| leaky map | 6.66 | 5.26 | 4.09 | 3.35 | 2.51 | 1.50 | 0.59 |
| analogue network | 6.67 | 5.83 | 4.66 | 3.35 | 3.09 | 1.85 | 0.88 |

The horizon falls monotonically with $\rho$; there is no peak at 0.85. The conditional exponent stays negative at every radius (−13.7 to −2.3, map); it turns positive only far beyond (+0.80 at $\rho = 3$). So the loss of skill above $\rho = 1$ is not the loss of generalised synchronisation that the theorem names.

Single-start horizons vary by about a factor of two between starts (4.3–9.2 at $\rho = 0.35$). A one-start figure such as 9.27 cannot rank radii.

The **readout illusion** decides the rest:
- VAR(4): 0.22 (the monograph's 0.146);
- the linear twin with the same quadratic readout: 0.34;
- a next-generation reservoir (quadratic monomials of two delayed inputs, no reservoir at all, Gauthier et al. 2021): 6.66, as good as the best reservoir.

The 63.5× gain over VAR(4) is the quadratic readout on a delay embedding, not physical nonlinear dynamics. The reservoir beats its linear twin, but not a delay line given the same class of readout.

**NARMA-10 (not a monograph figure; the brief's benchmark).** On 50 nodes the tanh network does not beat its linear twin at a symmetric operating point (gain 0.95–0.99): tanh is odd, and NARMA-10 needs the even product $u_tu_{t-9}$. With a bias it wins narrowly at $\rho = 0.5$ (gain 1.04), and loses at 0.9. Every network beats the delay line (0.814 against 0.55–0.59). Memory capacity is 6.5–7.8 of 50, the twin's 6.8–9.0.

**Energy of the analogue computer.** At declared, illustrative figures (45 mW per op-amp; a digital step at Horowitz's energies), the Lorenz netlist (7 op-amps, 2 multipliers, 233 problem time units per second) costs 1.35 mJ per problem time unit. Digital Runge–Kutta arithmetic costs 15 nJ per problem time unit. The analogue machine therefore loses by a factor of about 10⁵ on these figures. A machine with 1% tolerance leaves the ideal trajectory at $t = 0.54$.

## 6. What Was Not Built, and Why

- **The programmable array** (`fpaa.hpp`). No switch-and-routing model could be stated with certainty: published arrays differ in their switch elements and parasitics. The form of a routing lag (a first-order lag per connection) is already the analogue computer's gain–bandwidth lag. A model with invented coefficients would only restate it.
- **Ring oscillators** at $1/(2Nt_d)$ and **Kuramoto's threshold** with $K_s = 0$. The oscillator machine starts from the phase model. physis `kuramoto.hpp` holds the threshold.
- **The invariant total variation** of EC17 Part B (the $z$ marginal). Not computed: the horizons decided the claim.
- **The slip bound in networks**, where neighbours move. Not checked.
- **Higher Potts orders** with the monograph's multi-harmonic couplings. Not built: the phase network holds first-harmonic couplings only.

## 7. The Plan of Simulators Not Yet Written

1. **The programmable array:** the netlist on a routing fabric, each switch a series resistance and a parasitic capacitance, once a published array's figures can be read. Check: as the lag tends to 0, the array's run tends to the netlist's.
2. **Ring oscillators** and their phase reduction, with Leeson's phase noise.
3. **Multi-harmonic couplers** for Potts machines of $q \ge 4$.

## 8. References

From memory, to be checked:
- Adler, R. (1946), A study of locking phenomena in oscillators, *Proceedings of the IRE* 34, 351–357.
- Atiya, A. F. and Parlos, A. G. (2000), New results on recurrent network training, *IEEE Transactions on Neural Networks* 11, 697–709.
- Burer, S. and Monteiro, R. D. C. (2003), A nonlinear programming algorithm for solving semidefinite programs via low-rank factorization, *Mathematical Programming* 95, 329–357.
- Gauthier, D. J., Bollt, E., Griffith, A. and Barbosa, W. A. S. (2021), Next generation reservoir computing, *Nature Communications* 12, 5564.
- Hasler, J. (2020), Large-scale field-programmable analog arrays, *Proceedings of the IEEE* 108, 1283–1302.
- Hopfield, J. J. (1984), Neurons with graded response have collective computational properties like those of two-state neurons, *PNAS* 81, 3088–3092.
- Horowitz, M. (2014), Computing's energy problem (and what we can do about it), *ISSCC Digest*, 10–14.
- Jaeger, H. (2001), The "echo state" approach to analysing and training recurrent neural networks, GMD Report 148; (2002), Short term memory in echo state networks, GMD Report 152.
- Jaeger, H., Lukoševičius, M., Popovici, D. and Siewert, U. (2007), Optimization and applications of echo state networks with leaky-integrator neurons, *Neural Networks* 20, 335–352.
- Kuramoto, Y. (1984), *Chemical Oscillations, Waves, and Turbulence*, Springer.
- Sprott, J. C. (2003), *Chaos and Time-Series Analysis*, Oxford University Press.
- Wang, T. and Roychowdhury, J. (2019), OIM: oscillator-based Ising machines for solving combinatorial optimisation problems, *Unconventional Computation and Natural Computation* (UCNC 2019), LNCS 11493, 232–256.

In the theory note: Shannon (1941); Graça and Costa (2003); Ulmann (2022); Mead (1989); Huang et al. (2017).
