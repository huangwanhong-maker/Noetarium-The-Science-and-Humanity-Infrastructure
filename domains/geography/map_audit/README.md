# How much land changed, and how much did the map get right?

A change map can label almost all land correctly yet miss much of a rare
transition. In the [USGS NLCD example](nlcd.md), binary forest-loss
agreement was **99.26%**. Among pixels in the primary reference loss
class, an estimated **55.74%** were also mapped as loss. The difference
matters when the intended use is tracking disturbance.

Use the C++20 target `geography::map_audit` for a probability sample of
pixels interpreted at two dates. The sampling strata can differ from the
map classes, reference classes and reporting categories. The simpler
[remote sensing estimator](../remote_sensing/README.md) accepts a single
count table with one stratum per mapped class. For carbon stock measurements
see [permanent forest plots](../../ecology/forest/analysis/).

| Question | Header in `geography/map_audit/` |
|---|---|
| How should a nested audit or a calibrated reference model affect uncertainty? | [`survey.hpp`](include/geography/map_audit/survey.hpp) |
| What are gross and net area changes, accuracy and alternate-label sensitivity? | [`assessment.hpp`](include/geography/map_audit/assessment.hpp) |
| How large could an event be if some strata have no observed hits? | [`confidence.hpp`](include/geography/map_audit/confidence.hpp) |

## A paired calculation

```cpp
#include <geography/map_audit/confidence.hpp>
#include <iostream>

int main() {
  using namespace geography::map_audit;
  // Two strata. Area is given in hectares per pixel. The second is a census.
  Survey s(2, {
    {6, 2., {
      {9,  {0,1}, {{{0,1}, 1.}}},
      {10, {0,0}, {{{1,0}, 1.}, {{1,1}, 0.}}},
      {11, {0,1}, {{{1,1}, 1.}}}
    }},
    {2, 4., {
      {12, {0,0}, {{{0,1}, 1.}}},
      {13, {1,1}, {{{1,1}, 1.}}}
    }}
  });
  const auto forest = [](std::size_t k) { return k == 1; };
  const auto gain = [](Transition x) { return x.before == 0 && x.after == 1; };
  const auto f = flow(s, forest);
  std::cout << f.opening.value << ' ' << f.closing.value << ' '
            << f.gross.value << ' ' << f.net.value << ' ' << f.net.se() << '\n';
  const auto a = accuracy(s, gain);
  if (a.producer.result)
    std::cout << a.producer.result->value << ' ' << a.producer.result->se() << '\n';
  auto bound = sensitivity(s, [](Transition, Transition r) {
    return double(r.after) - double(r.before);
  });
  std::cout << bound.lower << ' ' << bound.upper << '\n';
}
```

The estimated opening and closing forest areas are 12 and 16 ha.
Gain is 8 ha and loss is 4 ha. Gross change is 12 ha, net change is
4 ha and its sampling standard error is $\sqrt{24}$ ha. The estimated
covariance between gain and loss is −4 ha², so the two estimates cannot be
combined as independent measurements. Gain producer's accuracy is 0.5 with
linearized standard error 0.176777. The alternative interpretation at
pixel 10 moves the estimated net change from 4 to 8 ha.

## Frame and response design

* Partition the target into disjoint strata. In stratum $h$, sample $n_h$
  of $N_h$ pixels by simple random sampling without replacement, independently
  across strata. Each pixel there has the same area $a_h$. Stratum area is
  $A_h=N_h a_h$. Input order identifies the stratum. Use a global unique ID
  for every sampled pixel. A stratum needs at least two labels unless it is
  a singleton census.
* Use the same footprint and aligned grid on both dates. Supply
  `Transition{before, after}` with zero-based codes in the common legend.
  Every `Pixel` has the mapped pair and at least one reference pair.
  A candidate must describe both dates together. Two alternatives of
  *stable forest* and *stable nonforest* provide no evidence for a gain or
  loss. Independent draws of the two dates would invent changes.
* Each `Label` carries a probability. The first interpretation is the
  primary one. Without probability calibration, assign 1 to the primary
  label and 0 to the other plausible pairs. Sensitivity analysis uses
  **every** candidate, including zero-weight alternatives. Reserve
  `Method::model` for a defensible probability assignment or explicitly
  labeled scenarios. Probabilities must be nonnegative and sum to one.
* Align interpretations to the assessment support and collect them blind
  to map outputs. Every reported estimate concerns only the sampling frame.
  Do not omit clouds, inaccessible sites or unclassified map cells from a
  wider target without a sampling and nonresponse design. Clustered plots,
  systematic transects, temporal panel turnover, unequal probabilities
  within strata and opportunistic alerts require different estimators.

These choices follow the [land-change assessment practices of Olofsson
et al.](https://doi.org/10.1016/j.rse.2014.02.015) and [Stehman's treatment
of strata that differ from map classes](https://doi.org/10.1080/01431161.2014.930207).
The [2025 CEOS land-cover validation protocol](https://lpvs.gsfc.nasa.gov/PDF/CEOS_WGCV_LPV_Land_Cover_protocol_Sept2025_V1.pdf)
addresses response quality and the choice of sampling frame. For global
products, [Tyukavina et al. (2025)](https://www.sciencedirect.com/science/article/pii/S003442572500118X)
discuss how projection and storage choices affect probability sampling.
For example, a longitude–latitude grid has smaller cells near the poles.
Treating every cell as having the same area then overweights high latitudes.
Use an equal-area frame or strata of equal-area units, preserving the
actual selection design. Reprojecting an existing sample cannot by itself
recover the required inclusion probabilities.

## Totals, covariance and accuracy

For a per-pixel vector $Y$, the primary design estimates its area total and
sampling covariance by

$$
\widehat T=\sum_h A_h\bar Y_h,\qquad
\widehat V=\sum_h A_h^2(1/n_h-1/N_h) S_{Y,h},
$$

where $S_{Y,h}$ is the sample covariance with divisor $n_h-1$.
A census contributes zero sampling variance.

* `transitions(s)` returns a `Joint` with $k^2$ reference transition areas.
  Element `i*k+j` is the area in class `i` originally and `j` at the end.
  The total is fixed. Covariance is correspondingly singular. Its dense
  storage grows as $k^4$. For a large legend use `flow` or a specific
  `estimate` callback.
* `flow(s, belongs)` groups classes into a target such as upland forest.
  Conversions between two target subtypes count as persistence. Its
  `areas` vector is ordered as neither, gain, loss, persistence.
  `gross` is gain plus loss. `net` is gain minus loss, equal to closing
  area minus opening area. The estimand concerns two endpoints and misses
  any intervening turnover that reversed before the second date.
* `accuracy(s, event)` forms a binary confusion table in map-row order
  $TN,FN,FP,TP$. `overall` is $(TP+TN)/A$ for total area $A$.
  User's accuracy $TP/(TP+FP)$ measures agreement among mapped positives.
  Producer's accuracy $TP/(TP+FN)$ measures recovery of reference positives.
  Both denominators are estimated from the same sample, which is essential
  when strata and reporting themes differ. `mapped` is a design estimate
  of the map area. An independent wall-to-wall pixel count may additionally
  be known. `bias` is estimated map area minus reference area.
* `estimate(s, d, score, method)` calls `score(mapped, reference, values)`
  on each required interpretation. The span `values` starts with `d` zeros.
  Write unit-area contributions such as class indicators or loss per
  hectare. Keep scores deterministic. `Joint::contrast(c)` gives $c^T\widehat T$
  and variance $c^T\widehat Vc$. For a ratio
  $R=(a^T\widehat T)/(b^T\widehat T)$, `ratio(a,b)` propagates the joint
  covariance with gradient $(a-Rb)/(b^T\widehat T)$. This is a first-order
  uncertainty calculation for a generally biased ratio estimator.
  A nonpositive denominator leaves `result` absent. Inspect the denominator
  and its SE even when a result is present.
* `diagnose(s, event)` takes a two-argument event on the map and primary
  reference. It reports each stratum's sample size, raw hits, expanded
  area and contribution to sampling variance. For example, let the event
  identify reference losses missed by the map. Even a single missed loss
  in a very large low-intensity stratum can dominate uncertainty.
  [Olofsson et al.](https://www.sciencedirect.com/science/article/abs/pii/S0034425719305115)
  address this problem for omitted changes.

## Three different treatments of reference uncertainty

### 1. Candidate sets

`sensitivity(s, score)` gives the sharp range of a scalar expanded total
when each sampled pixel can take any one of its admissible **pairs**.
Use the actual target score. Subtracting two independently bounded area
totals would usually permit mutually inconsistent endpoint assignments.
For a linear total, take the minimum and maximum score per pixel, multiply
by the positive expansion weight $A_h/n_h$ and sum.

`sensitivity_accuracy(s, event)` also handles ratios. Mapped positives
and negatives are disjoint, so one can minimize true positives and maximize
false negatives simultaneously to minimize producer's accuracy, and reverse
both choices to maximize it. `defined` contains the range for assignments
with positive denominators. `zero_possible` flags whether some assignments
make the ratio undefined. These are ranges conditional on the sample and
the supplied candidates. They measure interpretation sensitivity without
sampling uncertainty. Each endpoint is optimized for **one** quantity.
Separate endpoints need not describe the same map of truth.

### 2. Calibrated conditional label distributions

Suppose a fixed set of information exists for each population pixel.
Given that information, let $\mu_i$ and $B_i$ be the conditional mean and
covariance of its score, computed from externally calibrated probabilities
on joint labels. Suppose residual label errors are independent across
pixels and independent of sample selection. `Method::model` uses $\mu_i$
for the total and design covariance. This covariance alone addresses the
total of conditional expectations.

To predict the *realized* finite-population total, the residual sum over
the entire population contributes $\sum_h a_h^2\sum_{i\in h} B_i$.
Its design-unbiased estimate is

$$
\widehat V_{\rm pred}=\sum_h a_h^2\frac{N_h}{n_h}\sum_{i\in s_h} B_i .
$$

This is `prediction`. Its sum with `sampling` estimates the mean squared
prediction error averaged over the assumed label process and sampling
design. A census still has label uncertainty. Squaring the expansion
weights on $B_i$ would target the conditional variability of randomly
imputing the **sampled** labels and expanding them, a different quantity.
The formula excludes uncertainty in probability calibration and correlated
interpreter, geolocation and image-source errors. Do not assume independence
when one reviewer or one image can shift a whole region. See [work on
interpreter variability](https://www.sciencedirect.com/science/article/pii/S0034425721005265)
and the [2026 Forestry study on harvest interpretation](https://doi.org/10.1093/forestry/cpaf077).
The latter used six interpreters per sampled unit in Japan and a
measurement model to study the variance contribution of interpretation.
Repeated readings let investigators examine systematic differences
between observers. A pair of plausible labels supplied by one observer
cannot establish the same variance components.

### 3. Random audit of the first-phase labels

`Method::audited` uses an additional reference in `Pixel::audit` for a
simple random subsample of $m_h$ units **within each first-phase sample**.
Use a fixed cheap score $X$ at all $n_h$ pixels, obtained by averaging the
candidate scores with the supplied weights. A point mass gives a hard cheap
label. The audit score $Y$ can overturn every candidate. Under this nested
design, use at least two audits per stratum except a singleton census.

```cpp
#include <geography/map_audit/assessment.hpp>
#include <iostream>

int main() {
  using namespace geography::map_audit;
  Survey survey(2, {{12, 1., {
      {1, {0,1}, {{{0,1},1.}}, Transition{0,1}},
      {2, {0,0}, {{{0,0},1.}}, Transition{0,1}},
      {3, {1,1}, {{{1,1},1.}}},
      {4, {1,0}, {{{1,0},1.}}}
  }}});
  const auto f = flow(survey, [](std::size_t k){ return k == 1; }, Method::audited);
  std::cout << f.gain.value << ' ' << f.gain.sampling << ' '
            << f.gain.review << ' ' << f.gain.se() << '\n';
}
```

Four first-phase pixels include one gain. Two audits reveal one more.
The cheap expansion of 3 ha is corrected by 6 ha. Both reviewed labels
show gain, so the estimated first component of its variance is zero.
The review component is 18 ha² and the combined SE is 4.24264 ha.
A two-pixel audit is deliberately small to show the arithmetic.

With $\Delta=Y-X$, the estimator and variance per stratum are

$$
\widehat T_h=A_h(\bar X_n+\bar\Delta_m),\qquad
\widehat V_h=A_h^2[(1/n-1/N) S_{Y,m}+(1/m-1/n)S_{\Delta,m}].
$$

Conditionally on phase one the estimator has mean $A_h\bar Y_n$.
The reviewed sample is marginally simple random in the original population.
Thus both covariance terms use the **reviewed** pixels with divisor $m-1$.
The second term, `review`, vanishes at $m=n$. The cheap score may be
predictively poor or biased. Design validity requires the random review
and a fixed scoring rule. Selecting only disputed cases or fitting a
classifier on the same audits breaks that argument. Audit errors themselves
are outside the design variance.

A difference estimator can give negative cells. `feasible` on `Flow` and
`Accuracy` flags them. The implementation preserves the signed estimates
and their accounting identities. Avoid interpreting out-of-range ratios as
probabilities. Revisit the sample size and the auxiliary reference first.

## Rare events and simultaneous confidence

For $x$ observed positives in a simple random sample of $n$ from $N$, the
sampling law given $K$ population positives is hypergeometric. At level
$1-\alpha$, `count_interval` returns the smallest $K$ with
$\Pr_K(X\ge x)\ge\alpha/2$ and largest $K$ with
$\Pr_K(X\le x)\ge\alpha/2$. Supply `Counts{x,x}` for a hard observation.
If the observed count lies in `Counts{lo,hi}`, monotonicity permits the
lower endpoint at `lo` and upper at `hi`. The algorithm searches integer
counts and sums tail probabilities by recurrence from the mode.
It gives ties a small outward floating-point tolerance. The computation
targets large frames with modest samples. In the worst case each tail
evaluation traverses the whole sample support.
Coverage is conservative because counts are discrete. For no observed
events in 100 sampled pixels of a large stratum the upper fraction is
still about 3.62%, while the usual sample variance is zero.

`area_interval(s, event, evidence, level)` takes a binary event on map and
reference. It apportions the error probability across strata by Bonferroni
and sums area-weighted bounds. `accuracy_interval` simultaneously bounds
the three confusion totals TP, FP and FN across all strata before projecting
onto both ratios. Such intervals can be very wide. They cover one specified
area or one pair of accuracy measures, without adjustment for further
exploratory comparisons. The default coverage is 95%.

* `Evidence::primary` treats the first reference pair as fixed.
* `Evidence::admissible` counts all-candidate and any-candidate hits.
  Its coverage argument requires every true label to lie in its candidate set.
* `Evidence::audits_only` uses the marginally simple random reviewed sample
  without the auxiliary correction. This yields a separate finite-sample
  check on the nested design.

See [the NLCD worked case and reproduction commands](nlcd.md) for
independent checks on a multi-billion-pixel population.
