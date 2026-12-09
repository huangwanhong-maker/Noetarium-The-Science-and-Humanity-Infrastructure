# geophysical: The Solid Earth as a Computer: Seismic Reservoirs, Weathering and Observers

*Status: draft (2026-12-10): three simulators (25 checks), on four new headers of physis (its decision 0030); proposed, awaiting review (ADR 0218).*

The solid Earth's media read as computers, after *Emerging Computing for Climate Changes*, class X (ch. 57–58,
suite EC10) and the observer theory that closes its Tier-III part (ch. 61). The family is planned with the domain
(ADR 0076); this is its first content.

## 1. Substrates

- **A layered crust read by its seismic coda** (ch. 57, EC10). A change of shear speed in a deep stratum, a
  geothermal fracture zone softening as its fluid pressure rises, is read from the late part of a seismogram in a
  shallow borehole. The crust is both the sensor and the measurand: what is computed is an estimate of the
  medium's own parameter, not a function of an input. Materials: copper in the seismometers' coils and cables,
  germanium if a fibre for distributed acoustic sensing is used. The medium itself has no hazard; an active source
  has its own.
- **Crushed silicate weathering in soil** (ch. 58, EC10). Ground olivine or basalt spread on fields dissolves, and
  its cations carry CO₂ away as bicarbonate, while grinding the rock costs electricity. The chapter itself calls
  this a medium, not a computer. It is kept here as the geochemical medium of its class, so that the monograph's
  sweep of grain sizes can be held to physical laws. Materials: the rock itself, consumed per run. Hazards: nickel
  and chromium from ultramafic rock accumulate in soil; fine dust while spreading.
- **An unstable medium watched by a few sensors** (ch. 61). This is the least medium that has what the chapter's
  observer lemmas need: unstable modes, stable modes and point sensors. It stands in for any "Tier-III" continuum
  observed at its boundary. Materials: sensors' electronics and cabling.

## 2. Simulators

### 2.1 `seismic_reservoir.hpp`: the layered crust and its coda

- **Model.** SH waves at vertical incidence in a stack of homogeneous strata over a half-space, under a free
  surface, driven by a surface traction.
  - The response is solved exactly in frequency by the Thomson–Haskell propagator (physis's `layered_waves`).
  - A Ricker source of 12 Hz is synthesised by one FFT, periodic over 82 s.
  - The synthesis has no spatial grid, no numerical dispersion and no artificial boundary.
  - `jacobian()` gives the change of the trace with θ = δc₃/c₃ by central differences of exact traces.
  - `lmmse()` gives the linear readout's error bound.
- **The column.** The monograph's column: five strata of 600 m at 2200, 3100, 2600, 3800 and 4400 m/s, the third
  being the fracture zone, with δc₃ = −220 m/s. The engine gives no densities. `ec10_column()` offers three
  choices:
  - declared densities, typical of sediments over crystalline rock and not the monograph's;
  - uniform density (the chapter's reflection coefficients);
  - uniform modulus (the engine's scheme u_tt = c²u_zz).
- **Noise.** Sensor noise is added by the caller from calx's keyed streams. The medium is noiseless and lossless.
- **Limits.** Vertical incidence, SH only, no lateral heterogeneity (so the "coda" is the reverberation of a
  layered column, not a diffuse coda), no attenuation, a point traction source.
- **Stands on.** physis `continuum` (`layered_waves`), calx `transforms` (FFT); the check uses calx `random` and
  `tyche::learning`.
- **Checks (10, passing).**
  - The FFT synthesis equals the exact Goupillaud lattice convolved with the Ricker, to 3.2 × 10⁻¹⁵ of the peak.
  - Closed-form transfer functions over a half-space and at the surface, to 2 × 10⁻¹⁶.
  - The causal time of the fracture zone at the receiver, 0.8871 s.
  - Causality: the direct window is unchanged to 1.8 × 10⁻¹⁶ of the peak.
  - The chapter's reflection coefficients, and their reversal at uniform modulus.
  - The matched filter's error equals the LMMSE bound within 1.2% over 20 000 draws.
  - Linearity in θ.
  - The task beside its baselines (`tyche::learning`).

### 2.2 `weathering.hpp`: enhanced rock weathering

- **Model.**
  - A transition-state surface rate law far from equilibrium, with Palandri and Kharaka's (2004) parameters for
    forsterite, given from memory.
  - The reaction-limited shrinking core, X = 1 − (1 − 2vt/d)³.
  - Bond's law of comminution, with a declared work index of 20 kWh/t.
  - The account per hectare.
  - The monograph's closure, X₁₀ = min(0.95, 1 − e^{−d_c/d}) with d_c = 32 μm, and its Charles–Bond law are kept
    beside the physical laws for comparison.
- **Noise.** None: the variability enters as parameters.
- **Limits.** Far from equilibrium; monodisperse spheres; reaction-limited; a laboratory rate law (field rates are
  commonly slower by one to three orders, from memory); Bond's law extrapolated below 75 μm.
- **Stands on.** The domain's runtime only; the check uses physis `dynamics` (RK4), calx `optimisation` and
  `solvers`.
- **Checks (7, passing).**
  - The shrinking core against the mole balance integrated by RK4, to 1.4 × 10⁻¹².
  - The apparent activation energy as the rate-weighted mean.
  - Bond's law additive over stages.
  - The closure against the shrinking core to leading order.
  - The monograph's two optima reproduced.
  - The net optimum under the physical laws.

### 2.3 `observer.hpp`: an unstable medium and its observer

- **Model.** u_t = κu_xx + ru on (0, L) with Dirichlet ends, discretised at N points.
  - Its modes and eigenvalues are exact for the discrete operator.
  - Point sensors are given.
  - Detectability uses the PBH test.
  - The unstable subspace's Gramian is computed in closed modal form.
  - The chapter's information is f(S) = ln det(ε₀I + W_S) − d₊ ln ε₀, with greedy placement.
  - A Luenberger observer covers the unstable modes alone, its gain from Ackermann's formula (physis).
  - The scalar Kalman–Bucy filter covers one unstable mode.
  - The data rate is Σλ₊/ln 2.
- **Declared parameters.** L = 100 m, κ = 1 m²/s and N = 29, so that N + 1 = 30 is composite and some sites sit
  on nodes. r is 2.5 × 10⁻³, 5 × 10⁻³ or 10⁻² s⁻¹, for one, two or three unstable modes.
- **Noise (switchable).** White process noise along each unstable mode and white measurement noise per sensor,
  from calx's keyed streams, integrated by Euler–Maruyama. Without noise, plant and observer are integrated
  together by RK4.
- **Limits.** One dimension, linear, constant coefficients; point sensors; Kalman–Bucy in closed form for one mode
  only; the chapter's Pyragas and OGY control and its sheaf-theoretic fault detection are not modelled.
- **Stands on.** physis `dynamics` (`observers`, `flows`), calx `linalg` and `random`.
- **Checks (8, passing).**
  - The spectrum and the data rate against the closed forms, to 2 × 10⁻¹³.
  - PBH detectability on every site and pair against the nodes: no disagreement.
  - The modal Gramian against physis's Van Loan Gramian projected onto the unstable modes, to 2.6 × 10⁻¹³.
  - Greedy placement against enumeration.
  - Monotonicity and submodularity on 2000 nested pairs.
  - The observer's decay rates.
  - The Kalman–Bucy variance by Monte Carlo.
  - The chapter's contraction bound under a change of unit.

## 3. Tasks Accepted

- **`seismic_reservoir`: `filter`.** A source wavelet goes in and the receiver's trace comes out. The task "read θ"
  is lowered to a ridge readout of noisy coda samples (`tyche::learning`), beside a readout of the direct window
  and a tapped delay line on the source.
- **`weathering`: `phenomenon`.** The fraction dissolved and the net drawdown against grain size, judged against
  the physical laws.
- **`observer`: `filter` and `phenomenon`.** Sensor readings go in and an estimate of the field comes out; the
  error's decay is the phenomenon judged.

## 4. Foundations Gained

- **physis `continuum/layered_waves.hpp`** (17 checks), on calx `optimisation` and `solvers`.
  - Scalar waves in layered media, with interfaces and the Thomson–Haskell propagator.
  - The exact Goupillaud lattice.
  - Used here and by the plasma family's waveguide.
- **physis `dynamics/observers.hpp`** (13 checks), on calx `linalg` (dense, eigenvalues, expm, qr, rectangular).
  - Observability rank, the PBH test, the Van Loan Gramian, Ackermann's observer gain and the closed-loop rate.
  - The scalar Kalman–Bucy filter and the minimum data rate.
- Nothing provisional is held in this family's headers.

## 5. How the Monograph's Claims Fared

### 5.1 The seismic reservoir (EC10)

- **Supported:**
  - the causal time 0.8871 s;
  - the zero sensitivity of the direct window, which is exact by causality;
  - the reflection coefficients at uniform density (R₂₃ from 0.0877 to 0.1314, R₃₄ from −0.1875 to −0.2298).
- **Not supported:**
  - **The amplification ratio 7.8713 × 10⁷ divides by that zero.** 0.078713 / 7.8713 × 10⁷ = 10⁻⁹, a floor
    placed under the denominator. It measures the floor, not the medium.
  - **The engine's scheme has the opposite sign.** Its scheme is the SH law at uniform modulus, whose interfaces
    reflect with the opposite sign to the chapter's coefficients.
  - **The coda change is 0.1975, not 0.078713.** With exact synthesis and the declared densities, the coda's
    relative change is δ = 0.1975, against the monograph's 0.078713.
  - **The record holds no internal reverberation.** It ends at 1.1 s, before the fracture zone's first internal
    reverberation reaches the receiver (1.469 s). The chapter's phase inversion on the first internal bounce is
    not in the record its suite reads; within the record the response stays nearly linear in θ (remainder 0.040
    of ‖θg‖).
- **The task.**
  - **The coda carries θ.** A ridge readout of θ from the coda reaches a held-out NRMSE of 0.493. The direct
    window reaches 1.008, and a tapped delay line on the source 1.008.
  - **The readout stays far above the linear bound.** That bound is 0.1, and the learned readout on 300 training
    shots stays far above it.

### 5.2 Enhanced rock weathering (EC10)

- **The monograph's two optima are reproduced from its own formulas:**
  - the efficiency optimum, x* = 0.807518 and d* = 39.628 μm;
  - the net optimum, d_sat = 10.682 μm with C_net = 9.7413 t/ha.
- **Under the physical laws the optimum shifts.** These are the shrinking core at the monograph's own recession
  speed and Bond's law with W_i = 20 kWh/t and a 2 mm feed.
  - The net optimum lies at 12.073 μm (10.439 t/ha), above the largest grain that dissolves fully in ten years
    (2vt = 10.667 μm).
  - At 20 μm the core dissolves 0.898 where the closure gives 0.798.
  - The net efficiency is 0.944 at 20 μm and 0.942 at 50 μm, against the monograph's peak of 93.78% at 50 μm.
- **The closure's rate exceeds the laboratory rate.** Forsterite at 25 °C and pH 6, at the laboratory rate, gives
  d_c = 6vt₁₀ = 19.6 μm, against the closure's 32 μm. Field rates are lower still.

### 5.3 The observer theory (ch. 61)

- **Supported:**
  - **Submodularity and the greedy guarantee hold.** In this medium greedy placement found the enumerated
    optimum (ratio 1) for two and three sensors, at 30 m and 70 m and then 33.3 m.
  - **Detectability is a question of nodes.** With three unstable modes and N + 1 = 30, 3 of 29 sites and 1 of
    406 pairs are blind, and the PBH test agrees.
  - **The data rate is computed two ways.** Σλ₊/ln 2 = 0.00733 bit/s for r = 5 × 10⁻³ s⁻¹, from the eigenvalues
    and from the closed form. The theorem that no slower link suffices is cited, not simulated.
- **Qualified.** An observer of the unstable modes alone, with poles placed at −0.01 and −0.02 s⁻¹, has an error
  that decays at the placed 0.01 s⁻¹ only when the field holds no stable content. With stable content it decays at
  the slowest stable mode's |λ₃| = 3.81 × 10⁻³ s⁻¹ (simulated 3.80986 × 10⁻³). The chapter's "net rate
  κ_O − λ_max" describes the unstable part only.
- **Not supported.**
  - **The bound depends on the unit.** In the contraction bound κ_O ≥ (1/2T) ln(1 + γ_O/α_u), the Gramian floor
    γ_O carries the inverse square of the field's unit and α_u its square.
  - **It then exceeds the optimal filter's rate.** With the field expressed in a unit 1000 times larger, the bound
    promises an error decay of 1.372 s⁻¹ at T = 10 s, where the optimal (Kalman–Bucy) filter's error decays at
    0.0517 s⁻¹.
  - **The product form is unit-free and held here.** With the product γ_O α_u in place of the quotient, the bound
    is unit-free and stays below the true rate at every horizon tried (10 to 3000 s). This is shown in this
    medium, not proved.
- **Not examined.** The chapter's leverage figures (18× to 680×, its EC14) need devices the chapter does not
  model.

## 6. Not Built, and Why

- **The four-sector field theories of ch. 57 and 58.** They are not substrates and give nothing to integrate.
- **Coupled multicomponent reaction–transport with carbonate speciation, and hydrothermal convective
  mineralisation (ch. 58).** They need laws of speciation and of porous convection with reaction that the
  foundations lack, and are too large for this round.
- **MRV protocols and the mineralisation grammar (ch. 58).** They are not computing substrates.
- **The wall-plug account of W11's 145×.** It was not examined. The figure is an entry of the EC14 table, and
  building the account would need figures at each of ch. 5's seven boundaries for the borehole array and its
  decoder. None was taken from the chapter in this round.
- **Diffuse coda, attenuation and P–SV conversion.** They would need a two- or three-dimensional elastic solver.
- **The necessity of the data rate (ch. 61).** A quantised observer was not simulated.

## 7. Plan of Simulators Not Yet Written

- **A scattering crust in two dimensions.** A diffuse coda with attenuation, to test coda-wave interferometry
  where the coda is truly multiply scattered.
- **A quantised observer** of `observer.hpp`'s medium at rates above and below Σλ₊/ln 2.
- **Reaction–transport in a soil column** for weathering, once a speciation law exists in physis's `chemistry`.

## 8. References (written from memory, to be checked)

- Aki, K. and Richards, P. G. (2002). *Quantitative Seismology*, 2nd ed. University Science Books.
- Thomson, W. T. (1950). Transmission of elastic waves through a stratified solid medium. *J. Appl. Phys.* 21,
  89–93.
- Haskell, N. A. (1953). The dispersion of surface waves on multilayered media. *Bull. Seismol. Soc. Am.* 43,
  17–34.
- Goupillaud, P. L. (1961). An approach to inverse filtering of near-surface layer effects from seismic records.
  *Geophysics* 26, 754–760.
- Snieder, R., Grêt, A., Douma, H. and Scales, J. (2002). Coda wave interferometry for estimating nonlinear
  behavior in seismic velocity. *Science* 295, 2253–2255.
- Palandri, J. L. and Kharaka, Y. K. (2004). A compilation of rate parameters of water–mineral interaction
  kinetics for application to geochemical modeling. USGS Open-File Report 2004-1068.
- Levenspiel, O. (1999). *Chemical Reaction Engineering*, 3rd ed. Wiley.
- Bond, F. C. (1952). The third theory of comminution. *Trans. AIME* 193, 484–494.
- Beerling, D. J. et al. (2020). Potential for large-scale CO₂ removal via enhanced rock weathering with
  croplands. *Nature* 583, 242–248.
- Luenberger, D. G. (1964). Observing the state of a linear system. *IEEE Trans. Mil. Electron.* 8, 74–80.
- Kalman, R. E. and Bucy, R. S. (1961). New results in linear filtering and prediction theory. *J. Basic Eng.* 83,
  95–108.
- Hautus, M. L. J. (1969). Controllability and observability conditions of linear autonomous systems. *Indag.
  Math.* 31, 443–448.
- Van Loan, C. F. (1978). Computing integrals involving the matrix exponential. *IEEE Trans. Autom. Control* 23,
  395–404.
- Ackermann, J. (1972). Der Entwurf linearer Regelungssysteme im Zustandsraum. *Regelungstechnik* 20, 297–300.
- Nemhauser, G. L., Wolsey, L. A. and Fisher, M. L. (1978). An analysis of approximations for maximizing
  submodular set functions I. *Math. Program.* 14, 265–294.
- Nair, G. N. and Evans, R. J. (2004). Stabilizability of stochastic linear systems with finite feedback data
  rates. *SIAM J. Control Optim.* 43, 413–436.
- Tatikonda, S. and Mitter, S. (2004). Control under communication constraints. *IEEE Trans. Autom. Control* 49,
  1056–1068.
