# Vapor–liquid equilibrium

For activity models, miscibility gaps, calorimetry and liquid coexistence data see [nonideal liquids and phase separation](liquids.md).

[`flash.hpp`](include/chemistry/phases/flash.hpp) supplies the C++20 target
`chemistry::phases`. At fixed temperature, pressure and overall composition
the flash finds the **molar** vapor fraction and the composition of each
phase present. Temperature is in K and pressure in Pa. Inputs can be mole
amounts or mole fractions. Component order is fixed at construction.

```cpp
#include <array>
#include <chemistry/phases/flash.hpp>
#include <iostream>

int main() {
  namespace cp = chemistry::phases;
  const auto gas = cp::methane_ethane();
  const auto r = gas.flash(220, 2e6, std::array{.5, .5});
  std::cout << "molar vapor fraction " << r.vapor_fraction << '\n';
  if (!r.liquid.empty() && !r.vapor.empty()) {
    const auto l = gas.state(220, 2e6, r.liquid, cp::Branch::liquid);
    const auto v = gas.state(220, 2e6, r.vapor, cp::Branch::vapor);
    std::cout << "CH4 fugacities in Pa " << l.fugacity[0] << ' ' << v.fugacity[0] << '\n';
  }
}
```

The equimolar methane–ethane example gives vapor fraction 0.54406. The
methane mole fraction is 0.22258 in the liquid and 0.73249 in the vapor.
Its fugacity is 1.31975 MPa in both phases. At 220 K this example crosses
the dew and bubble boundaries near 1.017 and 3.975 MPa, respectively.
Those pressures depend on the chosen interaction coefficients. The example
uses zero binary interactions. Absent phases have empty composition vectors.

## Equation of state

`PengRobinson` takes critical temperatures, critical pressures, acentric
factors and an optional symmetric matrix of dimensionless binary interactions
kᵢⱼ with zero diagonal. Entries must be below one. The default is zero.
The model uses the original [Peng and Robinson (1976)](https://doi.org/10.1021/i160057a011)
temperature dependence and classical quadratic mixing. With molar volume v,

$$
p=\frac{RT}{v-b}-\frac{a(T)}{v^2+2bv-b^2},\qquad
a=\sum_{ij}x_i x_j (1-k_{ij})\sqrt{a_i a_j},\quad b=\sum_i x_i b_i .
$$

Here aᵢ includes [the temperature correction](https://thermo.readthedocs.io/thermo.eos_mix.html#thermo.eos_mix.PRMIX)
[1 + κᵢ(1 − √(T/Tcᵢ))]², with κᵢ = 0.37464 + 1.54226ωᵢ − 0.26992ωᵢ².
The code uses full-precision critical constants Ωₐ ≈ 0.45723553 and
Ωᵦ ≈ 0.07779607. It rejects extrapolation past a zero of the correction's
unsquared factor.

With A = ap/(RT)² and B = bp/(RT), solve for u = Z − B in (0,1).
The cubic is (u − 1)(u² + 4Bu + 2B²) + Au = 0. The two stationary
points, where present, partition the interval into monotone pieces.
[Calx Brent](../../../foundations/calx/numerics/solvers/include/calx/solvers/roots.hpp)
brackets each upward crossing. These roots have negative isothermal pressure
derivative with respect to volume. `Branch::liquid` and `Branch::vapor`
choose the smallest and largest retained volumes. Both choices give the
same result for a single root. The default `Branch::stable` takes the smaller
Gibbs energy **at that composition**. Stability against a composition change
requires the separate flash calculation.

The returned `State` gives Z, molar volume in m³/mol, natural log fugacity
coefficients, fugacities fᵢ = xᵢpφᵢ in Pa, and residual G, H and S relative
to an ideal gas mixture of the same composition, T and p. The residual
energies are J/mol and entropy J/(mol K). The [cubic mixture fugacity
expression](https://idaes-pse.readthedocs.io/en/1.13.1/explanations/components/property_package/general/eos/cubic.html)
uses the partial derivatives of a and b. Temperature derivatives for the
residual enthalpy and entropy assume constant kᵢⱼ.

## Stability and flash

1. At feed fractions z, use the lower Gibbs energy volume root as the
   reference. Search trial compositions w starting from both Wilson estimates
   and from component-enriched seeds. The dimensionless tangent-plane distance
   is Σ wᵢ ln[wᵢφᵢ(w)/(zᵢφᵢ(z))]. A negative value proves instability.
   Normalized substitutions use wᵢ proportional to zᵢφᵢ(z)/φᵢ(w). See
   [Michelsen, part I](https://doi.org/10.1016/0378-3812(82)85001-2).
2. For an unstable feed, initialize Kᵢ from the lowest trial, with Wilson
   estimates as a fallback. [Rachford and Rice](https://doi.org/10.2118/952327-G)
   reduce component balances to Σ zᵢ(Kᵢ − 1)/(1 − β + βKᵢ) = 0 for the
   molar vapor fraction β. `rachford_rice(feed, ratios)` also exposes this
   step separately. Its endpoint results apply to the supplied K values.
   All K = 1 leaves the fraction indeterminate.
3. Compute xᵢ = zᵢ/(1 − β + βKᵢ), yᵢ = Kᵢxᵢ and update Kᵢ = φᵢᴸ/φᵢⱽ.
   The accepted split must conserve every component, lower total Gibbs
   energy, order the phase volumes and bring every nonzero component's
   log fugacities within 10⁻¹⁰. See [Michelsen, part II](https://doi.org/10.1016/0378-3812(82)85002-4).
   The returned diagnostics include the lowest trial distance, Gibbs energy
   change in J/mol of feed, largest log fugacity mismatch and split iterations.

For a pure subcritical component, use `saturation_pressure(t, lower, upper)`
with bounds bracketing equal fugacity inside the interval where both volume
roots exist. For example, methane at 150 K with 0.9 and 1.2 MPa bounds
gives 1.04693 MPa. A pure fluid at saturation needs an additional extensive
constraint to fix the phase fraction. The flash rejects this ambiguity.

### Applicability

Use this model for small, nonreacting, nonpolar mixtures with one vapor
and at most one liquid. It omits association, electrolytes, solids and
liquid–liquid or three-phase splits. Local stability searches can miss other
minima. A trial distance above −10⁻¹⁰ is treated as nonnegative. Nearly
coincident roots, tiny phase fractions and critical states need particular
care. Unresolved stability iterations or splits raise exceptions.
Single-fluid labels use the [Venkatarathnam–Oellrich phase identification
parameter](https://doi.org/10.1016/j.fluid.2010.12.001) with values above
one called liquid-like. In the supercritical region these labels describe
behavior along a continuous fluid branch. There is no sharp phase boundary.

## Verification

The [tests](tests/check_phases.cpp) read 42 reference flashes from a
separate [thermo FlashVL](https://thermo.readthedocs.io/thermo.flash.html)
calculation using PRMIX. The cases cover 190–275 K and 0.1–8 MPa, both
single phases, and splits near both boundaries. Methane–ethane–propane
adds three illustrative nonzero interactions. Rebuild the
[reference table](tests/fixtures/thermo.txt) with
[`tests/make_fixtures.py`](tests/make_fixtures.py) using thermo 0.6.1,
chemicals 1.5.2 and fluids 1.3.1. The generator also prints the pure
component data used in the examples. Python is optional for normal testing.

The largest absolute vapor fraction difference was below 10⁻¹⁰. Across
the coexisting phases the maximum relative fugacity mismatch was below
10⁻¹⁰. These checks compare two implementations of the same model.
Against the [NIST methane Antoine fit](https://webbook.nist.gov/cgi/cbook.cgi?ID=C74828&Mask=4)
of Prydz and Goodwin's data, the worst pressure difference was 1.55% at
nine temperatures from 100 to 180 K. Other checks cover the Clapeyron slope,
the partial molar derivative of residual G, the [ternary Rachford–Rice
example](https://chemicals.readthedocs.io/chemicals.rachford_rice.html),
the low-pressure limit, zero feed components and ordering invariance.
