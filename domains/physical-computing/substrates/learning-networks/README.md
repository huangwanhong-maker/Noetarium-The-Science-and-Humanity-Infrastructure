# learning-networks: Networks that Learn by Local Rules

*Status: draft (2026-12-10): three simulators (27 checks), on physis's adaptive networks and contrastive learning (its decision 0030); proposed, awaiting review (ADR 0218).* Mode: learning, by the substrate's own rules (theory note §1.2, mode 4). Each element changes itself from what it alone sees in two states of the network, so no digital computer trains it. The family stands on physis: a resistor, flow or spring network at rest is the minimum of an energy, and the two methods of learning by contrasting equilibria are a general part of physis's `discretisation`.

**Done.** physis `discretisation/contrastive.hpp` (12 checks); `coupled_learning.hpp` (11), `flow_learning.hpp` (7), `spring_learning.hpp` (9). Every check passes, warning-free, each program in under 4 s.

*Remark.* The monograph *Emerging Computing for Climate Changes* does not treat learning networks; the family follows the domain's plan (ADR 0076), and none of its results answers a claim of the monograph.

## 1. The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| Resistor networks (Dillavou et al. 2022) | supervised learning by coupled learning, in hardware | copper and silicon metal (transistors or digital potentiometers), both critical raw materials; reusable |
| Flow networks | conductances learnt through the radii of tubes | silicone (PDMS) and water; reusable |
| Elastic networks (Rocks et al. 2017; Stern et al. 2021) | stiffnesses learnt; an allosteric response inverted | a silicone elastomer sheet; reusable |

## 2. The Simulators

### 2.1 Coupled Learning in a Resistor Network (`coupled_learning.hpp`)

- **Model.** Inputs are held at voltages; the network settles (the free state); the outputs are nudged a fraction η towards their targets and the network settles again (the clamped state). Each conductance changes by Δk_e = −(α/2η)[(ΔV_e^C)² − (ΔV_e^F)²] (Stern et al. 2021), clipped to the device's bounds. Conductances are in units of a declared k₀ = 1 mS.
- **Non-idealities, each switchable.** Bounds [k_min, k_max]; quantisation to a number of levels on a logarithmic scale; a Gaussian error σ in each measured squared voltage, from a calx keyed stream. The energy of training is k₀ Σ k ΔV² over both phases times a declared phase of 1 ms.
- **Stands on.** physis `ResistorLearningNetwork` (contrastive.hpp) and `kirchhoff.hpp`; calx `random`.
- **Checks (11).**
  - Series and parallel conductances are exact.
  - Realisability: a network with voltage inputs computes convex combinations of them, so a 1.2 V target from 0 and 1 V is not learnt (the cost stays at 0.0226 V²).
  - An allosteric task of four chosen voltages is learnt from 0.131 to 1.7e−19 V².
  - A realisable linear map: the held-out cost falls from 4.17e−3 to 1.0e−5 V², and the implied classifier's accuracy rises from 0.805 to 0.995. The training dissipates 28.1 mJ over 4000 steps.
  - Without noise η barely matters. With σ = 1e−3 V², η = 1 ends at 1.2e−5 against 4.6e−4 at η = 0.01, because the contrast's error is σ/(√2 η).
  - Bounds of [0.5, 2] k₀ cost nothing; bounds of [0.95, 1.05] k₀ raise the floor to 3.1e−3.
  - At 16 levels every step rounds away and nothing is learnt; at 4096 levels training ends at 2.7e−5.
  - Tellegen's theorem holds exactly; the materials are critical.

### 2.2 Coupled Learning in a Network of Tubes (`flow_learning.hpp`)

- **Model.** Hagen–Poiseuille tubes, k = πr⁴/(8μL), with water at μ = 1.0e−3 Pa s (declared) and pressures in Pa. The tube's degree of freedom is its radius. The rule is offered in two readings:
  - `conductance`: the radius is set so that k changes as the resistor rule says;
  - `radius`: each tube descends the same contrast in its own radius, Δr = −α_r (4k/r) × contrast.
- **Non-idealities.** Bounds on the radii (50 µm to 1 mm by default); no noise (the resistor network's applies alike). The free state's regime is reported: its power, the largest Reynolds number, and the largest laminar entrance length 0.06 Re d as a fraction of its tube.
- **Stands on.** contrastive.hpp and `coupled_learning.hpp`.
- **Checks (7).**
  - Doubling a radius multiplies k by 16, and tubes in series divide the pressure exactly.
  - The conductance reading reproduces the resistor network's trajectory, scaled by the Poiseuille factor, to 4.9e−15 relative. At a rate 10/3 times larger, a conductance reaches its bound and the two trajectories part, because their bounds differ.
  - The radius reading changes each conductance, to first order, by (4k/r)² α_r/α times the resistor rule's change (to 8.1e−6).
  - The radius reading learns an allosteric task of four pressures from a 100 Pa pair, from 1315 Pa² to 1.8e−17 of it.
  - After learning, Re = 20 and the entrance length is 0.048 of a tube; the flow dissipates 1.29 µW.
  - No critical raw material.

### 2.3 Learning in an Elastic Network (`spring_learning.hpp`)

- **Model.** Central-force springs in the plane, E = ½ Σ k_e (d_e − ℓ_e)², geometrically nonlinear. Lengths are in lattice spacings and stiffnesses in a reference k₀. Held nodes stay put, sources are displaced by the input, and the free nodes settle at the energy's minimum. The stiffnesses are learnt in two ways:
  - by equilibrium propagation (symmetric nudge β);
  - by coupled learning (clamp η).

  Both come from physis; the exact gradient comes from the equilibrium's adjoint. A triangular lattice is provided.
- **Non-idealities.** Stiffness bounds [0.05, 20] k₀; no noise.
- **Stands on.** physis `minimise_energy`, `equilibrium_propagation`, `coupled_learning`; calx `linalg` (Cholesky).
- **Checks (9).**
  - Two springs in series match the closed forms for displacement and energy (1.7e−16).
  - For small displacements on a 6 × 6 lattice, the outputs agree with a linear-elastic solve assembled in the check: the relative difference is 8.7e−5 at δ = 1e−3 and halves with δ (ratio 1.999).
  - The adjoint gradient matches central differences to 2.0e−8.
  - Equilibrium propagation's error is O(β) one-sided (ratio 1.98 on halving) and O(β²) symmetric (ratio 4.00).
  - The allosteric inversion: pulling the top source up by 0.05 draws two side nodes in by about 0.006; they are asked to move out by 0.015. Equilibrium propagation learns this to 8.2e−18 of the starting cost, driving 11 of 85 springs to the lower bound. Coupled learning reaches 1.4e−10, with 15 at the bound.
  - The learnt network's response in the linear limit is within 1.5% of the target.
  - No critical raw material.

## 3. Tasks and their Lowering

- **Learning** (all three simulators): inputs and outputs are placed on nodes (voltages, pressures or displacements). The schedule alternates a free and a clamped (or nudged) phase per example, then one local update.
- **Functions:** the static map once it is learnt (`accepts` = learning, function in every `describe()`).

## 4. What the Foundations Gained

- **physis `discretisation/contrastive.hpp`** (new, 12 checks).
  - Energy-based systems and their minimisation by Newton's method with a Levenberg shift and a line search.
  - Equilibrium propagation, one-sided and symmetric; coupled learning.
  - The resistor learning network with its free, clamped and nudged states, its adjoint gradient, and the weighted cost C_H that coupled learning descends as η → 0. The derivation is in the header and each step is a check.
  - While writing the spring network, the line search was found to stall above its tolerance. Where the energy no longer orders steps (every trial differs by rounding), a trial that fell by rounding was accepted however short. The full step is now judged by the gradient's norm there. The 12 checks and the two other learning programs still pass.
- **Still to gain:** nothing is required. The triangular lattice in `spring_learning.hpp` is general and could move to physis's `discretisation` beside other lattices if a second user appears.

## 5. Findings

- **Realisability.** A linear resistor network with voltage inputs computes only convex combinations of its inputs, whatever its conductances. Tasks must be chosen inside that set, or a rail and a ground added among the inputs.
- **Noise.** With noise in the measured squared voltages, a small nudge amplifies it as 1/η: a large nudge learns better (a cost 39 times lower at η = 1 than at 0.01 with σ = 1e−3 V²: 1.2e−5 against 4.6e−4). Without noise the nudge barely matters.
- **Device precision.** Coarse quantisation (16 levels from 0.05 to 20 k₀) stalls learning entirely, because every update is below a level. Precision in the stored conductance is the device's binding requirement.
- **Flow networks.** A flow network that changes its radii learns as a resistor network does: exactly, if each tube can set its radius to a chosen conductance; along another descent path, rescaled per tube by (4k/r)², if it descends in its own radius. Both learn; the Reynolds number stays far below transition at these pressures.
- **Elastic networks.** An elastic network learns to invert its natural response (side nodes moving out instead of in) by both rules. It does so mostly by driving some bonds to the lower bound, a pruning in effect, as allosteric design by bond removal does (Rocks et al. 2017).

## 6. Not Built, and the Plan of Simulators Still to Write

- **Simulators still to write.**
  - Equilibrium propagation as a separate device simulator for the resistor network. Its estimate already exists in physis (`ResistorLearningNetwork::equilibrium_contrast`, checked there), so a device header would add only bounds and noise.
  - Directed ageing (Pashine et al. 2019): no model of a material's ageing law was settled with enough certainty to write.
  - Networks of nonlinear elements (diodes, or transistors outside their linear range), which lift the convex-combination limit. The cubic resistor of contrastive.hpp's checks is a start.
  - Learning with transients: the settling time, parasitic capacitance and the energy of the update itself.
- **Self-learning memristive crossbars** belong to the [`memristive`](../memristive/) family and were not written here, as assigned.

## 7. References

All written from memory, to be checked.

- Dillavou, S., Stern, M., Liu, A. J. and Durian, D. J. (2022), Demonstration of decentralized physics-driven learning, *Physical Review Applied* 18, 014040.
- Laborieux, A., Ernoult, M., Scellier, B., Bengio, Y., Grollier, J. and Querlioz, D. (2021), Scaling equilibrium propagation to deep ConvNets by drastically reducing its gradient estimator bias, *Frontiers in Neuroscience* 15, 633674.
- Pashine, N., Hexner, D., Liu, A. J. and Nagel, S. R. (2019), Directed aging, memory, and nature's greed, *Science Advances* 5, eaax4215.
- Rocks, J. W., Pashine, N., Bischofberger, I., Goodrich, C. P., Liu, A. J. and Nagel, S. R. (2017), Designing allostery-inspired response in mechanical networks, *Proceedings of the National Academy of Sciences* 114, 2520–2525.
- Scellier, B. and Bengio, Y. (2017), Equilibrium propagation: bridging the gap between energy-based models and backpropagation, *Frontiers in Computational Neuroscience* 11, 24.
- Stern, M., Hexner, D., Rocks, J. W. and Liu, A. J. (2021), Supervised learning in physical networks: from machine learning to learning machines, *Physical Review X* 11, 021045.
- The laminar entrance length L_e/d ≈ 0.06 Re, as given in textbooks of fluid mechanics (for example F. M. White, *Fluid Mechanics*).
