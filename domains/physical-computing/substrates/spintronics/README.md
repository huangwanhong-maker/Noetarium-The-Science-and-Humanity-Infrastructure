# spintronics: Spin-Torque Oscillators, Magnetic Junctions, Spin Waves and Skyrmions

*Status: draft (2026-12-10): five simulators (48 checks), on physis's new `electromagnetism` (its decision 0030); proposed, awaiting review (ADR 0218).* Modes: reservoir, programmed. **Breadth:** networks of one kind of unit. Fast, solid state, at room temperature.

## 1. The Substrates

| Substrate | What it shows | Materials and reuse |
|---|---|---|
| Spin-torque nano-oscillators, alone (Torrejon et al. 2017) and coupled (Romera et al. 2018) | amplitude relaxation as fading memory; locking and synchronisation | CoFeB, MgO, Pt, Ta, W; cobalt, platinum, tantalum and tungsten are critical raw materials; made on chip lines; reusable |
| Magnetic tunnel junctions as memory cells (STT-MRAM) | a bit written by spin-transfer torque, kept by a barrier of tens of k_B T | as the oscillators; reusable |
| Stochastic magnetic tunnel junctions | telegraph switching over a barrier of a few k_B T: the random source of p-bits | as the oscillators |
| Magnonic waveguides (Khitun and Wang 2005; the monograph's ch. 35) | spin waves whose phase carries a bit; the majority gate by superposition; the half-wavelength inverter | yttrium iron garnet on gadolinium gallium garnet (yttrium and gadolinium are rare earths, and gallium a critical raw material); reusable |
| Skyrmion racetracks (Fert, Cros and Sampaio 2013; the monograph's ch. 35) | particle-like textures in notched slots, moved by spin–orbit torque: a shift register | Pt/Co/Ir multilayers (platinum and iridium are platinum group metals, cobalt a critical raw material); reusable |
| Magnetic networks and artificial spin ices (Gartside et al. 2022) | collective switching, many metastable states | permalloy (Ni, Fe), lithographed; reusable. *Planned* (§7) |

## 2. The Simulators

1. **The spin-torque oscillator** (`spin_torque_oscillator.hpp`).
   - *Model.* Slavin and Tiberkevich's universal auto-oscillator (2009):
     - ċ = −iω(p)c − Γ_G(1 + Qp)c + σI(1 − p)c + f(t) + ξ(t), with ω(p) = ω₀ + Np;
     - injection locking, and two oscillators coupled by κe^{iβ};
     - the reservoir with virtual nodes after Torrejon et al. (2017): the current I_dc(1 + ε m_k u_n), the amplitude read at the end of each node.
   - *Defaults (declared, illustrative).* Of the order of a nano-pillar's: ω₀/2π = 5 GHz, Γ_G/2π = 50 MHz.
   - *Noise.* Complex white noise of strength D from a calx keyed stream; switchable.
   - *Integrator.* Classical Runge–Kutta in the frame rotating at ω₀, the noise's increment added at each step.
   - *Stands on.* calx `linalg` and `random`, `runtime`. The check reads the reservoir through `tyche::learning` (`compare`, `memory_capacity`, `narma`, `tapped_delay`).
   - *Checks (12).*
     - The stationary power (ζ − 1)/(ζ + Q) at two currents.
     - The frequency ω₀ + Np₀.
     - The power's relaxation rate 2Γ_G(ζ − 1).
     - The mean power below threshold, D/(Γ_G(1 − ζ)).
     - The injection-locking edge (f/√p₀)√(1 + ν²).
     - The mutual-locking edge 2κ at β = 0 and 2κ√(1 + ν²) at tan β = ν.
     - At 1 % depth the oscillator agrees with its linear twin.
     - The memory capacity is at most the number of nodes.
     - The three reservoirs are compared on one split.
     - The Joule energy per sample.
2. **The memory cell** (`macrospin.hpp`).
   - *Model.* A perpendicular CoFeB/MgO junction whose free layer is one macrospin.
     - The Landau–Lifshitz–Gilbert equation with Slonczewski's damping-like torque a = ħηI/(2eM_sV).
     - The threshold I_c0 = 2eαM_sVB_K/(ħη) (Sun 2000).
     - Slonczewski's cosine law of conductance.
     - Writing from a current or a voltage source.
     - Write errors: the Boltzmann probability of an initial angle smaller than the one the pulse can switch.
     - Retention: the exact Néel–Brown first-passage time.
     - Read disturbance: the same, over the barrier the read current lowers.
   - *Defaults.* The material is the monograph's ch. 35 table: M_s = 1100 kA/m, α = 0.012. The geometry, η and the resistances are declared; B_K is set so that Δ = 60 at 300 K.
   - *Noise.* Brown's thermal field from a calx keyed stream; off during a write unless asked for.
   - *Integrator.* Heun's method by rotations (physis), second order.
   - *Stands on.* physis `electromagnetism` and `units`, calx `quadrature`, `random` and `solvers`, `runtime`.
   - *Checks (8).*
     - 0.98 I_c0 leaves the AP state; 1.02 I_c0 switches.
     - The switching time and energy from a current source against closed forms.
     - The same from a voltage source.
     - Simulated write errors against the Boltzmann probability.
     - The exact mean time between reversals against twice Brown's asymptote.
3. **The stochastic junction** (`stochastic_junction.hpp`).
   - *Model.* The memory cell with its barrier lowered to Δ = 1.5 (declared), biased by a field or a current, h = B_a/B_K + I/I_c0. It is read with hysteresis at ±x_t, so that its state is a renewal process whose mean dwell is the exact first passage from +x_t to −x_t. Beside it stands the telegraph reduction, whose rates are the macrospin's exact dwells, followed under a varying bias by thinning (Lewis and Shedler 1979). Its linear response and signal-to-noise ratio (McNamara and Wiesenfeld 1989) show stochastic resonance.
   - *Noise.* The thermal field and the telegraph's draws, from calx keyed streams.
   - *Stands on.* `macrospin.hpp`; physis `electromagnetism`; calx `quadrature` and `random`; `runtime`.
   - *Checks (8).*
     - Under a field bias, ⟨m_z⟩ against Boltzmann's mean.
     - ⟨s⟩ against (τ₊ − τ₋)/(τ₊ + τ₋).
     - The mean dwell against the exact first passage.
     - Under a current bias, ⟨m_z⟩ against Boltzmann's mean at h = I/I_c0, which is exact for this geometry.
     - The dwell law d ln τ₊/dh → 2Δ at Δ = 20 and 40.
     - The telegraph's response in phase and in quadrature against A cos φ and A sin φ.
4. **The magnonic waveguide and majority gate** (`magnonic.hpp`).
   - *Model.* Exchange spin waves on physis's chain of macrospins under the Landau–Lifshitz–Gilbert equation, with the discrete dispersion ω(k) = γ[B + (4A/(M_s a²))(1 − cos ka)] and absorbing ends.
     - Each source is a transverse field cos(ωt + φ) raised by a ramp, read by lock-in.
     - The inline majority gate, with an inverter half a wavelength long.
     - The wave's energy Σ(M_sVω/(2γ))θ², and its power (M_sSω/(2γ))θ²v_g.
   - *Defaults.* The material is the monograph's ch. 35 table (YIG: M_s = 140 kA/m, A = 3.7 pJ/m, α = 5 × 10⁻⁵). The bias of 0.1 T, the cell, the wavelength of 100 nm and the absorbers are declared.
   - *Noise.* None (the gate at zero temperature).
   - *Stands on.* physis `electromagnetism`.
   - *Checks (9).*
     - The downstream wave is the dispersion's.
     - The reflection from the absorbing end.
     - Superposition of three sources.
     - All eight inputs give the majority.
     - The worst modulus and phase against ideal superposition.
     - The inverter in modulus and in phase.
     - The wave's energy against the closed form.
5. **The skyrmion racetrack** (`skyrmion_track.hpp`).
   - *Model.* Rigid Néel skyrmions moving by Thiele's equation, αDv + Gẑ × v = F (Thiele 1973).
     - The 360° wall profile (Romming et al. 2015); G and D by quadrature.
     - The spin–orbit force from the profile.
     - Notches U = (V₀/2)(1 − cos 2πx/d), with V₀ = 40 k_B T (declared).
     - Repulsive edges, annihilation at the edge, and a shift register.
     - The Joule heat of the heavy metal per slot.
   - *Defaults.* The material is the monograph's ch. 35 table (Pt/Co/Ir: M_s = 950 kA/m, α = 0.08). The radius, the wall, the spin Hall angle, the heavy metal and the edges are declared.
   - *Noise.* None (hopping over the notches is not modelled).
   - *Integrator.* RK4 (physis).
   - *Stands on.* physis `electromagnetism` and `units`, calx `quadrature` and `solvers`.
   - *Checks (11).*
     - The profile's charge is −1.
     - The force integral against a brute-force grid.
     - Free motion goes at the Hall angle.
     - Ten slots against ten periods of Adler's equation with friction.
     - Guided by the edge: its velocity F/(αD), and its offset at the root of F_edge(y) = GF/(αD).
     - Annihilation either side of F_max.
     - Depinning either side of F_c.
     - A window of pulse lengths moves one slot per pulse.
     - 1011 is shifted three slots by three pulses.

The oscillator, the memory cell and the stochastic junction are `runtime::Backend`s. The waveguide, the gate and the track are classes of their own.

## 3. Tasks and their Lowering

- **Filters and learning** (the oscillator as a reservoir with virtual nodes, read out by `tyche::learning`).
- **Functions** (the majority gate and the inverter: a complete Boolean basis with 0 and 1).
- **Memory** (the junction's write, retention and read; the racetrack as a shift register).
- **Phenomena** (injection and mutual locking; stochastic resonance; random bits for the p-bits of `probabilistic`).

## 4. What the Foundations Gained and Must Gain

- **physis gained a module, `electromagnetism`, with `magnetisation.hpp`** (27 checks). It holds:
  - the macrospin under the Landau–Lifshitz–Gilbert equation, with Slonczewski's torque and Brown's field, stepped by Heun's method by rotations;
  - the closed forms of Kittel, the Stoner–Wohlfarth astroid, damped relaxation and spin-torque switching;
  - Néel and Brown's exact first passage by quadrature, under a bias, and the equilibrium mean;
  - the exchange chain with damping per cell, its discrete dispersion and exact decay length;
  - Thiele's equation, with the Belavin–Polyakov integrals.

  It needs a CMake target `physis::electromagnetism` on `calx::quadrature`, `calx::random` and `physis::units`. That target is not written, since the CMakeLists are not this family's.
- **Must gain, for the plan.** Dipolar fields between macrospins (demagnetising tensors and point dipoles) for networks and spin ices; and the dipolar spin-wave dispersion (Kalinikos and Slavin 1986) for wide waveguides.

## 5. The Monograph's Claims and how they Fared

- **The majority gate (ch. 35).**
  - Its truth table holds on the Landau–Lifshitz–Gilbert chain for all eight inputs.
  - The outputs lie within 5.1 × 10⁻⁴ in modulus and 2.9 × 10⁻⁴ rad in phase of ideal superposition. A split vote keeps the modulus 1/3 on which the chapter's tolerance ε_max < 1/3 rests.
  - The λ/2 inverter reverses the sign within 1.5 × 10⁻⁴.
- **Spin waves (ch. 35).**
  - In YIG at 0.1 T a 100 nm exchange wave is at 8.46 GHz with v_g = 1094 m/s. This is of the order of the chapter's Damon–Eshbach 1.2 km/s, though on another branch, which is not modelled.
  - It decays over 0.41 mm (v_g/(αω)).
- **The energy of magnonic logic (ch. 35).**
  - A wave of cone angle 0.05 carries 5.8 × 10⁻¹¹ W, or 5.8 × 10⁻²⁰ J in 1 ns. That is below the attojoule, and 10³ to 10⁴ times below the table's 0.05–1 fJ per majority operation.
  - If the table's figure holds, the transducers set it, and they are not modelled. The chapter's own caveat about the wall-plug energy is borne out in direction; its size is not computed.
- **Skyrmion speed (ch. 35).**
  - A free ferromagnetic skyrmion at the declared force moves at 22.4 m/s at a Hall angle of 1.44 rad, which bears out the chapter's cap below 50 m/s for free motion.
  - On a track with repulsive edges the rigid skyrmion is guided at F/(αD): 1229 m/s at the same force, faster by 1 + G²/(αD)².
  - Up to annihilation at F_max = 2.27 × 10⁻¹¹ N, so the Hall angle limits speed through annihilation, not to 50 m/s. Deformation near the edge, which is left out, would lower this.
  - The antiferromagnetically coupled (SAF) skyrmions' zero Hall angle is not simulated.
- **Skyrmion shifts (ch. 35 table: 5–40 fJ per shift, 0.2–2 ns, for SAF tracks).**
  - At 1.3 F_c the ferromagnetic track's heat is 11.5 fJ per slot in a pulse of 0.235–0.245 ns: within both ranges.
  - The window of pulse lengths that moves exactly one slot is only 4 % wide.
  - A sudden current depins at 0.871 F_c, below the static threshold, because of the edge's gyrotropic push.
  - Retention rests on the declared notch depth of 40 k_B T; hopping is not simulated.
- **The memory cell (materials of ch. 35).** At Δ = 60, I_c0 = 30.2 µA.
  - A write at 2I_c0 takes 5.52 ns and 0.139 pJ: 4.8 × 10⁷ times k_B T ln 2.
  - Pulses of 4.686 ns fail 328 times in 1000, against the Boltzmann probability of 0.3267.
  - The mean time between reversals is 1.4 × 10⁹ years; the loss within 10 years is 7.1 × 10⁻⁹.
  - A 10 ns read at 0.2 I_c0 disturbs the bit with probability 2.1 × 10⁻¹⁶.
- **The stochastic junction (the device for ch. 36).**
  - The dwell exponent is d ln τ/dh = 2Δ, as Brown's (1 ± h)² gives.
  - At Δ = 4 the thresholded state's mean follows Boltzmann's sign-mean (0.5748 against 0.5718 at h = 0.1), not tanh(2Δh) (0.6640).
  - The telegraph's response has slope c = 6.55, not 2Δ = 8.
  - At a fixed field the signal-to-noise ratio peaks at Δ = 2.75. Brown's asymptotic rate puts it at 2.5, and the quartic well's rule D = ΔV/2 would put it at 2.
- **The oscillator reservoir (the family's plan, after Torrejon et al.).**
  - At 30 % depth on NARMA2 the oscillator's error (0.856) is no better than its linear twin's (0.853), and far worse than a 24-tap delay line's (0.346).
  - Its memory capacity is 1.09.
  - It costs 2.4 × 10⁻¹¹ J per input sample.
  - It does not beat the baselines on this task.
- **Locking.**
  - The widening of the locking range by √(1 + ν²) holds for injection, within 3.6 × 10⁻³.
  - For two oscillators coupled in phase (β = 0) it is absent. It is reached only at tan β = ν, which corrects the first plan's statement for electrical coupling.

## 6. What was not Built, and Why

- **Magnetic networks and artificial spin ices** (the first plan's item 2). They need dipolar coupling in physis (§4), and none of the monograph's chapters 35 to 40 describes them.
- **SAF skyrmions, and skyrmion breathing and deformation** (ch. 35). The track's skyrmions are rigid. A coupled pair with G₁ + G₂ = 0 needs an interlayer law that is not written.
- **Full micromagnetics with the Dzyaloshinskii–Moriya interaction.** It is too large for a least model: Thiele's equation carries the mechanism.
- **Dipolar spin waves, width modes and transducers** (ch. 35). The transducers' energy is the open term of the magnonic account.
- **SOT-MRAM and voltage-controlled anisotropy.** Not described as substrates by the texts.
- **P-bits and Ising machines** (ch. 36, 37). They are `probabilistic`'s.

## 7. The Plan of Simulators not yet Written

1. **Magnetic networks.** Macrospins under the Landau–Lifshitz–Gilbert equation coupled by their dipolar fields, as a reservoir (Gartside et al. 2022).
2. **SAF racetracks.** Two Thiele textures of opposite charge, bound by an interlayer coupling.
3. **Dipolar magnonics.** The Kalinikos–Slavin dispersion in a waveguide of finite width, with an antenna's coupling and loss.

## 8. References

Written from memory, to be checked.

- Adler, R. (1946), A study of locking phenomena in oscillators, *Proceedings of the IRE* 34, 351–357.
- Brown, W. F. (1963), Thermal fluctuations of a single-domain particle, *Physical Review* 130, 1677–1686.
- Fert, A., Cros, V. and Sampaio, J. (2013), Skyrmions on the track, *Nature Nanotechnology* 8, 152–156.
- Fischer, T. et al. (2017), Experimental prototype of a spin-wave majority gate, *Applied Physics Letters* 110, 152401.
- Gardiner, C. W. (2009), *Stochastic Methods*, 4th ed., Springer.
- Gartside, J. C. et al. (2022), Reconfigurable training and reservoir computing in an artificial spin-vortex ice via spin-wave fingerprinting, *Nature Nanotechnology* 17, 460–469.
- Gilbert, T. L. (2004), A phenomenological theory of damping in ferromagnetic materials, *IEEE Transactions on Magnetics* 40, 3443–3449.
- Herring, C. and Kittel, C. (1951), On the theory of spin waves in ferromagnetic media, *Physical Review* 81, 869–880.
- Kalinikos, B. A. and Slavin, A. N. (1986), Theory of dipole-exchange spin wave spectrum for ferromagnetic films with mixed exchange boundary conditions, *Journal of Physics C* 19, 7013–7033.
- Khitun, A. and Wang, K. L. (2005), Nano scale computational architectures with spin wave bus, *Superlattices and Microstructures* 38, 184–200.
- Lewis, P. A. W. and Shedler, G. S. (1979), Simulation of nonhomogeneous Poisson processes by thinning, *Naval Research Logistics Quarterly* 26, 403–413.
- McNamara, B. and Wiesenfeld, K. (1989), Theory of stochastic resonance, *Physical Review A* 39, 4854–4869.
- Romera, M. et al. (2018), Vowel recognition with four coupled spin-torque nano-oscillators, *Nature* 563, 230–234.
- Romming, N. et al. (2013), Writing and deleting single magnetic skyrmions, *Science* 341, 636–639.
- Romming, N. et al. (2015), Field-dependent size and shape of single magnetic skyrmions, *Physical Review Letters* 114, 177203.
- Slavin, A. and Tiberkevich, V. (2009), Nonlinear auto-oscillator theory of microwave generation by spin-polarized current, *IEEE Transactions on Magnetics* 45, 1875–1918.
- Slonczewski, J. C. (1996), Current-driven excitation of magnetic multilayers, *Journal of Magnetism and Magnetic Materials* 159, L1–L7.
- Stoner, E. C. and Wohlfarth, E. P. (1948), A mechanism of magnetic hysteresis in heterogeneous alloys, *Philosophical Transactions of the Royal Society A* 240, 599–642.
- Sun, J. Z. (2000), Spin-current interaction with a monodomain magnetic body: a model study, *Physical Review B* 62, 570–578.
- Thiele, A. A. (1973), Steady-state motion of magnetic domains, *Physical Review Letters* 30, 230–233.
- Torrejon, J. et al. (2017), Neuromorphic computing with nanoscale spintronic oscillators, *Nature* 547, 428–431.
