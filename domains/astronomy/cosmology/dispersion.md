# From radio pulses to cosmological electron columns

A short pulse arrives later at low radio frequency. The delay measures the sum of contributions from the Milky Way, intervening plasma and the host galaxy. A redshift measurement and a population model are needed to separate them. All three headers use `astronomy::cosmology`, C++20 and the namespace `astronomy::cosmology::frb`.

## Measure the delay

[burst_search.hpp](include/astronomy/cosmology/burst_search.hpp) accepts channelized intensity averages. Frequencies are in GHz and times in ms. Dispersion measure (DM) is in pc cm⁻³. The dimensionless numerical conversion from DM to a column in m⁻² equals the numerical value of one megaparsec in metres.

```cpp
#include <astronomy/cosmology/burst_search.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace astronomy::cosmology::frb;
  std::array<Arrival, 3> peaks{{{1.0, 1049.4, .35}, {1.25, 675.9, .23}, {1.5, 473.1, .21}}};
  auto fit = fit_arrivals(peaks);
  std::cout << fit.dm << " pc cm^-3 at " << fit.time_ms << " ms extrapolated to infinite frequency\n";
}
```

- `delay_ms` uses the leading cold-plasma group delay $K\,\mathrm{DM}(\nu^{-2}-\nu_{\rm ref}^{-2})$, with $K=r_e c/(2\pi)$ after unit conversion. `fit_arrivals` fits the slope and intercept with absolute, independent timing errors. Its signed slope is useful on noise. It returns the covariance and residual χ².
- With intensities, construct `BurstSearch(channels, cadence_ms, minimum_channels)`. The leading edge at the highest frequency with at least one unmasked sample defines the start time. Sample zero occupies $[0,\Delta t)$. `scan` returns the highest signed local signal-to-noise ratio for each nonnegative trial DM across the supplied widths, sample bins and optional sub-bin phases. `evaluate` scores a single template. Missing candidates indicate insufficient frequency coverage. A zero weight masks a sample, including a missing value.
- For overlap fractions $m_i$, weights $w_i$ and intensities $y_i$, subtract a separate weighted mean in each channel. Sum $A=\sum w_i(m_i-\bar m)(y_i-\bar y)$ and $B=\sum w_i(m_i-\bar m)^2$ across channels. The fitted common height is $A/B$, its standard error is $1/\sqrt B$ and the signed score is $A/\sqrt B$. Prefix sums cover the interior. The boundary terms use **squared** fractional overlaps in the template norm, including when both edges lie in one sample. A partial window beyond a channel's time span excludes that channel.

This is an [incoherent search](https://arxiv.org/abs/1201.5380). Its cost per template is linear in channel count, independent of width. It presumes independent Gaussian errors, calibrated relative amplitudes, negligible intra-channel smearing, a constant baseline and a common rectangular pulse. The score is local. Searches need noise trials and injected sources to measure false alarms and completeness. Burst morphology can change the preferred DM, as illustrated by [comparisons on FRB 20240114A](https://arxiv.org/abs/2607.03877).

## Integrate and fit the cosmic contribution

[dispersion.hpp](include/astronomy/cosmology/dispersion.hpp) integrates a comoving free-electron density $n_{e,0}(z)$ supplied in m⁻³. The observable dispersion and Thomson optical depth weight the same path differently.

$$
\mathrm{DM}=\frac{c}{\mathrm{Mpc}}\int \frac{n_{e,0}(z)(1+z)}{H(z)}\,dz,\qquad
\tau=\sigma_T c\int \frac{n_{e,0}(z)(1+z)^2}{H(z)}\,dz .
$$

`column(history, near, far, fraction)` uses the existing hydrogen and helium history, including reionization and the expansion from `Contents`. The fraction multiplies the free-electron density. The returned optical depth is that of the selected component. `column(universe, near, far, density)` accepts a different smooth history. Split at any sharp user-defined transitions. See [Ioka](https://arxiv.org/abs/astro-ph/0309200) and [dispersion through reionization](https://arxiv.org/abs/2411.02699).

```cpp
#include <astronomy/cosmology/dispersion.hpp>
#include <astronomy/cosmology/burst_population.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace astronomy::cosmology;
  Recombination gas(planck_2018());
  const std::array<frb::Sightline, 4> sample{{
    {.1, 215., 32.}, {.35, 395., 44.}, {.8, 823., 38.}, {1.2, 1190., 56.}
  }};
  calx::linalg::Matrix noise(sample.size());
  for (std::size_t i = 0; i < sample.size(); ++i) noise(i,i) = 100. * 100.;
  const frb::Tomography shells(gas, std::array{.5, 1.2}, sample);
  const auto fit = shells.fit(noise);
  for (double x : fit.coefficients) std::cout << x << ' ';
  std::cout << '\n';
  const double cosmic = frb::column(gas, 0, .8, .84).dispersion;
  const frb::BurstPopulation population(.8, cosmic, .25, 120., .8);
  std::cout << population.log_likelihood(823.-38., {200., 1400.}) << '\n';
}
```

The synthetic sample supplies redshift, measured DM and foreground. `Tomography` fits one electron fraction per successive redshift shell starting at zero and a final rest-frame host mean. The host response is $1/(1+z)$. `predict` excludes the foreground. The full observed covariance may include correlated subtraction errors. The pivoted QR fit is linear and unconstrained. Values outside the physical range are diagnostics. Coverage gaps can make the design singular. A different baryon density, helium abundance, ionization history or Hubble scale can change the inferred fractions.

## Scatter and detection

[burst_population.hpp](include/astronomy/cosmology/burst_population.hpp) models the extragalactic DM $S=C+H$. The independent lognormal components use the **arithmetic mean** cosmic column and **median** rest-frame host column. Host dilution precedes the convolution. The widths $a,b$ are natural-log standard deviations, each in $[0.01,3]$. This illustrative likelihood neglects measurement errors, foreground uncertainty, correlations and changes in pulse shape.

Write $r=\sqrt{a^2+b^2}$ and $u=(\log H-\log C-\mu_H+\mu_C)/r$, where the two $\mu$ are observer-frame log means. Given a standard normal $u$, the conditional log means of $C,H$ are $\mu_C-a^2u/r,\mu_H+b^2u/r$. Both share the same Gaussian residual with width $ab/r$. Thus $\log S$ is conditionally normal and $C/S$ fixed. The code integrates over $|u|\le36$ with composite Gaussian quadrature, normalizes the weights, and accumulates the conditional moments of $C$. Selection probabilities below $10^{-265}$ and log densities in log DM below −610 raise a domain error because the omitted tails may affect their relative accuracy.

- `partition(S)` returns the unconditional log density and the cosmic mean and standard deviation given the measured sum.
- `probability({low,high})` gives the fraction retained by a hard DM window after foreground subtraction. `log_likelihood` divides the density by this probability for detected bursts at fixed redshift.
- When inferring redshift with an **intrinsic** prior, use the untruncated density times that prior and the detection function. A redshift prior already conditioned on detection goes with the conditional likelihood. Combining the intrinsic prior with the conditional likelihood would count selection incorrectly.

For observed catalogues see [James et al.](https://arxiv.org/abs/2208.00819) and [survey-dependent selection](https://arxiv.org/abs/2408.04878). Recent work examines [foreground groups and host geometry](https://arxiv.org/abs/2610.23333), [galaxy cross-correlations](https://arxiv.org/abs/2608.11296) and [simulation-dependent feedback signatures](https://arxiv.org/abs/2612.27156). These require angular information or calibrated population models beyond the two components here.

## Reproduce the checks

Run `check_astronomy_cosmology_burst_search` and `check_astronomy_cosmology_dispersion`. [The independent reference](tests/dispersion_reference.py) uses SciPy to integrate the column directly in redshift and convolve two linear DM densities. The C++ tests need no Python or data downloads. They also compare the prefix search with a direct two-pass regression, test time-reference changes, reconstruct known shell amplitudes, propagate each unit perturbation through the fit and compare optical depths across reionization.
