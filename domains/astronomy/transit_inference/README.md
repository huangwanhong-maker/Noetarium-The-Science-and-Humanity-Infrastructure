# Follow-up inference for planetary transits

After a [period search and candidate checks](../theory/transits.md), how well does an orbit fitted at one cadence predict a later light curve? This module averages **both** the eclipse and the correlated stellar signal over each exposure. It fits local trends alongside the transit, allows for orbital eccentricity and can integrate out two stellar limb-darkening coefficients.

The [TrES-2b example](kepler.md) fits four one-minute Kepler transits and evaluates the inferred orbit on fourteen later events observed every 29 minutes. Fitting one exposure model and evaluating the other at midpoints would make a compatible orbit look very poor. The example also shows how uncertainty in timing and assumptions about contaminating light affect the result.

Link `astronomy::transit_inference` (C++20) and include `<astronomy/transit_inference/transit_inference.hpp>`. The namespace is `astronomy::transit_inference`.

| Header | Purpose |
|---|---|
| [passage.hpp](include/astronomy/transit_inference/passage.hpp) | `Planet`, `Passage`, contacts, projected separation, exposure-averaged flux and dilution |
| [noise.hpp](include/astronomy/transit_inference/noise.hpp) | `Sample`, `Noise` and `Whitening` for irregular observations with varying durations and uncertainties |
| [likelihood.hpp](include/astronomy/transit_inference/likelihood.hpp) | Gaussian likelihood, local trend projection, posterior correlated flux and noise comparisons |
| [fit.hpp](include/astronomy/transit_inference/fit.hpp) | `fit` for bounded local estimation, `profile` for reoptimization at fixed values, `Fit::timing_variance` |
| [limb.hpp](include/astronomy/transit_inference/limb.hpp) | `LimbSurface` for constrained optimization and conditional integration over physical limb profiles |
| [prediction.hpp](include/astronomy/transit_inference/prediction.hpp) | `predictive` for uncertainty propagation to independent observations |

## A worked fit

This deliberately noiseless example includes an unknown offset and slope in each window. Assigned measurement and stellar uncertainties determine the local uncertainty of the fitted parameters.

```cpp
#include <astronomy/transit_inference/transit_inference.hpp>
#include <array>
#include <cmath>
#include <iostream>
#include <vector>

int main() {
  namespace ti = astronomy::transit_inference;
  ti::Planet p{3., 1., .12, .64, 8.2, .17, .4};
  ti::Passage source(p);
  std::vector<ti::Sample> data;
  for (int n = -1; n <= 1; ++n) {
    for (int j = -20; j <= 20; ++j) {
      const double t = 1. + 3.*n + .006*j;
      const double y = source.flux(t,.005) + .001*n + .0005*j/20;
      data.push_back({t,.005,y,.0003,std::size_t(n+1)});
    }
  }

  ti::Noise noise{.0001, {{.0002,.03}}};
  ti::Likelihood observation(data, noise);
  p.period = 2.9995;
  p.epoch = 1.001;
  p.ratio = .13;
  const std::array box{
    ti::Bound{&ti::Planet::period,2.98,3.02},
    ti::Bound{&ti::Planet::epoch,.99,1.01},
    ti::Bound{&ti::Planet::ratio,.07,.17}
  };
  auto result = ti::fit(observation, p, box);
  if (!result.covariance) return 1;
  const auto& q = result.planet;
  const double sigma = std::sqrt((*result.covariance)(2,2));
  std::cout << q.period << ' ' << q.epoch << ' ' << q.ratio << ' '
            << sigma << ' ' << 86400*std::sqrt(result.timing_variance(8)) << '\n';

  ti::Vector grid{q.ratio-sigma, q.ratio, q.ratio+sigma};
  for (const auto& point : ti::profile(observation,q,box,&ti::Planet::ratio,grid)) {
    if (!point.converged || point.near_boundary) return 2;
    std::cout << point.value << ' ' << point.chi2-result.evaluation.chi2 << '\n';
  }
  const ti::LimbSurface surface(observation,q);
  const auto avg = surface.average(20);
  std::cout << avg.mean.u1 << ' ' << avg.mean.u2 << '\n';
}
```

The first line recovers a period of 3 days, conjunction at day 1, and a planet-to-star radius ratio of 0.12. Its last two numbers are the formal radius-ratio SD and the conjunction-time SD in seconds eight cycles later. The profile changes by about one unit of $\chi^2$ a local SD to either side. The final line integrates limb uncertainty **at the fitted geometry**. To propagate it back into geometry inference, recompute the integrated likelihood for each proposed geometry.

## Data contract and interpretation

* `Sample{time,width,flux,error,segment}` represents a centered box average in **days**, normalized out-of-transit flux and its positive one-sigma error in the same flux units. Zero width denotes an instantaneous sample. Choose one consistent barycentric time scale and subtract a nearby epoch before fitting. Keep all samples in a segment contiguous and chronological. Their exposure intervals may touch. Overlap within a segment is rejected.
* Each segment has an independent stationary stellar process and independent baseline coefficients. Keep real gaps within a segment when covariance across the gap matters. Separating simultaneous instruments into segments assumes away any shared stellar signal. Model overlapping correlated datasets jointly elsewhere.
* `Noise{jitter, {{sd,days}, ...}}` specifies extra independent noise **per recorded sample** and zero or more exponential kernels. Each kernel's SD is for an instantaneous measurement. With no terms and zero jitter the reported uncertainties supply the entire covariance.
* `Trends{degree, columns}` uses a constant and linear slope by default. Degree −1 omits the polynomial, 0 fits one level, and 2 adds curvature. Additional vectors can carry, for example, a measured pointing correction. They are aligned with all input rows but receive distinct coefficients per segment. Scale them sensibly. The polynomial variable is time centered at the segment midrange and divided by its half-span. All terms are additive in relative flux. Supply the correct exposure average of an ancillary variable when needed.
* `Likelihood::assess` accepts any proposed mean. The result separates `transit`, fitted `trend`, whitened `innovations` and `correlated`. The last is the conditional mean of the integrated stellar process at the observed times, $r-D C^{-1}r$, for residuals after fitting the mean and baseline, with $D$ the independent noise covariance. Removing this estimate and refitting under white noise would use the same information twice.

### Geometry, time and light

In `Planet{period,epoch,ratio,impact,axis,eccentricity,omega,q1,q2,dilution}`, the angle $\omega$ is the **planet's** argument of periastron in radians. The epoch is defined by true longitude $f+\omega=\pi/2$. At that phase the projected separation is `impact`, $b=(a/R_\star)(1-e^2)\cos i/(1+e\sin\omega)$. Distances use stellar radii. The detached orbit must satisfy $(a/R_\star)(1-e)>1+k$ and $0\le b<1+k$ for radius ratio $0<k<1$. The latter excludes grazing geometries where only the displacement of the minimum from conjunction permits a transit.

`Passage::contacts()` gives **signed offsets from the epoch in days**, with inner contacts absent for a grazing event. `closest` is the minimum separation. At nonzero eccentricity the minimum time, the contact midpoint and the epoch can all differ. The code solves the projected ellipse for the minimum and the contacts, advances mean anomaly, and solves Kepler's equation. It suppresses the far side of the orbit. See [Winn's geometry review](https://arxiv.org/abs/1001.2010).

The quadratic law is $I(\mu)=1-u_1(1-\mu)-u_2(1-\mu)^2$ with [Kipping coordinates](https://arxiv.org/abs/1308.0009) $u_1=2\sqrt{q_1}q_2$, $u_2=\sqrt{q_1}(1-2q_2)$ on the unit square. Defaults are illustrative. `dilution` is the fraction of total out-of-transit flux from other sources, in $[0,1)$. An already corrected light curve may need zero residual dilution.

The calculation reuses the [radial light-loss integral](../transits/include/astronomy/transits/light.hpp). It splits an exposure at first, second, closest, third and fourth contact as applicable, and integrates over each illuminated part of the transit with Gauss–Legendre nodes. Even a short transit entirely inside a long exposure contributes. Increase the order from its default of 8 to check numerical convergence. The maximum width is one orbital period. The model omits spots, light-travel effects, secondary eclipses, changing ephemerides, stellar deformation and overlapping planets.

### Exposure-averaged covariance

For an independent unit-variance Ornstein–Uhlenbeck component, let $x$ be the duration divided by the decay time, $z$ the preceding gap in the same units, $g=(1-e^{-x})/x$, and $f=2(1-g)/x$. At zero duration $f=g=1$. The average has variance $f$ and covariance $g$ with either endpoint. Given the previous end state, the new end state has coefficient $A=e^{-(x+z)}$ and the recorded average has coefficient $h=s g e^{-z}$ for kernel amplitude $s$. Their remaining variances and cross-covariance are

$$
Q=1-A^2,\qquad R=s^2(f-g^2e^{-2z}),\qquad U=s g(1-e^{-x-2z}).
$$

The same random path affects both the average and the end state. Treating them as conditionally independent loses $U$. For multiple kernels, $A,Q$ are diagonal and the independent measurement variance and squared jitter are added to the sum of the $R$ terms. With previous posterior covariance $P$, the innovation variance is $S=h^\top P h+R$ and the end-state gain is $(APh+U)/S$. The log determinant of the complete covariance $C$ is the sum of $\log S$.

`Whitening::apply` implements the resulting transform $W$ and `adjoint` its transpose. Thus $W^\top W=C^{-1}$. For $N$ observations and $J$ components, preparation costs $O(NJ^2)$, each transform takes $O(NJ)$, and stored steps require $O(NJ)$ space, with a linear pass even when $J=0$. The short-duration branch computes $f-g^2$ by series expansion.

### Inference and prediction checks

For baseline matrix $X$, the pivoted QR of $WX$ removes the linear coefficients at every trial. The residual coordinates have dimension $N-p$ for $p$ fitted baseline coefficients. `log_likelihood` profiles these coefficients. `restricted` integrates them out with flat weight and includes $\log|X^\top C^{-1}X|$. Use restricted likelihoods only for a common design, normalization, and row selection. `compare_noise` scores a user-supplied list of kernels on quiet samples or relative to a fixed mean. Avoid choosing the covariance from the same unmodeled dips one hopes to explain.

`fit` uses [Calx Levenberg–Marquardt](../../../foundations/calx/numerics/solvers/include/calx/solvers/systems.hpp) on these projected residuals. Each free field is transformed through a logistic function into its supplied bounds. The starting point must be strictly interior and every corner must be physically valid. The solver uses centered numerical derivatives. Start near a known ephemeris, check alternative initial conditions and increase integration order before interpreting a profile. Global period aliases remain possible.

* `covariance` uses the inverse local Gauss–Newton information in natural units and bound order. It is absent on failed convergence, numerical rank loss or a solution within $10^{-5}$ of either edge in fractional box coordinates. It conditions on all fixed fields and noise choices. It assumes calibrated errors and does not rescale them by reduced $\chi^2$.
* `profile` fixes one parameter at each grid point and reoptimizes the rest. Inspect boundary flags and compare the profile with the local approximation. Flat or asymmetric profiles are common near grazing events. These intervals are sensitive to the radius, dilution, impact and limb degeneracy. Circular orbits carry no information about $\omega$.
* `timing_variance(n)` propagates $T_0+nP$ with the cross term $2n\operatorname{Cov}(T_0,P)$. A fixed field contributes zero variance.
* `predictive(test, result)` requires independent follow-up windows with the same planet and passband assumptions. For projected test residuals $r$, derivative $J$, and fitted parameter covariance $LL^\top$, it uses $S=I+JLL^\top J^\top$. A QR of the matrix formed by stacking $JL$ above $I$ gives $r^\top S^{-1}r$ and $\log|S|$. Include both in a predictive score. `shift` gives the local linear correction suggested by the test data. Once applied, those data have entered the estimate. Strong curvature, timing aliases or long extrapolations call for integrating over actual parameter draws.

## Limb uncertainty at fixed geometry

The physical $(u_1,u_2)$ triangle has vertices $(0,0)$, $(0,1)$ and $(2,-1)$. Denote its barycentric coordinates by $v=(1-s,s(1-q_2),s q_2)$ for $s=\sqrt{q_1}$. The vertex intensities have total disc fluxes proportional to $T=(1,5/6,1/2)$. Normalization changes the barycentric weights to

$$
\lambda_j=\frac{v_j T_j}{\sum_i v_iT_i}.
$$

The normalized flux, exposure averaging, whitening and baseline projection are all affine in $\lambda$. `LimbSurface` therefore computes three light curves once. `chi2(q1,q2)` evaluates a quadratic form, and `optimum()` checks the unconstrained least-squares solution and the three closed edges. The rank indicates how many independent directions the projected observations can distinguish.

`average(order)` integrates the likelihood against independent uniform $q_1,q_2$. In normalized coordinates the density is $2/[(\prod_i T_i)(\sum_i\lambda_i/T_i)^3]$. Nested Gauss–Legendre quadrature splits the projected and conditional slices at the mode, edge transitions and several levels of loss. It reports the integrated restricted log likelihood, the log ratio to the maximum, and conditional means and covariance of $u_1,u_2$. Compare successive orders for convergence. The result depends on the chosen prior and conditions on the orbit, dilution and noise.

A related [December 2026 preprint by Hippke et al.](https://arxiv.org/abs/2612.22018) uses a Bernstein basis for analytic marginalization and importance sampling. The implementation here uses normalized vertex weights, explicit integration of the prior, and the same projected Gaussian likelihood as the local fit. It does not implement their posterior sampler.

## Research context and validation

* [Mandel & Agol (2002)](https://doi.org/10.1086/345520) give analytic occultation curves. [Agol, Luger & Foreman-Mackey (2020)](https://doi.org/10.3847/1538-3881/ab4fee) extend analytic curves and derivatives to polynomial laws. [Kipping (2010)](https://arxiv.org/abs/1004.3741) details the distortion due to finite exposures.
* [Gibson et al. (2012)](https://www.robots.ox.ac.uk/~sjrob/Pubs/Gibson_NICMOS_GP.pdf) discuss Gaussian-process instrument systematics. [Foreman-Mackey et al. (2017)](https://arxiv.org/abs/1703.09710) develop scalable structured covariance models including oscillatory terms. [Exposure-averaged processes for overlapping data (2026)](https://doi.org/10.3847/1538-3881/ae5d38) address broader sampling patterns. This filter specializes in nonoverlapping averages of exponential kernels.
* [Recent JWST measurements of stellar limb darkening](https://doi.org/10.3847/1538-3881/aea21e) illustrate the need to validate the intensity law for the observed star and passband. A quadratic profile can carry systematic errors even with precise formal coefficients.

The [offline suite](tests/check_inference.cpp) covers high-precision eccentric contact times, 108 orbit configurations, independent dense covariance solves, integrated stellar intensity, profile curvature, predictive uncertainty and 96 correlated timing simulations. The [Kepler guide](kepler.md) includes standalone build commands and an optional comparison with independent Python implementations.
