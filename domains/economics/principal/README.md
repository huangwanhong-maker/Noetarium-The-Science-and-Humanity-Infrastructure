# Program effects when assignment changes who is observed

A training offer may raise employment. If the people entering work earn less than those who would work anyway, average earnings among workers can fall even when nobody's earnings fall. Comparing workers across treatment arms mixes changes in outcomes with changes in membership.

This C++20 module asks what the observed distributions imply for the **same people**, those selected under **both** assignments. The [Job Corps example](#job-corps-example) illustrates the sensitivity. Assuming an offer cannot deter employment, the estimated bounds for one definition of weekly earnings are +1.85 to +19.74 dollars. Allowing just over 0.30% of the target population to lose employment permits zero. Sampling uncertainty and the study design introduce further qualifications.

Link `economics::principal`. The library reads no files. There are three kinds of input and interpretation.

| Input | Meaning of the answer |
|---|---|
| `Study` from specified marginal laws | Sharp bounds for those laws under the stated restrictions, up to numerical precision. |
| `Study::plugin` from observed arm counts and outcomes | Bounds for empirical laws. Sampling noise is still present. |
| `Study::confidence` from samples, a known outcome support and an error probability | A conservative simultaneous outer region under the independent sampling assumptions below. |

## A two-arm example

```cpp
#include <economics/principal/breakdown.hpp>
#include <iostream>

int main() {
  using namespace economics::principal;
  Sample trial{{4,{0,2}}, {4,{1,3,3}}, 1, {.lost=0}};
  auto study = Study::plugin({trial});
  auto m = mean(study);
  std::cout << study.common().lower << ' ' << m.lower.value
            << ' ' << m.upper.value << '\n';
}
```

Two of four controls and three of four people offered the program are selected. A selected observation with value zero **counts**. The restriction `lost=0` says everyone selected under control would also be selected under the offer. All selected controls therefore belong to the target group. The offered members of that group could have either the lowest two outcomes or the highest two. The resulting effect interval is **[1, 2]** and the common group is half the population.

### What must hold

Let $Z$ be a binary assignment, $S_z$ selection under that assignment and $Y_z$ an outcome defined when $S_z=1$. A pre-assignment stratum is denoted by $g$. The interpretation as a program effect needs consistency, no relevant interference, both assignment arms in every stratum and assignment independent of the potential selection and outcomes conditional on $g$. If a sample is selected again after assignment, additional restrictions may be needed to relate it to the target population.

The estimand is the effect of **assignment**, even if some people decline training. No instrumental-variable exclusion restriction or claim about the effect of taking training is implicit. See [Peira's instrumental-variable methods](../../../foundations/peira/quasi/include/peira/quasi/instrumental.hpp) for a distinct question about compliers, and [Peira's sensitivity tools](../../../foundations/peira/sensitivity/include/peira/sensitivity/sensitivity.hpp) for bounds on full-population means under uncertain treatment selection.

The always-selected group is a [principal stratum](https://doi.org/10.1111/j.0006-341X.2002.00021.x). Its membership is generally latent. [Lee (2009)](https://doi.org/10.1111/j.1467-937X.2009.00536.x) shows how monotone selection justifies trimming for effects in this group. A higher selection rate under treatment alone does **not** establish individual monotonicity.

## Specifying the restrictions

[selection.hpp](include/economics/principal/selection.hpp) accepts baseline strata with externally supplied population weights. Positive weights are normalized to sum to one. One `Arm` consists of the number assigned and the outcomes of selected people. Supply every selected outcome, including signed values and zeros, exactly once. A selected outcome whose value is missing needs another measurement model. Do not insert a zero or omit the individual silently.

For specified distributions, a `Law` holds `Atom{value,mass}` entries. Mass is a probability **out of the entire arm within this stratum**. The remaining probability is unselected. Repeated outcomes are combined. The notation below suppresses $g$ when discussing a single stratum.

Let $r_z=P(S_z=1)$ and $p=P(S_0=S_1=1)$. Four possible selection types have shares $p$, $r_0-p$, $r_1-p$ and $1-r_0-r_1+p$. The two `Caps` fields bound the middle shares. If `lost` is $\ell$ and `added` is $a$, the exact feasible interval is

$$
\max(0,r_0+r_1-1,r_0-\ell,r_1-a)\le p\le\min(r_0,r_1).
$$

* Default caps of one allow any joint selection law with these margins.
* `Caps{0,1}` rules out losing selection. `Caps{1,0}` rules out newly entering. Directions can differ between baseline strata if externally justified.
* `Caps{.01,1}` permits up to one percentage point of the **whole stratum** to be selected only under control. It gives a local constraint in every stratum where it is used.
* An optional `Interval` on the overall fraction $P=\sum_g w_g p_g$ can impose an independent population restriction. For specified margins an aggregate ceiling $D$ on loss is equivalent to $P\ge\sum_g w_g r_{0g}-D$.

Incompatible restrictions throw `std::domain_error`. The code never reverses a proposed direction to match the data. A zero upper bound on $P$ makes conditional effects undefined. If the lower bound is zero, the effect bounds are conditional on a positive common population being present.

### Why the weighting matters

```cpp
#include <economics/principal/effects.hpp>
#include <iostream>

int main() {
  using namespace economics::principal;
  Stratum a{{{0,.6}},{{1,.6}}};
  Stratum b{{{0,.7}},{{5,.7}}};
  auto result = mean(Study({a,b}));
  for (const auto& x : {result.lower,result.upper})
    std::cout << x.value << ' ' << x.fraction << ' '
              << x.local[0] << ' ' << x.local[1] << '\n';
}
```

The two strata have equal population weights and known effects 1 and 5. Their always-selected shares can range over [0.2, 0.6] and [0.4, 0.7]. Giving the first stratum its largest possible overlap and the second its smallest yields 2.6. Reversing the allocations yields about 4.111. Simply averaging 1 and 5 would assume equal representation among those selected either way.

Each `Endpoint` reports the extremum, the overall fraction that realizes it and the within-stratum fractions in input order. Different endpoints can require different compositions of the common group.

## Identification algorithms

### Means and probabilities

[effects.hpp](include/economics/principal/effects.hpp) uses subdistributions of the selected outcomes. For a candidate mass $p$, any submeasure of mass $p$ drawn from each arm can be assigned to the always-selected. The remaining selected mass goes to people selected under one assignment only. The two retained submeasures can be coupled freely unless additional cross-assignment restrictions are imposed.

**Mean.** Write $T_z^-(p)$ for the integral of the smallest $p$ mass in arm $z$ and $T_z^+(p)$ for the largest. Split an atom exactly when a trim intersects it. The sharp lower numerator is $T_1^-(p)-T_0^+(p)$ and the upper is $T_1^+(p)-T_0^-(p)$. Merging sorted tails gives increasing marginal slopes for the lower curve and decreasing slopes for the upper curve.

**Chance of benefit.** `benefit(study,d)` bounds $P(Y_1-Y_0>d\mid S_0=S_1=1)$. Set the third argument to `true` to include equality. Distinguishing the two is essential for censored, discrete or rounded outcomes.

For a gain above $d$, process controls in ascending order. Match each to the smallest qualifying offer outcome, splitting masses as necessary. An offer too small for the current control cannot serve any later control. Choosing a larger qualifying offer first cannot increase cardinality, since the smaller choice preserves more options. The reverse ordering handles the complement. If $M$ and $N$ are the maximum feasible masses of gains and nongains across the full selected margins, the sharp gain numerator lies in

$$
[\max(0,p-N),\;\min(p,M)] .
$$

A partial matching can be completed to mass $p$ by matching any remaining submeasures. This gives sharp threshold probabilities even with ties. It avoids an assumption that workers keep the same rank in the two earnings distributions.

### Pooling and quantiles

[allocation.hpp](include/economics/principal/allocation.hpp) enforces every local minimum first. The remaining pieces have widths multiplied by $w_g$. For a fixed overall $P$, sorting by marginal slope gives the extremal population numerator. The sorted order respects the required within-stratum prefixes. On every segment between successive kinks the conditional objective has the form $(a+bP)/P$, which is monotone or constant. A scan of the segment endpoints and any added population limits suffices.

`quantile(study,q)` bounds the left quantile $\inf\{d:P(Y_1-Y_0\le d\mid S_0=S_1=1)\ge q\}$ for $0<q\le1$. It inverts the strict survival bounds over the candidate support of differences. For the upper endpoint the allocation just below the first unavoidable crossing provides a witness. Different quantiles and gain thresholds are **pointwise** extrema. They need not all come from the same coupling. A quantile of individual differences can vary widely even with identical arm distributions. [Fan and Park (2010)](https://doi.org/10.1017/S0266466609990168) discuss the classic distributional bounds with fixed marginals.

With $n$ support atoms the tail operations are linear after sorting, and slope pooling costs at most $O(n\log n)$. The quantile routine explicitly generates within-stratum atom pairs. It refuses more than one million by default, before allocating the pair grid. Use direct threshold probabilities for large continuous supports. Floating-point CDF inversion treats probability differences within eight double-precision machine epsilons as ties. Use common integer monetary units if exact threshold equality matters.

## When does a conclusion break down?

```cpp
#include <economics/principal/breakdown.hpp>
#include <economics/principal/earnings.hpp>
#include <iostream>

int main() {
  using namespace economics::principal;
  Stratum g{{{2,.6}},{{1,.4},{6,.4}}};
  Study study({g});
  auto critical = mean_at_most(study,0).value();
  auto cash = earnings(study);
  std::cout << critical.lost << ' ' << critical.endpoint.fraction << '\n';
  std::cout << cash.difference() << ' ' << cash.always.lower.value
            << ' ' << cash.switching.upper.value << '\n';
}
```

A common mass of 0.5 permits zero mean gain. The least possible control-only mass for that conclusion is 0.1, despite a net selection increase of 0.2. [breakdown.hpp](include/economics/principal/breakdown.hpp) finds the last feasible $P$ such that the lower numerator $V(P)$ satisfies $V(P)-bP\le0$ for the proposed benchmark $b$. This maximizes overlap and minimizes population loss. `benefit_at_most` applies the same calculation to the probability of gain. Both retain supplied caps, so remove restrictions whose breaking point is the quantity of interest. A missing result means the proposed conclusion is unattainable.

Where earnings are truly zero outside employment, [earnings.hpp](include/economics/principal/earnings.hpp) decomposes the per-person total contrast into

$$
E[S_1Y_1-S_0Y_0]
=
E[S_1S_0(Y_1-Y_0)]
+ E[(1-S_0)S_1Y_1-S_0(1-S_1)Y_0].
$$

The first term measures the contribution of people employed either way. The second is earnings from entrants less those of leavers. Here the total is 1.6 and the first contribution can be −0.4 to 1.6. Its lowest value pairs with the **highest** switching contribution, 2.0. The code optimizes the unnormalized numerator directly. Multiplying unrelated bounds on overlap and conditional means can give infeasible combinations. The decomposition remains meaningful for zero overlap. It is inappropriate for an undefined wage or a missing response.

## Simultaneous sampling uncertainty

For an arm of size $n$ consider an augmented variable equal to the outcome for selected people and above the known support for everyone else. Within the support its empirical CDF estimates $P(S=1,Y\le y)$. Do the same for the negated outcome to bound the upper tail. For $G$ strata there are $4G$ such CDFs. Applying [Massart's Dvoretzky–Kiefer–Wolfowitz bound](https://doi.org/10.1214/aop/1176990746) and a union bound gives a simultaneous error radius in each arm of

$$
\epsilon_n=\min\left(1,\sqrt{\frac{\log(8G/\alpha)}{2n}}\right).
$$

This requires independent identically distributed observations **within** each arm and stratum, conditional on sample sizes, fixed stratum definitions and fixed target weights. The union bound needs no independence between tails. The procedure does not handle clustering, survey weighting or arbitrary attrition in an already selected extract.

Let the selection-rate intervals be $[l_z,h_z]$. The outer overlap interval uses $l_z$ in the lower formula and $h_z$ in the upper formula. For any candidate common mass, the lowest possible retained outcomes are bounded by adding mass $\epsilon_n$ at the lower support endpoint and truncating the ordered submeasure to total mass at most one. For the upper tail add it at the upper endpoint. The envelopes dominate the corresponding empirical tail plus the allowed error up to the probability cap. The same extrema and matching algorithms applied to these adverse margins give simultaneous outer bounds for means and threshold probabilities, and by inversion for quantiles.

The tails are bounded separately, so the returned allocations for a confidence region describe the optimizing envelopes and need not be jointly attainable by one data-generating law. The method can be conservative. An incompatible band is reported explicitly. The point-law accounting and breakdown routines reject confidence envelopes. Their calculations require specified selection rates.

```cpp
#include <economics/principal/effects.hpp>
#include <iostream>

int main() {
  using namespace economics::principal;
  Sample data{{10000,std::vector<double>(10000,20)},
              {10000,std::vector<double>(10000,30)},1,{0,1}};
  auto region = Study::confidence({data},{0,40},.05);
  auto m = mean(region);
  std::cout << m.lower.value << ' ' << m.upper.value << '\n';
}
```

## Job Corps example

The [National Job Corps Study](https://doi.org/10.1257/aer.98.5.1864) used randomized assignment to assess a US education and job training program. Here the question is whether a training **offer** increased weekly earnings among people who would have worked in year four under both assignments. Two issues matter. The offer may change who works, and the sampling design may change who appears in an analysis file.

The [`causalweight` dictionary](https://search.r-project.org/CRAN/refmans/causalweight/html/JC.html) describes the 9,240 records in the [pinned public extract](https://github.com/cran/causalweight/blob/84b6412a13a2b7953e73ae2cacc8b696f7a6a18a/data/JC.RData). The driver uses `assignment` as the offer indicator and `pworky4 > 0` as selection, meaning some work in the fourth year. The outcome is `earny4`, weekly earnings in dollars in that year. This outcome includes changes in the amount worked. It cannot be interpreted as an hourly wage. All zero-work records have zero earnings. The example retains 37 workers with reported earnings of zero.

| Baseline `female` code | Controls who worked / assigned | Offered who worked / assigned | Control rate | Offer rate |
|---|---:|---:|---:|---:|
| 0 | 1,860 / 2,220 | 2,538 / 2,960 | 83.78% | 85.74% |
| 1 | 1,132 / 1,443 | 2,156 / 2,617 | 78.45% | 82.38% |

The main example gives the two baseline strata **equal target weights**, fixed by choice. Selection rises from 81.12% to 84.06% on this scale. We cap earnings at 500 dollars before analysis to define a bounded outcome. Changing the cap changes the estimand. The pooled comparison below ignores the differing baseline composition of the arms as well as the within-group restrictions.

The [study methods appendix](https://www.mathematica.org/~/media/publications/pdfs/labor/njcs_methodappen.pdf#page=81) explains unequal sampling probabilities, nonresponse adjustments and survey weights. This exercise lacks the full design and follow-up weighting information. Stratifying on one baseline variable may be insufficient and inclusion in the public extract may itself be selective. Treat the results as **sensitivity calculations on the extract**. They do not establish national program impacts or reproduce the published wage analysis.

### What the assumptions buy

Outside row 4, the entries are bounds for empirical marginals. The mean is measured in dollars per week and the probability column is for a strictly positive individual gain. Both quantities condition on working under both assignments. “Loss” means a person works under control but would have no work under the offer.

| Row | Assumptions or changes to main example | Common share | Mean gain | Chance of gain |
|---|---|---:|---:|---:|
| 0 | Pooled, no loss | .817 | [−0.72, 14.30] | [.040, .924] |
| 1 | Main, no loss | .811 | [1.85, 19.74] | [.054, .930] |
| 2 | Up to 1% loss per stratum | [.801, .811] | [−4.30, 26.00] | [.042, .942] |
| 3 | Unrestricted switching | [.652, .811] | [−89.15, 115.59] | [0, 1] |
| 4 | No loss, illustrative 95% simultaneous outer bounds | [.771, .852] | [−65.36, 88.23] | [0, .995] |
| 5 | No loss, cap of 1,000 | .811 | [−2.69, 24.26] | [.054, .996] |
| 6 | No loss, cap of 250 | .811 | [2.30, 11.10] | [.054, .607] |
| 7 | No loss, round capped earnings down to multiples of 25 | .811 | [1.95, 20.12] | [.035, .930] |
| 8 | As in 7, allow switching with at least 80% common overall | [.800, .811] | [−5.00, 27.37] | [.022, .943] |

* **Selection sensitivity.** Removing the no-loss restriction from row 1, a zero mean gain becomes possible with 0.30018% of the target population losing employment and 3.24828% entering. The difference is the observed net change of 2.94810 percentage points. A strict gain for at most 5% of the common group is possible with population loss of 0.33439%.
* **Distributional ambiguity.** In row 1 the share gaining at least 50 dollars could be anywhere from zero to 86.94%. Even on the coarser grid in row 7, the median individual difference ranges from −175 to +200 dollars. Positive mean gains can coexist with losses for many workers.
* **Accounting.** In row 1 capped weekly earnings per target person rise from 182.32 to 198.56 dollars. Workers employed under both assignments contribute 1.50 to 16.01 dollars of the 16.24 difference. Entrants supply the remaining 14.74 to 0.23 dollars, respectively.
* **Sampling.** Row 4 applies the independent-sampling calculation for the single capped outcome on [0, 500]. Zero lies inside the region even under the no-loss assumption. The 95% statement requires the sampling conditions above. It does not account for survey design or simultaneous searches over different outcomes.

### Reproduce and check

The C++20 checks run offline. The optional case uses Python 3, NumPy, SciPy with HiGHS and `curl`. From the repository root run

```sh
build=build/earth-next/econ-next/reproduce
mkdir -p "$build/tmp" "$build/cache"
export TMPDIR="$PWD/$build/tmp" PYTHONPYCACHEPREFIX="$PWD/$build/cache"
cmake -S domains/economics -B "$build" -DECONOMICS_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" -j2 --target check_economics_principal_selection \
  check_economics_principal_effects check_economics_principal_bands \
  check_economics_principal_joint example_economics_job_corps
ctest --test-dir "$build" -R '^check_economics_principal_' --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 domains/economics/principal/examples/job_corps.py \
  "$build/principal/example_economics_job_corps" --cache "$build/cache" --download
```

The [driver](examples/job_corps.py) downloads only on request and only when the cache is empty. Omit `--download` to reuse `JC.RData` offline. It verifies SHA-256 `648193776d404c5f1a487722868bdcc4b58ae21e453ad4a066c409cfb8115e16` before decoding the 46 numeric vectors of this exact file. No R installation or execution of R objects is required.

The [C++ example](examples/job_corps.cpp) prints `rates` by baseline code, then labeled rows by scenario number. `common` gives population overlap bounds. Conditional effect rows report lower and upper endpoints followed by the population overlap realizing each. `positive`, `nonnegative` and `fifty` mean gains above zero, at least zero and at least 50 dollars. `levels` gives control and offer means per person followed by the two contribution intervals. `break` relaxes loss caps and reports lost and added shares, first for mean gain at most zero and then for a chance of strict gain at most 5%.

The run checks **254 numerical results** against empirical rates and independently formulated linear programs. To optimize a conditional mean, scale all retained atom masses by $t=1/P$, bound each by its marginal mass times $t$ and require the scaled population overlap to equal one. For the accounting calculation leave masses unscaled. For breakdown minimize $t$ subject to the proposed conclusion. On the full earnings supports, threshold probabilities use cuts in the ordered bipartite graph. On the coarse grids the reference allocates variables to **every** within-stratum pair, checks both sides of each quantile crossing and verifies that the reported overlap supports the extremum. Comparisons use absolute tolerance $2\times10^{-7}$ and relative tolerance $10^{-8}$.

The offline [tests](tests/) also enumerate 720 latent assignments in each of 180 small cases, compare heterogeneous weighted allocations against 72 independent joint transport problems and enumerate 14,400 pairs of multinomial count vectors to check finite-sample coverage under a specified law.

## Further methods and open questions

* [Semenova (2025)](https://doi.org/10.1016/j.jeconom.2025.106055) allows the direction of selection monotonicity to vary with covariates and discusses weaknesses of unconditional monotonicity in Job Corps. This module can encode differing **specified** directions. Estimating directions or rich nuisance functions from the same data requires additional inference.
* [Work on stochastic monotonicity and symmetry (2025)](https://doi.org/10.1093/ectj/utaf001) studies weaker behavioral assumptions. Bounding the number of people who lose selection is a distinct restriction. It need not impose any symmetry of outcome distributions.
* [Dong and Heiler (2026 preprint)](https://arxiv.org/abs/2606.09223) address treatment endogeneity and sample selection jointly. Estimating effects among training compliers requires further assumptions about uptake.
* [Jung Hyub Lee (2026 preprint)](https://arxiv.org/abs/2607.02898) explores conformal prediction for missing individual outcomes under monotone selection. Bounds on the population distribution here provide no individual prediction guarantee.
