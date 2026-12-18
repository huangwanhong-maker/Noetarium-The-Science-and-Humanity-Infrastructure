# Two education policy evaluations at eligibility thresholds

The [C++ program](examples/evaluation.cpp) estimates a sharp election discontinuity and a fuzzy eligibility discontinuity. Its [Python driver](examples/check_evaluation.py) checks data identities, reproduces the fits independently and tests the resulting intervals. All reported intervals use 95% confidence. Read the [method and assumptions](README.md) before giving these conditional jumps a causal interpretation.

## Reproduction

From the repository root, use CMake 3.20 or newer, a C++20 compiler, Python 3, NumPy and SciPy. The public runs were checked with Python 3.13, NumPy 2.1.3 and SciPy 1.15.3. Normal CTest runs are offline. The final command below downloads the two replication CSVs on first use, verifies their SHA-256 digests and reuses the cache thereafter.

```sh
out="$PWD/build/earth-next/economic-evaluation/reproduce"
mkdir -p "$out/tmp"
export TMPDIR="$out/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
cmake -S domains/economics -B "$out" -DCMAKE_BUILD_TYPE=Release -DECONOMICS_CHECKS=ON
cmake --build "$out" --parallel 2 --target check_economics_cutoffs example_economics_cutoffs
ctest --test-dir "$out" -R '^check_economics_cutoffs$' --output-on-failure
python3 domains/economics/cutoffs/examples/check_evaluation.py \
  --binary "$out/example_economics_cutoffs" --cache "$out/data"
```

The driver also checks archived reference numbers. With [`rdrobust==2.1.2`](https://pypi.org/project/rdrobust/2.1.2/) installed, append `--rdrobust` to rerun the package as a second independent comparator. The package is optional. Only public replication extracts are used. Keep the source CSVs in the ignored cache and cite the data authors and replication projects when reusing them.

| Pinned source | SHA-256 |
|---|---|
| [Turkey, CIT 2020 CSV](https://raw.githubusercontent.com/rdpackages-replication/CIT_2020_CUP/62bb142c65a9b1fb3b593d405a97ce1bec17aa50/CIT_2020_CUP_polecon.csv) | `9399df699d1be429c10265b49a93b4d429422cdec483f659318cdcf208c6d8a2` |
| [Colombia, CIT 2024 CSV](https://raw.githubusercontent.com/rdpackages-replication/CIT_2024_CUP/192a67d70ec095182fc1f08fccb90a7c20167f83/CIT_2024_CUP_fuzzy.csv) | `84c2ef47fae58cb6ec0db7f7fccf2f7120fed6d075d26b03c9b1d8539ff0f996` |

## Turkey, close municipal elections

The [Cattaneo, Idrobo and Titiunik replication project](https://github.com/rdpackages-replication/CIT_2020_CUP) uses data from [Meyersson (2014)](https://doi.org/10.3982/ECTA9878). For each of 2,629 municipalities, `X` records the Islamic party’s winning margin in the 1994 mayoral election, in percentage points. The assignment `T` matches `X >= 0` in all rows, with 315 victories and no exact ties. The outcome `Y` is the percentage of women aged 15–20 in the 2000 census who had completed high school. The analysis weights municipalities equally before kernel weighting.

The [book’s inference example, section 4.3](https://rdpackages.github.io/references/Cattaneo-Idrobo-Titiunik_2020_CUP.pdf#page=78) uses a triangular local linear estimator, local quadratic correction and nearest matches. Here the modern package’s `mserd` widths are fixed in C++ at $h=17.23994587632789$ and $b=28.57617234833709$. They differ slightly from the older table’s 17.239 and 28.575. The three-neighbor calculation uses the union of the windows on each side. There are 529 left and 266 right observations in the main fit, 885 and 301 in the pilot.

| Procedure | Jump | SE | Interval |
|---|---:|---:|---:|
| Ordinary local linear | 3.01953 | 1.42705 | [0.22255, 5.81650] |
| Bias corrected with robust variance | 2.98324 | 1.67989 | [−0.30929, 6.27577] |
| Corrected with province scores and HC0 residuals | 2.98324 | 1.66114 | [−0.27254, 6.23902] |
| Corrected, 1994 log population as outcome | 0.04416 | 0.29178 | [−0.52771, 0.61604] |

The robust result reproduces the published 2.983, 1.680 and [−0.309, 6.276] to the displayed precision. **Accounting for uncertainty in the estimated bias changes whether the interval contains zero.** The ordinary point estimate stays near three percentage points. The province comparison groups both sides before computing the covariance, with 80 active provinces. It also changes the residual convention, so its difference from nearest matching cannot isolate clustering. The population comparison checks one possible imbalance. It cannot rule out sorting or omitted changes at the cutoff.

### Removing a one-point neighborhood

For sensitivity, impose an absolute second-derivative limit of 0.02 schooling percentage points per squared margin point on each side. This is an illustrative restriction. The ordinary jump then has a worst-case smoothing bias of 0.542 points. Removing all municipalities with absolute margin under one point leaves 741 observations in the main fit, and the bound rises to 0.756. The trimmed jump is 3.02175. Its paired difference from the untrimmed estimate is only 0.00222, with a bias-aware interval [−2.29924, 2.30368] using full-window residuals under the common smooth null. Similar point estimates are compatible with substantial uncertainty in the change.

### Looking across widths

This separate HC0 exercise uses $b=1.5h$ with one family of four triangular specifications. The Gaussian maximum critical value is 2.24017 from 100,000 draws with seed 1743.

| $h$ | Corrected jump | Simultaneous interval |
|---:|---:|---:|
| 10 | 1.33440 | [−3.56524, 6.23403] |
| 15 | 2.89573 | [−1.16805, 6.95951] |
| 20 | 2.90574 | [−0.70334, 6.51482] |
| 25 | 3.11215 | [−0.22267, 6.44696] |

At $h=25$ the pointwise lower limit is positive, while the simultaneous lower limit falls below zero. The family covers only these four widths and relies on negligible remaining smoothing bias. The driver separately checks asymmetric left and right widths, a quadratic main fit, an Epanechnikov kernel and HC3 residuals.

## Colombia, a scholarship with incomplete take-up

The [2024 replication data](https://github.com/rdpackages-replication/CIT_2024_CUP) draw on [Londoño-Vélez, Rodríguez and Sánchez (2020)](https://doi.org/10.1257/pol.20180131). This Ser Pilo Paga example uses 23,132 students from the 2014 cohort who met the merit criterion and had a recorded welfare score. The income qualification threshold varied by geography. The columns give a recentered SISBEN score `X1`, eligibility `T`, receipt `D` and immediate enrollment in a higher education institution `Y`. The [replication script](https://github.com/rdpackages-replication/CIT_2024_CUP/blob/192a67d70ec095182fc1f08fccb90a7c20167f83/CIT_2024_CUP_fuzzy.py) labels the enrollment outcome as access to any institution.

**Check the score direction.** [The monograph’s section 3](https://rdpackages.github.io/references/Cattaneo-Idrobo-Titiunik_2024_CUP.pdf#page=38) describes eligibility below a raw wealth threshold. In the released file `T == (X1 >= 0)` holds for all 23,132 students. None of the 7,709 ineligible students received a subsidy. Of 15,423 eligible students, 9,165 received it. The adapter checks the released orientation and retains its precision, including scores extremely close to zero.

For this independent comparison use common fixed widths $h=8$, $b=12$, HC0 and triangular weights for both responses. The original replication software also offers data-dependent widths. The main window contains 3,470 left observations at 1,459 distinct scores and 3,421 right at 1,769 scores.

| Corrected quantity | Estimate | SE |
|---|---:|---:|
| Jump in immediate enrollment | 0.28507 | 0.02945 |
| Jump in subsidy receipt | 0.61632 | 0.02227 |
| Ratio of the corrected jumps | 0.46253 | 0.04359 by linearization |

The estimated covariance of the two jumps is 0.00027216. The joint test inversion gives **[0.37644, 0.54774]** for the ratio. Interpretation as a local enrollment effect of receiving the subsidy requires exclusion, monotonicity, continuity and a comparable population across the location-specific cutoffs. Pooling can mix different local effects. Administrative manipulation, regional composition or dependence within schools or households could change these conclusions. The replication calculations assume independent students.

### What does a weaker sampling assumption cost?

Use the ordinary local linear weights and limit the absolute second derivative of each conditional probability to 0.002 per squared score unit. The finite-sample bound uses response widths of one and gives [0.19276, 0.36130] for enrollment and **[0.27391, 0.67508]** for the ratio. This comparison also changes the estimator and adds explicit curvature limits. The guarantee is conditional on fixed weights, independence and the stated bounds. The curvature limits are illustrative assumptions.

For a candidate effect of 0.35, the ordinary jump in `Y − 0.35 D` is 0.06022 with SE 0.02253. Gaussian curvature-aware intervals for this **contrast** are [0.00591, 0.11453] at 0.002 and [−0.06230, 0.18274] at 0.010. The retained candidates can therefore depend on the smoothness assumptions even with a substantial first stage.

## Independent checks

The reference program fits weighted raw-score Vandermonde matrices by SciPy SVD, enumerates neighbor distances, evaluates the curvature integrals directly at score knots, computes folded-normal quantiles with SciPy and brackets the roots of transformed outcome tests. It checks all four bandwidth covariance rows and compares the Gaussian maximum critical value with an independent scrambled Sobol simulation of $2^{18}$ draws, tolerance 0.02. Deterministic software comparisons use relative tolerance `1e-9` and absolute tolerance `1e-10`. The book’s rounded table is checked to half a final printed unit.

This is a numerical replication and a set of sensitivity analyses. The studies do not provide observed counterfactuals or an out-of-sample causal forecast test.
