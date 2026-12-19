# Can a better flow forecast mean more months of rationing?

In this simulation a one-month flow predictor improves the average forecast score by 25%. The policy using it also records 120 months of less than full delivery, up from 94 for a policy using the month alone. It spreads shortfalls across time and meets more downstream targets. The river measurements are real. The reservoir, demands and priorities are hypothetical.

## Reproduce from the repository root

Use CMake, C++20, Python 3 with NumPy 1.22+ and `curl`. The last command opts into downloading the station CSV. The standard checks are offline.

```sh
work=build/earth-next/extra-river
cmake -S domains/hydrology -B "$work/gcc" -DCMAKE_BUILD_TYPE=Release -DHYDROLOGY_CHECKS=ON
cmake --build "$work/gcc" --target check_hydrology_inflow example_hydrology_merced --parallel 2
ctest --test-dir "$work/gcc" -R '^check_hydrology_inflow$' --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 domains/hydrology/inflow/examples/check_merced.py \
  --binary "$work/gcc/example_hydrology_merced" --cache "$work/data"
```

The [reader](examples/check_merced.py) uses [USGS Water Data for the Nation, Merced River at Happy Isles Bridge](https://waterdata.usgs.gov/monitoring-location/USGS-11264500/) and the [daily values service](https://api.waterdata.usgs.gov/ogcapi/v0/collections/daily?f=html). It verifies station, parameter 00060, statistic 00003, units and approval on every daily mean from 1 October 1980 to 30 September 2025. Sorting by date removes API ordering differences. The canonical SHA-256 over date, 17-digit flow and qualifier is `4808714cef8991924f810f18efdc41aa9f07b6145590c646b04a811b1879ba04`. Changed observations halt the replay. All 16,436 days are present and approved. Retain the 221 estimates including one ice flag, and 94 revised readings. This is retrospective evaluation using the approved record. Real-time estimates could have differed.

Multiply daily cubic feet per second by $0.3048^3\times86400$ and sum by calendar month, accounting for leap days. Fit once on water years 1981–2010. Evaluate October 2010 through September 2025 using each preceding month's flow, initially September 2010. No future volume enters the current request. Mean annual flow volumes are 337.67 and 321.24 million m³ in the two periods.

## Scenarios and scores

All volumes below are in million m³. The [C++ experiment](examples/merced.cpp) uses active capacity 100, initial storage 60, protected supply reserve 3, withdrawal ceiling 20 and 5% leakage. Each month demand is 16, downstream target 3 and evaporation 0.5. The objective adds squared fractional user and downstream deficits. At each September boundary add three times the squared fractional shortfall from storage 60. Water carries over. These illustrative values represent no specific facility or environmental standard.

The [method guide](README.md) explains the one-cycle backward recursion. Use 100 storage intervals and authorization fractions every 0.1. The calendar model uses one regime. The lag model uses the previous month's flow tercile and shrinks conditional distributions toward the monthly marginal with prior size three. Both minimize mean loss. The tail policy uses the same forecasts but assigns 25% weight to the worst 15% of conditional loss at each step.

| Policy | Mean CRPS | Realized loss | User short months | User deficit | Longest run, months | Downstream short months |
|---|---:|---:|---:|---:|---:|---:|
| Full requests | 11.23 | 47.31 | 52 | 609.17 | 8 | 9 |
| Calendar | 11.23 | 33.18 | 94 | 645.00 | 11 | 2 |
| Lag | 8.42 | 28.94 | 120 | 661.04 | 33 | 0 |
| Tail | 8.42 | 27.75 | 137 | 698.34 | 55 | 0 |

The full-request row reports the unused calendar forecast for comparison. The maximum individual monthly deficit is 16 in all four runs. Smaller quadratic loss can coexist with lower total delivery and long stretches of partial service. Tail policy scores here sum realized penalties on the common scale.

**Calibration.** Central 80% calendar intervals cover 126 of 180 later observations. Lag intervals cover 128, averaging 33.29 wide versus 39.55 for calendar. The corresponding interval scores are 57.85 and 69.54 for lag and calendar. Both under-cover. Discrete forecast mass inside the nominal interval averages 84.4% for lag, yet only 71.1% of later observations land there.

**Sensitivity.** Lag improves annual mean CRPS in 14 of 15 years and realized loss in 11. Omitting each contiguous three-year block of scores leaves a mean CRPS gain of 2.36–3.40. This checks influence with decisions held fixed. It supplies no confidence level. Doubling storage resolution leaves lag loss at 28.94. Halving the action spacing gives 28.99. Zero prior weight yields 27.77. Changing capacity to 70 or 130 gives 40.93 or 25.72. These are scenario comparisons on one dependent record, with no independent selection period for choosing a preferred rule.

**Independent verification.** NumPy reconstructs empirical quantiles and transition weights, checks CRPS by pairwise distances, verifies interval endpoints and solves the value recursion with gross withdrawals and interpolation. Upper-tail loss uses minimization over all loss knots. The script checks each chosen commitment against the minimum over admissible actions, allowing ties, then compares the ledger, preview, losses and summaries for nine scenarios and 1,620 held-out decisions.
