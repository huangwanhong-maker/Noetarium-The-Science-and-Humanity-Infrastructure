# Evaluating a policy at an eligibility cutoff

`economics::cutoffs` estimates how the conditional mean changes at a known threshold. It supports sharp assignment, partial take-up, repeated scores and clusters that straddle the cutoff. The [two public replications](evaluation.md) show why the choice of interval matters. In the first, allowing for bias estimation changes which effects the data can distinguish from zero. In the second, a bound for independent students with binary outcomes gives a much wider range than Gaussian inference.

| Question | Entry point |
|---|---|
| What jumps at a threshold? How many distinct scores support it? | [`fit`](include/economics/cutoffs/design.hpp) with ordinary and bias-corrected estimates, side diagnostics, row weights and cluster scores |
| Could curvature between scores account for the jump? | [`confidence`](include/economics/cutoffs/inference.hpp) with externally specified derivative bounds |
| Does removing the closest observations change the result? | `donut_change` for a paired comparison with shared observations |
| How much does the bandwidth matter? | `bandwidths` with pointwise and simultaneous intervals on a finite grid |
| Can a weak change in take-up support a treatment effect? | `fieller` for a confidence set, `test_effect` for a candidate value under curvature restrictions |
| Can we dispense with Gaussian approximations for bounded responses? | `bounded_confidence` for a jump and `bounded_ratio` for a potentially disconnected effect set |

## Getting started

Link the C++20 target `economics::cutoffs`. The first two fields in a `Design` are **left** and **right** windows. Each window contains a main width `h` and a pilot width `b` in score units. The example uses synthetic observations and fixed widths.

```cpp
#include <economics/cutoffs/inference.hpp>
#include <array>
#include <cmath>
#include <iostream>

int main() {
  using namespace economics::cutoffs;
  Series x,y;
  for (int i=-100; i<=100; ++i) {
    double score=i/10.;
    x.push_back(score);
    y.push_back(4 + (i>=0) + .1*score*score + std::sin(7*score));
  }
  Sample data{x,y};
  Design d{{4,6},{4,6}};
  auto r=fit(data,d);
  auto ci=confidence(r.corrected);
  std::cout << r.left.main.distinct << ' ' << r.right.main.distinct << '\n'
            << ci.estimate << ' ' << ci.interval.lower << ' ' << ci.interval.upper << '\n';
  std::array<Design,3> grid{Design{{3,5},{3,5}}, d, Design{{5,8},{5,8}}};
  auto bands=bandwidths(data,grid,{.95,20000,924});
  auto delta=donut_change(data,d,.2);
  std::cout << bands.critical << ' ' << delta.jump.outcome << '\n';
}
```

The example has 39 left and 40 right observations inside the main window. Its corrected jump is 1.54315. The paired change after trimming is −0.14478.

A fuzzy design uses the **same rows and weights** for outcome and take-up. Here both responses are synthetic binary indicators. The supplied second-derivative limits are scenario inputs.

```cpp
#include <economics/cutoffs/inference.hpp>
#include <iostream>

int main() {
  using namespace economics::cutoffs;
  Series x,y,d;
  std::vector<Cluster> g;
  for (int i=0; i<800; ++i) {
    x.push_back((i-400)/40.);
    d.push_back(i>=400 && (13*i)%17<10);
    y.push_back((7*i)%23 < 6+9*d.back());
    g.push_back(i/4);
  }
  auto r=fit({x,y,d,g},{{5,8},{5,8}});
  auto set=fieller(r.corrected);
  for (auto region:set.regions)
    std::cout << region.lower << ' ' << region.upper << '\n';
  Curvature m{.01,.01};
  auto null=test_effect(r.ordinary,.35,m,m);
  std::cout << null.interval.contains(0) << '\n';
  for (auto region:bounded_ratio(r.ordinary,{1,m},{1,m}))
    std::cout << region.lower << ' ' << region.upper << '\n';
}
```

The synthetic ratio’s Gaussian set runs from about 0.090 to 0.699. The bounded-response procedure gives the whole real line under these inputs. This is a legitimate outcome of the inversion. The deterministic examples demonstrate the API, with no empirical claims about sampling.

## Identification and support

The estimate is the right limit minus the left limit at `cutoff`, default zero. The right includes exact ties. Confirm this assignment rule against records, including ties, before fitting. Reverse the score or interpret signs explicitly if eligibility decreases with the score. For a causal interpretation, establish continuity of potential-outcome means, a well-defined treatment and no other discontinuous change explaining the jump. In a fuzzy design the ratio also needs a nonzero first stage, exclusion and monotonicity for the usual binary-treatment complier interpretation. These are local conditions. See [Hahn, Todd and van der Klaauw (2001)](https://doi.org/10.1111/1468-0262.00183).

- `Sample` borrows complete, finite columns for scores and outcomes, optional take-up and optional signed 64-bit cluster IDs. Keep their storage alive. Prepare missingness and linkage rules separately, including any selection associated with eligibility. No survey weights or covariate adjustment are applied.
- Membership is `donut <= |score - cutoff| < width`. Exact values define distinct scores. Retain the assignment authority’s precision. Inspect each side’s `count`, `distinct`, nearest and furthest distances, `at_cutoff`, leverage and trimmed support. A heaped score or a hole around the threshold can force extrapolation. [Kolesár and Rothe (2018)](https://doi.org/10.1257/aer.20160945) show why clustering by score does not generally repair misspecification.
- For each unsigned-side intercept weight vector $w$, `effective_n` is $1/\sum_i w_i^2$, the equivalent sample size under independent homoskedastic noise. Negative mass is $\sum_i\max(0,-w_i)$. Large negative weights or single-row leverage signal instability. Neither diagnostic measures the effective number of independent clusters.
- Check the score distribution for sorting, test predetermined outcomes, inspect other policy rules and consider nearby placebo cutoffs away from the true discontinuity. A null result cannot certify continuity. The [RD tools](https://rdpackages.github.io/) include dedicated manipulation and local randomization methods. Here the sampling model is continuity based.

## Bias correction and sampling uncertainty

[Peira](../../../foundations/peira/quasi/) supplies the kernel and a baseline local linear implementation. Here the side polynomial order $p$ is 1 through 3, default 1. Use triangular, Epanechnikov or uniform kernels. The pilot has order $p+1$. [Calx QR](../../../foundations/calx/numerics/linalg/include/calx/linalg/qr.hpp) solves the weighted systems with pivoting. No normal equations or dense observation-by-observation projection matrices are needed.

Let $r_i=|x_i-c|$. On one side, $w$ estimates the intercept using powers of $r_i/h$, and $v$ estimates the highest pilot coefficient using powers of $r_i/b$. Zero-pad both to the union of the windows. The corrected weights are

$$
  w_i^\star = w_i - v_i \sum_j w_j (r_j/b)^{p+1}.
$$

These weights reproduce the intercept through order $p+1$. At equal widths the result coincides with the higher-order intercept. `Estimate::weights` applies the side signs to the entire sample. The robust variance uses the **corrected** weights, including covariance between the main estimate and its bias estimate. The ordinary variance is useful as a diagnostic. Reusing it after changing the center can give serious undercoverage. See [Calonico, Cattaneo and Titiunik (2014)](https://doi.org/10.3982/ECTA11757).

For signed weights $a_i$ and paired residuals $u_i$, the cluster scores are $S_g=\sum_{i\in g}a_i u_i$. The sandwich is $\sum_g S_g S_g^\top$. Contributions from both sides of a cluster are summed **before** the outer product. Rows are separate units by default. Scores retain zeros outside support, in input order for units or ascending ID order for clusters.

| `Variance` | Residual convention |
|---|---|
| `hc0`, default | Ordinary residuals from the main polynomial, corrected residuals from the pilot. If $b<h$, pilot predictions extend to the main window. |
| `hc2` or `hc3` | Divide each residual by $\sqrt{1-H_{ii}}$ or $1-H_{ii}$ from its own fit. These are observation leverage adjustments even with cluster aggregation. |
| `nearest` | Each row uses other observations on the same side in the union window. Include all ties at the requested neighbor distance, default 3. With $m$ actual matches use $\sqrt{m/(m+1)}(y_i-\bar y_{-i})$ for both estimates. Requires independent rows. |

No degrees-of-freedom multiplier is included. Gaussian inference needs enough independent units, controlled leverage and credible residual variance estimation. Nearest matching relies on locally similar conditional means and variances. Cluster aggregation requires appropriate independent groups, negligible individual influence and adequate local support. Highly concentrated groups or large common shocks deserve separate study. [Noack, Olma and Rothe (2026 preprint)](https://arxiv.org/abs/2603.18870) identify failures of common clustered standard errors and propose a different cluster-aware nearest-neighbor variance estimator.

### Bandwidth comparisons

Choose widths from the design, an independent pilot or a documented selector. This module takes explicit widths. MSE-optimal point estimation and coverage-optimal inference have different criteria, discussed by [Calonico, Cattaneo and Farrell (2020)](https://maxhfarrell.com/research/Calonico-Cattaneo-Farrell2020_ECTJ.pdf). Bias correction still needs smoothness, sufficient observations and compatible shrinking widths for residual bias to be negligible.

`bandwidths` evaluates corrected outcome jumps over one declared finite grid at one cutoff. By default it uses Bonferroni. With positive `draws` it simulates the maximum absolute standardized error under the estimated joint Gaussian law. Standardized cluster scores are factored once by pivoted QR. Drawing in the triangular factor uses at most one normal per grid coordinate and permits rank deficiency. The critical value uses order $\lceil(B+1)\,\text{level}\rceil$ among $B$ draws with a floor at the individual critical value. Preserve the seed and check Monte Carlo sensitivity. The procedure covers the specified family subject to the pointwise approximation and negligible remaining bias throughout. Unreported searches over outcomes or cutoffs invalidate that interpretation. [Armstrong and Kolesár (2018)](https://academic.oup.com/restud/article-abstract/85/2/732/4091027) study a continuous bandwidth range.

## Sensitivity and weak identification

**Curvature.** For each side assume $|m''(r)|\le M$ over the whole relevant interval including gaps. Give $M$ in response units per squared score unit. For signed weights reproducing a constant and a line, integration of Taylor’s remainder gives the bound

$$
 B = \sum_{s\in\{L,R\}} M_s
     \int_0^\infty \left|\sum_{i\in s} a_i (r_i-t)_+\right|\,dt .
$$

The implementation integrates linear segments, splitting zero crossings. `left_load` and `right_load` expose the absolute integrals. `confidence(e, {ML,MR})` takes the requested quantile of $|N(B,\widehat{se}^2)|$ as the half-width. This accounts for bias under the bound and uses an estimated Gaussian sampling law. A zero bound implies negligible bias for this calculation. State plausible external bounds and report sensitivity, especially on discrete support. See [Armstrong and Kolesár (2020)](https://arxiv.org/abs/1606.01200).

**Removing the center.** `donut_change` returns the ordinary trimmed jump minus the ordinary full jump at unchanged widths. Under a common smooth null, it uses full-window residuals and the **difference** of signed weights for both the variance and the curvature integral. Use `confidence(change, limits)` to assess consistency with zero. The method accounts for overlap and extrapolation. It cannot establish that sorting occurred or that the retained sample repairs assignment. See [Noack and Rothe, Donut Regression Discontinuity Designs (2026 version)](https://claudianoack.github.io/donut_rdd_feb2026.pdf).

**Partial take-up.** Denote outcome and take-up jumps by $Y,D$ and their sandwich by $V$. `fieller` inverts the fixed-window inequality

$$
  (Y-\tau D)^2\le z^2(V_{YY}-2\tau V_{YD}+\tau^2 V_{DD}).
$$

This gives a bounded interval, two rays, a half-line, the whole line or an empty or singleton set in degenerate cases. Check `first_stage_separated` and every element of `regions`. A finite diagnostic `point` or `delta_se` can coexist with an unbounded set. The point is the ratio of the supplied jumps, including when both are corrected, and can differ from a Taylor correction to a ratio. The inversion avoids dividing by a weak first stage but still requires reliable inference for the reduced-form contrast.

With curvature restrictions, `test_effect(e,t,y_bounds,d_bounds)` uses the same contrast and bias bound $B_Y+|t|B_D$. Retain a candidate when its interval contains zero. A grid of retained candidates does not identify all endpoints. [Noack and Rothe (2024)](https://doi.org/10.3982/ECTA19466) develop bias-aware fuzzy inference including bandwidth selection. Here all candidate tests use fixed windows. Recent alternatives include [robust empirical likelihood](https://arxiv.org/abs/2504.01535) and [compliance-weighted estimands with covariates](https://arxiv.org/abs/2602.01417). The latter can change the target population.

**Bounded responses.** A finite-sample alternative uses known support widths and the same curvature restrictions. Conditional on scores and groups, fix the weights independently of responses and assume independent clusters with the specified conditional-mean curves. Allow arbitrary dependence within clusters. If a response’s range has known width $L$, its weighted cluster contribution has range width at most $L\sum_{i\in g}|a_i|$. [Hoeffding’s inequality (1963)](https://doi.org/10.1080/01621459.1963.10500830) gives a conservative radius

$$
 R = B + L \sqrt{\tfrac12\log(2/\alpha)\sum_g(\sum_{i\in g}|a_i|)^2}.
$$

`bounded_confidence` reports the bias and sampling terms separately. `bounded_ratio` inverts $|Y-tD|\le R_Y+|t|R_D$ on each half-line. For each candidate this bounds the **single** contrast $Y-tD$, using width $L_Y+|t|L_D$. The dependence between responses need not be known. This guarantee requires true support and curvature bounds. A sample range or a smoothness limit tuned on the same outcomes is inadequate. The method can be conservative or uninformative.

### Failure modes

Malformed columns, nonfinite entries anywhere, invalid widths, unsupported options and invalid covariance trigger exceptions. Each polynomial needs full rank, more positive-weight observations than coefficients and a final pivot above $10^{-10}$ of the first. Each contributing side needs at least two independent units with nonzero weight. These are numerical minima. HC2/HC3 also require leverage below $1-10^{-10}$. Gaussian contrast intervals reject zero variance. Confidence levels are fractions, default 0.95, with Gaussian levels in $[0.5,1)$. The [native checks](tests/check_cutoffs.cpp) use exact interpolation, Peira comparisons, direct transformed regressions, ties, weak instruments, clustered scores, singular families and failure cases. The separate [reproduction guide](evaluation.md) checks the public examples with independent software.
