# memristive: Memristors, Crossbars, Ionic Channels and Mott Switches

*Status: draft (2026-12-10): four simulators (44 checks); proposed, awaiting review (ADR 0218).* Modes: programmed, reservoir, learning. **Breadth:** networks of one kind of unit.

## 1. The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| Memristors (Chua 1971; Strukov et al. 2008) | pinched hysteresis; non-volatile memory of charge | TiO₂ between platinum electrodes (platinum group metals are critical raw materials); reusable |
| Crossbars of memristors (Ielmini and Wong 2018; the monograph's ch. 38 and 39) | matrix–vector products by Ohm's and Kirchhoff's laws, with wire drop, sneak paths, spread, drift, stuck cells and wear | HfO₂₋ₓ or TaOₓ cells (hafnium and tantalum are critical raw materials), copper lines, tungsten vias, CMOS periphery; reusable within its endurance |
| Conical nanofluidic channels (Kamsma et al. 2023; the monograph's ch. 38) | salt accumulation and depletion inside a charged cone: rectification and memory over the time salt diffuses along it | water, a salt, a track-etched polymer membrane, Ag/AgCl electrodes; none critical; reusable |
| Mott switches and oscillators: VO₂ (Pickett and Williams 2012; the monograph's ch. 37) | threshold switching, relaxation oscillation, locking; strong dependence on the ambient temperature near T_MIT ≈ 68 °C | vanadium (a critical raw material); reusable |

## 2. The Simulators

1. **The memristor** (`memristor.hpp`).
   - *Model.* The HP memristor (Strukov et al. 2008): M(w) = R_on w/D + R_off(1 − w/D), ẇ = (μ_v R_on/D) i f(w/D), with Joglekar and Wolf's window f(x) = 1 − (2x − 1)^{2p}. Defaults are Strukov et al.'s figure: R_on = 100 Ω, R_off = 16 kΩ, D = 10 nm, μ_v = 10⁻¹⁴ m² s⁻¹ V⁻¹. Beside it, the monograph's bounded law (ch. 38, EC6), ġ = αV(g_max − g)(g − g_min) − β(g − g₀), I = gV. It is kept only to hold the monograph's closed forms to it.
   - *Noise.* None (spread and drift are the crossbar's).
   - *Integrator.* Classical Runge–Kutta at a fixed step.
   - *Stands on.* `runtime`.
   - *Checks (8).*
     - M(q) = M(q₀) − kq with k = (R_off − R_on)μ_v R_on/D².
     - The flux φ = M(q₀)q − kq²/2.
     - The lobes' area (2/3)kI₀³/ω at ω and at 10ω: the collapse with frequency.
     - Joglekar's window keeps w in [0, D].
     - The bounded law's lobe area against the monograph's (2/3)αW₀V₀³ω/(ω² + β²).
     - Its net area against the monograph's 3π formula.
     - The V₀⁴ law.
2. **The crossbar** (`crossbar.hpp`).
   - *Model.* The tile as the monograph's resistor network (ch. 38, its definition of the crossbar operator with a parasitic wire graph): a segment r_w between crosspoints, rows driven at one end or both, columns at virtual ground at one end or both. It is solved exactly by physis's Kirchhoff solver.
   - *Closed forms derived beside it.*
     - The first-order IR drop of a uniform M × N tile at its worst column: single-sided r_wG[N(N + 1)/2 + (M + 1)(2M + 1)/6]; dual-sided (r_wG/2)[c(N + 1 − c) + (M + 1)(M + 2)/6], c = ⌊(N + 1)/2⌋.
     - The sneak path of a floating-line read.
   - *Signed weights.* By differential pairs W = γ(G⁺ − G⁻), with the ch. 39 neutralisation of stuck-at faults.
   - *Non-idealities, each switchable.*
     - Lognormal cycle-to-cycle spread (the monograph's ch. 39 law).
     - Power-law drift with a spread of exponents and ratiometric compensation.
     - Johnson noise at the virtual ground.
     - A b-bit ADC.
     - Weibull endurance (ch. 39), a worn cell sticking at g_max or g_min.
   - *Defaults.* g_max = 2.5 µS and r_w = 1.5 Ω are the monograph's ch. 39 design, and the read window of 20 ns its ch. 38 EC6 operating point. g_min = g_max/10 is declared.
   - *Stands on.* physis `discretisation` (Kirchhoff), calx `random`, `runtime`; the check also uses `computer/wallplug.hpp`.
   - *Checks (20).*
     - The wire error is first order in r_w.
     - The single- and dual-sided first-order coefficients on uniform 6 × 9 and 11 × 11 tiles, against the closed forms to 10⁻⁶ by Richardson extrapolation.
     - The monograph's dual-sided bound at N = 11 and N = 128.
     - Random tiles within its single-sided bound.
     - The sneak-path closed form.
     - Tellegen's theorem and Kirchhoff's current law on the solution.
     - The absorbed share of stuck-at faults for symmetric, skewed and pruned weights.
     - Unrecoverable weights after Weibull wear against p_hard.
     - The characteristic life's scaling.
     - The moments of lognormal spread.
     - The monograph's 27.6 % drift.
     - The mean drift factor over spread exponents.
     - Exact ratiometric compensation.
     - The Johnson variance.
     - The ADC's error bound and mean square.
3. **The conical ionic channel** (`ionic_memristor.hpp`).
   - *Model.* Cross-section-averaged Teorell–Meyer–Sievers transport in a cone with a fixed wall charge. The fixed charge per volume is X(x) = −2Σ/(F R(x)), with Donnan equilibrium at both mouths and local electroneutrality.
     - The current: I = F D (V/V_T − E_d)/∫dx/(A n), with E_d = ∫X′(1/n − 1/n_eq)dx and n_eq = √(X² + 4c_b²).
     - The salt balance: ∂(A n)/∂t = −∂ₓ{A[−D n′ + (X/n)(I/(F A) + D X′)]}.

     Both are derived in the header from the ions' electrochemical potentials. This is the least model of the monograph's Kamsma mechanism.
   - *Numerics.* Finite volumes, with exact frustum volumes and central faces, stepped by the linearly implicit Euler method.
   - *Defaults (declared, illustrative).* L = 10 µm, R_b = 200 nm, R_t = 50 nm, D = 1.5 × 10⁻⁹ m² s⁻¹, c_b = 1 mM, Σ = −0.02 C m⁻².
   - *Noise.* None in the model; the noise-limited read is computed in the check.
   - *Stands on.* calx `quadrature` and `solvers`, physis `units`, `runtime`.
   - *Checks (9).*
     - An uncharged cone is Ohmic with G₀ = 2F²Dc_bπR_bR_t/(RTL), exactly.
     - An uncharged cylinder relaxes at Dπ²/L².
     - The instantaneous conductance at equilibrium against Gauss–Kronrod quadrature of ∫dx/(A n_eq).
     - With X′ = 0 the salt never leaves equilibrium (no memory, exact).
     - The steady currents at ±0.5 V against shooting on the steady ODE, an independent method.
     - The steady error is second order in the grid.
     - The cone rectifies.
     - The loops peak near ω L²/(12D) = 1 and collapse at both ends.
     - The current at V = 0 is not zero while the salt is polarised.
4. **The Mott oscillator** (`mott_oscillator.hpp`).
   - *Model.* A threshold switch (R_off until V_th, R_on until V_hold) across C, charged through R_s.
     - The period and the energy per cycle are in closed form; the switch oscillates exactly when V∞,on < V_hold < V_th < V∞,off.
     - The electrothermal switch (C_th Ṫ = V²/R − (T − T_amb)/R_th, changing phase at T_MIT on heating and T_MIT − ΔT on cooling) gives the thresholds of the quasi-static heat balance, V_th = √((T_MIT − T_amb)R_off/R_th) and V_hold = √((T_MIT − ΔT − T_amb)R_on/R_th).
     - The clock stops above T_amb* = T_MIT − ΔT − V∞,on² R_th/R_on.
     - Two oscillators coupled by a capacitor or a resistor.
   - *Defaults (declared, illustrative).* R_on = 1 kΩ, R_off = 100 kΩ, R_s = 50 kΩ, C = 100 pF, V_s = 2 V, ΔT = 5 K, R_th = 4 × 10⁶ K/W; T_MIT = 341.15 K is the monograph's.
   - *Integrator.* Runge–Kutta, with each switching instant located by bisection.
   - *Noise.* None.
   - *Stands on.* `runtime`.
   - *Checks (7).*
     - The simulated period equals the closed form.
     - The energy per cycle equals the closed form.
     - The electrothermal period's error is first order in τ_th.
     - Extrapolated to τ_th → 0, the electrothermal period meets the closed form.
     - The clock runs half a kelvin below T_amb* and latches half a kelvin above it.
     - Capacitive coupling locks in anti-phase.
     - Resistive coupling locks in phase.

Every simulator is a `runtime::Backend` (the crossbar as `CrossbarBackend`, the Mott switch as `MottBackend`). The exception is the memristor, whose target description stands alone.

## 3. Tasks and their Lowering

- **Functions** (the crossbar): matrix–vector products, a matrix programmed into conductances with differential pairs for signs, outputs read through an ADC.
- **Filters** (the memristor and the ionic channel, whose fading memory of the voltage over L²/(12D) is a reservoir's).
- **Phenomena and flows** (the Mott oscillator: a clock, locking between oscillators).
- **Learning:** updates in place on the crossbar, planned (§6).

## 4. What the Foundations Gained and Must Gain

- Nothing new was needed. physis `discretisation` (Kirchhoff networks) carries the crossbar; calx `quadrature` and `solvers` carry the ionic channel's quadrature and shooting. The reserved `physis/electromagnetism/circuits.hpp` was not written: the Kirchhoff solver sufficed.
- For the plan's Mott element at the edge of chaos: physis `dynamics`, Lyapunov spectra (written).

## 5. The Monograph's Claims and how they Fared

- **The bounded memristor (ch. 38).**
  - Its closed forms hold. In the small-signal regime the lobe area agrees within 1.6 % (the bound is 10ε² = 0.027), the net area within 2.2 × 10⁻⁴, and the V₀⁴ law holds.
  - EC6's own case (V₀ = 0.8, ω = 2π) lies outside that regime (ε = 0.65), so the closed forms do not describe it.
  - There, Runge–Kutta gives a net area on the second cycle of 0.002293, against EC6's 0.002731 by Euler's method: the engine's figure carries about 19 % integration error.
- **IR drop (ch. 38, its theorem on the perturbation bound).**
  - The single-sided bound holds. The exact first-order coefficient is (N + 1)(5N + 1)/6, about 5N²/6, against the bound's N(N + 1)/(1 − η). On random tiles the error reached 0.21 of the bound.
  - The dual-sided bound N²/4 fails at first order for N ≤ 12, the coefficient being (N + 1)(5N + 7)/24 for odd N (31 against 30.25 at N = 11, held to the Kirchhoff solution). It holds from N = 13; at N = 128 the coefficient is 3477.5 against 4096.
  - The "exact factor of four" between single- and dual-sided drive holds only as N → ∞: it is 3.96 at N = 128.
  - The ch. 39 design (N = 128, 1.5 Ω, 2.5 µS) has a first-order error of 1.30 %, within its bound of 1.54 %.
  - The ch. 38 table's EC6 tile (N = 256, R_on = 640 kΩ) has 3.23 % against the table's 3.84 %.
- **Stuck-at neutralisation (ch. 39).**
  - The "exactly 50 %" is (1 + P(W = 0))/2 in general. It is one half for weights with no atom at zero, whatever the law of their sign: 0.4994 and 0.4999 in Monte Carlo. Pruned weights with 30 % zeros give 0.6493.
  - p_hard = p_f holds for continuous weights: after Weibull wear, 0.01019 against 0.01.
- **Weibull endurance (ch. 39).** p_f = 0.01 at k = 1.5 falls at 0.04657 N₆₃, the monograph's 0.046. The read-to-write reuse N_r^min(6) = 1.33 × 10⁴ follows from its stated figures.
- **Drift (ch. 39).**
  - The 27.6 % loss over 10⁷ s at ν = 0.02 is 27.56 %.
  - Ratiometric compensation is exact for a homogeneous exponent; a spread of exponents leaves exp(σ²L²/2) in the mean.
- **The HBM3 advantage (EC6, ch. 38: 25/0.18 = 138.9).**
  - On the monograph's own declared terms the wall-plug account gives 138.9.
  - Every figure is declared (none is measured or computed): the core's share is 0.139.
  - Four boundaries are missing: memory/IO for activations, drive, cooling and consumables.
  - Per weight written (12 pulses of 10 pJ) the tile overtakes HBM3 beyond 4.83 MACs (a crossover of the monograph's kind, `beyond`).
- **The ionic channel (ch. 38).**
  - The Kamsma time L²/(12D) is the right scale. The loops' area is largest between ω τ_diff = 1 and 2, and collapses at 0.01 and 100. The cone's salt relaxes as L²/(10.68 D), between Kamsma's 12 and a uniform channel's π².
  - The slit law's "I_diff = 0 at V = 0 for symmetric reservoirs" holds only at equilibrium. While the salt is polarised the diffusion potential drives a current at V = 0: 6.3 × 10⁻³ of the peak at ω τ_diff = 1, a thousand times the grid's floor. The loop is nearly, not exactly, pinched.
  - Memory needs a gradient of fixed charge: with X′ = 0 the channel has none.
  - One pore of the declared size conducts 9.0 × 10⁻¹¹ S. Reading it to b bits against its Johnson noise costs 24 k_B T 4^b whatever its conductance: the monograph's ch. 38 precision bound with η_per = 1. It takes 1.1 × 10⁻⁴ s at 6 bits and 0.2 V.
  - EC6's 20 ns read at 2.5 µS needs about 2.8 × 10⁴ such pores in parallel.
- **VO₂ oscillators (ch. 37).**
  - At the declared values the clock runs at 199 kHz and 54 µW, within the tabled 0.1–10 MHz and above the tabled 2–30 µW.
  - Its frequency moves by 2.6 % per kelvin at 25 °C (2.75 % at 40 °C, where it runs 48 % faster), which bears out the warning of acute ambient sensitivity.
  - It stops (latches metallic) only above 56.85 °C ambient at these values.
- **Ch. 40's crossover table.** The twelve-workload table of EC14 rests on declared kernel gains (η_ion = 138.9) and overheads; nothing in it is a simulator's output. Its Amdahl law is an identity of the definition.

## 6. What was not Built, and Why

- **The phase-change memory** (the plan's item 5: JMAK crystallisation, R ∝ t^ν drift). No text of the monograph or the manuscripts describes a chalcogenide memory. The monograph's only phase change is a paraffin latch under Stefan's law, a thermal substrate of another family. The power-law drift it would show is the crossbar's.
- **The Mott element at the edge of chaos** (Kumar, Strachan and Williams 2017; the plan's item 4). It is not described by the texts; kept as a plan.
- **The VCM filament** (ch. 38: Mott–Gurney vacancy drift with Soret transport and Joule heating). It needs an axisymmetric electrothermal PDE beyond a least model; the crossbar takes its cells as conductances.
- **The Robin–Bocquet slit and the Xiong polyelectrolyte channel** (ch. 38). They need Bjerrum pairing, electro-osmosis and swelling laws. The cone carries the Kamsma mechanism alone.
- **Three-dimensional thermal crosstalk and write disturb** (ch. 39). These are not modelled.
- **Learning in place on the crossbar.** Not built.
- **The field-theoretic homomorphisms of ch. 39** (MSRJD actions, the Fock space of defects). They are statements about a formalism, not substrates to simulate.

## 7. References

Written from memory, to be checked.

- Avrami, M. (1939), Kinetics of phase change. I. General theory, *Journal of Chemical Physics* 7, 1103–1112.
- Chua, L. O. (1971), Memristor—the missing circuit element, *IEEE Transactions on Circuit Theory* 18, 507–519.
- Chua, L. (2014), If it's pinched it's a memristor, *Semiconductor Science and Technology* 29, 104001.
- Ielmini, D. and Wong, H.-S. P. (2018), In-memory computing with resistive switching devices, *Nature Electronics* 1, 333–343.
- Joglekar, Y. N. and Wolf, S. J. (2009), The elusive memristor: properties of basic electrical circuits, *European Journal of Physics* 30, 661–675.
- Kamsma, T. M., Boon, W. Q., ter Rele, T., Spitoni, C. and van Roij, R. (2023), Iontronic neuromorphic signaling with conical microfluidic memristors, *Physical Review Letters* 130, 268401.
- Kumar, S., Strachan, J. P. and Williams, R. S. (2017), Chaotic dynamics in nanoscale NbO₂ Mott memristors for analogue computing, *Nature* 548, 318–321.
- Le Gallo, M. and Sebastian, A. (2020), An overview of phase-change memory device physics, *Journal of Physics D* 53, 213002.
- Pickett, M. D. and Williams, R. S. (2012), Sub-100 fJ and sub-nanosecond thermally driven threshold switching in niobium oxide crosspoint nanodevices, *Nanotechnology* 23, 215202.
- Strukov, D. B., Snider, G. S., Stewart, D. R. and Williams, R. S. (2008), The missing memristor found, *Nature* 453, 80–83.
- Teorell, T. (1935), An attempt to formulate a quantitative theory of membrane permeability, *Proceedings of the Society for Experimental Biology and Medicine* 33, 282–285; Meyer, K. H. and Sievers, J.-F. (1936), La perméabilité des membranes I, *Helvetica Chimica Acta* 19, 649–664.
