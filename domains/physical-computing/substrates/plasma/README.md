# plasma: Magnetised Plasmas as Computers: the Tearing Mode and the Alfvén Waveguide

*Status: draft (2026-12-10): two simulators (17 checks), on four new headers of physis (its decision 0030); proposed, awaiting review (ADR 0218).*

Magnetised plasmas read as computers, after *Emerging Computing for Climate Changes*, class X (ch. 59–60, suite
EC11). The family is planned with the domain (ADR 0076); this is its first content.

## 1. Substrates

- **A neoclassical tearing mode in a tokamak, read by magnetic coils** (ch. 60, EC11). The width of the m = 2,
  n = 1 island is the state, and the coils' signal is its readout. The plasma's own growth law sets a deadline
  against which a controller's latency is compared, a schedulability statement.
  - Materials: niobium (Nb₃Sn or NbTi coils), helium (cryogenics), tungsten (divertor and first wall), copper
    (Mirnov coils).
  - Hazards: tritium where deuterium–tritium is burnt, neutron activation, a disruption's forces and runaway
    electrons.
- **A magnetic flux tube as an Alfvén waveguide** (ch. 59). Along the field a shear Alfvén wave is a delay line
  without dispersion. Where the density varies along the tube, the tube is a layered medium. The family also
  holds the toroidal Alfvén continuum, its gap, and the vacuum's attenuation of a mode's field on its way to the
  coils.
  - Materials, for a laboratory device: niobium coils and helium cryogenics.
  - A natural tube (a coronal loop, the magnetosphere) has no hazard.

## 2. Simulators

### 2.1 `tearing_mode.hpp`: the island, its detection and the time left to act

- **Model.** The modified Rutherford equation dw/dt = k_R G(w), with:
  - Rutherford's term (1973);
  - the bootstrap drive with Fitzpatrick's (1995) transport threshold;
  - the regularised polarisation term;
  - optional current drive.

  The monograph's suite adds a linear term +c_lock w with c_lock = 0.38 cm⁻² ("locked-mode destabilisation").
  `ec11()` builds either the standard form or the suite's.
  - Lead times are quadratures of 1/(k_R G), by adaptive Gauss–Kronrod.
  - `heal_width()` is the smallest zero of the driven bracket.
  - `latency_budget()` is the time from detection to that width.
  - `simulate()` runs RK4 with the drive switched on at a chosen latency.
- **Noise.** The coils' signal (∝ w², 1 at the detection width) is sampled with optional Gaussian noise from
  calx's keyed streams. Detection is declared when the signal stays above 1 for a declared number of samples.
- **Limits.** One island; no rotation, locking or mode coupling; the Rutherford regime only; the drive acts at once
  at full strength; the vacuum's attenuation is absorbed in the threshold.
- **Stands on.** physis `continuum` (`magnetohydrodynamics`), physis `dynamics` (`flows`), calx `random`; the check
  uses calx `solvers`.
- **Checks (7, passing).**
  - The suite's 10.34, 35.28 and 24.94 ms reproduced within 0.005 ms.
  - RK4 against the quadratures, within 1 μs.
  - The standard form's saturation and lead time.
  - The seed thresholds.
  - The monograph's own envelope.
  - Healing within the latency budget and failure beyond it.
  - k_R as a Spitzer resistivity.

### 2.2 `alfven_waveguide.hpp`: the flux tube, the continuum and the vacuum

- **Model.**
  - **The tube.** ρ(z)ξ_tt = (B²/μ₀)ξ_zz in segments of uniform density, with impedance Z = B√(ρ/μ₀) (physis's
    `alfven_line`). Its ends are line-tied for eigenfrequencies, or absorbing for a delay line.
  - **Eigenfrequencies** come from the propagator.
  - **Signals** come from physis's exact Goupillaud lattice, with each segment rounded to whole steps and the
    rounding reported.
  - **The toroidal continuum.** ω_A(r) = |k_∥(r)| v_A(r), with k_∥ = (n − m/q)/R₀. The crossing of the m and
    m + 1 continua is found by a scan and Brent's method.
  - **The vacuum.** The field falls as (r_s/r_w)^{m+1}.
- **Declared parameters.** Illustrative, written from memory and to be checked:
  - a coronal loop of 100 Mm at 0.01 T, with a corona of 10¹⁵ protons per m³ between footpoints of 2 Mm at 10¹⁷;
  - an ITER-like torus (R₀ = 6.2 m, a = 2.0 m, B = 5.3 T, 10²⁰ deuterons per m³ at 10 keV), its resonant surface
    0.6 m inside the edge and the coils 0.1 m outside it.
- **Noise.** None: the medium is linear and lossless.
- **Limits.** Ideal MHD with no phase mixing across field lines; a straight tube; the continuum and its gap in the
  large-aspect-ratio estimate; a cylindrical vacuum.
- **Stands on.** physis `continuum` (`layered_waves`, `magnetohydrodynamics`), calx `solvers`.
- **Checks (10, passing).**
  - The uniform tube's ω_n = nπv_A/L, to 2.6 × 10⁻¹³.
  - The loop's 15 modes against even and odd matching, to 7.6 × 10⁻¹⁵.
  - Dense footpoints lower the fundamental.
  - The delay line is exact.
  - The first arrival is the product of the transmissions, to 2 × 10⁻¹⁶.
  - The continuum crossing, to 4.4 × 10⁻¹⁶.
  - The monograph's attenuation figures.
  - The harmonic potential's field by finite differences.
  - Its discrete Laplacian.
  - The causal bound.

## 3. Tasks Accepted

- **`tearing_mode`: `phenomenon` and `flow`.** The island's growth law is realised. Detection and control are
  judged against the deadline it sets.
- **`alfven_waveguide`: `filter`.** A traction at one end goes in, and the velocity at the other comes out: a
  delay line with interface transmissions.

## 4. Foundations Gained

- **physis `continuum/magnetohydrodynamics.hpp`** (15 checks), on calx `quadrature` (Gauss–Kronrod) and `solvers`,
  and physis's `layered_waves`. It holds:
  - the three linear MHD branches;
  - the shear Alfvén wave along a field line of varying density;
  - Lundquist number, the Sweet–Parker sheet and the Harris sheet's tearing index;
  - Spitzer's resistivity;
  - the Rutherford and modified Rutherford equations.
- **physis `continuum/layered_waves.hpp`** (17 checks), as in the geophysical family.
- Nothing provisional is held in this family's headers.

## 5. How the Monograph's Claims Fared

### 5.1 The tearing mode (EC11)

- **Reproduced from the suite's own equation and coefficients:**
  - the precursor at 10.34 ms, the wall at 35.28 ms and the lead time of 24.94 ms (within 0.005 ms);
  - its envelope, 22.028 ≤ 24.937 ≤ 28.246 ms.
- **The added term +c_lock w is not part of the modified Rutherford equation of the literature.** Every term of
  the standard form falls at large w, so the island saturates; the added term grows without bound.
- **The lead time of 24.94 ms does not survive the standard form.**
  - **The island saturates beyond the wall.** Without the added term it saturates at 21.53 cm, beyond the 12 cm
    wall.
  - **The lead time is 222.62 ms.** The margins after the declared latencies of 0.18, 6.5 and 34 ms are 222.44,
    216.12 and 188.62 ms.
  - **The cloud no longer misses.** "The cloud misses the disruption" rests on the added term.
  - **Ch. 61's latency-chaos number rests on the term too.** It uses λ_eff = k_R c_lock = 36.1 s⁻¹, the added
    term's own growth rate.
- **The polarisation coefficient's unit is misstated.** a_pol = 0.40 is stated in cm³, which would not give G in
  cm⁻¹; the suite's arithmetic uses cm².
- **k_R is a hot plasma's coefficient.** k_R = 95 cm²/s corresponds to η = 9.79 × 10⁻⁹ Ω m, Spitzer's parallel
  resistivity at an electron temperature of about 2.0 keV (lnΛ = 17).
- **Healing with a declared current drive.** The drive is a_cd = 0.279 m with w_dep = 2 cm, chosen so that the
  standard form heals from below 8 cm.
  - The heal width is 8.05 cm and the latency budget 71.39 ms.
  - A controller at 0.95 of the budget heals the island; one at 1.05 does not, and the island settles at 9.54 cm.
  - With the added term the same drive heals only below 2.74 cm, under the 4 cm detection width, so it cannot
    heal at detection.

### 5.2 The Alfvén waveguide (ch. 59)

- **Supported.**
  - The tube is an exact delay line where the density is uniform.
  - In the stratified loop the first arrival carries the product of the interface transmissions (0.3306).
  - Dense footpoints lower the loop's fundamental: a period of 29.17 s against 29.00 s for 100 Mm of uniform
    corona. The transit is 19.72 s.
  - The vacuum's (r_s/r_w)^{m+1} reproduces the monograph's 0.343, 0.0198 and 5.58 × 10⁻⁴.
- **The transit is shorter than the monograph's figure.** For the declared torus the causal transit from the
  resonant surface to the coils is 72.9 ns, below the bound of 73.7 ns (v_A = 8.18 × 10⁶ m/s). That is a quarter
  of the monograph's O(0.3 μs), and both are far below the 0.18 ms decoder.

### 5.3 The wall-plug claim

- **W10's 190× was not examined.** It is an EC14 table entry. The chapter gives the digital hardware displaced
  (0.90–1.15 MW) and an embodied footprint (950 kgCO₂e), but building the account would need figures at each of
  ch. 5's seven boundaries for the coil and FPGA loop. None was taken in this round.

## 6. Not Built, and Why

- **`reconnection` (ch. 59).** The chapter gives laws (Sweet–Parker, the plasmoid instability) and a graph-rewriting
  grammar of reconnection topology, not a device that computes. The Sweet–Parker scales are in the foundation.
- **Elsässer-coordinate resistive MHD, and the four-sector field theory.** They are not substrates; a nonlinear
  MHD solver is too large for this round.
- **The thermodynamic-uncertainty proposition on Alfvén precision (ch. 59).** It was not examined in this round.
- **Wall-eddy locked-mode drag, runaway avalanches, stellarators, and the island-rotation Gramian with its ECCD
  duty cycle (ch. 60).** Each needs a law the foundations lack (rotation and wall coupling, avalanche kinetics) and
  would be a substrate of its own.
- **Mode coupling, rotation, and the vacuum's attenuation inside the tearing-mode simulator.** These are kept out
  so that the suite's equation can be compared with the standard one term by term.

## 7. Plan of Simulators Not Yet Written

- **A rotating island with wall drag.** It would test whether locking restores a finite-time blow-up in a law of
  the literature, which the suite's added term stands for.
- **A toroidal Alfvén eigenmode in the gap.** A two-mode coupled eigenproblem, beyond the continuum crossing.

## 8. References (written from memory, to be checked)

- Alfvén, H. (1942). Existence of electromagnetic-hydrodynamic waves. *Nature* 150, 405–406.
- Rutherford, P. H. (1973). Nonlinear growth of the tearing mode. *Phys. Fluids* 16, 1903–1908.
- Fitzpatrick, R. (1995). Helical temperature perturbations associated with tearing modes in tokamak plasmas.
  *Phys. Plasmas* 2, 825–838.
- La Haye, R. J. (2006). Neoclassical tearing modes and their control. *Phys. Plasmas* 13, 055501.
- Spitzer, L. and Härm, R. (1953). Transport phenomena in a completely ionized gas. *Phys. Rev.* 89, 977–981.
- Goedbloed, J. P. and Poedts, S. (2004). *Principles of Magnetohydrodynamics*. Cambridge University Press.
- Wesson, J. (2011). *Tokamaks*, 4th ed. Oxford University Press.
- Cheng, C. Z., Chen, L. and Chance, M. S. (1985). High-n ideal and resistive shear Alfvén waves in tokamaks. *Ann.
  Phys.* 161, 21–47.
- Nakariakov, V. M. and Verwichte, E. (2005). Coronal waves and oscillations. *Living Rev. Sol. Phys.* 2, 3.
