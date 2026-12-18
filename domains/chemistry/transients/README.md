# Extracting lifetimes from time-resolved spectra

A pump–probe experiment records a change in signal at many probe wavelengths and delays. A single trace may contain bleach, emission and induced absorption with opposite signs. Different kinetic components can cancel at one wavelength and separate at another. `chemistry::transients` fits one set of lifetimes across the measured bands while giving each band its own signed amplitudes. It also estimates the pulse width and a wavelength-dependent shift in time zero. The [film example](film.md) tests the fit at missing wavelengths, later delays and another pump fluence.

Link `chemistry::transients` and include `<chemistry/transients/clusters.hpp>` for the full C++20 API. The [build instructions](film.md#reproduce-the-calculation) include the offline test and an optional comparison with measured spectra and SciPy. The library itself uses Calx and the C++ standard library.

## Fit signed traces at unequal delays

The example uses ps throughout, a known 0.11 ps Gaussian standard deviation, and two unknown lifetimes. The true slow component has a small amplitude near the center of the spectrum. Common time-zero coefficients model dispersion across bands. A purely synthetic perturbation exercises weighting and model checking.

```cpp
#include <chemistry/transients/clusters.hpp>
#include <array>
#include <iostream>

int main() {
    using namespace chemistry::transients;
    Model truth{{0.36, 2.1}, 0.11, {0.04, -0.025}};
    std::vector<Trace> data;
    std::vector<std::size_t> groups;
    for (double x : {-1., 0., 1.}) {
        Trace band{x, {}};
        std::array amplitude{0.8 - x, 0.05 + 0.6*x, -0.2};
        for (int i = 0; i < 90; ++i) {
            if (x == 1 && i % 7 == 0) continue;
            double t = i < 40 ? -0.5 + 0.04*i : 1.1 + 0.14*(i-40);
            double y = evaluate(truth, x, t, amplitude);
            double sd = x < 0 ? 0.006 : 0.004;
            band.points.push_back({t, y + sd*std::sin(1.7*i+x), sd});
            groups.push_back(i);
        }
        data.push_back(band);
    }
    Model seed{{0.5, 3.}, 0.11, {0., 0.}};
    std::vector<Variable> vary{{0, 0.1, 1.}, {1, 1., 6.},
                               {3, -0.2, 0.2}, {4, -0.1, 0.1}};
    auto f = fit(data, seed, vary);
    if (!f.covariance) return 1;
    auto response = predict(f, 2, 2.5);
    auto by_delay = clustered(f, groups).value();
    std::cout << f.profile.model.lifetimes[1] << " ps, fitted mean "
              << response.mean << " +/- " << response.standard_error.value()
              << ", number of delay groups " << by_delay.groups << '\n';
    auto profile = sweep(data, f.profile.model, vary, 1, std::array{1.6, 2.1, 2.6});
    for (auto& point : profile) {
        if (!point || !point->converged) return 2;
        std::cout << point->profile.sum_squares << '\n';
    }
}
```

* Each `Trace` holds a dimensionless spectral coordinate $x$ and an ordered list of `Point{time, signal, sd}`. Use one clock unit throughout. Omit invalid or masked points, preserving the original delay labels if acquisitions will be grouped later. Standard deviations must be finite and positive. Negative delays are useful for constraining the baseline.
* `Model` contains lifetimes, Gaussian standard deviation, ascending polynomial coefficients of $t_0(x)$, and flags `persistent`, `scatter` and `baseline`. Center and scale $x$ before including high powers. Only `baseline` defaults to true. The amplitude order is one value per lifetime, then each enabled term in flag order.
* `Variable{index, low, high}` addresses the physical values returned by `parameters(model)` in order of lifetimes, width and time-zero coefficients. Leave a parameter out to hold it fixed. Finite bounds contain the seed strictly. The first two intervals above impose a fast and a slow mode with no overlap. Overlapping ranges permit label exchange. Use several plausible starts and examine the residuals and profiles.
* `fit` always solves for all amplitudes. Passing an empty variable list gives a conditional linear fit with a dispersion estimate. `project` gives just the profiled state and derivatives. It also works on saturated linear designs when only predictions are needed. `fit` requires positive residual degrees of freedom.

## What can be inferred about a mechanism?

Consider an impulsively prepared A that converts into B, which then decays. With $h_1,h_2$ the Gaussian-convolved exponentials, unit yield gives populations $A=h_1$, $B=\tau_2(h_2-h_1)/(\tau_2-\tau_1)$. The equal-lifetime limit is $B=\partial h_1/\partial\log\tau_1$. Very close rates use a centered log-lifetime divided difference evaluated to second order in the log gap.

For distinct lifetimes the trace $D_1h_1+D_2h_2$ has exactly the same predictions as the sequential scheme with spectra $S_A=D_1+D_2$, $S_B=D_2(\tau_2-\tau_1)/\tau_2$. The sign or shape of a fitted decay-associated spectrum alone cannot establish a reaction network. Additional spectroscopic constraints, excitation conditions or observations of individual populations can distinguish mechanisms.

```cpp
#include <chemistry/transients/response.hpp>

int main() {
    using namespace chemistry::transients;
    Pair D{1.4, -0.7};
    auto S = species(D, 1., 3.);
    for (double t : {-0.3, 0., 0.5, 4.}) {
        auto p = sequential(t, 0., 0.1, 1., 3.);
        double y = D.first * decay(t, 0., 0.1, 1.).value
                 + D.second * decay(t, 0., 0.1, 3.).value;
        if (std::abs(y - p.first*S.first - p.second*S.second) > 1e-12)
            return 1;
    }
    return 0;
}
```

## Response and estimation

[Response functions](include/chemistry/transients/response.hpp) use a Gaussian of unit area with FWHM $\sqrt{8\log 2}\,\sigma$. Write $u=(t-t_0)/\sigma$, $q=\sigma/\tau$, $x'=q-u$, and let $\phi,\Phi$ denote the standard normal density and CDF. Convolving the causal unit-amplitude exponential with the pulse gives

$$
\begin{aligned}
h &= e^{q(q/2-u)}\Phi(u-q),\\
\partial_{\log\tau}h &= q(\phi(u)-x'h),\\
\partial_{\log\sigma}h &= q^2 h-(q+u)\phi(u),\\
\partial_{t_0}h &= (qh-\phi(u))/\sigma .
\end{aligned}
$$

For $x'\ge0$ use $h=\sqrt{\pi/2}\,\phi(u)\operatorname{erfcx}(x'/\sqrt{2})$ to avoid overflow. For $x'\ge12$ cancellation in $\phi(u)-x'h$ is controlled with its asymptotic expansion $\phi(u)(x'^{-2}-3x'^{-4}+15x'^{-6}-\ldots)$. The optional persistent step is $\Phi(u)$, the prompt Gaussian is $e^{-u^2/2}$ with unit peak, and the constant background acts before and after excitation. A short lifetime can become almost proportional to the prompt. A very long one can resemble a step. An experiment lacking negative delays may fail to resolve a background from a persistent offset.

[Variable projection](include/chemistry/transients/projection.hpp) divides each design row and observation by its sd and solves for amplitudes by column-pivoted QR separately per band. For thin QR $AP=QR$, amplitudes $c=A^+y$, residual $r=Ac-y$, and $D_j=(\partial_j A)c$, the full derivative includes amplitude refitting.

$$
B_j=(I-QQ^T)D_j,\qquad
\partial_j r=B_j-QR^{-T}P^T(\partial_j A)^T r .
$$

`Projection::jacobian` contains the exact derivative. `sensitivity` contains $B$, the quantity needed after eliminating the linear nuisance parameters from the joint Gauss–Newton information. Rows follow trace and point order. All derivative and covariance coordinates use **natural logs of lifetimes and width, then absolute time-zero coefficients**. The [nonlinear solver](include/chemistry/transients/fit.hpp) applies a logistic transform to the bounded coordinates and uses Levenberg–Marquardt with the exact derivative. This is a local optimization.

## Diagnostics and uncertainty

1. Check each band's `triangular_condition`, the infinity-norm condition number of $R$. Empty inputs, invalid fields and insufficient points raise `std::invalid_argument`. Loss of linear rank raises `std::domain_error`. A singular nonlinear trial is rejected by the fitter. A singular grid point in `sweep` is empty. The sweep fixes a physical value from the supplied grid, replacing any bounds on that coordinate, and starts remaining variables from the same seed at every point.
2. Check `converged`, `at_limit` and `rank`. A late exponential alone cannot distinguish a time shift from rescaling its amplitude. To catch this, the rank check divides each projected column by the norm of its original fixed-amplitude derivative, discards negligible directions, then runs pivoted QR. Defaults are $10^{-11}$ for linear rank, $10^{-9}$ for projected rank and $10^{-6}$ of the transformed interval for flagging a boundary. Covariance is withheld on nonconvergence, rank loss or approach to a bound. Full numerical rank still permits a poorly determined physical parameter.
3. With $n$ observations, $b$ bands, $m$ columns and $k$ varied nonlinear parameters, the default dispersion is $s^2=r^Tr/(n-bm-k)$. Set `Options::absolute_sd` for known deviations so $s^2=1$. For independent errors, `Fit::covariance` is $C=s^2(B^TB)^{-1}$ in `varied` order. In this expression $B$ stacks only the varied columns. Multiply a log-coordinate standard error by its physical estimate for a local error in physical units.
4. `spectral_covariance(f,i,j)` includes the cross-band dependence $K_i C K_j^T$ with $K=A^+D$ for each band. Within one band add $s^2(A^TA)^{-1}$. `predict` propagates both amplitude and kinetic uncertainty for the fitted **mean** via the conditional amplitude variance and the adjusted gradient $D_* - a_*K$, with $a_*$ the unweighted prediction row. A future noisy observation adds its own variance.
5. [Cluster diagnostics](include/chemistry/transients/clusters.hpp) address shared errors such as a common pump fluctuation across wavelengths. Give one integer label per residual, including repeats. For $G$ groups, `clustered` sums $v_gv_g^T$ where $v_g=(B^TB)^{-1}B_g^Tr_g$. The default CR1 multiplier $G(n-1)/[(G-1)(n-bm-k)]$ is optional. `jackknife(data,seed,vary,labels)` re-solves after each group deletion from the full optimum. It returns shifts in the varied coordinates and the centered jackknife covariance $(G-1)/G\sum_g(\Delta_g-\bar\Delta)(\Delta_g-\bar\Delta)^T$. A missing or unidentifiable refit withholds the whole covariance. Check deletion shifts for label exchange and alternate optima. Both estimators cover shared parameters only. Their rank checks operate on the reported coordinate scales and can be sensitive to the choice of time unit. They rely on many sufficiently independent groups and stable parameter labels. Check their reported rank before attempting joint inference.

## Methods and further reading

* [Van Stokkum, Larsen and van Grondelle](https://www.nat.vu.nl/~ivo/pub/2004/BBA1657_82globaltargetreview.pdf) explain global analysis, target models and residual diagnostics. [Mullen, van Stokkum and Vengris](https://research.vu.nl/en/publications/algorithms-for-separable-nonlinear-least-squares-with-application-2/) compare separable algorithms for spectra. [O’Leary and Rust](https://www.cs.umd.edu/~oleary/software/varpro.pdf) develop the variable-projection numerics.
* For clustered inference see [Cameron and Miller](https://faculty.econ.ucdavis.edu/faculty/cameron/research/cameron_miller_slides_IAAE_dec_2021.pdf) and the [cluster leverage and jackknife analysis of MacKinnon, Nielsen and Webb](https://journals.sagepub.com/doi/10.1177/1536867X231212433). The first estimator applies the sandwich to the joint linearization. The second uses nonlinear deletion refits. Neither can supply experimental replication.
* [Pyglotaran](https://link.springer.com/article/10.1007/s43630-023-00460-y) supports general linked kinetic and target models. [TAPAS (2026)](https://chemistry-europe.onlinelibrary.wiley.com/doi/10.1002/cptc.202500236) includes preprocessing, global fitting and posterior exploration by MCMC. Posterior or repeated-experiment analyses are useful for asymmetric uncertainty and competing solution branches. This module reports local errors, profile costs and deletion sensitivity.
* The [transient absorption tutorial](https://pmc.ncbi.nlm.nih.gov/articles/PMC13397461/) and [2026 guide to material measurements](https://www.nature.com/articles/s41467-026-73511-4) discuss practical interpretation. Calibrate pump and probe overlap independently where possible. One Gaussian cannot generally describe coherent artifacts, pump scattering or time-dependent spectral shifts. Nonlinear recombination, diffusion, distributions of rates and oscillatory dynamics may also violate a shared exponential model. For photon counting at low counts, use a counting likelihood with a measured response.

[Offline tests](tests/check_transients.cpp) integrate the time-domain convolution and its derivatives directly, compare the profiled residual Jacobian to central differences, recover signed spectra on irregular grids and compare uncertainties against an unprofiled joint fit. They exercise degenerate, unresolved and repeated-rate limits as well as deletion failures.
