# thermal: Heat as a Computer, from Diodes and Latches to the Walls that Bound Them

*Status: draft (2026-12-10): seven simulators (69 checks), on three new headers of physis (its decision 0030); proposed, awaiting review (ADR 0218).*

This family covers the monograph's Class II, thermal and heat-phenomenon computing (*Emerging Computing for Climate
Changes*, ch12 to ch17, and its verification suite EC1). Its namespace is `physical_computing::thermal`, its headers
are in `include/physical_computing/thermal/` and its checks are in `tests/`.

## 1. The Substrates

Heat computes when a temperature or a heat current is the state, and when the laws that move heat are nonlinear
enough to switch, hold or mix it. The family holds six substrates:

- **Phonons in a lattice.** These give the rectifying junction and its harmonic counterpart. The material is a
  crystalline chain with two segments of different pinning.
- **Bulk conductors.** These are bars whose conductivity changes with temperature. They rectify, but they never
  amplify.
- **Phase-change material.** This is a paraffin cell whose melted depth is a bit (170 J/cm³ of latent heat).
- **Heat waves.** Cattaneo–Vernotte waveguides in silicon carry fronts at about 1,480 m/s, and pulses meet on
  junctions.
- **Sky-facing radiative panels.** Their emissivity switches through vanadium dioxide's transition, on aluminium
  and silica, and they reject heat through the atmospheric window.
- **Networks of thermal masses.** They sit across a waste-heat stream and cool to the sky, and their nonlinear
  bridges make them a candidate reservoir.

The family also holds the bounds every such computer obeys: the Fourier bandwidth wall, the capacity of a
diffusive channel, the TUR floor of a heat packet, the thermal Landauer bound, and the wall-plug account against a
digital controller.

## 2. The Simulators

### 2.1 thermal_diode

**Model.** Two models, each with its source:

- the lattice: Li, Wang and Casati's two Frenkel–Kontorova segments between Langevin baths, integrated by BAOAB on
  physis's heat chains, at 16 + 16 sites in lattice units;
- the bulk junction: two bars with power-law κ(T), solved by the Kirchhoff transform in each bar, after Peyrard 2006
  and Dames 2009.

**Noise.** The baths' thermal noise carries heat in. It comes from calx's keyed streams, and currents are measured
by batch means.

**Checks (9).**
- Lattice:
  - the forward current is positive (J₊ = 2.476e-3 ± 1.69e-4);
  - it rectifies at least 2.62 times at the pessimistic ends of four-σ intervals;
  - the forward branch is superlinear;
  - the current is zero at equilibrium;
  - the harmonic counterpart carries exactly opposite currents, as ch12's no-go theorem says.
- Bulk junction:
  - a separable κ gives J(T_R, T_L) = −J(T_L, T_R) to 5e−13, ch13's Kirchhoff lemma;
  - a non-separable κ matches finite volumes to 1e−8 and rectifies;
  - no bulk junction shows NDTR.

### 2.2 thermal_transistor

**Model.** A lumped node between a source and a drain (Li, Wang and Casati 2006), in two forms:
- EC1's declared phenomenological branches;
- a far-field radiative transistor assembled from laws: a VO₂ base of falling emissivity between black plates.

The node is integrated by calx's RK4. There is no noise.

**Checks (10).**
- On EC1's branches:
  - the amplification at 330.4 K is exactly 5.30142, where EC1's 5.307555 is its 0.2 K finite difference;
  - that operating point is unstable (g_D + g_S = −0.279) and is stable only when clamped;
  - the folds are at 330.052 and 350.026 K;
  - the latch states are 323.3499, 338.0652 and 371.1082 K;
  - the latch sets and resets;
  - the OR and AND truth tables hold.
- On the radiative transistor:
  - the zero-gate point is exact;
  - the closed forms of g_D and g_S hold;
  - α = 2.0635, and the stage is stable and inverting;
  - with a constant emissivity, α = ½ exactly.

### 2.3 phase_change_cell

**Model.** A Stefan slab advanced by the conservative enthalpy method (physis `stefan.hpp`), against Neumann's
similarity solution, with the monograph's paraffin (ρL = 170 J/cm³, k_l = 0.22 W/(m K), a 2 mm cell driven 15 K
over T_m). There is no noise.

**Checks (10).**
- Times:
  - t_qs = 103.0303 s, and Neumann's t_exact = 109.2469 s at Ste = 0.185294;
  - five rows of the thickness table hold to their printed digits, and the sixth is a misprint (below);
  - the Stefan correction holds;
  - the wrong λ series is caught (below).
- The writing process:
  - write and erase follow Neumann's times to 1e−3;
  - the heat drawn is 92% latent;
  - enthalpy is conserved to 1e−12.
- A thermometer code from three graded cells.

### 2.4 heat_waves

**Model.** Cattaneo–Vernotte waveguides (physis `hyperbolic_heat.hpp`, exact characteristics at Courant number 1
with Strang relaxation) and a star junction of N equal arms, using a scattering matrix (2/N)·1 − I in Riemann
variables, for ch14's time-of-flight coincidence gate. A dual-phase-lag band test is included. There is no noise.

**Checks (10).**
- The closed forms in silicon: v = 1,483.24 m/s and ℓ = 118.66 nm.
- Arrival at ℓ and 2ℓ exactly on time.
- The Fourier slab reproduces erfc.
- The phase and group velocities are measured.
- The junction:
  - for N = 2 it equals physis's line to 2e−12 K;
  - its enthalpy is exact;
  - its jump is (2/N) times the discrete front law;
  - the line AND gate works;
  - the T-junction fails, which is a finding.
- EIT energy never rises.
- The DPL band agrees with a scan.

### 2.5 radiative_switch

**Model.** ch15's reduced balance C_A dT/dt = q − ε(T)σ(T⁴ − T_sky⁴) − h(T − T_amb), with σ from the SI's
defining constants. It has two parts:
- EC1's two fixed states;
- the inverted VO₂ cavity, ε falling from 0.92 to 0.18 across 295 K, with play-rule hysteresis (`radiation.hpp`).

It is integrated by RK4 with the switching fraction updated at each stage. There is no noise.

**Checks (10).**
- EC1:
  - EC1's states are 276.9252 and 306.9314 K, a contrast of 30.0061 K, and its flux budget holds;
  - the climate-stress table holds;
  - the contrast lies in its enclosure, tested on 2,000 random switches;
  - the relaxation lemma holds.
- The VO₂ cavity:
  - the gain Γ = 2.7036, and its drive is 225.13 (findings);
  - the bistable window from the exact folds is 60.12 to 128.02 W/m² (a finding);
  - sweep overshoots scale as the 2/3 power of the rate;
  - the latch at q_sym = 101.32 W/m² holds;
  - with 6 K of intrinsic hysteresis the window is 42.43 to 155.53 W/m².
- The entropy and TUR audit, and the cascade ceiling L_max = 2.

### 2.6 thermal_bounds

**Model.** Closed forms, after ch16 and ch17:
- the Fourier wall f_max = α/(πd²) and its Cattaneo correction;
- the capacity (f_max/(2 ln 2))(−Li₃(−SNR₀));
- the packet's ΔS, its TUR floor ε² ≥ 2k_B/ΔS, and the bits it leaves;
- the thermal Landauer bound k_B T_C ln 2/η_C;
- a three-state heat conveyor with local detailed balance, its current statistics from physis's tilted
  generator, with a target description;
- the wall-plug accounts of ch17's W8 building zone on `computer/wallplug.hpp`.

The conveyor's check draws its jumps from calx's keyed streams.

**Checks (10).**
- The bandwidth table: sixteen entries, −8.69 dB, 628.57 and 9.7 mHz.
- The Fourier wall by simulation (PCM, 1 mm): e⁻¹ and e⁻² at f_max and 4f_max, with lags of 1 and 2 rad, to 4e−4.
- The capacity identity against quadrature, and the bound (proved and checked).
- The EC1 packet: 4.761905e−10 J/K, 5.798726e−14, 2.40805e−7 and 3.44903e13 k_B.
- The TUR table's six rows, 8.35e−18 J and 7.28e−17 J.
- The Landauer figures: 2.010e−20, 6.029e−20 and 8.613e−21 J, and the factor 21.
- The conveyor exactly: σ = J̄A; its TUR ratio is at least 1, tends to 1 near equilibrium and is 7.14 at 100 k_B T_C.
- The conveyor by Gillespie's algorithm: |z| = 1.4.
- Cattaneo's correction: a silicon wall driven at f_Cat decays and turns as Re and Im √((iω − τω²)/α), to 1e−5.
- The wall plug (below).

### 2.7 waste_heat_reservoir

**Model.** ch17's lumped network (eq. ch17_whprc_ode). It has:
- twelve nodes in three tiers of capacity;
- convective and radiative sinks toward a 280 K sky;
- a chain of conductors;
- four NDTR bridges within the echo-state budget, Φ = g₀Δe^{−Δ²/(2w²)} (a stand-in chosen here, since the monograph
  gives no flux law);
- input into two nodes.

It is integrated by RK4 at 2 s, sampled every 20 s. Its linear twin is the Jacobian at the steady state under the
mean input. There is no noise.

**Checks (10).**
- Model:
  - conservation to 2e−14;
  - the twin is linear to 5e−14;
  - the twin is the linearisation (the gap falls as ε², ratio 3.57);
  - the NDTR law's least slope is −2g₀e^{−3/2}.
- The echo-state budget:
  - it is sharp for a pair (two stable states at 2a⁻ = 1.1h, one at 0.9h);
  - the echo-state theorem holds on twelve nodes: the bound held, μ = 2.18e−3 /s, measured contraction 1.4μ.
- Benchmarks:
  - Jaeger's bound holds: the memory capacity is 3.38, the twin's 4.40, of 12;
  - neither the twin nor a delay line reads a quadratic product;
  - NARMA10 against the twin and a 12-tap delay line (§5);
  - the tiers' times in the district-heating example hold.

## 3. Tasks and their Lowering

- **The diode and transistor stages** accept `function` and `phenomenon` tasks:
  - a stage amplifies a gate current or latches a bit, and threshold gates are lowered as bias plus inputs;
  - the drain current read as output inverts, giving NOR and NAND.
- **The phase-change cell** stores one bit per cell, as melted fraction above ½. Graded melting points give a
  thermometer code of a peak temperature.
- **The heat-wave junction** lowers AND as coincidence against a threshold. On N arms the threshold must scale as
  2/N.
- **The radiative switch** stores a bit in its bistable window. A write is a load above q₊ and an erase a load below
  q₋.
- **The reservoir** takes a sampled heat-flux stream and is read by a ridge readout (`tyche::learning`).
- **The bounds** are not a substrate. They are the yardsticks every lowering is checked against: bandwidth at a
  length, bits at a packet, energy at the wall plug.

## 4. What the Foundations Gained and Must Gain

**Gained in physis.** Three modules:
- `heat_chains.hpp`: Langevin chains of FPU, φ⁴ and Frenkel–Kontorova type, BAOAB, and the harmonic current by
  Green's function and by the covariance;
- `stefan.hpp`: Neumann's solution with its λ series, and the enthalpy method;
- `hyperbolic_heat.hpp`: a Cattaneo slab by the θ-method, exact characteristics, and the EIT energy.

**Used, unchanged.**
- physis: `fluctuations.hpp`, for current statistics and the Landauer bound;
- calx: its streams, quadrature, Brent's methods and dense solves;
- tyche: `learning/readout.hpp`;
- the domain: `computer/wallplug.hpp`.

**Still wanted.**
- A complex polylogarithm, or Li₃ on the whole real line, in calx. `trilogarithm` here covers z ≤ 0.
- A near-field radiative exchange, via fluctuational electrodynamics, in physis.
- An enthalpy method coupled to Cattaneo's law.

## 5. How the Monograph's Claims Fared

**Supported.**
- EC1's radiative states and its budget.
- The Stefan time t_qs and the "within 0.14%" correction.
- The silicon wave numbers, and the claim that group velocity exceeds v while the front moves at v.
- The dual-phase-lag band condition.
- The packet's ΔS, TUR floor and bits, and the whole TUR table.
- The thermal Landauer bound and its factor of 21.
- The Fourier bandwidth table and its −8.69 dB cutoff.
- The capacity identity, and the elementary bound. Its proof is sound, and the bound is tightest at S = 1 (1.109
  times the capacity), 1.20 times at 10³ and 1.13 at 10⁶.
- The echo-state theorem of ch17. Its proof is sound, and its NDTR budget is sharp for a pair of nodes.
- The ADC break-even lemma (f_break = 0.0475 Hz, 12,000×) and the 1,200× cap of a 10 mW sleep.
- ch12's no-go theorem, which holds for the harmonic chain.

**Not supported, with numbers.**
- *Transistor.* EC1's α = 5.307555 is a finite difference; the exact value is 5.30142. Its operating point at
  330.4 K is unstable under a fixed gate current (g_D + g_S = −0.279).
- *Phase-change cell.* The λ series' third coefficient should be 23/360, not 7/180. The thickness table's 5 mm row
  should read 682.7932, not 682.7931.
- *T-junction.* The coincidence on a three-arm T reaches only 0.8793 of the step against a threshold of 0.9842, so
  the gate never fires; a threshold of 1.5·(2/N)e^{−L/ℓ} restores it.
- *Radiative switch:*
  - σ(295⁴ − 245⁴) is 225.13, not 225.35, so Γ is 2.7036, not 2.707;
  - the bistable window is 67.90 W/m² wide, not "≈ 62.6": the frozen formula gives 65.60 and the bound 21.85;
  - the latch's two states at one load (286.55 and 309.77 K) are not EC1's two states;
  - at EC1's 15 W/m² there is no warm state;
  - the warming shift is 4.108 K, printed as 4.10.
- *The binary gate's error rate.* A 6σ margin gives an error rate of 9.9e−10, not 1e−6. An error rate of 1e−6 needs
  4.75σ and 181 k_B T_C/η_C, so the printed 288 is conservative by 1.59.
- *The text's "4.0 µHz".* This is 4.456 µHz. The text says so itself.
- *The W8 wall plug.* The 12,000× has no share at the core: all of it lies at the boundaries.
  - Carrying the skin's own embodied carbon onto the ledger (EC15: 6.2 kg CO₂e per m², 20 years, 0.45 kg/kWh) adds
    0.786 W per 10 m² zone and leaves 15.2×. The CMOS controller's embodied carbon, which the monograph does not
    give, would raise this figure.
  - The 11.04-day payback rests on 52 W/m², 43 times the 1.2 W/m² of control that the 12,000× rests on. On the
    control power alone the payback is 478 days.
- *The reservoir, by the monograph's own anti-readout firewall.* This network does not pass:
  - on NARMA10 a 12-tap delay line wins (held-out NRMSE 0.499, against 0.730 for the network and 0.721 for its
    twin);
  - on a quadratic product the network reads 0.972 against the twin's 1.001, a 3% gain at the edge of what 1,000
    held-out rows resolve, and 0.994 when driven four times harder.

## 6. What Was Not Built

- **NDTR in a phonon lattice.** It was not found in the diode's parameters, and the monograph gives no lattice that
  shows it.
- **Near-field radiative transistors.** The chapter states only the Rytov formalism, with no usable law.
- **Stefan latches with Cattaneo conduction.**
- **The derivation of the bit-rate–distance product.** Only the closed form is given.
- **Cryogenic second sound.**
- **Thermosiphon advection and VO₂ boundary gates inside the reservoir,** and latent PCM nodes in it, which stay
  separate in `phase_change_cell`.
- **ch80's convective parts.** These are Lorenz-63, the fluids family's convection cell, with nothing thermal beyond
  it.
- **A wall-plug account for the reservoir.** The monograph claims no figure beyond zero incremental electricity.

## 7. References

These were written from memory and are to be checked.

- Cattaneo, C. (1948), Atti Sem. Mat. Fis. Univ. Modena 3, 83–101.
- Vernotte, P. (1958), C. R. Acad. Sci. 246, 3154–3155.
- Joseph, D. D. and Preziosi, L. (1989), Rev. Mod. Phys. 61, 41–73.
- Carslaw, H. S. and Jaeger, J. C. (1959), *Conduction of Heat in Solids*, 2nd ed., Oxford.
- Terraneo, M., Peyrard, M. and Casati, G. (2002), Phys. Rev. Lett. 88, 094302.
- Li, B., Wang, L. and Casati, G. (2004), Phys. Rev. Lett. 93, 184301; (2006), Appl. Phys. Lett. 88, 143501.
- Peyrard, M. (2006), Europhys. Lett. 76, 49–55.
- Dames, C. (2009), J. Heat Transfer 131, 061301.
- Casher, A. and Lebowitz, J. L. (1971), J. Math. Phys. 12, 1701–1711.
- Dhar, A. (2008), Adv. Phys. 57, 457–537.
- Ben-Abdallah, P. and Biehs, S.-A. (2014), Phys. Rev. Lett. 112, 044301.
- Kats, M. A. et al. (2013), Phys. Rev. X 3, 041004.
- Modest, M. F. (2013), *Radiative Heat Transfer*, 3rd ed., Academic Press.
- Barato, A. C. and Seifert, U. (2015), Phys. Rev. Lett. 114, 158101.
- Gingrich, T. R., Horowitz, J. M., Perunov, N. and England, J. L. (2016), Phys. Rev. Lett. 116, 120601.
- Landauer, R. (1961), IBM J. Res. Dev. 5, 183–191.
- Lewin, L. (1981), *Polylogarithms and Associated Functions*, North-Holland.
- Jaeger, H. (2001), GMD Report 148; (2002), GMD Report 152.
- Atiya, A. F. and Parlos, A. G. (2000), IEEE Trans. Neural Netw. 11, 697–709.
- Dambre, J., Verstraeten, D., Schrauwen, B. and Massar, S. (2012), Sci. Rep. 2, 514.
- Gillespie, D. T. (1977), J. Phys. Chem. 81, 2340–2361.
