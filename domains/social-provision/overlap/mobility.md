# How many people could have crossed the poverty threshold?

Benin’s published multidimensional poverty headcount fell from 59.08% to 51.10% between two survey rounds. If the same people made up the population in both rounds, **7.98% to 48.90%** of them could have crossed below the threshold. At the low end nobody crossed in the opposite direction. At the high end 40.92% did. Suppose instead that 90% of each population was present in both rounds. Then the fraction of those people crossing below the threshold could be **zero to 54.33%**.

These are sharp ranges under hypothetical population compositions. The published tables contain no links between people. Both the extent of population turnover and the pairing of the retained people’s outcomes are unknown.

## Reproduce the calculation

From the repository root, use CMake, a C++20 compiler and Python with NumPy, SciPy and openpyxl.

```sh
cmake -S domains/social-provision -B build/provision -DCMAKE_BUILD_TYPE=Release
cmake --build build/provision --target example_social_provision_mobility
OPENBLAS_NUM_THREADS=1 python3 domains/social-provision/overlap/examples/mobility.py \
  build/provision/overlap/example_social_provision_mobility build/provision/cache --fetch
```

The [replay](examples/mobility.py) uses the [existing workbook reader](examples/mpm.py) to verify the September 2026 [World Bank MPM historical release](https://datacatalogfiles.worldbank.org/ddh-published/0037589/DR0045427/MPM_AM26_All.xlsx) by SHA-256, schema and completeness counts. With `--fetch`, curl retrieves the workbook if missing. Omit the flag to use a local copy in the cache. The [twelfth edition note](https://documents.worldbank.org/en/publication/documents-reports/documentdetail/099003510012632486) describes the source. See the [single-survey study](mpm.md) for the counting rule.

Of 1,031 historical rows, 472 report all six rates and the headcount. Keep economies with exactly one complete national (`N`), consumption-based (`CONS`) EHCVM row for each of the workbook years 2018 and 2021. This yields eight matched **economies**. Each rate concerns people living in households meeting the corresponding criterion. We use the stored fractions at full precision.

The [EHCVM harmonization program](https://www.worldbank.org/en/programs/lsms/initiatives/burkina-faso) aimed for comparability. Matching metadata cannot ensure identical population coverage, sampling frames, questionnaire wording or field dates. For example, Burkina Faso’s [2021–22 cross-section](https://microdata.worldbank.org/index.php/catalog/6277/study-description) used a new sampling frame. A [separate panel component](https://microdata.worldbank.org/catalog/6224) also exists. The replay uses only the released MPM summaries. Population retention is a demographic scenario, independent of whether a survey reinterviewed particular households.

## Compare equal-size populations

Normalize each cross-section to one. Assume a fraction $\rho$ of each population consists of the same people, with unrestricted changes in their deprivation profiles. Set $\rho=1$ for a closed population or $\rho=0.9$ for a scenario where 10% leave and 10% enter. The latter groups can have any profiles compatible with the full reports. Retention may depend on all the indicators.

The first two numeric columns below are published headcounts in percent. The next two give the smallest percentage of **retained people** whose six-indicator profile has to differ between the two dates. The last two give the minimum mean number of differing indicators per retained person. Every endpoint is optimized separately.

| Economy | 2018 | 2021 | Any change, 100% retained | Any change, 90% retained | Mean changes, 100% retained | Mean changes, 90% retained |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Benin | 59.08 | 51.10 | 19.45 | 10.50 | 0.360 | 0.105 |
| Burkina Faso | 66.02 | 60.01 | 11.94 | 2.16 | 0.395 | 0.032 |
| Côte d’Ivoire | 41.53 | 34.87 | 8.84 | 0.00 | 0.282 | 0.000 |
| Guinea-Bissau | 54.04 | 48.32 | 20.40 | 11.55 | 0.421 | 0.166 |
| Mali | 49.10 | 56.08 | 17.62 | 8.46 | 0.428 | 0.085 |
| Niger | 79.66 | 78.63 | 5.32 | 0.00 | 0.180 | 0.000 |
| Senegal | 38.00 | 33.31 | 7.69 | 0.00 | 0.206 | 0.000 |
| Togo | 50.34 | 44.63 | 15.31 | 5.90 | 0.254 | 0.059 |

With 90% retained, each economy’s headcount change is small enough for turnover alone to explain it. Yet in five economies at least one indicator must change for some retained people. In Benin the electricity deprivation rate falls from 54.27% to 34.82%. Even using the entire 10% departure group to account for that decrease leaves 9.45 percentage points of the original population, or 10.50% of those retained. The joint program confirms that this minimum is attainable while respecting every other rate.

The [C++ example](examples/mobility.cpp) returns five intervals. Here are the Benin results in the units the program emits. All denominators are the retained population, including people who never had the relevant deprivation.

| Outcome | Closed population | 90% retained |
| --- | ---: | ---: |
| `exit` counted in 2018 only | 0.07976–0.48901 | 0–0.54334 |
| `entry` counted in 2021 only | 0–0.40925 | 0–0.45472 |
| `water` drinking water deprivation in 2018 only | 0–0.22069 | 0–0.24521 |
| `move` at least one indicator differs | 0.19454–1 | 0.10505–1 |
| `edits` mean number of differing indicators, out of six | 0.36008–4.04489 | 0.10505–4.40214 |

The `water` interval concerns the household indicator. A change could reflect household composition, relocation or measurement. These comparisons cannot identify projects, causes, the number of intervening changes or the duration of deprivation. A distribution attaining one bound may miss another. For example, when everyone stays, `exit` minus `entry` must equal the observed headcount decrease.

## Check the endpoints independently

The [C++ method](include/social_provision/overlap/mobility.hpp) works with a joint probability distribution conditional on retention. Python uses a different normalization. Let $X$ be a nonnegative 64 by 64 table with total mass $\rho$, and $d,a$ be nonnegative departure and arrival vectors each summing to $1-\rho$. Let $F$ have seven rows giving the six deprivation indicators and the logical cutoff test for each pattern. For published vectors $b_0,b_1$, impose

$$
F(X\mathbf{1}+d)=b_0,\qquad
F(X^\top\mathbf{1}+a)=b_1.
$$

For each transition score $C$, minimize and maximize $\sum_{ij} C_{ij}X_{ij}/\rho$. The SciPy HiGHS formulation uses 4,224 nonnegative variables and 17 equalities, retaining the unmatched vectors even in the closed scenario. It checks primal and dual feasibility and the objective gap. The replay compares 160 historical endpoints against C++ at absolute tolerance $2\times10^{-8}$. The largest observed absolute difference was $2.49\times10^{-14}$.

A second check uses a single event with rates $p,q$ in the two full cross-sections. Its disappearance among the retained has Fréchet bounds

$$
\frac{\max(0,p-q-(1-\rho))}{\rho}
\quad\text{to}\quad
\frac{\min(p,1-q,\rho)}{\rho}.
$$

At most $q$ of the original event mass can still have the event and at most $1-\rho$ can leave. At the other extreme, matching event holders to people without the event is limited by both groups and the retained mass. The endpoints follow by matching binary labels first, then assigning profiles within each label from feasible cross-sectional distributions. This verifies `exit`, `entry` with dates reversed, and `water` in the absence of linked reports.

For one indicator the mismatch includes changes in either direction. Its lower and upper bounds are

$$
L=\frac{\max(0,|p-q|-(1-\rho))}{\rho},\qquad
U=\frac{\min(p+q,2-p-q,\rho)}{\rho}.
$$

The upper bound counts how many pairs can have one positive and one negative label. The lower bound allows all unmatched people to help absorb the net change.

**Why solve the joint problem?** Across the six indicators and the headcount, the largest $L$ gives a lower bound on `move`. Summing $L$ and $U$ over just the six indicators gives outer bounds on `edits`. The replay confirms these shortcuts yield exact endpoints on all 16 historical scenarios. Their attainability depends on the data.

As a counterexample, give each educational deprivation rate one half in both periods, with all other rates zero. Set the combined headcount to one half initially and zero finally. At the first date people have both educational deficits or neither. At the second they have exactly one. Every retained person must change exactly one indicator under either retention scenario, despite six unchanged marginal rates. The replay checks 20 further endpoints using these synthetic records.

All reports here are treated as exact. Sampling error, calibration, changing definitions and population growth warrant separate assumptions. The ranges measure ambiguity from missing joint information and the chosen retention scenario. They carry no confidence level. [Synthetic panel methods](https://www.sciencedirect.com/science/article/pii/S0304387813001521) and [subsequent point-estimation work](https://onlinelibrary.wiley.com/doi/10.1111/obes.12539) use household covariates and additional assumptions on dependence across rounds. No such covariates enter this calculation.
