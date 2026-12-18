# Overlapping double layers in a slit

[confinement.hpp](include/chemistry/solutions/confinement.hpp) extends the [single-wall theory](interface.md) to two parallel walls. It calculates equilibrium ion partitioning, signed disjoining pressure and, under potential control, the electronic capacitance matrix. The electrolyte can be asymmetric and the surfaces can differ in site chemistry, charge control and compact capacitance.

A slit exchanges mobile species with a large reservoir. Its width is the separation in metres between the two diffuse planes. The compact layers lie outside this interval. The left and right reaction planes can have different potentials from their adjacent liquid. The field is positive from left to right.

## Example

Link `chemistry::solutions`. The example uses a synthetic mixed-valence support electrolyte with prescribed pH. For a complete acid mixture use `Electrolyte::from_solution` or `Electrolyte::from_titration` as described in [the reservoir guide](interface.md).

```cpp
#include <chemistry/solutions/confinement.hpp>
#include <iostream>

int main() {
  using namespace chemistry::solutions::surface;
  Electrolyte bath(7.4,{{.006,1},{.009,-1},{.0025,2},{.001,-2}});
  Surface wall{{{1.1e-6,1,{5.5,9.1}},{.4e-6,0,{7.7}}},-.0042,.65};
  Boundary oxide{wall};
  Boundary electrode{wall,Control::potential,.020};
  const double gap = 3e-9;
  const auto equal = slit(bath,gap,oxide,oxide,{512});
  const auto mixed = slit(bath,gap,oxide,electrode,{512});
  const auto uniform = donnan(bath,gap,oxide,oxide);
  std::cout << equal.disjoining_pressure << ' ' << mixed.disjoining_pressure
            << ' ' << uniform.disjoining_pressure << '\n';
  const auto pair = slit(bath,gap,electrode,electrode,{512});
  std::cout << pair.capacitance.value()[0][1] << '\n';
}
```

The pair of identical regulated surfaces repels with about 24.84 kPa. Holding one reaction plane at +20 mV gives attraction of about 22.43 kPa. For the first case the uniform Donnan estimate is 34.69 kPa, showing that the field across this gap matters. With two potential-controlled plates the off-diagonal response is about −0.07738 F/m². The example describes solutions of a continuum model. At nanometre scales, check whether hydration and confinement invalidate its parameters.

### Boundary conditions

`Boundary{wall,Control::charge,value}` prescribes electronic charge in C/m². The default is zero. The sum of permanent, electronic and protonation charge gives the supported charge $q$. Only a wall without responsive sites has constant **total** charge in this mode. For liquid potential $V_d$ and reaction potential $V_0$, the local equation is

$$
V_0=V_d+q/C_S,\qquad
q=q_e+\sigma_{\rm fixed}+\sigma_{\rm site}(V_0).
$$

The compact layer and protonation state are solved together. The derivative $-dq/dV_d=C_{\rm site}/(1+C_{\rm site}/C_S)$ enters the finite-volume Jacobian. Surface families use the same intrinsic pKa and site density conventions as [the isolated surface](interface.md).

`Boundary{wall,Control::potential,value}` prescribes $V_0$ in volts relative to bulk. With finite $C_S$, $q=C_S(V_0-V_d)$. Infinite compact capacitance fixes $V_d$ directly. Electronic charge is inferred after subtracting permanent and binding charge. For very large compact capacitance, the solver recovers total charge from the local electric flux to avoid amplifying roundoff in the voltage drop.

## Nonlinear solution and diagnostics

In units $s=\kappa x$, $y=V/V_T$ with Debye length $\kappa^{-1}$ and thermal voltage $V_T$, the governing equation reads

$$
y''(s)=g(y)=-\frac{\sum_i z_i c_i [\exp(-z_i y)-1]}{\sum_i z_i^2 c_i}.
$$

The reservoir concentrations $c_i$ are in mol/m³. Bulk neutrality makes subtraction of one exact. `slit` discretizes the equation with a uniform node-centred finite volume grid and half volumes at the two boundaries. The interior residual on spacing $\delta$ is $(2y_j-y_{j-1}-y_{j+1})/\delta+\delta g(y_j)$. At a wall, the outward field into solution supplies the charge term $q/(\epsilon\kappa V_T)$. Both walls enter the global charge balance with the same sign.

The local derivative $g'$ is positive. With the compact and site derivatives the Newton system is symmetric positive definite after eliminating prescribed liquid potentials. A direct tridiagonal solve costs linear work and storage in grid size. The damping test applies the current inverse Jacobian to both residuals, measuring progress in thermal-voltage units even when differences of nearby fluxes have reached their local rounding floor.

`SlitOptions{intervals,max_iterations,tolerance}` defaults to 256 intervals, 80 Newton updates and $10^{-11}$ tolerance on $\max_j |\Delta y_j|/(1+|y_j|)$. Use a positive even count of at least two. A line search failure, exhausted iteration budget or unresolved exponential raises an exception. Solve again with twice the interval count. A small nonlinear residual alone gives no estimate of the spatial error.

For an exact planar equilibrium the excess osmotic pressure minus Maxwell stress is independent of position,

$$
\Pi=RT\sum_i c_i\left(\exp(-z_i y)-1+z_i y\right)
-\frac12\epsilon E^2.
$$

A positive value indicates repulsion. Both terms are important for unequal walls. The derivative at the midpoint can be nonzero even if the two reservoirs have identical composition.

| `Slit` field | Meaning |
|---|---|
| `potential`, `field`, `pressure` | Profiles at all grid nodes including the endpoints, in V, V/m and Pa |
| `plates[0]`, `plates[1]` | Reaction and diffuse potentials, local pH, site populations, total and electronic charge densities at the left and right walls |
| `disjoining_pressure`, `pressure_deviation` | Midpoint value and largest absolute deviation of the stress profile from that estimate, in Pa |
| `excess` | Per-species integrated excess relative to uniform bulk in mol/m², in `Electrolyte::ions()` order |
| `charge_residual`, `maximum_residual` | Sum of both wall charges and the integrated mobile charge, and largest independent nodal flux mismatch, in C/m² |
| `compact_residual`, `iterations` | Maximum compact voltage mismatch in V and accepted Newton update count |

When both walls have prescribed potential, `capacitance.value()[i][j]` gives $\partial q_{e,i}/\partial V_{0,j}$ in F/m² at fixed reservoir and width. Two linear solves differentiate the converged discrete equations. Flux derivatives give supported charge response, and the diagonal additionally contains each site's equilibrium capacitance. Reciprocity of off-diagonal elements follows from the symmetric electrostatic response. At a charge-controlled wall the requested two-voltage matrix is absent.

## Donnan approximation

`donnan` replaces the field by one uniform potential. Both walls retain the compact and site equations. A scalar balance fixes $y_D$,

$$
q_L(y_D)+q_R(y_D)+F H\sum_i z_i c_i e^{-z_i y_D}=0,
$$

where $H$ is width. A prescribed liquid potential with infinite compact capacitance is excluded because the uniform model cannot recover the two separate wall fluxes. For fixed charges and a 1:1 salt of bulk concentration $c$ per ion,

$$
\sinh y_D=\frac{q_L+q_R}{2 F H c},\qquad
\Pi_D=2RTc(\cosh y_D-1).
$$

This is the [strong-overlap approximation](https://www.uu.nl/sites/default/files/1843.pdf). It is useful for similarly charged walls with small potential variation. Oppositely charged plates can have zero net charge and a substantial electric field. The Donnan calculation then predicts zero pressure whereas the full calculation retains Maxwell attraction.

## Method choices and research directions

* In the small-voltage Debye–Hückel limit, hyperbolic functions solve the slit equations analytically. At nonlinear potentials the stress balance continues to hold. [Markovich, Andelman and Podgornik](https://arxiv.org/abs/1603.09451) discuss the Poisson–Boltzmann derivation and additional contributions to surface forces.
* Site regulation can change the separation dependence of the force, as [analysis of different controls](https://arxiv.org/abs/1510.05442) and [measurements of algebraic double-layer forces](https://doi.org/10.1021/acs.langmuir.9b03077) illustrate. The code reports only the mean-field electrostatic and ideal ionic contributions. Dispersion, hydration and steric interactions require separate physics.
* [Recent work on homogeneous nanopore charging](https://www.sciencedirect.com/science/article/abs/pii/S0013468626000721) uses Donnan-like partitioning in a transport model. Here each state is at equilibrium, so the matrix alone gives no charging time.
* [A 2026 theory preprint](https://arxiv.org/abs/2606.04791) considers pairing and dielectric confinement in narrow slits. [A 2026 molecular simulation study](https://pubs.aip.org/aip/jcp/article-abstract/165/16/164123/3407444/2D-pores-offer-an-optimal-balance-of-charge) investigates pore geometry. Ion pairs, finite ion size, spatially varying permittivity and atom-scale pore structure are outside this model. Check predicted molarities and compare with independent measurements before assigning physical significance at very small widths.

## Independent checks

[The tests](tests/check_confinement.cpp) include weak-potential repulsion and attraction, a closed Donnan solution, charge regulation in strong overlap, the isolated-wall limit, second-order grid convergence, wall reflection, global charge balance and a direct perturbation of all four capacitance entries. For uncharged bare voltage-controlled plates the exact linear response has diagonal $\epsilon\kappa\coth(\kappa H)$ and off-diagonal $-\epsilon\kappa/\sinh(\kappa H)$. Stiff compact layers are checked against the prescribed-potential limit.

An optional [generator](tests/fixtures/confinement.py) uses independent fourth-order [SciPy collocation](https://docs.scipy.org/doc/scipy/reference/generated/scipy.integrate.solve_bvp.html), integration of species excesses and voltage perturbations for the capacitance matrix. With NumPy and SciPy available run `python solutions/tests/fixtures/confinement.py` from the chemistry directory. It imports the synthetic wall specification in the adjacent `interface.py` and writes `confinement/reference.txt` under `SCIENCE_CACHE` or repository `data/cache`. Run `check_chemistry_confinement` with the same cache root. An absent file skips only this comparison. Invalid records fail.

The twelve mixed-valence cases include 2 and 8 nm gaps and six boundary pairs. At 2048 intervals the largest pressure discrepancy against SciPy 1.18.1 was 0.00743 Pa, with voltage errors below $6.6\times10^{-9}$ V and capacitance errors below $2.2\times10^{-6}$ F/m². Extrapolating the pressure as $(4\Pi_{2048}-\Pi_{1024})/3$ reduced that discrepancy below $5\times10^{-8}$ Pa. The extrapolation assumes the observed second-order regime.
