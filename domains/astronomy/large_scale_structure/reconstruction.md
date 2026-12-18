# Reconstructing baryon acoustic oscillations in a periodic box

Large coherent motions broaden the baryon acoustic peak in galaxy clustering.
[PeriodicReconstruction](include/astronomy/large_scale_structure/reconstruction.hpp)
estimates those motions from a weighted galaxy catalogue, shifts both galaxies
and a uniform reference sample, and measures the auto and cross spectra of
the resulting fields. It assumes a complete periodic cube at one epoch and a
single distant-observer line of sight. Use C++20 and
`astronomy::large_scale_structure`.

## A short wave carried by a long one

This example evolves two radial Fourier modes with the Zel'dovich map.
The long mode moves power out of the original short mode into adjacent
frequencies. The measurement band includes those sidebands. Comparing with
the known input shows how much phase information the reconstruction restores.

```cpp
#include <astronomy/large_scale_structure/reconstruction.hpp>
#include <array>
#include <cmath>
#include <iostream>
#include <vector>

int main() {
  namespace ls = astronomy::large_scale_structure;
  using Box = ls::PeriodicReconstruction;
  Box box({64, 512.}, {1., .75, 14.});
  const auto cube = box.cube();
  const auto reference = box.uniform_reference(cube.n);
  auto matter = reference;
  Box::Field linear(cube.cells());
  std::vector<Box::Point> velocity(cube.cells());
  const double k = cube.fundamental(), a = .8, H = 80.;
  for (std::size_t i = 0; i < matter.size(); ++i) {
    const double t = k * matter[i].position[2];
    const double displacement = -(.12*std::sin(t) + .07*std::sin(7*t)/7)/k;
    matter[i].position[2] += displacement;
    velocity[i][2] = a * H * box.settings().growth * displacement;
    const double u = k * (i % cube.n) * cube.cell();
    linear[i] = .12*std::cos(u) + .07*std::cos(7*u);
  }
  const auto observed = box.in_redshift_space(matter, velocity, a, H);
  const auto raw = box.contrast(observed);
  const auto rec = box.reconstruct(observed, reference);
  const std::array edges{4.5*k, 9.5*k};
  for (const auto* field : {&raw, &rec.contrast}) {
    const auto band = box.power(*field, linear, edges, ls::MeshWindow::cic).at(0);
    std::cout << band.correlation().value() << " " << band.propagator().value() << '\n';
  }
}
```

The first line gives a correlation of 0.4581 and a propagator of 0.8916.
After reconstruction the corresponding values are 0.9997 and 1.7974.
The correlation measures agreement up to an overall amplitude. The
propagator retains that amplitude, including redshift distortions. Here
the large-scale linear prediction along the line of sight is 1.75. A
single pair of modes illustrates advection. The acoustic example below
uses a three-dimensional ensemble of modes.

## Coordinates, weights and the displacement solve

Use **comoving Mpc** for lengths and displacements, Mpc⁻¹ for wave numbers
and Mpc³ for power. A published radius in h⁻¹ Mpc must be divided by h.
The constructor accepts the same `physis::analysis::PeriodicCube{n,L}` as the
[cosmology simulation](../cosmology/include/astronomy/cosmology/simulation.hpp).
Supply even $n\ge4$ points on each side. Node $(i,j,k)$ is at $(i,j,k)L/n$
and the last index varies fastest.

The settings are Eulerian linear bias $b>0$, logarithmic growth rate
$f=d\ln D/d\ln a\ge0$, Gaussian radius $R\ge0$ and a fixed line of sight
$\hat n$, normalized at construction. The defaults are 1, 0, 15 Mpc and
the positive z axis. The smoothing radius and bias are inputs to calibrate
for the tracer population.

* `in_redshift_space` takes real-space [tracers](include/astronomy/large_scale_structure/pairs.hpp),
  physical peculiar velocities in km/s, scale factor $a$ and $H$ in
  km/s/Mpc. It adds $\hat n (\hat n\cdot v)/(aH)$ and wraps into $[0,L)$.
  Skip this step for observed redshift-space coordinates. Particle-mesh
  momenta $p=a^2\dot x/H_0$ require conversion to $v=H_0 p/a$ first.
* `contrast` deposits nonnegative weights by cloud in cell (CIC). With $N=n^3$
  grid points and stencil weights $C_i(x)$, the contrast at node $i$ is
  $N\sum_j w_j C_i(x_j)/\sum_j w_j-1$. The weight sum must be positive.
  Positions can cross the periodic boundary. Translations of $2^{40}$ box
  lengths or more are rejected.
* `uniform_reference(m)` gives $m^3$ equal weights at subcube centres.
  Choosing $m=n$ makes the unshifted CIC field uniform. Try multiples of
  $n$ to check convergence. Independent uniform random points are another
  option, with sampling noise. The known selection of a periodic box means
  the reference catalogue enters only when applying the estimated shifts.

With forward transform $\delta_k=\sum_x\delta(x)e^{-ik\cdot x}$,
`displacement` computes the **positive** real-space displacement estimate

$$
S(k)=\frac{i k}{k^2}\frac{\delta_s(k)\,W(k)}{b+f\mu^2},
\qquad W(k)=e^{-k^2 R^2/2},
\qquad \mu=\hat k\cdot\hat n.
$$

This solves the linearized, irrotational plane-parallel continuity equation
using the observed field as an estimate of the initial one. The implementation
uses [particle-mesh inverse Laplacian gradients](../../../foundations/physis/gravitation/include/physis/gravitation/particle_mesh.hpp)
and reverses their sign. It discards the constant mode and all modes with
any component on a Nyquist face. The signs assigned to these components
would otherwise make $\mu^2$ ambiguous for a tilted line of sight. The
solve leaves the CIC smoothing in place. The same stencil interpolates
each component back to the original particle positions.

## Two conventions and the uniform subtraction

Write $S_s=S+f\hat n(\hat n\cdot S)$. In either convention galaxies move
by $-S_s$. The move is evaluated separately at each object's position.

| Convention | Move of reference points | Linear response to real-space matter, in the continuum |
| --- | --- | --- |
| `ReconstructionConvention::RecSym` (default) | $-S_s$ | $b+f\mu^2$ |
| `ReconstructionConvention::RecIso` | $-S$ | $b+f\mu^2[1-W(k)]$ |

`reconstruct` returns the two catalogues `displaced` and `shifted` and
their separately normalized contrast difference $\delta_d-\delta_s^{\rm shift}$.
The subtraction restores the large-scale signal that moving just the
galaxies would suppress. For an existing estimate, call
`apply(S, galaxies, reference, convention)` to reuse it. For grid input
`displacement(field)` expects an observed density contrast. The grid,
units, axis and growth rate used in the solve and the moves must agree.
The functions `displacement`, `reconstruct` and `power` accept an optional
final pointer to a Calx thread pool for the transforms. Storage grows
as $O(n^3+N_{\rm gal}+N_{\rm ref})$ and the transforms cost $O(n^3\log n)$.

## What the power estimator measures

`power(A,B,edges,first,second)` returns the populated half-open shells with
$0<k<\pi n/L$. Each `CrossBand` contains the bounds, mean wave number,
full signed mode count and multipoles of $P_{AA}$, $P_{BB}$ and $P_{AB}$
in `signal`, `reference` and `cross`. The three entries are ordered
$\ell=0,2,4$. Here $B$ is a comparison field, often the known initial
density, distinct from the uniform reference catalogue used in the move.

$$
P^{AB}_\ell=\frac{(2\ell+1)L^3}{N^2 N_{\rm modes}}
\sum_{k\in{\rm shell}} \mathcal L_\ell(\mu)\,
\mathrm{Re}(A_k B_k^*).
$$

The optional window flags default to `MeshWindow::none`. Select
`MeshWindow::cic` separately for each deposited field to divide its complex
amplitudes by $\prod_i\mathrm{sinc}^2(k_i L/(2n))$, with
$\mathrm{sinc}(x)=\sin(x)/x$. This corrects the leading deposition window
only. Modes above Nyquist still alias into the box. Start below half the
Nyquist wave number and repeat with a finer mesh. [Sefusatti et al.](https://arxiv.org/abs/1512.07295)
study interlaced meshes that suppress aliases. This implementation uses one mesh.

The directional distribution of a small shell can be very anisotropic.
`band.project(theory)` applies the discrete Legendre mixing matrix to three
model multipoles approximately constant in the shell. It omits higher
multipoles. The ratios `correlation()` and `propagator()` return
$P^{AB}_0/\sqrt{P^{AA}_0 P^{BB}_0}$ and $P^{AB}_0/P^{BB}_0$. A zero
denominator gives `std::nullopt`. No bias factor or shot noise has been
removed. A pre/post pair shares particles, and displacements estimated from
the galaxies also correlate the shifted reference with those galaxies.
A naive independent Poisson correction can bias the diagnostics.

## Validation and boundaries

The [tests](tests/check_reconstruction.cpp) include an oblique analytic wave,
a discrete Kaiser projection, the sign of a phase offset, weighted wrapping,
and agreement with an [independent NumPy calculation](tests/reconstruction_reference.py).
The script uses dense periodic tent functions and full Fourier arrays. It
prints both catalogue predictions and all three power spectra for a tilted
line of sight, 173 weighted tracers and a $10^3$ mesh. The checked shell
contains 90 signed modes. The script is optional.

For an end-to-end linear response check, place a weak fundamental radial
cosine in the weights of a cell-centre lattice. With $t=\pi/n$ the measured
RecIso coefficient per unit matter amplitude is
$(b+f)\cos t - f W(k)\cos^2 t\,\sin(t)/t$. Painting and reading each
contribute one cosine to the shift term. The sine comes from differencing
the displacements at neighbouring centres. The test verifies both this
finite-grid result and second-order convergence to the continuum limit.

The paired acoustic mock uses a $64^3$ lattice in a 512 Mpc box and fixed
Fourier amplitudes with the same random phases, seed 467, for two spectra.
The smooth power is $2\times10^5 e^{-(k/0.13)^4}[1+(k/0.026)^2]^{-1.45}$
in Mpc³ for $k<0.15$ Mpc⁻¹, zero above. The other multiplies this by
$1+0.1\sin(146\,k)$. Each realization evolves independently by Zel'dovich
advection, then undergoes RecSym with $b=1$, $f=0$ and $R=14$ Mpc. Seven
shells have edges $(2.5+j)2\pi/L$ for $j=0,\ldots,7$.

| Diagnostic across those shells | Before | After |
| --- | ---: | ---: |
| RMS error of oscillatory / smooth power ratio relative to the initial ratio, in absolute ratio units | 0.02916 | 0.00254 |
| Mean correlation with initial oscillatory field | 0.7864 | 0.9822 |
| Mean propagator | 0.8421 | 0.9838 |

These are deterministic checks of one synthetic pair. They give no survey
distance error or guarantee of improvement on another tracer population.
The calculation neglects masks, wide-angle effects, evolution along a light
cone, velocity dispersion corrections and observational redshift errors.
It does not fit the acoustic scale. A nonuniform observed survey requires a
selection-aware density estimate and boundary treatment before interpreting
any reconstructed spectrum.

## Methods in context

[Eisenstein et al.](https://arxiv.org/abs/astro-ph/0604362) introduced the
acoustic reconstruction strategy. [Padmanabhan, White and Cohn](https://arxiv.org/abs/0812.2905)
analyzed displaced and shifted fields in Lagrangian perturbation theory.
[Chen et al., sections 2 and 6](https://arxiv.org/abs/2411.19738) give the
plane-parallel formula, compare multigrid and iterative survey solvers, and
evaluate both propagators and correlations. [Paillas et al.](https://arxiv.org/abs/2404.03005)
investigate reconstruction settings with blinded DESI data and mocks.

[Zhang et al. (2025)](https://arxiv.org/abs/2503.20574) model joint pre/post
auto and cross spectra for inference. That use requires a calibrated model
and their joint covariance. Recent preprints extend the problem to
[photometric redshift uncertainty](https://arxiv.org/abs/2612.01072)
and [Lyman-alpha forest sampling](https://arxiv.org/abs/2610.37664).
Both introduce tracer and sampling effects outside the homogeneous box
modeled here.
