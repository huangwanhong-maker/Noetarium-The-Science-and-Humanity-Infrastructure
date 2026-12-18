# Event risk in a changing climate

A fixed event definition can answer questions that a trend in mean temperature leaves open. For example, how often did a Central England winter contain three consecutive nights with a mean regional minimum at or below −7 °C? How does the modeled probability change between two global temperature levels if winter circulation has the same distribution at both?

In [147 observed winters](#central-england-winters) the fitted probabilities are **27.25% and 13.42%**. Adding calendar year reverses the sign of the temperature coefficient. This sensitivity limits what the record alone can establish about the cause.

Use `climate::event_risk` for a binary event or a group of exchangeable trials at a **prespecified threshold**. Use [daily indices](../extremes/) to define the event, [frequency curves](../../climate-risk/hazards.md) for its magnitude or a range of thresholds, and [optimal fingerprinting](../attribution/) to test spatial or temporal response patterns.

## A working comparison

Link the C++20 target `climate::event_risk`. The example draws on invented ensemble counts. The first predictor is a temperature anomaly in °C. The second is a circulation index. A row stores a year, events and trials, and predictors without an intercept. The year identifies the observation and enters the model only when explicitly included as a predictor.

```cpp
#include <climate/event_risk/event_risk.hpp>
#include <array>
#include <iostream>
#include <vector>

int main() {
  using namespace climate::event_risk;
  const std::vector<Record> runs{
    {2001, {1, 20}, {0, -1}}, {2002, {3, 20}, {0, 1}},
    {2003, {4, 20}, {1, -1}}, {2004, {9, 20}, {1, 1}}
  };
  const Options settings{.recalibrate_intercept = true};
  const auto model = fit(runs, settings);
  const std::array target{
    Scenario{{0, -1}, {1, -1}, 3},
    Scenario{{0,  1}, {1,  1}, 1}
  };
  const auto risk = compare(model, target);
  const auto audit = assess_support(model, target);
  std::cout << risk.baseline << " " << risk.comparison << " " << risk.difference
            << " " << risk.ratio.value() << " " << audit.retained_weight << "\n";

  const auto lab = compare_ensembles({0, 100}, {9, 80});
  std::cout << lab.ratio.lower << " " << lab.ratio.upper << "\n";
}
```

The first line gives risks 0.08144 and 0.26047, difference 0.17903, ratio 3.1982 and retained weight 1. The second gives a lower ratio limit of 1.09227 and an infinite upper limit.

`Scenario` pairs two settings within each target stratum. The example gives 75% weight to the negative circulation state under both temperature levels. Weights must be positive and are normalized. Supply a single pair to ask about specific circulation conditions. For nonlinear terms or interactions, compute every column consistently in training and both scenario vectors.

A ratio of **weighted mean probabilities** generally differs from a weighted mean of ratios or the exponential of a logistic coefficient. `compare` computes the first quantity. Use `standardize` with `RiskPair` for probabilities already supplied by another model. Both give the two risks $p_0,p_1$, difference $p_1-p_0$, ratio $p_1/p_0$ and signed fraction $1-p_0/p_1$. An undefined point ratio or fraction is an empty `std::optional`. The fraction can be negative when the event becomes less likely.

## Choosing an analysis

| Evidence and question | Method | Key limitation |
|---|---|---|
| Counts in two experiments, including empty tails | `compare_ensembles` | Independent trials at a common probability within each experiment |
| Probability at specified covariates | `fit` and `Model::probability` | Log odds are linear in the supplied features |
| Risk at a common distribution of weather states | `compare` | The target distribution is part of the question |
| Are these settings represented in the observations? | `support` and `assess_support` | Geometric support can include sparsely observed regions |
| How sensitive is the contrast to the sampled years? | `block_bootstrap` and `percentile` | Approximation depends on temporal dependence, block length and record length |
| What can two marginal risks establish about individual events? | `Contrast::induced`, `prevented`, `necessary` and `sufficient` | Causal interpretation requires identification of both interventional risks |

### Counts with sampling uncertainty

A zero count can coexist with a material underlying probability. Following the [binomial inversion described by NIST](https://nvlpubs.nist.gov/nistpubs/TechnicalNotes/NIST.TN.2119.pdf), compute Clopper–Pearson limits with each of the four tails assigned $(1-c)/4$ for joint confidence $c$. Project this rectangle onto the difference, ratio and signed fraction. Bonferroni gives conservative simultaneous coverage for defined parameters. At 95% joint confidence, 0/100 versus 9/80 gives an upper baseline risk of 0.04287, lower comparison risk 0.04683 and an unbounded upper ratio. The empirical ratio is undefined.

The procedure assumes binomial marginal counts. Replicated days within the same episode, members with shared dependencies and alternative models with distinct biases can violate this assumption. The rectangle does not exploit pairing. [Paciorek et al.](https://arxiv.org/abs/1706.03388) discuss alternative risk-ratio intervals, especially when counts are low.

### Sparse and separated data

For grouped outcomes $y_i$ out of $m_i$, let $x_i$ include the intercept and $p_i=\operatorname{logit}^{-1}(x_i^\top\beta)$. [Firth's bias reduction](https://doi.org/10.1093/biomet/80.1.27) maximizes

$$
\ell(\beta)+\tfrac12\log\det(X^\top W X), \qquad W_{ii}=m_i p_i(1-p_i).
$$

`fit` standardizes covariates with trial weights. Pivoted QR of $\sqrt W X$ supplies the log determinant and row leverages $h_i$. The adjusted score is $X^\top[y-mp+h(1/2-p)]$. A weighted least-squares step with effective successes $y+h/2$ and totals $m+h$, followed by a line search, updates the solution. Optional positive case weights multiply both observed counts and totals. Their absolute scale matters to the penalty. Predictions use standardized coordinates and `coefficients` reports the intercept then slopes in original units.

Separation can drive ordinary logistic estimates to infinity. For a saturated group the Firth estimate is $(y+1/2)/(m+1)$. Shrinkage can inflate mean predictions for rare events. The optional [FLIC correction of Puhr et al.](https://pubmed.ncbi.nlm.nih.gov/28295456/) holds slopes fixed and solves for an intercept shift matching the observed event total. This calibrates the training mean only. When all outcomes agree, the Firth model flags `single_outcome` and FLIC rejects the fit. Such a sample offers little basis for learning a trend. Constant or collinear columns, nonfinite values, unresolved rank, failed steps and nonconvergence throw exceptions.

Inspect `variance_inflation` (diagonal of the inverse trial-weighted predictor correlation matrix) and `leverage` (at the Firth optimum before recalibration). `score` gives mean Bernoulli log loss in nats, Brier score and total deviance against a saturated group model. Hold out whole later periods or independent experiments for evaluation. Grouping preserves the first two scores, while the saturated reference for deviance changes.

### Where assumptions enter the contrast

For standardized query $z$, `support` gives the nearest observed Euclidean distance and solves the linear program

$$
\min_{\lambda_i\ge0,\,\sum_i\lambda_i=1} \left\|z-\sum_i\lambda_i z_i\right\|_\infty .
$$

`inside()` uses a default slack of $10^{-7}$ in standardized units. This checks **joint** support across predictors, including any supplied transformations. The check is intentionally conservative for nonlinear feature embeddings. A point within the convex hull may still lie far from any observation. The dense linear program is intended for modest designs.

`assess_support` reports unsupported counts by arm and jointly retained weight. It offers two different sensitivity analyses.

* `restricted` reweights pairs where **both** settings are represented. This changes the target population and yields an empty value if no pair survives.
* `baseline`, `comparison` and `difference` retain the original weights, hold supported predictions fixed and allow each unsupported probability to range over $[0,1]$. This is a conservative extrapolation range. It excludes parameter and model uncertainty.

For temporal sensitivity, `block_bootstrap` assigns a common independent unit exponential multiplier to each nonoverlapping block of consecutive years. A shorter final block is retained. Weights are rescaled to sum to the row count, the model is refitted and the original target is evaluated. Replicate streams are deterministic given the seed and index. The design adapts [fractional random weighting](https://doi.org/10.1080/00031305.2020.1731599) to time blocks. Positive weights keep the full design represented in small samples. Failures propagate. `percentile` uses linear interpolation at position $(n-1)p$ in sorted draws.

Use one record per consecutive year, including years with zero events. Vary block length and examine whether enough approximately independent blocks remain. Percentile ranges here summarize sampling sensitivity with fixed target strata. Long dependencies across blocks, smooth secular trends, rare events, few blocks, and uncertainty in predictors or the target distribution can invalidate nominal coverage.

## Detection and causal attribution

Detecting a statistical association, comparing two specified forcing experiments and explaining the cause of an individual event require different evidence. To interpret `RiskPair` causally, the two probabilities in every stratum must represent well-defined interventions on the same target population. This generally requires consistency, exchangeability within pre-exposure strata, adequate overlap and defensible measurement or physical modeling of both states. Conditioning on a variable changed by the forcing can block a mechanism or introduce selection bias. The library cannot establish those assumptions from fitted probabilities.

Even with identified marginal risks, two potential outcomes for the same winter are never jointly observed. Write $a=P(Y_0=1)$ and $b=P(Y_1=1)$ within a stratum. The sharp Fréchet bounds there are

$$
\max(0,b-a)\le P(Y_0=0,Y_1=1)\le\min(b,1-a).
$$

`induced` averages these endpoints across the common strata. `prevented` reverses the roles of the two arms. The difference of induced and prevented probabilities equals the risk difference. The conditional bounds `necessary` and `sufficient` divide the induced interval by $p_1$ and $1-p_0$, respectively, when defined. They describe the fractions of comparison events absent at baseline and baseline non-events present under comparison, under the stipulated potential-outcome model. For a particular observed case the required exchangeability and conditioning assumptions need separate justification. See [Tian and Pearl](https://escholarship.org/uc/item/44s6x4c7) and [Hannart and Naveau](https://journals.ametsoc.org/view/journals/clim/31/14/jcli-d-17-0304.1.xml).

For example, risks $(0.1,0.4)$ and $(0.8,0.5)$ at weights 1 and 3 yield an induced interval of $[0.075,0.25]$ even though average risk falls by 0.15. Collapsing the strata first gives $[0,0.375]$. These are **identification bounds**, independent of sampling uncertainty. `compatible_with_no_prevention` checks whether $b\ge a$ in every stratum. Only the **additional assumption** $Y_1\ge Y_0$ for every unit makes the signed fraction equal to the probability of necessity for a comparison event.

### Recent directions

* [Oldham-Dorrington et al. (2026)](https://agupubs.onlinelibrary.wiley.com/doi/full/10.1029/2025GL116869) use circulation imprints to describe the dynamical setting of extremes. The example below uses one observed index to distinguish an event conditioned on circulation from risk averaged over a common circulation distribution. Detailed circulation fields, analog selection and forced changes in circulation require further analysis.
* [Loer et al. (2026 preprint)](https://arxiv.org/abs/2606.02550) use distributional autoencoders for probabilistic storylines. Their proposed emulation of similar weather in other climate states motivates checking joint support and held-out distributions. The present regression supplies a low-dimensional benchmark.
* [Research on extreme-tail assumptions (2026)](https://link.springer.com/article/10.1007/s10584-026-04366-3) examines how choices about tails affect inferred probabilities. Binary modeling avoids specifying the full magnitude tail at a cost. It discards magnitude information and cannot predict probabilities at a new threshold without refitting. Check a range of scientifically motivated thresholds and, where possible, compare with an appropriate magnitude model.

## Central England winters

The [opt-in validation script](tests/validate_winters.py) combines three records. It uses complete December–February winters ending in years $y=1879,\ldots,2025$, including leap days.

1. Define a cold winter if the lowest running three-day mean of [regional daily minima](https://www.metoffice.gov.uk/hadobs/hadcet/data/download.html) within winter is at most −7 °C. The input records tenths of a degree. Compare the three-day sum in integer tenths against −210 to preserve equality. Multiple spells in a winter count once. This illustrative definition concerns regional daily minima, with no inference about any individual site.
2. Average the [HadCRUT5 analysis](https://www.metoffice.gov.uk/hadobs/hadcrut5/data/HadCRUT.5.2.0.0/download.html) global annual anomalies relative to 1961–1990 for years $y-11$ through $y-2$. These are the ten full calendar years ending before that December. The lag avoids including the target winter and the averaging smooths short-term variability. This temperature series combines forced and internal variability.
3. Average December, January and February monthly [CRU North Atlantic Oscillation indices](https://crudata.uea.ac.uk/cru/data/nao/) equally. The station index uses the difference between normalized Gibraltar and southwest Iceland pressures, with 1951–1980 normalization. It measures a circulation pattern relevant to [UK winters](https://weather.metoffice.gov.uk/learn-about/weather/seasons/winter/factors-that-influence-uk-winters). Winter NAO is contemporaneous, so this is a retrospective analysis.

There are **35 events**. FLIC gives a fitted logit of $-1.02941-1.52436G-1.02773N$ for lagged global anomaly $G$ and winter NAO $N$. The intercept shift is −0.02557. Compare $G=-0.25$ and $+0.50$ °C. These are two scenarios within the historical range, with no claim that either isolates human forcing.

| Analysis | Baseline | Comparison | Risk ratio |
|---|---:|---:|---:|
| Same empirical distribution of the 147 winter NAO values | 0.27247 | 0.13419 | 0.49248 |
| Given NAO = −1.5 | 0.70957 | 0.43783 | 0.61703 |
| Omitting the NAO predictor and refitting | 0.26701 | 0.15382 | 0.57607 |

Two baseline settings and four comparison settings lie outside the fitted design hull. Retaining 143 pairs gives a risk ratio of 0.48317. Keeping all 147 and allowing arbitrary risks outside the hull gives a difference range from −0.15121 to −0.11040 under fixed in-hull predictions.

The following equal-tail 95% ranges use 500 weighted refits per block length, seed 8675309. The narrowest range uses just 15 blocks. A narrower interval here does not establish better coverage.

| Block length in winters | Blocks | Standardized risk ratio | Temperature slope per °C |
|---:|---:|---:|---:|
| 1 | 147 | 0.172–0.986 | −3.486 to −0.032 |
| 5 | 30 | 0.184–0.923 | −3.385 to −0.183 |
| 10 | 15 | 0.161–0.836 | −3.359 to −0.431 |

Three further checks change how to read these estimates.

* **Confounding and identifiability.** Adding calendar year raises the temperature VIF from 1.00006 to 5.14959 and changes its log-odds slope to **+1.17927**. A smooth time trend and warming compete to explain change in this record. Neither adjustment set establishes a causal effect.
* **Threshold sensitivity.** At −6 °C the same Python analysis yields 53 events and a standardized ratio of 0.55224. At −8 °C there are 19 events and a ratio of 0.32799. Multiple related thresholds are sensitivity checks, with no separate significance claims.
* **Temporal transfer.** Train through 1995 and score 1996–2025. Four of 30 winters contain the event. Log loss and Brier score are 0.29237 and 0.09355, compared with 0.44387 and 0.13288 for the constant training frequency. Every test winter exceeds the training range of lagged global temperature (minimum test 0.2103 °C versus maximum training 0.1969 °C). The scores measure out-of-range transfer with observed circulation, so they provide limited support for extrapolation to other climates.

### Reproduce

From the repository root, run the offline C++ checks. The optional Python commands use NumPy and SciPy. Only the last command downloads observations, caching the three public files for reuse. The seasonal CSV is optional. Leave all data in the ignored build tree.

```sh
out=build/earth-next/attribution
mkdir -p "$out/tmp"
export TMPDIR="$PWD/$out/tmp" PYTHONDONTWRITEBYTECODE=1
cmake -S domains/climate -B "$out/gcc" -DCLIMATE_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$out/gcc" --target check_climate_event_risk
ctest --test-dir "$out/gcc" -R '^check_climate_event_risk$' --output-on-failure
python3 domains/climate/event_risk/tests/reference.py
python3 domains/climate/event_risk/tests/validate_winters.py \
  "$out/gcc/check_climate_event_risk" --cache "$out" --output "$out/winters.csv"
```

[Independent Python checks](tests/reference.py) differentiate the penalized likelihood by complex steps with a direct determinant, solve for the intercept separately, invert binomial tests using SciPy and bound latent joint tables by linear programming. The public validation also checks the C++ predictions for every winter, contrasts, scores and support against a SciPy Delaunay triangulation. The [offline checks](tests/check_event_risk.cpp) exercise grouping invariance, separation, weighted calibration, limited support, direct enumeration of small ensembles and an analytic weighted bootstrap case.

The SHA-256 of the exact four-column C++ input in this run is `51238753294fc8af38bf76391321105802e677dd09391efbf00bbc6fa0e18a7a`. Historical observations can be revised. Keep the printed digest, input versions and download dates with any derived result. The analysis uses published central estimates and omits reconstruction uncertainty.

### Data acknowledgements

* Met Office (2026), [HadCET v2.1.1.0 daily series, NERC EDS CEDA](https://doi.org/10.5285/31819552d6764b58871507bc20f6b198). Contains public sector information licensed under the [Open Government Licence v3.0](https://www.nationalarchives.gov.uk/doc/open-government-licence/version/3/).
* HadCRUT.5.2.0.0 data were obtained from the [Met Office](https://www.metoffice.gov.uk/hadobs/hadcrut5/) on 18 December 2026 UTC and are © British Crown Copyright, Met Office 2026, provided under an [Open Government Licence](https://www.nationalarchives.gov.uk/doc/open-government-licence/version/3/). See [Morice et al. (2021)](https://doi.org/10.1029/2019JD032361) and the [data terms](https://www.metoffice.gov.uk/hadobs/hadcrut5/terms_and_conditions.html).
* Winter NAO uses the [Climatic Research Unit, University of East Anglia station series](https://crudata.uea.ac.uk/cru/data/nao/), updated from Jones, Jónsson and Wheeler (1997). CRU supplies the database under the [Open Database License](https://opendatacommons.org/licenses/odbl/1.0/) with the [Database Contents License](https://opendatacommons.org/licenses/dbcl/1.0/) for individual contents. Observe attribution and share-alike terms when using derived data.
