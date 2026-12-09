# molecular: DNA Strand Displacement and Enzymatic DNA Networks

*Status: draft (2026-11-06): the three simulators are written (17 checks); since 2026-12-10 two more from the chemistry-computing manuscripts (§6, 14 checks; ADR 0218, proposed). Changes from the plan: the PEN simulator is Fujii and Rondelez's predator–prey ecosystem, whose Rosenzweig–MacArthur form (now in physis) has its Hopf point in closed form, since the activator–inhibitor oscillator first written had no Hopf point at any parameters tried and was not kept; the cascades of strand displacement are stiff and are integrated implicitly (physis's `integrate_stiff`), and they converge to the formal network as C_max and q_max grow together.* Mode: programmed. **Breadth:** DNA strand displacement realises any reaction network up to its rate constants (Soloveichik, Seelig and Winfree 2010), and so, by [`chemical`](../chemical/)'s dual rails, any polynomial ODE. Provisional until molecular-science is founded (ADR 0076 §2.5).

## 1. The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| DNA strand displacement: compiled networks (Soloveichik, Seelig and Winfree 2010), seesaw circuits (Qian and Winfree 2011) | any formal reaction network; digital circuits | DNA (C, H, N, O, P), biodegradable; its fuel consumed; synthesis energy-intensive; room temperature |
| Enzymatic DNA networks, the PEN toolbox (Montagne et al. 2011; Fujii and Rondelez 2013; Zadorin et al. 2017) | oscillators, bistability, predator–prey cycles, travelling waves, a French flag | DNA templates, a polymerase, a nickase, an exonuclease; fed by dNTPs |

## 2. The Simulators

1. **Compiled strand displacement.** A formal network is compiled by Soloveichik's scheme into species, fuel complexes and intermediates, with rates $q_i$ and fuel at $C_{max}$. It runs by mass action and as a Markov chain (physis `chemistry`). Checks:
   - as $C_{max} \to \infty$ with $q_i C_{max}$ held fixed, the trajectories converge to the formal network's;
   - the fuel consumed equals the reactions fired;
   - leaks are declared and switchable.
2. **Seesaw circuits.** Gates, thresholds and amplification. Check: the truth tables of AND and OR.
3. **PEN networks.** Templates; production by polymerase and nickase with saturable enzymes; degradation by an exonuclease with Michaelis–Menten kinetics, shared among species, so that load couples them; patterns by reaction–diffusion. Checks:
   - the oscillator's Hopf point by continuation agrees with the Routh–Hurwitz condition;
   - an autocatalytic front moves at Fisher's speed $2\sqrt{Dk}$.

## 3. Tasks and their Lowering

- **Functions and flows:** a formal network, from [`chemical`](../chemical/)'s programs or dual rails, is lowered to strands.
- **Phenomena:** oscillation and patterns (simulator 3).

## 4. What the Foundations Must Gain

physis `chemistry`: networks with Michaelis–Menten terms. Mass action and Markov chains are already written.

## 5. References

- Soloveichik, Seelig and Winfree (2010); Qian and Winfree (2011); Montagne et al. (2011); Zadorin et al. (2017): in the theory note.
- Fisher, R. A. (1937), The wave of advance of advantageous genes, *Annals of Eugenics* 7, 355–369.
- Fujii, T. and Rondelez, Y. (2013), Predator–prey molecular ecosystems, *ACS Nano* 7, 27–34.

## 6. The Chemistry-Computing Manuscripts

*Status: draft, two simulators added from the chemistry manuscripts' engines; proposed, awaiting review.*

### 6.1 Substrates

Two molecular substrates from the chemistry manuscripts (*Chemistry Computing*, its class C and class A–B schemes) and their engine `validate_cc_quartet.py`.

- **A protein's vibrational network as a heat router** (engine CC5, part 1). A ligand switches which site receives the heat put in at an input residue: the catalytic site or a decoy. The phenomenon is allosteric energy transfer through a network of residues. The material is a protein with a binding pocket and its ligand, biodegradable and reusable.
- **Self-assembly whose product records the order of addition** (engine CC4, part 2). Two monomers A and B form one stoichiometry, A₂B₂, as either of two products: a cyclic catalyst R or a linear trap L. Which product forms depends on whether B was added together with A or after a delay. The phenomenon is a kinetic trap that holds a memory of the mixing history. The material is a pair of monomers that dimerise with each other and with themselves, consumed in each run.

### 6.2 Simulators

#### 6.2.1 `vibrational.hpp`: the heat router

- **Model.** Six unit masses with on-site pinning 0.6 and springs on seven edges. The ligand-free (apo) and ligand-bound (holo) spring constants are the engine's. Every residue is damped into its own Langevin bath.
- **Two routes to the steady heat currents.**
  - Caroli's transmission 𝒯_ab(ω) = 4ω²γ_aγ_b|G_ab|², integrated over frequency.
  - The Lyapunov equation for the stationary covariance, with the heat into bath b equal to γ_b(⟨p_b²⟩/m_b² − k_BT_b/m_b).
- **Noise.** Thermal noise, through the covariance only; no path is sampled.
- **Stands on.** calx's dense linear algebra and the domain's runtime.
- **Checks (6).**
  - Reciprocity of 𝒯.
  - The two routes agree, and the heat into all baths sums to zero.
  - The engine's conductances and ratios are reproduced with the engine's quadrature.
  - The engine's three claims hold with the exact integrals.
  - The second law holds.
  - The share of the input taken by the internal baths is reported.

#### 6.2.2 `assembly_history.hpp`: history-dependent assembly

- **Model.** The engine's network, A + B → AB (6), 2A → A₂ (1.5), 2B → B₂ (1.5), 2AB → R (3), A₂ + B₂ → L (3), as mass-action rate equations. The protocols are H1 (A and B together) and H2 (B added after a delay τ, 3 in the engine), each run for 40 time units after the last addition.
- **Integration.** Runge–Kutta in logarithmic time from each addition.
- **Closed forms.**
  - The monomers.
  - The limit of the simultaneous protocol, which is the branching ratio k_ab/(k_ab + 2k_aa).
  - The limit of the history curve. With k_aa = k_bb the monomers form a closed system and their ratio u = A/B obeys a separable equation. f(∞) is then an integral, which for the engine's constants is u₀(3 − u₀)/3 with u₀ = 1/(1 + 2k_aa τ). This reduction was derived here.
- **Small numbers.** The exact absorbing chain of physis::chemistry's kinetics, with N of each monomer in a volume N. The delay phase is a pure-death chain solved by calx's matrix exponential.
- **Noise.** Intrinsic noise, in the exact chain only.
- **Stands on.**
  - physis::chemistry: `kinetics`, its Markov chain and `absorption`.
  - morphe::arithmetic: rationals.
  - calx::linalg: `dense`, `expm`.
  - The domain's runtime.
- **Checks (8).**
  - Conservation.
  - The monomers' closed forms.
  - The engine's H1 and H2 values and its claim.
  - The engine's delay sweep, strictly decreasing.
  - The simultaneous limit 2/3, whatever the closures, approached as 1/t.
  - The history limit, by quadrature and by the rate equations, at r = 2 and r = 3.
  - The exact chain: P(ring) = 4/5 at N = 2 in rationals; 0.8e^{−4.5} after the delay; R + L = ⌊N/2⌋.
  - The exact chain at N = 16 lies within 1/N of the rate equations' limits.

### 6.3 Tasks Accepted

- **The heat router** accepts `function` and `phenomenon`. It is a two-way switch: the ligand is the input and the heat at the active site against the decoy is the output.
- **The assembly** accepts `function` and `phenomenon`. It is a one-bit memory of order: the delay is the input and the selectivity R/(R + L) is the output.

Neither has a lowering beyond setting its input. Neither substrate is claimed to beat digital hardware, so neither carries a wall-plug account.

### 6.4 What the Foundations Gained or Must Gain

Nothing new was needed for these two. A Riccati or incomplete-beta helper would let `history_limit` be written in closed form for every r; it is now a quadrature.

### 6.5 How the Engines' Claims Fared

- **CC5, part 1.**
  - The engine's numbers are reproduced: apo conductances 0.018532 and 0.155541, ratio 0.119148; holo 0.14391 and 0.015435, ratio 9.323593; contrast 78.252199.
  - With the exact integrals the ratios are 0.119146 and 9.323596 and the contrast is 78.253216, so the claims (apo ratio below 0.25, holo ratio above 5, contrast above 40) hold.
  - The engine's damping of 0.05 on residues 1 to 3 makes them baths too. They take 15.1% (apo) and 23.7% (holo) of the input heat, which the engine does not report.
- **CC4, part 2.**
  - The engine's figures are reproduced to its six decimals: H1 R = 0.329641, L = 0.157721, f = 0.676378; H2 f = 0.0953; the eight values of the sweep. Its claim f(H1) > 0.65 and f(H2) < 0.10 holds.
  - Its figures are read at t = 40, before completion; R + L there is 0.487, not 1/2.
  - The simultaneous selectivity tends to exactly 2/3, a branching ratio that does not depend on k_rc or k_li. The engine's 0.676 overshoots it by 0.0097, an O(1/t) lag of the trap.
  - After the engine's delay the limit is 0.0967 = 0.1 × 2.9/3.
  - At small numbers the history effect survives. With two of each monomer the ring forms with probability 4/5 together and 0.0089 after the delay.
  - At even N the exact selectivity together falls from 0.800 (N = 2) through 0.682924 (N = 6) to 0.665589 (N = 16). It passes below 2/3 between N = 12 and 14, so it does not approach the limit from one side. After the delay it is 0.057 to 0.109 for N = 4 to 16.
- **CC4, part 1** (the Wedderburn decomposition of the group algebra of D₃ ≅ S₃ and Burnside's counts of rings) is not a substrate. morphe's `algebra` holds group actions, character tables and group algebras with their Wedderburn blocks, so it was not reimplemented.

### 6.6 Not Built

- CC4 part 1, for the reason given in §5.
- A stochastic version of the vibrational network (sampled Langevin paths). The covariance gives the steady currents exactly.

### 6.7 References

Written from memory, to be checked.

- Rego, L. G. C. and Kirczenow, G. (1998). Quantized thermal conductance of dielectric quantum wires. *Physical Review Letters* 81, 232.
- Dhar, A. (2008). Heat transport in low-dimensional systems. *Advances in Physics* 57, 457.
- Leitner, D. M. (2008). Energy flow in proteins. *Annual Review of Physical Chemistry* 59, 233.
- Gillespie, D. T. (1977). Exact stochastic simulation of coupled chemical reactions. *Journal of Physical Chemistry* 81, 2340.
- Kurtz, T. G. (1972). The relationship between stochastic and deterministic models for chemical reactions. *Journal of Chemical Physics* 57, 2976.
