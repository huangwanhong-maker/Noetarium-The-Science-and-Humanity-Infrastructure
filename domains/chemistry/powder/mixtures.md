# Can a single calibration predict seven mineral mixtures?

A full-pattern fit to the International Union of Crystallography (IUCr) round robin predicts corundum, zincite and fluorite shares with a mean absolute error of **0.139 percentage points** across 21 withheld values. A fixed-angle fit gives 0.578 points. These figures apply to a particular library, preparation series and fitting interval. A fourth mineral omitted from the model produces a conspicuous failure.

## Reproduce

Run from the repository root with the foundation submodules initialized, a C++20 compiler, NumPy and SciPy with `scipy.optimize.nnls` support. The first three commands run offline. The last uses curl to fetch missing measurements when `--fetch` is present.

```sh
cmake -S domains/chemistry -B build/chemistry -DCMAKE_BUILD_TYPE=Release
cmake --build build/chemistry --target check_chemistry_powder check_chemistry_powder_inference example_chemistry_powder
ctest --test-dir build/chemistry -R powder --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 domains/chemistry/powder/examples/mixtures.py \
  build/chemistry/example_chemistry_powder build/chemistry/cache --fetch
```

The [Python reader and independent fit](examples/mixtures.py) checks SHA-256 digests, angular spacing and signal validity. It accepts a directory containing the exact mirrored files without `--fetch`. The [C++ program](examples/mixtures.cpp) receives the three references and nine sample intensities per row on standard input. It knows only the calibration composition.

## What was measured?

The IUCr Commission on Powder Diffraction distributed [two-column laboratory X-ray scans](https://www.iucr.org/what-we-do/digital-standards/data/datasets/qarr/data) and [weighed mass percentages](https://www.iucr.org/__data/iucr/powder/QARR/results.htm). The reader uses a [pinned copy of the PRN scans](https://github.com/yue-here/rietx/tree/318b7f101fc6f91cdb6bafe7795f9e9e326cc2e8/tests/data/qarr) distributed with rietx. The published [round robin study](https://journals.iucr.org/j/issues/2001/04/00/hw0085/hw0085.pdf) describes the copper source, specimens and range of participant results. The article describes 15–145° data collection. These archived files have 7,251 rows at nominal $2\theta$ from 5 to 150° in 0.02° steps. We check the actual grid to $1.1\times10^{-5}$ degrees to allow for the last-digit differences in sample 1e.

* The reference columns are corundum (Al₂O₃), zincite (ZnO) and fluorite (CaF₂), in that order.
* Samples 1a through 1h are weighed mixtures of the three materials. Sample 1g, the common round robin sample, calibrates relative intensity per mass at 31.37%, 34.21% and 34.42%. Seven other compositions enter only the comparison. We use the published weighed values, including totals of 99.99% after rounding in 1c and 1e.
* Sample 2 contains an additional 36.26% brucite by weighed mass and poses a [preferred-orientation challenge](https://www.iucr.org/__data/iucr/powder/QARR/samples.htm). It is a deliberate test of an incomplete phase list. We report a residual and withhold mass estimates.

## Model and results

Fit the 4,251 channels from 15 through 100° with equal weights. This covers the prominent low-angle lines and leaves reference padding for interpolation. Each scan has a separate signed cubic background and three nonnegative phase amplitudes. Compare fixed reference positions against independent continuous shifts of up to five channels, or ±0.10°, for each reference. The [solver](README.md#a-shifted-library-with-a-signed-background) searches all 1,000 combinations of shift intervals. The reference scans remain fixed, including their counting noise and background. A smooth signed correction can absorb some background differences. Each variant fits its own response factors using 1g only.

| Sample | Weighed Al₂O₃ / ZnO / CaF₂, % | Aligned estimate, % | Fixed residual, % | Aligned residual, % |
| --- | --- | --- | ---: | ---: |
| 1a | 1.15 / 4.04 / 94.81 | 1.18 / 3.89 / 94.93 | 3.41 | 2.54 |
| 1b | 94.31 / 1.36 / 4.33 | 94.25 / 1.37 / 4.38 | 16.61 | 4.14 |
| 1c | 5.04 / 93.59 / 1.36 | 5.01 / 93.65 / 1.34 | 10.57 | 2.04 |
| 1d | 13.53 / 32.89 / 53.58 | 13.87 / 32.62 / 53.51 | 7.92 | 3.78 |
| 1e | 55.12 / 15.25 / 29.62 | 55.30 / 14.93 / 29.77 | 23.58 | 6.43 |
| 1f | 27.06 / 55.22 / 17.72 | 27.07 / 54.96 / 17.97 | 7.88 | 3.17 |
| 1h | 35.12 / 30.19 / 34.69 | 35.11 / 29.92 / 34.97 | 26.01 | 5.06 |

Residual is the Euclidean norm of measured minus fitted intensity divided by the norm of measured intensity. Median residual falls from 10.57% to 3.78%. The largest absolute phase error declines from 2.394 points in 1h to 0.342 points in 1d. Results vary by specimen. In 1d alignment reduces the pattern residual while increasing the absolute error in the corundum share from 0.104 to 0.342 points. A smaller residual need not mean more accurate mass estimates.

For sample 2 the aligned residual is 73.31%, with the largest positive discrepancy at 18.60°. The measured value is 11,793 and the fit misses it by about 11,541 intensity units. An independent record tells us this specimen includes brucite. The residual alone cannot identify the missing phase or distinguish it reliably from texture, calibration failure or preparation differences.

## What does the reported uncertainty cover?

The [two covariance calculations](README.md#uncertainty-and-boundaries) treat the calibration and test scans together. The first uses a counting-noise scenario with variance equal to the larger of observed intensity and one. This approximates independent unscaled counts. It is an illustrative variance model for the archived intensities. It leaves the point fit equally weighted. The second uses paired residual contributions from 43 successive blocks of 100 channels (2°), with 51 channels in the last block.

For zincite in 1e the estimated fraction is 14.93%, the counting and block standard errors are 0.078 and 0.086 percentage points, and the discrepancy from the weighed value is 0.320 points. The difference illustrates missing uncertainty sources. Neither model establishes calibrated coverage across preparations. Integer shift knots in 1a and 1h further limit the local approximation. Changing the fit range, shift bound or reference scans can affect the result. The benchmark compares models on a known public series and leaves the seven test weights out of calibration. It is an exploratory comparison with no independent instrument or newly collected sample.

## Independent numerical replay

SciPy projects away a cubic basis and solves each nonnegative subproblem with `nnls`. NumPy then computes an SVD pseudoinverse on the selected raw channels and propagates joint sample and calibrant sensitivities using the matrix derivative of mass closure. The replay compares all 76,518 fitted intensities plus 506 summary and covariance entries, including the fixed and aligned models. These computations check numerical agreement under common assumptions. The external weighed results test a different question about actual composition.

For plot data, `load(folder)` gives an array with 12 columns, followed by `run(binary, scans)` for the C++ results. Index `("pattern", 5, 7)` gives aligned 1h predictions on `ANGLE[WINDOW]`. The corresponding observations are `scans[WINDOW, 10]`. Key `("mass", 5, 7)` gives a knot flag, three fractions and the two row-major covariance matrices. Change 5 to 0 for the fixed fit.
