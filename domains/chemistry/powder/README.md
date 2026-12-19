# Powder diffraction and calibrated phase mixtures

Can a change in peak position look like a change in phase abundance? In the [IUCr mixture replay](mixtures.md), a fixed library overstates one mineral’s mass share by 1.21 percentage points in sample 1h. Allowing the patterns to shift changes that signed error to −0.27 points. A fourth mineral missing from the library poses a different problem. Even after alignment the fitted pattern misses most of the intensity of its strongest peak.

`chemistry::powder` is a header-only C++20 library. It provides two entry points. With a crystal model, compute relative X-ray line intensities and detector-bin integrals. With a small fixed library of pure-phase scans, infer nonnegative amplitudes and shifts, then use a weighed standard to estimate mass fractions.

## First calculation

```cpp
#include <chemistry/powder/bounds.hpp>
#include <chemistry/powder/composition.hpp>
#include <iostream>

int main() {
  using namespace chemistry::powder;
  // A single line, recorded 0.4 channels to the left of the reference.
  const Vector reference{0,0,0,1,0,0,0}, data{0,0,2,3,0,0,0};
  const Window window{1,6,1,0};
  const auto result = fit(data, {reference}, window);
  const auto bounds = amplitude_limits(data, {reference}, window, .25);
  std::cout << result.amplitudes[0] << " " << result.shifts[0] << "\n";
  std::cout << bounds.lower[0] << " " << bounds.upper[0] << "\n";

  // One atom in a cubic cell, constant scattering factor of 2.
  const std::array atoms{Site{{0,0,0},2}};
  const std::array beam{Radiation{1.}};
  auto peaks = lines({2,2,2}, atoms, beam, 27, 31);
  auto bins = integrate(Vector{27,28,29,30,31}, peaks, {.01,0,.04,.25});
  std::cout << peaks.size() << " " << peaks.front().two_theta << "\n";
  return bins.size() != 4;
}
```

The first line gives amplitude 5 and shift −0.4. For squared residual at most 0.25, the amplitude can range from approximately 4.293 to 5.707. The cubic cell gives six signed reflections at about 28.955°.

## From crystal to detector

[The line model](include/chemistry/powder/powder.hpp) uses ångström for lengths, degrees for angles and fractional atomic coordinates in $[0,1)$. Supply **all sites in the unit cell** explicitly, including symmetry copies. For a cell with direct basis $A$, solve $A^\top g=(h,k,l)^\top$ and set $d=1/\|g\|$. No $2\pi$ enters this reciprocal metric. Enumeration uses $|h_i|\le |a_i|/d$ to cover oblique cells. Each signed index contributes once. Coincident reflections add during integration. The list can include lines with zero or numerically negligible intensity.

For each wavelength and index, $s=1/(2d)$ and $\theta=\arcsin(\lambda s)$. With occupancies $o$, isotropic displacement parameters $B$ in Å² and real scattering functions $f_j(s)=c_j+\sum_t a_{jt}\exp(-b_{jt}s^2)$, the model is

$$
F=\sum_j o_j f_j(s)e^{-B_j s^2}e^{2\pi i (hx_j+ky_j+lz_j)},\qquad
I=w|F|^2\frac{1+\cos^2(2\theta)}{2\sin^2\theta\cos\theta}.
$$

Here $w$ is the relative incident intensity of that wavelength. Supply multiple wavelengths to model a doublet. The Lorentz and polarization factors assume an unpolarized conventional reflection experiment, up to a common scale. Check instrument optics and form-factor validity over the scattering range. The model omits anomalous scattering, absorption, preferred orientation, multiple scattering, diffuse scattering and absolute volume normalization. The arbitrary line areas from different crystals require calibration before quantitative mixing.

`integrate` uses an area-normalized pseudo-Voigt, a convex mixture of a Gaussian and a Lorentzian of equal FWHM $H$, with $H^2=U\tan^2\theta+V\tan\theta+W$ in degrees squared. A common angular zero offset shifts the line centers. The integral over each supplied bin comes from Gaussian and Cauchy tail probabilities. Wings outside the detector interval are lost. Include line centers beyond the nominal detector range when their tails matter. Divide by bin widths for mean densities. Line enumeration limits each absolute index to 96 and rejects degenerate cells.

## A shifted library with a signed background

[The fit](include/chemistry/powder/inference.hpp) takes a measured vector, matching nonnegative reference vectors and a `Window{begin,end,radius,background_terms}`. Use a common uniform $2\theta$ grid and equal acquisition conventions. The half-open fit interval requires padding by at least `radius` channels on both sides in each reference. An optional full-length vector supplies positive channel standard deviations. Only the fitting interval and required reference padding are read. A signed baseline uses Chebyshev polynomials of degrees zero through `background_terms - 1` over that interval. Zero terms omits it.

Minimize the weighted sum of squared residuals for

$$
y_i=B_i\beta+\sum_j a_j r_j(i-\delta_j)+\epsilon_i,\qquad
a_j\ge0,\quad |\delta_j|\le R.
$$

For $\delta_j=k+t$, $0\le t\le1$, linear interpolation gives two columns at offsets $k,k+1$ with coefficients $a_j(1-t),a_j t$. Conversely any two nonnegative coefficients describe one scale and shift. This also describes translating the mass of equal-width histogram bins with uniform density inside each bin. Fitting every offset at once could smear a phase over several peaks. Here each phase can occupy **only two adjacent offsets**.

The solver scales columns, applies Householder QR with the background first, and removes the background and shared constant residual from the search. Each integer shift box gives a nonnegative least-squares problem. The active set uses pivoted QR and checks the optimality signs. Searching all boxes finds a global minimum for this piecewise-linear interpolation model, up to numerical tolerances. Refit the selected columns and background in observation space. Tied minima can have different shifts.

* `relative_residual` is the weighted residual norm divided by the weighted observation norm. `loss` is the weighted squared residual. An unconstrained baseline can make fitted values negative. The objective assumes additive errors with fixed weights.
* `shifts` use channels, with positive shifts toward larger angles. `status` distinguishes fixed, interior, integer knot, search bound and absent. The zero stored shift for an absent phase has no physical interpretation. An empirical shift alone cannot establish strain or a lattice parameter.
* The full shifted library and background must have independent columns after scaling, even when the selected subset is smaller. The QR diagonal cutoff is $10^{-10}$ relative to the first column. This conservative check rejects unresolved profiles. Near-coincident patterns may still give unstable amplitudes.
* The search accepts up to 32 phases, 12 background terms, radius 32, 128 combined columns and 100,000 boxes. With positive radius the count is $(2R)^p$ for $p$ phases. Fixed patterns use a single box. Invalid inputs, rank failures and failure to converge raise exceptions.

## Uncertainty and boundaries

[Amplitude limits](include/chemistry/powder/bounds.hpp) use an absolute weighted loss budget. They cover shifts and nonnegativity, including a phase whose best-fit amplitude vanishes. In each phase choose no column, one offset, or a pair of adjacent offsets. Every face has an unconstrained least-squares center and a residual ellipsoid. For each amplitude the signed extremes follow by solving against the triangular QR factor. If an extremum has a negative coefficient, any constrained optimum in that direction must occur on a smaller face. The enumeration includes these faces and handles objectives constant on a face by testing its center. The search caps the total at 200,000 faces. An infeasible budget raises `domain_error`. Each reported pair contains the extremes over all feasible solutions. Intermediate values can fall in gaps between shift regions. Choose budgets using experimental error information. No confidence level is automatic.

[Composition](include/chemistry/powder/composition.hpp) uses a standard with positive known masses $m_j$ and fitted amplitudes $s_j$. For sample amplitudes $a_j$, form $q_j=a_jm_j/s_j$ and $w_j=q_j/\sum_k q_k$. This assumes a stable relative response per mass with one free overall intensity multiplier per scan. The calibration cancels arbitrary fixed rescaling of a reference. Omitted or amorphous material, changes of texture and phase-dependent absorption can invalidate closure to total sample mass.

`quantify` propagates uncertainty from two aligned fits. It requires positive phase amplitudes, fixed weighed masses and one supplied detector SD per fitted channel per scan. The influence matrix differentiates the selected linear fit while holding the active columns, weights and pure references fixed. For the sample, multiply the amplitude sensitivity by $(\operatorname{diag}w-ww^\top)\operatorname{diag}(1/a)$. For the standard use the same expression with $-1/s$.

* `independent` sums outer products of the resulting channel derivatives times their supplied variances. It assumes independent sample and calibration measurements.
* `paired_blocks` multiplies derivatives by signed residuals, sums both scans within each consecutive angular block, then accumulates outer products of those block sums with factor $G/(G-1)$ for $G$ blocks. It allows dependence within a block and across the two scans there. Dependence spanning blocks and a few dominant peaks can make it unreliable. This alternative covariance should be assessed separately.
* `on_knot` flags a shift at an integer or a bound. Both covariances are local diagnostics, particularly fragile at a knot or under phase selection. Neither propagates uncertainty in the pure reference scans or corrects a biased model. Use independent replicate preparations to assess those effects.

## Methods and further reading

The IUCr introductions to [Bragg profiles](https://journals.iucr.org/j/issues/2021/06/00/gj5272/gj5272.pdf) and [powder intensities](https://journals.iucr.org/j/issues/2023/03/00/dv5004/index.html) explain instrument and scattering physics. [Rietveld refinement guidelines](https://journals.iucr.org/j/issues/1999/01/00/gl0561/index.html) discuss full structural fitting and correlations among parameters. [Full-pattern profile analysis](https://journals.iucr.org/j/issues/2004/02/00/mm0036/) provides the empirical alternative when pure scans are available. The implementation here uses explicit bounded interpolation and nonnegative scales.

Recent work extends [direct derivation and molecular scattering power in quantitative analysis](https://journals.iucr.org/j/issues/2025/04/00/gue5001/). For automated candidate selection, [adaptive XRD acquisition](https://www.nature.com/articles/s41524-023-00984-y) combines inference and measurement. [opXRD](https://advanced.onlinelibrary.wiley.com/doi/10.1002/aidi.202500044) provides experimental data to assess models beyond simulations. A [2026 study of uncertainty-aware adaptation](https://www.nature.com/articles/s41598-026-51212-8) studies transferring a classifier to experimental data. Classification confidence, abundance uncertainty and evidence for an omitted phase answer different questions.

Run the [verification commands](mixtures.md#reproduce). Offline checks include exact lattice symmetries, finite-bin areas, derivatives by perturbation, analytic constrained limits and 48 noisy small problems solved independently by enumerating active subsets.
