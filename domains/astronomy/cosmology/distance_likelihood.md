# What can distances tell us without absolute calibration?

[The C++20 distance likelihood](include/astronomy/cosmology/distance_likelihood.hpp)
fits low-redshift expansion using a common baryon acoustic oscillation (BAO)
ruler, type Ia supernovae (SN), or the two together. It uses the full covariance
of each probe. The combined fit assumes independent probes. It cannot determine
the Hubble constant by itself.

## Context and method

[DESI DR2 II](https://arxiv.org/abs/2503.14738) presented seven BAO redshifts
and compared evolving dark energy with a cosmological constant, including
combinations with the microwave background and different supernova samples.
[The DESI data page](https://data.desi.lbl.gov/doc/papers/) distinguishes the
released BAO products from the underlying redshift catalogue. We use the
[Gaussian distance product](https://github.com/CobayaSampler/bao_data/tree/master/desi_bao_dr2).
For candles we use [Pantheon+](https://arxiv.org/abs/2202.04077) and its
[public covariance](https://github.com/PantheonPlusSH0ES/DataRelease/tree/main/Pantheon%2B_Data/4_DISTANCES_AND_COVAR).

The [2025 Alcock–Paczyński consistency study](https://arxiv.org/abs/2509.19899)
and its [2026 recalibration update](https://arxiv.org/abs/2601.16229) compare
uncalibrated geometry across data sets using Gaussian processes. Another
[2026 study](https://arxiv.org/abs/2604.19393) uses crossing statistics.
Those analyses motivate two diagnostics here, removing the common ruler
across redshifts and allowing a magnitude drift. Our likelihood explicitly
assumes a parametric FLRW expansion. Its null tests therefore depend on the
chosen expansion family.

The existing [early and late universe inference](include/astronomy/cosmology/inference.hpp)
includes a recombination-based sound horizon, a compressed microwave
background likelihood, and a fitted absolute magnitude at specified H₀.
The new analysis leaves both distance scales free, reusing the readers and
covariance factorization. It uses the [physis FLRW integrals](../../../foundations/physis/gravitation/include/physis/gravitation/universe.hpp)
with pressureless matter, curvature Ωk and a dark component of density
1 − Ωm − Ωk with w(a) = w₀ + wₐ(1 − a). Radiation is omitted, so this is a
late-time approximation. No prior on early dark energy is imposed.

## Use

Link `astronomy::cosmology`. With the registered DESI and Pantheon+ files in
`data/cache`, run the following from the repository root.

```cpp
#include <astronomy/cosmology/distance_likelihood.hpp>
#include <iostream>
#include <string>

int main() {
  using namespace astronomy::cosmology;
  const std::string b = "data/cache/desi-dr2-bao/";
  const std::string c = "data/cache/pantheon-plus/";
  const auto bao = BaoLikelihood::read(b + "mean.txt", b + "covariance.txt");
  const auto sn = CandleLikelihood::pantheon_plus(c + "pantheon-plus.dat",
                                                 c + "pantheon-plus-stat-sys.cov");
  auto joint = [&](LateUniverse m) {
    return bao.profile(m).chi_squared + sn.profile(m).chi_squared;
  };
  const auto interval = matter_interval(joint);
  const auto test = compare_distances(bao, sn);
  const ExpansionRange cpl{{.1, 0, -2, -4}, {.6, 0, 0, 2}};
  const auto evolving = fit_expansion(joint, cpl);
  std::cout << interval.best.model.matter << " " << interval.lower << " "
            << interval.upper << " " << test.delta_chi_squared << "\n";
  std::cout << evolving.model.w0 << " " << evolving.model.wa << "\n";
}
```

### Profiles

Write dM, dH and dV for distances in units of c/H₀. At a given expansion
history each measurement is linear in the remaining calibration parameters.

| Data and method | Mean in the measured variables | Returned coefficients in order |
|---|---|---|
| `bao.profile(m)` | A times dM, dH or dV | one A = c/(H₀ r_d) |
| `bao.profile(m, true)` | separate A times d at each redshift | A values in increasing redshift order |
| `sn.profile(m)` | ℳ + 5 log₁₀[(1+zHEL) dM(zHD)] | ℳ = M + 25 + 5 log₁₀[(c/H₀)/Mpc] |
| `sn.profile(m, true)` | same plus 5 ε log₁₀(1+zHD) | ℳ, ε |
| `sn.calibrated(m, modes)` | same baseline plus supplied linear templates | ℳ, one coefficient per mode |

* `hubble_scaled_ruler(A)` gives h r_d in Mpc for a positive fitted A. In the
  per-redshift profile, grouping uses exactly equal input redshifts. A
  transverse–radial pair constrains the Alcock–Paczyński direction dM/dH
  in the original Gaussian variables. A singleton contributes no shape
  constraint. The likelihood retains covariance between groups and never
  divides noisy measurements. Signed amplitudes make this an unconstrained
  linear profile. Check them before physical interpretation.
* `CandleLikelihood` uses corrected apparent magnitudes with zHD > 0.01 by
  default, no Cepheid distances. The extra slope is equivalent to an effective
  luminosity-distance factor (1+zHD)^ε. Luminosity evolution, calibration and
  an incorrect distance model can mimic each other. A fitted slope alone
  cannot identify a physical cause.
* A `CalibrationMode` holds a vector in observation order and optionally a
  Gaussian constraint on its coefficient. Finite positive sigma adds an
  independent measurement with the given mean. Infinite sigma leaves the
  mode free. Avoid constraining a systematic already present in the covariance.
* The code whitens the residual and design with the same Cholesky factor,
  then uses pivoted QR and the trailing transformed residuals. It rejects
  singular calibration designs. Returned coefficient covariances and
  `residual_dof` condition on a **fixed** expansion history. The profile
  excludes the volume factor that would accompany Bayesian marginalization
  over the cosmology-dependent ruler amplitude.

### Expansion and consistency

`LateUniverse` parameters are Ωm, Ωk, w₀ and wₐ in that order.
`fit_expansion` holds equal bounds fixed. It uses Brent minimization for a
single free parameter and a local Nelder–Mead search for multiple parameters.
Check the `boundary` flag and repeat from several in-bounds seeds to assess
local minima. The default fit varies Ωm from 0.1 to 0.6 in flat ΛCDM.
`matter_interval` holds the other parameters fixed and finds the two
Δχ² = 1 crossings by default. It assumes a single connected, unimodal
region and reports truncation at either limit.

`compare_distances` subtracts the sum of the two independent minima from the
minimum for shared expansion parameters, keeping separate calibrations in
both hypotheses. This is a [parameter goodness-of-fit statistic](https://arxiv.org/abs/hep-ph/0304176).
For the one-parameter regular flat ΛCDM case the reference law is approximately
χ² with one degree of freedom. Boundaries, weakly identified parameters or
correlated surveys require separate calibration. The API assigns no automatic
significance. Likelihood improvements over ΛCDM should be interpreted in the
actual model and data combination used.

## Numerical checks

The [checks](tests/check_distance_likelihood.cpp) compare to Milne and
Einstein–de Sitter distances, a noiseless curved evolving model, a Gaussian
calibration covariance update, and [Astropy w0waCDM](https://docs.astropy.org/en/stable/api/astropy.cosmology.w0waCDM.html)
with Tcmb0 = 0. A fixed-seed experiment generated 640 independent pairs of
correlated Gaussian mock surveys with six anisotropic redshift pairs, ten
candles, Ωm = 0.3, flat ΛCDM, A = 30 and ℳ = 24. The nominal 68.27% matter
profile covered 65.31% of trials, and 96.09% passed the cross-probe 95% null
threshold. The mean penalty for a common amplitude compared with six separate
amplitudes was 4.93 at the true expansion history, versus an expectation of 5.
These mocks test the assumed Gaussian model.

Cached real-data checks use 13 BAO distances and 1,590 SN light curves.
Below are profile minima and Δχ² = 1 crossings in flat ΛCDM.

| Probe | Ωm | Lower | Upper | Minimum χ² |
|---|---:|---:|---:|---:|
| DESI DR2 | 0.29746 | 0.28898 | 0.30622 | 10.271 |
| DESI DR2, one scale per redshift | 0.30004 | 0.28275 | 0.31831 | 6.091 |
| Pantheon+ | 0.33158 | 0.31361 | 0.35000 | 1402.919 |
| Joint | 0.30421 | 0.29638 | 0.31226 | 1416.139 |
| Joint with SN drift | 0.29752 | 0.28904 | 0.30629 | 1413.267 |

The BAO fit gives h r_d = 101.540 Mpc, consistent with the published
[DESI DR2 flat ΛCDM constraints](https://journals.aps.org/prd/abstract/10.1103/tr6y-kpc6).
The shared-Ωm penalty is 2.949. With independent calibrations the joint
flat evolving fit yields Ωm = 0.30518, w₀ = −0.89056, wₐ = −0.21477 and
χ² = 1411.280. With the same SN drift allowed in both expansion models,
the flat evolving fit gives χ² = 1411.084. Thus the χ² improvement for the
two extra expansion parameters changes from 4.859 to 2.183. This example
has no microwave background information and makes no claim of a detection
of evolving dark energy.

[Reference generation](tests/make_distance_fixtures.py) uses Astropy 7.0,
NumPy 2.1 and SciPy 1.15. It evaluates independent distances, Cholesky
whitening, SVD least squares and numerical optimizations. Run
`OPENBLAS_NUM_THREADS=1 python3 domains/astronomy/cosmology/tests/make_distance_fixtures.py data/cache`
from the repository root. Only derived numerical checks are stored. Without
the cache argument the script generates the distance table alone. The C++
suite skips missing survey inputs individually. The two triangles of the
Pantheon+ covariance differ by up to 1.39 × 10⁻⁶ in correlation units.
They are averaged after checking the difference against 2 × 10⁻⁶.
