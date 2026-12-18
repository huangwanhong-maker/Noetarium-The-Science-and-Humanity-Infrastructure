# Isotope patterns, mass spectra and isotope-ratio inference

Can an instrument distinguish two ions with the same nominal mass? How much of the predicted isotope distribution reached the detector? Do two methods agree within their reported uncertainties? This module connects isotope composition to those three questions.

The C++20 target is `chemistry::isotopes`. Its headers share the namespace `chemistry::isotopes`.

| Header | Use |
|---|---|
| [composition.hpp](include/chemistry/isotopes/composition.hpp) | Build isotope groups, retain labels from a molecular graph, calculate masses and overall moments |
| [patterns.hpp](include/chemistry/isotopes/patterns.hpp) | Compute unresolved nominal envelopes and fine configurations with explicit probability coverage |
| [observation.hpp](include/chemistry/isotopes/observation.hpp) | Integrate instrument lines over channels and estimate a two-source fraction from ion counts |
| [ratios.hpp](include/chemistry/isotopes/ratios.hpp) | Propagate ratio errors and oxygen anomalies, compare two instruments, invert a calibration with uncertain slope |

## Run the examples

From the repository root, with the foundation submodules initialized as in the [chemistry build guide](../README.md), configure the two offline test suites and the [example](examples/isotopes.cpp).

```sh
b="$PWD/build/earth-next/isotope"
mkdir -p "$b/tmp"
export TMPDIR="$b/tmp" PYTHONPYCACHEPREFIX="$b/pycache"
cmake -S domains/chemistry -B "$b/release" -DCMAKE_BUILD_TYPE=Release -DCHEMISTRY_CHECKS=ON
cmake --build "$b/release" --target check_chemistry_isotopes check_chemistry_isotopes_inference example_chemistry_isotopes
ctest --test-dir "$b/release" --output-on-failure -R '^check_chemistry_isotopes'
"$b/release/example_chemistry_isotopes"
```

The optional [independent reference](examples/reference.py) needs Python 3 and NumPy. The first command compares against exhaustive high-precision enumeration of protonated caffeine. The second uses `curl` to fetch three public files, checks pinned SHA-256 digests, and runs the measured cases. Omit `--fetch` to reuse the cache offline. The script reads the required CSV members directly from the archive.

```sh
ref=domains/chemistry/isotopes/examples/reference.py
python3 "$ref" "$b/release/example_chemistry_isotopes"
python3 "$ref" "$b/release/example_chemistry_isotopes" --public "$b/public" --fetch
```

## An unresolved nitrate peak

For a singly negative nitrate ion, the leading two configurations at nominal mass 63 have different substitutions. With the representative fractions in the library, the single nitrogen-15 substitution has $m/z=62.98540134$ and probability 0.00361353. A single oxygen-17 substitution has $m/z=62.99258358$ and probability 0.00113034, including the three equivalent oxygen positions. The unresolved bin centroid is 62.98711267. Its intrinsic standard deviation is 0.00305983 u even before instrumental broadening.

```cpp
#include <chemistry/isotopes/observation.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace chemistry::isotopes;
  Composition nitrate{{element(7), element(8, 3)}, -1};
  const auto coarse = nominal(nitrate, 1);
  std::cout << coarse.peaks.at(1).centroid << ' ' << coarse.retained << '\n';

  const auto resolved = fine(nitrate, {1.});
  if (resolved.stop != Stop::exhausted) return 1;
  const std::array edges{62.5, 62.989, 63.5};
  const auto signal = observe(resolved, edges, {45000.});
  std::cout << signal.probabilities[0] << ' ' << signal.probabilities[1]
            << ' ' << signal.outside << '\n';
}
```

The default executable then poses a separate synthetic question. Suppose 30% of ions in the doublet carry the oxygen substitution and 70% the nitrogen substitution, with all other sites fixed to light isotopes. Integrate the Gaussian response above and below the midpoint, round the expected split to integer counts totaling 1,000, then infer the oxygen fraction.

| Resolving power at the line | Total variation between the two channel profiles | Fitted fraction | Profile interval |
|---:|---:|---:|---:|
| 1,000 | 0.1068 | 0.3034 | 0.0143–0.5935 |
| 5,000 | 0.4979 | 0.2992 | 0.2388–0.3606 |
| 45,000 | 1.0000 | 0.3000 | 0.2721–0.3289 |

At low resolving power the point estimate still looks accurate, while many other fractions are plausible. Merging the two channels into one destroys shape information at every resolving power. The example uses idealized, calibrated intensities and fixed counts. Instrument backgrounds, additional compositions and systematic mass errors can invalidate that likelihood.

## Comparisons with measurements

### Noble-gas electron ionization spectra

The NIST Chemistry WebBook supplies measured [krypton, spectrum 34227](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7439909&Mask=200) and [xenon, spectrum 34169](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7440633&Mask=200), credited to Atlantic Refining Co., Philadelphia, via the NIST Mass Spectrometry Data Center. The script reads the JCAMP-DX relative peak intensities, selects the singly charged nominal windows 78–86 and 124–136, checks the exact set of mass numbers, and normalizes within each window. Peaks at approximately half the mass lie outside this comparison. The C++ model predicts each bin directly from the isotope groups.

| Species | Number of peaks | Total variation | Observed minus predicted mean nominal mass |
|---|---:|---:|---:|
| Kr⁺ | 6 | 0.0038675 | −0.0090412 |
| Xe⁺ | 9 | 0.0046282 | −0.0207473 |

Total variation is half the sum of absolute differences of normalized intensities. The comparison tests nominal pattern agreement under uniform ion response. Relative intensities provide neither independent ion counts nor an uncertainty estimate for mass discrimination. Atomic line positions in these records are nominal, so they cannot validate sub-millidalton masses.

### Atmospheric nitrate measured by two instruments

[Walters et al. (2026)](https://pubmed.ncbi.nlm.nih.gov/41507107/) studied high-resolution aerosol nitrate isotope measurements. W. W. Walters' [public dataset, version 17386838](https://zenodo.org/records/17386838) is available under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The following summaries are independent calculations from the archive's Figures 5 and 6. These files contain processed isotope measurements and reported precision. They support a method comparison without fitting raw ion spectra.

For Figure 5, take the denitrifier isotope-ratio mass spectrometry (IRMS) result as $x$ and the electrospray Orbitrap result as $y$. Use the supplied one-standard-deviation estimates on both axes. Assume independent samples and zero within-pair error correlation for this illustrative fit. The nitrogen scale is AIR and the oxygen scale VSMOW. Omit the six unavailable IRMS oxygen-anomaly entries only from the anomaly fit. Each mean difference is the unweighted average of $y-x$ in per mil (‰).

| Quantity | Pairs | Mean difference (‰) | Slope | Nominal slope SE | Reduced $\chi^2$ |
|---|---:|---:|---:|---:|---:|
| $\delta^{15}$N | 23 | −0.28363 | 1.36627 | 0.08981 | 1.28169 |
| $\delta^{18}$O | 23 | −3.22647 | 0.95521 | 0.05571 | 3.60725 |
| $\Delta^{17}$O | 17 | +0.49522 | 1.04351 | 0.18213 | 0.57529 |

For oxygen-18, a slope near one coexists with a substantial mean offset and excess scatter. Compare the instruments over the observed range of roughly 57–75‰ on the IRMS axis. Extrapolating an intercept at zero would be especially unreliable. Shared laboratory references, within-date correlations, matrix effects and unmodeled sample variation can all affect the reported precision. A reduced $\chi^2$ of 3.61 cautions against using that row's nominal uncertainty for transfer to new samples.

For Figure 6, the linear convention $\Delta^{17}\mathrm O=\delta^{17}\mathrm O-0.52\delta^{18}\mathrm O$ reproduces all 24 reported anomalies to within 0.092‰. Rounding all three displayed values to 0.1‰ permits a maximum discrepancy of 0.126‰. This checks consistency of the reported quantities and convention. The derived anomaly shares information with its inputs, so treat the three quantities as dependent.

## From atomic groups to an ion

`element(z,n,label)` specifies atomic number, count and optional mass number. The supported natural compositions are H, C, N, O, F, Na, Mg, Al, Si, P, S, Cl, K, Ca, Br, Kr and Xe. The small set of central mass and abundance constants comes from [NIST Atomic Weights and Isotopic Compositions](https://physics.nist.gov/cgi-bin/Compositions/stand_alone.pl?ascii=ascii&ele=). For a measured sample use `enriched` with atom fractions in increasing mass-number order or supply `Group` with a custom list of `Nuclide` values. Keep only positive fractions in a manual group. The sum must agree with one within $10^{-12}$. `enriched` removes explicit zeros. The [CIAAW abundance tables](https://www.ciaaw.org/isotopic-abundances.htm) describe terrestrial variation. Representative abundance constants are unsuitable as certified isotope-ratio reference standards.

`composition(graph)` reads a [molecular graph](../../molecular-science/graphs/) directly. Explicit isotope labels survive, attached hydrogens use natural abundance, and formal charges add. It consumes the graph as supplied and performs no bond or ion-formation inference. Multiple groups of the same element can encode different enrichments. Independent draws within each group assume stochastic substitution. Site correlations or clumping require an additional joint model.

Use atomic masses in unified atomic mass units (u, equivalent to Da). For signed charge $z$, the library forms $m_{\rm ion}=\sum m_{\rm atom}-z\,m_e$ using the [2022 CODATA electron mass](https://physics.nist.gov/cuu/pdf/all.pdf). Include the actual adduct atoms in the composition. For a specified light proton adduct add `element(1,1,1)` and increment charge. This convention neglects binding and ionization energies divided by $c^2$. The result differs slightly from adding an independently tabulated bare proton mass. `mz` divides a positive ion mass by $\lvert z\rvert$ and rejects a neutral composition. A neutral mass distribution remains well defined.

`moments` distinguishes the lightest permitted composition, the composition using the most abundant isotope at each site, and the mean and variance over all substitutions. These masses can differ substantially. For xenon the lightest isotope is 124 and the most abundant is 132. For 1,000 natural carbon atoms the most probable configuration includes ten carbon-13 atoms even though carbon-12 predominates at every site.

### Nominal envelopes and fine structure

For group $g$ let $a_{gi}$ be each isotope's mass number, $p_{gi}$ its atom fraction and $n_g$ the atom count. Coefficients of

$$
\prod_g\left(\sum_i p_{gi}\,t^{a_{gi}-a_{g0}}\right)^{n_g}
$$

give probabilities at integer offsets from the lightest composition. `nominal(c,max_shift)` evaluates those coefficients by truncated convolution and exponentiation by squaring. Every exponent is nonnegative, so an upper cutoff preserves all retained coefficients up to rounding and underflow. Skipped mass numbers remain absent. Conditional mass means and variances add under independent products and merge by the law of total variance. This avoids subtracting two nearly equal raw second moments. The returned variance describes intrinsic line spread before instrumental broadening. A bin label is the sum of mass numbers, which can differ from rounded exact mass for larger molecules. At cutoff $K$ the dense worst-case cost is $O((K+1)^2\sum_g\log(1+n_g))$ with linear polynomial storage.

`fine(c,options)` returns a prefix in decreasing probability order. A single configuration has probability

$$
P(k)=\prod_g n_g!\prod_i\frac{p_{gi}^{k_{gi}}}{k_{gi}!},\qquad \sum_i k_{gi}=n_g .
$$

1. In each group the $n_g$ largest quotients $p_i/j$ for integers $j\ge1$ give a mode. The first $\lfloor n_gp_i\rfloor$ quotients for each isotope are at least $1/n_g$. Assign those counts and greedily allocate the remaining atoms.
2. Use a priority queue seeded by the joint mode. Moving one atom from isotope $i$ to isotope $j$ changes probability by the factor $k_i p_j/[(k_j+1)p_i]$. Keep log probabilities and a set of visited count vectors.
3. To reach any target from the mode, move only atoms from surplus coordinates to deficit coordinates. Each such transfer ratio starts at or below one at the mode. The source counts decrease and the destination counts increase along the path. Thus every unseen state has a path through a queued state of at least its probability. This establishes the best-first ordering in exact arithmetic.

The flattened `counts` follow group order and isotope order. Different configurations can coincide in mass. Add their signal in the observation model. `coverage` requests cumulative probability, default 0.999999. A request of 1 continues to exhaustion or a resource limit. `max_peaks` and `max_states` default to 10,000 returned configurations and 200,000 visited configurations. Check `stop` and `retained`. The result never renormalizes a truncated distribution. Memory grows with the visited count times the count-vector width. Log probabilities can survive underflow of individual probabilities. Ties and thresholds extremely close to one are limited by floating-point arithmetic.

The optional reference generates all 2,970 configurations of $\mathrm{C_8H_{10}N_4O_2}$ plus one specified light proton by a direct multinomial product using 46 decimal digits. For requested coverage $1-10^{-9}$, the C++ enumeration returns 108 configurations with omitted probability about $9.48\times10^{-10}$. The reference compares every returned count vector, mass, probability and the first eight nominal probabilities, centroids and variances.

## Observation and source fractions

`observe` integrates a Gaussian for each retained configuration between consecutive mass-channel edges using error functions, including separate tail evaluations. For a calibrated line center $x$ in $m/z$, the full width at half maximum is $x/R(x)$. Choose constant resolving power or the ideal fixed-transient Orbitrap law $R(x)=R_{\rm ref}\sqrt{x_{\rm ref}/x}$. A common ppm offset multiplies line centers by $1+10^{-6}\epsilon$. The response is a simplified intensity model. It omits frequency-domain processing, saturation, ion suppression, asymmetric lines and matrix-dependent sensitivity. `captured`, `outside` and `omitted` separate detector mass, modeled tails beyond the window and unenumerated probability. Their sum is one within numerical precision. Refine the enumeration before interpreting a weak channel comparable to the omitted probability.

`mixture(a,b,counts,deviance)` takes two known nonnegative channel responses per incoming source ion. Their sums $A,B$ include any calibrated throughput losses. The shapes of detected ions are $p=a/A$ and $q=b/B$. Conditional on a fixed observed total, the multinomial log likelihood for the fraction $\eta$ from the second source **among detections** is

$$
\ell(\eta)=\sum_i n_i\log[(1-\eta)p_i+\eta q_i].
$$

The score is monotone decreasing, so endpoint checks and bisection suffice. The incoming fraction is $f=\eta A/[(1-\eta)B+\eta A]$. If $A=1$, $B=0.25$ and the second source contributes 20% of detections, it contributes 50% of incoming ions. Dividing each response by its sum before calling the function would discard this distinction.

* `same_shape` denotes indistinguishable normalized profiles. `flat_likelihood` means the occupied bins are insensitive even though the full shapes differ. Both give an empty point estimate and the full interval. Counts outside both supports are rejected.
* The local information for an interior estimate is $N\sum_i(q_i-p_i)^2/[(1-\eta)p_i+\eta q_i]$, omitting zero support. The standard error propagates through $f(\eta)$. `lower` and `upper` invert $2[\ell(\hat\eta)-\ell(\eta)]$ and transform the endpoints. The default threshold 3.84146 gives a conventional large-sample 95% approximation for a regular interior fit. Near a boundary, under severe overlap or with few ions, calibrate likelihood cutoffs by simulation or exact count probabilities.
* Use actual independent ion counts with fixed response profiles. Digitized relative intensities, correlated electronic noise, unknown backgrounds and uncertain reference compositions require a different observation model. The two-source fraction concerns a mixture of whole source profiles. Atom-wise enrichment follows a different combinatorial law.

## Ratio scales and calibration

`delta(sample,reference,correlation)` returns $1000(R/R_{\rm ref}-1)$ in per mil with first-order uncertainty. A stochastic substitution ratio can serve as a reference for a clumped species if the chosen reporting convention uses that ratio. For example, in three equivalent oxygen positions the stochastic ratio of one oxygen-17 and one oxygen-18 to all oxygen-16 is $6R_{17}R_{18}$. This baseline assumes independent sites. A departure from it does not by itself establish a chemical mechanism.

`fractions` converts deltas and absolute reference ratios to atom fractions by constructing $(1,R_1,\dots,R_k)$ and normalizing the vector. Use the same denominator isotope throughout. Mixing materials requires combining isotope amounts before taking ratios. A weighted mean of delta values is generally valid only with the appropriate denominator amounts as weights.

For two independent numerator signals $I_1,I_2$ and a shared signal $I_0$, `shared_reference` computes both deltas and their correlation assuming exact reference ratios. In first order their covariance is $(1000+\delta_1)(1000+\delta_2)\operatorname{Var}(I_0)/I_0^2$. `anomaly` then propagates the full pair covariance for either the linear convention $x-\beta y$ or the logarithmic convention

$$
1000\left[\log(1+x/1000)-\beta \log(1+y/1000)\right].
$$

Supply the exponent and scale explicitly. Both results are in per mil. Verify the reference scale, exponent and unit before comparing studies. First-order propagation becomes unreliable when the denominator has large relative uncertainty or approaches zero.

### Measurements with uncertainty on both axes

`calibrate` fits $y=a+bX$ for latent sample values $X_i$. Supply a `Pair` of measured values and standard deviations, with the within-pair correlation. Rows are independent, the $y$ error must be positive, and exactly known $x$ is allowed with zero correlation. Let $c_i=\rho_i s_{xi}s_{yi}$. The profiled least-squares criterion and conditional true coordinates are

$$
Q(a,b)=\sum_i\frac{r_i^2}{v_i},\qquad
r_i=y_i-a-bx_i,\qquad
v_i=s_{yi}^2+b^2s_{xi}^2-2bc_i,\qquad
X_i=x_i+(b s_{xi}^2-c_i)r_i/v_i.
$$

The [York iteration](https://doi.org/10.1119/1.1632486) updates the slope using weights $1/v_i$ and the adjusted coordinates. The function checks profile curvature to reject stationary maxima. Inspect `converged`, try different starting slopes when appropriate and examine weighted residuals. A local solution need not be globally unique. Near-vertical fits can be ill-conditioned. The estimated parameter covariance uses the local information at adjusted coordinates with supplied variances, without automatic residual inflation. The reduced criterion uses $n-2$ degrees of freedom when $n>2$.

The public case has constant uncertainties within each instrument and isotope. The Python reference independently performs total least squares by SVD in standardized coordinates. It obtains the coefficient covariance by inverting the full information matrix for $a,b$ and all latent sample positions. [Additional checks](tests/check_inference.cpp) include heteroscedastic correlated errors, a separately solved profile score, source estimates from four overlapping channels and 60-digit likelihood roots.

`inverse` takes a converged calibration and an independent new measurement $(y_*,s_*)$. It returns the set of $x$ satisfying the Fieller-type prediction test

$$
(y_*-a-bx)^2\le z^2\left[s_*^2+V_{aa}+2xV_{ab}+x^2V_{bb}\right].
$$

The default normal critical value is 1.95996. For a weakly constrained slope the result can include unbounded rays or the whole real line. Preserve the entire returned set. The approximation conditions on known measurement variances and a valid affine calibration. It excludes model drift and correlation between the new measurement and the fitted standards.

## Method choices and further reading

* Nominal generating functions and exact fine structure answer different questions. [BRAIN 2.0](https://doi.org/10.1007/s13361-013-0796-5) develops efficient aggregate calculations. [IsoSpec and IsoSpec2](https://matteolacki.github.io/IsoSpec/) emphasize high-probability configurations. The implementations here use truncated polynomial products and a direct search over count vectors, chosen for small molecules, explicit labels and inspectable stopping conditions.
* [Fine structure and limits to resolution](https://doi.org/10.1007/s13361-015-1180-4) and [spectral accuracy on Orbitraps](https://pmc.ncbi.nlm.nih.gov/articles/PMC5748891/) motivate treating the response function and abundance accuracy separately. [IsoCorrectoR](https://pmc.ncbi.nlm.nih.gov/articles/PMC6297158/) addresses more general isotope-labeling corrections, including impurity and natural abundance.
* The [IUPAC calibration report](https://publications.iupac.org/pac/pdf/1998/pdf/7004x0993.pdf) and [NIST discussion of ratio intervals](https://www.itl.nist.gov/div898/software/dataplot/refman1/auxillar/ratimean.htm) give context for calibration and uncertain denominators. [Scale conversion in isotope delta measurements](https://doi.org/10.1111/ggr.12450) discusses the effect of reference scales on uncertainty.
* [Kantnerová et al. (2024)](https://pubmed.ncbi.nlm.nih.gov/38654136/) review precise isotope abundance measurements by electrospray Orbitrap. [Recent work on nitrate and sulfate in natural samples (2026)](https://pubmed.ncbi.nlm.nih.gov/42915262/) investigates practical constraints on rare and multiply substituted isotopologues. Modern studies use matrix-specific calibration and independent standards. A mass match or calculated stochastic distribution alone cannot justify an assignment of a molecular structure, source process or clumped-isotope anomaly.
