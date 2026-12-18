# How widespread is compound heat and dryness?

A patch that covers one basin can be much smaller than the area affected across
several regions at once. In the [NOAA example](#contiguous-us-observations),
**32.99%** of the mapped area met the monthly definition in July 2021. The
largest connected patch covered **27.89%**. A third quantity, the distinct
area touched by an event over its lifetime, captures the reach of a moving
or branching event.

The C++20 target `climate::footprints` works on regions of unequal size linked
by an undirected adjacency graph. For example, it can measure how often many
parts of a water supply network would face a similar meteorological stress at
the same time. A water shortage also depends on storage, withdrawals, transfers
and runoff. See [hydrology](../../hydrology/) for those processes.

| Question | Header in `climate/footprints/` |
|---|---|
| Was this month unusually hot after low precipitation here? | [`monthly.hpp`](include/climate/footprints/monthly.hpp) |
| Which regions form patches? When do they split, merge or disappear? | [`tracking.hpp`](include/climate/footprints/tracking.hpp) |
| How much does simultaneous extent depend on correlations among hazards and sites? | [`dependence.hpp`](include/climate/footprints/dependence.hpp) |
| Does knowing where it was dry help predict the next compound footprint? | [`outlook.hpp`](include/climate/footprints/outlook.hpp) |

## Track an event

```cpp
#include <climate/footprints/tracking.hpp>
#include <iostream>
#include <vector>

int main() {
  using namespace climate::footprints;
  const Network basins({1, 2, 4}, {{0, 1}, {1, 2}});
  const Signal on{1, 2}, off{-1, 1};
  const std::vector<Signal> field{
    on, on,  on,
    on, off, on,
    on, on,  on
  };
  const auto result = track(basins, field);
  const auto& e = result.events.at(0);
  std::cout << e.splits << ' ' << e.mergers << ' ' << e.peak << ' '
            << e.volume << ' ' << e.union_weight << '\n';
}
```

The output is `1 1 7 19 7`. A single initial patch splits into two, then
rejoins. At the middle time the *two* branches together weigh 5 and the
larger branch weighs 4. Over all three times the event covers 19 weight-months
and touches 7 distinct units of weight. Both endpoints coincide with
observation boundaries, so the observed duration could be incomplete.

### Signal and coverage

Use `Weather(first_year, sites, values)` to supply consecutive complete calendar
years, January first. Flatten by month and then by site in a fixed order.
Each `Observation{tx, pr}` holds the monthly mean daily maximum temperature
in °C and the monthly precipitation total in mm. Retain gaps as NaNs.
`Reference` estimates a separate threshold for each location and **target**
calendar month. Its two signed margins are

$$
H_{it}=T_{it}-Q_{p_h}(T_{i,m}),\qquad
D_{it}=Q_{p_d}(R_{i,m})-R_{it},\qquad
R_{it}=\sum_{j=0}^{w-1}P_{i,t-\ell-j}.
$$

Here $m$ indexes the calendar month of $t$. Each quantile uses target months in
the reference years, with earlier observations allowed to complete the initial
precipitation history. Morning or afternoon maxima cannot be recovered from
monthly averages. The default `Rule{.8,.2,3,1,25}` uses three complete months
ending one month before the heat measurement. Setting `lag` to zero includes
the target month. A missing precipitation observation invalidates every sum
containing it. The minimum reference count applies separately to each
variable, month and site. The coverage counts and cuts are available from
`Reference::at(month, site)`. Quantiles use [Tyche's type 8 estimator](../../../foundations/tyche/descriptive/include/tyche/descriptive/summary.hpp).

A cell is active if both margins are strictly positive. `classify` treats
differences within 32 machine epsilons times the larger of one and the two
input magnitudes as ties. A zero precipitation threshold can make a lower
tail empty. Examine ties and the local dry-season climatology. This is a
monthly hot and low-precipitation indicator. For daily heat spells use
[extremes](../extremes/). For SPI, reference evapotranspiration or a
climatic water balance see [drought](../drought/).

The sign of a single known nonpositive margin rules out concurrence even
if the other is missing. Otherwise an unresolved margin leaves the cell
uncertain. `track` runs the monthly connectivity analysis with those cells
excluded and included to give bounds on both the unfiltered total
(`active` through `active + uncertain`) and largest patch
(`largest` through `possible_largest`). Always divide totals by the same
network weight. These are completion bounds conditional on the fitted
thresholds. The number of events, the identity of a branch and its duration
can change in either direction when a missing bridge is filled.

### Connectivity and units

Use positive site weights, such as polygon areas in km². Pass each edge once.
If weights are populations, outputs describe the assigned population in
affected regions. Equal station weights give a fraction of stations. Regional
averages and station values alone cannot locate an extreme within a region.

1. At each month, connect active adjacent sites. `Linking::minimum_patch`
   filters small components before any temporal linking. `Extent::kept`
   reports the surviving mass.
2. Link two surviving patches $A,B$ in consecutive months when shared mass
   $w(A\cap B)>0$ reaches `minimum_shared` and
   $w(A\cap B)/\min(w(A),w(B))$ reaches `fraction`. The default keeps any
   positive overlap. Simple motion to entirely different sites breaks the
   event even if the new sites are neighbors. Include every intervening
   month, or track disjoint seasons separately.
3. Each weak component of this directed graph is an event. `splits` and
   `mergers` count patches with multiple outgoing and incoming links,
   respectively. Distant branches can belong to a common event via an
   earlier or later bridge. A chain of short overlaps can also join unrelated
   episodes. Inspect the links and repeat with different cutoffs.

Times are zero-based offsets from the first input month. `labels` holds the
patch ID per cell, or `none`. Each `Patch` has an `event` ID. First and last
months are inclusive. A peak sums all same-event branches at a given time.
`left_edge` and `right_edge` flag possible temporal censoring.
`touches_unknown` flags a spatial neighbor in the same month or the same
site in an adjacent month with uncertain status. It is a local warning.

`volume` sums active retained weight over time. `heat` and `deficit` sum
positive margins times weight across that event, e.g. °C km² months and
mm km² months. Overlapping precipitation windows share rain measurements,
so the latter cannot be converted to a cumulative volume of missing water.
Both are measured relative to local thresholds. These quantities carry
no implicit damage or health function.

The method draws on [twentieth-century US drought histories](https://journals.ametsoc.org/view/journals/hydr/6/6/jhm450_1.xml)
and [Lloyd-Hughes's space-time characterization](https://doi.org/10.1002/joc.2280).
For current applications see the [global 1980–2024 drought event catalogue](https://doi.org/10.1038/s41597-026-07750-x)
and [connected-component tracking of drought and heat in Northeast China](https://doi.org/10.1002/joc.70642).
Comparing event counts across studies requires harmonizing the drought metric,
time step, adjacency and overlap rules.

## Which dependence matters?

```cpp
#include <climate/footprints/outlook.hpp>
#include <array>
#include <iostream>
#include <vector>

int main() {
  using namespace climate::footprints;
  const Network coast({1, 3}, {{0, 1}});
  std::vector<Observation> observations;
  for (int y = 0; y < 65; ++y)
    for (int m = 1; m <= 12; ++m)
      for (int i = 0; i < 2; ++i) {
        const double tx = 20. + m + (y + i) % 5;
        const double pr = 10. + 4 * ((y + 2 * i + 1) % 5);
        observations.push_back({tx, pr});
      }
  const Weather x(1960, coast.size(), observations);
  const Reference ref(x, 1961, 1990);
  const auto signals = ref.classify(x);
  const auto test = validate(coast, signals, std::array{6u,7u,8u},
                             1991, 2010, 2011, 2024, .25);
  const auto& june = test.fitted[0];
  std::cout << test.cases.size() << ' ' << june.paired.mean() << ' '
            << june.crossed.mean() << '\n';
  const Archive archive(coast, ref, x, 1991, 2010);
  const auto prediction = archive.predict(x, 2019, 7);
  std::cout << prediction.dry_share << ' ' << prediction.law.mean() << '\n';
}
```

`scenarios` builds three empirical distributions of the active **share** of
total weight for one calendar month. Each uses the same measured training
fields. This comparison concerns raw simultaneous extent, independent of
the patch filtering and linkage choices.

| Model | Draw | What it preserves |
|---|---|---|
| `paired` | One year for both fields | All observed within-month relationships across sites and variables |
| `crossed` | Independent years for heat and dryness, including the diagonal | Each variable's entire spatial field, with the association between variables removed |
| `separate` | Independent Bernoulli indicator per site with its own training frequency | The local compound probability and therefore the paired mean share |

The crossed law uses all $N^2$ pairs with replacement for $N$ years.
The separate law has exact mean $\sum w_i p_i$ and variance
$\sum w_i^2 p_i(1-p_i)$ for normalized weights. The difference between
paired and separate variances measures the weighted cross-covariance
contribution. A large difference can arise from common trends as well
as common weather systems. See [research on spatially synchronized dry and
hot events](https://doi.org/10.1038/s43247-026-03203-w).

### Bounded area discretization

The independent-site distribution is expensive to enumerate exactly.
`independent` assigns $B$ units of area to the sites by largest remainders,
preserving the total. Write $u_i$ for the integer units. The coefficient of
$z^k$ in $\prod_i(1-p_i+p_i z^{u_i})$ gives the probability of share
$k/B$. In-place updates need $O(B)$ storage and $O(Bn)$ work for $n$ sites.
The crossed comparison needs $O(N^2 n)$ work and stores $N^2$ atoms.

Use the same Bernoulli draw before and after rounding. For **every** outcome,
the discrepancy in share is at most
$\delta=\frac12\sum_i|u_i/B-w_i|$, since positive and negative weight
errors balance. `at_least(q)` brackets the true exceedance probability
using the rounded law at $q+\delta$ and $q-\delta$. The Brier bounds follow
by monotonicity at a fixed observed outcome. The continuous ranked probability
score (CRPS) changes by at most $2\delta$ from its expected absolute difference
representation. These bounds cover discretization, subject to arithmetic
precision. Increase `bins` if a relevant probability mass lies close to the
decision threshold or small sites were rounded to zero.

### Verification in later years

`validate` fits a separate map distribution for each selected calendar month.
Use thresholds fixed before the test period. Signals can be supplied directly,
so the function can check the training and validation year ordering but
cannot check the origin of supplied cutoffs. It requires complete training
margins and resolved test states. Each case gives a probability of reaching
the chosen share threshold, Brier loss $(p-o)^2$, and CRPS
$\int_0^1(F(x)-\mathbf 1\{x\ge y\})^2\,dx$. Both losses are smaller for better
predictions. For background see [Gneiting and Raftery](https://sites.stat.washington.edu/raftery/Research/PDF/Gneiting2007jasa.pdf)
and [Pic et al. on transformed forecast scores](https://doi.org/10.5194/ascmo-11-23-2025).
These scores assess the distribution of footprint size. Forecasts with
entirely different spatial placements can share that distribution.

`differences` averages paired-minus-alternative losses within each test year.
`circular_interval` resamples consecutive blocks of years, wrapping across
the ends, then returns a percentile interval for the mean. Keep complete
seasonal and spatial fields together. The [circular block bootstrap](https://www.econ.uzh.ch/dam/jcr%3Affffffff-935a-b0d6-ffff-ffffa286d4d1/etca.pdf)
relies on approximately stationary errors and a block length sufficient for
serial dependence. It does not include training uncertainty, reference
threshold uncertainty, observation revisions or the discretization bound.
Check other block lengths and time splits before relying on its coverage.

### Forecast with the dry map known

The second C++ example prints `42 0.05 0.04` followed by `0.25 0.15`.
In that constructed record the analogues see that only the smaller
region was dry, so the affected share cannot exceed one quarter.

`Archive` freezes a post-reference training period. `predict` reads only
precipitation ending before the target month. It rejects zero lag, any
training temperature later than the end of that precipitation window,
missing input maps and incompatible site counts. Provide matching site
order and precipitation units. A January target with lag one can be issued
from a panel ending in the preceding December.

Call the known dry set $D$ and each training year's corresponding dry and hot
sets $D_j$ and $H_j$. Every ensemble member is $w(D\cap H_j)/w(\Omega)$.
The historical hot maps stay intact while the dry mask is observed. Uniform
weights isolate the effect of knowing this mask. For a weighted ensemble define

$$
s_j=\frac{2w(D\cap D_j)}{w(D)+w(D_j)},\qquad
p_j=\frac{\exp(\beta s_j)}{\sum_k\exp(\beta s_k)} .
$$

The weighted Dice similarity is one for two empty masks. If the observed
mask is empty, the event share must be zero. `Kernel{10,10}` uses $\beta$
up to ten, reducing it by bisection as needed to keep
$1/\sum p_j^2\ge10$. Use `Kernel{0,1}` for uniform weights. The effective
count controls concentration, without correcting for serial dependence
or ensuring the target resembles anything in the archive. `members`
exposes each year, similarity, predicted share and probability for inspection.

This is an empirical application of the [analogue ensemble idea](https://journals.ametsoc.org/view/journals/mwre/141/10/mwr-d-12-00281.1.xml).
The overlap and concentration choices are specific to this example.
[Research on lagged soil moisture](https://doi.org/10.1029/2025GL115811)
motivates testing antecedent information. Precipitation alone cannot
identify soil moisture, land-atmosphere feedback or its direction.
[Multi-annual predictions of hot and dry extremes](https://doi.org/10.5194/esd-16-2225-2025)
use initialized climate models to address different lead times.

## Contiguous US observations

The example reads the **344 contiguous-US climate divisions** from Vose et al.
(2014), [NOAA Monthly U.S. Climate Divisional Database](https://doi.org/10.7289/V5M32STR),
monthly precipitation and maximum temperature, 1940–2024, release 2026-12-07,
accessed 2026-12-19. These are [area averages of gridded station estimates](https://www.ncei.noaa.gov/monitoring-content/monitoring-references/docs/vose-et-al-2014.pdf).
The [NOAA file specification](https://www.ncei.noaa.gov/monitoring-content/data/us/climdiv/monthly/current/divisional-readme.txt)
defines the four-digit division IDs and the Fahrenheit and inch fields.
The reader rejects duplicate years, incomplete support and missing codes,
then converts units. The polygon file supplies the matching `CLIMDIV` IDs.

* Areas come from NAD83 / Conus Albers, EPSG 5070. Repairing a self-intersection
  in division 0204 changed its computed area by less than $0.001$ m². The
  polygons sum to **7,791,684 km²**. Fractions refer to that support.
* Boundaries sharing at least 1 km yield 835 edges and five connected
  components. Water gaps, small boundary discrepancies and the threshold
  can separate neighboring divisions. This measures shared geometry,
  with no transport or atmospheric flow model.
* The 1940 observations provide initial history. Fixed local calendar-month
  cuts from 1941–1970 use the 80th and 20th percentiles, with all 30
  observations required. The main definition pairs above-threshold heat
  with below-threshold total precipitation in the **preceding three months**.
  These illustrative historical cuts can become easier or harder to cross
  as climate changes. They are separate from modern climate normals.
* The comparison fits analogues in 1971–2000 and scores every June, July
  and August in 2001–2024. The event catalogue includes **all months** in
  the latter years. Filtering requires a 10,000 km² patch and an overlap
  of at least 20% of the smaller patch in consecutive months. The share
  threshold of 15% used for scoring is a separate illustrative decision
  quantity. It applies to the entire unfiltered network.

### Observed extent and event evolution

The main definition produced 1,297 retained patches, 526 links and 781 events
with 40 splits and 48 mergers. Removing both minimum size and relative overlap
requirements gave 875 events. The same three events led by space-time volume
under both rules.

| Period | Peak month | Peak km² | km² months | Distinct km² | Splits | Mergers |
|---|---|---:|---:|---:|---:|---:|
| Mar–Nov 2011 | Aug 2011 | 1,874,371 | 8,674,082 | 2,059,118 | 2 | 4 |
| Mar–Sep 2012 | Jul 2012 | 2,367,820 | 8,379,521 | 3,955,780 | 5 | 7 |
| Mar–Oct 2021 | Jul 2021 | 2,570,590 | 7,060,575 | 3,007,998 | 1 | 4 |

2012 reached more distinct places by area than 2011, while 2011 had greater
space-time volume. The largest simultaneous share was 32.99% in July 2021.
Moving the three-month precipitation window one month later to include current
rain changes the maximum to **42.44% in June 2021**. That alternative admits
concurrent effects and is unavailable as an antecedent predictor.

### Held-out distribution of simultaneous area

The training mean share for July was 6.64%. Crossing the years of the two
fields brought it to 4.04%. Independent sites preserved 6.64%, yet the
paired share variance was **19.16 times** the independent-site variance.
Across the 72 later summer months the observed mean share was 11.81% and
**22 of 72** reached at least 15%.

| Input available | Mean predicted probability of ≥15% | CRPS | Brier |
|---|---:|---:|---:|
| Intact historical field pairs | 10.00% | 0.06360 | 0.25759 |
| Independent heat and dry years | 3.96% | 0.07464 | 0.28266 |
| Independent sites | 0.00039% | 0.07085 | 0.30555 |
| Prior dry mask with uniformly weighted heat fields | 6.67% | 0.05928 | 0.21272 |
| Prior dry mask with similarity weighting | 9.05% | 0.05409 | 0.18317 |

At 50,000 bins the independent-site share discrepancy is at most 0.000886.
The mean predicted probability lies between 0.00032% and 0.00046% under
site-weight rounding. Its mean CRPS lies between 0.06908 and 0.07262.

In 20,000 circular bootstrap replicates using three-year blocks, the
intact-minus-crossed Brier difference was −0.0251 with a 95% percentile
interval of [−0.0459, −0.0060]. The intact-minus-separate difference was
−0.0480 [−0.0813, −0.0174]. For the conditioned models, the independent
Python resampling with 60,000 draws gave weighted-minus-uniform Brier
−0.0295 [−0.0497, −0.0110]. The corresponding CRPS difference was
−0.00519 [−0.00941, −0.00149]. Weighting retained 11.22 effective years
on average.

The better score of the weighted model reflects how it allocates probability
across months. **Every approach underpredicted the observed 30.56% frequency.**
The application is exploratory. We examined the historical field comparison
before adding the conditioned models. This single later period therefore
serves as an out-of-sample calculation, with no independent second evaluation
of model selection. NOAA's revised observations may differ from the data
available in real time. In particular a complete preceding month may be
released after the target month starts. A prospective application would need
archived data vintages, release dates, additional validation periods and
a comparison with operational forecasts.

## Reproduction

From the repository root with sibling foundations available, build the
offline checks and the optional case driver.

```sh
b=build/earth-next/climate-spatial
mkdir -p "$b/tmp"
export TMPDIR="$PWD/$b/tmp"
cmake -S domains/climate -B "$b/gcc" -DCMAKE_BUILD_TYPE=Release -DCLIMATE_CHECKS=ON
cmake --build "$b/gcc" --target check_climate_footprints example_climate_footprints
ctest --test-dir "$b/gcc" --output-on-failure -R '^check_climate_footprints$'
```

The [offline checks](tests/check_footprints.cpp) compare all 512 binary
patterns on a three-site, three-month lattice with transitive closure and
the independent distribution with exhaustive Bernoulli outcomes. They
also cover ties, gaps, edge censoring, timing conventions, future data
exclusion, the effective-size constraint and invalid inputs.

The opt-in [NOAA adapter and independent checks](examples/check_noaa.py)
used NumPy 2.1.3, SciPy 1.15.3, pyproj 3.7.2, pyshp 3.0.2.post1 and Shapely
2.1.2. Use Shapely 2.1 or newer for the coordinate transformation and
`curl` for opt-in downloads. To download approximately 45 MB of inputs
from the [NOAA directory](https://www.ncei.noaa.gov/monitoring-content/data/us/climdiv/monthly/current/),
run

```sh
OPENBLAS_NUM_THREADS=1 python3 domains/climate/footprints/examples/check_noaa.py \
  --cache "$b" --binary "$b/gcc/example_climate_footprints" --fetch
```

Omit `--fetch` to use only cached files. The adapter checks SHA-256 against
the three pinned hashes in the script. NOAA rotates its current directory.
If the pinned files have been replaced, supply the matching original
files locally for exact reproduction. For a new calculation, add
`--release YYYYMMDD` with the date shared by the new divisional files.
That option prints their digests without asserting equivalence to the
pinned release. The boundary ZIP remains pinned.

The [driver](examples/contiguous.cpp) receives only weights, edges and
converted observations. The Python reference derives calendar cutoffs from
sliding windows, obtains patch intersections through sparse incidence
matrix products and checks event membership for every cell. It compares
independent-site probabilities by FFT multiplication of generating
polynomials, CRPS by ordered absolute differences and analogue weights by
an independent scalar root finder. It also checks the bootstrap intervals
against a separate random stream with an endpoint tolerance of 0.12
reference bootstrap standard deviations.
