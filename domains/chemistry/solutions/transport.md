# Charged transport and displacement current

[transport.hpp](include/chemistry/solutions/transport.hpp) solves the one-dimensional Poisson–Nernst–Planck equations (PNP) for an isothermal ideal solution. The same channel supports transient voltage steps, DC boundary-value problems and current reversal. It carries fixed background charge, neutral tracers and any number of diffusing ionic species. Each species has a constant diffusion coefficient. The electric field follows the evolving charge distribution.

## Blocking and reservoir conditions

Link the C++20 target `chemistry::solutions`. Voltages are in V, concentrations in mol/m³, diffusivities in m²/s, lengths in m and times in s. All extensive quantities are per unit cross-sectional area.

```cpp
#include <chemistry/solutions/transport.hpp>
#include <iostream>

int main() {
  using namespace chemistry::solutions::transport;
  Channel cell(10e-9,{{1,1.3e-9},{-1,2e-9}},Profiles(2,Vector(65,10.)));
  const auto pulse = cell.step(1e-9,{0},{.04});
  std::cout << pulse.current << ' ' << pulse.current_defect << '\n';
  const Vector left{10.,10.}, right{5.,5.};
  std::cout << goldman_voltage(cell.species(),left,right) << ' '
            << cell.reversal(left,right,-.04,.04) << '\n';
  const auto dc = cell.steady({0,left},{.04,right});
  std::cout << dc.current << ' ' << dc.dissipation << '\n';
}
```

The first step applies a 40 mV voltage difference across a 10 nm blocking cell. The left-port current is about $-3.14\times10^6$ A/m² during that interval. The large value includes the initial dielectric polarization over 1 ns. The second calculation compares reversal across two reservoirs. The constant-field estimate gives −3.639 mV and the coupled 64-interval solution gives −3.698 mV. Finally, imposing the same 40 mV across the reservoirs gives about $-4.03\times10^5$ A/m² at steady state.

| Interface | Interpretation |
|---|---|
| `Channel(length,species,initial,Vleft,Vright,fixed_charge,medium)` | `Species{signed_valence,diffusivity}`, initial concentrations `initial[species][node]` and optional fixed-charge density in C/m³ at every node. Both initial voltages default to zero. The initial Poisson problem is solved before the state becomes available. |
| `Channel::from_bulk(bulk,diffusion,length,intervals)` | Uniform initialization from an [electrolyte](interface.md), converting molalities with its supplied solvent density. Include one diffusivity per bulk entry and omit absent species when preparing the reservoir. |
| `Port{voltage}`, `Port{voltage,concentrations}` | Empty concentrations block **all** mobile species. A nonempty vector clamps the endpoint concentrations to reservoir values. Both prescribe the electric potential. |
| `step(dt,left,right,options)` | One fully implicit step using the specified end-of-step conditions. `state()` changes only after convergence and diagnostics. |
| `steady(left,right,options)` | Stationary solve that replaces the profile and leaves the clock unchanged. At least one reservoir must fix the inventories. For two blocking electrodes, propagate until the desired relaxation criterion is met. |
| `reversal(left,right,low,high,options)` | Nonmutating bisection for zero DC current over a bracket in $V_R-V_L$, with reservoir concentration vectors as the first two arguments. |

There are $N+1$ nodes for $N$ intervals. The end control volumes have half width. Concentrations must be strictly positive for the logarithmic solver. A channel cannot model perfectly absorbing concentration boundaries. Neutral tracers use charge zero. Surface reactions, compact layers, fluid motion, concentration-dependent transport, local activity corrections and ion exclusion are outside this model. The imported [bulk solution](titration.md) sets initial concentrations only. In particular, protonation states diffuse and migrate as separate conserved species here. It does not re-equilibrate chemical reactions during a step.

## Flux laws and numerical solution

With $V_T=RT/F$ and fixed volumetric charge $\rho_f$, the continuum laws are

$$
J_i=-D_i(\partial_x c_i+z_i c_i\partial_x V/V_T),\qquad
\partial_t c_i=-\partial_x J_i,\qquad
-\epsilon\partial_{xx}V=\rho_f+F\sum_i z_i c_i.
$$

[Goldman's constant-field solution](https://doi.org/10.1085/jgp.27.1.37) gives the exact stationary flux through a linear voltage ramp. Applied over one grid interval it gives the [Scharfetter–Gummel discretization](https://doi.org/10.1109/T-ED.1969.16566). Put $u=z_i(V_R-V_L)/V_T$ on that interval. Then

$$
J_i=\frac{D_i}{\Delta x}\{B(u)c_L-B(-u)c_R\},\qquad
B(u)=\frac{u}{e^u-1},\qquad B(0)=1 .
$$

`constant_field_flux` evaluates this expression for a single segment. Series expansions resolve small voltage differences. Exponential factors are evaluated on the decaying branch for large fields. At extreme drift the concentration and the drift factor each absorb half the exponent, preserving inflow when the bare exponential would underflow. The flux vanishes for the Boltzmann ratio $c_R/c_L=e^{-u}$. `goldman_voltage` gives the closed-form zero-current drop for monovalent ions subject to one constant field. The self-consistent calculation permits curvature of the potential, including charge from an immobile background.

The solver uses finite volumes and backward Euler. For each node, the Newton unknowns are reduced potential relative to the left end and $\ln(c_i^{n+1}/c_i^n)$. Analytical derivatives of the fitted flux, local material storage and Poisson equation are assembled into one banded system. [Calx band LU](../../../foundations/calx/numerics/linalg/include/calx/linalg/band.hpp) with partial pivoting solves it. Each trial must decrease the residual measured through the same inverse Jacobian. One last correction improves displacement-current accuracy. `Options` defaults to $10^{-11}$ absolute correction tolerance in these dimensionless variables and 60 updates. Range errors and nonconvergence raise exceptions. No timestep or mesh adaptation is hidden.

At fixed species count the work is linear in grid size per Newton update. A small residual is a property of the chosen discretization. Refine the grid and timestep independently, resolve interfacial screening lengths and compare stored charge as well as current. [Diffuse-charge dynamics](https://doi.org/10.1103/PhysRevE.70.021506) involves separate dielectric, double-layer charging and bulk diffusion timescales. A change in a prescribed voltage creates a capacitive current sensitive to the imposed rise time.

## Current, inventory and energy checks

All fluxes and currents have positive sign from left to right, including the right port. For $N$ intervals, face index 0 is the left port, indices $1,\ldots,N$ are the internal faces and $N+1$ is the right port. A reservoir jump changes material stored in the adjacent half volume. The reported external flux includes that change.

- `state().displacement` stores $D=\epsilon E$ on these faces. The left and right charges are $D_0$ and $-D_{N+1}$ after accounting for half-volume space charge. `charge_residual` adds both charges to the integrated mobile and fixed charge.
- `Report::flux` has units mol/(m² s). `material_residual` is the inventory rate minus left influx plus right outflux, in the same units. `ionic_current` sums $F z_iJ_i$. `displacement_current` is $\Delta D/\Delta t$ in time-dependent problems. The sum `total_current` should be spatially constant. `current` is its left-port value and `current_defect` the maximum absolute deviation across the channel.
- `state().free_energy` is the ideal mixing free energy plus electric field energy minus $V_Lq_L+V_Rq_R$. Use the reference concentration $c^\circ=1$ mol/m³ for logarithms. `reservoir_power` sums inward fluxes weighted by the electrochemical potential $\mu_i=RT\ln(c_i/c^\circ)+z_iFV$. `dissipation` sums $J_i(\mu_{i,L}-\mu_{i,R})$ over species and internal faces. Both are W/m² and agree at steady state.

For a time step, the optional `energy` report checks an exact discrete identity in J/m². Write $G$ for the potential-controlled free energy and $P$ for the reservoir power,

$$
\Delta G+\Delta t\,\mathcal D+L_{\rm num}
=\Delta t\,P-\sum_{\text{ports}} q^n\Delta V.
$$

The numerical loss $L_{\rm num}$ is a sum of nonnegative terms from backward Euler. At each node it includes $RT[c^n\ln(c^n/c^{n+1})+c^{n+1}-c^n]$ integrated with the control-volume weights for each species. For small relative changes the mixing term uses a series starting at quadratic order to avoid cancellation. The electric part is $\sum_{\rm intervals}\Delta x(\Delta D)^2/(2\epsilon)$. `residual` subtracts the left side from the right. With blocking ends and constant potential the free energy should decrease. The discrete work uses old electrode charge and new reservoir electrochemical potentials. It is a check of the time discretization, especially for prescribed jumps. Resolve the physical waveform before interpreting dissipated heat.

## Current research and scope

[Generalized Nernst–Planck models](https://www.sciencedirect.com/science/article/pii/S0010465515002490) can include solvent constraints, chemical interactions and hydrodynamics. The activity convention, flux discretization and free-energy balance must change together. Recent work includes [a positivity-preserving discontinuous Galerkin scheme](https://doi.org/10.1016/j.jcp.2025.114508) and a [2026 Onsager-principle discretization](https://www.sciencedirect.com/science/article/abs/pii/S0021999126002275). These address conservation and dissipation by different numerical constructions. Here positivity follows from the logarithmic variables on successful solves. Time accuracy is first order. Stiff forcing can still exhaust Newton iterations.

For a reversible static wall model see [surface protonation](interface.md) and [equilibrium slit pressures](confinement.md). For reaction kinetics with an external resistance see [voltammetry](../electrochemistry/voltammetry.md). That kinetic model and this field-resolved channel use different boundary conditions.

## Independent checks

[check_transport.cpp](tests/check_transport.cpp) verifies the exact discrete diffusion eigenmode, Nernst and strong-drift limits, dielectric response, Nernst–Einstein conductivity, Goldman cancellation, charge and material conservation during reservoir jumps, electrode work, gauge shifts, reversal and rollback. With one reservoir and one blocking wall a zero-current multivalent solution also recovers the equilibrium [Poisson–Boltzmann profile](confinement.md) and both half-cell boundary conventions.

The optional [SciPy generator](tests/fixtures/transport.py) writes `transport/reference.txt` under `SCIENCE_CACHE` or repository `data/cache`. With NumPy and SciPy installed, run `python solutions/tests/fixtures/transport.py` from the chemistry directory. Run `check_chemistry_transport` with the same cache. Missing references skip only the optional comparisons. Invalid records fail.

1. Independent [fourth-order collocation](https://docs.scipy.org/doc/scipy/reference/generated/scipy.integrate.solve_bvp.html) treats each steady molar flux as an unknown constant. A sinusoidal fixed-charge profile and three mobile species test three voltages and a separately bracketed current zero. Compared with SciPy 1.18.1 on a 512-interval C++ grid, maximum differences were below 0.041 A/m² in current, $5.1\times10^{-9}$ V in potential and $8.4\times10^{-10}$ V in reversal voltage.
2. A [DOP853 time integration](https://docs.scipy.org/doc/scipy/reference/generated/scipy.integrate.solve_ivp.html) uses concentrations directly, a discrete Green function for electrostatics and the constant-field resistance form of the flux. It keeps the same 24 intervals to isolate time error during 8 ns of blocking-cell charging. The endpoint charge error decreased by a factor of 1.998 from 200 to 400 steps. First-order extrapolation gave a maximum potential difference below $3.6\times10^{-9}$ V at the sampled nodes.
