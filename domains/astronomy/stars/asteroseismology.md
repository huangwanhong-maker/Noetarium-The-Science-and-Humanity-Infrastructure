# Dipole mixed modes in evolved stars

[asteroseismology.hpp](include/astronomy/stars/asteroseismology.hpp) predicts
frequencies of a coupled acoustic and buoyancy cavity, fits a list of dipole
centroids with missing radial orders, and infers two rotation rates from
identified splittings. Link `astronomy::stars`. All frequencies and their
uncertainties are **cyclic Hz**, including rotation $\Omega/(2\pi)$. Periods
are seconds and inclination is in radians.

The starting point is the asymptotic mixed-mode description of red giants
used in [Kepler analyses by Mosser et al. (2012)](https://arxiv.org/abs/1203.0689)
and [the 2018 treatment of mixed-mode patterns](https://www.aanda.org/articles/aa/pdf/2018/10/aa32777-18.pdf#page=2).
The acoustic frequencies constrain the envelope. Gravity-dominated modes
constrain the deep interior. Coupling means consecutive observed periods
can be much closer than the underlying gravity spacing, especially around
an acoustic resonance.

## From a spectrum to two rotation rates

This synthetic example discards most of the generated modes, withholds
their order labels, and assumes that the retained triplets have been identified.
The supplied uncertainties set the weights. The example injects no noise.

```cpp
#include <astronomy/stars/asteroseismology.hpp>
#include <iostream>
#include <vector>

int main() {
    namespace ast = astronomy::stars::asteroseismology;
    const ast::DipolePattern star{{98e-6, 9.8e-6, .012}, 79.32, .165, .976};
    const auto modes = ast::mixed_modes(star, 79e-6, 124e-6);
    std::vector<ast::Centroid> peaks;
    std::vector<ast::Splitting> splittings;
    for (std::size_t i = 0; i < modes.size(); i += 3) {
        if ((i + 1) % 7 == 0) continue;
        const auto lines = ast::triplet(modes[i], {.12e-6, .02e-6}, .8);
        peaks.push_back({lines[1].frequency_hz, 3e-9});
        const auto delta = (lines[2].frequency_hz - lines[0].frequency_hz) / 2;
        splittings.push_back({0., delta, 2e-9});
    }
    const auto search = ast::infer_pattern(star.acoustic, peaks, {55., 125.});
    const auto& best = search.solutions.front();
    for (std::size_t i = 0; i < peaks.size(); ++i)
        splittings[i].zeta = best.matched[i].zeta;
    const auto fit = ast::fit_rotation(splittings);
    std::cout << best.model.period_spacing_s << " s, q = " << best.model.coupling
              << ", core = " << fit.rotation.core_hz * 1e9 << " nHz, envelope = "
              << fit.rotation.envelope_hz * 1e9 << " nHz\n";
}
```

The result is `79.32 s, q = 0.165, core = 120 nHz, envelope = 20 nHz`.
For a stellar model, [pulsations.hpp](pulsations.md) supplies
`seismic_scales(pulsation_profile(star))`. Pass those scales to
`ast::from_scales(scales, reference_hz, q, gravity_phase, curvature, inner_m, outer_m)`
to estimate the large separation from the acoustic travel time and the
dipole period spacing from the buoyancy integral. Select a physical gravity
cavity in metres. The default includes all positive buoyancy contributions,
which can connect physically separate cavities. An empty integral raises an
exception. The acoustic anchor, phase, coupling and curvature still require
independent constraints.

## Counting every mode in a frequency interval

The pressure comb uses a relative acoustic order $x$. At integer $x$ the
uncoupled dipole frequency is
$\nu=\nu_{\rm ref}+\Delta\nu(x+\alpha x^2/2)$. The anchor is a **dipole**
acoustic resonance. Supplying a radial peak here would shift the pressure
phase. With $u=(\nu-\nu_{\rm ref})/\Delta\nu$, use the increasing branch
$x=2u/(1+\sqrt{1+2\alpha u})$ and the local slope
$\Delta\nu_{\rm loc}=\Delta\nu\sqrt{1+2\alpha u}$.

Write $P=1/\nu$, $\Pi=\Delta\Pi_1$, $\theta_p=\pi x$ and
$\theta_g=\pi(P/\Pi-\epsilon_g)$. The convention places uncoupled gravity
resonances at $P=(n+1/2+\epsilon_g)\Pi$. Check for the half-cycle offset
when importing other phase conventions. The mixed-mode equation is

$$
\sin\theta_p\cos\theta_g-q\cos\theta_p\sin\theta_g=0.
$$

This determinant remains defined where both tangents diverge. For
$0<q\le1$, let $n$ be the nearest integer to $x$ and $r=x-n$. Unwrap the
pressure phase in cycles and define a continuous order

$$
\Phi=n+\frac{\operatorname{atan2}(\sin\pi r,q\cos\pi r)}{\pi},
\qquad F=\Phi-P/\Pi+\epsilon_g.
$$

Each integer $k=F$ identifies one solution because, for
$D=\sin^2\theta_p+q^2\cos^2\theta_p$,

$$
\frac{dF}{d\nu}=\frac{q}{D\Delta\nu_{\rm loc}}+\frac{1}{\nu^2\Pi}>0.
$$

`mixed_modes` enumerates these integers in the closed window and uses
Calx's bracketed Brent solver for each one. The labels increase with
frequency and depend on both phase origins. Integer changes to the gravity
phase relabel the same roots. Exact zero coupling requires two separate
combs. The solver rejects a turning point, excessive mode counts (default
100,000), order scales reaching $10^{10}$, and roots unresolved to
$10^{-7}$ cycles. A roundoff allowance retains computed boundary roots.

## Trapping and stretched periods

`phase` evaluates the same model between roots. The gravity-cavity
inertia fraction at a root, local spacing and stretched period follow
from the derivative,

$$
\zeta=\left(1+\frac{\nu^2\Pi q}{D\Delta\nu_{\rm loc}}\right)^{-1},
\qquad \frac{d\nu}{dk}=\zeta\nu^2\Pi,
\qquad \tau=P-\Pi\Phi.
$$

The local spacing is a derivative. Adjacent roots can have appreciably
different inertia. The extension between roots has $d\tau/dP=1/\zeta$,
and at roots $\tau=(\epsilon_g-k)\Pi$. The stretched periods therefore
decrease by exactly $\Pi$ as $k$ increases. Their zero is arbitrary.
This is a model identity. It cannot by itself validate a fit to data.
[Stretched periods in red giants](https://arxiv.org/abs/1509.06193)
motivate the transformation. [Ong & Gehan (2023)](https://arxiv.org/abs/2302.12402)
explain analytic stretching and the risks of inferring coupling from
undersampled spacings.

## Inferring the gravity comb

`infer_pattern` requires a fixed acoustic comb, at least four distinct dipole
centroids in increasing frequency, and positive independent standard errors.
Use central components or symmetric multiplet means. Missing modes are
allowed. A contaminant, duplicated mode or unrelated azimuthal component
can force the wrong sequence of order gaps.

1. A grid uniform in $1/\Pi$ and logarithmic in $q$ covers the supplied
   bounds. With `period_samples = 0` the grid uses at least eleven points
   and limits phase drift across the observed period span to 0.1 cycles
   per step. The default uses 20 coupling samples between 0.04 and 0.8.
   The product of grid size and observation count is capped at 20 million.
2. At each point the circular mean of $\Phi-P/\Pi$ gives a trial phase
   correction. Round corrected orders to integers, reject repeated or
   descending labels, and refine the intercept by weighted least squares.
   The initial score converts order residuals to approximate frequency
   residuals using $d\nu/dk$. Keep the best seed for each distinct gap
   sequence, up to `alias_limit` (default 12).
3. For each retained assignment, solve for all predicted roots and minimize
   $\chi^2=\sum_i[(\nu_{i,\rm pred}-\nu_{i,\rm obs})/\sigma_i]^2$.
   The exact implicit Jacobian uses
   $\partial_a\nu=-(\partial_a F)/(dF/d\nu)$, where the derivatives of $F$
   in parameter order $(\Pi,q,\epsilon_g)$ are
   $(P/\Pi^2,-\sin\theta_p\cos\theta_p/(\pi D),1)$.
   The Gauss–Newton update considers free and active bounds on both
   $\Pi$ and $q$, solves by scaled pivoted QR and backtracks on the actual
   frequency residuals. Normalize the fitted phase modulo one.

Inspect `solutions` in increasing chi-square order, the competing
`matched` labels, `residual_sigma`, `at_boundary` and the numbers
`attempted` and `failed`. No converged assignment raises an exception.
A coarse grid or restrictive bounds can miss the correct alias. Repeat
with finer sampling and wider bounds before interpreting a preferred
period. The search offers a finite set of local solutions without a
detection model, outlier model or posterior probability over assignments.

## Slow rotation

The leading dipole splitting in the two-cavity approximation of
[Goupil et al. (2013)](https://www.aanda.org/articles/aa/pdf/2013/01/aa20266-12.pdf#page=6)
is $\delta\nu=\zeta\nu_{\rm core}/2+(1-\zeta)\nu_{\rm env}$.
These are kernel-weighted rotation rates. The factor of one half
is the high-order dipole gravity-mode Ledoux correction.
`triplet` orders the components by $m=-1,0,+1$, with frequencies
$\nu+m\delta\nu$. Under equal intrinsic component powers the relative
visibility factors are $\sin^2 i/2,\cos^2 i,\sin^2 i/2$
([Gizon & Solanki, 2003](https://www2.mps.mpg.de/homes/gizon/PAPERS/apj_589_1009.pdf)).
They do not predict a mode's total amplitude or linewidth.

`fit_rotation` fits independent splittings $(\nu_{+1}-\nu_{-1})/2$.
For independent side peaks, use $\sqrt{\sigma_{+1}^2+\sigma_{-1}^2}/2$.
The sign assumes an assignment of $m$. Power alone generally leaves a
sign ambiguity. The fit needs distinct $\zeta$ values and rejects rank
loss. Even a full-rank sample of mostly gravity-dominated modes may give
a poorly constrained envelope rate. The rotation covariance has core
then envelope coordinates, in Hz squared.

Both fits use $(J^\mathsf{T}J)^{-1}$ with whitened derivatives and known
errors, without rescaling by reduced chi-square. The pattern covariance
uses seconds, dimensionless coupling and cycles. It is local to the chosen
orders and fixed acoustic comb, and loses its usual Gaussian interpretation
at active bounds. The rotation covariance conditions on fixed trapping
fractions. Propagate pattern, assignment and measurement correlations
separately when interpreting a real star.

## Validation

[The C++ checks](tests/check_asteroseismology.cpp) independently bracket the
raw determinant in microhertz and bisect each sign change. The example has
62 roots. The checks compare every frequency and an independent cosine-ratio
inertia formula, finite-difference the continuous order, and exercise
coincident tangent poles. With unit coupling and zero curvature, the order
equation reduces to a quadratic. At coincident pure resonances, the
weak-coupling gap approaches $2\nu_0\sqrt{q\Delta\nu\Pi}/\pi$. Weighted
centered moments independently verify both rotation rates and all entries
of their covariance.

Run `python3 tests/asteroseismology_reference.py` with NumPy and SciPy
for a [separate numerical reference](tests/asteroseismology_reference.py).
It brackets determinant roots, retains 18 centroids, adds deterministic
sinusoidal offsets scaled by their errors and fits with SciPy's trust
region solver and three-point differences. The reference knows the local
brackets. The C++ search is given only the centroids, uncertainties,
acoustic comb and bounds. Both recover the same local solution.

| Parameter | Injected | Fitted | Conditional standard error |
|---|---:|---:|---:|
| Gravity spacing (s) | 79.32 | 79.3175300 | 0.009086 |
| Coupling | 0.165 | 0.16520651 | 0.003735 |
| Gravity phase (cycles) | 0.976 | 0.97935113 | 0.014080 |

The frequency chi-square is 8.780645 for 15 degrees of freedom. The
deterministic offsets test the optimizer and covariance calculation.
They provide no statistical coverage test or observational calibration.

## Applicability and current work

This is a two-cavity, high-order approximation with constant coupling
and a smooth pressure comb. A measured spectrum first needs peak
selection, uncertainty estimation and mode identification. A recent
[TESS analysis of 687 red giants](https://doi.org/10.3847/1538-4365/adde57)
illustrates the observational setting. [Structural models of coupling](https://arxiv.org/abs/2210.06904)
motivate relaxing constant $q$. Buoyancy glitches can also displace a
periodic gravity comb.

Use the rotation formula for aligned slow rotation with splittings small
compared with the mode frequency and nearby mode separations. The code
checks positive component frequencies. It cannot establish the physical
validity of perturbation theory. Relevant extensions include
[near-degeneracy in quadrupole modes](https://arxiv.org/abs/2511.05314),
[misaligned core and envelope rotation](https://doi.org/10.3847/1538-4357/ada4a3)
and [magnetic biases in gravity phase](https://arxiv.org/abs/2602.14570).
These effects require richer mode models. The present approximation
does not solve the nonradial stellar boundary-value problem.
