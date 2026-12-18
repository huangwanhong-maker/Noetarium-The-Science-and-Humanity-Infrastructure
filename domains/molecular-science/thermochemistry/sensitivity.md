# Thermodynamic response of an equilibrating ideal gas

Use `<molecular_science/thermochemistry/sensitivity.hpp>` with
`molecular_science::thermochemistry`. The input follows
[the fixed-temperature gas solver](README.md). Every species in the
temperature model must have consistent enthalpy, heat capacity, entropy and
Gibbs energy on the same reference scale.

```cpp
#include <molecular_science/thermochemistry/examples.hpp>
#include <molecular_science/thermochemistry/sensitivity.hpp>
using namespace molecular_science::thermochemistry;

int main() {
  auto gases = [](double t) {
    return std::array{GasSpecies{{1,0,1},gri30::co.at(t)},
                      GasSpecies{{0,2,1},gri30::h2o.at(t)},
                      GasSpecies{{1,0,2},gri30::co2.at(t)},
                      GasSpecies{{0,2,0},gri30::h2.at(t)},
                      GasSpecies{{1,4,0},gri30::ch4.at(t)}};
  };
  const std::array feed{1.,1.,0.,0.,0.};  // mol
  auto r = thermal_response(gases(875), feed, 2.4e5);
  auto state = equilibrium_at(gases, feed, bar, Fixed::enthalpy, r.enthalpy, 500., 1250.);
  return state.state.temperature > 842 && state.state.temperature < 843 ? 0 : 1;
}
```

## Which heat capacity?

At 875 K and 240 kPa the example has a frozen heat capacity of 77.680 J/K.
Allowing all five gases to re-equilibrate raises it to 361.042 J/K.
Reaction enthalpy accounts for the difference. Both values apply to the
**entire feed**. Dividing by the current mole count is a separate choice,
because that count can change with temperature.

| Result | Convention |
|---|---|
| `enthalpy`, `entropy`, `volume` | Total J, J/K, m³ including ideal mixing |
| `dn_dlog_temperature` | Mole derivatives at fixed pressure and elemental inventory |
| `dn_dlog_pressure` | Mole derivatives at fixed temperature and elemental inventory |
| `dn_dperturbation` | Response to a supplied vector of standard Gibbs energy derivatives in J/mol per parameter unit |
| `expansion`, `compressibility` | Dimensionless $\alpha=\partial\ln V/\partial\ln T$ and $\beta=-\partial\ln V/\partial\ln p$ |
| `sound_speed(mass)` | Equilibrium sound speed in m/s using total mass in kg |

## Implicit differentiation

Write $N$ for total moles, $q_i=\sqrt{x_i}$ for roots of mole fractions
and $B=\mathrm{diag}(q)A$ for the weighted atom-count matrix. In the scaled
coordinates $u_i=dn_i/(Nq_i)$, balance gives $B^\mathsf{T}u=0$.
Infeasible species stay at zero. On the feasible composition space the
ideal mixing Hessian becomes $I-qq^\mathsf{T}$.

A pivoted QR isolates the balance space without squaring the condition
number. Let $z$ be the tail of $Q^\mathsf Tq$ beyond the rank, and $f$
the corresponding tail of the forcing in these coordinates. The solution
in the tail is $f+z(z^\mathsf Tf)/(1-z^\mathsf Tz)$. The denominator
is evaluated from the squared norm of the leading coordinates of
$Q^\mathsf Tq$. The temperature, pressure and optional energy directions
before transformation are $q_i h_i/(RT)$, $-q_i$ and $-q_i\,dg_i^\circ/(RT)$.
Only one weighted factorization is needed for these directions.

For temperature forcing $f$, the equilibrium heat increment is
$NR(\|f\|^2+(z^\mathsf Tf)^2/(1-\|z\|^2))$. This expression is nonnegative.
Then $C_V=C_p-NR\alpha^2/\beta$ and
$-(\partial\ln p/\partial\ln V)_S=C_p/(\beta C_V)$.
`equilibrium_at` solves for total enthalpy or total entropy at a supplied
pressure, using derivatives $C_p$ and $C_p/T$ with a bracketed Newton step.
The temperature bracket must lie in the fit range, with fixed species and
element counts. A residual scaled by the local thermal derivative controls
the temperature error. Inspect the returned residual in J or J/K.

## Checks and limits

[The checks](tests/check_sensitivity.cpp) cover differentiated element
balances, reference shifts, analytic dissociation, envelope derivatives,
a Maxwell relation and a very small inventory. Run
`python tests/response_reference.py` with Cantera 3.2 and NumPy from this
folder to reproduce the independent comparisons. The example gives
567.553 m/s at a mass of 0.046025 kg. Going to 1 bar gives 842.304 K at
constant enthalpy or 813.170 K at constant entropy.

For the initial state, Cantera's Gibbs and element-potential solvers agree
to about $10^{-9}$ J in total enthalpy. Its VCS result differs by
$1.65\times10^{-4}$ J in this case even at tight requested tolerances.
The reference therefore uses the Gibbs solver for temperature and pressure
and VCS for entropy and enthalpy constraints. The sound-speed comparison
uses a [constant-entropy density derivative](https://cantera.org/stable/examples/python/thermo/sound_speed.html).
Finite differences are confined to the checks.

This model assumes a smooth, single gas phase with a fixed inventory and
instantaneous equilibration. The heat capacities do not predict the
frequency-dependent response of a gas with slow reactions. A loss of
numerical rank or nonpositive isochoric heat capacity is reported as an
error. Additional phases require treatment of changing active constraints.
[Reaktoro](https://reaktoro.org/api/classReaktoro_1_1EquilibriumSolver.html)
supports more general equilibrium sensitivities. A
[2026 differentiable phase-equilibrium preprint](https://arxiv.org/abs/2603.11249)
investigates differentiation for learned thermodynamic models.
