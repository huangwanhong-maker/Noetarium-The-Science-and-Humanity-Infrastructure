# Dublin station availability under a morning demand surge

Six stations, 151 nominal docks, one 58-bike starting inventory. On an untouched week of December 2025, the fitted model improves a distributional forecast of the count ten minutes ahead over predicting no change. The planning example then asks how eight transfers could improve service during a two-hour morning peak. **Reported counts are observations. Denied requests and effects of transfers are model outputs.**

## Reproduction

From the repository root, use CMake 3.20 or later, C++20 and Python 3 with NumPy and SciPy. The example was verified using Python 3.13, NumPy 2.1.3 and SciPy 1.15.3. The [driver](examples/check_dublin.py) downloads about 160 MB once, checks both files and reuses the cache. It runs [the C++ example](examples/dublin.cpp) and checks the results independently. Native tests work offline.

```sh
out="$PWD/build/earth-next/urban-resilience/reproduce"
mkdir -p "$out/tmp"
export TMPDIR="$out/tmp" PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
cmake -S domains/urban-science -B "$out" -DCMAKE_BUILD_TYPE=Release -DURBAN_SCIENCE_CHECKS=ON
cmake --build "$out" --parallel 2 --target check_urban_bikeshare example_urban_dublin
ctest --test-dir "$out" -R '^check_urban_bikeshare$' --output-on-failure
python3 domains/urban-science/bikeshare/examples/check_dublin.py \
  --binary "$out/example_urban_dublin" --cache "$out/data"
```

## Source and transformations

Station status extracts from **Dublin City Council**, [Dublinbikes API DCC on Smart Dublin](https://data.smartdublin.ie/dataset/dublinbikes-api), published under [Creative Commons Attribution](https://opendefinition.org/licenses/cc-by/). The archive references JCDecaux’s service. Here the data are filtered, aligned to a ten-minute grid, converted to pairs and summarized. Respect the publisher’s attribution terms for derivative work.

| Archive | SHA-256 |
|---|---|
| [November 2025 CSV](https://data.smartdublin.ie/dataset/33ec9fe2-4957-4e9a-ab55-c5e917c7a9ab/resource/e432e75f-ad0d-44ff-8e09-2a5ab88972e5/download/dublin-bikes_station_status_112025.csv) | `3244549f066e4b0dd40af07a678b060a2b314ae39c3be77094f448305d991cac` |
| [December 2025 CSV](https://data.smartdublin.ie/dataset/33ec9fe2-4957-4e9a-ab55-c5e917c7a9ab/resource/89b9cc0c-e1da-4993-ba99-b64c70953d4e/download/dublin-bikes_station_status_122025.csv) | `0f531ee96766a7e46d73d7b4f810acd744ed6893dd2ea61be77b409b579b436c` |

Use the first six numeric IDs as a reproducible subset. The subset has no claim to represent the whole network. For each weekday, use `last_reported` from 07:00 through 09:00 at ten-minute steps. Both months are on winter time in Dublin. Accept the latest report at or before the clock time if at most five minutes old. Require installed, renting and returning flags, stable capacity, nonnegative counts and bikes plus available docks equal to capacity. Keep adjacent usable pairs. Do not bridge a missing clock time, a closure, an unusable endpoint or an overnight gap. The stricter sensitivity calculation uses exact reports at both endpoints.

| Period | Role | Usable pairs | Possible |
|---|---|---:|---:|
| Nov 3–21 | Estimate each station’s rates on 15 weekdays | 1,043 | 1,080 |
| Nov 24–28 | Development and validation | 337 | 360 |
| Dec 1–5 | Final test | 329 | 360 |

The initial coarse rate grid put substantial mass at its upper limit in the training data. The final grid uses equal prior weights on $2^{j/2}$ per hour for integer $j$ from −6 through 16 in each direction, giving 529 candidate pairs. No December observations enter rate estimation or grid choice. Model A uses the unit birth–death transition kernel. Model B mixes in a uniform terminal count with probability 0.03 per ten-minute report, an explicit sensitivity to unexplained changes. See [the observation model](README.md#snapshot-inference).

## Does the distribution predict later counts?

Each forecast starts at the recorded beginning of a ten-minute interval. The parameters remain frozen. These are one-step distributions conditional on available starts. The test provides no direct observations of demand at a blocked station.

| Sample and forecast | Log loss | Ranked probability score | Brier, empty | Brier, full |
|---|---:|---:|---:|---:|
| November validation, B | 1.75544 | 0.04479 | 0.08553 | 0.01091 |
| December test, persistence | — | 0.05837 | — | — |
| December test, A | 2.02313 | 0.04513 | **0.05765** | 0.01547 |
| December test, B | **1.78498** | **0.04464** | 0.05882 | **0.01480** |

All scores are means over available pairs. Smaller is better. The ranked score averages the squared predictive CDF error across possible inventory thresholds. A deterministic persistence forecast assigns zero probability to a changed count, yielding infinite log loss on this sample. Its ranked score remains finite. B improves the ranked score by about 23.5% against persistence. **B is slightly worse than A at predicting an empty station.** On the 187 December pairs without any carried value, B’s ranked score is 0.05279 versus 0.07063 for persistence. Report timing itself may depend on activity. These samples cover only five test mornings with dependent observations.

## What does repositioning change?

Set initial stocks to the first training morning’s 07:00 inventory. This is a retrospective scenario. Estimate rates from all training mornings, draw one candidate pair per station over the two hours, and integrate over posterior mass. The nuisance component only affects inference and report prediction. It does not replenish the stations in the planning model.

| ID | Station | Capacity | Initial | Effective pickups/h | Effective returns/h |
|---:|---|---:|---:|---:|---:|
| 1 | Clarendon Row | 31 | 31 | 1.78 | 6.43 |
| 2 | Blessington Street | 20 | 3 | 5.95 | 2.08 |
| 3 | Bolton Street | 20 | 13 | 3.42 | 1.90 |
| 4 | Greek Street | 20 | 0 | 1.65 | 4.01 |
| 5 | Charlemont Place | 40 | 4 | 89.64 | 63.39 |
| 6 | Christchurch Place | 20 | 7 | 4.05 | 2.39 |

Charlemont Place drives much of the model’s loss. Its training panel includes ten-minute changes of up to 19 bikes. Its high inferred rates could absorb rebalancing activity, variation within the rush period or groups of arrivals. A precise posterior on a discrete grid cannot establish which mechanism generated the counts.

Give equal planning weight to two scenarios. In one, all requests arrive singly. In the other, 45% of requests in each direction arrive in groups of three at one third the corresponding individual rate. This preserves the expected number of individual requests at every station. Compare expected total denials and the smallest expected fraction served over stations, request directions and scenarios. Every individual request has the same cost.

| Objective or constraint | Target stocks by station ID | Mean denials | Worst fill | Denials, singles | Denials, groups |
|---|---|---:|---:|---:|---:|
| No changes | 31, 3, 13, 0, 4, 7 | 69.011 | 22.3% | 67.042 | 70.980 |
| Minimize expected loss | 23, 3, 13, 0, 12, 7 | 54.111 | 50.6% | 51.947 | 56.275 |
| Maximize worst fill, then minimize loss | 23, 7, 13, 1, 7, 7 | 55.600 | 72.1% | 53.404 | 57.795 |
| Minimize loss, crew cannot change station 5 | 23, 10, 13, 1, 4, 7 | 57.191 | 70.4% | 55.035 | 59.348 |

Under these assumptions, the max-min plan trades about **1.49 additional expected denials** for **21.4 percentage points more service** in the worst case. Restricting crew access at station 5 is a separate hypothetical intervention. Customers can still use its docks. No route or truck schedule is assumed. Riders may retry, walk to another station or change mode. The model counts unserved requests at the original station and excludes those responses. The six open stations need not exchange trips only with one another.

### How much worse is the upper tail?

At Blessington Street with three bikes at opening, grouping 45% of requests raises the model’s probability of ten or more blocked requests from **14.12% to 21.45%**. The mean grows from 5.39 to 5.88. In the worst 5% of mornings the mean grows from **14.18 to 17.72**. These counts combine both directions and include uncertainty over the rate grid. They illustrate a change in risk at equal mean attempted demand. The archive itself does not identify group sizes or the actual numbers of blocked requests.

## Independent verification

The Python reference constructs a generator for every rate pair and uses SciPy matrix exponentials to compute the panel likelihood and predictions. It checks station-level scores, day-level scores and the first two joint moments of unserved requests. For those moments it solves a coupled system by a block matrix exponential, and computes the probability of any denial with a separate generator that removes probability mass on denials. It omits individual branches below $10^{-22}$ posterior mass in this reference calculation. For station 2 the script exponentiates a sparse generator on inventory and capped denial counts from zero through 32. It verifies expected shortfall by minimizing $t+E[(L-t)_+]/0.05$ over integer thresholds. For the eight-bike budget it exhausts **27,470 feasible inventory vectors** and checks all four planning outcomes against the C++ dynamic program. The comparison uses absolute and relative tolerances of $2\times10^{-8}$.
