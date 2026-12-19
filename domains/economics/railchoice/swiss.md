# What is a shorter rail headway worth?

The Apollo Swiss survey asks each person to choose between two rail alternatives nine times. Previous answers improve predictions on later tasks in a held-out set. Yet alternative assumptions about preferences yield similar predictive scores and quite different valuations for a hypothetical service change.

## Reproduce

Run from the repository root with the foundation submodules initialized. The checks use C++20 and run offline. The opt-in replay needs Python, NumPy, SciPy, pandas, rdata and curl. It was verified with rdata 1.1.0.

```sh
cmake -S domains/economics -B build/economics -DCMAKE_BUILD_TYPE=Release
cmake --build build/economics --target check_economics_railchoice_panel \
  check_economics_railchoice_mixture check_economics_railchoice_service \
  example_economics_swiss_routes
ctest --test-dir build/economics -R railchoice --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 domains/economics/railchoice/examples/swiss.py \
  build/economics/railchoice/example_economics_swiss_routes build/economics/cache --fetch
```

The [Python replay](examples/swiss.py) checks the SHA-256 digest of the [pinned Apollo data file](https://github.com/cran/apollo/blob/82ef716d8b0467efb2a87e24df119456ab8518a5/data/apollo_swissRouteChoiceData.RData). Omit `--fetch` to use a cached copy. The [Apollo data dictionary](https://rdrr.io/cran/apollo/man/apollo_swissRouteChoiceData.html) describes the fields and credits the [Swiss travel-time study](https://eprints.whiterose.ac.uk/id/eprint/4066/). These are stated choices in a historical survey. No ticket sales or outcomes from actual timetable interventions enter the calculation.

## Test repeated choices

Use all 3,492 rows. Sort the 388 respondents by ID, preserving file order within each person. Reserve every fourth person for testing, leaving 291 training and 97 test panels. Each panel has nine tasks. The model sees neither the respondent ID nor other demographic information. The deterministic split makes the exercise reproducible and could reflect patterns in ID assignment. File order defines the prediction sequence. It carries no assumption of a longitudinal change in the rail system.

The [C++ example](examples/swiss.cpp) crosses three values of each of four attributes, giving 81 support points. Each point receives equal initial and reference mass.

| Attribute | Values |
| --- | --- |
| Utility scale per CHF | 0.08, 0.25, 0.80 |
| CHF per travel hour | 8, 24, 56 |
| CHF per hour of headway | 0, 6, 18 |
| CHF per interchange | 0, 3, 9 |

The reference penalty strength is 0.02. Two sensitivity fits raise it to 0.10 or reduce all three money valuations by 25% at unchanged scale and strength. These are analyst choices. None of the values is a published Swiss policy parameter.

The uniform benchmark keeps the reference masses and updates them within each test panel. The redraw benchmark starts each test task with the population masses fitted on training data. Persistent predictions start each test person with the fitted masses and condition on their preceding answers. Log loss is measured in natural units per answer. Lower is better.

| Fit | Uniform | Redraw | Persistent | Persistent Brier |
| --- | ---: | ---: | ---: | ---: |
| Main grid | 0.44078 | 0.44075 | 0.40181 | 0.25063 |
| Stronger penalty | 0.44078 | 0.44549 | 0.40401 | 0.25165 |
| Lower valuations | 0.44762 | 0.44035 | 0.40381 | 0.25233 |

The main fit reduces log loss relative to redrawing by 0.03893 per task. The paired standard error is 0.01208, computed from the 97 person-level differences and conditional on the fitted model. These comparisons do not establish stability on other populations or under future service changes.

## A hypothetical rail offer

Hold the total number of journeys fixed. Offer a direct 45-minute ride for CHF 12 every 30 minutes and a 32-minute connection with one interchange for CHF 13 every 30 minutes. Change the second option to depart every 15 minutes for CHF 14.50. Keep the direct service unchanged. Use the fitted training population throughout.

| Predicted quantity | Main estimate | Respondent SE |
| --- | ---: | ---: |
| Share using the connection before | 41.49% | 2.77 pp |
| Share using the connection after | 47.10% | 2.71 pp |
| Change in total fare receipts per trip | CHF 0.762 | 0.047 |
| Expected passenger surplus change per trip | CHF 0.694 | 0.120 |
| Share of tastes with lower expected surplus | 15.71% | 3.83 pp |
| Fare for a 45% connection share under improved service | CHF 14.831 | 0.425 |

Here pp means percentage points. The last row varies the improved service fare until the target share holds. Locally, one extra franc reduces the connection share by about 6.33 percentage points. This calculation assumes a fixed pool of rail travelers. Fare receipts are transfers and service costs are absent. A social benefit calculation would need those costs, changes in ridership, crowding and effects on other travelers.

A headway value of CHF 6 per hour exactly offsets the extra CHF 1.50 for a 15-minute improvement. The grid assigns 30.28% of mass to that tie. Lowering all valuations moves the middle level below break-even. After refitting, 45.82% of the population has lower expected surplus, while the average gain falls to CHF 0.328. Raising only the penalty gives a gain of CHF 0.584. A small change in predictive performance can coexist with substantial disagreement about distributional impacts.

For the main support, the [profile calculation](README.md#sampling-uncertainty-and-alternatives-that-fit-nearly-as-well) allows alternative distributions whose penalized mean log likelihood falls by a specified amount. At 0.005 nats per person the mean gain ranges from CHF 0.470 to 0.919. At 0.020 it ranges from CHF 0.249 to 1.133. These are model sensitivity ranges. The SE column instead reflects first-order variation across independently sampled respondent panels conditional on the chosen model.

## Independent checks

Python fits the training mixture with expectation maximization, allocating one latent type per panel and adding uniform pseudo-counts. For the main fit it takes 883 iterations. An ordinary probability parameterization eliminating the last mass gives a separate covariance calculation. The verification uses cumulative log probabilities for sequential forecasts, Brent's method for the share target and a finite difference for the fare slope. For each profile endpoint it solves stationarity, normalization and the objective constraint simultaneously with SciPy. It also checks the C++ witness, loss and remaining optimization gap. The same data preparation, support and scenario conventions apply to both implementations.

For plots, `load(folder)` returns a 388 by 9 by 9 array and `run(binary, panels)` returns a dictionary. Key `("test", 0)` contains 97 rows with panel log probability, Brier score, nine sequential first-route predictions, nine redraw predictions and uniform-prior panel log probability. `("fit", 0)` gives mean log likelihood, penalized objective, optimization gap and 81 weights ordered as `support(0)`. `("policy", 0)` contains five estimate and SE pairs, then the share-target fare, resulting share, slope and fare SE. Variants 1 and 2 select the stronger penalty and the smaller valuations.
