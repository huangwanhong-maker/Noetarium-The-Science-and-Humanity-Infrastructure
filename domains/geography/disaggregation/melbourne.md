# Learning population shares at the right scale

The 2021 Australian census gives an unusually direct test of [count disaggregation](README.md). Add small units into coarse regions, hide the small-unit population counts and reconstruct them from the available geography, dwelling counts and coarse totals. The test withholds a contiguous part of Greater Melbourne.

**The main result is about uncertainty.** A model using only coarse counts learned a large dispersion across those regions. Reusing that dispersion inside each region gave nominal 90% intervals averaging 1,099 people wide. Observed splits in a small pilot outside the holdout let us estimate a separate within-region dispersion. Interval width dropped to 208 people with 93.54% empirical coverage. The improvement in mean absolute error over simple dwelling weights was more modest, from 46.91 to 44.02 residents per area.

## Geography and source material

Derived from Australian Bureau of Statistics data, © Commonwealth of Australia, [CC BY 4.0](https://www.abs.gov.au/website-privacy-copyright-and-disclaimer). The aggregation, model and evaluations here are independent of ABS.

- [2021 Census Mesh Block counts](https://www.abs.gov.au/census/guide-census-data/mesh-block-counts/2021) supply dwelling counts and usual residents. The input is the two Victoria tables. The workbook notes that counts include random adjustments to protect confidentiality.
- [Australian Statistical Geography Standard, Edition 3 allocation files](https://www.abs.gov.au/statistics/standards/australian-statistical-geography-standard-asgs/edition-3-july-2021-june-2026/access-and-downloads/allocation-files) link Mesh Block codes to Statistical Areas at Levels 1, 2 and 4, abbreviated SA1, SA2 and SA4. The class and area fields describe the Mesh Block, with area in Albers square kilometres.
- The [ABS description of Mesh Blocks](https://www.abs.gov.au/statistics/standards/australian-statistical-geography-standard-asgs/edition-3-july-2021-june-2026/main-structure-and-greater-capital-city-statistical-areas/mesh-blocks) explains how dwelling counts and land use inform the boundaries. The geography itself is informative about settlement. A dwelling can be unoccupied.

Joining on Mesh Block codes and filtering to Greater Melbourne (`2GMEL`) yields 59,483 Mesh Blocks, 11,487 SA1s and 361 SA2s. We use the sum of the released Mesh Block person counts at **every** level. That ensures nested totals add exactly, while preserving any errors in those released counts. These reconstructions can differ from separately published aggregates.

Melbourne – West (`SA4 = 213`) contains 9,515 Mesh Blocks, 1,967 SA1s and 61 SA2s with a combined released count of 853,001. None of its fine resident counts enter model fitting. The experiment assumes fine dwelling and land-use information is already known, so it measures conditional performance for that task. Sparse or outdated housing registers could give very different results.

### Exposure variables

Each Mesh Block contributes five additive quantities. Residential dwellings go to one of three bins based on dwelling density within the Mesh Block, below 1,000, from 1,000 to below 4,000, or at least 4,000 per km². Other dwellings go to a fourth column. The fifth column counts Mesh Blocks. It gives the model positive support even in the 45 western SA1s with no recorded dwellings. This background term can place mass in unoccupied areas, and its coefficient depends on how the block boundaries were drawn. The thresholds are illustrative modeling choices.

We sum the predictors to SA1 and SA2. The four dwelling rates have independent log-normal priors with median 2.5 and log standard deviation 0.7. The background rate has median 1 and log standard deviation 2. The source and, when used, allocation precisions have median 0.02 and log standard deviation 1.5. The released person totals include institutional and other living arrangements. Interpreting a fitted rate as the occupants of an individual dwelling would be inappropriate.

## Three prediction experiments

1. **Unknown source totals.** Fit to 300 non-western SA2s. Forecast counts in all 61 western SA2s with their resident totals withheld. The mean signed prediction error is −1,057 residents. All six missed intervals fall below the observed count, suggesting systematic underprediction despite 90.16% overall coverage.
2. **Known totals, one dispersion.** Refit to all 361 SA2 totals. Allocate the known western totals to SA1s using the same precision at both levels. The model cannot learn a separate dispersion within areas from these inputs alone.
3. **Known totals, pilot splits.** Retain all 361 SA2 counts and add the conditional allocations to 908 SA1s in the 31 non-western SA2s whose codes end in zero. Thirty splits have at least two supported children and enough counts to inform within-area dispersion. This deterministic selection provides a reproducible pilot. Its representativeness must be checked for any other application. The posterior geometric means of source and within-source precision were about 0.0030 and 0.119 respectively.

The two SA1 baselines divide each known SA2 total in proportion to land area or dwelling count. With no dwellings, the dwelling baseline uses area. All SA1 methods have zero overall bias by construction.

| Task and model | Mean absolute error | Root mean squared error | WAPE | 90% coverage | Mean width | Interval score |
|---|---:|---:|---:|---:|---:|---:|
| SA2 forecast | 1,610.32 | 2,025.51 | 11.52% | 90.16% | 6,583.93 | 8,331.48 |
| SA1 area weights | 363.70 | 986.92 | 83.87% | — | — | — |
| SA1 dwelling weights | 46.91 | 92.16 | 10.82% | — | — | — |
| SA1 shared precision | 44.73 | 87.14 | 10.31% | 99.59% | 1,099.03 | 1,133.18 |
| SA1 pilot splits | 44.02 | 85.93 | 10.15% | 93.54% | 208.30 | 317.06 |

Each area receives equal weight in the mean errors. WAPE is the sum of absolute errors divided by the sum of observed counts. The [central interval score](https://search.r-project.org/CRAN/refmans/scoringutils/html/interval_score.html) adds to the width a penalty of 20 times the distance from a missed observation to the nearer bound. Smaller scores reward precision and penalize misses. Compare scores within the same support. The 1,967 fine observations share controls and are spatially related. This is a **single geographic holdout**, with no independence claim or uncertainty estimate for performance in other cities.

## Reproduce and audit

After the [standalone build](README.md#build-and-verify), use Python with NumPy, SciPy and openpyxl plus curl. The two workbooks total about 48 MB. Files are cached under the supplied directory and checked against SHA-256 digests. No workbook or per-area results are needed in version control.

```sh
out=build/earth-next/areal
export TMPDIR="$PWD/$out/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
python3 domains/geography/disaggregation/tests/validate_melbourne.py \
  --binary "$out/gcc/check_geography_disaggregation" --cache "$out"
```

The [validation program](tests/validate_melbourne.py) prepares separate inputs for each experiment. The [C++ reader](tests/melbourne.hpp) checks for the missing-value sentinel in place of held-out labels. It runs four adaptive Metropolis chains with 2,400 warm-up steps followed by 12,000 draws each. Every 24th state is retained for prediction and 1,600 complete simulated maps form the marginal bands. Small Monte Carlo variation in the last digits is expected across platforms.

Independent Python calculations use SciPy negative-binomial probabilities and log gamma functions to verify the density at every retained parameter state. An independent posterior computation locates its own mode and uses a multivariate Student proposal with 7 degrees of freedom. It reweights 16,384 scrambled Sobol points using the full density. The three fits had maximum split R-hat below 1.007, minimum effective chain size above 1,500 and importance weight effective size above 5,000. Across parameters the largest discrepancy in posterior means was below 0.09 posterior standard deviations. The script checks all target means, the two components of predictive variance and every conditional SA2 margin. These checks address numerical implementation. The geographic holdout tests the assumptions that remain.
