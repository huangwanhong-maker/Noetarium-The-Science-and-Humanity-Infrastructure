# soft-matter: Liquid Crystals, Active Nematic Defects and Hydrogels

*Status: draft (2026-12-10): three simulators (57 checks), on physis's `nematic` (its decision 0030), kinesis's braids and morphe's braid groups; proposed, awaiting review (ADR 0218).*

This family covers the soft matter of the monograph's Class IV, *Emerging Computing for Climate Changes*:
- ch27, active nematic defects and their braids;
- ch28, poroelastic hydrogels and the braid part of the suite EC4;
- the family plan's liquid-crystal cell.

The mechanical part of the class is in [`mechanical`](../mechanical/).

Its namespace is `physical_computing::soft_matter`, its headers are in `include/physical_computing/soft_matter/` and
its checks in `tests/`. Modes: analogue and programmed. The family is provisional until condensed matter is founded
(ADR 0076 §2.5).

## 1. The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| Liquid crystals (de Gennes and Prost 1993) | the Fréedericksz transition; an analogue light valve | cyanobiphenyls, ITO, polyimide and glass; reusable; liquid-crystal monomers are persistent and toxic (Su et al. 2019) |
| Active nematics (Sanchez et al. 2012) | self-propelled +1/2 defects; braids of their worldlines | microtubules, kinesin and ATP; the fuel is consumed |
| Hydrogels (Tanaka and Fillmore 1979) | volume phase transitions as latches; swelling by cooperative diffusion | PNIPAM, polyacrylamide and alginate; reusable; acrylamide-type monomers are toxic before polymerisation |
| Ionic membranes (Kamsma et al. 2023), self-oscillating gels (Yoshida et al. 1996) and active colloids (Bricard et al. 2013; Palacci et al. 2013) | volatile memory, chemistry turned into motion, flocking | planned (§7) |

## 2. The Simulators

### 2.1 liquid_crystal_cell

**Model.** A planar nematic cell lies between electrodes and crossed polarisers.
- **The director.** Its tilt obeys γ₁θ_t = Kθ_zz + ε₀Δε E² sin θ cos θ, in one elastic constant and a uniform
  field, without backflow. This is physis `continuum/nematic.hpp`'s Fréedericksz cell.
- **The optics.** The retardation is δ = (2π/λ)∫(n_eff(θ) − n_o)dz and the transmission sin²(δ/2), by Jones
  calculus.
- **The reference.** Above threshold, the steady retardation is also computed independently, as one quadrature of
  the torque balance's first integral.
- **Parameters.** The material is declared of the order of 5CB (K = 6.4 pN, Δε = 11.5, n_o = 1.53, n_e = 1.71,
  γ₁ = 0.08 Pa s), in a 5 μm cell read at 633 nm.

**Noise.** None.

**Stands on.** physis `continuum`.

**Checks (6).**
- Below threshold, a tilted cell returns to the planar retardation.
- Above it, at 1.2V_c and 3V_c, the steady retardation equals the quadrature within 3.8e−4 at 99 points. The
  difference is the grid's, of second order: the ratio of the errors at 49 and 99 points is 4.
- Switched off, the optical signal decays at 2/τ_off, with τ_off = γ₁d²/(Kπ²). Switched on at 2V_c, it grows at
  2/τ_on. Both agree within 3e−4.
- The threshold is a voltage independent of the thickness: cells of 5 and 10 μm are both planar at 0.97V_c and
  both tilted at 1.05V_c.

### 2.2 active_nematic

**Model.** ±1/2 defects are overdamped point particles.
- **Elastic forces.** physis's Coulomb-like force 2πK q_i q_j r/r² acts between them.
- **Activity.** A +1/2 self-propels at v₀ along a fixed heading.
- **Traps.** Harmonic traps carry the defects through exchange protocols, moving their centres by half-turns about
  their midpoint.
- **Integration.** Classical Runge–Kutta, the last step bisected at a meeting.
- **The active force on a core.** It is derived from the active stress σ^a = −αQ (Simha and Ramaswamy 2002) as
  −α∮Q·n̂ dl. It is computed by quadrature on physis's director field.
- **Braids.** The worldlines are read as braids by kinesis `braids/trajectories.hpp` and compared by morphe
  `algebra/braid.hpp`. The reduced Burau representation is written here and held to morphe's unreduced one.

**Noise.** Additive positional noise of diffusivity D, from calx's keyed streams.

**Stands on.** physis `continuum`, kinesis `braids`, morphe `algebra` and calx `random`.

**Checks (28).**
- **The core force.**
  - An isolated +1/2 feels −απSR(cos 2θ₀, sin 2θ₀), and an isolated −1/2 feels nothing, both to rounding.
  - Beside a −1/2 at distance 10, the +1/2's force is the closed form turned by the background director, within
    (R/d)².
- **A ±1/2 pair.**
  - Its meeting times hold to 10⁻⁸ against their closed forms, passive, head-on and receding, at fourth order.
  - It unbinds above v_c = πK/(ζr₀), with its separation kept within bounds.
- **Exchanges by traps, read as braids.**
  - The exchanges (12)(23)(12) read σ1σ2σ1, and (23)(12)(23) read σ2σ1σ2. The two are one braid, with the defects
    left in the same sites: the braid relation, realised by trajectories.
  - (12)(23) and (23)(12) are different braids.
  - A clockwise exchange reads σ1⁻¹, an exchange undone is trivial, and a line turned by 0.3 rad reads the same
    braid.
- **Burau.**
  - The braid relation holds.
  - ‖[σ1, σ2]‖_F = 2√2 at e^{iπ/3}, and the full twist is t³I.
  - The two orders of two exchanges are 2√2 apart.
  - σ1σ2σ1⁻¹ and σ2σ1σ2⁻¹ are different braids; their images differ at e^{iπ/3} and coincide at t = 1.
  - The reduced trace is morphe's unreduced trace less one.
  - The alternating protocol, (12) counterclockwise then (23) clockwise, reads σ1σ2⁻¹, of spectral radius φ² at
    t = −1.
- **Noise.** With traps of stiffness 20, every one of 40 runs keeps the braid at D = 0.01.

### 2.3 hydrogel

**Model.**
- **Equilibrium.** ch28's Flory–Rehner chemical potential μ̃(φ), with mixing after Flory and Huggins, the network
  in Peppas and Merrill's form and ideal counterions. The header computes:
  - its equilibria and their stability;
  - the spinodal curve;
  - the critical point, from the minimum of h(φ);
  - the hysteresis width;
  - the bulk modulus K = −φ∂μ̃/∂φ and an affine shear modulus G = ν₀(φ/φ₀)^{1/3}.
- **Kinetics.** Cooperative diffusion (Tanaka and Fillmore 1979), for a laterally clamped slab and for a sphere
  held to the bath. It is solved by finite volumes and Crank–Nicolson on calx's band LU, with steps landing exactly
  on the times read.
- **A free sphere.** Its slowest mode follows from ζu_t = (K + 4G/3)∂_r e and the free surface σ_rr = 0. It is the
  root of sin x = 4R(sin x − x cos x)/x², with R = G/(K + 4G/3). This is derived here; Peters and Candau 1988 give
  the general solution. The root is checked against a finite-volume operator solved by inverse iteration.
- **Parameters.** The monograph's example: φ₀ = 0.08, ν₀ = 0.002, f = 0.006 and χ = 0.9. The PNIPAM D_coop =
  2.5e−11 m²/s is declared from its table.

**Noise.** None.

**Stands on.** calx `linalg`.

**Checks (23).**
- **The monograph's example.**
  - Its three roots 0.0134, 0.2616 and 0.4325 hold to half a unit of the last decimal. Their slopes hold to one
    unit, since it truncates.
  - The swollen and collapsed states are stable and the middle one is not.
- **The critical point.**
  - Both derivatives vanish at (φ_c, χ_c) = (0.220958, 0.830236), to 4e−17.
  - There is no band below χ_c and there is one above it.
- **Near the critical point.**
  - The spinodal band's half-width is √(2(χ − χ_c)/χ_s″), within 3.5e−7.
  - The hysteresis width grows with exponent 3/2.
- **The fold.** The swollen gel's bulk modulus vanishes as (χ_up − χ)^{1/2} at its fold, χ_up = 1.840353.
- **Diffusive uptake.**
  - The slab and the sphere follow the series within 2.5e−5 and 7.6e−6.
  - Their errors fall fourfold when h is halved.
  - They relax at π²D/L² and π²D/a².
- **ch28's table.** Its τ and f_max at 10 μm, 100 μm, 1 mm and 1 cm hold to its three digits.
- **The free sphere.**
  - x₁ = π without shear, which is Tanaka and Fillmore's time.
  - At R = 0.3 the operator agrees with the root within 4.3e−6 (relative) and converges as h is halved.
  - The rate tends to 15K/(ζa²) as K → 0.

## 3. Tasks Accepted and their Lowering

- **Filters.** The liquid-crystal cell carries a voltage to a transmission: an analogue valve with time constants
  τ_on and τ_off.
- **Functions.**
  - Braid words are written by trap protocols and read back from the worldlines.
  - The hydrogel latch switches on the bath's chemical potential, with its hysteresis.
- **Phenomena.** The Fréedericksz transition, the propulsion and annihilation of defects, and the volume phase
  transition.

Every header gives a `runtime::TargetDescription` with its inputs, outputs, materials and limits.

## 4. What the Foundations Gained and Must Gain

- **Gained.** physis `continuum/nematic.hpp` holds:
  - the Fréedericksz cell, its threshold and switching times;
  - defects as charges, with their director field, forces, energies and annihilation time;
  - the winding of a sampled director and the Frank energy.

  The braids used kinesis and morphe unchanged.
- **Must gain.**
  - Q-tensor active nematohydrodynamics on physis's fluids, to replace point defects with fixed headings.
  - Vicsek's model in physis `statistical_mechanics`, for active colloids.
  - Large-strain poroelasticity in physis `continuum`, for swelling fronts and free gels beyond the linear mode.

## 5. How the Monograph's Claims Fared

- **Supported.**
  - **EC4's Burau numbers** (ch27, ch28): the braid relation; ‖[σ1, σ2]‖_F = 2√2 at e^{iπ/3}; the separation of
    σ1σ2σ1⁻¹ from σ2σ1σ2⁻¹, with their collapse at t = 1. They are realised here by defect trajectories, not only
    asserted of matrices.
  - **The dilatation of σ1σ2⁻¹.** It is φ² = 2.618034 a cycle (entropy 0.962424), so ch27's six cycles stretch by
    φ¹² ≈ 322.
  - **The −1/2 defect** feels no active force.
  - **ch28's example equilibria** and its formulas for the critical point.
  - **The 3/2 law** of the hysteresis width.
  - **τ_poro = L²/(π²D)** for a laterally clamped slab, with its table.
- **Not supported.**
  - **EC4's speeds v_d = 0.42 ζ/γ** (0.021, 0.042, 0.084 and 0.168). They are the declared coefficient times their
    inputs, not a derivation.
    - A core-disc balance against substrate friction gives v = αS/(γ_s R), which depends on the radius R over which
      the force is taken: 2, 1 and 0.5 at R = 0.5, 1 and 2.
    - ch27's own c_d = S ℓ_eff/4 is a length, so the dimensionless 0.42 carries one unstated.
  - **ch28's spinodal half-width 2√((χ − χ_c)/χ_s″).** It is √2 too large: its expansion of 2φ[χ − χ_s(φ)] halves
    the coefficient of (φ − φ_c)². The half-width is √(2(χ − χ_c)/χ_s″), held to 3.5e−7.
  - **ch28's claim that K_d + 4G/3 passes through zero, so that D_coop → 0 at the transition.**
    - At ∂μ̃/∂φ = 0 the bulk modulus K vanishes, but K + 4G/3 does not.
    - Near the swollen gel's fold, G/K = 949.5 and the longitudinal modulus stays at 1.844e−3 kT/v_s.
    - A clamped slab's τ does not diverge there. Critical slowing belongs to a free sphere instead, whose slowest
      rate tends to 15K/(ζa²).
    - At the example's swollen state (G/K = 1.659), a free sphere already relaxes 2.42 times more slowly than
      a²/(π²D).
  - **ch28's band (φ_s1, φ_s2) ⊂ (φ_max, 1) "whenever χ > χ_c".** It needs also χ < χ_s(φ_max): the local maximum
    of χ_s lies at φ = 5.06e−3, with χ = 3.9616 for the example's network. This is a small correction.
- **Found, not claimed.**
  - With traps of stiffness 20 (in units of the drag and the spacing), a braid survives every one of 40 runs up to
    an rms spread of 0.22 spacing (D = 1). At 0.32 (D = 2) it survives 22 of 40.
  - A +1/2's force turns by twice the background director's angle, so fixed headings are a limit of the
    point-defect model.

## 6. What Was Not Built, and Why

- **Active nematohydrodynamics**: ch27's Beris–Edwards and Stokes equations, the active instability, defect
  nucleation and active turbulence. They need a Q-tensor solver on physis's fluids. The point-defect model stands
  in for defects already formed.
- **ch27's braid clock f_braid = v_d/(2d_sep), its laminar corridor and its comparison with cryogenic anyons.**
  They rest on the undetermined v_d and on nucleation rates the model lacks.
- **ch28's Fock space, MSRJD action, GENERIC structure, gauge connections and rewrite grammars.** These are formal
  constructions, not computing substrates.
- **ch28's transduction ceilings (Darcy, TUR) and the Biot constants.** They were not built, for want of time.
- **ch28's large-strain swelling front, BZ gels and hygroscopic shells.** They need laws the foundations lack:
  large-strain poroelasticity, and for BZ gels the chemical family's Oregonator coupled to a gel.
- **The iontronic memristor, the self-oscillating gel and active colloids** (the family plan). They are not in the
  monograph's Class IV, and Vicsek's model is not in physis.

## 7. The Plan of Simulators Not Yet Written

1. **The iontronic memristor.** A volatile conductance ġ = (g_∞(V) − g)/τ, with g_∞ from the channel's
   accumulation of ions (provisional, after Kamsma et al. 2023). Checks:
   - the loop is pinched;
   - the lobes' area vanishes at low and high frequency and is greatest near ωτ ∼ 1.
2. **The self-oscillating gel.** The Oregonator ([`chemical`](../chemical/)) drives the swelling, φ̇ = (φ_eq(v) −
   φ)/τ_g, so the gel is a low-pass mechanical readout of its chemistry. Check: the amplitude's transfer
   1/√(1 + ω²τ_g²). Yashin and Balazs's lattice model of the gel comes later.
3. **Active nematohydrodynamics.** A Q-tensor coupled to Stokes flow, on physis's fluids. Check: the length of the
   active instability, ℓ_a = √(K/α) (after Simha and Ramaswamy 2002).
4. **Active colloids.** Vicsek's model as their normal form, with the parameters of Quincke rollers, provisional.
   Checks:
   - the order parameter tends to 1 at zero noise and to O(1/√N) at full noise;
   - the transition against Vicsek et al. (1995), qualitatively.

## 8. References

All are written from memory, to be checked.

- Yoshida et al. (1996); Sanchez et al. (2012); Bricard et al. (2013); Palacci et al. (2013); Su et al. (2019): in
  the theory note.
- Boyland, P. L., Aref, H. and Stremler, M. A. (2000), Topological fluid mechanics of stirring, *Journal of Fluid
  Mechanics* 403, 277–304.
- Crank, J. (1975), *The Mathematics of Diffusion*, 2nd edition, Oxford University Press.
- de Gennes, P.-G. and Prost, J. (1993), *The Physics of Liquid Crystals*, 2nd edition, Oxford University Press.
- Flory, P. J. and Rehner, J. (1943), Statistical mechanics of cross-linked polymer networks II. Swelling, *Journal
  of Chemical Physics* 11, 521–526.
- Kamsma, T. M., Boon, W. Q., ter Rele, T., Spitoni, C. and van Roij, R. (2023), Iontronic neuromorphic signaling
  with conical microfluidic memristors, *Physical Review Letters* 130, 268401.
- Kassel, C. and Turaev, V. (2008), *Braid Groups*, Springer.
- Marchetti, M. C., Joanny, J.-F., Ramaswamy, S., Liverpool, T. B., Prost, J., Rao, M. and Simha, R. A. (2013),
  Hydrodynamics of soft active matter, *Reviews of Modern Physics* 85, 1143–1189.
- Peppas, N. A. and Merrill, E. W. (1977), Crosslinked poly(vinyl alcohol) hydrogels as swollen elastic networks,
  *Journal of Applied Polymer Science* 21, 1763–1770.
- Peters, A. and Candau, S. J. (1988), Kinetics of swelling of spherical and cylindrical gels, *Macromolecules* 21,
  2278–2282.
- Simha, R. A. and Ramaswamy, S. (2002), Hydrodynamic fluctuations and instabilities in ordered suspensions of
  self-propelled particles, *Physical Review Letters* 89, 058101.
- Tanaka, T. and Fillmore, D. J. (1979), Kinetics of swelling of gels, *Journal of Chemical Physics* 70, 1214–1218.
- Thiffeault, J.-L. (2010), Braids of entangled particle trajectories, *Chaos* 20, 017516.
- Vicsek, T., Czirók, A., Ben-Jacob, E., Cohen, I. and Shochet, O. (1995), Novel type of phase transition in a system
  of self-driven particles, *Physical Review Letters* 75, 1226–1229.
- Yashin, V. V. and Balazs, A. C. (2006), Pattern formation and shape changes in self-oscillating polymer gels,
  *Science* 314, 798–801.
- Yeh, P. and Gu, C. (1999), *Optics of Liquid Crystal Displays*, Wiley.
