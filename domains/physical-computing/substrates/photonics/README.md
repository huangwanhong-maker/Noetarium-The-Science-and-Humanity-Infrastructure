# photonics: Interferometer Meshes, Delay Loops, Coherent Ising Machines, Kerr Combs, Diffractive Optics and the Conversion Wall

*Status: draft (2026-12-10); written from Class V of* Emerging Computing for Climate Changes *(ch. 30–34, suite EC5): six simulators (101 checks), on physis's new `optics` and its delay equations (66 checks; its decision 0030); proposed, awaiting review (ADR 0218).* Modes: programmed, reservoir, annealing. **Breadth:** any linear map by a mesh (two meshes and attenuators for a general one); delay dynamics by a loop; Ising energies by parametric oscillators; correlations by passive optics. Fast; linear operations cheap in light and dear at the converters; strong nonlinearity costly.

## 1. The Substrates

| Substrate | What it shows | Materials (critical raw materials of Regulation (EU) 2024/1252 in bold) and reuse |
|---|---|---|
| Meshes of Mach–Zehnder interferometers (ch. 30) | any unitary; a general matrix by its singular values | **silicon metal** waveguides, silica cladding, **titanium metal** (nitride) heaters, **germanium** detectors, an indium phosphide laser (**phosphorus**); reusable |
| Delay-loop reservoirs (ch. 31) | one Ikeda node with delayed feedback; virtual nodes; a Hopf bifurcation | silica fibre, a **lithium** **niobium** (niobate) modulator, an indium phosphide laser (**phosphorus**), InGaAs detection (**gallium**, **arsenic**), **silicon metal** electronics; reusable |
| Coherent Ising machines (ch. 31) | degenerate parametric oscillators settling to Ising states, with measurement feedback | periodically poled **lithium** **niobium** (niobate), silica fibre, InGaAs photodiodes (**gallium**, **arsenic**), an FPGA (**silicon metal**); reusable |
| Kerr microcombs (ch. 31) | a resonator's continuous-wave states, bistability, modulational instability and the bright soliton | silicon nitride rings (**silicon metal**), silica, an indium phosphide pump (**phosphorus**); reusable |
| Diffractive and 4f correlators (ch. 32, ch. 34) | correlations formed by light, coherent or ambient (incoherent); phase-mask networks; relief masks | silica lenses and masks, InGaAs detectors (**gallium**, **arsenic**, **phosphorus**), a modulator's silicon backplane for the coherent case; reusable |
| The conversion boundary (ch. 33, ch. 34) | what converters, lasers and heaters cost around a product of light | (an account, no substrate of its own) |

Hazards named in each `describe()`: laser radiation (IEC 60825-1) where there is a laser; arsenic compounds in III–V detectors.

## 2. The Simulators

Each is a header in `include/physical_computing/photonics/` with its check in `tests/`. Noise is drawn only from `calx::random::Stream` under a seed; every declared figure says so.

1. **`mesh.hpp`, `InterferometerMesh`** (`runtime::Backend`; ch. 30). Clements's rectangle by physis `optics::clements`; a general matrix as mesh(V†), attenuators σ/σ_max, mesh(W), gain σ_max. Non-idealities: loss per element (dB), phase quantisation (bits), thermal crosstalk κ to heaters of the same kind two modes away with optional compensation (solving (I + κN)c = φ + 2πn with whole turns added until every drive is non-negative), splitter and phase errors drawn at `reset(seed)`. Energy: heater holding power P_π Σc/π (declared P_π = 10 mW, 10 GHz) and the light for b bits (physis `detection`). 20 checks: the SU(4) of EC5 by six interferometers in four columns (Frobenius 1.4 × 10⁻¹⁵), U(16), U(32) and a general 6 × 6 to rounding, balanced loss as tᴺU exactly, quantisation against its predicted infidelity, crosstalk with and without compensation, fabrication errors, energy and materials.
2. **`delay_reservoir.hpp`, `DelayReservoir`** (`runtime::Backend`; ch. 31). τ_L ẋ + x = β sin²(x(t − τ_D) + γ m_k u(n) + Φ₀) + ξ, integrated by physis `DelayIntegrator` (RK4, Hermite midpoint) with N virtual nodes θ apart, desynchronised (τ_D = (N + 1)θ) or synchronous; loop and detection noise; a linear twin (the tangent at the operating point); the monograph's discrete map beside it. 20 checks: the fixed point, contraction below instability, the Hopf point (κ_H = −1.038766, ω_c τ_L = 0.281131 at Φ₀ = 0.4π) with decay below and growth above, the oscillation's period, memory capacity ≤ N, NARMA10 and a product task against the twin and a tapped delay line by `tyche::learning::compare`, the discrete map's gap, step convergence, determinism, energy (0.541 µJ a symbol, declared) and materials.
3. **`coherent_ising.hpp`, `CoherentIsingMachine`** (ch. 31). dc_i/dt = (−1 + p(t) − c_i²)c_i + ξ Σ J_ij c̃_j + ξh_i + √D η_i by Euler–Maruyama, the pump ramped, feedback from a noisy homodyne measurement; chaotic amplitude control switchable; exhaustive enumeration (N ≤ 24) and single-flip descent as baselines; the wall-plug account per round trip. 10 checks: the pitchfork √(p − 1), the threshold growth rates ±0.01 at p_th = 1 − ξλ_max to 10⁻¹⁵, CAC's fixed points exactly at the strict local minima, success on SK(12) and a Möbius ladder (16), energy to a ground state against descent, materials.
4. **`kerr_comb.hpp`, `KerrComb`** (ch. 31). The Lugiato–Lefever equation ∂ψ/∂τ = −(1 + iα)ψ + i(d₂/2)ψ_θθ + i|ψ|²ψ + f by Strang splitting on M modes, the pump exact in the linear half-step, the Kerr step an exact rotation (provisional: to move to physis). 16 checks: continuous-wave states (Cardano and Newton) and bistability with jumps at both turning points, Bogoliubov growth rates to second order in the step, the soliton (stationary to 10⁻¹³, power balance to O(h²)), the detuning ceiling bracketed, the comb's lines and conversion efficiency, materials.
5. **`diffractive.hpp`** (ch. 32, ch. 34, EC5). `CoherentCorrelator` (`runtime::Backend`): Vander Lugt's matched filter in a 4f system by physis `four_f`, passive pupils, one detector per class, Poisson counts. `IncoherentCorrelator`: ambient light, kernels |h|² ≥ 0, balanced pairs for signed kernels, the light split among the paths. `incoherent_kernel`, `pupil_for_kernel`, `shift_invariant_bound`; `DiffractiveNetwork` (phase masks and angular-spectrum propagation; intensities, the compression matrix, the adjoint gradient, the Jacobian's rank); the relief mask's wrap depth and torus coverage. 20 checks: listed with the findings in §5.
6. **`conversion_wall.hpp`** (ch. 33, ch. 34, EC5). The channel budget, E_phot(N), N_crit, the lossy energy, its optimum and window, the critical loss, the active product's wall-plug account, weight reuse by `computer::crossover`, the shot-noise floor by physis `detection`, and EC5's pre-ADC frames (digital CNN, digital matched filter, passive optics) as `computer::WallPlugAccount`s. 15 checks: listed in §5.

## 3. Tasks and their Lowering

- **Functions** (simulators 1 and 5): a matrix factorised into meshes and attenuators; a correlation onto a pupil and a detector.
- **Filters** (simulator 2): the mask and the virtual nodes from the schedule; the readout by `tyche::learning`.
- **Energy** (simulator 3): couplings J and fields h onto the feedback.
- **Phenomena** (simulator 4): the resonator's states for a detuning and a pump.
- `conversion_wall.hpp` accepts no task: it is the account any lowering onto simulators 1 and 5 is judged by.

## 4. What the Foundations Gained and Must Gain

Gained (written here): physis `dynamics/delay.hpp` (delay equations by RK4 with Hermite interpolation; the Hopf gain and frequency of the linear delay equation); physis `optics`, a new module: `unitary_meshes.hpp` (Clements's decomposition, SVD, Haar unitaries, fidelity, the infidelity of phase errors), `propagation.hpp` (angular spectrum, Fresnel with its phase bound, thin lens, Fourier plane, 4f, far field, in one and two dimensions; the split-step nonlinear Schrödinger equation), `detection.hpp` (photodetectors with shot, thermal and dark noise, homodyne SNR, effective bits, photons and energy for b bits).

Must gain (each provisional in the family header that holds it): the Lugiato–Lefever split step beside `propagation.hpp`'s; the Ising model on graphs with enumeration and descent in physis `statistical_mechanics`; incoherent kernels and the diffractive network's Jacobian and adjoint in physis `optics`. Broadband (summed over wavelengths) propagation and a trained diffractive network are not written.

## 5. How the Monograph's Claims Fared

**ch. 30, meshes.** Clements's factorisation is exact (SU(4) 1.4 × 10⁻¹⁵). EC5's 9.4 × 10⁻¹⁶ comes from abstract Givens rotations whose (θ, φ) are discarded and whose diagonal is never commuted through: not a test of interferometer blocks, which the mesh simulator supplies. Balanced loss gives the scalar tᴺ exactly, but only with dummy couplers, an assumption the theorem itself makes. Quantisation at 8 bits: 1 − F = 3.52 × 10⁻⁴ simulated against 3.51 × 10⁻⁴ predicted (N = 8). Crosstalk κ = 0.05 costs 1 − F = 0.342 uncompensated and nothing compensated.

**ch. 31, delay loops.** Supported: contraction below instability (worst ratio 0.044), the Hopf point and frequency (period 22.344 against 22.350), memory capacity ≤ N. Not supported: the steering of the Taylor coefficients by Φ₀ (it is the operating phase x* + Φ₀ that governs them); the "linear echo memory" setting (Φ₀ = π/4, β = 0.9) is curvature-dominated (κ = −0.19, capacity 2.4 of 50); the "pre-chaotic" setting (Φ₀ = 0.15π, β = 1.15) has κ = −0.11, far from κ_H = −1.04; the discrete map misses the delay equation by 9.6% at θ = 0.2 (2.1% at 0.05). On NARMA10 the reservoir (0.436) loses to its linear twin (0.387) and a 50-tap delay line (0.385); on u(n)u(n − 1) it wins (0.019 against 1.0).

**ch. 31, coherent Ising machines.** The threshold, the pitchfork and CAC's fixed-point theorem hold exactly; success is high on small instances (SK(12): 0.98, with CAC 1.00, descent 0.79). Energy to a ground state at 99%: 0.19 J for the machine (core share 0.21, dominated by control) against 2.4 × 10⁻⁹ J for descent at a declared 1 pJ/MAC: no advantage at the declared figures.

**ch. 31, Kerr combs.** The continuous-wave branch, bistability (I∓ = 1.1835, 2.8165 at α = 3) and Bogoliubov's rates are exact. The soliton's ceiling π²f²/8 holds within about 0.3% at f = 3.18 (a soliton at 0.97 of it, none at 1.03), though called exact while derived to leading order; its peak is 22% above 2α and its phase 11% from the prediction. One soliton converts 4.4% of the pump; at a declared 75 mW the weakest of 30 lines within 10 dB carries 21.6 µW, about 6.7 shot-limited bits at 10 GHz: not the 32–128 lines of high precision claimed.

**ch. 32, diffractive optics.** Supported: angular-spectrum unitarity (in physis; the propagation matrix unitary to 4 × 10⁻¹⁶); incoherent intensities add (the random-phase mean equals ⟨K, S⟩, z = −1.6); kernels are non-negative; a balanced pair's mean and variance are ⟨W, S⟩ and ⟨|W|, S⟩ under Poisson counts (z ≤ 1.6); the adjoint gradient (to 5 × 10⁻¹¹) and the indefinite quadratic form of a differential pair; the wrap depths 2.364 µm (silicon) and 13.27 µm (silica). Not supported:
- a balanced pair cancels a uniform drift only when ⟨W, 1⟩ = 0 (a log-likelihood pair shifts by δ⟨W, 1⟩ = 4328 counts for 100 photons a pixel);
- the methane bound μ ≥ 2 SNR/Δτ² is leading order: the exact Poisson count needs 0.5%, 2.5% and 10.7% more at Δτ = 0.01, 0.05 and 0.2;
- phase masks with every pixel lit give a compression matrix with orthonormal rows, so its image is not the ball of dimension 2MN: the Jacobian's rank is min(N_in + (L − 1)(N − 1), dim), stopping at 2MN − M² = 60, not 64 (N = 16, M = 2); with dark pixels it reaches 2MN_in;
- "L ≥ 2N + 1 for an arbitrary unitary": the count gives N + 1 and the rank reaches N² at L = N + 1 for N = 6;
- one relief height per pixel traces a curve on the torus of two channels' phases (9.1% of 64² cells, 2.3% of 256²), so independent coverage of [0, 2π)² is impossible.

**EC5's plume classifier.** EC5 correlates digitally; the 4f correlator reproduces its decisions on every scene, but the task is trivial: the closest templates are 26σ apart (pairwise error 5 × 10⁻³⁹). At σ = 1 EC5's score reaches 0.892 and the matched filter 0.987, since the intensity loses the sign. The detectors need about 10⁴ photons each for accuracy 1. In ambient light the 4f system reads one of n² shifts: its centre pixel gathers on average 1.8 × 10⁻⁵ of each source pixel's light, and no shift-invariant pupil can exceed c = 1/ΣW. At 1, 10, 100 and 1000 photons a pixel a camera classifies 0.97, 1.00, 1.00, 1.00; the best passive optics 0.76, 0.99, 1.00, 1.00; the shift-invariant bound 0.36, 0.47, 0.76, 0.996; the 4f pupils 0.33 to 0.47 (0.95 at 10⁵).

**ch. 33, the conversion wall.** N_crit = 30.8219 and the table's ideal column are reproduced. The table's lossy column counts the laser twice (19.840 at 0.25 dB, N = 256, against the theorem's 19.809); the theorem's lossy formula, without loss, opens at 25.3, not 30.8. Its window is (25.3, 559) at 0.10 dB and (25.3, 205) at 0.25 dB, closing at 1.18 dB. Its E_det,0 = 0.25 fJ is 1951 photons, 6.17 bits, below the chapter's own 8-bit floor (3.150 fJ, reproduced with the thresholds 24 to 24,576 photons); at that floor the windows shrink to (25.4, 438) and (25.4, 155), closing at 0.81 dB. Sub-photon-per-MAC at 8 bits needs N > 24,576, far beyond any window. E_mesh = 0.04 pJ/MAC is 25 times below the chapter's own heater figure (1 pJ/MAC, N_crit 97.8); the mesh simulator holds a general 16 × 16 matrix at 1.36 pJ/MAC (N_crit 331), a unitary at 0.64; at 20 mW per weight there is no crossover. Weight reuse: R* = E_prog/(E_CMOS − E_phot(N)) = 13,212 products for 10 nJ writes at N = 64.

**ch. 34, pre-ADC compression.** EC5's ratio 78.1327 and the compression identity are reproduced. The digital frame is dominated by memory and I/O (51%) and the passive one by the TIAs' bias (99.98%; core share 2 × 10⁻⁵), every figure declared. Against the digital matched filter, which suffices for the task, the ratio is 3.47 (2.81 without template fetches): the ADC's 3.28 µJ against the TIAs' 1.2 µJ. The passive criterion ρ > E_TIA/e is off by the number of detectors: for the matched filter it asks ρ > 18,898 where ρ = 8192 already wins; ρ > E_TIA/(K e) = 2362 agrees with the frame. Scaling to 256 × 256 × 32 gives 2500 against a CNN scaled with the samples, 111 against the matched filter and 87 for the ADC alone, if eight detectors keep the accuracy and the optics gathers enough light.

## 6. Not Built, and Why

- ch. 34's plasmonic and sensing elements, its silicon life-cycle payback and III–V recovery: no computing law (sensing and inventory).
- ch. 34's athermalisation and closed-loop drift, and its reservoir shadowing horizon: computing laws, not written for want of time; the mesh's phase errors and the delay reservoir are the places to add them.
- ch. 33's Schwinger–Keldysh action and its homomorphism into the monograph's field theory: no simulable law beyond the stochastic equations already integrated.
- ch. 32's TIA thermal-noise floor and minimum detectable plume flux: electronics and radiative transfer, outside this family.
- A trained diffractive network, broadband propagation, microring weight banks and wavelength multiplexing.

## 7. The Plan of Simulators Not Yet Written

1. **Thermal drift of a mesh** (ch. 34): heaters' time constants and a closed-loop recalibration against the fidelity of `mesh.hpp`.
2. **A trained diffractive network** on the plume task by the adjoint gradient of `DiffractiveNetwork`, against the camera and the passive bound of §5.
3. **Broadband incoherent correlation**: kernels summed over wavelengths with the relief mask's dispersion.
4. **Wavelength-parallel products** from the Kerr comb's lines, with their photon budgets.
5. **A reservoir's shadowing horizon** (ch. 34) on `delay_reservoir.hpp`.

## 8. References

Written from memory, to be checked.

- Agrawal, G. P. (2013), *Nonlinear Fiber Optics*, 5th ed., Academic Press.
- Appeltant, L. et al. (2011), Information processing using a single dynamical node as complex system, *Nature Communications* 2, 468.
- Clements, W. R., Humphreys, P. C., Metcalf, B. J., Kolthammer, W. S., Walmsley, I. A. (2016), Optimal design for universal multiport interferometers, *Optica* 3, 1460–1465.
- Goodman, J. W. (2005), *Introduction to Fourier Optics*, 3rd ed., Roberts & Company.
- Herr, T. et al. (2014), Temporal solitons in optical microresonators, *Nature Photonics* 8, 145–152.
- Huang, W. (2026), *Emerging Computing for Climate Changes*, ch. 30–34 and suite EC5 (`validate_eccc_master.py`).
- Ikeda, K. (1979), Multiple-valued stationary state and its instability of the transmitted light by a ring cavity system, *Optics Communications* 30, 257–261.
- Inagaki, T. et al. (2016), A coherent Ising machine for 2000-node optimization problems, *Science* 354, 603–606.
- Kippenberg, T. J., Gaeta, A. L., Lipson, M., Gorodetsky, M. L. (2018), Dissipative Kerr solitons in optical microresonators, *Science* 361, eaan8083.
- Larger, L. et al. (2012), Photonic information processing beyond Turing: an optoelectronic implementation of reservoir computing, *Optics Express* 20, 3241–3249.
- Leleu, T., Yamamoto, Y., McMahon, P. L., Aihara, K. (2019), Destabilization of local minima in analog spin systems by correction of amplitude heterogeneity, *Physical Review Letters* 122, 040607.
- Lin, X. et al. (2018), All-optical machine learning using diffractive deep neural networks, *Science* 361, 1004–1008.
- Lugiato, L. A., Lefever, R. (1987), Spatial dissipative structures in passive optical systems, *Physical Review Letters* 58, 2209–2211.
- McMahon, P. L. et al. (2016), A fully programmable 100-spin coherent Ising machine with all-to-all connections, *Science* 354, 614–617.
- Mezzadri, F. (2007), How to generate random matrices from the classical compact groups, *Notices of the AMS* 54, 592–604.
- Miller, D. A. B. (2013), Self-configuring universal linear optical component, *Photonics Research* 1, 1–15.
- Reck, M., Zeilinger, A., Bernstein, H. J., Bertani, P. (1994), Experimental realization of any discrete unitary operator, *Physical Review Letters* 73, 58–61.
- Shen, Y. et al. (2017), Deep learning with coherent nanophotonic circuits, *Nature Photonics* 11, 441–446.
- Sherrington, D., Kirkpatrick, S. (1975), Solvable model of a spin-glass, *Physical Review Letters* 35, 1792–1796.
- Strang, G. (1968), On the construction and comparison of difference schemes, *SIAM Journal on Numerical Analysis* 5, 506–517.
- Vander Lugt, A. (1964), Signal detection by complex spatial filtering, *IEEE Transactions on Information Theory* 10, 139–145.
- Walden, R. H. (1999), Analog-to-digital converter survey and analysis, *IEEE Journal on Selected Areas in Communications* 17, 539–550.
- Wang, Z., Marandi, A., Wen, K., Byer, R. L., Yamamoto, Y. (2013), Coherent Ising machine based on degenerate optical parametric oscillators, *Physical Review A* 88, 063853.
