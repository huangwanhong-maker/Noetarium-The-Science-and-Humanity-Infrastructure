# Moving groups from Gaia astrometry and radial velocities

Across a nearby cluster, different sight lines project the same space velocity into different proper motions. That perspective pattern can reveal the group's radial velocity without a spectrum. Physical expansion can generate the same angular pattern. This module fits the observations in catalogue coordinates, exposes the exact degeneracy and uses spectroscopy when available.

The header-only C++20 target `astronomy::moving_groups` uses the ICRS direction type from [astrometry](../astrometry/). The three headers are in namespace `astronomy::moving_groups`.

| Header | Capability |
|---|---|
| [catalogue.hpp](include/astronomy/moving_groups/catalogue.hpp) | Project a space velocity and isotropic expansion onto the sky, represent correlated astrometry, define a positive depth distribution |
| [likelihood.hpp](include/astronomy/moving_groups/likelihood.hpp) | Marginalize over depth, internal velocities and two types of outlier, with shared parallax, spin and spectroscopic systematics |
| [fit.hpp](include/astronomy/moving_groups/fit.hpp) | Fit the group, test rank and convergence, obtain conditional stellar moments and cross-star uncertainty |

## Run the examples

From the repository root the standalone build needs the Calx checkout. The default [example](examples/pleiades.cpp) and the checks run offline.

```sh
b="$PWD/build/earth-next/astrometric"
mkdir -p "$b/tmp"
export TMPDIR="$b/tmp" PYTHONPYCACHEPREFIX="$b/pycache"
cmake -S domains/astronomy/moving_groups -B "$b/release" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b/release" --target check_astronomy_moving_groups_kinematics \
  check_astronomy_moving_groups_inference example_astronomy_pleiades
ctest --test-dir "$b/release" --output-on-failure
"$b/release/example_astronomy_pleiades"
```

The [Gaia reproduction script](examples/gaia.py) needs Python 3 and NumPy. `--fetch` uses `curl` to obtain two public tables. Both are pinned by SHA-256. The script checks the returned bytes before caching or using them. Omit `--fetch` to repeat the analysis offline. If an archive changes a table or its serialization, inspect the change before updating the digest.

```sh
OPENBLAS_NUM_THREADS=1 python3 domains/astronomy/moving_groups/examples/gaia.py \
  "$b/release/example_astronomy_pleiades" "$b/public" --fetch
```

## Pleiades case study

### Catalogue and selection

The candidate list is the [CC BY 4.0 Pleiades table of Li, Pang and Tang](https://zenodo.org/records/6336049). They selected candidates with Gaia EDR3 positions, distances and proper motions using StarGO. The original list supplies membership candidates only. This example obtains observed parallaxes, both proper motions, their three standard errors and all three pairwise correlations, and any radial velocity with its error from [Gaia DR3](https://arxiv.org/abs/2208.00211).

The script sends one ordered ADQL query to the [ESA Gaia Archive](https://gea.esac.esa.int/archive/). It retains a 5° cone about $(56.75^\circ,24.12^\circ)$, observed parallax 6.7–8.2 mas, parallax signal-to-noise ratio at least 30, RUWE below 1.4, $\mu_{\alpha *}$ from 9 to 31 mas/yr and $\mu_\delta$ from −56 to −34 mas/yr. See the [Gaia source data model](https://gea.esac.esa.int/archive/documentation/GDR3/Gaia_archive/chap_datamodel/sec_dm_main_source_catalogue/ssec_dm_gaia_source.html) for column definitions. Each of the 1,248 retrieved rows is checked against the 1,407 candidates by exact integer source ID, avoiding floating-point conversions. Sky coordinates of all 1,127 matches agree within $10^{-9}$ degrees. Of these, 424 have radial velocities.

**Scope of the comparison.** The first fit hides all spectroscopic measurements. The StarGO list and our additional cuts depend on the astrometry. This is a predictive check on a selected sample. No correction for the selection function enters the likelihood. The spectroscopic subsample has its own magnitude, temperature and quality selection. These results cannot establish the full cluster membership, dispersion or age.

### Analysis assumptions

* The reference position lies along the cone centre at $1000/7.4$ pc. A finite population prior has Gaussian weights in parallax with mean 7.4 mas and width 0.30 mas on 320 midpoint cells from 5.9 to 8.9 mas. The reference position and depth distribution are fixed modeling choices.
* The central one-dimensional velocity dispersion is 0.55 km/s. A second isotropic component has dispersion 8 km/s and prior probability 0.05. Its mean motion is common to both components. For spectra, an independent component adds 30 km/s in quadrature with prior probability 0.10.
* Shared zero-mean Gaussian priors have widths 0.020 mas in residual parallax, 0.020 mas/yr on each frame-spin axis, and 0.20 km/s on the spectroscopic offset. The `fixed` comparison holds all of them at zero. These example scales let the fit respond to coherent errors. They are illustrative. The fitted parallax offset depends on the cluster prior. The example uses no magnitude- or colour-dependent correction and cannot measure a universal Gaia zero point.

### Results and independent checks

Centre velocities below are the fitted three-vector projected onto the cone-centre sight line. Uncertainties are local one-standard-deviation approximations for the group parameters under the specified model.

| Fit | Central radial velocity (km/s) | Local SD (km/s) | Shared parallax offset (mas) |
|---|---:|---:|---:|
| Sky, calibration fixed | 5.3864 | 0.5022 | 0 |
| Sky, calibration uncertain | 5.3752 | 0.5020 | −0.01218 |
| Sky, doubled depth width (0.60 mas) | 5.4400 | 0.5041 | −0.00470 |
| Sky, higher velocity dispersion (0.80 km/s) | 5.4038 | 0.7038 | −0.00521 |
| Joint translation | 5.5637 | 0.1945 | −0.01209 |
| Joint translation and expansion | 5.6208 | 0.2098 | −0.01216 |

The two sensitivity fits change one assumption at a time. Doubling the width of the parallax prior shifts the inferred common parallax offset by about 0.0075 mas. Increasing the velocity dispersion increases the radial SD by about 40%. These effects exceed the numerical differences under grid refinement.

For the baseline sky-only fit with calibration uncertainty, the median formal parallax error is 0.05730 mas. The median conditional posterior parallax SD is 0.05177 mas. Including the local shared uncertainty with `member_covariance` raises that median to 0.05236 mas. This shrinkage depends on the population assumptions.

Predictions use each star's own direction. Residuals are measured minus predicted radial velocity. The second row is a descriptive precision subset, defined using the reported measurement error.

| Held-out spectra | Count | Median residual (km/s) | Median absolute residual (km/s) | RMS (km/s) |
|---|---:|---:|---:|---:|
| All available | 424 | +0.081 | 1.945 | 39.167 |
| Reported error at most 2 km/s | 187 | +0.260 | 0.780 | 3.048 |

The small median and large RMS coexist because several spectra are far from the cluster prediction. The broad radial component in the expansion fit receives posterior probability above one half for 66 of 424 spectra. This flag can reflect binaries, field contamination, measurement failures or misspecified group dynamics. It cannot classify a binary by itself. The inferred expansion rate is $+0.00284\pm0.00392$ km/s/pc. The data under these assumptions leave zero expansion plausible.

The script independently recomputes both the sky and expanding models using full 3×3 or 4×4 covariance matrices, direct inversion and log determinants. It checks the conditional moments, both outlier probabilities, the score, curvature, coefficient covariance, each member’s total 3×3 covariance and likelihood. The C++ implementation uses a different calculation based on conditional Gaussian errors and triangular whitening. In the validation run, absolute log likelihood differences were below $3\times10^{-12}$ and independent Newton decrements below $7\times10^{-8}$ for those two fits. Doubling the sky grid to 640 cells changed every shared parameter by less than $10^{-7}$ in its working units. Refining a fixed prior verifies discretization only.

**Data credit.** We acknowledge ESA's Gaia mission, the Gaia Data Processing and Analysis Consortium (DPAC), and the national institutions supporting DPAC through the Gaia Multilateral Agreement. See the [Gaia DR3 acknowledgements](https://gea.esac.esa.int/archive/documentation/GDR3/Miscellaneous/sec_acknowl/) for full credits and the [published candidate catalogue](https://zenodo.org/records/6336049) for its authors' selection procedure. The cross-match, additional cuts, fits and comparisons above are new analyses.

## Minimal C++ example

This example fits a small group with two measured radial velocities. The last member has no spectrum. It prints the predicted stellar radial velocity, its approximate total posterior SD and its covariance with the first member's radial velocity.

```cpp
#include <astronomy/moving_groups/fit.hpp>
#include <iostream>

int main() {
  using namespace astronomy::moving_groups;
  const Errors e{.12, .15, .14, .15, -.08, .21};
  const std::vector<Star> stars{
      {{0., 0.}, 20.02, 12.7, -16.9, e, Radial{25.1, .6}},
      {{.08, .03}, 19.8, 4.1, -20.0, e, Radial{25., .5}},
      {{-.1, -.04}, 20.1, 23.3, -12.7, e}};
  Model model{gaussian_grid(16., 24., 20., .6, 240)};
  model.parallax_offset_sd = .025;
  model.spin_sd = .02;
  const auto result = fit(Likelihood(stars, model));
  if (!result.converged()) return 1;
  const auto variance = member_covariance(result, 2, 2);
  const auto shared = member_covariance(result, 2, 0);
  std::cout << result.evaluation.stars[2].radial << ' '
            << std::sqrt(variance[2][2]) << ' ' << shared[2][2] << '\n';
}
```

## Conventions and forward model

All directions share a single barycentric frame and epoch. The ICRS right ascension and declination are in **radians**. Parallax is in milliarcseconds (mas), proper motions in mas per Julian year, distances in parsecs and velocities in km/s. A positive radial velocity is receding. `pmra` is already $\dot\alpha\cos\delta$. Use an empty `std::optional` for missing radial velocity. Supply a positive uncertainty for every reported measurement. Negative observed parallaxes are allowed.

The astrometric block uses the order $(\varpi,\mu_{\alpha *},\mu_\delta)$. `Errors` holds the three standard deviations followed by the parallax–east, parallax–north and east–north correlations. This is the marginal submatrix of the astrometric catalogue at fixed, effectively exact directions. Position errors, epoch propagation and correlations with spectroscopic measurement errors lie outside the model. The input covariance must be positive definite before adding intrinsic dispersion.

Let $\boldsymbol r$ be the unit sight line, $\boldsymbol e$ east and $\boldsymbol n$ north. With positive latent parallax $q$ and $D=1000/q$, a star is at $\boldsymbol x=D\boldsymbol r$. The velocity field is translation at a specified location $\boldsymbol c$ plus isotropic expansion

$$
\boldsymbol v(\boldsymbol x)=\boldsymbol v_c+H(\boldsymbol x-\boldsymbol c).
$$

The components of `Parameters` have a fixed public order.

| Indices | Physical quantity | Units |
|---|---|---|
| `vx, vy, vz` | Cartesian $\boldsymbol v_c$ on the ICRS axes | km/s |
| `expansion` | $H$ | km/s/pc |
| `parallax_offset` | Field-wide residual $z$ | mas |
| `spin_x, spin_y, spin_z` | Frame term $\boldsymbol\omega\times\boldsymbol r$ added to proper motion | mas/yr |
| `radial_offset` | Spectroscopic offset $b$ | km/s |

With $A=149597870.7/(365.25\times86400)$ km/s, define $\boldsymbol u=\boldsymbol v_c-H\boldsymbol c$. The mean observables are

$$
\begin{aligned}
E[\varpi]&=q+z_{\rm known}+z,\\
E[\mu_{\alpha *}]&=(q/A)\boldsymbol e\cdot\boldsymbol u+\boldsymbol n\cdot\boldsymbol\omega,\\
E[\mu_\delta]&=(q/A)\boldsymbol n\cdot\boldsymbol u-\boldsymbol e\cdot\boldsymbol\omega,\\
E[v_{\rm spec}]&=\boldsymbol r\cdot\boldsymbol u+HD+b .
\end{aligned}
$$

`Star::known_offset` is an additive catalogue bias. If the parallax field has already been corrected, set this offset to zero. `project` returns both the true mean radial velocity and the measured mean with $b$ included.

**The expansion degeneracy is exact.** Replacing $H$ by $H+h$ and $\boldsymbol v_c$ by $\boldsymbol v_c+h\boldsymbol c$ leaves every angular prediction unchanged at every depth, while changing the radial prediction by $hD$. `fit` therefore rejects a free expansion with no spectroscopy. A pencil beam also fails to resolve the radial motion of a pure translation unless spectroscopy is supplied. Even when full rank is achieved, small angular extent, uncertain offsets or a narrow depth range can leave important directions poorly measured. A spectroscopic offset and expansion can be nearly confounded when all $D$ are similar.

### Marginal likelihood and uncertainty

A `Model` supplies a normalized discrete population of positive true parallaxes through `Node{parallax,weight}` pairs. Only their relative weights matter. A grid in distance can be used by converting each location to parallax and keeping its corresponding prior mass. For density samples, include cell widths and any change-of-variable Jacobian. `gaussian_grid` uses the midpoint rule on a truncated parallax interval. Resolve the narrowest stellar posterior, extend the support, and repeat at increased resolution and with alternative population assumptions. A too-coarse grid can sharply underestimate distance uncertainty.

At each node, isotropic velocity noise with one-axis SD $s$ adds $(q s/A)^2$ to both proper-motion variances and $s^2$ to the radial variance. This is exact under the Gaussian model because the three projection axes are orthogonal. The broad kinematic component changes $s$ and hence all observed velocity variances. The independent spectroscopic component adds variance only to the measured radial channel. Missing spectroscopy integrates that label out. Both mixture probabilities and widths are specified inputs. Neither component represents a general field-star model.

For each star and combination $j$ of depth and dispersion components, write the conditional mean as $d_j+X_j\theta$ and covariance as $C_j$. The normalized likelihood sums the Gaussian density with the corresponding prior mass. The implementation first whitens the measured parallax residual, then subtracts its conditional prediction from the two proper-motion residuals and factors the remaining 2×2 covariance. This preserves the correlation signs and the determinant at every node. Mixture responsibilities use a log-sum-exp normalization. The objective subtracts one quadratic Gaussian penalty per active shared calibration parameter. A zero calibration SD fixes that parameter at zero. `Evaluation::log_likelihood` excludes those penalties.

For normalized responsibilities $w_j$, conditional scores $g_j=X_j^\mathsf{T}C_j^{-1}(y-d_j-X_j\theta)$ and complete-data curvatures $F_j=X_j^\mathsf{T}C_j^{-1}X_j$, one star contributes

$$
g=\sum_j w_j g_j,\qquad
I_{\rm obs}=\sum_j w_j F_j-\operatorname{Cov}_w(g_j).
$$

The subtraction is the information lost to uncertain depth and component labels. Using the first term alone can overstate precision. `fit` starts from projected angular data unless an explicit initial vector is supplied. It attempts a Newton update with backtracking. If curvature is indefinite or descent of the negative objective fails, the conditional Gaussian normal equations give an expectation-maximization update. Convergence requires positive observed curvature and a small Newton decrement $\sqrt{g^\mathsf T I^{-1}g}$ including penalties. Check `stop`, `iterations` and `em_steps`, and try different starts for multimodal data. Rank failure raises an exception. Iteration exhaustion or stagnation returns no covariance.

The inverse observed curvature is a **local** covariance for the active shared parameters. Each `Posterior` reports means, conditional SDs, cross-covariances and mean gradients for true parallax, distance and stellar radial velocity. Moments of distance use $E[1000/q]$ directly. Where a spectrum exists, the posterior true radial velocity uses conditional Gaussian shrinkage at each node. To test prediction on a held-out spectrum, remove its `radial` field before fitting.

`member_covariance(result,i,j)` returns a 3×3 block in the order (parallax, distance, true radial velocity). For a single star it adds conditional covariance to the first-order shared term $J_i\operatorname{Cov}(\theta)J_i^\mathsf T$. For distinct stars it returns $J_i\operatorname{Cov}(\theta)J_j^\mathsf T$. The gradients include the derivatives of the posterior weights. This approximation freezes the conditional covariance at the fit and linearizes the posterior means. It omits residual spatial covariance outside the chosen frame and offset model. Shared uncertainty can survive replication of the same sight line. [Inference checks](tests/check_inference.cpp) verify that limit, compare the score and Hessian with finite differences and exercise the expectation-maximization fallback. [Kinematic checks](tests/check_kinematics.cpp) include the perspective degeneracy, correlated errors, negative measured parallax and an unresolved grid.

## Research context and limitations

* [Dravins, Lindegren and Madsen](https://arxiv.org/abs/astro-ph/9907145) describe non-spectroscopic radial velocities. [Madsen, Dravins and Lindegren](https://arxiv.org/abs/astro-ph/0110617) apply moving-cluster inference to nearby stellar groups. A common space motion is a physical assumption. Internal rotation, shear, tidal tails and nonuniform expansion can mimic structure in the residuals.
* The [Gaia EDR3 parallax-bias analysis](https://arxiv.org/abs/2012.01742) shows why a common offset is only an approximation. [Bright-source proper-motion bias](https://arxiv.org/abs/2103.07432) and [Gaia spatial correlations](https://gea.esac.esa.int/archive/documentation/GDR3/Data_processing/chap_cu3ast/sec_cu3ast_quality/ssec_cu3ast_quality_corr.html) motivate coherent systematics. [Vasiliev and Baumgardt](https://arxiv.org/abs/2102.09568) discuss cluster-scale astrometric errors. Precision studies may require magnitude terms and spatial covariance kernels beyond a rigid frame spin.
* [Katz et al.](https://arxiv.org/abs/2206.05902) discuss validation of Gaia DR3 radial velocities. [Tang et al. (2026 preprint)](https://arxiv.org/abs/2607.02923) revisit radial velocities in nearby open clusters. Spectroscopy can include orbital velocities, atmospheric shifts and template-dependent offsets. A broad Gaussian component does not identify their causes.
* [Kalkayotl 2.0](https://arxiv.org/abs/2411.16012) develops Bayesian phase-space inference with richer population structure. The solver here keeps the depth prior, internal dispersions and mixture fractions fixed, and performs local inference over translation, optional expansion and calibration. For physical expansion histories, allow posterior uncertainty in population structure, model membership and selection jointly, and test alternative velocity fields. For individual orbital motion see [joint astrometry, spectroscopy and transits](../astrometry/joint_orbit.md).
