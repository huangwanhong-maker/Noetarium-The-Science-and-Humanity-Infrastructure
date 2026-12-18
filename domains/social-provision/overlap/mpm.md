# How much can we learn from six published rates?

In the 2021 EHCVM survey for Benin, the monetary deprivation rate is 27.22%. Electricity, sanitation and drinking water deprivation rates are 34.82%, 76.65% and 24.11%. Even after adding both education rates, the six figures alone leave the combined headcount between **27.22% and 96.90%**. The observed joint distribution matters.

This exercise uses [World Bank Global Monitoring Database results, September 2026](https://datacatalog.worldbank.org/search/dataset/0037589/world-banks-multidimensional-poverty-measure). The [12th edition technical note](https://documents1.worldbank.org/curated/en/099003510012632486/pdf/IDU-9d5912aa-d9c5-4c9a-b9d3-10d404b32a90.pdf) describes the indicators and coverage. We use released summary statistics only. The distribution bounds, service scenarios, survey designs and decision criteria below are our calculations.

## Reproduce

```sh
cmake -S domains/social-provision -B build/provision -DCMAKE_BUILD_TYPE=Release
cmake --build build/provision --target example_social_provision_mpm \
  check_social_provision_overlap check_social_provision_overlap_deprivation \
  check_social_provision_overlap_information check_social_provision_overlap_regret
ctest --test-dir build/provision -R overlap --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 domains/social-provision/overlap/examples/mpm.py \
  build/provision/overlap/example_social_provision_mpm build/provision/cache --fetch --history
```

Use Python with NumPy, SciPy and openpyxl. [The reader](examples/mpm.py) uses curl only if `--fetch` is given and a workbook is missing. It verifies the file digests before parsing, checks column names and rejects unexpected coverage. The [circa 2023 workbook](https://datacatalogfiles.worldbank.org/ddh-published/0037589/DR0045426/MPM_AM26.xlsx) includes survey years from a wider window. `--history` also checks the [historical workbook](https://datacatalogfiles.worldbank.org/ddh-published/0037589/DR0045427/MPM_AM26_All.xlsx). The workbooks overlap. The two checks concern different selections from the same release.

## Withhold the combined headcount

Read the shares of **people** living in households deprived on each indicator, using the units stored as fractions despite the percentage display. Use only rows with all six indicators and a headcount. A blank indicator excludes a row from this particular comparison. Zero is a valid measurement. Preserve survey coverage, including the urban-only coverage of the Argentina row. Avoid interpreting a simple average across rows as a population average.

The [C++ program](examples/mpm.cpp) receives just the six marginal rates in its first pass. In workbook order give monetary deprivation six points, attainment and enrollment three each, electricity, sanitation and drinking water two each. The monetary threshold is US$3 per person per day at 2021 purchasing power parity. Use the workbook's definitions of educational and service deprivation. Identify a person as deprived at six or more of 18 points, the [one-third cutoff](https://www.worldbank.org/en/topic/poverty/brief/multidimensional-poverty-measure).

Construct all 64 patterns and bound the share reaching six points. Return two attaining probability distributions. Only then compare with the withheld headcount. As a sensitivity test, also multiply the six Bernoulli marginals together. This specifies the missing dependence structure by assumption.

| Selection | Complete rows / rows | Economies represented | Report inside bounds | Median width, pp | Mean absolute error under independence, pp | Error >5 pp |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Circa 2023 | 67 / 103 | 67 | 67 | 7.27 | 1.62 | 8 |
| Historical | 472 / 1,031 | 117 | 472 | 6.53 | 1.26 | 30 |

Here pp means percentage points. Guinea in 2018 has the widest historical interval, 11.65% to 89.98%. Containment checks compatibility of the released numbers under a common population and definition. It gives no evidence that one of the two constructed populations resembles the actual households. No margin of error for estimation or harmonization is included.

## Reveal the combined rate

Repeat for the 67 complete recent rows with a seventh constraint fixing the reported headcount. In Benin the published value is 51.10%, compared with 54.77% under independence. Several questions remain open.

| Quantity in the Benin example | Lower | Upper |
| --- | ---: | ---: |
| Adjusted headcount, population mean censored score | 0.2396 | 0.3470 |
| Mean normalized score among those reaching the cutoff | 0.4689 | 0.6791 |
| Share crossing below the cutoff if all three infrastructure deficits disappear | 0.00% | 23.88% |
| Electricity contribution to those exits, averaged over service orders | 0.00% | 11.94% |
| Electricity-only exits minus water-only exits | −23.88 pp | +23.88 pp |

The contribution is an allocation of a joint change. It can differ from the effect of clearing only that indicator. All scenarios hold other deprivations fixed. The income indicator by itself already meets the cutoff, so infrastructure improvements for monetarily deprived residents cannot lower **this headcount**. Those residents can still receive substantial benefits. The score would be an inadequate sole objective for budgeting.

## What would an additional table tell us?

Target the electricity-minus-water contrast above. A basic table gives a population share with a named pair of the six deprivations, at one cost unit. A composite table gives a population share meeting three conditions, namely reaching the cutoff, being at or above the monetary deprivation line, and lacking one specific service. Each of those three candidate tables costs two units. Compare all affordable designs at budget two, including the empty design.

The [diameter calculation](README.md#which-new-statistics-would-help) finds the largest separation between contrast estimates that could remain consistent with the same new readings. Include every possible reading. For five illustrative surveys, no pair of ordinary tables guarantees a narrower range. In each case adding the composite options allows a smaller worst-case width. The electricity composite attains the displayed values. Other designs may tie.

| Survey | Initial width, pp | Best with ordinary pairs | With composite option | Composite option with ±0.5 pp error |
| --- | ---: | ---: | ---: | ---: |
| Benin 2021 | 47.75 | 47.75 | 23.88 | 24.88 |
| Burkina Faso 2021 | 35.27 | 35.27 | 17.95 | 18.95 |
| Ethiopia 2021 | 53.78 | 53.78 | 26.89 | 27.89 |
| Nigeria 2022 | 10.43 | 10.43 | 5.22 | 6.22 |
| Nepal 2022 | 3.88 | 3.88 | 1.94 | 2.94 |

The error allowance applies to each new release. All old reports remain fixed. The resource prices are illustrative. With access to microdata, direct tabulation of the target would be preferable if feasible and permitted.

## Regret under a deliberately restricted choice

Suppose exactly one of electricity, sanitation or water deprivation can be removed everywhere at the same cost. The exercise scores each option only by threshold exits. In the Benin example, maximum regret relative to the best service for the actual population is 23.88, 23.35 and 23.88 percentage points respectively. A uniform lottery lowers the worst **expected** regret to 7.96 points. Once the lottery is drawn a particular action can still have much higher regret. The mixed solution improves on the best single action by more than $10^{-7}$ in 60 of 67 rows. This example does not model delivery capacity, political feasibility or service quality.

## Independent calculations

The Python check constructs the cutoff by direct logical tests, checks the two attaining populations for each survey, solves linear programs with HiGHS and enumerates the six service orders. For intensity it divides adjusted-headcount bounds by the known positive headcount, independently checking the C++ fractional program. For mixed regret the reference optimizes the adversary's distribution over competitors and joint tables in one program. The C++ implementation instead adds one adverse table at a time. Both check the same action set. Finally, the reference verifies 1,240 survey designs across five surveys and two error assumptions, including the empty design in each case. Source selection and units are shared and require a separate data audit.
