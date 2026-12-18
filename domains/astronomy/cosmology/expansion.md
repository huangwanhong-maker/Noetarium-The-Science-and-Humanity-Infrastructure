# Does the distance curve agree with the expansion rate?

Anisotropic baryon acoustic oscillations (BAO) give a transverse distance $M=D_M/r_d$ and a radial distance $B=D_H/r_d=c/(H r_d)$. A spatially flat expanding universe predicts $M'=B$ where primes differentiate with respect to redshift. This can be checked without choosing the sound horizon $r_d$ in Mpc. Curved homogeneous models obey a different relation.

[expansion.hpp](include/astronomy/cosmology/expansion.hpp) reconstructs both distances and their derivatives. It uses the same BAO input as the [parametric distance fits](distance_likelihood.md). Here the two functions can depart independently from their prior means.

## Use a cached BAO table

```cpp
#include <astronomy/cosmology/expansion.hpp>
#include <array>
#include <cmath>
#include <iostream>

int main() {
  namespace cosmo = astronomy::cosmology;
  namespace ex = cosmo::expansion;
  const auto sample = cosmo::Oscillations::read("data/cache/desi-dr2-bao/mean.txt",
                                               "data/cache/desi-dr2-bao/covariance.txt");
  for (auto kernel : {ex::Kernel::gaussian, ex::Kernel::matern52}) {
    const ex::Reconstruction model(sample, {2., 2., .65, kernel});
    const auto posterior = model.local(1.);
    const auto tests = ex::consistency(posterior);
    std::cout << tests.flat.mean << " +/- " << std::sqrt(tests.flat.variance) << '\n';
    const auto curve = model.flat_residuals(std::array{.6, 1., 1.4});
    std::cout << curve.covariance(0, 2) << '\n';
  }
}
```

Use `astronomy::cosmology` and C++20. From the repository root, `python data/acquisition/fetch.py desi-dr2-bao` prepares the optional [DESI DR2 inputs](../../../data/registry/desi-dr2-bao.json). `Reconstruction(sample)` retains the twelve linear measurements and their covariance submatrix, including transverse–radial correlations. It marginalizes over the isotropic distance by dropping its row and column. The isotropic distance $D_V/r_d=(zM^2B)^{1/3}$ would require a nonlinear observation model. For a custom table, pass a sequence of `Oscillations::Point` with `Kind::across` or `Kind::along` and a positive definite measurement covariance in the same order.

## Prior and joint derivatives

The mean is flat matter plus a cosmological constant with $\Omega_m=0.3$ and $c/(H_0 r_d)=30$ by default. One may change the fiducial model parameters, residual amplitudes, shared redshift length and kernel via `Prior`. The Gaussian and Matérn 5/2 covariance functions in terms of $x=|z-z'|/\ell$ are

$$
k_G=\sigma^2 e^{-x^2/2},\qquad
k_M=\sigma^2(1+\sqrt5 x+5x^2/3)e^{-\sqrt5 x}.
$$

We condition the transverse residual on $M(0)=0$ exactly. The radial distance at zero is inferred. The code differentiates both kernel arguments analytically through combined order four. With total training covariance $LL^T=K+N$ and cross covariance $K_{*d}$, the update is computed using $W=L^{-1}K_{d*}$. The change in mean is $W^TL^{-1}(y-\bar y)$ and the posterior covariance is $K_{**}-W^TW$. The two independent prior processes become correlated through measurement errors. See [Seikel, Clarkson and Smith](https://arxiv.org/abs/1204.2832) and [kernel sensitivity](https://arxiv.org/abs/1311.6678).

- `predict` accepts any sequence of `Query{z, field, derivative}`. It returns latent means and the full covariance in the requested order. The maximum derivative orders for transverse and radial data are two and one.
- `local(z)` returns $M,M',M'',B,B',B(0)$ in that order. `flat_residuals` retains the covariance of $M'-B$ between different redshifts. Neighbouring points on a reconstructed curve share measurements.
- For a single physical draw, `kinematics(z, values)` gives $q=-1-(1+z)B'/B$, $\dot z/H_0=1+z-B(0)/B$, and $\Omega_k=[(M'/B)^2-1][B(0)/M]^2$. At the posterior mean these are plug-in values. Inverse moments of Gaussian distances need not exist. Extrapolation to $z=0$ and small transverse distances make the curvature estimate sensitive to the prior. See [redshift drift](https://arxiv.org/abs/0801.0068).

## Two null tests

The [Clarkson–Bassett–Lu relation](https://arxiv.org/abs/0712.3457) for homogeneous, isotropic geometry becomes a polynomial after multiplying by $B^3$.

$$
F=M'-B,\qquad C=B^3+B(MM''-M'^2)-B'MM'.
$$

$F$ vanishes for flat geometry and $C$ vanishes also for constant nonzero spatial curvature. `consistency` computes the exact mean and variance of both under the conditional Gaussian model. For the cubic it sums all Gaussian pairings through degree six, omitting disconnected products in the covariance. The cubic has a generally non-Gaussian distribution. The raw residuals scale with the distance unit to powers one and three. Their zeros and standardized values are invariant under a consistent rescaling of observations, errors and priors.

With the [DESI DR2 measurements](https://arxiv.org/abs/2503.14738), at $z=1$, both residual amplitudes set to 2 and $\ell=0.65$, the example gives the following conditional means and standard deviations.

| Kernel | $M'-B$ | $C$ |
|---|---:|---:|
| Squared exponential | −0.360 ± 0.632 | 1,192 ± 1,169 |
| Matérn 5/2 | −0.211 ± 1.646 | −658 ± 6,864 |

The second derivative drives a large change in the cubic uncertainty. This is an illustration with fixed priors and sparse distance measurements. A cosmological constraint would require calibrated coverage, sensitivity to the mean function, hyperparameter uncertainty, survey systematics and a joint redshift test. Compare recent [BAO null tests](https://arxiv.org/abs/2503.15943), [distance consistency with supernovae](https://arxiv.org/abs/2509.19899) and [standard-siren reconstructions](https://arxiv.org/abs/2605.27357).

## Verification

`check_astronomy_cosmology_expansion` checks the Milne geometry, a perturbed distance derivative, analytic Gaussian moments, derivative finite differences, changes of units, observer boundary conditions and multivariate Gauss–Hermite integration. If the cache is available it also compares both kernels with [a NumPy and SciPy reference](tests/expansion_reference.py) that adds the zero-distance anchor as a noiseless observation, uses a joint block Cholesky factorization and integrates the polynomial over five independent normal coordinates.
