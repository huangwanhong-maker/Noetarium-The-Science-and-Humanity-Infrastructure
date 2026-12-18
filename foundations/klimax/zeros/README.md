# Complex zeros of finite partition functions

How close is the nearest singularity of the free energy to physical parameters? Does the answer persist with increasing system size? `klimax::zeros` provides two ways to look for it from an existing [joint histogram](../criticality/). Count zeros directly in a region of complex field or temperature, or estimate a nearby conjugate pair from high real-axis cumulants. For symmetric ferromagnets one can also follow the first two imaginary field zeros and compare their ratio between sizes.

A finite sum of Boltzmann weights stays positive on the real axis. Its complex zeros can pinch that axis in a thermodynamic limit, or approach an edge that stays away from it. The examples below exhibit both patterns. A single root or a pairwise crossing is finite-size evidence.

## Try it

Link the C++20 interface target `klimax::zeros`. This example compares three estimates on a square lattice of side six or seven.

```cpp
#include <klimax/criticality/ising.hpp>
#include <klimax/zeros/cumulants.hpp>
#include <klimax/zeros/lee_yang.hpp>
#include <cmath>
#include <iostream>

int main() {
  using namespace klimax::zeros;
  auto small = klimax::criticality::ising_torus(6, 6);
  auto large = klimax::criticality::ising_torus(7, 7);
  auto crossing = ratio_crossing(small, large, {.40, .50, 7. / 6}, 1.45L);
  auto beta = Transform(large, {Axis::beta, 0});
  auto zero = isolate(beta, {.15L, .56L, .5L / 7, 1.16L / 7});
  auto series = expand(beta, .5L * std::asinh(1.L), 28);
  auto pair = nearest_pair(series, 24);
  std::cout << crossing.small.beta << ' ' << crossing.field_exponent << '\n'
            << zero.z << ' ' << pair.upper << '\n';
}
```

The crossing gives $\beta_\times\simeq0.439482$ and $y_h\simeq1.87335$. The other outputs are a **complex inverse temperature** and its estimate from real derivatives, both about $0.404313+0.116278i$. Their real part and the crossing solve different finite-size problems.

## Choose a coordinate

[`Transform`](include/klimax/zeros/transform.hpp) copies a `criticality::Histogram` with extensive energy $E_i$, signed extensive order $M_i$, positive integer counts $n_i$ and sampling inverse temperature $\beta_r\ge0$. Use zero-field canonical counts or set $\beta_r=0$ for exact degeneracies. Up to a constant, continue

$$
Z(\beta,H)=\sum_i n_i\exp[-(\beta-\beta_r)E_i+HM_i].
$$

| Probe | Complex coordinate $z$ | Held real | Conjugate variable |
|---|---|---|---|
| `{Axis::field, beta}` | Reduced field $H=\beta h$ | $\beta\ge0$ | $M$ |
| `{Axis::beta, H}` | Absolute inverse temperature $\beta$ | Reduced field $H$ | $-E$ |

Holding the reduced field fixed during the temperature scan matters. Holding the physical field $h$ fixed would change the conjugate variable to $-E+hM$. At zero field the two conventions agree.

Preprocessing subtracts each support midpoint, multiplying $Z$ by a nonvanishing exponential. Let $F$ be the centered sum and $x$ its centered conjugate variable. `tilt(u)` computes normalized masses $p_i$ at real $u$ after subtracting the largest log weight. Evaluating at $z=u+iv$ returns

$$
V=F(z)/F(u)=\sum_i p_i e^{ivx_i},\quad
D=F'(z)/F(u)=\sum_i p_i x_i e^{ivx_i}.
$$

Newton steps use $V/D$. Differentiating the normalized quotient would give a different result. The evaluation also reports $m_2=\sum_i p_i x_i^2$, $R=\max |x_i|$, the largest weight of an individual observation and the real-tilt Kish fraction $(\sum_i n_i w_i)^2/[(\sum_i n_i)(\sum_i n_i w_i^2)]$ for per-observation real weights $w_i$.

For samples require adequate real overlap. Set `Options::minimum_fraction` to reject extrapolation at evaluated points. A high fraction can coexist with strong cancellation at imaginary field or severe autocorrelation. For an exact density the fraction describes the tilt of the counting measure and has no sampling interpretation. See [Ferrenberg, Landau and Swendsen on histogram errors](https://doi.org/10.1103/PhysRevE.51.5092).

## Count and isolate

[`winding(f, box)` and `isolate(f, box)`](include/klimax/zeros/contour.hpp) use `Box{left, right, bottom, top}`. For an entire finite sum the change of argument around the rectangle divided by $2\pi$ counts zeros with multiplicity. The four corner phases alone may hide many turns. On each edge segment, evaluate at its midpoint $z$ with half-length $r$. For $|w|\le r$,

$$
|F(z+w)/F(u)-V-Dw|\le B(r)=\tfrac12 r^2 m_2 e^{Rr}.
$$

The bound follows by expanding each exponential past its linear term. When $r|D|+B(r)+\epsilon<0.8|V|$, the entire image segment fits in a disk excluding zero. Its phase change equals the principal increment between endpoints. The algorithm bisects other segments. A near-zero sample on the contour or a resource limit raises an exception. Move a problematic boundary and check whether the answer changes.

`isolate` requires winding one. It proposes Newton steps inside the box. A stalled step triggers subdivision and a new count. For a candidate $z$ it returns a disk inside the original box once

$$
|V|+B(r)+\epsilon < |D|r.
$$

This compares the function to its linear term by [Rouché's theorem](https://homepages.uc.edu/~herronda/complex_analysis/Texts/Intro2ComplexAnalysis.pdf#page=262). Its disk contains exactly one root in exact arithmetic. The implementation uses compensated `long double` sums and a guard $\epsilon$ (`floor`, default $10^{-13}$). **These tests have floating-point error.** They do not use outward-rounded intervals. Retain coordinates, radii, residuals, and counts. Repeat at other tolerances or higher precision for flat roots, extreme real tilts or nearly cancelling terms. The code refuses $R|v|>10^5$. Rescale units before large products lose resolution. A search defaults to at most 100,000 evaluations, 56 subdivision levels and a requested absolute location radius of $10^{-10}$. Each transform evaluation takes linear time and workspace in the number of bins.

## Estimate a nearby pair from cumulants

[`expand(f, base, order)`](include/klimax/zeros/cumulants.hpp) accepts orders 2 through 48. At the real base $z_0$, center $x$ on its tilted mean and divide by $s=\max|x-\langle x\rangle|$. For this standardized observable let $g(t)$ be its moment generating function. The code uses $g'=g(\log g)'$ to compute

$$
P_n=-n[t^n]\log g(t)=-\frac{\kappa_n}{(n-1)!s^n},\qquad n\ge2.
$$

Here $\kappa_n$ is the **unscaled** cumulant returned by `cumulant(n)`. These coefficients are inverse-power sums over zeros of $g$ by the canonical product for an entire function of exponential type. If one conjugate pair dominates, write $u=1/[s(z_\star-z_0)]$. Then

$$
P_{n+2}\simeq 2\operatorname{Re}(u)P_{n+1}-|u|^2P_n.
$$

`nearest_pair(series, n)` solves two equations using orders $n$ through $n+3$, checks for a nonreal pair and reports the upper zero. It returns a scaled determinant and an optional relative residual on **unused order $n+4$**, divided by the sum of magnitudes of the three recurrence terms. A zero denominator leaves this diagnostic empty. Use even starting orders for a symmetric field series. The calculation avoids dividing by an odd cumulant. Cost through order $q$ on $K$ bins is $O(Kq+q^2)$.

Compare several orders, holdout errors, and a direct contour. Nearby competing roots, small determinants, missing tails, high-order sampling error or machine cancellation can spoil a pair estimate. On the $7\times7$ torus the Fisher estimate changes from $0.40404947+0.11632870i$ at order 8 to $0.40431322+0.11627795i$ at 24. Its relative prediction error falls from $1.00\times10^{-3}$ to $1.43\times10^{-7}$. Both numbers use the exact spectrum. Such high orders can be impractical on measured records.

## Cross two Lee–Yang zero ratios

[`positive_axis(h, beta, k, upper)`](include/klimax/zeros/lee_yang.hpp) requires exact spin inversion $n(E,M)=n(E,-M)$, after combining duplicate bins. It searches in increasing order for $k$ simple zeros in $0<\theta<\text{upper}$ of the real characteristic function at $H=i\theta$,

$$
f(\theta)=\langle\cos(\theta M)\rangle_\beta,\quad
f_\theta=-\langle M\sin(\theta M)\rangle_\beta,\quad
f_\beta=-\operatorname{Cov}_\beta(E,\cos(\theta M)).
$$

The inequality $|f''|\le\langle M^2\rangle_\beta$ rules out a zero or bounds the derivative away from zero on each trial interval. Monotone sign-changing intervals admit safeguarded Newton refinement with radius estimated from residual divided by a slope lower bound. Ambiguous intervals subdivide. The derivative $d\theta/d\beta=-f_\beta/f_\theta$ follows by implicit differentiation. Angular evaluation sums over distinct $|M|$ values after grouping the histogram.

For the ferromagnetic Ising models considered here, the [Lee–Yang circle theorem](https://doi.org/10.1103/PhysRev.87.410) places all field zeros on the unit circle in $e^{-2H}$, hence on the imaginary $H$ axis. Inversion symmetry alone only ensures a real $f$. The symmetric weights $(1,4,1)$ at $M=(-1,0,1)$ have zeros at $H=\pm\operatorname{acosh}(2)+i\pi$ and no imaginary-axis zeros. Use `isolate` for a general histogram, including an asymmetric Monte Carlo sample. The code never imposes symmetry by mirroring observations.

`ratio` returns $Q=\theta_2/\theta_1$, its slope and a propagated angular error radius. `ratio_crossing` bisects $Q_\ell-Q_s$ in a `criticality::Bracket`. Supply an isolated transverse crossing and the **linear** size ratio $b=L_\ell/L_s>1$ for equal shape and boundary conditions. Inspect curves for multiple intersections first. The signs at both ends must clear the angular uncertainty. Each angular scan has its own work budget. The crossing reports the quotient estimates

$$
y_h^{\rm eff}=\frac{\log(\theta_{1,s}/\theta_{1,\ell})}{\log b},\qquad
(1/\nu)^{\rm eff}=\frac{\log|Q'_\ell/Q'_s|}{\log b}.
$$

The latter requires same-sign nonzero slopes. These formulas assume a scaling window with $\theta_j\sim L^{-y_h}$ and $Q'\sim L^{1/\nu}$. `local_beta_error` divides the summed ratio radii by the absolute slope difference. It measures linearized numerical sensitivity. Sampling error, finite-size corrections and uncertainty about scaling assumptions enter separately.

### Controlled experiment

[`examples/ising.cpp`](examples/ising.cpp) uses periodic unit-coupling square tori counted by `criticality::ising_torus`. Length two includes parallel bonds. At [the known square-lattice critical point](https://arxiv.org/pdf/cond-mat/0011305#page=3), $\beta_c=\tfrac12\log(1+\sqrt2)=0.44068679\ldots$, the first field zero approaches the origin as size increases. The Fisher column gives the **single root within** $0.15<\operatorname{Re}\beta<0.56$, $0.5/L<\operatorname{Im}\beta<1.16/L$ at $H=0$. This local count makes no claim about the ordering of roots outside the box. The last three columns use the pair $(L-1,L)$ and a separate crossing search on $[0.4,0.5]$.

| $L$ | $\theta_1$ | $\theta_2$ | Fisher root | $\beta_\times$ | $y_h^{\rm eff}$ | $(1/\nu)^{\rm eff}$ |
|---:|---:|---:|---:|---:|---:|---:|
| 2 | 0.427079 | 1.184232 | 0.220343 + 0.392699i | — | — | — |
| 3 | 0.197787 | 0.553234 | 0.325965 + 0.263314i | 0.407788 | 1.84143 | 0.94214 |
| 4 | 0.114846 | 0.322069 | 0.364603 + 0.199416i | 0.430550 | 1.86697 | 0.99045 |
| 5 | 0.075441 | 0.211799 | 0.384454 + 0.160893i | 0.436231 | 1.87070 | 0.99576 |
| 6 | 0.053549 | 0.150419 | 0.396403 + 0.134967i | 0.438514 | 1.87250 | 0.99673 |
| 7 | 0.040088 | 0.112639 | 0.404313 + 0.116278i | 0.439482 | 1.87335 | 0.99739 |

The estimates approach the [known two-dimensional Ising exponents](https://arxiv.org/pdf/cond-mat/9709176#page=4) $y_h=15/8$ and $1/\nu=1$. The last crossing still misses $\beta_c$ by about 0.0012, many orders beyond numerical root error.

[`ising_ring(N)`](include/klimax/zeros/ring.hpp) supplies a one-dimensional control for $2\le N\le63$. It fixes the first spin, advances the terminal spin, energy and magnetization by dynamic programming, closes the ring and restores the globally reversed copies. The [transfer matrix](https://www.mit.edu/~8.334/grades/projects/projects14/EltonZhu_Lee%20Yang%20singularity.pdf#page=2) has eigenvalues $e^\beta(\cos\theta\pm\sqrt{e^{-4\beta}-\sin^2\theta})$. Setting the sum of their $N$th powers to zero gives

$$
\cos\theta_j=\sqrt{1-e^{-4\beta}}\cos\frac{(2j-1)\pi}{2N}.
$$

At $\beta=1$, $\theta_1$ falls from 0.414346 at $N=4$ to 0.138009 at $N=63$. Its limiting edge $\arcsin(e^{-2\beta})=0.135752\ldots$ stays positive at every finite positive $\beta$. Falling angles alone would give a misleading impression of a positive-temperature transition.

## Quantify sampling uncertainty

[`block_zero(blocks, probe, box, options)`](include/klimax/zeros/blocks.hpp) accepts at least two equal-count, nonempty histograms with common site count and reference temperature. It pools identical states, locates the root and repeats the entire contour search with each block removed. Every fit must contain exactly one root inside the **same** box. Inspect the deleted roots and their overlap diagnostics. Branch swaps, missed states or a box selected after examining the samples can invalidate inference.

Write $v_j=(\operatorname{Re}z_{(-j)},\operatorname{Im}z_{(-j)})$ for each deletion. For $B$ blocks the estimated bias is $(B-1)(\bar v-v_{\rm full})$. The jackknife covariance is

$$
\frac{B-1}{B}\sum_j(v_j-\bar v)(v_j-\bar v)^\mathsf T.
$$

The full estimate is returned unchanged alongside the bias. Use stationary records, many approximately independent contiguous blocks longer than the slow correlation times, and check stability as block width increases. Two blocks suffice for computation but give a singular covariance. Numerical radii should be much smaller than the spread of the deletions. See [Wolff on autocorrelation](https://arxiv.org/abs/hep-lat/0306017) and [Weigel and Janke on cross-correlations](https://doi.org/10.1103/PhysRevE.81.066701).

[`check_sampling.cpp`](tests/check_sampling.cpp) generates 256 stationary three-state records, each with 16,384 observations in 64 contiguous blocks. Starting from $p=(0.2,0.3,0.5)$ at $M=(-1,0,1)$, keep the previous state with probability $\rho=7/8$ and otherwise redraw from $p$. For record length $T$ the exact covariance of sample frequencies is

$$
\frac{\operatorname{diag}(p)-pp^\mathsf T}{T}
\left[1+2\sum_{j=1}^{T-1}(1-j/T)\rho^j\right].
$$

The bracket equals 14.99316 here. For frequencies $(a,b,c)$ the upper zero of $a+b e^H+c e^{2H}$ equals $\tfrac12\log(a/c)+i\arccos[-b/(2\sqrt{ac})]$ in the chosen box. Applying its Jacobian gives a **first-order** covariance target. Randomly mixing each record preserves its root exactly and destroys the time structure used to estimate its uncertainty.

| Estimate | Real variance | Covariance | Imaginary variance |
|---|---:|---:|---:|
| Correlated delta method | 0.00160144 | −0.00036981 | 0.00135053 |
| Mean contiguous-block jackknife | 0.00155898 | −0.00035280 | 0.00133596 |
| Mean randomly mixed jackknife | 0.00010651 | −0.00002580 | 0.00009186 |

This is a controlled correlation experiment. A real record requires independent equilibration and overlap checks.

## Method choices and recent research

* [Lee and Yang (1952)](https://doi.org/10.1103/PhysRev.87.410) and [Fisher's 1965 lectures, section 12 onward](https://personal.rhul.ac.uk/uhap/027/PH4211/PH4211_files/Fisher-1965.pdf#page=39) connect finite-volume polynomial structure to singularities in a limit. Temperature and field are distinct analytic coordinates. Only the latter benefits from the circle theorem under its hypotheses.
* [Deger and Flindt (2019)](https://doi.org/10.1103/PhysRevResearch.1.023004) and [Deger, Brange and Flindt (2020)](https://doi.org/10.1103/PhysRevB.102.174418) use high cumulants to infer partition zeros. Our four-term recurrence and held-out diagnostic suit a resolved closest pair at one real parameter. With responses at several parameters, [Singh, Cipressi and Di Renzo (2024)](https://doi.org/10.1103/PhysRevD.109.074505) instead infer poles via multipoint Padé approximants. That alternative requires its own stability checks and is outside this implementation.
* [Wada, Kitazawa and Kanaya (2025)](https://doi.org/10.1103/PhysRevLett.134.162302) develop a critical-point diagnostic from ratios of Lee–Yang zeros. Their [extended analysis](https://arxiv.org/abs/2501.18904) studies three-dimensional Ising, Potts and heavy-quark systems. The square-lattice example above is a small independent test of the ratio principle with known limits.
* [Wada and colleagues (2026)](https://arxiv.org/abs/2605.19964) examine finite-size corrections in a mean-field model. [Guo and colleagues (2026)](https://arxiv.org/abs/2603.15116) follow drifting leading-zero scaling in quantum spin models. Both motivate retaining the whole sequence of effective exponents and checking competing explanations for drift. Our tests cover classical finite histograms.

## Reproduce the comparisons

Run from the repository root. The C++ checks have no external data requirements. The final command adds the independent NumPy and SciPy calculations.

```sh
out=build/klimax-zeros
cmake -S foundations/klimax -B "$out" -DCMAKE_BUILD_TYPE=Release -DKLIMAX_CHECKS=ON
cmake --build "$out" -j2 --target example_klimax_zeros check_klimax_zeros \
  check_klimax_zeros_contour check_klimax_zeros_cumulants \
  check_klimax_zeros_lee_yang check_klimax_zeros_sampling
ctest --test-dir "$out" -R '^check_klimax_zeros' --output-on-failure
"$out/example_klimax_zeros"
python3 foundations/klimax/zeros/tests/reference.py \
  "$out/example_klimax_zeros" "$out/check_klimax_zeros_sampling"
```

Each example row starts with an observable and a linear size. `field` lists the first two angles, their beta derivatives, the ratio and its derivative. `fisher` lists the real and imaginary parts, radius and count. `pair` gives the starting order, two thermal coordinates and prediction error, then the field angle and prediction error. `cross` uses the larger size, beta, common ratio, slope difference and local field and thermal exponents. `chain` lists the two angles and their ratio.

[`reference.py`](tests/reference.py) constructs $2^L\times 2^L$ complex row transfer matrices from row spins alone. It evaluates $\operatorname{tr}(T^L)$, differentiates by cyclicity, solves the two angular brackets with Brent's method and solves a real two-component system for each Fisher zero. Two uniform phase meshes check the winding. A Cauchy integral evaluated by discrete Fourier transform gives the inverse powers independently of the cumulant recurrence. A two-by-two matrix pencil yields the pair estimates. The script also recomputes every sampled root and its jackknife from the block counts with the quadratic formula.

On GCC 14.2 Release and Clang 20.1 with address and undefined-behavior sanitizers, 243 checks across the five programs passed. With NumPy 2.1.3 and SciPy 1.15.3 the largest absolute differences were $2.5\times10^{-12}$ across 157 thermodynamic quantities and $3.4\times10^{-11}$ across 3,584 sampling quantities. These are numerical comparisons for the reported cases.
