# fluids: Water and Interfaces as Computers

*Status: draft (2026-11-06): the nine simulators below are written, each with its check program (59 checks), on physis's decision 0022; since 2026-12-10 seven more from Class III of the monograph (§6, 107 checks) and seven from the author's fluid-computing manuscripts (§7, 61 checks; ADR 0218, proposed). Changes from the plan: the tank's forcing conserves volume, since a plunger adds no water, so the echo state property holds for every departure but the mean level; the rotating tank is a channel by images, since a periodic box admits modes the walls forbid, and its transition is stated per azimuthal wavenumber, Θ_m = 16/(π² + (mL/R)²).* Modes: analogue, reservoir, programmed. **Depth:** the deepest family for the atmosphere and the ocean. Water obeys the Navier–Stokes equations, and a tank stands for its target by similarity (theory note §1.6). The greenest family: water, heat, soap and a turntable, all reusable. Its readings, mostly by camera, carry the cost of conversion.

## 1. The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| Water in a tank (Fernando and Sojakka 2003) | interfering waves as a reservoir | water, motors, a camera |
| Convection cells | rolls, hexagons, spiral defect chaos; Lorenz's chaos as their truncation | water or oil, heat |
| Rotating, stratified tanks (Fultz et al. 1959; Hide and Mason 1975) | baroclinic waves, vacillation, geostrophic turbulence: the general circulation in a tank | water, heat, a turntable |
| Faraday waves; walking droplets (Couder and Fort 2006; Bush 2015) | parametric instability, quasipatterns; pilot-wave dynamics | water or silicone oil on a shaker |
| Capillary and foam networks | imbibition; coarsening and topological rearrangements | soap, water, air; a foam coarsens for good, but is cheaply remade |
| Microfluidic bubble logic (Prakash and Gershenfeld 2007) | bubbles as bits; logic, memory, timing | channels in polymer, air, water |
| Phillips's hydraulic machine (Phillips 1950) | the circular flow of income, in water | tanks and valves |

## 2. The Simulators

1. **The tank.** A damped linear wave equation of the surface on a grid (physis `continuum`), driven by motors as point sources, read by a camera as a thresholded image. Checks:
   - mode frequencies $\omega_{mn} = c\pi\sqrt{(m/L_x)^2 + (n/L_y)^2}$;
   - the damping rate;
   - the balance of energy.
2. **The convection cell.** The linear stability of Boussinesq convection (physis `continuum`), and Lorenz's three-mode truncation (Saltzman 1962; Lorenz 1963) mapped from the cell's Rayleigh number, Prandtl number and wavenumber $a$: $r = Ra/Ra_c^{\text{free}}$, $\sigma = Pr$, $b = 4/(1 + a^2)$. Checks:
   - $Ra_c = 1707.76$ at $a = 3.117$ between rigid plates, and $27\pi^4/4$ at $a = \pi/\sqrt2$ between free ones (Chandrasekhar 1961);
   - the map returns Lorenz's $b = 8/3$ at $a^2 = 1/2$.
3. **The rotating tank.** Two-layer quasi-geostrophic flow in a periodic channel (physis `continuum`), relaxed towards an imposed shear and damped by Ekman friction. The tank's rotation, temperature contrast, depth, gap, viscosity and expansion are mapped to its thermal Rossby and Taylor numbers, and so to the model's deformation wavenumber and forcing. Checks:
   - Phillips's growth rates $\sigma = kU\sqrt{(k_d^2 - K^2)/(k_d^2 + K^2)}$ for $K < k_d$;
   - energy and enstrophy conserved when forcing and friction are switched off;
   - the sequence of regimes against Hide and Mason's diagram, qualitatively.
4. **Faraday waves.** Each surface mode is a damped Mathieu oscillator, $\omega_0^2 = (gk + \sigma k^3/\rho)\tanh kh$, forced at $\Omega$. Floquet multipliers (physis `dynamics`) give the tongues of instability. Checks:
   - the subharmonic response at $\Omega = 2\omega_0$;
   - the threshold against Benjamin and Ursell's tongues at small damping.
5. **Walking droplets.** The stroboscopic model of Oza, Rosales and Bush (2013), $\kappa\ddot x + \dot x = \beta\int_{-\infty}^t J_1(|x(t) - x(s)|)\,\frac{x(t) - x(s)}{|x(t) - x(s)|}\,e^{-(t - s)}\,ds$. Checks:
   - walking begins at $\beta = 2$, at the steady speed $u = \frac{1}{\sqrt2}\sqrt{2\beta - 1 - \sqrt{1 + 4\beta}}$;
   - the model's interference is not taken as shown, after Andersen et al. (2015).
6. **Capillary networks.** Washburn's imbibition, $L^2 = \gamma r\cos\theta\, t/(2\mu)$, in each tube, and Hagen–Poiseuille conductances $\pi r^4/(8\mu L)$ in a Kirchhoff network (physis `discretisation`). Checks: Washburn's law; conductances in series and in parallel.
7. **Foams.** Two-dimensional coarsening by a Potts model (physis `statistical_mechanics`; Glazier, Anderson and Grest 1990). Checks:
   - von Neumann's law, $\dot A \propto (n - 6)$, in the mean over cells of $n$ sides;
   - the mean area growing linearly in time.
8. **Bubble logic.** A discrete-event model of bubbles at junctions, each bubble raising its channel's resistance. Provisional. Checks: the truth tables of AND, OR and NOT; bubbles conserved.
9. **Phillips's machine.** Tanks and linear valves conjugate to an income–expenditure model. Checks:
   - the steady income equals autonomous spending over $1 - c$, the multiplier;
   - the time constant;
   - the conjugacy of levels and flows to income and spending.

## 3. Tasks and their Lowering

- **Phenomena and flows** (simulators 2 to 5): the similarity map from target to tank, by its dimensionless groups.
- **Filters** (simulator 1).
- **Functions** (simulator 8).
- **Analogues** of models (simulator 9).

## 4. What the Foundations Must Gain

- physis `continuum`: linear waves in a basin, the linear stability of convection, two-layer quasi-geostrophic flow;
- physis `dynamics`: Floquet multipliers;
- physis `statistical_mechanics`: the Potts model;
- physis `discretisation`: Kirchhoff networks.

## 5. References

- Fernando and Sojakka (2003); Chandrasekhar (1961); Fultz et al. (1959); Hide and Mason (1975); Couder and Fort (2006); Bush (2015); Andersen et al. (2015); von Neumann (1952); Phillips (1950): in the theory note.
- Benjamin, T. B. and Ursell, F. (1954), The stability of the plane free surface of a liquid in vertical periodic motion, *Proceedings of the Royal Society A* 225, 505–515.
- Glazier, J. A., Anderson, M. P. and Grest, G. S. (1990), Coarsening in the two-dimensional soap froth and the large-Q Potts model: a detailed comparison, *Philosophical Magazine B* 62, 615–645.
- Lorenz, E. N. (1963), Deterministic nonperiodic flow, *Journal of the Atmospheric Sciences* 20, 130–141.
- Oza, A. U., Rosales, R. R. and Bush, J. W. M. (2013), A trajectory equation for walking droplets: hydrodynamic pilot-wave theory, *Journal of Fluid Mechanics* 737, 552–570.
- Phillips, N. A. (1954), Energy transformations and meridional circulations associated with simple baroclinic waves in a two-level, quasi-geostrophic model, *Tellus* 6, 273–286.
- Prakash, M. and Gershenfeld, N. (2007), Microfluidic bubble logic, *Science* 315, 832–835.
- Saltzman, B. (1962), Finite amplitude free convection as an initial value problem, *Journal of the Atmospheric Sciences* 19, 329–341.
- Washburn, E. W. (1921), The dynamics of capillary flow, *Physical Review* 17, 273–283.

## 6. Class III of the Monograph: Fluidic, Oceanic, Atmospheric and Porous Computing

*Status: draft (2026-12-10). Seven simulators and two modules of
physis's `continuum` are written, each with its check program: 107 checks in the family and 30 in physis, all
passing. They implement chapters 18 to 23 of the monograph* Emerging Computing for Climate Changes *and its suites
EC2 and EC3. The monograph's engines are often phenomenological; each simulator here is the least model that shows
the mechanism honestly, and §5 says how the monograph's figures relate to it.*

### 6.1 The Substrates

| Substrate | Monograph | What it shows | Materials |
|---|---|---|---|
| A Coandă flip-flop | ch. 18, EC2 | a jet's attachment to one of two walls as a bistable element; gates and a latch | air, a blower, a moulded chamber |
| A shallow channel as a reservoir | ch. 19, EC2 | Saint-Venant waves with quadratic drag as a filter with fading memory | water, a flume, wave gauges |
| Droplet junctions under tolerance | ch. 19, EC2 | the resistance window that makes an AND/OR junction deterministic | water, oil or air, moulded channels |
| Thermohaline boxes; double diffusion | ch. 20, EC3 | the overturning's folds, hysteresis, slowing down and noise-induced collapse; salt fingers and the diffusive column | sea water |
| A Rossby-wave co-computer | ch. 21, EC3 | a model of the large-scale flow nudged by sparse stations, against interpolation | the atmosphere (a model co-computer) |
| A pore network; ink-bottle pores | ch. 22 | Darcy's law as Kirchhoff's, duality and percolation; capillary hysteresis as non-volatile memory | water, air, a porous solid |
| Solitons in a channel | ch. 23 | KdV solitons as tokens whose collisions shift them: a time-slot gate | water, a flume |

### 6.2 The Simulators

1. **The Coandă flip-flop** (`coanda.hpp`). The jet's wall angle obeys the normal form of the attachment's
   pitchfork, θ̇ = μ(Re − Re_c)θ − γθ³ + u, with additive white noise for turbulence, integrated by Euler–Maruyama on
   calx's keyed streams. Closed forms: the angle, the fold u_snap, the barrier, the bottleneck law, the slow passage
   through the fold (Δu* = z₁(r²/K)^{1/3}, z₁ the first zero of Ai(−s)), Kramers's rate and the exact mean
   first-passage time (by quadrature; provisional: to move to physis's `statistical_mechanics`). Cost and wall plug on
   `computer/wallplug.hpp`. 26 checks.
2. **The channel reservoir** (`channel_reservoir.hpp`). The Saint-Venant equations with quadratic drag on physis's
   `SaintVenant1D` (finite volumes, HLL fluxes, implicit friction), driven by the level at one end, read by 32 gauges;
   beside it the linear twin (written apart) and the drag matched by Lorentz's linearisation. Readouts by tyche's
   `learning`. 8 checks.
3. **The droplet window** (`droplet_window.hpp`). bubble_logic.hpp runs the junction; this adds the worst-case margin
   at the cusp under fabrication tolerances and the exact window of R_m. Provisional. 12 checks.
4. **The thermohaline boxes** (`thermohaline.hpp`). Stommel's two boxes in Cessi's reduction,
   ẏ = p − y(1 + μ²(1 − y)²), with additive noise; the folds, the cusp, critical slowing down, the barrier, the
   collapse rate (by its map onto the Coandă quartic), ramps; double diffusion by the Boussinesq cubic. The climate
   domain's `overturning.hpp` holds the same reduction (ADR 0135); the two should be joined, the domain using the
   family or the reverse, which is the user's decision. 21 checks.
5. **The Rossby observer** (`rossby_observer.hpp`). Two copies of physis's `BarotropicVorticity` on a periodic line,
   the truth and a model relaxed towards observations at every s-th point (nudging, Hoke and Anthes 1976), classical
   Runge–Kutta, observations interpolated linearly in time across a step; the baseline is the periodic linear
   interpolation of the same observations. The model may differ from the truth in β, and observations may carry
   keyed white noise. 12 checks.
6. **The porous medium** (`porous.hpp`). Hagen–Poiseuille throats with lognormal radii, a fraction closed, on the
   self-dual square lattice (n columns and n + 1 rows between two bus bars), solved by physis's `solve_kirchhoff`;
   ink-bottle pores as a Preisach operator with Young–Laplace thresholds and contact-angle hysteresis. The lattice,
   the Preisach operator and the effective-medium formula are provisional: to move to physis. The adaptive law of
   conduits (Physarum) is physis's `adaptive_networks.hpp`, not repeated. 15 checks.
7. **The solitons** (`solitons.hpp`). The canonical KdV equation, u_τ − 6uu_ξ + u_ξξξ = 0, by Fourier modes with an
   integrating factor for the dispersion and Runge–Kutta for the rest, dealiased by the 2/3 rule (provisional: to
   move to physis's `continuum`); a soliton's centre from the interpolant's minimum by Newton's method; the
   channel's units and the time-slot gate in closed form. 13 checks.

### 6.3 Tasks and their Lowering

- **Functions:** the Coandă gates and latch; the droplet AND/OR junction; the pore network's conductance (Q = G Δp).
- **Filters:** the channel reservoir, on tyche's readouts, held to a matched linear twin and a tapped delay line.
- **Phenomena:** the overturning's hysteresis, slowing down and collapse; capillary memory.
- **Flows (co-computation):** the Rossby observer, judged against interpolation on the same observations.

### 6.4 What the Foundations Gained

- physis `continuum`: `shallow_water.hpp` (the Saint-Venant equations, finite volumes with HLL fluxes, first or
  second order, bed slope, implicit quadratic friction, levels or walls at the ends; 14 checks) and `barotropic.hpp`
  (the equivalent-barotropic vorticity equation on a doubly periodic β-plane or a line, pseudospectral with the 2/3
  rule and RK4, the nudging observer and the exact decay rates of its error by alias blocks; 16 checks).
- Proposed for physis (provisional in the family headers): the exact mean first-passage time of a one-dimensional
  diffusion (`coanda.hpp`), the self-dual lattice and its duality map, the Preisach operator of relays and the
  effective-medium conductance (`porous.hpp`), the KdV integrator (`solitons.hpp`).

### 6.5 How the Monograph's Claims Fared

- **The Coandă flip-flop (ch. 18, EC2).** The table of θ*, θ_sn, u_snap and ΔV is reproduced to six decimals, as
  are the Landauer ratio 7.0e15 and the TUR floor 2.028e−8. Not supported:
  - the retention time π/(√2a)e^{ΔV/D} is half the mean time to flip, 1/k = √2π/a · e^{ΔV/D} (the exact mean
    first-passage time over the monograph's τ is 2.019 at ΔV/D = 40);
  - the bottleneck law overstates the exact pulse at the design overdrive of 0.4 u_snap by a factor of about 1.5;
  - against a CMOS inverter of 1 to 10 fJ, a switch at the declared 2e−5 J costs 2e9 to 2e10 times as much, not
    1e7 times;
  - the wall-plug advantage of 50 over a 5 W loop holds only within the declared figures. The blower dominates, the
    core is 0.1 of the total, and a loop drawing 0.1 W would tie.
- **The channel reservoir (ch. 19, EC2).** The engine's task is replicated: the delay line gives its 0.638132.
  - On the engine's own split the channel does not generalise (held-out NRMSE 2.107, the twin 11.03, the delay line
    0.638), against the monograph's 0.561514 and 0.598183.
  - With a washout of two transits and 3000 samples, the channel (0.4187) beats its matched twin (0.4434) and the
    delay line (0.4381), a gain of about 1.05.
  - On NARMA10 the twin wins (0.505 against 0.592).
  - The product u(k−1)u(k−3), which no linear readout can read, the channel barely reads (gains of 1.002 to 1.007 at
    5 to 20 cm).
  - The memory capacities are 10.6 for the channel, 15.3 for the twin and 31.0 for the delay line.
  - The monograph's linear twin was not matched to the channel's drag.
- **The droplet junction (ch. 19, EC2).** EC2's flow splits (0.583333, 0.575758) and margins (0.166667, 0.151515)
  are reproduced. The theorem's routing window is not necessary and sufficient when η > 0. Its lower bound needs
  2δ_R/(1 − η), not 2δ_R: at η = 0.1 and δ_R = δ_ΔR = 0.05, a design just inside its window has a worst margin of
  0.0957 < η. Its upper bound is conservative by 2δ_R η/(1 + η). The exact window there is [1.3333, 1.4227], and EC2's
  R_m = 1.4 lies inside it.
- **The thermohaline boxes (ch. 20, EC3).** The fold values (1.296218, 0.955634), the width 0.340585 and its closed
  form, the cusp, the asymptotes of slowing down and of the barrier, and the double-diffusive windows with the bound
  1.1412 are all confirmed. The monograph's table of slowing down carries the error of a grid: 0.515625 where the
  exact value at 0.99 p₊ is 0.514508.
- **The Rossby co-computer (ch. 21, EC3).** EC3's dispersion values (1.490909, 4.228571) are reproduced. Its truth
  is the linear equation, since on a line the Jacobian vanishes. Re-running the monograph's own script, outside this
  family's checks, reproduces its ledger exactly, and dropping its cubic "triad" term changes only the fourth digit;
  that term's ∂ₓ is np.gradient in index units and is not periodic.
  - The engine's semi-implicit step damps mode 7 at 0.718 per unit time against the physical 0.08, keeping 0.116 of
    it by the window's start where physics keeps 0.787. This smooths the truth and favours both methods.
  - In this identical twin (the truth by RK4) the observer beats interpolation by 9.76, 35.4, 207 and 79.8 at 4, 8,
    16 and 32 stations, against the monograph's 8.97, 21.3, 267 and 67874. At 32 stations the observer's error stops
    at the O(h²) floor that observations at discrete times leave (7e−4); the engine's error vanishes only because
    its observer and truth are the same discrete map.
  - The twin's ratio measures its window: at 8 stations it grows from 35.4 over steps [150, 300) to 568 over
    [300, 600).
  - With the model's β 10% off and sensor noise of a tenth of the truth's RMS, the ratios are 7.28, 8.12, 5.13 and
    3.40. The observer still wins at every coverage, but its advantage no longer grows with coverage. The model's
    error, not the noise, limits it (β alone: 7.39 to 2.90).
  - Under perfect observation the error decays at r + G, and an error invisible to the stations decays at r alone,
    both as the chapter's theorem says. The sparse twin's error relaxes at a spread of rates near the slowest alias
    block's (0.59 over t in [10, 30] against 0.543), so "exponential synchronisation" at a single rate is only
    asymptotic.
- **The porous medium (ch. 22).** Measured against the chapter's theorem on capillary memory:
  - return-point memory, wiping out and the drying branch above the wetting branch hold exactly;
  - the steady loop's dissipation ρg Σ(α − β)V holds against the path integral to 2e−7;
  - the theorem's Part 3 holds for a steady loop only. The first loop from a drained state is not closed: it gains
    exactly the pores with β < ψ_lo < α ≤ ψ_hi.
  - the neck barrier γπ(r_b² − r_t²) of a 2 μm body behind a 1 μm throat is 1.7e8 kT, against the chapter's
    "≫ 1e8 kT";
  - a loop between −12 and −5 m dissipates about 1e9 kT ln 2 per pore switched.

  The flow network adds what the chapter's homogenisation leaves implicit, each exact on every finite self-dual
  lattice: G(g)G(g*) = 1, Matheron's geometric mean, and a crossing probability of exactly 1/2 at p = 1/2.
- **The solitons (ch. 23).** The speed c₀(1 + (2/3)H²κ²) and the pairwise phase shifts are confirmed: 1.386208
  against 1.386294 and −2.310518 against −2.310491. Their additivity over three solitons holds to 4e−4. Not supported:
  - the soliton "mass" (4/3)H³κ is half the volume ∫η dx = (8/3)H³κ;
  - the "momentum" (16/9)H⁶κ³ is 3/4 of ∫η² dx = (64/27)H⁶κ³.

  The gate advances the signal by ln((1 + ρ)/(1 − ρ)) of its own width, ρ = κ_c/κ_s. That is 1.39 widths at ρ = 0.6,
  and 0.33 s in a flume 0.1 m deep with a 2 cm signal. Telling the slots apart needs ρ near 0.76 or more for two
  widths.

### 6.6 What Was Not Built

- **Lattice Boltzmann, programmable geography and weirs:** the `manuscript-fluids` implementer's.
- **Internal waves (ch. 20):** the chapter gives no concrete computing scheme to implement.
- **The adaptive Physarum law (ch. 22's OCN–Physarum proposition):** physis's `adaptive_networks.hpp` holds it; a
  watershed built on it would depend on that header.
- **Granular force chains, watershed grammars and two-timescale metrics (ch. 22):** no scheme definite enough to
  check.
- **Point vortices and braids (ch. 23):** stated as Hamiltonian background without a computing scheme with numbers.
- **Wall-plug crossovers of ch. 21, 22 and 24:** these rest on EC14 and EC15, outside suites EC2 and EC3. The Rossby
  observer and its baseline are both digital, so it claims accuracy per sensor, not energy.
- **Drag, viscosity and forcing in the KdV:** ch. 23 writes them; with them κ decays along a real flume.

### 6.7 References

Written from memory, to be checked.

- Bretherton, F. P. (1961). The motion of long bubbles in tubes. *J. Fluid Mech.* 10, 166–188.
- Cessi, P. (1994). A simple box model of stochastically forced thermohaline flow. *J. Phys. Oceanogr.* 24, 1911–1920.
- Drazin, P. G. and Johnson, R. S. (1989). *Solitons: an Introduction.* Cambridge University Press.
- Dykhne, A. M. (1971). Conductivity of a two-dimensional two-phase system. *Sov. Phys. JETP* 32, 63–65.
- Gardner, C. S., Greene, J. M., Kruskal, M. D. and Miura, R. M. (1967). Method for solving the Korteweg–de Vries
  equation. *Phys. Rev. Lett.* 19, 1095–1097.
- Hoke, J. E. and Anthes, R. A. (1976). The initialization of numerical models by a dynamic-initialization technique.
  *Mon. Weather Rev.* 104, 1551–1556.
- Jaeger, H. (2001). The "echo state" approach to analysing and training recurrent neural networks. GMD Report 148.
- Keller, J. B. (1964). A theorem on the conductivity of a composite medium. *J. Math. Phys.* 5, 548–549.
- Kesten, H. (1980). The critical probability of bond percolation on the square lattice equals 1/2. *Commun. Math.
  Phys.* 74, 41–59.
- Kirkpatrick, S. (1973). Percolation and conduction. *Rev. Mod. Phys.* 45, 574–588.
- Kramers, H. A. (1940). Brownian motion in a field of force and the diffusion model of chemical reactions.
  *Physica* 7, 284–304.
- Lorentz, H. A. (1926). Verslag Staatscommissie Zuiderzee (the equivalent linearisation of quadratic friction).
- Matheron, G. (1967). *Éléments pour une théorie des milieux poreux.* Masson.
- Mayergoyz, I. D. (1991). *Mathematical Models of Hysteresis.* Springer.
- Prakash, M. and Gershenfeld, N. (2007). Microfluidic bubble logic. *Science* 315, 832–835.
- Stommel, H. (1961). Thermohaline convection with two stable regimes of flow. *Tellus* 13, 224–230.
- Trefethen, L. N. (2000). *Spectral Methods in MATLAB.* SIAM.
- Zabusky, N. J. and Kruskal, M. D. (1965). Interaction of "solitons" in a collisionless plasma and the recurrence of
  initial states. *Phys. Rev. Lett.* 15, 240–243.

## 7. The Author's Fluid-Computing Manuscripts

*Status: draft (2026-12-09), proposed, awaiting review. Seven simulators of this family and two modules of physis's `continuum` are written, each with its check program (61 checks in the family, 26 in physis), from the author's manuscripts "Towards programmable fluid computation", "Programming geography: fluid computing materials", "Urban fluid computation out of equilibrium" (with its global report) and "Water has no constant shape". Only computing substrates and devices are simulated. The manuscripts' empirical urban analyses (New York, Melbourne, San Francisco's 311 records, Eurostat) are not simulators and are left to the domains that hold such records.*

### 7.1 The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| A shallow tank with a field-driven friction patch (the manuscripts' (G, C) plane) | geography G and an interactive field C as two separate levers of a reservoir; what each adds | water, paddles, a coil over a magnetorheological patch, a camera; reusable |
| A tank whose floor is compiled by an adjoint | a floor that routes two tones to two ports; the linear no-go for XOR | water, a shaped floor; reusable |
| Dujiangyan's division of a river | a fail-safe division of flow by stage, with no moving part | a river, stone and earth works |
| A network of tubes with stone, mud and dust walls | a memory written by flow and read below a threshold | clay, mud, silt, water; mud degrades with use |
| Latching valves: a wax pixel, an electrowetting stop valve, an electropermanent latch, an ionic gel | write energy, hold power and switching time from material laws | beeswax and biochar; alumina and carnauba wax; AlNiCo, ferrite, iron and copper; alginate |
| A viscous electron fluid in graphene | Stokes–Ohm transport, the Gurzhi effect, super-ballistic slits | graphene, boron nitride, gold; 150 K |
| A driven-dissipative polariton condensate | a two-dimensional quantum fluid, its waves, its pumped steady states, its quantised circulation | a GaAs microcavity; 10 K |

### 7.2 The Simulators

1. **The (G, C) tank** (`programmable_tank.hpp`). The linear shallow-water equations in flux form on a staggered grid (Lamb 1932; linear bottom friction after Pedlosky 1987), with the friction on the faces raised by a coil over a Gaussian patch, r = r₀ + m_b χ (1 + ρ c)², driven by paddles and read by a camera. The flux form keeps volume exactly, which the manuscript's damping term on η does not. Its general part, a linear limit of the shallow-water equations, is provisional: to move to physis. Noise: the camera's, from calx's keyed stream, off by default. 10 checks:
   - it is the same discrete system as physis's `HeterogeneousWave` with the friction as damping;
   - volume kept;
   - the discrete energy's dissipation identity;
   - the square basin's degenerate pair split as Rayleigh and Ritz say, to first order;
   - reservoirs compared with tyche's `learning` against the linear twin and a tapped delay line.
2. **The geography compiler** (`geography_compiler.hpp`), on physis's adjoint. Two devices:
   - A 0.64 m tank whose floor depth is compiled by gradient ascent on J = ln(E_A1/E_B1) + ln(E_B2/E_A2), so that 3.2 Hz goes to port A and 6.2 Hz to port B (the manuscript's tones). H_min was raised from its 0.02 m to 0.05 m so that the shallowest cells stay resolved.
   - A channel with a sill, used to test the linear no-go and a rescue by the Borda–Carnot expansion loss (Chow 1959).

   Provisional: to move to physis with the two-dimensional flux form. 8 checks.
3. **Dujiangyan** (`dujiangyan.hpp`). A wide river divided by stage between an outer and an inner channel (Manning 1891, in Chow 1959), with a broad-crested spillway, C = (2/3)^{3/2} √g (Henderson 1966), and the Bottle-Neck's choke. The geometry is declared and illustrative, not the surveyed works. The manuscript's Theorem 7.1 is checked as a sandwich of sample paths, under four architectures over an ensemble of floods. 10 checks.
4. **Sediment memory** (`sediment_memory.hpp`). Tubes of Hagen–Poiseuille conductance on physis's Kirchhoff solver, of three kinds:
   - stone walls, which are fixed;
   - mud walls, eroded at Partheniades's (1965) excess-shear rate above τ_c;
   - dust, a deposit relaxing to a shear-dependent level.

   Runge–Kutta on the radii, with the flows re-solved at every stage. Provisional: to move to physis beside `discretisation/adaptive_networks.hpp`. 8 checks:
   - Poiseuille;
   - the fixed point r* = (4μQ/(πτ_c))^{1/3} and peak hold;
   - the pressure-driven runaway in closed form;
   - 1000 reads below τ_c leaving every radius bit for bit unchanged;
   - the dust's response 1/√(1 + De²);
   - an addressed crossbar read through Kirchhoff;
   - an unaddressed write.
5. **Latching valves** (`eco_valves.hpp`):
   - a beeswax pixel melted by sunlight, by the enthalpy method (Neumann's solution in Carslaw and Jaeger 1959);
   - a capillary stop valve opened by electrowetting (Young–Lippmann; Mugele and Baret 2005);
   - an electropermanent latch, a lumped magnetic circuit with recoil lines, also solved on Kirchhoff (Knaian 2010);
   - an ionic gel: Donnan's pressure, and a slab's slowest swelling mode (Tanaka and Fillmore 1979).

   Each is placed on `computer/wallplug.hpp`. Material figures are declared, written from memory. No noise. 10 checks.
6. **The electron fluid** (`electron_fluid.hpp`). The Stokes–Ohm (Brinkman) channel of the hydrodynamic electron fluid in graphene (Gurzhi 1968; Polini and Geim 2020), with the slit's viscous conductance (Hasimoto 1958; Guo et al. 2017) and Sharvin's. The channel is solved independently by physis's lattice Boltzmann method. The operation's energy goes on the wall-plug account with refrigeration by `lift_work`. 8 checks.
7. **The polariton fluid** (`superfluid.hpp`). The driven-dissipative Gross–Pitaevskii equation (Wouters and Carusotto 2007) by Strang's split-step Fourier method on calx's FFT (Bao, Jin and Markowich 2002). No noise; the truncated Wigner method is not built. 7 checks:
   - the norm;
   - the energy to second order;
   - Bogoliubov's dispersion at two wavenumbers;
   - the pumped uniform state and its relaxation rate;
   - the winding around a pumped ring;
   - the ring's gain–loss balance to the splitting's order.

### 7.3 Tasks and their Lowering

- **Filters:** the (G, C) tank, on the shared reservoir benchmark with tyche's `learning`: XOR of delayed symbols, linear and nonlinear memory capacity, and a product target, each against matched baselines.
- **Functions:** the compiled router; the sediment crossbar's conductance matrix; the latching valves; the electron channel's conductance.
- **Flows:** Dujiangyan's division of a flood hydrograph; the polariton fluid.
- **Phenomena:** the Gurzhi effect; quantised circulation.

### 7.4 What the Foundations Gained

- physis `continuum/lattice_boltzmann.hpp` (18 checks): D2Q9 BGK with Guo's force, halfway bounce-back, moving walls and an implicit Brinkman drag. The slip of BGK's walls is checked as g(16Λ − 3)/(24ν).
- physis `continuum/adjoint_design.hpp` (8 checks): a heterogeneous damped wave equation with its discrete adjoint. Gradients in the coefficient, the damping and the source agree with finite differences to 2 × 10⁻⁸.
- Provisional, in this family's headers, to move to physis:
  - the linear shallow-water flux form (`programmable_tank.hpp`, `geography_compiler.hpp`);
  - the thresholded network of erodible tubes (`sediment_memory.hpp`).
- Found in calx: its FFT computes its twiddle factors at every call. A 64-point transform then costs about 10 µs, so the polariton checks run on 32 × 32 points.

### 7.5 How the Manuscripts' Claims Fared

Each number below is printed by a check program.

- **Supported.**
  - The compiled router: +13.21 dB and +30.65 dB at the two ports, against the manuscript's +9.97 and +12.54 dB.
  - The adjoint's gradient: 1.7 × 10⁻⁸ against finite differences.
  - The linear no-go: exact. The least-squares XOR error is 1 for ±1 targets.
  - Interaction makes the (G, C) tank's reservoir super-additive. Nonlinear capacity (15 products, delays up to 6): bucket 0.0137, shaped floor 0.0121, field 1.907, co-design 7.834.
  - Dujiangyan's inner share approaches 0.4 for large floods: 0.398 at 10⁴ m³/s, the "four to six".
  - Theorem 7.1 in its monotone region. Mean peak Froude numbers: uncontrolled 1.241, active 1.239, passive 1.025, co-designed 1.023.
  - Non-destructive reads below a shear threshold.
  - The electrowetting stack's opening voltage, 12.28 V.
  - Quantised circulation.
- **Not supported, or corrected.**
  - **Pure geography's nonlinear capacity.** The value 0.1021 should be 0. The measured value lies below the χ² bound and is likely the estimator's bias.
  - **The β s² term** is constant for ±1 symbols and carries nothing.
  - **The damping term on η** breaks conservation of volume.
  - **The Borda–Carnot rescue of XOR.** The superposition defect scales with amplitude, but at about 10⁻⁴ it is too small: XOR accuracy is 0.47 under 0.1 mm of noise.
  - **The compiled floor** is reciprocal, so it cannot isolate directions.
  - **Theorem 7.1's monotonicity hypothesis** fails for deep flow in narrow canals. The Froude number at normal depth is greatest at y = b/6. In a 20 m canal at 819 m³/s, diverting a third raises it from 1.0580 to 1.0713.
  - **An unaddressed write** channelises only in part: the widest tube carries 49.0% of the flow.
  - **The wax pixel's 18 s.** Melting 1.2 mm under the manuscript's sunlight takes at least 251 s by conservation of energy, and 1019 s in the solver.
  - **Electrowetting energy.** A high permittivity lowers the voltage but not the energy, 2γA Δcos θ. The manuscript's 0.8 mJ per switch is 162 cm² of electrode.
  - **The electropermanent switch.** At the manuscript's 15 ms pulse a switch costs 1.11 J; it states 0.12 J. Its §9 speaks of a microsecond pulse.
  - **The hydrogel.** A 1 mm membrane takes 101 to 1013 s over the manuscript's diffusivities, not 45 s.
  - **The PG5 audit** reproduces from its declared figures, but each account fills 3 of the 7 wall-plug boundaries. A microcontroller duty-cycled to one inference a second (15 µW, declared) beats 4 of its 5 latching modalities at every horizon.
  - **The electron fluid's viscosity.** ν = v_F ℓ_ee/4 over the manuscript's ℓ_ee gives 0.0125–0.0375 m²/s, not 0.05–0.1.
  - **Graphene's ballistic conductance.** The manuscript writes it with 2e²/h, which omits the valley degeneracy and halves it. The super-ballistic width is 162 nm, not 81 nm.
  - **The electron chip's clock.** Momentum crosses the 1 µm channel in 40 ps, against its 10 ps clock.
  - **The polariton operation's energy.** The pump alone needs at least 1.75 × 10⁻¹⁵ J per 1.995 ps operation, above the 0.5 fJ target, before the pump's efficiency and cooling to 10 K.

### 7.6 What Was Not Built, and Why

- **The urban paper's four substrates.** The wave tank, Phillips's machine, convection and the rotating tank exist already. Its quadratic-energy readout is a readout illusion, not a substrate.
- **The acoustic horizon** needs the nonlinear Saint-Venant equations, which belong to the other implementer's `shallow_water.hpp`.
- **The γη³ term and the compliant sill law** state no mechanism.
- **The co-design index I_GC and the P_G, P_C scores** are ratings, not computations.
- **Mackey–Glass and the Melbourne task** were not run.
- **Active nematics** belong to soft matter, **Belousov–Zhabotinsky media** to the chemical family, and **Physarum and mycelium** to living substrates. The morphogenetic FPGA is too unclear to model.
- **Not built for the electron fluid:** Hall viscosity and the Dirac point's two fluids.
- **Not built for the polariton fluid:** the vortex dipole's speed, reservoir dynamics and noise.
- **Not built for the latching valves:** Flory–Rehner's mixing and elastic terms for the gel, and switching dynamics for electrowetting.

### 7.7 References

*Written from memory, to be checked.*

- Bao, W., Jin, S. and Markowich, P. A. (2002), On time-splitting spectral approximations for the Schrödinger equation in the semiclassical regime, *Journal of Computational Physics* 175, 487–524.
- Bhatnagar, P. L., Gross, E. P. and Krook, M. (1954), *Physical Review* 94, 511–525.
- Carslaw, H. S. and Jaeger, J. C. (1959), *Conduction of Heat in Solids*, 2nd edn, Oxford.
- Carusotto, I. and Ciuti, C. (2013), Quantum fluids of light, *Reviews of Modern Physics* 85, 299–366.
- Chow, V. T. (1959), *Open-Channel Hydraulics*, McGraw-Hill.
- Guo, H., Ilani, E., Levitov, L. S. et al. (2017), Higher-than-ballistic conduction of viscous electron flows, *PNAS* 114, 3068–3073.
- Guo, Z., Zheng, C. and Shi, B. (2002), Discrete lattice effects on the forcing term in the lattice Boltzmann method, *Physical Review E* 65, 046308.
- Gurzhi, R. N. (1968), Hydrodynamic effects in solids at low temperature, *Soviet Physics Uspekhi* 11, 255–270.
- Hasimoto, H. (1958), on Stokes flow through a slit, *Journal of the Physical Society of Japan* 13.
- Henderson, F. M. (1966), *Open Channel Flow*, Macmillan.
- Knaian, A. N. (2010), *Electropermanent Magnetic Connectors and Actuators*, Master's thesis, MIT.
- Lamb, H. (1932), *Hydrodynamics*, 6th edn, Cambridge.
- Mugele, F. and Baret, J.-C. (2005), Electrowetting: from basics to applications, *Journal of Physics: Condensed Matter* 17, R705–R774.
- Partheniades, E. (1965), Erosion and deposition of cohesive soils, *Journal of the Hydraulics Division, ASCE* 91, 105–139.
- Pedlosky, J. (1987), *Geophysical Fluid Dynamics*, 2nd edn, Springer.
- Polini, M. and Geim, A. K. (2020), Viscous electron fluids, *Physics Today* 73(6), 28–34.
- Strang, G. (1968), On the construction and comparison of difference schemes, *SIAM Journal on Numerical Analysis* 5, 506–517.
- Tanaka, T. and Fillmore, D. J. (1979), Kinetics of swelling of gels, *Journal of Chemical Physics* 70, 1214–1218.
- Wouters, M. and Carusotto, I. (2007), Excitations in a nonequilibrium Bose–Einstein condensate of exciton polaritons, *Physical Review Letters* 99, 140402.
