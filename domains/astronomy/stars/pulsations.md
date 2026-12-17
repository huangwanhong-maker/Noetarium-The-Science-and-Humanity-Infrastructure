# Radial pulsations and asymptotic spacings

[`pulsations.hpp`](include/astronomy/stars/pulsations.hpp) in `astronomy::stars` computes low-order radial adiabatic eigenvalues and estimates high-order acoustic and gravity-mode spacings. These calculations assume a spherically symmetric, hydrostatic Newtonian star without rotation or magnetic fields.

```cpp
#include <astronomy/stars/pulsations.hpp>

void examine(const astronomy::stars::Star& star) {
  using namespace astronomy::stars;
  auto profile = pulsation_profile(star);
  auto modes = radial_modes(profile, 3);
  auto fundamental_hz = modes.front().frequency_hz();
  auto rate_per_second = modes.front().growth_rate();
  auto scales = seismic_scales(profile);
  auto large_separation_hz = scales.large_separation_hz();
  auto dipole_seconds = scales.gravity_period_spacing(1);
}
```

The adapter uses the mass, radius, density, pressure and first adiabatic exponent Γ₁ from each [evolution grid point](include/astronomy/stars/evolution.hpp). The grid begins at finite mass. A constant-density extrapolation with hydrostatic pressure supplies a central point. A caller can also provide a sequence of `PulsationPoint{radius, mass, density, pressure, gamma1}` values in SI units from centre to surface. The centre has zero radius and enclosed mass. The last point may have zero pressure. The caller is responsible for hydrostatic consistency.

## Radial stability

For fractional radial displacement y = δr/r, the equation in [Christensen-Dalsgaard, §4.2.2](https://phys.au.dk/~jcd/oscilnotes/Lecture_Notes_on_Stellar_Oscillations.pdf#page=73) takes the form

\[
-\frac{d}{dr}\left(\Gamma_1 P r^4 \frac{dy}{dr}\right)
-r^3 \frac{d[(3\Gamma_1-4)P]}{dr} y = \omega^2 \rho r^4 y .
\]

Continuous linear finite elements interpolate y, ρ, Γ₁P and (3Γ₁−4)P. The first element holds y constant for central regularity. At the external boundary the Lagrangian pressure perturbation vanishes, giving a surface stiffness 3Γ₁P R³. At a finite-pressure photosphere this is an approximation. [GYRE's boundary conditions](https://gyre.readthedocs.io/en/v7.2/ref-guide/osc-equations/bound-conditions.html) describe atmospheric refinements.

Scaling the problem by GM/R³ gives a symmetric tridiagonal stiffness and mass pair. Counting the negative pivots in K − λM by elimination and bisecting in λ isolates the requested eigenvalues in ascending order. Storage is linear in the number of grid points. The result retains the sign of ω². A mode with negative ω² reports an exponential growth rate √(−ω²) and an empty cyclic frequency. A positive eigenvalue gives frequency ω/(2π) in Hz. Treat values close to zero on the scale of mesh and roundoff errors as unresolved. Compare several mesh resolutions before drawing stability conclusions or interpreting high overtones. Radial stability alone does not ensure convective stability.

## High-order spacings

Following the [asymptotic diagnostics of Constantino et al.](https://academic.oup.com/mnras/article/452/1/123/1748962), the acoustic radius is the sound travel time to the surface, with c² = Γ₁P/ρ. Integrating the reciprocal speed with c² linear inside a layer gives 2Δr/(c₁+c₂), finite even for a zero-speed surface. The large frequency separation is the reciprocal of twice the summed travel time.

The signed buoyancy frequency squared and the gravity-mode period spacing for degree ℓ ≥ 1 are

\[
N^2 = \frac{Gm}{r^2}\left(\frac{1}{\Gamma_1}\frac{d\ln P}{dr}-\frac{d\ln\rho}{dr}\right),
\qquad
\Delta\Pi_\ell \simeq \frac{2\pi^2}{\sqrt{\ell(\ell+1)}\int_{\mathrm{cavity}} N\,dr/r}.
\]

Logarithmic differences estimate the gradients. A difference between the two logarithmic terms within roundoff is set to zero. A final layer ending at zero pressure has an unresolved logarithmic derivative and contributes only to acoustic travel time. The default integral includes every resolved layer with positive N². With multiple separated cavities, specify a single radial interval in metres using `gravity_period_spacing(degree, inner, outer)`. An empty result denotes no resolved stable layer in the interval. Steep composition gradients, thin surface layers and narrow cavities need mesh refinement.

## Independent checks and remaining work

[`check_pulsations.cpp`](tests/check_pulsations.cpp) compares the lowest four radial modes of a homogeneous sphere with the polynomial solutions ωₖ²R³/(GM) = Γ₁[k(2k+5)+3] − 4. It checks quadratic convergence, instability across Γ₁ = 4/3, mean-density scaling and the analytic sound travel time. A finite-pressure solution with y = 1 − 3(r/R)²/5 checks the boundary term separately. A Lane–Emden n = 1 polytrope gives neutral buoyancy when Γ₁ = 2 and a known radiative integral for Γ₁ = 2.5. The latter uses independent 40-digit quadrature of the analytic density profile. With the cached GS98 opacity table, the test also advances a young stellar model and checks its radial spectrum and sound travel time.

These checks cover analytic models and integration with the evolving star. No measured stellar frequencies have been fitted. Nonradial eigenfunctions, mode coupling, excitation, damping and surface corrections remain open. [GYRE](https://gyre.readthedocs.io/en/stable/) provides a reference for full normal-mode calculations. [Recent simulations of a star with two convective zones](https://arxiv.org/abs/2604.22651) illustrate the additional dynamics required for gravity-mode excitation.
