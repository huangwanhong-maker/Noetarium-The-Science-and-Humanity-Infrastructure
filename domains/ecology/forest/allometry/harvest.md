# How well does an equation transfer to an unseen forest?

The [direct harvest database](https://jeromechave.github.io/pantropical_allometry.htm) accompanying [Chave et al. (2014)](https://doi.org/10.1111/gcb.12629) contains 4,004 felled trees with observed oven-dry aboveground biomass at 58 sites. The original authors and field teams provide the measurements. The fits and comparisons below are new calculations with [this module](README.md). They differ from the published fits.

**The target is the total dry mass of the harvested trees at a site.** These groups vary in size and selection. The database has no plot expansion factors here. Dividing by an assumed area or reporting carbon per hectare would require more information.

## Reproduce from the repository root

The offline suite requires the ecology foundations and a C++20 compiler. The optional comparison also needs Python with NumPy and SciPy, and `curl` for the first download. These results were checked with GCC 14.2 in Release mode, Clang 20.1 with AddressSanitizer and UndefinedBehaviorSanitizer, Python 3.13, NumPy 2.1 and SciPy 1.15.

```sh
work=build/earth-next/woodland
mkdir -p "$work/tmp"
export TMPDIR="$PWD/$work/tmp"
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
cmake -S domains/ecology -B "$work/gcc" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_COMPILER=g++ -DECOLOGY_CHECKS=ON
cmake --build "$work/gcc" --target check_ecology_forest_allometry --parallel 2
ctest --test-dir "$work/gcc" -R '^check_ecology_forest_allometry$' --output-on-failure

python3 domains/ecology/forest/allometry/tests/validate_harvest.py \
  --binary "$work/gcc/forest/allometry/check_ecology_forest_allometry" \
  --cache "$work/data"
```

For a sanitizer run use a separate build directory and set `UBSAN_OPTIONS=halt_on_error=1`.

```sh
export UBSAN_OPTIONS=halt_on_error=1
cmake -S domains/ecology -B "$work/asan" -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_COMPILER=clang++ -DECOLOGY_CHECKS=ON \
  -DCMAKE_CXX_FLAGS="-O1 -fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build "$work/asan" --target check_ecology_forest_allometry --parallel 2
ctest --test-dir "$work/asan" -R '^check_ecology_forest_allometry$' --output-on-failure
python3 domains/ecology/forest/allometry/tests/validate_harvest.py \
  --binary "$work/asan/forest/allometry/check_ecology_forest_allometry" \
  --cache "$work/data"
```

The [Python comparison](tests/validate_harvest.py) verifies SHA-256 `a6b7a1de274bd5aa13ae536b1dcba0c77cabea3df2d08f49ad1b7e955b4d36bf` over the original [CSV bytes](https://jeromechave.github.io/pantropical_allometry/Chave_GCB_Direct_Harvest_Data.csv) before using or caching them as `chave.csv`. Preserve the original carriage-return line endings. If the source changes, review its provenance and the comparisons before updating the expected hash. The data are external and absent from this module.

## Protocol

1. Keep all records, including reported DBH values of 5.0 cm. The data columns are site acronym, DBH in cm, total height in m, dry mass in kg and wood specific gravity. Site identifiers are exact case-sensitive labels. Distinct labels may include geographically close sites.
2. Order site names by ascending SHA-256 of the ASCII label. The first 33 sites (2,194 trees) train each equation. Use the next 15 (1,002 trees) to calibrate 90% site-total intervals. Score predictions on the last ten (808 trees). The split uses no observed mass or dimension. The comparisons describe every equation evaluated on this split.
3. Separately refit each equation 58 times on all but one site. Each tree has exactly one out-of-site prediction. This cross-validation evaluates point forecasts using larger training sets. It does not provide a fresh independent assessment of any model selected from these results.
4. For both comparisons, every site starts with an unknown random intercept. The reported mean integrates site, residual and coefficient uncertainty. Measurements are treated as known. No carbon fraction or survey weights enter these comparisons.

The ten test labels, in split order, are `Kaliman4`, `Madagascar2`, `Mozambique`, `CentralAfric`, `Kaliman1`, `Yucatan`, `Sumatra`, `Llanosol`, `FrenchGu` and `Malaysia2`.

### Ten test sites

| Equation | Tree RMSE (kg) | Pooled mass error | Median absolute site error | Median SD ratio | Band multiplier | Covered |
|---|---:|---:|---:|---:|---:|---:|
| Diameter | 702.51 | −17.02% | 16.19% | 2.159 | 1.642 | 9/10 |
| Diameter and wood | 938.81 | −20.08% | 21.16% | 2.284 | 1.550 | 9/10 |
| Composite ρD²H | 941.85 | −14.10% | 6.37% | 1.823 | 1.677 | 9/10 |
| Separate D, H and ρ | 908.45 | −16.43% | 11.18% | 1.767 | 1.985 | 9/10 |

The SD ratio divides the predictive SD of each site's total by the square root of the sum of individual variances. Ignoring off-diagonal covariance would understate uncertainty in these groups. The 90% multiplier is the largest of 15 calibration scores because $\lceil16\times0.9\rceil=15$. Ten test groups give little resolution for assessing coverage. Exchangeability across tropical study sites is a strong assumption.

All 808 test rows are within the marginal training ranges. Even so, the composite equation predicts **72.17 Mg** for the 27 trees at `Llanosol`, with an interval of 45.03–99.31 Mg. Observed dry mass is **119.89 Mg** and three trees account for 71.1% of it. The result explains why pooled mass bias can remain large when a typical site is predicted accurately. All three equations using wood density miss this site. The diameter-only interval misses `Malaysia2`.

### All 58 sites held out in turn

| Equation | Tree RMSE (kg) | Pooled mass error | Median absolute site error | Trees outside training range |
|---|---:|---:|---:|---:|
| Diameter | 1,792.14 | −7.67% | 20.51% | 1 |
| Diameter and wood | 1,450.96 | −8.06% | 22.70% | 8 |
| Composite ρD²H | 1,292.65 | −4.51% | 10.16% | 56 |
| Separate D, H and ρ | 1,292.73 | −5.09% | 10.59% | 56 |

Tree RMSE favors diameter alone in the ten-site test and the composite equation under full cross-validation. Both the held-out trees and training sizes changed. There is little separation between the two height-based fits in the larger exercise. Site-level performance and uncertainty in height measurement may matter more in deployment. For a spatial transfer question, use `validate` with geographic blocks chosen before fitting.

## Independent checks

The [C++ driver](tests/harvest.hpp) fits the log-linear mixed model with Tyche. It uses a covariance from a whitened QR factorization and accumulates each pair's contribution to the variance. The Python route builds a different sufficient-statistic calculation and optimizes one log variance ratio with SciPy. For augmented data $A_g=[X_g,y_g]$ with column mean $\bar A_g$ and $r=\tau^2/\sigma^2$, its compressed Gram matrix is

$$
S(r)=\sum_g(A_g-\mathbf 1\bar A_g)^\top(A_g-\mathbf 1\bar A_g)
+\sum_g\frac{n_g}{1+r n_g}\bar A_g^\top\bar A_g.
$$

The fixed-effect solve uses the $XX$ block. The residual sum of squares is the Schur complement of that block. The objective, up to constants, is $(n-p)\log\hat\sigma^2+\sum_g\log(1+r n_g)+\log|S_{XX}|$. At a held-out site, the dense log covariance is $J=X C X^\top+\tau^2\mathbf1\mathbf1^\top+\sigma^2 I$. Individual means are $\exp(X\hat b+\operatorname{diag}(J)/2)$ and mass covariances are $m_i m_j(\exp J_{ij}-1)$.

The script checks fitted coefficients and covariance matrices, variance components, 40 site evaluations including component variances and interval endpoints, all 232 cross-validated site predictions, squared errors and variances, and both sets of aggregate scores. Comparisons use relative tolerance `2e-5` and absolute tolerance `2e-8` for independently optimized fits. These checks establish numerical agreement under the stated assumptions. They cannot establish transfer to an unsampled forest.
