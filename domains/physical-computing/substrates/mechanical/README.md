# mechanical: Bistable Cells, Phononic Lattices, Elastic Reservoirs and Metronomes

*Status: draft (2026-12-10): eight simulators (88 checks), on two new headers of physis (its decision 0030); proposed, awaiting review (ADR 0218).*

This family covers the mechanical part of the monograph's Class IV (*Emerging Computing for Climate Changes*, ch25
origami and bistable logic, ch26 phononic waveguides and elastic reservoirs, ch29 fatigue and energy crossovers,
with the suite EC4) and the stochastic resonance of its EC17, Part E (ch80). The soft matter of the same class
(ch27 active nematics, ch28 hydrogels) is in [`soft-matter`](../soft-matter/). Its namespace is
`physical_computing::mechanical`, its headers are in `include/physical_computing/mechanical/` and its checks are in
`tests/`. Modes: programmed, reservoir, analogue.

## 1. The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| Bistable cells: origami creases, snapping beams, hysterons (Bertoldi et al. 2017; Kwakernaak and van Hecke 2023) | non-volatile bits, gates, counting, a clocked shift register, signals carried by transition waves | polymers (thermoplastic polyurethane), silicone, spring steel; reusable, worn by fatigue |
| Phononic lattices (Liu et al. 2000; the SSH chain; valley-Hall honeycombs) | stop bands, protected wall modes, kink channels | steel, aluminium, resonators on springs; reusable |
| Elastic reservoirs (Hauser et al. 2011; Nakajima et al. 2013) | fading memory of a force read out linearly | masses on nonlinear springs, silicone; reusable |
| Metronomes on a platform (Pantaleone 2002) | synchronisation in and out of phase | wood, steel, springs; reusable |
| A bistable element in noise (Benzi et al. 1981) | stochastic resonance | a snapping beam; reusable |
| Granular media (Frette et al. 1996) | avalanches, criticality in rice piles | sand, rice (planned, §6) |

## 2. The Simulators

### 2.1 hysterons

**Model.** Two assemblies of bistable elements, quasistatic:
- a parallel bank of hysterons (Preisach 1935; Mayergoyz 1991), each a spring with a switched rest length, on
  physis `statistical_mechanics/hysteresis.hpp`;
- a series chain of bistable springs whose force is shared (Puglisi and Truskinovsky 2000), and interacting
  designs that count and toggle, after van Hecke 2021.

**Noise.** None in the dynamics; parameters perturbed by calx's keyed streams to test robustness.

**Checks (12).** The bank's force against its elements followed alone; return-point memory, exactly; the loop area
in closed form; the chain's states are equilibria inside every element's branch; N identical elements snap one at
a time, each dropping the force by a/C; the cycle's work in closed form; a chain with f_up − f_down < a/C refused;
the declared counter reads 0 to 3 cycles as 000, 001, 100, 110, and the toggle has period 2, both reproduced by an
independent field-stepping method; both designs survive 200 perturbations of every parameter by 10⁻³.

### 2.2 snap_latch

**Model.** ch25's quartic cell U = −k₂q²/2 + k₄q⁴/4 with EC4's k₂ = 4.2 N/m and k₄ = 8.5 N/m³ at L₀ = 1 cm,
moved by m q̈ + γ q̇ + U′ = F (Runge–Kutta); cells coupled by J into gates (ch25's condition J q_eq > F_c(k₂ − 2J));
a three-phase register with clocked k₂; Kramers's retention; ch29's break-even rate on the wall-plug account
(`computer/wallplug.hpp`).

**Noise.** None in the dynamics; thermal retention by Kramers's closed forms; the register's bits from a keyed
stream.

**Checks (18).** EC4's q_eq, ΔU, F_c and E_sw to its six decimals; the barrier law (32√6/81)ΔU ε^{3/2} and its
error of order ε; a dead load cycled between ∓1.5F_c dissipates 6ΔU L₀ (underdamped and overdamped); through a
spring of k₂/2 the closed-form loss, through a stiff spring almost none; Kramers's limits without and with high
friction; NAND, NOR, AND and OR at 1.05 J* and NAND's failure at 0.95 J*; the register carries 12 random bits and
its clocks' work more than halves when the slots double; the break-even rate 0.625 Hz at ch29's example, the
wall-plug ratio equal to the closed form, and no boundary of the account missing.

### 2.3 stochastic_resonance

**Model.** EC17's overdamped double well dx = (x − x³ + A cos ωτ)dτ + √(2D) dW (Benzi et al. 1981; Gammaitoni et
al. 1998), with Kramers's rate, the exact mean first-passage time (Gardiner 2009), the periodically forced
Fokker–Planck equation (Scharfetter–Gummel fluxes, Crank–Nicolson, calx band LU), McNamara and Wiesenfeld's
two-state theory, and EC17's kind of spectral SNR done on whole periods (calx's FFT).

**Noise.** Euler–Maruyama with calx's keyed streams.

**Checks (9).** Kramers against the exact passage time, the error of first order in D; 1000 simulated passages
against the exact mean; the unforced Fokker–Planck law is Boltzmann's to O(h²); at EC17's drive (A = 0.22,
f = 0.025) the Fokker–Planck periodic state and 160 Langevin realisations agree; at small drive the two-state
amplitude within 5% and its peak where ΔUω² = D(4r² + ω²), not where r_K = 2f; ΔU/D = ΔU_phys/k_BT.

### 2.4 transition_waves

**Model.** Chains and junctions of bistable cells with on-site potential of tilt α and nearest-neighbour springs
k, damped and with or without inertia (Nadkarni et al. 2016), by Runge–Kutta on physis `dynamics`, with the
dissipation integrated alongside.

**Noise.** None.

**Checks (10).** With inertia the front moves at McLaughlin and Scott's speed and releases ΔV = β(1 − 2α)/12 per
cell; the energy balance to 10⁻⁶; the smallest clamp that launches a front against the continuum's u* (k = 16;
larger error at k = 4); the fan-out's critical tilt α_c, where ΔV/V(α) = 3, within 10⁻³; a two-input junction is OR
at α_c − 0.03 and AND at α_c + 0.03 (all rows); a linear chain holds a clamp only as sinh(κ(N − 1 − i))/sinh(κ(N − 1))
(10⁻¹⁰), while the bistable chain carries it to the far end.

### 2.5 phononic

**Model.** On physis `mechanics/lattices.hpp`: a locally resonant chain (ch26's resonator k_r = 490 N/m on
m₀ = 0.125 kg); the two-spring SSH chain with a wall, with chiral and mass disorder; a valley-Hall honeycomb of
masses, its valley Berry fluxes on half the zone and a ribbon with and without a domain wall.

**Noise.** Disorder from calx's keyed streams.

**Checks (12).** f₀ = 9.96 Hz; the stop band's decay e^{−κ} per cell (10⁻⁸) and its transmission; the pass band
transmits; the SSH wall mode at √(d/m) (10⁻¹²) decaying as −k₁/k₂; unmoved by ±20% chiral disorder, moved by ±5%
mass disorder; the valley fluxes differ by 1 within the contrast at contrasts 0.02 and 0.16; with a wall, modes in
the bulk gap localised at it span the gap; without a wall none lies in the middle.

### 2.6 elastic_reservoir

**Model.** ch26's reduced modal equation M q̈ + Γ q̇ + K q + ∇V_nl(q) = B u(t), with anharmonic on-site and quartic
coupling terms, 20 nodes, read out linearly from 2N = 40 signals (after Hauser et al. 2011), by Runge–Kutta on
physis `dynamics`; readouts, NRMSE, NARMA-10 and memory capacity from `tyche::learning`, beside the linear twin and
a tapped delay line.

**Noise.** None in the dynamics; input gains and inputs from keyed streams.

**Checks (10).** The integrator against a damped oscillator's exact response (10⁻⁷); Jaeger's bound for the twin;
with an even potential no linear readout reaches u²_{t−1} (NRMSE ≥ 0.98), while α = 0.5 does (below 0.9); echo
states when monostable (10⁻⁹) and their failure when bistable; the overdamped node forgets at γ − √(γ² − λ₀).

### 2.7 metronomes

**Model.** N pendula with Pantaleone's van der Pol escapement on a rolling platform, the Lagrangian's
accelerations solved by the Schur complement, Runge–Kutta on physis `dynamics`; declared desk-metronome parameters
(m = 0.05 kg, r = 0.05 m, I = 2.5e−4 kg m², platform 0.2 kg, θ₀ = 0.02 rad, μ = 0.05ω₀).

**Noise.** None.

**Checks (9).** The limit cycle of amplitude 2θ₀ on a fixed base; energy (no escapement or friction) and momentum
(friction-free platform) conserved to 10⁻⁹; in-phase locking at ω_in and anti-phase at ω₀ with the platform still
(10⁻³); both states attract; friction on a light platform selects anti-phase.

### 2.8 fatigue

**Model.** ch29's wear of a bistable hinge: Paris and Erdogan's crack growth da/dN = C(YΔσ√(πa))^m, the snap
threshold's retention (1 − a/h)⁴ with k₂ ∝ (1 − a/h)³ and k₄ ∝ (1 − a/h), creep as a linear factor, Palmgren and
Miner's sum, and Basquin's and Coffin and Manson's strain-life law (declared constants within the chapter's ranges).

**Noise.** None.

**Checks (8).** The retention law at five depths (10⁻¹³); the logic depth a/h = 0.05426 at 80%; creep linear; Paris
in closed form against Runge–Kutta (10⁻⁹); Miner exact for blocks in either order (10⁻¹²); ch29's Miner bound fails
at the end of life, and its criterion ends the life at D = 0.154; the transition life 2N_t in closed form.

## 3. Tasks Accepted and their Lowering

- **Functions:** gates and the register (`snap_latch`), counting and toggling (`hysterons`), OR and AND on a
  junction (`transition_waves`), each read from the cells' states.
- **Filters:** the elastic reservoir, read out by `tyche::learning`; the phononic stop band.
- **Phenomena:** stochastic resonance, synchronisation, protected wall modes, fatigue.

Every header gives a `runtime::TargetDescription` with its inputs, outputs, materials and limits.

## 4. What the Foundations Gained and Must Gain

- **Gained:** physis `mechanics/lattices.hpp` (dynamical matrices, Berry fluxes, finite assemblies and their
  response, resonant chains and negative effective mass, bistable chains and the kink speed);
  `statistical_mechanics/hysteresis.hpp` (hysterons, Preisach banks, return-point memory); `continuum/nematic.hpp`
  (for `soft-matter`).
- **Must gain:** sandpiles and the Oslo model in physis `statistical_mechanics` (for granular media); flexural plates
  in physis `continuum` (for ch26's plate gap and corner transmission).

## 5. How the Monograph's Claims Fared

- **Supported:**
  - EC4's latch figures, the barrier law 32√6/81 and Kramers's retention (ch25);
  - ch26's resonator frequency 9.96 Hz; a stop band decays exactly as the local-resonance law says;
  - ch29's retention (1 − a/h)⁴, its logic depth 0.05426, the Paris lifetime and its break-even rate 0.625 Hz
    (10 mW idle against 16 mJ an event; with the latch's own dead-load loss of 15.56 mJ it is 0.6425 Hz).
- **Not supported:**
  - ch25's switching energy E_sw = 7.9878 mJ is not the work of any loading path. A dead load dissipates 3ΔU L₀ =
    15.5647 mJ per snap, 1.9486 times E_sw, so the Landauer ratio is 5.42e18, not 2.78e18 (`QuarticWell`'s
    `dead_load_snap_dissipation`). Through a spring stiffer than k₂ the snap dissipates almost nothing.
  - Clocked switching tends to no dissipation as it slows. The register's clock work per bit and stage is 0.171,
    0.077, 0.030 and 0.0093 (× L₀ J) at slots of 15, 30, 60 and 120, against 3ΔU = 1.556 (× L₀ J) per dead-load
    snap (`ShiftRegister::clock_work` over 12 bits and 6 stages).
  - EC17's optimum D* = 0.40 and its "+47 dB" are not reproduced. The response amplitude peaks at D ≈ 0.16 to 0.18.
    The spectral SNR peaks broadly at about 13 dB (a ratio of 20.5 at D = 0.20) for D from 0.14 to 0.22, against
    11.1 dB at D = 0.40 (`spectral_snr`, 48 realisations of 32 periods, Δτ = 0.01, sampled every 0.5). EC17's figure fits an
    artefact of a single realisation, bin leakage and its noise floor.
  - ch26's contraction rate μ_el = (2γ√λ₀ − Δλ)/(2√λ₀ + 2γ) fails for heavy damping. An overdamped node forgets at
    0.1716 s⁻¹ against μ_el = 0.75 s⁻¹.
  - The elastic reservoir does not beat its linear twin. Its memory capacity is 8.79 against the twin's 19.30
    (2N = 40). On NARMA-10 the held-out NRMSE is 0.722 for the reservoir, 0.715 for the twin and 0.373 for a
    20-tap delay line, a gain of 0.517.
  - ch26's topological protection of the SSH wall mode is the chiral symmetry's. It survives 20% spring disorder
    exactly; 5% mass disorder moves it by about −1.1%.
  - At ch26's contrast 0.16 the valley fluxes differ by 0.852, not 1. The difference is 0.981 at contrast 0.02.
  - Without a wall, gap modes still exist on a ribbon's free zigzag edges.
  - ch29's Palmgren–Miner bound (1 − a/h)⁴ ≤ (1 − D)^{4/m} is false. It fails from D = 3.01e−3 (m = 3,
    a₀ = 10⁻³h), because cracks spend most of their life shallow. Its criterion ends the life at D = 0.154, where
    the hinge still retains 0.9947 of its threshold.
- **Found, not claimed:**
  - A junction computes OR below α_c = 0.37318 and AND above it, so a front fans out only below α_c.
  - A linear chain carries a held displacement only as e^{−κ} per site.
  - On a friction-free platform both in-phase and anti-phase locking attract; friction (c = 0.5 kg/s on 0.2 kg)
    selects anti-phase.
  - The hysteron counter and toggle keep their sequences in 328 and 405 of 500 trials under perturbations of 10⁻²
    (all 200 at 10⁻³).

## 6. What Was Not Built, and Why

- **ch25's origami and kirigami mechanics and crease grammars.** There is one soft coordinate per cell, with no
  shell or crease mechanics: that needs a law the foundations lack.
- **ch26's flexural plate gap [7.14, 9.66] Hz and its corner transmission above 90%.** The lattices are scalar,
  with no plate and no bends: that needs flexural plates in physis.
- **ch29's life-cycle assessment and passive climate actuators** (bimorphs, shelters). These are not computing
  substrates in the sense of ADR 0076; LCA belongs to industrial ecology.
- **Granular media.** These need sandpiles in physis and are not in the monograph's Class IV.
- **Metronome chimeras** (Martens et al. 2013). They need two coupled platforms; not built, for time.
- **A moving soft body** (Hauser et al.'s arm). The lumped reservoir stands in for it.

## 7. The Plan of Simulators Not Yet Written

1. **Granular media.** The abelian sandpile and the Oslo model (physis `statistical_mechanics`), the rice pile's
   random thresholds. Checks: the recurrent configurations number the spanning trees, the determinant of the
   reduced Laplacian (Dhar 1990), exactly; the Oslo model's avalanche-size exponent near 1.55 (Christensen et al.
   1996). Experimental landscapes come later, after geography.
2. **Chimeras.** Two platforms of metronomes coupled by a spring (Martens et al. 2013), qualitatively.
3. **A flexural phononic plate.** The valley-Hall plate of ch26 with its corners, once physis has plates.

## 8. References

All written from memory, to be checked.

- Bertoldi et al. (2017); Kwakernaak and van Hecke (2023); Martens et al. (2013); Hauser et al. (2011); Nakajima et
  al. (2013); Frette et al. (1996): in the theory note.
- Basquin, O. H. (1910), The exponential law of endurance tests, *Proceedings of the ASTM* 10, 625–630.
- Benzi, R., Sutera, A. and Vulpiani, A. (1981), The mechanism of stochastic resonance, *Journal of Physics A* 14,
  L453–L457.
- Christensen, K., Corral, Á., Frette, V., Feder, J. and Jøssang, T. (1996), Tracer dispersion in a self-organized
  critical system, *Physical Review Letters* 77, 107–110.
- Coffin, L. F. (1954), A study of the effects of cyclic thermal stresses on a ductile metal, *Transactions of the
  ASME* 76, 931–950.
- Dhar, D. (1990), Self-organized critical state of sandpile automaton models, *Physical Review Letters* 64,
  1613–1616.
- Gammaitoni, L., Hänggi, P., Jung, P. and Marchesoni, F. (1998), Stochastic resonance, *Reviews of Modern
  Physics* 70, 223–287.
- Gardiner, C. W. (2009), *Stochastic Methods*, 4th edition, Springer.
- Hänggi, P., Talkner, P. and Borkovec, M. (1990), Reaction-rate theory: fifty years after Kramers, *Reviews of
  Modern Physics* 62, 251–341.
- Jaeger, H. (2002), Short term memory in echo state networks, GMD Report 152.
- Kloeden, P. E. and Platen, E. (1992), *Numerical Solution of Stochastic Differential Equations*, Springer.
- Kramers, H. A. (1940), Brownian motion in a field of force and the diffusion model of chemical reactions,
  *Physica* 7, 284–304.
- Liu, Z., Zhang, X., Mao, Y., Zhu, Y. Y., Yang, Z., Chan, C. T. and Sheng, P. (2000), Locally resonant sonic
  materials, *Science* 289, 1734–1736.
- Manson, S. S. (1953), Behavior of materials under conditions of thermal stress, NACA Technical Note 2933.
- Mayergoyz, I. D. (1991), *Mathematical Models of Hysteresis*, Springer.
- McLaughlin, D. W. and Scott, A. C. (1978), Perturbation analysis of fluxon dynamics, *Physical Review A* 18,
  1652–1680.
- McNamara, B. and Wiesenfeld, K. (1989), Theory of stochastic resonance, *Physical Review A* 39, 4854–4869.
- Miner, M. A. (1945), Cumulative damage in fatigue, *Journal of Applied Mechanics* 12, A159–A164.
- Nadkarni, N., Arrieta, A. F., Chong, C., Kochmann, D. M. and Daraio, C. (2016), Unidirectional transition waves
  in bistable lattices, *Physical Review Letters* 116, 244501.
- Pantaleone, J. (2002), Synchronization of metronomes, *American Journal of Physics* 70, 992–1000.
- Paris, P. and Erdogan, F. (1963), A critical analysis of crack propagation laws, *Journal of Basic Engineering*
  85, 528–533.
- Preisach, F. (1935), Über die magnetische Nachwirkung, *Zeitschrift für Physik* 94, 277–302.
- Puglisi, G. and Truskinovsky, L. (2000), Mechanics of a discrete chain with bi-stable elements, *Journal of the
  Mechanics and Physics of Solids* 48, 1–27.
- Su, W. P., Schrieffer, J. R. and Heeger, A. J. (1979), Solitons in polyacetylene, *Physical Review Letters* 42,
  1698–1701.
- van Hecke, M. (2021), Profusion of transition pathways for interacting hysterons, *Physical Review E* 104,
  054608.
