# Inferring event feedback under changing activity

Does a cluster of events reflect each event triggering several more, or a period when an external influence raised the arrival rate? A feedback estimate needs a model of **both** contributions.

In a [Ridgecrest catalogue](https://data.caltech.edu/records/5af05-cah73) the same 473 events yield an estimated branching mass of **0.838** with a constant background and **0.331** with an externally specified decay. In a later window, changing the treatment of one pair of tightly spaced events moves the upper confidence limit across one. These are retrospective checks of point-process assumptions. They offer no basis for an earthquake alert or a claim that the physical system crossed a critical point.

Use the C++20 target `klimax::triggering`. The pure headers work on event times. For binned counts and burst shapes, see [criticality](../criticality/bursts.md). For conditional autoregression and alert timing, see [warnings](../warnings/).

| Question | Interface |
|---|---|
| Which events are observed, which are prior history, and how does the background change? | [record.hpp](include/klimax/triggering/record.hpp) · `Catalogue`, `Window`, `Forcing` |
| How much feedback is compatible with a fixed delay law? | [likelihood.hpp](include/klimax/triggering/likelihood.hpp) · `Likelihood`, `Profile`, `Diagnostics` |
| Could fitting several timescales to externally driven Poisson events produce the same improvement? | [calibration.hpp](include/klimax/triggering/calibration.hpp) · `select`, `calibrate`, `conditional_null`, `simulate` |
| How do models chosen earlier perform on a later interval? | [evidence.hpp](include/klimax/triggering/evidence.hpp) · `Evidence`, `first_crossing`, `confidence` |

## One conditional likelihood

```cpp
#include <klimax/triggering/likelihood.hpp>
#include <iostream>

int main() {
  using namespace klimax::triggering;
  Catalogue data(Window(0,10), {9.95,9.99});
  Kernel k(.1);
  Likelihood l(data,k);
  auto p = l.fit();
  auto d = l.evaluate(p.model);
  std::cout << "mass " << p.model.mass << ", pole " << k.pole(p.model.mass)
            << ", integrated intensity " << d.compensator << '\n';
}
```

Two events very near the right edge can yield a fitted mass **above two**. Almost none of the time in which their offspring could have been observed remains. Constraining the numerical optimum to one would hide how little the data determine. This deliberately small example has a closed-form solution tested in [check_triggering.cpp](tests/check_triggering.cpp).

### Record and units

Use a single unit of time throughout. A `Catalogue` covers a half-open interval $[a,b)$ with strictly increasing times. Its optional third argument contains strictly increasing times **before** $a$, conditioned on throughout. No preceding history means an empty initial excitation state. A missing observation interval is different from a measured interval with zero arrivals. Do not connect two observation periods across an unobserved gap without a model for the missing events. Ties are rejected because the order of the corresponding jumps is unknown.

`Window(a,b)` gives a constant background with one freely estimated amplitude. The more general constructor takes ordered `Segment{until,group,shape}` entries. Segments are contiguous and share a fitted amplitude whenever they have the same group index. Use dense indices starting at zero. A shape is specified by `Forcing{origin,offset,power}` with $c=\mathrm{offset}>0$ and $p=\mathrm{power}\ge0$,

$$
f(t)=\left(1+\frac{t-t_0}{c}\right)^{-p}.
$$

The default $p=0$ gives constant forcing. A positive power requires an onset no later than the beginning of its segment. For $p=1$ the integral is logarithmic. The general integral and its inverse use `log1p` and `expm1` to retain precision close to that limit. The amplitude has units of events per time at $t=t_0$. The shape must be fixed for the inferential procedures below. Choosing its onset by searching the test data changes the null.

### Delay kernel and the meaning of criticality

The conditional intensity of this unmarked linear Hawkes model is

$$
\lambda(t)=\mu_{g(t)} f(t)+n H(t),\qquad
H(t)=\sum_{t_i<t} k(t-t_i),\qquad
k(u)=\sum_j \frac{w_j}{\tau_j}\exp(-u/\tau_j),\quad u>0.
$$

`Kernel(tau)` gives a single exponential. `Kernel({{weight,scale}, ...})` normalizes positive mass weights to sum to one. A weight is the share of the integrated kernel, so the heights of short modes are larger. All events have the same expected productivity. The model permits arbitrary nonnegative branching mass $n$. Its cluster interpretation follows [Hawkes and Oakes (1974)](https://doi.org/10.2307/3212693).

The mean number of direct offspring of a parent over an unlimited future is $n$. With a constant positive immigrant rate and the complete history, stationary finite mean requires $n<1$. The expected size of the full family including its immigrant is $1/(1-n)$ in that regime. For these bounded kernels the conditional process still exists on finite horizons at and above one. A finite record cannot by itself establish stationarity.

`Kernel::pole(n)` solves for the dominant real exponent $s$ of the **mean descendant response**,

$$
n\sum_j\frac{w_j}{1+s\tau_j}=1,\qquad s>-1/\max_j\tau_j .
$$

For one mode this is $(n-1)/\tau$. For a mixture the transform decreases strictly from infinity to zero on the indicated interval. Bisection locates the unique root, with a cancellation-resistant score near one. The response time $-1/s$ increases as the fitted mass tends toward one from below at fixed delay law. A long delay scale can also slow the response at fixed mass. At zero mass no descendants exist and the pole is undefined.

### Right censoring, nuisance amplitudes and curvature

For complete observation use the conditional log likelihood $\ell=\sum_i \log\lambda(t_i)-\int_a^b\lambda(t)\,dt$. An antecedent at $t_i<b$ contributes the following amount to the unit-mass exposure $B$,

$$
\sum_j w_j\left[
 \exp\left(-\frac{\max(a-t_i,0)}{\tau_j}\right)
 -\exp\left(-\frac{b-t_i}{\tau_j}\right)\right].
$$

The implementation stores remaining mass for each mode, integrates it up to the next event, reads the intensity and only then adds the jump. The last integration continues to $b$. Evaluating the event likelihood needs no event-pair matrix. [Rizoiu et al.](https://arxiv.org/abs/1708.06401) provide an introduction to Hawkes intensities and likelihoods. [Ogata (1988)](https://bemlar.ism.ac.jp/zhuang/Refs/Refs/ogata1988.pdf) develops seismic point-process estimation and residual diagnostics.

Write $A_g$ for the integrated forcing in group $g$, $s_g=\mu_g A_g$, $z_i=A_gH(t_i)/f(t_i)$ and $N_g$ for the event count. Up to constants,

$$
\ell(n,s)=\sum_g\sum_{i\in g}\log(s_g+n z_i)-\sum_g s_g-n B .
$$

This is jointly concave. For any fixed mass, each amplitude is zero if its one-sided score is nonpositive. Otherwise solve $\sum_{i\in g}1/(s_g+n z_i)=1$ on $(0,N_g]$. The profile score is $\sum_i z_i/(s_{g(i)}+n z_i)-B$. For free amplitudes the negative profile curvature is a sum of within-group squared deviations of $z_i$ about the weighted mean, with weights $(s_g+n z_i)^{-2}$. For a pinned zero amplitude use deviations about zero. Nearly constant $z_i$ within a group give little separation between forcing and triggering. `information` is this local curvature for the current set of free amplitudes. Changes of active constraints can create a discontinuity in curvature.

At an optimum, scaling all amplitudes and mass together gives $\sum_g s_g+nB=N$. Thus $N/B$ brackets the mass when $B>0$. Both root problems use safeguarded Newton iterations. `profile(n)` also accepts a specified mass. `support(drop)` inverts $2(\ell_{\max}-\ell_\mathrm{profile})\le\mathrm{drop}$ at fixed kernel. A missing upper endpoint means there was no feedback exposure. Such likelihood support has no automatic confidence interpretation, especially at boundaries or after timescale selection.

The fitted per-event triggering probabilities are $n H(t_i)/\lambda(t_i)$. Their average generally differs from $n$ in a finite window. Their sum at a positive optimum equals $nB$. `evaluate` returns intensities, integrated gaps, the censored terminal integral and total conditional log likelihood at fixed parameters. The Kolmogorov distance from an exponential law uses only completed transformed gaps. It is descriptive. A cutoff in observation time, fitted parameters and dependent residuals invalidate a naive independent-sample goodness-of-fit calculation.

## Search calibration under the no-feedback null

A deterministic rate pulse can make a constant-background model look strongly self-exciting. In the next example the bursts are **regularly spaced** within three externally prescribed periods.

```cpp
#include <klimax/triggering/calibration.hpp>
#include <calx/random/stream.hpp>
#include <iostream>

int main() {
  using namespace klimax::triggering;
  Values t;
  for (int i=0; i<5; ++i) t.push_back(5+10*i);
  for (int i=0; i<100; ++i) t.push_back(50+(i+.5)/100);
  for (int i=0; i<5; ++i) t.push_back(55+10*i);
  std::vector<Kernel> menu{Kernel(.01), Kernel(.1), Kernel(.5), Kernel(2)};
  for (Window w : {Window(0,100), Window(0,{{50,0},{51,1},{100,0}})}) {
    calx::random::Stream rng(731,3,7,1);
    auto test = calibrate(Catalogue(w,t),menu,99,rng);
    std::cout << test.observed.best.model.mass << ' ' << test.probability() << '\n';
  }
}
```

The example also links `calx::random`. `select` maximizes the likelihood gain over a **fixed** list of delay laws. The statistic is twice this best gain over the fitted forced Poisson model. A usual chi-square reference is problematic because the mass is on the boundary under that null and the kernel is unidentified there.

`conditional_null` keeps the history and every segment count. Conditional on its count, an inhomogeneous Poisson segment has independent positions with density $f/\int f$, sorted afterward. Its unknown amplitude cancels. Conditioning on each segment is valid even if some amplitudes are shared, though it can discard information. `calibrate` draws these positions and repeats the entire delay-law search. With $M$ simulations it returns $(1+\#\{T_\mathrm{null}\ge T_\mathrm{obs}\})/(M+1)$. This is a conditional Monte Carlo rank test with conservative ties by exchangeability. See [Phipson and Smyth](https://arxiv.org/abs/1603.05766) on finite simulation ranks.

This procedure calibrates kernel selection **within** a prescribed background. It cannot correct for choosing the background, segments, magnitude cutoff, time span or cleaning rule after inspecting results. An unobserved common driver or a misspecified detection process can produce a rejection.

`simulate` instead draws an unconditional-in-count Hawkes realization given the supplied history. Independent Poisson arrivals in integrated time generate immigrants, truncated future children of earlier parents and subsequent generations. It imposes no stationary burn-in. The default event cap is 100,000. Exceeding it throws an exception. Selectively dropping oversized realizations would bias inference. Both simulators take a caller-owned stream with an open-interval `uniform()` draw.

## Evidence on a later record

Choose one or more numerator models before the monitored record. Fit them on earlier data or use external estimates. Include the training events in the new history. Keep the time coordinates, forcing origin and units unchanged.

```cpp
#include <klimax/triggering/evidence.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace klimax::triggering;
  Catalogue record(Window(0,20), {5,10,10.005,10.01,10.015,10.019,10.022,10.025});
  std::array fixed{Alternative{Kernel(.025), {.85,{.3}}}};
  Evidence monitor(record,fixed);
  if (auto t = monitor.first_crossing(.05))
    std::cout << "Poisson family rejected by time " << *t << '\n';
  std::cout << "terminal log evidence " << monitor.terminal().log_e() << '\n';
  auto components = monitor.confidence(std::array{Kernel(.025),Kernel(1)}, .05);
  std::cout << components.size() << " supported kernel components\n";
}
```

At each event and once after the final silence, `Evidence` compares a weighted mixture $Q_t$ of **whole path densities** with the maximal Poisson likelihood through that time,

$$
E_t=\frac{Q_t}{\sup_\mu L_t(0,\mu)}.
$$

The denominator re-estimates each background amplitude from prefix counts and exposure only. The fixed models retain positive baseline rates for all groups. An event exactly at the start of a previously unexposed group leads to an unbounded null likelihood and is rejected. Prefix values depend only on that prefix, although the API computes them in a batch.

Under any particular null the denominator dominates its likelihood. The corresponding simple likelihood ratio is a nonnegative martingale, or a supermartingale if the null lacks full support. Hence the probability of **ever** crossing $1/\alpha$ under that null is at most $\alpha$ by Ville's inequality. The supremum-normalized process need not itself be a martingale. A crossing signals incompatibility with the specified forced Poisson family. It cannot identify the cause or establish $n\ge1$.

At the terminal time `confidence(menu,alpha)` retains masses for which at least one candidate kernel and some background give likelihood at least $\alpha Q_b$. Report the **union** of the labelled components, preserving any gaps. If the actual conditional law is in this family, the chance of excluding its mass is at most $\alpha$ by the likelihood-ratio expectation bound. The argument is conditional on the past and requires a genuine held-out numerator. It can be conservative. Unmodelled triggering timescales and observation changes break the interpretation. This is a point-process application of [Wasserman, Ramdas and Balakrishnan's universal inference](https://arxiv.org/abs/1912.11436) and [anytime-valid likelihood reasoning](https://arxiv.org/abs/2009.03167).

## Ridgecrest worked example

[Atterholt, Wilding and Ross (2025)](https://doi.org/10.1093/gji/ggaf001) describe the long-term seismic record. Use their [v2 CaltechDATA release](https://data.caltech.edu/records/5af05-cah73), DOI 10.22002/5af05-cah73. The [hypocentre CSV](https://data.caltech.edu/api/records/5af05-cah73/files/AWR_Hypocenter_Catalog_v2.csv/content) contains 222,864 rows. Its published MD5 is `9c0feed366771d17e1cdbe93b4e1fe35`. The driver checks SHA-256 `fa87745528bddc66e7b1d25a94cba8d2448d38f67c6157c566ae451a84fa3ea8`.

Use days from 2019-07-06 03:19:53 UTC, the [USGS M7.1 origin](https://earthquake.usgs.gov/earthquakes/eventpage/us38457511/technical) at whole-second precision. Keep all locations and use the file's `magnitude_gamma` as a selection variable. No conversion to moment magnitude is assumed. The first day has exceptionally high activity and is omitted in the primary analysis. Its removal cannot guarantee completeness thereafter.

| Selection ID | Change | History before day 2 | Train $[2,30)$ | Test $[30,90)$ |
|---|---|---:|---:|---:|
| 0 | Primary, day 1 onward, magnitude proxy at least 2.5 | 111 | 473 | 111 |
| 1 | Omit events within one second of their immediately preceding entry | 111 | 473 | 110 |
| 2 | Raise the threshold to 3.0 | 31 | 128 | 27 |
| 3 | Include day 0 as additional prior history | 749 | 473 | 111 |
| 4 | Start with empty prior history on day 2 | 0 | 473 | 111 |

At test time all retained events preceding day 30 supply the conditional history. The six delay candidates are single exponentials of mean 5 minutes, 1 hour, 6 hours, 1 day and 7 days, then an equal-mass mixture of the first four. They have indices 0 to 5. Compare three deterministic forcing choices.

| Background ID | Forcing | Best kernel on primary training data | Fitted $n$ | Profile support | Mean attribution | Twice gain |
|---|---|---|---:|---|---:|---:|
| 0 | Constant | 1 day | 0.838 | [0.738, 0.942] | 0.951 | 366.15 |
| 1 | Omori shape $(1+t/0.1)^{-1}$ | Mixture | 0.331 | [0.211, 0.463] | 0.347 | 38.17 |
| 2 | Separate rates on days 2–4, 4–8, 8–16, 16–30 | Mixture | 0.385 | [0.258, 0.522] | 0.403 | 49.49 |

The support cutoff is 3.84145882069 on twice the log likelihood drop for the selected kernel. Its use is descriptive. The constant fit attributes most events to past activity because an event-rich early history can explain the subsequent decline. With the Omori shape, the background itself can account for much of that decline. For the stricter magnitude cutoff the three masses are 0.807, 0.311 and 0.228.

For each of selections 0 and 2 and each forcing, 999 count-conditioned Poisson simulations repeat the entire six-way search with `calx::random::Stream(18103,id,background,0)`. On the primary selection no replicate reaches the observed gain for any of the three forcings. The resulting rank probability is 0.001 in each case, the smallest resolvable value. At the stricter cutoff the respective probabilities are 0.001, 0.001 and 0.003. These are individual comparisons with no adjustment across forcings or catalogue choices.

### Can the training models predict the next 60 days?

Background 2 has no specified later rate, so its analysis ends at day 30. For the others fix each candidate's test intensity at 95% of its fitted model plus 5% of the Poisson model fitted on training data. This blend ensures positive baseline support. Only the conditional state changes as new events arrive. Compare two questions.

* Does the selected blended model outscore the training Poisson fit on the subsequent record? The metric is the difference of held-out path log likelihoods, including all quiet time.
* Can an equal mixture of the six fixed path densities outperform **every** Poisson rate amplitude for that forcing? Monitor $\log E_t$ at events and at the endpoint. The crossing threshold is $\log(20)$ at $\alpha=0.05$. Also invert the likelihood at the endpoint to give 95% confidence sets under the model assumptions above. All unions below are connected.

| Selection | Background | Log score gain | Final $\log E$ | Maximum $\log E$ | First crossing day | Terminal mass set |
|---|---|---:|---:|---:|---:|---|
| Primary | Constant | 653.55 | −3.80 | 0.19 | None | [0, 1.558] |
| Primary | Omori | 28.68 | 5.71 | 12.99 | 47.743 | [0.00376, 0.9980] |
| Short spacing omitted | Omori | 26.62 | 3.74 | 10.57 | 47.744 | [0.00104, 1.0512] |
| Threshold 3.0 | Omori | 5.72 | −0.70 | 1.96 | None | [0, 1.1214] |
| Day 0 included | Omori | 29.77 | 6.63 | 13.43 | 47.743 | [0.00539, 0.9545] |
| Empty initial history | Omori | 27.12 | 3.98 | 12.25 | 47.744 | [0.00122, 1.0705] |

For a constant background the training Poisson rate extrapolates very poorly. The large log score improvement disappears once the Poisson rate can adapt to the new interval. For the Omori forcing the primary mass set narrowly excludes one. Two entries, `awr_066759` and `awr_066760`, are timestamped just one millisecond apart on 2019-08-14. Omitting the latter as a sensitivity check moves the upper edge above one. There is no assumption that either entry is spurious. Starting with empty prior history also moves the edge across one.

The evidence for clustering is much more robust here than any conclusion about proximity to a branching transition. Event detection, location aggregation, magnitudes, timing errors and the chosen delay menu all matter. This retrospective exploration cannot establish the causal origin of a cluster. The crossing days summarize the example and have no prospective warning interpretation.

### Reproduce and verify

Run from the outer repository. The optional public-data example uses Python 3, NumPy, SciPy and curl. The checked builds used NumPy 2.1.3 and SciPy 1.15.3. No network access or Python packages are required for the C++ tests.

```sh
build=build/earth-next/klimax-next/reproduce
mkdir -p "$build/tmp" "$build/cache"
export TMPDIR="$PWD/$build/tmp" PYTHONPYCACHEPREFIX="$PWD/$build/cache"
cmake -S foundations/klimax -B "$build" -DKLIMAX_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" -j2 --target check_klimax_triggering check_klimax_triggering_calibration example_klimax_triggering
ctest --test-dir "$build" -R '^check_klimax_triggering' --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 foundations/klimax/triggering/examples/ridgecrest.py \
  "$build/example_klimax_triggering" --cache "$build/cache" --download --repetitions 999
```

On subsequent runs omit `--download`. Use `--repetitions 0` to skip null simulation. [ridgecrest.cpp](examples/ridgecrest.cpp) reads the dated selections from [ridgecrest.py](examples/ridgecrest.py). Output lines begin with a tag, selection ID and background ID.

| Tag | Remaining columns |
|---|---|
| `train` | Count, kernel ID, mass, log likelihood, twice gain, support endpoints, mean attribution, exponential distance, exposure $B$, profile information, fitted rates |
| `null` | Exceedances including ties, simulation count, rank probability |
| `test` | Count, log score gain, exponential distance, terminal integrated gap, final and maximum log evidence, first crossing day or −1 |
| `band` | Kernel ID and endpoints of one nonempty component |

The Python reference checks **336** numerical outputs. It forms dense event-pair matrices and integrates each parent separately, jointly optimizes all nonnegative component exposures with L-BFGS-B, refines the free score equations and checks the active constraints. A full Hessian with nuisance coordinates projected out supplies curvature. Brent roots give profile endpoints. Independent cumulative path sums and log-sum-exp mixtures check the evidence and sets. The comparison uses relative tolerance $2\times10^{-7}$ and absolute tolerance $2\times10^{-8}$. For the null lines Python checks the rank formula only. The [calibration tests](tests/check_calibration.cpp) check random draws against analytical expectations, the false signal from a changing background, and prefix causality.

## Cost, limits and further research

* With $N$ observations, $H$ previous events, $J$ modes and $L$ segments, constructing a likelihood takes $O((H+N)J+N\log L+L)$ time. Storage is linear in the input. For $G$ amplitude groups each inner Newton iteration across groups costs $O(N+G)$. Inner and outer solves have 100-iteration limits and report nonconvergence. Searching $K$ kernels requires $K$ such fits for each record, including each simulation. The independent event-pair reference is intentionally quadratic.
* Supply times relative to a nearby epoch. Rounding can collapse distinct events or simulated draws. Invalid order, a predicted zero intensity at an observed event, or a simulated time that cannot be resolved causes an exception. A zero rate on an empty segment can be valid. The evidence numerator has a stricter positive-rate requirement.
* [Filimonov and Sornette](https://arxiv.org/abs/1308.6756) examine spurious near-critical fits under regime changes. [Kumazawa and Ogata](https://arxiv.org/abs/1412.1922) study nonstationary epidemic-type aftershock models. Here the forcing and finite kernel menu must be fixed in advance for formal inference. There is no spatial interaction model, magnitude-dependent productivity, hidden random intensity or fitted changepoint.
* [Sornette's 2026 preprint](https://arxiv.org/abs/2610.35159) studies identification of transient supercriticality. The present fit estimates one productivity per interval and cannot localize transitions within it. Herrera-Marín's 2026 preprints on [long memory](https://arxiv.org/abs/2609.38267) and [nearly unstable heavy-tailed processes](https://arxiv.org/abs/2609.38268) examine how much a finite record can reveal about the branching margin. A short list of exponentials places strong restrictions on the unobserved tail. If very long delays are plausible, vary that assumption before interpreting any apparent margin below one.
