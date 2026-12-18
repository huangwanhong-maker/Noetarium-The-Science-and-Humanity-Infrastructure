# How many plots should a meadow survey revisit?

An inventory can look nearly complete and still systematically miss a small priority list. In this example a survey optimized for expected richness can never record all three single-plot taxa at one illustrative budget. Requiring a minimum detection probability for each gives a modest chance of seeing all three together.

This is a [finite-frame design](README.md) experiment. Species records and plot labels come from field data. Detection probabilities, survey costs and priority rules are scenarios. The calculations do not estimate present-day diversity or management effects.

## Records and credit

The data are the Dutch dune meadow observations in `vegan::dune` and `vegan::dune.env` from Jongman, ter Braak and van Tongeren (1987), *Data Analysis in Community and Landscape Ecology*, Pudoc, Wageningen. The [package documentation](https://vegandevs.r-universe.dev/vegan/doc/page/dune) and [pinned source notes](https://github.com/cran/vegan/blob/26a2f46b2a3434c211c2d445678c101bb0b462e1/man/dune.Rd) explain the cover classes and abbreviated species names. We use [this archived package revision](https://github.com/cran/vegan/tree/26a2f46b2a3434c211c2d445678c101bb0b462e1/data).

The two files align by plot identifier. The 20 plots and 30 taxa give 197 positive cover records. Convert positive cover to presence. Cover is an ordinal class, so summing these values as if they counted individuals would misstate abundance. The reference frame has three taxa recorded on one plot each.

| Taxon code | Plot | Management code |
|---|---:|---|
| `Chenalbu` | 13 | SF |
| `Cirsarve` | 4 | SF |
| `Empenigr` | 19 | NM |

These are operational priorities defined by their rarity **in this table**. This classification gives no conservation status. The public data do not identify taxa that the original observers missed altogether. Treating a zero record as structural absence restricts every conclusion here to the observed frame.

## Reproduce

The C++ checks need no network or data. The independent experiment uses `curl`, Python 3.11 or later, NumPy and `rdata`. Tested with NumPy 2.1.3 and rdata 1.1.0. From the repository root run

```sh
build=build/earth-next/eco-last/reproduce
mkdir -p "$build/tmp" "$build/cache"
export TMPDIR="$PWD/$build/tmp" PYTHONPYCACHEPREFIX="$PWD/$build/cache"
cmake -S domains/ecology -B "$build" -DECOLOGY_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" -j2 --target check_ecology_survey_accumulation \
  check_ecology_survey_risk check_ecology_survey_design example_ecology_dune
ctest --test-dir "$build" -R '^check_ecology_survey_' --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 domains/ecology/survey/examples/dune.py \
  "$build/survey/example_ecology_dune" --cache "$build/cache" \
  --output "$build/tables" --download
```

Omit `--download` after caching the two files. The [driver](examples/dune.py) checks SHA-256 before reading them.

| File | Digest |
|---|---|
| `dune.rda` | `613156178d6b7cc81579e7f096b4202229e83bc871f7974e1e3ef16389e75b18` |
| `dune.env.rda` | `7a1cda26babc5db30d7ae3def2b10c2bb4f3d0002f078afbf2307829f60b09c5` |

The [C++ analysis](examples/dune.cpp) runs three observation scenarios.

* **Recorded** treats every positive cover record on a sampled plot as observed. It measures how much the subset of plots matters.
* **Uniform** assumes each attempted plot visit succeeds with probability 0.90. Conditional on success, each present taxon is independently recorded with probability 0.60.
* **Cover** uses the same 0.90 visit availability. Conditional detection is 0.35 at cover classes 1 and 2 and 0.85 at classes 3 through 9.

We do not fit these rates to a single observation per plot. A real design needs pilot revisits, validation of identification and information about correlated weather and access failures.

## Random plots

`curve.csv` contains the results for each sample size from zero to twenty. Plots are chosen uniformly without replacement. In this first experiment we ignore management classes. Every selected plot receives the same number of attempts.

| Scenario | Attempts per plot | Expected taxa at 10 plots | Plot variance | Observation variance | Chance of all three |
|---|---:|---:|---:|---:|---:|
| Recorded | 1 | 27.365 | 1.800 | 0 | 10.526% |
| Uniform | 1 | 22.849 | 0.738 | 3.811 | 1.658% |
| Uniform | 2 | 25.854 | 1.273 | 1.367 | 5.158% |
| Cover | 1 | 22.800 | 1.043 | 2.994 | 0.329% |
| Cover | 2 | 25.126 | 1.311 | 1.465 | 1.574% |

For 10 plots in the recorded frame, the exact 5th, 50th and 95th percentiles are 25, 27 and 29 taxa. The probability of seeing the three singletons equals the probability of drawing the three specified plots, $10\cdot9\cdot8/(20\cdot19\cdot18)$. The two imperfect scenarios have similar one-attempt means and very different probabilities of recovering the three rare records. Sampling all plots removes plot-selection variability. Detection error can persist even at a census.

The columns `site_variance` and `observation_variance` add to the variance of the number recorded. `all_three` and `any_three` give joint probabilities. `q05`, `q50` and `q95` are discrete quantiles over plot subsets, computed only for the recorded case. They are blank for the other scenarios. They have no population confidence interpretation.

## Stratified effort at a fixed budget

For design, partition the plots into biological farming (BF, 3 plots), hobby farming (HF, 5), nature conservation management (NM, 6) and standard farming (SF, 6). Require at least one plot per stratum. Each distinct plot costs two units to establish plus one per visit. Within a stratum all selected plots have the same number of visits. For each budget from 12 to 80 in steps of four, maximize the **smaller expected number of taxa** between uniform and cover scenarios.

`design.csv` reports every budget and policy. The `single` menu allows one visit. The `flexible` menu allows one or two. The `protected` menu further requires each single-plot taxon to have at least a 35% marginal detection probability in each scenario. Infeasible budget rows have `feasible=0` and blank solutions. Quotas appear as `BF_n`, `HF_n`, `NM_n` and `SF_n` with corresponding visit counts. These counts are per selected plot.

At a budget of 40 the results are

| Policy | BF, HF, NM, SF quotas | Visits each | Cost | Worst expected count | Lowest singleton probability | All three under cover |
|---|---|---:|---:|---:|---:|---:|
| Single | 2, 4, 6, 1 | 1 | 39 | 25.205 | 5.25% | 0 |
| Flexible | 2, 2, 5, 1 | 2 | 40 | 25.891 | 8.85% | 0 |
| Protected | 1, 1, 4, 4 | 2 | 40 | 25.426 | 35.39% | 3.99% |

The flexible design takes only one SF plot. The two SF singletons occur on different plots. Even perfect identification and many visits cannot recover both from that sample. Of 3,941 affordable flexible designs only four satisfy the extra marginal constraints.

Under the protected plan the per-taxon probability in the cover scenario is $(4/6)[1-(1-0.9\times0.35)^2]=0.35385$. The probability of **all** three is

$$
\frac{4}{6}\frac{3}{5}\frac{4}{6}
\bigl[1-(1-0.9\times0.35)^2\bigr]^3
=0.0398749461.
$$

The SF inclusion probabilities depend on sampling without replacement. Cubing the marginal detection probability would incorrectly assume independent selection of those two plots. The corresponding joint probability under uniform detection is 13.07%. A marginal constraint therefore gives little assurance of complete recovery. If joint recovery is essential, check the entire priority-list distribution before adopting a plan.

## Independent checks

The driver compares 1,338 numbers before writing the two tables. Absolute and relative tolerances are $10^{-9}$ and $10^{-10}$.

1. Construct a 30-bit presence mask for every one of the 1,048,576 subsets of the 20 plots. Group by size and compute the recorded richness moments, quantiles and joint event probabilities directly.
2. For the imperfect pooled curves, form ordinary polynomials by convolution for individual and paired miss probabilities. Divide each coefficient by the number of plot subsets of that size. Inclusion–exclusion checks joint singleton probabilities independently of the C++ mask recurrence.
3. Within each management class enumerate all subsets explicitly. Average products of conditional miss probabilities on those subsets. Enumerate the Cartesian product of management options and check every feasible count, optimum, variance and joint recovery probability.

This verifies computation under the given sampling and observation mechanisms. The comparison uses the same plots for design and evaluation. It cannot establish transfer to new meadows, future seasons or different observers.
