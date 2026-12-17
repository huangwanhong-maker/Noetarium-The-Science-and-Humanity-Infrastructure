# Finite-thrust interplanetary legs

[This header](include/navigation/interplanetary/low_thrust.hpp) adds two operations to `navigation::interplanetary`. `powered_leg` evaluates an inertial thrust schedule. `low_thrust` searches for controls that match a fixed departure and arrival, with optional local fuel reduction. Both use SI units. Each returned leg contains the full schedule, time of flight, mass and motion at every segment boundary, and separate mismatch vectors at the intermediate match and at arrival.

## Choosing a method

| Task | Available approach |
|---|---|
| Sweep many candidate dates with instantaneous escape and capture | [Lambert transfers and porkchops](include/navigation/interplanetary/transfers.hpp) from ephemeris states, followed by the [tour search](include/navigation/interplanetary/tours.hpp) for multiple encounters |
| Estimate slow orbit raising or solve for a continuous optimal-control extremal | [Physis low thrust](../../../foundations/physis/mechanics/include/physis/mechanics/low_thrust.hpp) supplies Edelbaum transfers, solar sails, modified equinoctial elements and indirect energy or smoothed fuel shooting |
| Fit a prescribed number of powered segments with a propellant budget | Fixed-grid, finite-thrust, forward–backward shooting in this module |
| More detailed optimisation | Variable segment lengths, analytic sensitivities and other dynamical models are described by [Izzo et al. (2026 preprint)](https://arxiv.org/abs/2605.11043). [Acciarini et al. (2026 preprint)](https://arxiv.org/abs/2605.23770) examine reachability by maximum initial mass. Those refinements remain open here. |

The segmented construction follows the direct shooting lineage of [Sims–Flanagan legs](https://esa.github.io/pykep/notebooks/leg_sims_flanagan.html). Here thrust acts throughout each segment, as in [zero-order hold](https://esa.github.io/pykep/notebooks/leg_zoh.html).

## Dynamics and constraints

The spacecraft is a point mass accelerated by one central body and an engine of maximum thrust $T$ and constant effective exhaust speed $c$. Each command $u_k$ is a three-component vector fixed on inertial axes for $h=Δt/N$ seconds. The command norm is the throttle fraction.

$$
\dot r=v, \quad \dot v=-\frac{μr}{|r|^3}+\frac{T u_k}{m}, \quad
\dot m=-\frac{T|u_k|}{c}, \quad |u_k|\le1.
$$

Mass is affine during a burn. Its boundary values come directly from the schedule. All must remain at or above the specified dry mass. Zero command coasts. The integral of the thrust acceleration magnitude is $c\log(m_0/m_f)$, returned by `delta_v()`. It excludes planetary departure and capture costs.

The ephemeris overload takes departure and arrival epochs in seconds of TDB past J2000.0. It uses [`Planets`](include/navigation/interplanetary/transfers.hpp) for the endpoint positions, velocities and the central gravitational parameter. Optional `leaving` and `reaching` velocity offsets in m/s are added to the corresponding planet velocities. Their defaults give a heliocentric rendezvous at both ends. No planetary force acts on the spacecraft during the leg. An alternative overload takes the two `Motion` values, central gravitational parameter and flight time directly.

## Numerical procedure

1. Start with zero throttle in each of at least two equal segments. Map each trial vector $z$ to $z/\sqrt{1+z\cdot z}$ with a small roundoff margin. If necessary, reduce all commands together to respect the total mass budget. This preserves their directions.
2. Use physis's DOP853 flow to integrate the first $\lfloor N/2\rfloor$ segments forward and the rest backward with the same mass history. Divide the three position differences by the departure radius and the three velocity differences by the circular speed there.
3. Use calx's central-difference Jacobian and least-norm Newton step with backtracking. Replay every segment from departure. A solution is marked `converged` only when the norms of both position errors and both velocity errors, in these units, pass `tolerance`.
4. If requested, project the fuel gradient onto the null space of the linearised matching equations. Re-correct each trial, replay it, and accept it only if it consumes less fuel and passes both closure tests.

The projected steps seek local improvements. The fastest or cheapest trajectory may follow a different branch, leave on a different date, or use a different thrust grid. Failure to converge leaves a candidate with reported errors and does not establish infeasibility. The control norm has a corner at coast and the budget projection has a corner at saturation. Near these boundaries central differences may stall. A singular central encounter or failure of numerical propagation can raise an exception.

## Earth to Mars example

This is a synthetic transfer with planetary states from DE440s. Use an existing `Planets` object and convert 1 July 2020 at midnight UTC with `metrology::time`, as shown in the [test](tests/check_low_thrust.cpp).

```cpp
#include <navigation/interplanetary/low_thrust.hpp>

navigation::interplanetary::LowThrustSolution
earth_mars(const navigation::interplanetary::Planets& planets, double depart) {
  using namespace navigation::interplanetary;
  using astronomy::ephemerides::BODIES;
  const ElectricPropulsion craft{1000, 500, 0.6, 32000};
  const LowThrustOptions search{12, 16, 2, 1e-11};
  return low_thrust(planets, BODIES[3], BODIES[5], depart, depart + 280 * DAY, craft, search);
}
```

The calculation used 12 controls over 280 days. For a 1,000 kg initial mass, 500 kg dry mass, 0.6 N engine and 32 km/s exhaust, the first feasible schedule used about 219.79 kg. Two projected steps reduced that to 208.31 kg. The largest commanded throttle fraction was about 0.858. Cartesian replay missed the target by about 0.007 m. A second integration in modified equinoctial elements, with an independent mass state and forces projected into the local radial, transverse and normal axes, missed by about 0.018 m.

These distances measure numerical agreement within the chosen equations. Launch, escape, arrival capture, planetary perturbations, manoeuvre errors, power variation, engine pointing, eclipses, minimum solar distance and other operational constraints are outside the model. The results support preliminary comparisons only.

The data-free checks cover an inclined rendezvous, the two-body coast, constant force against an integrated rocket equation in negligible gravity, dry mass and throttle rejection, and a failed rendezvous without propellant. The Earth–Mars check additionally reads `jpl-de440s/de440s.bsp` from `SCIENCE_CACHE` or the repository data cache. It skips that case when the kernel is absent.
