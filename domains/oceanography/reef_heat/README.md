# Heat exposure on reefs

Two different observations can agree closely on mean temperature and disagree on time spent above a threshold. `oceanography::reef_heat` works with daily satellite pixels, rounded cumulative products and paired underwater measurements. The [Palau study](palau.md) replays 22 pixels, hides a week of temperatures and tests a transfer model on later logger data.

## A reference and a threshold

For temperature $T_i$, warm-month reference $B$ and gate $g$, use

$$
a_i=(T_i-B)\mathbf 1\{T_i-B\ge g\},\qquad
D_t=\frac17\sum_{i=t-L+1}^{t} a_i.
$$

The default is 84 days and $g=1$ °C. At the gate the entire anomaly contributes. After cooling, earlier hot days remain in the rolling total until they expire. This is the convention used for the [NOAA Coral Reef Watch comparison](https://coralreefwatch.noaa.gov/product/5km/methodology.php). The physical reference is based on the climatologically warmest month. The current year's warmest observation would give a different index.

[stress.hpp](include/oceanography/reef_heat/stress.hpp) takes integer hundredths of a degree Celsius. Supply **one entry per calendar day**. A lower and upper bound represent a range of admissible temperatures. The following example places a one-day gap between six readings at the gate and allows that day to have any temperature from 29 to 32 °C. Shorten the window to one week for illustration.

```cpp
#include <oceanography/reef_heat/reconcile.hpp>
#include <array>
#include <iostream>
int main() {
  using namespace oceanography::reef_heat;
  std::vector<Range> t(7, {3100, 3100});
  t[3] = {2900, 3200};
  auto v = stress(t, {3000, 3000}, {7});
  std::cout << v[0].published.low << " " << v[0].published.high << "\n";
  std::array reports{Report{7, {100,100}}};
  auto answer = recover(t, 3000, reports, 3, {7});
  if (!answer) return 1;
  std::cout << answer->envelope.low << " " << answer->envelope.high << "\n";
}
```

The published dose could range from 0.86 to 1.14 °C-weeks. If it reads 1.00, the missing temperature must be between 31.00 and 31.03 °C. `Day::end` and `Report::end` are exclusive end indices. Index seven means the window finishes with the seventh reading. `accumulated` retains integer hundredths of degree-days before division by seven. `published` rounds to hundredths of degree-weeks. There are no half ties on this lattice.

## Recovering missing inputs

* `stress` uses a rolling sum with linear cost. With interval temperatures and one shared interval reference, the upper temperature and lower reference endpoints maximize all doses simultaneously. The opposite corner minimizes them. This assumes every such corner is feasible.
* `identify` takes known temperatures and a set of rounded reports. Heat is nonincreasing in the reference. Two binary searches give the exact interval of integer reference values meeting all constraints. An empty optional means incompatibility. A broad set can occur during a cool period. A unique effective reference need not be the original unrounded climatology.
* [`reconcile`](include/oceanography/reef_heat/reconcile.hpp) returns a complete temperature series matching **all** supplied reports for a fixed reference. `recover` gives minimum and maximum possible temperature on one day and a separate witness for each endpoint. Values between the two extrema may be impossible. Do not assemble a trajectory by taking a different witness for every day.

Let $S_k$ be accumulated integer heat before position $k$. A rounded weekly value in $[\ell,u]$ is equivalent to

$$
7\ell-3 \le S_k-S_{k-L}\le 7u+3.
$$

Subtract the known increments and retain a prefix variable only for each uncertain increment. A difference constraint $S_j-S_i\le b$ adds an edge from $i$ to $j$ with cost $b$. Starting all labels at zero, relax edges as in Bellman–Ford. A negative cycle rules out all assignments. Otherwise the final integer labels give a solution of the bounded difference constraints, up to a common translation.

The gap at the heat gate is essential. A temperature interval straddling the gate permits zero heat or an integer amount at least $g$. If the relaxed solution uses an intermediate amount, branch on these two cases and solve each with the additional edge constraints. Every possible witness belongs to one branch. [Lean proofs](../../../formal/lean/Noetarium/Mathematics/ThermalCertificates.lean) establish the rounding, gate, interval and negative-cycle arguments on integers. The search can be exponential. At most 512 days may have uncertain **heat contributions**. A per-call search budget defaults to 65,536 nodes. Budget exhaustion raises an exception. `recover` uses this budget separately at each feasibility query in two monotone searches.

## Satellite to logger transfer

[transfer.hpp](include/oceanography/reef_heat/transfer.hpp) uses ordinary floating-point Celsius and strictly increasing integer calendar indices. `fit` regresses logger temperature on a centered satellite reading. The estimated mean difference is the intercept minus the training satellite mean. A Bartlett sandwich covariance uses day separations, with factor $n/(n-2)$ and weights $1-|t_i-t_j|/(b+1)$ up to bandwidth $b$. It treats the satellite series as a given design. `compare` evaluates raw, offset and affine predictions on separate dates and estimates the standard error of their paired squared-error difference with the analogous mean correction. Temporal dependence beyond the bandwidth, shared retrieval errors and model selection require separate checks.

`sensitivity` computes unrounded exposures in continuous temperature units. Its gate compares the binary floating-point difference to the threshold with no tolerance. For example, in binary64 the difference between 32.01 and 31.01 is slightly less than 1. For observed temperatures and references published to hundredths, use `stress` with integers 3201 and 3101 to include that day at the exact gate. When the reference or prediction is continuous, retain its precision and check how small shifts affect exposure. It breaks windows across missing dates. For each window sort the anomalies $z_i=T_i-B$ from largest to smallest. The smallest common temperature shift reaching target $q>0$ in at least one window is

$$
\min_{\text{window},\,k=1,\ldots,L}
\max\left(g-z_k,\frac{7q-\sum_{j\le k}z_j}{k}\right).
$$

Each candidate activates at least $k$ days and brings their sum to the target. Conversely, any shift that reaches the target has an active count $k$ satisfying both inequalities. This handles discontinuous jumps at the gate. The returned day is the first attaining window end. A negative shift measures how much cooling would still leave a qualifying window. For $n$ readings the calculation takes $O(n L\log L)$ time.

## Interpretation and further methods

Heat accumulation describes exposure. [Lippert and colleagues](https://doi.org/10.1371/journal.pone.0341926) compare satellite and in-water temperatures in Palau. A [2026 analysis of regional differences](https://www.frontiersin.org/journals/marine-science/articles/10.3389/fmars.2026.1835611/full) examines limitations of accumulation relative to an already warm climatology. A separate [forecasting study](https://www.nature.com/articles/s43247-026-03438-7) investigates climate modes as longer-lead predictors. Evaluating bleaching itself requires outcome observations such as a [coral survey archive](https://www.bco-dmo.org/dataset/773466/description), explicit matching in time, space and depth, adjustment for survey effort and validation on unseen locations or events. An exact reconstruction of a satellite product alone cannot test an ecological response.
