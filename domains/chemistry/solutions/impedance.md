# Impedance from linearized ion transport

[impedance.hpp](include/chemistry/solutions/impedance.hpp) computes the small-signal frequency response around a stationary [Poisson–Nernst–Planck channel](transport.md). It returns complex potential and concentration perturbations, molar flux, ionic and displacement current, both electrode charges and terminal impedance. It handles unequal diffusivities, asymmetric mixtures, fixed background charge and a conducting steady state with concentration or potential gradients.

## A blocking cell

```cpp
#include <chemistry/solutions/impedance.hpp>
#include <iostream>

int main() {
  using namespace chemistry::solutions::transport;
  const chemistry::solutions::surface::Electrolyte bath(7,{{.01,+1},{.01,-1}});
  const auto cell = Channel::from_bulk(bath,{1e-9,1e-9},12e-9,256);
  for (double hz : {1.,1e7,1e10}) {
    const auto r = impedance(cell,hz);
    const auto z = terminal_impedance(r,2e-8,.2,.4);
    std::cout << hz << ' ' << r.impedance << ' ' << z << '\n';
  }
}
```

At 10 MHz the channel impedance is approximately $(4.35\times10^{-8}-1.50\times10^{-7}i)$ Ω m². The last column adds a resistance of $2\times10^{-8}$ Ω m² and compact capacitances of 0.2 and 0.4 F/m² in series. Area-specific impedance divided by active area gives impedance in ohms.

Use `impedance(channel,hz,left,right,tolerance)`. Both contacts default to `Contact::blocking`. A reservoir clamps all endpoint concentrations to their DC values under perturbation. It admits current. A blocking contact enforces zero flux of every ion. The electronic potential is prescribed at each end in both cases.

* Supply a stationary channel at the desired DC voltage. For a conducting state use `Channel::steady` with the matching ports. For two blocking ends, start from equilibrium or propagate a fixed-voltage transient to relaxation.
* The default stationarity tolerance is $10^{-9}$. The calculation checks the DC flux differences, normalized by neighboring concentrations and the magnitude of the fitted flux scaled by $\Delta x/D_i$. It also checks for residual flux at blocking ends. A charging state can fail even when its voltage looks stationary. This local diagnostic alone cannot establish that a slow mode has decayed.
* Sweep positive frequencies in Hz. Each call leaves the state unchanged. Resolve both the static screening length and the oscillatory diffusion lengths $\sqrt{D_i/\omega}$ on the grid. Check convergence with twice as many intervals. Tighten the underlying stationary solve as needed.

## Conventions and linearization

The harmonic convention is $\exp(+i\omega t)$ with $\omega=2\pi f$. Normalize the drive to $V_L-V_R=1$ by assigning perturbations $+1/2$ and $-1/2$ at the contacts. Every field is the derivative per volt of this drive. This normalization is a linear response calculation. A physical one-volt excursion can be far outside its range of validity. The sign is chosen so an ordinary resistor has positive real impedance with current positive from left to right. `Channel::reversal` uses the opposite voltage difference $V_R-V_L$.

At the DC state, write $u=V/V_T$ and mark perturbations with hats. In the continuum,

$$
\widehat J_i=-D_i[\partial_x\widehat c_i+
z_i(\widehat c_i\partial_x u+c_i\partial_x\widehat u)],\qquad
i\omega\widehat c_i=-\partial_x\widehat J_i,\qquad
-\epsilon V_T\partial_{xx}\widehat u=F\sum_i z_i\widehat c_i .
$$

The discrete calculation uses the exact derivatives of [the fitted face flux](transport.md) at the supplied DC state. Coupling the perturbed fluxes and Poisson equation produces a complex band system solved as interleaved real and imaginary variables with [Calx band LU](../../../foundations/calx/numerics/linalg/include/calx/linalg/band.hpp).

Two blocking contacts conserve each species. To avoid a nearly singular global inventory equation as frequency approaches zero, the solver represents accumulated concentration $b_{i,k}=\sum_{j<k}w_j\widehat c_{i,j}$ with endpoint quadrature weights $w_0=w_N=1/2$ and unit interior weights. Both outer values vanish. Interior fluxes then obey $\widehat J_{i,k}=-i\omega\Delta x\, b_{i,k}$. When only one contact blocks, the solver instead uses nodal concentration perturbations and reconstructs flux from continuity starting at the blocked end. Two reservoirs use the differentiated face law directly.

### Reading the response

- `potential` and `concentrations` follow the node order in [transport](transport.md), with concentration response in mol m⁻³ V⁻¹. `flux` uses the same face indexing as the underlying channel, including the two ports.
- `ionic` sums $F\sum_i z_i\widehat J_i$. `displacement` represents $i\omega\epsilon\widehat E$ including half-volume charge corrections at each end. Their sum `total` is spatially uniform to numerical resolution. `current_defect` gives the maximum absolute deviation from the left-port response in S/m².
- `admittance` is the left total current response, `impedance` its reciprocal and `apparent_capacitance` the admittance divided by $i\omega$. For flowing reservoirs this last quantity includes conduction. `charge` gives left and right electrode charge responses in F/m².
- `terminal_impedance(response,R,CL,CR)` adds $R+(1/C_L+1/C_R)/(i\omega)$ only for two blocking contacts. Infinite capacitance disables that compact contribution. This helper changes terminal impedance only. The microscopic response arrays still refer to the liquid voltage drop. The DC profile must correspond to the actual liquid-side bias.

## Analytical limits and current methods

[Debye–Falkenhagen dynamics](https://doi.org/10.1103/PhysRevE.70.021506) gives a useful reference for an unbiased, spatially uniform electrolyte between blocking plates. For equal diffusion coefficients the net charge mode decouples from neutral composition changes. With plate separation $L$, inverse Debye length $\kappa$ and $k=\sqrt{\kappa^2+i\omega/D}$, `blocking_impedance(bulk,L,D,hz)` returns

$$
Z=\frac{2[\kappa^2\tanh(kL/2)+(i\omega/D)kL/2]}{i\omega\epsilon k^3}.
$$

The low-frequency capacitance is $\epsilon\kappa\coth(\kappa L/2)/2$. At high frequency the geometric capacitance $\epsilon/L$ remains. With both contacts connected to equal reservoirs at zero bias, the uniform admittance is $(\sigma+i\omega\epsilon)/L$ with Nernst–Einstein conductivity $\sigma$.

[Fertig's 2026 multicomponent analysis](https://doi.org/10.1103/ywds-cdzm) explains how unequal diffusivities couple the charge and neutral modes. The tests include a ternary mixture and an equal-diffusivity control. [Recent treatments of fractional and delayed response](https://www.sciencedirect.com/science/article/pii/S0167273826001736) investigate additional dispersion. The present model assumes ordinary diffusion with instantaneous constitutive laws, a constant dielectric permittivity and no reactions. Very high frequencies in the tests probe the mathematical limit. A real solvent can have a dispersive permittivity. See the [redox impedance guide](../electrochemistry/voltammetry.md) for a different model with charge transfer and diffusion at an electrode.

## Checks

[The C++ tests](tests/check_impedance.cpp) compare with the analytical blocking solution over fifteen frequency decades, check salt inventory and total current, compare the low-frequency conductance with DC voltage perturbations and verify the single-blocked-end limit. A separate sinusoidal experiment extracts the first harmonic of nonlinear time stepping at 10 MHz with a 20 μV drive. After temporal extrapolation it differs from the linear solve by about $9.3\times10^{-5}$ relative.

The optional [SciPy generator](tests/fixtures/impedance.py) solves the continuum DC equations and then the real and imaginary parts of the linearized boundary-value equations with [fourth-order collocation](https://docs.scipy.org/doc/scipy/reference/generated/scipy.integrate.solve_bvp.html). It imports constants from the neighboring `transport.py`. Run `python solutions/tests/fixtures/impedance.py` from the chemistry directory, then `check_chemistry_impedance` with the same cache. `SCIENCE_CACHE` overrides repository `data/cache`. Missing `impedance/reference.txt` skips only this comparison. Malformed records fail.

Nine comparisons cover three frequencies, a biased charged channel between two reservoirs, an unbiased blocking cell and a cell with one blocking contact. On a 512-interval grid the maximum relative discrepancy in complex admittance was $1.08\times10^{-5}$ against SciPy 1.18.1. Extrapolating the 256- and 512-interval results at second order reduced it below $9\times10^{-10}$. The same comparisons check electrode charge and each midpoint concentration response.
