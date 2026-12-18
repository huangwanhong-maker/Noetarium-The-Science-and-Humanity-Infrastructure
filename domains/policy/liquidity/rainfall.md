# Timing disaster funds against two southeast Florida rainfall records

A hypothetical regional service faces bills after heavy rain. It can hold a
reserve, arrange credit that opens after a trigger, and buy a transfer
linked to rain at one station. Which costs matter most when several storms
arrive in the same year?

In the first 29 years, the cheapest historical mean comes from a plan
without index cover. A single annual limit gives the lowest adverse
upper-quarter cost. In the following 15 years, a contract restoring the
limit produces the lowest upper-quarter cost among the four plans chosen
under that same adverse criterion. **The historical ranking does not
persist.** Annual payment limits, delivery delays and the spending ceiling
all matter here.

## Reproduce

Use CMake and a C++20 compiler with the policy domain's [foundation
dependencies](../README.md#4-dependencies) initialized. The numerical
comparison uses Python 3, NumPy and SciPy with HiGHS. A first download
also requires curl. From the repository root run

```sh
b=build/earth-next/resilience
mkdir -p "$b/tmp"
export TMPDIR="$PWD/$b/tmp" PYTHONDONTWRITEBYTECODE=1
cmake -S domains/policy -B "$b/gcc" -DCMAKE_BUILD_TYPE=Release -DPOLICY_CHECKS=ON
cmake --build "$b/gcc" --target check_policy_liquidity example_policy_rainfall
ctest --test-dir "$b/gcc" -R '^check_policy_liquidity$' --output-on-failure
python3 domains/policy/liquidity/examples/check_rainfall.py \
  --binary "$b/gcc/example_policy_rainfall" --cache "$b" --fetch
```

The [offline checks](tests/check_liquidity.cpp) require no data.
Only `--fetch` retrieves missing files. Omit it for subsequent runs with
the same cache. The [reader and independent LP checks](examples/check_rainfall.py)
were run with NumPy 2.1.3 and SciPy 1.15.3.

## Observations

The data are NOAA NCEI [Global Historical Climatology Network Daily](https://doi.org/10.7289/V5D21VHZ)
precipitation records. Station IDs link to NOAA's site metadata. The files
also contain observations outside this experiment, and NOAA can update
the archive. Each SHA-256 is over the original 1980–2024 `PRCP` records
in source order with a single LF after each, including the last.
A mismatch stops the calculation.

| Site and ID | SHA-256 of selected monthly records |
|---|---|
| Miami [USW00012839](https://www.ncei.noaa.gov/cdo-web/datasets/GHCND/stations/GHCND%3AUSW00012839/detail) | `6f9cbf1aed864566489ec97fcfe7253fc926fcbb76c846c613e2452c2f474825` |
| Palm Beach area [USW00012844](https://www.ncei.noaa.gov/cdo-web/datasets/GHCND/stations/GHCND%3AUSW00012844/detail) | `1f618620b95dd0823be22d8ac34c311580ab06e17391df7f6d6a37acabf006bd` |

The [NOAA format specification](https://www.ncei.noaa.gov/pub/data/ghcn/daily/readme.txt)
gives precipitation in tenths of a millimetre. Require nonnegative
values, a blank quality flag and either blank measurement flag or trace.
Trace precipitation is coded as zero. Among valid calendar dates the only
missing or rejected value is 7 August 2009 at the Palm Beach station.
Dropping that whole year avoids assigning zero to an unobserved day or
splitting a seasonal balance. Use all **16,072 paired days** from the 29
complete training years 1980–2008 and 15 later years 2010–2024. This is a
chronological replay with fixed scenarios, without random day shuffling.

## Hypothetical program

Every conversion to spending, every financing term and every stress
weight below is an assumption. No financial amounts, insurance claims,
flood losses or operational declarations were observed.

* A day's obligation in example currency units is
  $0.2\sum_s\min(100,\max(0,r_s-55))$, with $r_s$ the site's recorded
  precipitation in mm. Pay at the close of that observation day. One
  site can generate a maximum daily obligation of 20. A day counts as a
  separate occurrence even if two wet days belong to one storm.
* The line opens seven days after the first day either station records at
  least 90 mm. If this never happens, it remains inaccessible that year.
  Borrowing draws only what is needed when needed. No interim repayment
  or refinancing is allowed. Each year starts independently on day zero
  and all balances mature on day 410, allowing time for late December
  events to settle. Overlap between consecutive settlement tails is
  excluded from this experiment.
* The annual reserve and credit caps are both 55. Setup cost is premium
  plus 0.08 times the reserve and 0.02 times the credit commitment.
  It may not exceed 16. All borrowing costs 0.03 per unit drawn plus
  0.0002 per unit-day. Emergency borrowing adds 0.24 per unit and
  0.0003 per unit-day, with no hard cap in this illustration. The
  [method guide](README.md) defines the accounting and the optimization.
* The index uses **Miami only**. Each day indicates a payout rising
  linearly from 0 at 85 mm to 20 at 160 mm, clipped below and above.
  Rain elsewhere can therefore incur obligations without triggering any
  payment. In packages 2 and 3, any capacity used is automatically
  restored until the restoration allowance is exhausted. This costs 0.20
  per unit restored, due when the corresponding transfer settles.

| Package | Premium | Lag (days) | Initial limit | Restoration allowance |
|---|---:|---:|---:|---:|
| 0. No cover | 0 | — | 0 | 0 |
| 1. Single limit | 12 | 14 | 20 | 0 |
| 2. Restored limit | 12 | 14 | 20 | 20 |
| 3. Faster restoration package | 13 | 1 | 20 | 20 |

The faster package shortens the cash delay. Both restoration packages
restore capacity immediately on booking. Holding rate, commitment fee
and premiums are fixed quotes for illustration. They are unrelated to
the historical frequency of the simulated payments.

## Decision criteria

Give each training year initial probability $1/29$. Choose the reserve
and line once for each package and each of four criteria.

| Mode | Criterion | Allowed shifts |
|---|---|---|
| 0 | Historical mean | None |
| 1 | Historical upper-quarter mean | None |
| 2 | Worst upper-quarter mean | Transport budget 0.06, delay cost 0.20 |
| 3 | Same objective with easier delay stress | Transport budget 0.06, delay cost 0.02 |

In modes 2 and 3 each training history has a delayed copy with 21 extra
days to settle and 30 extra days before line access. The hazard sequence
stays intact. Moving probability to another year's history costs one
per unit mass. Moving to a delayed copy incurs the extra cost in the
table, including when switching years. For example, a budget of 0.06
can move 6% of the mass between years or delay 30% of it in mode 2.
The probabilities and costs describe a set of stress tests. The budget
has no fitted recurrence interpretation.

| Package | Mode 0 | Mode 1 | Mode 2 | Mode 3 |
|---|---:|---:|---:|---:|
| 0 | **58.998** | 90.365 | 101.098 | 101.098 |
| 1 | 60.814 | **89.226** | **96.565** | **97.318** |
| 2 | 61.931 | 90.395 | 98.189 | 98.932 |
| 3 | 63.289 | 93.301 | 101.693 | 102.833 |

Compare scores **within** columns because the criteria differ. Mode 2
for the single limit uses reserve 36.6 and credit 53.6. Its adverse
transport puts zero mass on delayed copies. Decreasing the delay cost to
0.02 gives an adverse allocation with about 5.31% of the total mass on
delayed copies and raises the score to 97.318 without changing capacity.
Adverse allocations need not be unique.

## Later years, with each mode 2 plan held fixed

Replay the original timing assumptions, with no adverse reweighting.
For 15 equal-weight years the upper-quarter mean takes the highest three
annual costs and three quarters of the fourth, divided by 3.75.

| Package | Reserve | Line | Mean cost | Upper-quarter mean | Years with emergency draws | Mean emergency amount |
|---|---:|---:|---:|---:|---:|---:|
| 0 | 55.00 | 55.00 | 60.491 | 102.279 | 0 | 0.000 |
| 1 | 36.60 | 53.60 | 60.530 | 93.497 | 2 | 0.717 |
| 2 | 36.25 | 55.00 | 59.530 | 86.935 | 2 | 0.764 |
| 3 | 23.75 | 55.00 | 61.499 | 89.871 | 8 | 5.298 |

**The tradeoffs differ by year.** In 2017 the single limit paid 20 and
curtailed another 19.413 units of indicated payout. The restored limit
paid 39.413 for a restoration charge of 4. Conversely, the extra premium
for faster transfers in package 3 restricts the affordable reserve under
the same setup cap. Eight years still require emergency draws. This
comparison changes both the cash lag and the chosen capacity. It cannot
isolate a causal effect of speed. For a timing-only comparison, hold the
capacity and premium fixed as in the [synthetic test](tests/check_liquidity.cpp).

**A shortfall before access.** The single-limit design in 2020 makes
the timing problem visible.

| May day | Miami (mm) | Palm Beach (mm) | Obligation | Cumulative |
|---|---:|---:|---:|---:|
| 24 | 97.3 | 44.7 | 8.46 | 8.46 |
| 25 | 87.4 | 112.8 | 18.04 | 26.50 |
| 26 | 188.0 | 7.4 | 20.00 | 46.50 |

The 36.6 reserve runs out on May 26. The line opens May 31, with receipts
of 3.28, 0.64 and 16.08 arriving June 7–9. The 9.9 emergency draw stays
outstanding. By the end of the year total modeled needs reach 76.3.
Although reserve plus credit alone exceed this annual figure, access
timing matters. The 9.9 draw generates 2,613.6 emergency unit-days.

## Verification and limitations

The [C++ experiment](examples/rainfall.cpp) and Python checks each convert
the station records to needs and trigger amounts. The Python implementation
caps cumulative claims, shifts the cash series and applies running maxima
to the full daily arrays. It checks all 44 annual ledgers for each design.
A separate sparse HiGHS program optimizes borrowing balances at each
clearing date with monotonicity, access and cash constraints, retaining
all transport routes. A second program fixes the C++ design and maximizes
tail cost over feasible transports. The script checks the mass, budget,
dual bound and both objective values for all 16 designs.

The observed records are station measurements on their reporting days.
The program treats paired dates as aligned and immediately observable.
Actual observation intervals, reporting lags, catchment coverage, local
drainage and exposure can all differ. Rainfall at two points cannot
represent every neighborhood. The later years are a short retrospective
check on these rules. The fitted uncertainty set need not contain future
conditions. No causal effect, climate forecast, public budget estimate or
real financing recommendation follows from the example.
