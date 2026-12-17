# Astrometry from a plate to a stellar orbit

The header-only C++20 target `astronomy::astrometry` accepts identified reference stars or calibrated one-dimensional scans. It fits the image or motion model and reports the uncertainty left by the measurements. The models below share ICRS axes. Use radians, metres and seconds. Keep times in TCB relative to a single reference epoch. A catalogue value of μₐ* already includes cos δ.

For unlabelled frames start with [pixel calibration and catalogue association](imaging.md). To combine measurements, see the [joint astrometry, velocity and transit fit](joint_orbit.md) and [independent photometric follow-up](followup.md).

## 1. An image with identified stars

[`plate.hpp`](include/astronomy/astrometry/plate.hpp) implements the gnomonic projection (TAN in [Calabretta & Greisen](https://arxiv.org/abs/astro-ph/0207413)). In the orthonormal triad of east, north and centre, divide the first two components of a unit direction by the third. The projection rejects the horizon and invisible hemisphere. The inverse normalizes implicitly using atan2.

For each projected coordinate, `fit_plate` fits an intercept and two slopes in pixel coordinates relative to the first match. Supply at least three non-collinear matches. This allows shear, unequal scales and reflected axes. Each match supplies one standard error in tangent coordinates, used independently for each axis. The two coefficient vectors therefore share one covariance. Use the same pixel convention throughout.

```cpp
#include <astronomy/astrometry/plate.hpp>
namespace aa = astronomy::astrometry;

aa::Direction locate(aa::Direction centre, std::span<const aa::Match> references, aa::Pixel object) {
  const auto plate = aa::fit_plate(centre, references);
  return plate.sky(object);  // plate.detector(direction) gives the inverse
}
```

High-order distortions, reference-star identification, centroid biases and atmospheric corrections remain with the caller. Inspect the residuals at held-out positions across the field.

## 2. Motion and a possible companion

[`scans.hpp`](include/astronomy/astrometry/scans.hpp) uses the local linear model for offsets along a scan at position angle ψ, measured east from north. For east and north unit vectors e and n and observer position b from the Solar System barycentre, the parallax factors are $p=-(e·b,n·b)/\mathrm{au}$. The along-scan measurement is

$$
w=(\sin\psi,\cos\psi)\cdot
\left[ x_0 + \mu t + \varpi p + (B X + G Y, A X + F Y)\right].
$$

The five-parameter fit omits the last pair. In a binary fit, for each supplied period, eccentricity and periastron epoch, physis solves Kepler's equation and $X=\cos E-e$, $Y=\sqrt{1-e^2}\sin E$. The four Thiele–Innes constants describe the photocentre. Their combinations $\|(A+G,B-F)\|$ and $\|(A-G,B+F)\|$ equal $a(1+\cos i)$ and $a(1-\cos i)$. This recovers scale and inclination without selecting an ascending node. See [Halbwachs et al.](https://arxiv.org/abs/2206.05726) and the [2026 Gaia binary processing preprint](https://arxiv.org/abs/2612.04623).

Both image and scan problems divide rows by known errors, normalize column norms and use calx's column-pivoted Householder QR. The covariance is in the original units, conditional on the stated measurement errors and any supplied orbit trial. A scaled rank cutoff of 10⁻¹² rejects unobservable directions. An annual orbital signal can exactly mimic parallax. `search_orbit` reports the number of rejected trials. Its improvement in χ² compares a grid optimum with a single star. Detection significance would require a search calibration, including the sampling window and trial selection.

```cpp
#include <astronomy/astrometry/space_motion.hpp>
namespace aa = astronomy::astrometry;

aa::Kinematics analyse(aa::Direction fiducial, std::span<const aa::Scan> scans,
                       double systemic_rv, double rv_sigma, double prior_length, double parallax_bias) {
  // For orbital hypotheses use search_orbit(scans, trials).best in place of fit.
  auto fit = aa::fit_scans(scans);
  return aa::space_motion(aa::unproject(fiducial, fit.position), fit,
                          systemic_rv, rv_sigma, prior_length, parallax_bias);
}
```

The model assumes a small field, independent Gaussian errors and a fixed reference triad. Supply observations corrected for aberration, light bending and instrumental effects. Perspective acceleration, changing scan calibration, attitude solutions and correlated stellar jitter are outside this fit. The example treats the local proper-motion axes as fixed to first order.

## 3. Distances and space motions

[`space_motion.hpp`](include/astronomy/astrometry/space_motion.hpp) accepts signed parallaxes and subtracts the caller's zero point. Measurement uncertainty makes reciprocal parallax unreliable for faint stars. For corrected parallax ϖ, error σ and a chosen population scale L, use the [exponentially decreasing space-density prior](https://arxiv.org/abs/1507.02105). With $u=\log(r/L)$, $x=e^u$, $q=\varpi/\sigma$ and $b=\mathrm{au}/(L\sigma)$, the log posterior per unit u, up to an additive constant, is

$$
3u-x-\tfrac12(q-b/x)^2.
$$

Its stationary points solve $x^3-3x^2+qbx-b^2=0$. The implementation partitions at all stationary points, locates the regions within at least 60 log units of the maximum (retaining extra support for the second moment when the main peak is nearby) and integrates the normalization and centred moments by adaptive Gauss–Kronrod quadrature. The search bounds are ±60 in u. It rejects an unresolved peak or a significant density at either edge. The tail cut is a numerical approximation. The prior must reflect the selected population. In particular, [Gaia catalogue distances](https://arxiv.org/abs/2012.05220) use more information.

For a fixed direction, use the fitted marginal covariance of proper motion and parallax, following [Luri et al.](https://arxiv.org/abs/1804.09376). With a locally flat prior on the true proper motion, conditional Gaussian regression gives $k=C_{\mu\varpi}/C_{\varpi\varpi}$ and $\beta=\hat\mu-k\varpi$. At distance r the transverse velocity has mean $r\beta+\mathrm{au}\,k$ and covariance $r^2(C_{\mu\mu}-k C_{\varpi\mu})$. Therefore the unconditional covariance uses the mean of that conditional covariance plus $\mathrm{Var}(r)\beta\beta^T$. The position and velocity also share a covariance. The independently measured radial velocity is positive away from the observer. Direction uncertainty and a kinematic population prior are omitted.

## 4. Evidence and integration

- [Image and scan checks](tests/check_astrometry.cpp) cover a reflected image over RA zero, a withheld star, analytic errors and leverage, a retrograde eccentric binary, degeneracies and malformed inputs.
- [Distance checks](tests/check_space_motion.cpp) use independent integration in linear distance, a parallax from Gaia DR3, the prior and high-precision limits, and a covariance with an exactly known conditional velocity.
- [A stellar orbit](../../navigation/frames/tests/check_stellar_orbit.cpp) carries synthetic scans into the navigation bridge, compares the Galactocentric state with Astropy and checks its radial action in an illustrative isochrone potential. Nonlinear observables at the posterior mean generally differ from their posterior means.
