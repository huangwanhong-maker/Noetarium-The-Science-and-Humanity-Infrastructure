# infrastructure: Networks a City Runs as Computers: the Power Grid and District Heating

*Status: draft (2026-12-10): two simulators (16 checks), on four new headers of physis (its decision 0030); proposed, awaiting review (ADR 0218).*

Networks a city already runs, read as computers, after *Emerging Computing for Climate Changes*, class XII
(ch. 68–69, suite EC13). The family is planned with the domain (ADR 0076); this is its first content.

## 1. Substrates

- **An AC power network** (ch. 68, EC13). Synchronous machines and grid-forming inverters on lossless lines obey
  the swing equation. With droop alone, a locked network turns at Ω = ΣP/ΣD: it computes the average of its
  deficit and shares it out by each bus's damping. The chapter's question is whether local droop or a centralised
  controller whose commands arrive late keeps it synchronous after the loss of generation.
  - Materials: copper (conductors, windings), aluminium (overhead lines), silicon metal (inverters).
  - Hazards: high voltage and the energy stored in rotating machines.
- **A district-heating network** (ch. 69). Each pipe is a delay line with loss, and junctions mix by enthalpy.
  The chapter reads the network as a fading-memory filter.
  - Materials: steel pipes, polyurethane insulation, copper heat exchangers.
  - Hazard: hot pressurised water.

## 2. Simulators

### 2.1 `power_grid.hpp`: the swing-equation network and its delay boundary

- **Model.** Mᵢωᵢ' = Pᵢ(t) + uᵢ(t) − fDᵢωᵢ − ΣⱼKᵢⱼ sin(θᵢ − θⱼ), on physis's `InertialOscillators` (Filatrella,
  Nielsen and Pedersen 2008; Kundur 1994). `ec13()` builds the chapter's twelve-bus grid. The actions on the
  controlled buses come in three kinds:
  - droop alone;
  - the suite's ramp, a feedforward of the exact deficit;
  - a centralised controller u = −kωᵢ(t − τ).
- **The delay boundary.** It is found by D-subdivision, as the zeros on the unit circle of the polynomial
  Q(z) = det(L − ω²M + iωF + iωkzE).
  - Q's coefficients come from r + 1 values on the circle and its roots from Durand and Kerner's iteration.
  - Crossings are found by counting the roots inside |z| = 1 and located by bisection.
  - `aggregate_critical_delay()` is the chapter's one-mode closed form.
- **Integrator.** Without delay, RK4. With a delay, physis's `DelayIntegrator` (the method of steps, RK4 with cubic
  Hermite interpolation). The fault's regime is decided at the start of each step.
- **Noise (switchable).** Load injections are held over an interval and drawn from calx's keyed stream.
- **Limits.** Lossless lines with no voltages or reactive power; no protection, line limits or cascades; one
  constant delay, unsampled; loads at constant power.
- **Stands on.** physis `dynamics` (`inertial_oscillators`, `flows`, `delay`), calx `linalg` and `random`; the
  check uses the domain's `computer/wallplug.hpp`. The complex determinant and the polynomial roots in its
  `detail` namespace are general numerics, marked provisional: to move to calx.
- **Checks (10, passing).**
  - The chapter's static numbers, to their printed digits.
  - Droop as averaging, against the closed form and Newton's power flow, to 5.8 × 10⁻¹⁵.
  - The energy identity, to 1.0 × 10⁻⁸ of the dissipation.
  - The wall-plug account.
  - The suite's Euler transcribed and its six numbers reproduced.
  - Droop alone without the oracle.
  - D-subdivision against closed forms for one bus and a path of five, to 5.5 × 10⁻¹⁴.
  - The suite's controller: its critical delay, confirmed nonlinearly.
  - Full damping: a finite critical delay, confirmed nonlinearly.
  - The cloud scenario integrated accurately.

### 2.2 `urban_fabric.hpp`: the district-heating network

- **Model.** The plug-flow solution of each pipe, T_out − T_soil = e^{−μ}(T_in(t − τ) − T_soil), with τ = AL/Q
  and μ = UL/(ρc_pQ) (the node method).
  - Junctions mix by enthalpy, with injected or extracted powers.
  - Plants are nodes at an imposed temperature.
  - Flows are inputs. A hydraulic solution belongs to physis's networks of conduits and the civil-engineering
    domain, and none is solved here.
- **Declared parameters.** Illustrative, written from memory and to be checked:
  - pipes of 700 to 2000 m at 0.6 to 1 m/s, with U = 0.3 W m⁻¹ K⁻¹;
  - soil at 10 °C and supply at 80 °C;
  - consumers of 200 and 150 kW;
  - water at ρ = 983.2 kg/m³ and c_p = 4185 J kg⁻¹ K⁻¹.
- **Integrator.** Each pipe keeps its inlet's history and reads it at t − τ by linear interpolation. This is exact
  when τ is a whole number of steps, and otherwise within (dt²/8) max|T_in''|.
- **Noise.** None in the network.
- **Limits.** Steady flows; no axial dispersion (its effect is checked against the closed form); no wall heat
  capacity; consumers as declared powers; no phase-change buffers.
- **Stands on.** The domain's runtime only; the check uses `tyche::learning` and calx `random`.
- **Checks (6, passing).**
  - One pipe exact, to 5.7 × 10⁻¹⁴ K.
  - A fractional transit within the interpolation's bound (0.93 of it).
  - Against van Genuchten and Alves's dispersive pipe at Pe = 10⁴, relative error 5.1 × 10⁻⁵.
  - The steady enthalpy balance, to 10⁻¹⁴.
  - Memory: the flush and the chapter's bound.
  - The network as a reservoir beside delay lines.

## 3. Tasks Accepted

- **`power_grid`: `function` and `phenomenon`.** The average of the deficit is the function computed; synchrony
  after a fault is the phenomenon judged.
- **`urban_fabric`: `filter` and `learning`.** The supply temperature goes in and the junction temperatures come
  out. As a reservoir, it is lowered through `tyche::learning` beside a linear twin and tapped delay lines.

## 4. Foundations Gained

- **physis `dynamics/inertial_oscillators.hpp`** (17 checks), on calx `linalg` (dense, eigenvalues) and physis's
  `flows`. It holds:
  - the second-order Kuramoto model, the swing equation, with optional lagged governors;
  - the synchronous frequency;
  - the two-node locking condition in closed form;
  - the weighted Laplacian and its pseudoinverse, and Dörfler's stress;
  - locked states by Newton's method;
  - the linearised spectrum and its stability margin;
  - the aggregate frequency response.
  The Fiedler value, the order parameter and the energy identity are computed in `power_grid.hpp` and its check.
- **Gained here, to move to calx.** The provisional complex determinant and polynomial roots of `power_grid.hpp`.

## 5. How the Monograph's Claims Fared

### 5.1 The power grid (EC13)

- **Reproduced:**
  - the static numbers: λ₂ = 3.652673, λ_max = 22.0746, stress 0.569819 before the fault and 0.583051 after it,
    edge angle 0.613310 rad, order 0.950291;
  - the suite's six dynamic numbers, by a transcription of its explicit Euler steps.
- **The "physical droop" scenario is not droop.** It supplies the exact deficit through a feedforward that knows
  it; with it the frequency returns to zero.
  - **Droop alone holds the grid.** With no oracle it keeps |Δf| at 0.0323 Hz and r ≥ 0.952 from the suite's
    start, and 0.0170 Hz from the locked state. It settles at Ω = −1.05/15.6 rad/s, that is −0.0107 Hz, as
    averaging requires.
  - **The suite's 0.0343 Hz is mostly start-up.** It measures mostly the transient from θ = 0, not the fault.
- **The chapter's critical delays are wrong for the network.** They are 0.718 s for one bus and 1.301 s for the
  aggregate. With the suite's controller (f = 0.15, k = 2.8) the network's critical delay is τ* = 0.3268 s. The
  nonlinear network confirms it: it decays at 0.85τ* (rate −0.121 s⁻¹) and grows at 1.15τ* (+0.072 s⁻¹).
- **"Stable for every delay when D ≥ κ" fails in the network.** With full damping (ΣD = 15.6 ≥ Σk = 11.2) the
  critical delay is 0.5048 s, confirmed the same way (−0.126 and +0.092 s⁻¹). The network is free of delay limits
  only for k ≤ 2.140 per generator. The theorem holds for the centre-of-inertia mode alone, and the controlled
  buses' own modes cross first.
- **The cloud scenario's collapse is confirmed.** With the 1.2 s delay, integrated by RK4 for delay equations, the
  network loses synchrony: |Δf| = 1.111 Hz, r_min = 0.189, r_final = 0.415. The chapter gives r = 0.111521 and
  1.0125 Hz.
- **The 450× cannot be judged.** The model supports only the core term of the wall-plug account, the energy the
  damping dissipates. That is 0.0391 p.u.·s against 70 p.u.·s delivered to the loads, a share of 5.6 × 10⁻⁴. The
  other six boundaries are missing.

### 5.2 The district-heating network (ch. 69)

- **The pipe is a delay line with loss.** It is exact where the transit is a whole number of steps (τ = 1000 s,
  μ = 0.00232 per km). At the chapter's Péclet number of 10⁴, axial dispersion smears a front over 1.41% of the
  delay (σ = 14.1 s on 1000 s), as the closed form predicts.
- **The steady balance closes.** The plant supplies 501.9 kW, of which 350 kW is drawn and 151.9 kW lost to the
  ground; the return is at 77.2 °C.
- **Memory is not the chapter's horizon.** The chapter's fading-memory horizon is τ_max/μ_min = 11.34 days.
  - **With the supply temperature imposed, memory is finite.** Two contents become exactly indistinguishable once
    the longest path has been flushed, after 6571 s.
  - **With the water recirculating, losses set it.** When the plant injects heat instead, a uniform discrepancy
    keeps 0.876 of its start after ten passes of the loop (18.25 h). This lies within the chapter's bound, and
    only losses remove it.
- **The network is not a useful reservoir.** On NARMA-10 its junction temperatures reach a held-out NRMSE of
  1.004. A tapped delay line of 5 taps reaches 0.818 and one of 102 taps 0.399. Its signals are delayed and
  interpolated copies of the input.
- **The 220× on W8 was not judged.** It is credited to the loops with phase-change buffers and wax valves, and
  the buffers are not modelled (§6). Building the account would also need figures at each of ch. 5's seven
  boundaries, and none was taken from the chapter in this round.

## 6. Not Built, and Why

- **Hydraulic networks (Hazen–Williams equilibrium, Saint-Venant stormwater; ch. 69).** physis's networks of
  conduits and the civil-engineering domain already hold the pressurised networks; a second solver would duplicate
  them, and the thermal claims need only the flows. Stormwater is not built.
- **Phase-change buffers (ch. 69).** A Stefan problem, which belongs to the thermal family (the monograph's ch. 21,
  EC1).
- **Mobility corridors as conservation-law wave computers (ch. 69).** The law is physis's kinematic waves, and urban
  science's `movement` holds walkers. The chapter describes no device beyond the law.
- **Cross-infrastructure coupling and the urban renormalisation (ch. 69).** These have no closed model to integrate.
- **Braess's paradox in grids, and the synchronisation grammar (ch. 68).** Braess's paradox needs a sweep of line
  additions with power flow, not done in this round; nomos holds Braess's paradox for routing games. The grammar
  is not a substrate.
- **Voltages, reactive power, protection and cascades in the grid.** They need a full AC power flow, which the
  foundations lack.

## 7. Plan of Simulators Not Yet Written

- **A grid with sampled, quantised control.** To see whether sampling moves the delay boundary found here.
- **A heating network with flows that change in time.** The transit then depends on the history of the flow, and
  memory changes.
- **Braess's paradox on the twelve-bus grid.** Adding a line that lowers the order, found by sweeping candidate
  lines.

## 8. References (written from memory, to be checked)

- Filatrella, G., Nielsen, A. H. and Pedersen, N. F. (2008). Analysis of a power grid using a Kuramoto-like model.
  *Eur. Phys. J. B* 61, 485–491.
- Kundur, P. (1994). *Power System Stability and Control*. McGraw-Hill.
- Dörfler, F., Chertkov, M. and Bullo, F. (2013). Synchronization in complex oscillator networks and smart grids.
  *Proc. Natl. Acad. Sci. USA* 110, 2005–2010.
- Michiels, W. and Niculescu, S.-I. (2007). *Stability and Stabilization of Time-Delay Systems*. SIAM.
- Bellen, A. and Zennaro, M. (2003). *Numerical Methods for Delay Differential Equations*. Oxford University Press.
- Kerner, I. O. (1966). Ein Gesamtschrittverfahren zur Berechnung der Nullstellen von Polynomen. *Numer. Math.* 8,
  290–294.
- van Genuchten, M. Th. and Alves, W. J. (1982). Analytical solutions of the one-dimensional convective–dispersive
  solute transport equation. USDA Technical Bulletin 1661.
- Benonysson, A. (1991). Dynamic modelling and operational optimization of district heating systems. PhD thesis,
  Technical University of Denmark.
- Frederiksen, S. and Werner, S. (2013). *District Heating and Cooling*. Studentlitteratur.
- Atiya, A. F. and Parlos, A. G. (2000). New results on recurrent network training. *IEEE Trans. Neural Netw.* 11,
  697–709.
