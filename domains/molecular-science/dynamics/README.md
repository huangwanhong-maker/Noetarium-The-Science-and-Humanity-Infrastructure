# Molecular dynamics

The force callback takes unwrapped positions in nm and returns a [potential evaluation](../geometry/). The [integrators](include/molecular_science/dynamics/integrate.hpp) store Cartesian positions and velocities at the same time. An optional observer receives the initial frame and each subsequent frame. It sees a reference to the live state, so copy frames you need later. A run of N steps evaluates the forces N+1 times.

| Calculation | Interface | Interpretation |
|---|---|---|
| Isolated system | `verlet(state, field, Step{dt}, steps, observer)` | Velocity Verlet, including optional [RATTLE](https://doi.org/10.1016/0021-9991(83)90014-1) bond constraints |
| Thermal bath | `langevin(state, field, dt, steps, Bath{kelvin, friction}, rng, observer)` | [BAOAB](https://arxiv.org/abs/1304.3269) with exact Ornstein–Uhlenbeck noise, unconstrained |
| Multiple time steps | [`respa` and `thermal_respa`](respa.md) | Reversible nested force groups, cached corrections, stochastic velocity rescaling and resonance checks |
| Volume fluctuations | `volume_move(state, box, energy, kelvin, pressure_bar, width, rng)` | Isotropic Monte Carlo proposal for unconstrained atoms |
| Structure and transport | [`analysis.hpp`](include/molecular_science/dynamics/analysis.hpp) | Pair distribution, mean squared displacement, velocity autocorrelation and two diffusion estimates |

## Choosing the ensemble

Use daltons, nm, ps and kJ/mol. `maxwell` draws the velocities at a temperature in kelvin. By default it removes translation without rescaling the remaining samples. Count 3N degrees of freedom, subtracting three for removed translation and one per independent bond constraint. Supply this number to `Energy::temperature`. The optional fixed momentum bath assumes translation-invariant forces. Friction is in ps⁻¹. For an isolated molecule decide separately whether to remove overall rotation.

In a microcanonical calculation inspect total energy and repeat with half the step. In a bath inspect distributions across independent runs. Velocity statistics depend on timestep. Do not ascribe physical diffusion rates to strongly thermostatted trajectories without a friction study. [GROMACS's reference](https://manual.gromacs.org/current/reference-manual/algorithms/molecular-dynamics.html) discusses force, pressure and temperature conventions.

For constraints supply `Step{dt, {{i,j,length_nm}, ...}}` starting from a geometry satisfying each distance. Keep molecules whole. The initial velocity is projected onto the tangent space. Each step uses old bond gradients in the position solve and new ones in the velocity solve. The sparse iteration fails on excessive rotations or nonconvergence. Use independent constraints. The reported pressure covers **unconstrained atomic systems**. It omits constraint impulses.

Interleave thermal propagation with [volume moves](https://docs.openmm.org/latest/api-c%2B%2B/generated/MonteCarloBarostat.html) at the same temperature. The energy callback receives positions and the proposed box. Rebuild cell-dependent field parameters on acceptance. A symmetric proposal in log volume of half-width `width` contributes $(N+1)\log(V'/V)$ to the log acceptance ratio along with $-(\Delta U + p\Delta V)/(RT)$ in consistent units. Return positive infinity to reject forbidden trial volumes. This atomic scaling rule assumes no holonomic constraints and no fixed centre of mass.

## Analysis checks

The [tests](tests/check_dynamics.cpp) compare against the dense Calx RATTLE solver and analytic rotating and oscillating systems. They measure the canonical second moments of a harmonic oscillator, the radial distribution of independent uniform particles and the ideal gas identity $\langle V\rangle=(N+1)RT/p$. The histogram uses the finite count of distinct pairs and the exact volume of each spherical shell. The mean squared displacement uses unwrapped coordinates at uniform cadence. `diffusion` uses a least-squares slope over chosen lags divided by six and the trapezoidal integral of the velocity correlation divided by three. A ballistic trajectory in the tests deliberately gives two different answers. Seek a diffusive window and use independent blocks for uncertainties.
