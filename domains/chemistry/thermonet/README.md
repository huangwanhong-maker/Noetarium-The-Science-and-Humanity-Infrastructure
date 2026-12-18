# Thermochemical networks

What should three measurements imply when two independent routes to the same reaction disagree? How much would another pressure measurement improve a melting-point estimate if it shared a calibration with previous readings?

`chemistry::thermonet` fits a common set of state functions to calorimetry, heat capacities, equilibrium data and reversible reaction rates. It propagates correlations to predictions, separates estimable differences from unknown absolute reference levels, and reports disagreement in the units of the supplied uncertainty model.

The [vanillin example](examples/vanillin.cpp) uses 81 measured vapor pressures and two calorimetric enthalpies to predict a melting temperature of **356.57 K** and a fusion enthalpy of **23.17 kJ/mol**. The two withheld measurements are 355.7 K and 22.9 kJ/mol. The pressure series come from the same paper. Keep that dependence in mind when interpreting the comparison.

| Task | Header and main entry points |
|---|---|
| Define a common thermal convention for balanced reactions | [thermal.hpp](include/chemistry/thermonet/thermal.hpp) · `ThermalModel`, `Property` |
| Reconcile inconsistent and correlated evidence | [reconcile.hpp](include/chemistry/thermonet/reconcile.hpp) · `Fit`, `Anchor`, `Estimate`, `Closure` |
| Predict another experiment and propagate uncertainty through an equilibrium root | [prediction.hpp](include/chemistry/thermonet/prediction.hpp) · `forecast`, `audit`, `design`, `crossing` |
| Estimate consistent forward and reverse rates | [rates.hpp](include/chemistry/thermonet/rates.hpp) · `RateNetwork` |

## A closed cycle with one discrepant route

The following synthetic example assigns three states the same conserved composition. All reaction enthalpies are in J/mol. Two successive measured steps sum to 30, while the direct observation is 33. The independent standard uncertainties are 1 J/mol each.

```cpp
#include <chemistry/thermonet/reconcile.hpp>
#include <iostream>

int main() {
  using namespace chemistry::thermonet;
  ThermalModel m({{"A",{1}}, {"B",{1}}, {"C",{1}}}, 300, 250, 400);
  auto h = [&](Vector nu) { return m.reaction(nu, Property::enthalpy, 300); };
  auto ab = h({-1,1,0}), bc = h({0,-1,1}), ac = h({-1,0,1});
  std::vector<Observation> evidence{
      {{ab,1},10}, {{bc,1},20}, {{ac,1},33}};
  Fit fit(evidence);
  auto first = fit.estimate(ab);
  auto next = fit.estimate(bc);
  std::cout << first.value << " + " << next.value << " = "
            << fit.estimate(ac).value << " J/mol\n";
  std::cout << "covariance " << covariance(first, next)
            << ", chi-square " << fit.chi_square() << '\n';
  std::cout << "absolute H(A) identified "
            << fit.identifiable(m.standard(0, Property::enthalpy, 300)) << '\n';
}
```

The reconciled estimates are 11, 21 and 32. Each has standard error $\sqrt{2/3}$. The first two have covariance $-1/3$, so the variance of their sum is $2/3$. Ignoring that covariance doubles the variance. The sole independent closure has discrepancy $3/\sqrt{3}$ in absolute value, giving $\chi^2=3$ on one degree of freedom. No combination of these measurements determines the absolute enthalpy of state A.

## Thermal coordinates, balance and units

Use one order of species, one parameterization and consistent standard states for all rows in a fit. Each species has a unique name and the same list of conserved component columns, for example C, H, O and charge. Element counts and signed charges are supplied by the caller. `reaction` checks all columns, taking products positive and reactants negative. Only supplied conservation laws are checked. `standard` supplies individual species rows for measurements or exact anchors. An anchor specifies a **known** linear combination. A measured reference value with uncertainty belongs in the observations.

Temperatures use K. Enthalpy and Gibbs energy use J/mol, entropy and heat capacity J/(mol K). Use natural logarithms of dimensionless equilibrium constants. The mole of reaction follows the supplied equation. Scaling the stoichiometry scales all molar differences and $\ln K$ by the same factor. The equations use the [IUPAC standard equilibrium constant](https://goldbook.iupac.org/terms/view/S05915).

For reference temperature $T_0$, write $x=(T-T_0)/T_0$. A state has coordinates $(H_0/T_0,S_0,c_0,\ldots,c_p)$ with $p=0,1,2$. All coordinates thus share the same physical dimensions. The thermal law integrates the heat capacity at constant standard pressure,

$$
C_p(T)=\sum_{j=0}^p c_j x^j,\qquad
H(T)=H_0+T_0\sum_j c_j\frac{x^{j+1}}{j+1},
\qquad
S(T)=S_0+\sum_j c_j F_j(x).
$$

Here $F_0=\ln(1+x)$ and $F_{j+1}=x^{j+1}/(j+1)-F_j$. This integrates $x^j/(1+x)$. Gibbs energy is $G=H-TS$ and $\ln K^\circ=-\Delta G^\circ/(RT)$. Near the reference temperature, the Gibbs coefficient multiplying $c_j$ starts at order $x^{j+2}$. The implementation integrates the geometric series directly through 32 terms for $|x|<1/4$ to avoid losing these small differences. The derivative identities $dH/dT=C_p$, $dG/dT=-S$ and $d\ln K^\circ/dT=\Delta H^\circ/(RT^2)$ hold within each smooth phase. Hess cycles close at every temperature since all paths use the same state functions.

The constructor takes species, reference temperature, a closed validity interval and optional heat-capacity degree. Use separate species for separate phases, including metastable branches. The interval guard cannot establish phase stability or heat-capacity positivity. Absolute data require a consistent reference convention. For example, changing elemental reference states with temperature requires their heat capacities as well. The [NIST water tables](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7732185&Mask=3&Units=SI) illustrate the distinct reference offsets and units in Shomate data. Convert tabulated properties before assembling rows. The [molecular thermochemistry module](../../molecular-science/thermochemistry/) evaluates NASA polynomials and molecular partition functions directly.

## Measurement errors and identifiability

An `Observation` combines an `Instrument{row, sigma, shared}` with a measured value. Write the experiment as

$$
y=X\theta + U b+D\epsilon,\qquad B\theta=d,
\qquad \operatorname{Cov}(y)=D^2+UU^\top.
$$

* The row of $X$ is a thermal functional. A linear combination can also encode a measured enthalpy increment or a reference difference.
* The private standard uncertainty $\sigma_i=D_{ii}$ is finite and strictly positive. Errors $\epsilon$ are independent with unit variance.
* `shared` gives the signed row of $U$ in the same measurement units. Each column is a common unit-variance source $b_j$ independent of the others and of $\epsilon$. A shared zero-point shift, a common calibration scale after linearization, or the subtraction of a reference can induce different signs. If the quoted uncertainty already includes this source, subtract its variance before setting the private term.
* Empty loadings mean zero. All nonempty loading vectors, including future readings, must have the same length and preserve column meaning. Reserve an all-zero column in training for a new independent calibration shared only among future readings.
* Exact anchors define $B\theta=d$. Consistent redundant anchors are permitted. Anchor residuals are checked separately after unit-row normalization. The tolerance multiplies the sum of absolute terms in each equation, with a scale floor of one in parameter units. Inconsistent or numerically unresolved constraints raise an exception.

The computation minimizes $\lVert D^{-1}(X\theta+Ub-y)\rVert^2+\lVert b\rVert^2$ subject to the anchors. Eliminating $b$ gives generalized least squares with the covariance above. The augmented problem also gives the conditional mean of each calibration offset. See [Bates et al. on penalized least squares in mixed models](https://www.jstatsoft.org/article/view/v067i01). Here the loadings are prescribed. The code does not fit variance components.

Column-pivoted Householder QR of the transposed normalized anchors produces a particular solution $\theta_0$ and an orthonormal free frame $N$. QR on the transposed, normalized rows of $XN$ separates the estimable span from remaining gauge directions. A third pivoted QR solves the augmented weighted equations on the estimable span with column scaling. This avoids forming a normal matrix. `rank()` counts learned thermal directions, `anchor_rank()` counts exact ones, and `unresolved()` returns the remaining directions as columns. `estimate(row)` refuses a contrast that projects onto those unresolved directions beyond the relative rank tolerance.

For each estimate the library returns its value, standard error, derivatives with respect to the raw measurements and signed error contributions. If $w$ is the vector of derivatives, the contributions for a physical contrast are $Dw$ and $U^\top w$. For a readout containing loadings $u$ the latter becomes $U^\top w-u$. `covariance(a,b)` takes inner products of these contributions for **two estimates from the same fit**. Use the squared contributions to attribute variance, preserving the source grouping. An influence weight alone is a derivative and can be negative.

The trailing orthogonal columns of the augmented QR produce `closure(i)`. Each gives raw weights $\lambda$ such that $\lambda^\top XN=0$ and $\lambda^\top(D^2+UU^\top)\lambda=1$. The returned expectation is $\lambda^\top X\theta_0$. The squared standardized residuals sum to `chi_square()`. This basis is nonunique and can mix units and temperatures. Its dimension is the number of measurements less the learned thermal rank. A Gaussian interpretation needs a suitable model with known covariance. The code never rescales uncertainties from the observed discrepancy.

## Predicting measurements and choosing experiments

Suppose a sensor has a common offset of standard deviation 3 and private errors of standard deviation 1. Two readings do little to resolve an absolute quantity if both contain the same offset.

```cpp
#include <chemistry/thermonet/prediction.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace chemistry::thermonet;
  Instrument same{{1},1,{3}}, independent{{1},1,{0}};
  std::vector<Observation> observations{{same,9}, {same,11}};
  Fit fit(observations);
  Vector target{1};
  for (const auto& candidate : {same,independent}) {
    auto d = design(fit,target,std::array{candidate});
    auto p = forecast(fit,std::array{candidate});
    std::cout << "future reading SD " << std::sqrt(p.covariance(0,0))
              << ", updated physical SD " << d.posterior_sd << '\n';
  }
}
```

The repeated sensor predicts another reading more precisely because its offset persists. The independent instrument improves the physical estimate much more. `forecast` returns the joint mean and covariance of future readings, including their private errors. `audit` reports observed minus predicted residuals, marginal standardized scores, joint Mahalanobis discrepancy and Gaussian negative log likelihood. Hold out all readings from a method before fitting to test transfer across methods. A held-out block may still share named calibration sources with training data. Compare likelihoods only in identical observation coordinates and units.

For a target and proposed readings with cross-covariance $c$ and predictive covariance $V$, `design` solves $Vw=c$. The innovation weights $w$ update the central estimate. For numerical stability the posterior variance is evaluated as the squared norm of remaining noise coefficients, including new private errors. This is equivalent to subtracting $c^\top V^{-1}c$ from the prior variance. Designs here require identifiable targets and identifiable proposed rows. They compare batch precision under fixed error assumptions. [Hainy et al. (2025)](https://arxiv.org/abs/2504.17651) discuss convex optimization over correlated design choices.

For a specified equilibrium constant `crossing` bisects a bracket of $\Delta G^\circ(T)+RT\ln K_\mathrm{target}=0$. The default target is one, appropriate for a two-phase transition at the chosen standard state. At a simple root the first-order responses are

$$
\delta T=\frac{\delta\Delta G^\circ}{\Delta S^\circ-R\ln K_\mathrm{target}},
\qquad
\delta\Delta H_\mathrm{root}^\circ
=\delta\Delta H^\circ+\Delta C_p^\circ\,\delta T.
$$

The returned enthalpy thus includes movement of the evaluation point. The temperature gradient can be passed to `design` for local comparisons. These standard errors use the [first-order law of propagation of uncertainty](https://www.nist.gov/pml/nist-technical-note-1297/nist-tn-1297-appendix-law-propagation-uncertainty). Supply a bracket isolating a physically relevant root. Same-sign endpoints, two zero endpoints and numerically unresolved slopes are rejected. The method cannot establish uniqueness inside a bracket. Close to tangencies or phase changes, a full nonlinear uncertainty analysis can be necessary.

## Reconciling reversible gas rates

For elementary ideal-gas mass action in mol/m³ and seconds, let $\Delta\nu$ be the net change in molecular stoichiometry. Because the standard concentration is $p^\circ/(RT)$,

$$
\ln K^\circ=\ln k_f-\ln k_r+\Delta\nu\ln(RT/p^\circ).
$$

The logarithms of dimensional coefficients denote logarithms of their numerical values in those consistent units. `log_equilibrium_from_rates` applies the conversion without forming an extreme ratio. The pressure input is in Pa, default 100,000 Pa. For a measured pair introduce one free log geometric mean $\tau_i$. Put the positive and negative halves of the thermal $\ln K^\circ$ row on the forward and reverse observations respectively. Add coefficient one on $\tau_i$ to both rows and transfer the known standard-state offsets to the measured side. Each step may have its own temperature. No temperature dependence of the kinetic scale is assumed.

```cpp
#include <chemistry/thermonet/rates.hpp>
#include <iostream>

int main() {
  using namespace chemistry::thermonet;
  ThermalModel m({{"A",{1}}, {"B",{1}}, {"C",{1}}}, 300, 270, 350);
  // Each reading supplies k and its private standard error in ln k.
  std::vector<RatePair> steps{
      {{-1,1,0},300,{3,.12},{1,.04}},
      {{0,-1,1},300,{5,.08},{2,.10}},
      {{1,0,-1},300,{1,.06},{6,.05}}};
  RateNetwork net(m,steps);
  double product = 1;
  for (std::size_t i=0; i<steps.size(); ++i) {
    auto pair = net.pair(i);
    product *= std::exp(pair.log_forward.value - pair.log_reverse.value);
  }
  std::cout << "cycle product " << product << '\n';
}
```

The three measured ratios multiply to 1.25. The reconciled ratios multiply to one because the signed stoichiometries sum to zero at the same temperature. This is the Wegscheider condition. Corrections depend on log-rate uncertainties and source correlations. `RateNetwork` also accepts thermal observations and anchors. `joint()` orders the data as consecutive forward/reverse pairs followed by thermal measurements. Rate derivatives refer to the measured log coefficients. `pair` returns estimates on the log scale and their covariance. Exponentiating a fitted log value gives a central rate, with asymmetric uncertainties when transformed to the original scale.

This is a consistency test for reversible elementary steps. Apparent rates from lumped mechanisms, nonideal activities, driven open systems or ratios around a loop at different temperatures require more modelling. Use [the reaction module](../../molecular-science/reactions/) for forward dynamics and [Polimeno et al. (2025)](https://arxiv.org/abs/2412.07048) for the connection between consistent forward/reverse rates and equilibrium fluctuations.

## Public measurement study

### Reproduce from the repository root

The C++ checks run offline. The optional study uses Python, NumPy, SciPy and curl. Use an ignored build directory and download the 58,072-byte record on the first run.

```sh
build=build/earth-next/chem-next/reproduce
mkdir -p "$build/tmp" "$build/cache"
export TMPDIR="$PWD/$build/tmp" PYTHONPYCACHEPREFIX="$PWD/$build/cache"
cmake -S domains/chemistry -B "$build" -DCMAKE_BUILD_TYPE=Release -DCHEMISTRY_CHECKS=ON
cmake --build "$build" -j2 --target check_chemistry_thermonet check_chemistry_thermonet_inference example_chemistry_thermonet
ctest --test-dir "$build" -R '^check_chemistry_thermonet' --output-on-failure
python3 domains/chemistry/thermonet/examples/vanillin.py \
    "$build/example_chemistry_thermonet" --cache "$build/data" --download
```

Remove `--download` to repeat offline after caching. The [reader and independent oracle](examples/vanillin.py) verify the DOI and SHA-256 of the [ThermoML JSON](https://trc.nist.gov/ThermoML/10.1016/j.jct.2018.07.023.json) before passing rows to the [C++ study](examples/vanillin.cpp). The pinned digest is `d3d2eaf13daac4b4276682177cae5c145be515bede12ac279d3a3d9969c4d688`. The source record and converted data stay outside the module.

Data distributed through the Journal of Chemical Thermodynamics ThermoML Archive. The original work is Almeida et al., [*Volatility and thermodynamic stability of vanillin*](https://doi.org/10.1016/j.jct.2018.07.023), volume 128, 45–54 (2019). See the [NIST/TRC article record](https://trc.nist.gov/ThermoML/10.1016/j.jct.2018.07.023.html), [ThermoML archive conventions](https://www.nist.gov/mml/acmd/trc/thermoml) and Frenkel et al., [IUPAC ThermoML specification](https://doi.org/10.1351/pac200678030541), *Pure and Applied Chemistry* 78, 541–612 (2006). NIST/TRC checks representation and completeness. The archived numbers have no implied independent critical evaluation.

### What goes into the fit

| ThermoML table | Observation | Use |
|---|---|---|
| 1 | Normal melting temperature 355.7 K, expanded uncertainty 0.5 K | Withheld |
| 2 | Fusion enthalpy 22.9 kJ/mol, expanded uncertainty 0.9 kJ/mol | Withheld |
| 3 | Crystal to gas enthalpy 99.7 kJ/mol at 298.15 K | Calorimetry |
| 4 | Liquid to gas enthalpy 74.92 kJ/mol at 375.81 K | Calorimetry |
| 5 | 16 static crystal vapor pressures, 320.95–350.70 K | Equilibrium |
| 6 | 30 static liquid vapor pressures, 324.92–382.26 K | Equilibrium including supercooled liquid |
| 7 | 35 crystal pressures by Knudsen effusion, 303.13–325.20 K | Equilibrium and separate method holdout |

The article abstract discusses calorimetric values at 298.15 K. **Table 4 attaches the archived liquid enthalpy to 375.81 K**. The calculation uses the row's own temperature and performs its own thermal integration. It does not insert any additional derived 298.15 K estimates from the article.

Crystal, liquid and gas are separate states with composition C₈H₈O₃. The fit uses $T_0=340$ K, a 290–390 K interval and a 345–365 K melting bracket. Vapor pressure in kPa gives $\ln K=\ln(p/100)$ under ideal vapor and unit condensed-phase activity. The small condensed-phase pressure correction, vapor nonideality and temperature measurement error are neglected. The comparison treats the difference between normal melting pressure and 1 bar as negligible. The transition occurs where crystal and liquid have equal Gibbs energies, equivalently where the two predicted log vapor-pressure curves cross. The sublimation enthalpy minus the vaporization enthalpy **at that temperature** gives the fusion enthalpy.

The archive reports expanded 95% uncertainties. The example divides by 1.959964 under a normal approximation, then uses $u(\ln p)\simeq u(p)/p$. The baseline treats observations as independent. One sensitivity run assigns 25% of each pressure variance to a common source within each method, preserving its marginal variance. Both static series share a source. The effusion series shares a separate source. This is a scenario because the record does not identify a complete covariance matrix. The fit retains repeated readings, including those at identical temperatures.

### Results

Temperatures below are in K, enthalpies in kJ/mol. The ± terms on predictions are model-conditional **one-standard-error** values. The measured expanded uncertainties above are on a different scale.

| Heat-capacity model | Observations | Thermal rank | Discrepancy / df | Melting temperature | Fusion enthalpy |
|---|---|---:|---:|---:|---:|
| Constant | All training data | 6 | 7.58 / 77 | 356.57 ± 0.71 | 23.17 ± 1.03 |
| Constant | Pressures only | 6 | 5.67 / 75 | 356.22 ± 0.82 | 24.18 ± 1.54 |
| Constant | Shared pressure errors | 6 | 9.02 / 77 | 356.38 ± 0.66 | 23.50 ± 1.00 |
| Linear | All training data | 8 | 6.64 / 75 | 355.76 ± 1.01 | 25.92 ± 2.88 |
| Quadratic | All training data | 10 | 6.44 / 73 | 355.62 ± 1.64 | 26.87 ± 7.28 |

The baseline misses the two held-out values by +0.87 K and +0.27 kJ/mol. In a separate test, excluding all 35 effusion points before fitting gives a joint predictive discrepancy of 3.34 for that block. These very low discrepancies suggest substantial dependence, conservative uncertainty estimates, or both. No empirical uncertainty shrinkage is applied. In particular the shared source scenario can reduce uncertainty in a **difference** between static series. The higher-degree models move the central melting prediction toward the observation while losing precision in the slope difference that determines latent heat. This single study cannot establish which heat-capacity model is generally preferable.

The example also considers one hypothetical independent liquid-vapor pressure measurement at 355 K with standard error 0.01 in $\ln K$. The projected baseline temperature uncertainty falls from 0.712 to 0.709 K. This local design estimate assumes fixed covariance.

### Independent validation and limits

The Python oracle uses only the two independent phase differences, a **350 K** basis, numerical quadrature for the heat-capacity integrals, explicit observation covariance, Cholesky whitening and LAPACK SVD. It uses Brent's method for the root, extrapolated centered finite differences for both outputs, and an augmented refit for the proposed measurement. Five scenarios compare 95 outputs including the split by instrument. The [thermal checks](tests/check_thermonet.cpp) compare the integrated polynomials with analytic antiderivatives, test one representable step away from the reference, and project a rate loop directly with its full covariance. The [inference checks](tests/check_inference.cpp) include 48 randomized conditional refits with correlated errors, nonzero anchors, unit changes, source sign reversal and unidentifiable contrasts.

The code targets small dense evidence networks. With $n$ observations, $p$ thermal parameters, $q$ shared sources and $a$ exact constraints, leading storage is $O(p^2+ap+(n+q)(p+q))$. A fit costs at most $O(p^3+ap^2+(n+q)(p+q)^2)$ arithmetic operations. Evaluating a contrast applies the stored orthogonal transformations. A batch of $k$ predictions also needs $O(k^2(n+q))$ covariance work and a cubic factorization for scoring or design. `Options` defaults to a relative rank tolerance of $10^{-11}$ and 4,194,304 entries per dense workspace. Finite positive independent errors are required even in the presence of a common mode. Ill-conditioned weighted fits, singular predictive correlations, unidentifiable requests and invalid brackets raise exceptions. The model assumes the chosen temperature basis is adequate and the error loadings are known. It cannot infer missing phases, resolve a transcription dispute or infer reaction pathways.

## Research context

* [Active Thermochemical Tables](https://atct.anl.gov/) reconcile interdependent experimental and theoretical evidence. Their species pages expose influential determinations and correlations. A [2026 perspective](https://doi.org/10.1021/acs.jpca.6c03567) discusses covariance-aware reaction uncertainty and versioned access for validation. This module is a local model for explicit user-supplied data. It does not reproduce the ATcT data curation or adjustment procedures.
* [ReSpecTh (2025)](https://www.nature.com/articles/s41597-025-05272-6) connects versioned kinetic, spectroscopic and thermochemical datasets. Derived thermal values can share upstream spectra or calibration standards. Before combining databases, trace common sources and exclude duplicate transformations of a measured quantity.
* [Polimeno et al.](https://arxiv.org/abs/2412.07048) connect kinetic consistency to equilibrium statistics in reacting gases. Here the rate fit enforces ratio identities with uncertainty, leaving the absolute kinetic timescale of each pair free.
* [Correlated optimal design](https://arxiv.org/abs/2103.02989) extends the single-batch comparisons used here to experiment selection. The gain from a new experiment depends on which sources it shares with previous ones.
