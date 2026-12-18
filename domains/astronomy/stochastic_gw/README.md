# Isotropic gravitational-wave backgrounds in ground-based interferometers

A weak stochastic background can be inferred from a correlation between detector outputs even when each detector is dominated by instrumental noise. The sign and size of that correlation depend on the separation and orientation of the detectors. This module works with cross spectra, their uncertainties and fixed spectral models.

The O1–O4a example below yields $\widehat\Omega_{25}=(-1.273\pm4.655)\times10^{-9}$ for a flat background with a common line mask. The negative central value is a signed fluctuation. The same measurements give a positive Bayesian upper limit whose value depends strongly on the amplitude prior.

Link `astronomy::stochastic_gw` and use namespace `astronomy::stochastic_gw`. These C++20 headers build on the existing [interferometer geometry](../gravitational_waves/include/astronomy/gravitational_waves/detectors.hpp) and Calx. For individual compact binaries see [coherent signals](../gravitational_waves/coherent.md). For nanohertz backgrounds see [pulsar timing](../gravitational_waves/pulsar_timing.md).

| Question | Methods |
| --- | --- |
| What response should two sites have? | [`Overlap`, `strain_scale`, `cross_psd`, `cross_sd`](include/astronomy/stochastic_gw/response.hpp) |
| How do measurements combine across frequencies and baselines? | [`filter`, `stack`, `information_edge`](include/astronomy/stochastic_gw/spectra.hpp) |
| Can the data separate two spectral components? | [`separate`, `Power`, `Broken`](include/astronomy/stochastic_gw/spectra.hpp) |
| What power laws reach a specified expected signal-to-noise ratio? | [`Sensitivity::envelope`](include/astronomy/stochastic_gw/spectra.hpp) |
| How do calibration and spectral priors change a bound? | [`Group`, `Hypothesis`, `log_ratio`, `credible`](include/astronomy/stochastic_gw/limits.hpp) |

## Reproduce the public observation

From the repository root, build and run the offline checks. Only the final command uses Python with NumPy and SciPy. The optional `--fetch` uses `curl` to retrieve about 22 MB of text from [LVK release LIGO-G2502630-v1](https://dcc.ligo.org/LIGO-G2502630/public). Existing files are verified by SHA-256 and reused. Omit `--fetch` when working offline with this exact release.

```sh
work=build/earth-next/transients
mkdir -p "$work/tmp" "$work/cache"
export TMPDIR="$PWD/$work/tmp" XDG_CACHE_HOME="$PWD/$work/cache"
export PYTHONPYCACHEPREFIX="$XDG_CACHE_HOME/python"
cmake -S domains/astronomy/stochastic_gw -B "$work/gcc" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/gcc" --parallel 2
ctest --test-dir "$work/gcc" --output-on-failure
cmake --build "$work/gcc" --target example_astronomy_stochastic_lvk
python3 domains/astronomy/stochastic_gw/examples/lvk.py \
  "$work/archive" "$work/gcc/example_astronomy_stochastic_lvk" --fetch
```

**Credit.** The LIGO Scientific Collaboration, Virgo Collaboration and KAGRA Collaboration released the underlying spectra and upper-limit table. Cite the [data release](https://dcc.ligo.org/LIGO-G2502630/public), the [O1–O3 analysis](https://arxiv.org/abs/2101.12130) and the [O1–O4a analysis](https://arxiv.org/abs/2508.20721). The example is an independent analysis of released summary data. It does not reprocess strain, segment time series, identify lines, remove individual mergers or reconstruct the collaboration's full parameter-estimation pipeline.

### Selection and units

[The reader](examples/lvk.py) checks six detector-normalized spectra. All have 54,593 frequencies on the 20–1726 Hz grid with spacing 1/32 Hz. Some text frequencies were rounded. The reader verifies each against its grid index within 0.000501 Hz and aligns by index. O1, O2 and O3 use infinite uncertainty for vetoed bins. O4a has an explicit mask in column four. [The C++ example](examples/lvk.cpp) drops the excluded bins. The zero uncertainty marker used in the pipe is never a valid library input.

| Baseline | Native usable bins | After also requiring the O4a frequency mask |
| --- | ---: | ---: |
| O1 Hanford–Livingston | 43,063 | 42,679 |
| O2 Hanford–Livingston | 46,227 | 45,856 |
| O3 Hanford–Livingston | 47,351 | 47,041 |
| O3 Hanford–Virgo | 42,827 | 42,501 |
| O3 Livingston–Virgo | 44,250 | 43,897 |
| O4a Hanford–Livingston | 49,993 | 49,993 |

Both choices retain all previous vetoes. The native comparison uses the mask supplied for each spectrum. The shared comparison also drops a frequency everywhere if O4a excluded it. The latter is an explicit analysis convention. Agreement with rounded broadband estimates cannot uniquely identify the original pipeline's masks.

### Broadband results

These are separate one-template fits with shape $(f/25\,\mathrm{Hz})^\alpha$. Entries give signed amplitude and one standard deviation in units of $10^{-9}$. Uncertainties here use the supplied variances with fixed gain.

| Spectral slope | O1–O3 native | O4a only | O1–O4a native | O1–O4a shared |
| --- | ---: | ---: | ---: | ---: |
| 0 | 1.136 ± 7.512 | −2.129 ± 5.822 | −0.904 ± 4.602 | −1.273 ± 4.655 |
| 2/3 | −0.248 ± 5.596 | −1.575 ± 4.472 | −1.058 ± 3.494 | −1.181 ± 3.532 |
| 3 | −0.623 ± 0.829 | −0.077 ± 0.809 | −0.344 ± 0.579 | −0.258 ± 0.584 |

The example verifies the O1–O3 amplitudes and errors against [Table I](https://arxiv.org/pdf/2101.12130#page=9) and the shared O1–O4a results against [Table II](https://arxiv.org/pdf/2508.20721#page=19) to their displayed precision. The O4a-only flat estimate rounds to −2.1 here, while the paper reports −2.2. The endpoints and frequency masks in this example are explicit. We do not infer the cause of that difference from the release.

For O1–O3, 99% of expected signal-to-noise ratio (SNR) accumulates by 76.594, 90.625 and 291.594 Hz in the three models. These reproduce the published rounded edges. That convention requires $0.99^2$ of the information. For O1–O4a with the shared mask the flat-model edge is 59.313 Hz, versus 58.2 Hz reported. Requiring 99% of information instead gives 81.406 Hz. The script prints both.

Fitting the flat and $2/3$ components simultaneously gives amplitudes $9.80\pm28.40$ and $-8.51\pm21.54$ in the same units. Their noise-weighted template correlation is 0.98647. The large errors reflect the limited ability to distinguish their shapes. A one-component limit is conditional on the absence of the other component.

### Positive-amplitude limits

Take a finite amplitude range $[10^{-13},10^{-6}]$ at 25 Hz and one positive Gaussian gain with untruncated standard deviation 0.081. The [O4a calibration discussion](https://arxiv.org/pdf/2508.20721#page=18) motivates this scale. For transparency the example uses that single gain across **all** pooled data. This is a simplification of an experiment with detector and epoch dependent calibration. In the final row the slope has a zero-mean Gaussian prior of standard deviation 3.5 truncated to $[-7,7]$. A 64-node Gauss–Legendre rule discretizes this prior.

| Model | 95% upper, uniform amplitude | 95% upper, log-uniform amplitude |
| --- | ---: | ---: |
| Flat | 8.486 × 10⁻⁹ | 2.690 × 10⁻⁹ |
| Slope 2/3 | 6.308 × 10⁻⁹ | 2.002 × 10⁻⁹ |
| Slope 3 | 1.007 × 10⁻⁹ | 3.551 × 10⁻¹⁰ |
| Marginalized slope | 1.461 × 10⁻⁸ | 2.673 × 10⁻⁹ |

The official flat log-uniform upper limit is $2.8\times10^{-9}$ in [Table III](https://arxiv.org/pdf/2508.20721#page=21). Across the 27 slopes in the released `UL_array_O4a_final.txt` the median absolute fractional discrepancy of the illustrative calculation is 5.89% and the maximum 10.70%. A simplified prior, masks and calibration model need not reproduce published posterior samples. The archive alone does not separate these effects.

For numerical verification the Python calculation uses direct Gaussian gain quadrature, adaptive integration over log amplitude and a bracketed root solve. It also uses 96 slope nodes for the mixture. The largest fractional difference from C++ across those 27 limits was below $3.5\times10^{-12}$ in the tested builds. Least squares, direct spectral summation and bounded optimization independently check the component fit, broadband estimates and sensitivity curve. The agreement checks the implementation under the stated assumptions.

## From detector geometry to a measured spectrum

For two interferometers and a unit sky direction $n$, the tensor overlap reduction function is

$$
\gamma_T(f)=\frac{5}{8\pi}\int_{S^2}
 (F_1^+F_2^++F_1^\times F_2^\times)
 \cos(2\pi f\, n\cdot\Delta r/c)\,d\Omega_n.
$$

This normalization gives one for identical coincident right-angle Michelsons. It assumes unpolarized statistically isotropic tensor radiation, a common propagation speed $c$, and the detector long-wavelength approximation. See [Finn, Larson and Romano](https://arxiv.org/abs/0811.3582). The phase between sites is essential. The relative orientation can reverse the sign.

`Overlap` aligns the polar axis with the baseline. With $\mu$ the cosine to that axis, the azimuthal average of the polarization sum is an even quartic. Eight azimuths integrate the harmonics through order four exactly up to roundoff. Three values at $\mu=0,\sqrt{1/2},1$ determine the polynomial. For its Legendre coefficients $c_\ell$ including normalization, the integral becomes $c_0 j_0(y)-c_2 j_2(y)+c_4 j_4(y)$ at $y=2\pi f\,|\Delta r|/c$. Calx supplies the spherical Bessel functions. The site geometry is computed once per baseline.

`Polarization::vector` uses the transverse vector $2(I-nn^\mathsf{T})Dn$ for a detector tensor $D$. `Polarization::breathing` uses $\mathrm{tr}(D)-n^\mathsf{T}Dn$. The vector pair is averaged over two states and breathing uses one. Relative to the same tensor normalization their aligned limits are one and one third respectively. These are geometric strain responses. Scalar breathing and longitudinal responses are degenerate up to scale in this approximation. Mapping other polarizations into a physical energy density requires a theory and polarization convention. See the [LVK polarization search](https://arxiv.org/abs/1802.10194).

### Bin conventions

`Bin{hz,value,sigma,response}` describes an independent real observation with expectation `response` times the modeled spectrum. The default response of one is appropriate for the released detector-normalized $\widehat\Omega(f)$. When starting instead with a real one-sided strain cross power spectral density (PSD), use `cross_psd`. For the tensor convention the response is $\gamma_T(f)S_0(f)$ with

$$
S_0(f)=\frac{3H_0^2}{10\pi^2 f^3}.
$$

`strain_scale` takes $H_0$ in km s⁻¹ Mpc⁻¹ and converts to s⁻¹. The spectrum $\Omega_{\rm GW}$ is dimensionless energy density per logarithmic frequency relative to critical density. Negligible overlap should give negligible information. Multiplying by a forward response avoids division at its zeros. Never apply this conversion a second time to detector-normalized data.

For independent stationary Gaussian detector noise with one-sided auto PSDs $P_1,P_2$, `cross_sd` gives $\sqrt{P_1P_2/(2T\Delta f)}$ for exposure $T$ in seconds and bin width $\Delta f$ in Hz. This is an ideal weak-signal forecast. Real estimates require the actual noise, observing schedule, window corrections, notches and segment correlations.

```cpp
#include <astronomy/stochastic_gw/limits.hpp>
#include <array>
#include <iostream>
int main() {
  namespace gw = astronomy::gravitational_waves;
  using namespace astronomy::stochastic_gw;
  Overlap response(gw::hanford(), gw::livingston());
  Spectrum forecast;
  for (int f = 20; f <= 300; ++f) {
    const auto sigma = cross_sd(1.e-46, 2.e-46, 1.e7, 1.);
    forecast.push_back(cross_psd(f, 0., sigma, response(f), 67.9));
  }
  const auto s = filter(forecast, Power{2./3.});
  const std::array model{Hypothesis{{Group{s, .05}}}};
  const auto bound = credible(model, Range{0., 1.e-6, Prior::uniform});
  std::cout << response(25.) << ' ' << s.sigma() << ' ' << bound.upper << '\n';
}
```

The snippet uses constant synthetic PSDs and identically zero measured cross powers. The result is a zero-data sensitivity example. A median expected limit over repeated observations would require noise realizations.

## Combining the measurements

Write $y_i$ for the data, $\sigma_i$ for their known standard deviations, $R_i$ for the response and $t_i$ for a spectral shape normalized at a reference frequency. For amplitude $A$, the [optimal-filter likelihood](https://arxiv.org/abs/gr-qc/9710117) relative to zero is

$$
\log\frac{L(A)}{L(0)}=AB-\tfrac12 A^2 H,\qquad
B=\sum_i\frac{y_i R_i t_i}{\sigma_i^2},\qquad
H=\sum_i\left(\frac{R_i t_i}{\sigma_i}\right)^2.
$$

`filter` returns the score $B$, information $H$, signed estimate $B/H$, standard deviation $H^{-1/2}$ and signed SNR $B/\sqrt H$. A negative estimate is valid. Use `Power{slope,reference}` for a power law. `Broken{low,high,turnover,sharpness,reference}` normalizes the shape

$$
x^{\rm low}(1+x^{\rm sharpness})^{(\rm high-\rm low)/\rm sharpness},
\quad x=f/f_{\rm turnover}
$$

to one at the reference. Both default to 25 Hz. The spectral shapes are phenomenological. Interpreting a turnover as a phase transition requires a physical source model.

- `stack` combines measurements at equal frequencies with the same sufficient statistics. It returns a normalized spectrum plus the minimized residual chi-square and remaining degrees of freedom for consistency between contributing observations. For fixed common gain this compression preserves every common isotropic template likelihood ratio. Preserve separate groups before calibration marginalization or when different templates couple differently to each detector pair.
- `information_edge` accepts sorted frequencies, including equal frequencies. It returns the first bin that reaches the requested fraction of $H$. Use the squared SNR fraction if reporting sensitivity as accumulated SNR.
- `separate` takes one shape array per component, each in the order of the data. It whitens by bin uncertainty, normalizes columns and uses pivoted Householder QR. It returns unconstrained signed estimates, the coefficient covariance, the normalized inner products of the template columns and a residual test. Degenerate shapes raise an error. Priors enforcing several nonnegative amplitudes would require a joint constrained likelihood. For multiple polarization responses use raw cross-PSD bins with `response=1` and include each mode's own response in its template column.

```cpp
#include <astronomy/stochastic_gw/spectra.hpp>
#include <array>
#include <iostream>
int main() {
  using namespace astronomy::stochastic_gw;
  Spectrum data{{25., 5.e-9, 3.e-9}, {50., 6.e-9, 2.e-9}, {75., 7.e-9, 4.e-9}};
  std::array shapes{Values{1.,1.,1.}, Values{1.,2.,3.}};
  auto r = separate(data, shapes);
  const auto t = Sensitivity(data).envelope(50., -7., 7., 1.);
  std::cout << r.amplitude[0] << ' ' << r.amplitude[1] << ' '
            << t.omega << ' ' << t.slope << '\n';
}
```

### Power-law integrated sensitivity

[Thrane and Romano](https://arxiv.org/abs/1310.5300) propose the envelope of power laws that reach a prescribed expected SNR. [Analytical work in 2025](https://arxiv.org/abs/2503.06356) derives its shape. Here `Sensitivity::envelope` solves for the touching slope continuously over a finite interval. At query frequency $f_*$ and SNR $z$ it returns

$$
\max_{\alpha_{\min}\leq\alpha\leq\alpha_{\max}}
z\left[\sum_i (R_i/\sigma_i)^2(f_i/f_*)^{2\alpha}\right]^{-1/2}.
$$

The log objective has derivative $\log f_*-\langle\log f_i\rangle_\alpha$ and second derivative $-2\operatorname{Var}_\alpha(\log f_i)$ under the normalized information weights. Endpoint tests and a bracketed Newton solve suffice. The result depends on the slope range and measures sensitivity to entire power laws. Use the bin uncertainties for local noise and `credible` for posterior limits. For the shared release mask, SNR one and slopes from −20 to 20, the curve at 35 Hz is $4.688\times10^{-9}$ at touching slope −0.368.

## Calibration and marginal inference

A `Group` contains a statistic and optional gain uncertainty $s$. The predicted amplitude is $gA$, with $g$ distributed as a Gaussian of location one and scale $s$ truncated to $g>0$. Zero scale gives fixed gain. Different groups within a `Hypothesis` are conditionally independent with independent gains. Add scores and information first if several observations share one gain. Different hypotheses must describe the **same data and noise-only likelihood**.

For $r=AB$, $q=A^2H$, $d=1+s^2 q$ and $u=(1/s+s r)/\sqrt d$, completing the square gives the exact gain-marginalized log ratio

$$
-\tfrac12\log d + \frac{r-q/2+s^2 r^2/2}{d}
+\log\Phi(u)-\log\Phi(1/s).
$$

The implementation handles the negative Gaussian tail separately. `credible` multiplies likelihoods within each hypothesis, then mixes hypotheses with normalized `prior_weight`. Give discrete prior masses or quadrature weights times a prior density. The output includes the amplitude quantile, natural log Bayes factor against zero signal and posterior probabilities of the shapes. The default quantile is 0.95. Prior bounds must be finite. Uniform amplitude allows zero as the lower bound. A log-uniform amplitude prior requires a positive cutoff.

Integration uses 12-point Gauss–Legendre panels in log amplitude, with the appropriate Jacobian. A uniform prior starting at zero uses a shifted logarithm with a scale near one standard deviation. Starting with four panels, the solver doubles the count until the log quantile, log evidence and model probabilities agree within tolerance twice in succession. The default tolerance is $10^{-8}$ with at most 512 panels. Nonconvergence raises an error. Refine the shape quadrature separately. Very narrow or multimodal posteriors can require dedicated sampling and tighter controls.

## Validation and limits

- [Geometry checks](tests/check_response.cpp) independently integrate the sky in fixed Earth coordinates for all three site pairs and three polarizations up to 1726 Hz. They check the analytic zero-phase contraction, arm reversal, coincident and orthogonal sites, the Hanford–Livingston sign change and noise scaling.
- [Spectral checks](tests/check_spectra.cpp) recover an injected three-polarization cross spectrum and test the covariance against the inverse information matrix. A two-bin model has an analytic touching slope. Additional checks cover signed transfers, zero sensitivity, equivalent ways to stack data and degenerate fits.
- [Inference checks](tests/check_limits.cpp) integrate positive gains directly, including broad gain errors and strongly negative data. Other fixtures verify a half-normal bound, evidence normalization, different grouping of gains, prior mixtures, unit changes and refinement failure.

The likelihood assumes a weak, stationary, isotropic background and independent Gaussian errors with supplied uncertainties. Overlapping Fourier windows, coherent environmental signals, correlated calibration between detectors, nonstationarity and strong signal self-noise can violate these assumptions. The pooled residual diagnostic alone cannot validate a noise model. Use a dedicated strain pipeline such as [pygwb](https://arxiv.org/abs/2303.15696) for windowing, data quality and segment-level estimation.

[LVK's subsequent analysis through April 2025](https://arxiv.org/abs/2608.23477) includes additional observing periods and calibration treatment. Its [science summary](https://ligo.org/science-summaries/o4bc1_stoch_isotropic/) discusses new noise features. Those periods are outside this pinned example. [Cosmological interpretations of O1–O4a](https://arxiv.org/abs/2510.26848) consider physically motivated early-universe spectra. Directional mapping, non-Gaussian background models, subtraction of compact-binary foregrounds, full correlated noise inference and bounds on specific source populations require additional modeling.
