# quantum: Quantum Reservoirs, Gate Registers, Rydberg Arrays and their Cryogenic Account

*Status: draft (2026-12-10): four simulators (59 checks), on two new headers of physis's `quantum` (30 checks; its decision 0030); proposed, awaiting review (ADR 0218).* Modes: reservoir, programmed, analogue. This family covers Class VII of *Emerging Computing for Climate Changes* (Huang 2026, ch. 41 to 45, suite EC7). Of the families, its computing is the least warm and the most expensive at the wall. A spin reservoir and a gate register cost little in themselves. The plant that holds a superconducting register at 15 mK, or the lasers that hold atoms in tweezers, costs a great deal. So the family states its devices and their plants together. The monograph's quantum advantages for climate are read through that account.

## 1. The Substrates

| Platform | What it carries here | Materials and reuse |
|---|---|---|
| Nuclear spins of molecules in a liquid, read as an ensemble (the proposal of Fujii and Nakajima 2017) | the spin reservoir, read in one run | magnet wire of NbTi (niobium, titanium), a bath of helium-4, copper; magnet at 4.2 K, sample near room temperature |
| Superconducting transmons in a dilution refrigerator | the gate register; the reservoir; the cryogenic account | aluminium, niobium, silicon metal, copper, helium-3 and helium-4; 15 mK, vacuum |
| Neutral atoms (rubidium) in optical tweezers, excited to Rydberg states | the analogue array; the reservoir | rubidium, gallium and aluminium (GaAs and AlGaAs laser diodes), copper; the apparatus at room temperature, ultra-high vacuum |

The marks name critical raw materials as Regulation (EU) 2024/1252 lists them (`computer/materials.hpp`). Superconducting registers are marked for helium, niobium, aluminium, silicon metal and copper. Neutral atoms are marked for gallium; rubidium is not on that list. The roles were written from general knowledge, and are to be checked against a bill of materials. Every platform is reusable. Helium-3's scarcity is recorded as a hazard of the superconducting platform: it is a product of tritium decay.

## 2. The Simulators

### 2.1 The Transverse-Field Ising Reservoir

`ising_reservoir.hpp`, after Fujii and Nakajima (2017), as ADR 0076 planned.

**The device.**
- *Hamiltonian.* N spins with H = Σ_{i<j} J_ij X_iX_j + h Σ Z_i (ħ = 1, rad/s). The couplings are drawn once, uniformly in [−J_s/2, J_s/2], from a keyed stream.
- *Input.* A scalar u ∈ [0, 1] is written every interval τ by replacing qubit 0 with √(1 − u)|0⟩ + √u|1⟩.
- *Readout.* Each input gives N·V signals ⟨Z_i⟩, read at V virtual nodes within τ.
- *Linear twin.* `run()` also returns the reservoir linearised in u about an operating point. This is its first Volterra term, evolved by the same map: the matched linear system that `tyche::learning::compare()` asks for.

**Noise and evolution.**
- *Switchable noise.* Shot noise is multinomial from S repetitions; S = 0 gives exact expectations. Amplitude damping (γ₁) and dephasing (γ_φ) act on every qubit.
- *Evolution.* Without dissipation it is exact, in the eigenbasis of H. With dissipation it uses physis's `OpenSpinEvolution`, a Strang splitting of order 2.
- *The cost of repetition.* `measurement_budget()` counts runs, injections and device time. A projective reading ends a run, so every run replays the inputs before it, either all of them or a window. An ensemble reads in one run.
- *Defaults and limits.* N = 5, V = 10, J_s = 1, h = 0.5, τ = 2. It serves N ≤ 8 closed and N ≤ 6 dissipating.

**Checks (16).**
- At J = 0, the readings and the coherence follow their closed forms, with and without dissipation, to 1e-12.
- The state keeps unit trace, Hermiticity and positivity.
- The trace distance between two driven copies never rises; it falls from 0.927 to 6.6e-08 over 300 inputs.
- At J = 0, MC₀ = 1 and the past is forgotten. Memory capacity stays within N·V (Jaeger 2002).
- The shot-noise estimate is unbiased, with variance (1 − ⟨Z⟩²)/S.
- The budget's runs, injections and device time equal their closed forms.
- The twin equals the reservoir at constant input, and its error is of second order (ratio 4 within 0.1).
- The platforms' marks are as stated in §1.

**The choice of τ.** The defaults were chosen by a sweep over h ∈ {0.1, 0.5, 1, 2} and τ ∈ {0.5, 1, 2, 4} (N = 5, V = 10, J_s = 1). It used input sequence 8 of the check's stream, with 1200 inputs, a washout of 100, training to 800, 10 taps and ridge 10⁻⁸. Its program is outside the tree.
- *Baselines.* A delay line scores NRMSE 0.3347 on NARMA-2 and 0.3789 on NARMA-5.
- *The chosen cell.* At h = 0.5, τ = 2 the reservoir scores 0.2735 (twin 0.3364) and 0.3490 (twin 0.3789). This is the only one of the sixteen cells that beats both baselines on both tasks. It is also the best of the grid on NARMA-5.
- *A better cell on NARMA-2.* (h, τ) = (0.5, 4) scores 0.2225 on NARMA-2, but 0.4183 on NARMA-5, worse than the delay line.
- *Short intervals.* At τ = 0.5 every cell is worse than the delay line on both tasks.

The check's findings use another input sequence (9), with 700 inputs, training to 450, 10 taps and ridge 10⁻⁸.

### 2.2 The Gate Processor

`gate_processor.hpp`: a register of n qubits driven by gates on physis's registers.

**The register and its noise.**
- *States.* Circuits run ideally on a state vector (n ≤ 24), or with noise on a density matrix (n ≤ 10).
- *Switchable noise.* Local depolarising follows each gate: p₁ after one-qubit gates, p₂ on both qubits of a two-qubit gate. Dephasing q falls on every qubit a gate touched, and readout flips at f.
- *How noise is applied.* Each channel is applied in closed form, so there is no integrator. This is the noise model of ch. 41's theorem "Decoherence-induced expressivity contraction".

**The variational eigensolver.**
- *Ansatz.* Layers of R_y rotations and ladders of CNOTs (Peruzzo et al. 2014; Kandala et al. 2017).
- *Optimisation.* Gradients come from the parameter-shift rule (Mitarai et al. 2018; Schuld et al. 2019), minimised by calx's BFGS.
- *Target.* The open transverse-field Ising chain of four (J = h = 1), held to exact diagonalisation.

**Measurement-based computing.** It runs on a linear cluster state (Raussendorf and Briegel 2001), with outcomes after the measurement calculus (Danos, Kashefi and Panangaden 2007). The limits are no crosstalk, leakage, coherent error or idling noise, and exact expectations rather than shots.

**Checks (10).**
- The channels follow their closed forms.
- Ch. 41's contraction by (1 − p)² a layer holds on 900 random states, and is sharp near the maximally mixed state.
- Ch. 41's trace-norm bound holds along random circuits.
- Ch. 41's depth ceiling, at its own figures, is recomputed.
- Parameter-shift gradients equal central differences.
- The eigensolver reaches E₀ = −4.7587704831 to within 2.7e-15. With noise, re-optimised, it stays above E₀.
- The cluster is stabilised by X_iZ_{i−1}Z_{i+1}.
- One hop and two adaptive hops follow the calculus.
- Ch. 42's one-hop formula is compared with the hop's output (§5).

### 2.3 The Rydberg Array

`rydberg.hpp`: N atoms at fixed places under one global drive.

**The model.**
- *Hamiltonian.* H(t) = (Ω/2) Σ X_i − Δ Σ n_i + Σ_{i<j} C₆/r_ij⁶ n_in_j, every pair's tail kept (Jaksch et al. 2000; Ebadi et al. 2021, Eq. 1).
- *Constant.* The default C₆ is that of ⁸⁷Rb 70S_{1/2}, C₆/h = 862 690 MHz µm⁶, as Ebadi et al. (2021) state it; written from memory, to be checked.
- *Switchable noise.* Decay at γ₁ is applied as amplitude damping to the ground state. Dephasing is at γ_φ. Both are exact channels in closed form.
- *Integrator.* Strang splitting: dissipators, diagonal phases, R_x(Ωδ) on every atom, phases, dissipators. Its error is O(δ²) over a fixed time. A sweep holds Ω and Δ at each step's midpoint.

**The theorem and the sweep.**
- *Ch. 42's theorem.* `mis_window()` computes its quantities: ε_tail, the longest edge and α(G). `ground_states()` and `independence_number()` find the ground states and α(G) by brute force.
- *The sweep.* Ω is ramped, and Δ swept linearly from |0…0⟩. Its success, the probability of reading a maximum independent set, is reported beside the valid and maximal sets.

**Energy.** `TweezerPower` is ch. 42's wall-plug law, P(N) = P_base + N P_opt/η_las, with the text's declared ranges and worked values:
- P_base ∈ [3, 15] kW, worked value 10 kW;
- P_opt ∈ [1, 5] mW, worked value 2 mW;
- η_las ∈ [0.05, 0.20], worked value 0.08;
- f_rep ∈ [1, 10] Hz, worked value 5 Hz.

`sweep_account()` writes the sweep into the seven-boundary account. Limits: N ≤ 20 closed and N ≤ 7 with noise; two-level atoms; perfect readout; exact probabilities.

**Checks (18, in 8 groups).**
- *Closed integrator.* Its error is 1.354e-3 at 1 ns, within physis's commutator bound of Childs et al. (2021), 6.099e-2. It is of order 2, with ratio 4.005.
- *Open integrator.* Its error against physis's exact GKSL propagator is 2.516e-5, and it is of order 2, with ratio 3.998.
- *Rabi and blockade.* Free Rabi oscillation is exact. A blockaded pair oscillates at √2Ω, with P(11) ≤ 8.55e-7.
- *Landau–Zener.* Linear sweeps leave the ground state with probabilities 0.0431, 0.2059 and 0.5911, against exp(−πΩ²/2v) = 0.0432, 0.2079 and 0.5924.
- *Decay.* It follows its closed forms to 1e-12.
- *The theorem.* It holds on 300 random unit-disk graphs.
- *The lattice tails.* The square and king's lattice tails match their closed forms through Σ(m² + n²)⁻³ = 4ζ(3)β(3), to 1e-4.
- *The 3 × 3 grid.* The window's claims are checked on it.
- *Sweeps on the grid.* Success rises with sweep time, reaching 0.9930 at 6.4 µs.
- *Wall plug.* Ch. 42's worked figures are recomputed, with the crossover and the account.

### 2.4 The Cryogenic and Fault-Tolerant Account

`cryogenics.hpp`: steady powers, with energies as powers held for a declared time. There is no noise and no integrator; every result is a closed form.

**Refrigeration.**
- *Stage work.* Lifting Q̇ from T to T_H takes Q̇(T_H − T)/(ηT) at a declared fraction η of Carnot (`computer::lift_work`).
- *Mixing chamber.* Its cooling is Q̇ = 84 ṅ T² (Pobell; from memory, to be checked).
- *The plant.* `ch44_module()` holds ch. 44's table:

  | Stage | Temperature | Load | η |
  |---|---|---|---|
  | PT1 | 50 K | 72 W | 0.12 |
  | PT2 | 4 K | 2.15 W | 0.025 |
  | still | 0.8 K | 42 mW | 0.045 |
  | cold plate | 0.1 K | 4.8 mW | 0.040 |
  | mixing chamber | 15 mK | 0.65 mW | 0.025 |

  The rest of the module, from the same table: a base of 2.41 kW, 1000 qubits, electronics of 6.50 kW, decoders of 3.20 kW, PUE 1.10, and the chip at 1 nW a qubit.

**Drive lines.**
- *Thermal occupation.* Bose's occupation n̄(f, T) is kept here, marked provisional, to move to physis.
- *Attenuators.* A matched attenuator maps n to n/A + (1 − 1/A) n̄(T). It absorbs (1 − 1/A) of the power entering it.

**Fault tolerance.**
- *The surface code.* 2d² physical qubits make a logical qubit, with p_L = A(p/p_th)^{(d+1)/2}, A = 0.1 and p_th = 10⁻², as ch. 45 declares them after Fowler et al. (2012).
- *A fault-tolerant run.* It needs 2d² N_log physical qubits at p watts each, for a declared runtime.
- *EC7's runs.* Its three catalysis runs: FeMoco (2200 logical qubits, 3.2 × 10¹⁰ T gates, 96 h), ruthenium (1650, 1.1 × 10¹⁰, 34 h) and a lithium electrolyte (1200, 4.5 × 10⁹, 14 h). Also its classical-PDE penalty.
- *The data-loading floor.* E ≥ α p c_T d³ τ N log₂(1/ε).

**The account.** `QubitModule::account()` writes the module into the seven boundaries. Memory and I/O, and consumables, are left missing because the text declares neither. Limits: steady state only; independent stages; cable conduction as a declared load; the surface-code law is a heuristic, not a decoder; runtimes are declared, not compiled.

**Checks (15, in 8 groups).**
- *The table.* Its stage works, cryostat and per-qubit power are recomputed within its rounding. The 15 mK magnification is checked too.
- *Occupations.* Bose's occupations at 300 K, 4 K and 15 mK, and the 60.18 dB, match the text's printed values.
- *Line map.* The iterated map equals the text's closed sum on 200 random cascades, and energy is conserved along the line.
- *Dilution.* 18.9 µW per mmol/s at 15 mK.
- *Surface code.* 1458 qubits and p_L(27) = 10⁻¹⁵. The least distances are confirmed by search.
- *EC7.* Its catalysis figures are recomputed to 1e-12.
- *The penalty.* 8640 MWh and 10,164.71 are recomputed from their parts, with ch. 44's 654 J and 1459 J a grid point.
- *The account.* Its total equals the module's power for an hour. The core's share is below 10⁻⁹, cooling is dominant, and two boundaries are missing.

## 3. Tasks and their Lowering

- **Filters and learning** go to the reservoir. The input is written into qubit 0 each interval; a linear readout of the N·V signals is trained by `tyche::learning`.
- **Functions and energies** go to the gate processor. A circuit's outcome probabilities answer a function. An energy is minimised by the variational eigensolver over a Pauli sum.
- **Energies and phenomena** go to the Rydberg array. A graph is compiled as atoms whose unit disks give its edges. An adiabatic sweep reads its maximum independent sets, and the theorem's window says whether the final Hamiltonian's ground states are those sets.
- **The cryogenic account accepts no task.** It is a plant, attached to a run's energy as its wall-plug account.

The family's headers need these targets:
- physis: `physis::quantum` (which brings `physis::dynamics`, and so calx's `linalg` and `random`) and `physis::units`;
- calx: `calx::optimisation`;
- the domain: `physical_computing::runtime` and `physical_computing::computer`;
- for the reservoir's check, `tyche::learning`.

## 4. What the Foundations Gained and Must Gain

**What they gained:**
- *physis `quantum/registers.hpp`* (12 checks). Registers of qubits as vectors and density matrices; gates applied in place; Pauli strings; partial traces; reset and replacement of a qubit; local channels in Kraus form; measurement drawn from calx's keyed streams.
- *physis `quantum/spin_models.hpp`* (18 checks). Hamiltonians as sums of Pauli strings, with exact products. The lattices are the transverse-field Ising chain (free-fermion ground energy, Pfeuty 1970), Ising with any couplings, the XXZ chain and Rydberg atoms. Evolution is exact by diagonalisation, or by a second-order product formula with the commutator bound of Childs et al. (2021). Open evolution under local dissipators uses Strang splitting, with the dissipators in closed form, and a dense matrix product.

**What they must gain:**
- Bose's occupation n̄(f, T), now provisional in `cryogenics.hpp`, belongs in physis.
- registers.hpp's bit of a basis index is in a detail namespace, so `rydberg.hpp` keeps its own copy, `atom_bit`. A public form would remove it.
- A stabiliser representation, for Clifford circuits beyond 24 qubits (Gottesman–Knill, ch. 42).
- Symmetry sectors or a Lanczos method, for spin models beyond n = 10.
- A truncated bosonic mode with loss, when a device needs it (§6).

## 5. How the Monograph's Claims Fared

### 5.1 Chapter 41: Decoherence and Expressivity

**Supported.**
- *Contraction.* A depolarising layer contracts the relative entropy to the maximally mixed state by at least (1 − p)². On random states the largest ratio found lies 0.000147 below (1 − p)², so the bound is sharp.
- *The trace-norm bound.* It holds; the trace norm reaches at most 0.787 of it.
- *The depth ceiling.* At the text's figures it is L_max = 9583, which the text gives as about 9,600.

### 5.2 Chapter 42: Measurement-Based Computing and Rydberg Arrays

**Measurement-based computing (not supported).** The one-hop formula H R_z(α)ψ reverses the sign of the rotation. The measurement gives H P(−α)ψ, and for ψ = |+⟩ the text's output has fidelity cos²α with it, 1/2 at α = π/4.

**The theorem on unit-disk graphs (supported).**
- It holds on all 300 random unit-disk graphs: 135 have a window, 25 have a detuning meeting both conditions, and 800 detunings were tested without a failure.
- Its second condition is needed. In 10 graphs the ground state inside the window is maximal but not maximum.

**Its claims on lattices (not supported).**
- *Square lattice.* The window's ratio (C₆/a⁶)/ε_tail is 1.518, not the text's margin of 8, which is the ratio of one diagonal pair. Optimality needs α < 3.04.
- *King's lattice* (the graphs of Ebadi et al. 2022). ε_tail/(C₆/R_edge⁶) = 1.271 > 1, so the window is empty in the bulk.
- *The 3 × 3 grid.* No detuning meets both conditions (½αε_tail = 1.25 > 1), yet the ground state is the maximum independent set throughout (0.5, 1) in units of C₆/a⁶. The theorem is sufficient, not necessary.

**Sweeps on the 3 × 3 grid** (a = 6 µm, Ω_max = 2π × 4 MHz). Success is 0.0119, 0.1589, 0.6909 and 0.9930 at 0.1, 0.4, 1.6 and 6.4 µs, so the adiabatic limit is approached only past 1.6 µs.

**Sweeps on a 2 × 3 grid**, success at 0.4, 1.6 and 4.8 µs:

| Noise | 0.4 µs | 1.6 µs | 4.8 µs |
|---|---|---|---|
| none | 0.5602 | 0.9801 | 0.9973 |
| decay at 1/(100 µs) | not run | not run | 0.9619 |
| decay and dephasing at 1/(5 µs) | 0.5364 | 0.7785 | 0.5201 |

With dephasing, the longest sweep does worse than the middle one.

**Decoherence of the array (not supported).** With the text's γ = 10⁴ s⁻¹ and T = 5 µs, NγT reaches 1 at N = 20, not about 10³. At N = 10³ it is 50.

**The wall-plug law.** Its worked figures are reproduced: 25 mW an atom, P(10⁴) = 10.25 kW, and a ratio of 24.39 to 25 W a superconducting qubit. Its ranges are not:
- *Power an atom.* The declared ranges give 0.005 to 0.100 W, not 0.02 to 0.05 W.
- *Ratio to 25 W.* 250 to 5000, not 500 to 1250.
- *Energy of 10⁵ shots.* 0.0083 to 0.4167 MWh, not 0.001 to 0.05 MWh.
- *The worked example.* 10.25 kW over 2 × 10⁴ s gives 0.0569 MWh. The text's 0.0556 MWh equals P_base alone, and both lie outside the text's own range.

**Advantage over superconducting qubits (not supported below 400 atoms).**
- *Crossover.* It lies at 400.4 atoms: below it the tweezers draw more. At 100 atoms they draw 10,002.5 W against 2,500 W.
- *What the account covers.* Five of the seven boundaries are missing, and the core's share is 0. The excitation lasers, the computation itself, are not declared.

### 5.3 Chapter 44: The Cryogenic Wall Plug

**Reproduced.** The table gives 24.9732 W a qubit (the text: 24.97 and 25.0). The stage works are reproduced: 3000.00, 6364.00, 349.07, 359.88 and 519.97 W, a cryostat of 13,002.9 W and a module of 24,973.2 W.

**Departures in the table.**
- *The PUE line.* It should read 2270.3 W, not 2.30 kW.
- *The Carnot floor.* For the declared loads it is 562.2 W.

**The mixing chamber (not supported).**
- *The load.* The table's 0.65 mW per 1000 qubits is 11.5 to 34.4 times the text's 20 to 60 µW a cryostat.
- *Refrigerators needed.* At 3 mmol/s it needs 12 refrigerators (18.9 µW per mmol/s at 15 mK). At the text's 10 to 15 kW of compressors each, they draw 120 to 180 kW per 1000 qubits, against the table's 13.0 kW cryostat.
- *At 100 mK.* The law gives 840 to 2520 µW at 1 to 3 mmol/s, against the text's 400 to 1000 µW.

**Drive lines at 6 GHz (not supported).**
- *The text's cascade.* 20/20/20 dB leaves n_eff = 2.957e-3, above the text's bound of 10⁻³. 20/20/30 dB meets it, at 2.957e-4.
- *Attenuation below 4 K.* The 4 K noise needs 41.27 dB there; the text's cascade gives 40.

**Data loading.**
- *Reproduced.* The floor of 654 J and the classical 1459 J a grid point.
- *Not supported.* A thousand invocations cost 380.9 MWh, not "past 8,640 MWh". Reaching 8,640 MWh takes 22,683 invocations.

**Smaller departures.**
- *Cryo-CMOS break-even.* 3.0 to 48 mW a qubit, against 3 to 20 mW.
- *Carnot ratio.* 168.1 between 2.5 K and 15 mK, against 167.
- *Bose at 0.1 K.* The occupation is 0.05950, printed as 0.0596.

**The account of the module.**
- *Total.* 8.99 × 10⁷ J an hour.
- *Shares.* The core (the chip's 1 nW a qubit) holds a share of 4.40e-11. Cooling dominates.
- *What it covers.* Memory and I/O, and consumables, are missing; helium is marked.

### 5.4 Chapter 45 and Suite EC7: Fault Tolerance

**Reproduced.** At d = 27, 2d² = 1458 and p_L = 10⁻¹⁵. EC7's physical qubits, megawatts and megawatt-hours for its three catalysis runs are reproduced to 1e-12. The energy a T gate is 866.1 J (FeMoco), 669.2 J (ruthenium) and 489.9 J (lithium). The factory ratios c_dist/F these imply are consistent (0.400, 0.412, 0.415). One logical qubit-cycle costs 0.03645 J.

**FeMoco at d = 27 (not supported).** The run expects 0.760 logical failures, where the text requires at most 0.5. The least distance for 0.5 is 29.

**Fault-tolerance roadmaps (not supported).**
- *At p = 10⁻⁴.* The least distance is 13, not 15. Physical qubits fall 4.31-fold and energy 8.96-fold, not 3.24 and 5.83.
- *At p = 3 × 10⁻³.* It is 53, not 55. Physical qubits rise 3.853-fold and energy 7.564-fold, not 4.15 and 8.45.

**The 10,164.71-fold penalty on classical PDEs.**
- *Reproduced from its parts.* 1.92 × 10⁷ physical qubits × 25 W × 18 h, against 0.85 MWh: 8640 MWh.
- *What is declared.* The 18 h and the 0.85 MWh are declared, not derived.
- *From logical qubits.* The stated 10⁴ logical qubits give 6561 MWh and a ratio of 7718.8; 1.3 × 10⁴ give 10,034.5. The 1.92 × 10⁷ physical qubits are 13,169 logical.

### 5.5 The Reservoir

No claim of ch. 41 to 45 concerns a quantum reservoir. This is ADR 0076's plan, read against the shared benchmark (output of the check, input sequence 9). NRMSE is given, with the twin and delay line in brackets.

| Case | NARMA-2 | Gain | NARMA-5 | Gain | Memory capacity (twin) |
|---|---|---|---|---|---|
| N = 5, V = 10, τ = 1 | 0.394 (0.391, 0.341) | 0.87 | 0.564 (0.736, 0.396) | 0.70 | 12.16 (11.76) |
| N = 5, V = 10, τ = 2 | 0.253 (0.359, 0.341) | 1.35 | 0.391 (0.399, 0.396) | 1.01 | 10.90 (20.17) |
| the same with S = 1000 shots | | 0.62 | | 0.63 | 4.76 |
| N = 4, V = 5, τ = 2 | | 1.15 | | 0.79 | 8.39 (16.19) |
| the same with γ₁ = γ_φ = 0.05 | | 1.34 | | 0.83 | 6.80 (14.66) |

What the table shows:
- *Where it wins.* At its chosen interval the reservoir beats both matched baselines on NARMA-2 and ties on NARMA-5. At τ = 1 it loses.
- *Memory.* The linear twin has more memory capacity at τ = 2.
- *Shot noise.* A thousand shots a reading lose the advantage.
- *The cost of repetition.* Read by repetition on one device, with a window of 20 inputs, the run of the findings costs 7,000,000 runs and 144,900,000 injections, or 1.42 × 10⁸ τ of device time. An ensemble read in one run avoids this, as the paper proposes.
- *Dissipation.* Mild dissipation does not destroy the advantage on NARMA-2.

## 6. What Was Not Built, and Why

**Chapter 41.**
- *A bosonic register* (`bosonic.hpp`). Ch. 41's bosonic–fermionic Fock homomorphisms describe molecular Hamiltonians, not a device to simulate.
- *Encodings and field theory.* The Jordan–Wigner and Bravyi–Kitaev encodings are methods of mapping, not substrates. The Schwinger–Keldysh path integrals and their reduction to MSRJD are field theory.
- *Dark states and the quantum TUR.* Dark-state projectors and the quantum thermodynamic uncertainty relation need laws physis does not hold, and were left for physis.
- *H₂ in a minimal basis.* The gate processor's eigensolver targets an Ising chain, since H₂'s Pauli coefficients could not be stated with certainty from memory.

**Chapter 42.**
- *Resource estimates.* Clifford grammars and Gottesman–Knill simulation need a stabiliser representation (§4). Solovay–Kitaev synthesis, magic-state distillation, lattice surgery and double-factorised qubitisation are resource estimates, not devices.
- *Graph-state and lattice-gauge parts.* Gflow on general graph states, and feed-forward latency, are not built; only the linear cluster is. The lattice-gauge and ring-exchange constraints on Rydberg arrays are not built.

**Chapter 43** (`resources.hpp`). The catalysis niche's active-space scaling is an estimate, not a device. Its runs enter only through EC7's figures in §2.4. Microkinetic networks, Marcus rates and ionic conduction are chemistry, not computing substrates.

**Chapter 44.** QRAM's space-time volume is built only as the data-loading floor. Carleman linearisation of turbulence is a method for PDEs, not a substrate. The cryogenic thermodynamic uncertainty relation is not built.

**Chapter 45.**
- *Supply, life cycle and governance.* The helium-3 fleet bound, life-cycle payback, governance and the multiplier of open licensing are about supply, policy and institutions, not computation.
- *Outages.* Ride-through needs a model of the cryostat's warming, which the text does not declare.
- *Unitary solvers.* The obstruction to unitary solvers of chaotic flows is a theorem about algorithms.

**The author's related reports.**
- *The phase-encoded quantum spiking neuron* is already in the neuroscience domain (`domains/neuroscience/snn/include/neuroscience/snn/models/phase_quantum.hpp`, beside `quantum.hpp`). This domain does not include neuroscience's headers, so it is not duplicated.
- *The report on open quantum systems in urban climate resilience* was read only by its headings. Its Scope A applies open-system operator calculi to urban climate, a model rather than a computing substrate. Its urban applications are not implemented.

**The plan of ADR 0076** (a transverse-field Ising reservoir first, after Fujii and Nakajima 2017) is carried out in §2.1. Still planned:
- a reservoir on Rydberg atoms, combining §2.1 and §2.3;
- shots for the gate processor and the array;
- a decoder's simulation in place of the surface-code law.

## 7. References

Written from memory, to be checked.

- Childs, A. M., Su, Y., Tran, M. C., Wiebe, N. and Zhu, S. (2021). Theory of Trotter error with commutator scaling. *Physical Review X* 11, 011020.
- Danos, V., Kashefi, E. and Panangaden, P. (2007). The measurement calculus. *Journal of the ACM* 54, 8.
- Ebadi, S. et al. (2021). Quantum phases of matter on a 256-atom programmable quantum simulator. *Nature* 595, 227–232.
- Ebadi, S. et al. (2022). Quantum optimization of maximum independent set using Rydberg atom arrays. *Science* 376, 1209–1215.
- Fowler, A. G., Mariantoni, M., Martinis, J. M. and Cleland, A. N. (2012). Surface codes: towards practical large-scale quantum computation. *Physical Review A* 86, 032324.
- Fujii, K. and Nakajima, K. (2017). Harnessing disordered-ensemble quantum dynamics for machine learning. *Physical Review Applied* 8, 024030.
- Huang, W. (2026). *Emerging Computing for Climate Changes*, ch. 41 to 45 and suite EC7 (the monograph whose claims §5 tests).
- Jaeger, H. (2002). Short term memory in echo state networks. GMD Report 152.
- Jaksch, D., Cirac, J. I., Zoller, P., Rolston, S. L., Côté, R. and Lukin, M. D. (2000). Fast quantum gates for neutral atoms. *Physical Review Letters* 85, 2208–2211.
- Kandala, A. et al. (2017). Hardware-efficient variational quantum eigensolver for small molecules and quantum magnets. *Nature* 549, 242–246.
- Mitarai, K., Negoro, M., Kitagawa, M. and Fujii, K. (2018). Quantum circuit learning. *Physical Review A* 98, 032309.
- Mujal, P. et al. (2021). Opportunities in quantum reservoir computing and extreme learning machines. *Advanced Quantum Technologies* 4, 2100027.
- Nakajima, K., Fujii, K., Negoro, M., Mitarai, K. and Kitagawa, M. (2019). Boosting computational power through spatial multiplexing in quantum reservoir computing. *Physical Review Applied* 11, 034021.
- Nielsen, M. A. and Chuang, I. L. (2010). *Quantum Computation and Quantum Information*, 10th anniversary edition. Cambridge University Press.
- Peruzzo, A. et al. (2014). A variational eigenvalue solver on a photonic quantum processor. *Nature Communications* 5, 4213.
- Pfeuty, P. (1970). The one-dimensional Ising model with a transverse field. *Annals of Physics* 57, 79–90.
- Pobell, F. *Matter and Methods at Low Temperatures*. Springer (the dilution refrigerator's cooling power, ch. 7).
- Raussendorf, R. and Briegel, H. J. (2001). A one-way quantum computer. *Physical Review Letters* 86, 5188–5191.
- Schuld, M., Bergholm, V., Gogolin, C., Izaac, J. and Killoran, N. (2019). Evaluating analytic gradients on quantum hardware. *Physical Review A* 99, 032331.
