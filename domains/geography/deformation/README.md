# Radar deformation through time

An interferogram supplies a change between two acquisitions. Many pairs may share a date, a spatial reference, an atmospheric error or a phase ambiguity. How much motion can those observations identify, and how would a missing or miscounted fringe affect the answer?

`geography::deformation` is a C++20 library for small, dense adjustments at sites or selected pixels. It starts with registered, corrected **unwrapped** pair measurements. See [radar backscatter, phase and coherence](../remote_sensing/sar.md) for two-pass processing. The library reconstructs histories, diagnoses closure failures and estimates the motion components supported by different viewing directions. Two [reproducible archive studies](examples/observations.py) use Envisat at Mount Etna and Sentinel-1 with GNSS across Iceland.

| Question | Interface |
|---|---|
| Are the reference cells available, and what uncertainty do they introduce? | [`reference_patch`](include/geography/deformation/network.hpp) |
| Which dates are tied together and how well? | [`Network` and `pair_covariance`](include/geography/deformation/network.hpp) |
| Which integer errors are distinguishable from motion? | [`profile`](include/geography/deformation/ambiguity.hpp) |
| What trend survives seasonal signals, offsets and network uncertainty? | [`kinematics`](include/geography/deformation/motion.hpp) |
| Does the viewing geometry determine vertical motion? | [`Motion` and `range_direction`](include/geography/deformation/motion.hpp) |
| How well do the observations agree with ground measurements? | [`relative_range` and `agreement`](include/geography/deformation/motion.hpp) |

## A cycle with three possible explanations

`Pair{a,b,y}` means $y=x_b-x_a+\epsilon$. Use one length unit throughout. Standard deviations and fringe spacing use that unit, covariance entries its square. Direction is explicit, so `a` can come later in time than `b`.

```cpp
#include <geography/deformation/ambiguity.hpp>
#include <geography/deformation/motion.hpp>
#include <iostream>

int main() {
  using namespace geography::deformation;
  const std::vector<Pair> pairs{{0,1,2.}, {1,2,3.}, {0,2,33.}};
  const auto errors = pair_covariance(pairs, Vector(3,1.), independent(Vector(3,2.)));
  const Network fit(3,pairs,errors);
  const auto end = fit.difference(0,2);
  if (!end) return 1;
  const auto scan = profile(fit,28.);
  std::cout << fit.components() << ' ' << fit.degrees_of_freedom() << ' '
            << scan.aliases << ' ' << scan.unique() << '\n';
  const auto test = fit.innovation(2);
  if (!test) return 2;
  std::cout << test->difference << ' ' << test->sd << '\n';
}
```

The first line is `1 1 3 0`. The direct pair exceeds the two-step prediction by 28 mm with standard deviation $\sqrt{3}$ mm. A positive fringe on that pair and a negative fringe on either short pair explain the same closure. The routine leaves the data untouched. Additional measurements, external continuity information or spatial unwrapping evidence are needed to select a correction.

## References and covariance

**Phase convention.** For a residual phase with the orientation of `remote_sensing::range_change`, $\Delta R=\lambda\Delta\phi/(4\pi)$ is positive away from the sensor and the fringe spacing is $\lambda/2$. Inspect product metadata before converting. Some archives store displacement positive toward the satellite, reverse the date order or have already converted phase to length. Convert only once. Remove terrain, orbit, timing and propagation contributions appropriate to the product. A low-coherence cell may need masking even when software supplies a number.

**Spatial datum.** For a small collection of cell values $v$ within one interferogram, `reference_patch(v, weights, errors)` normalizes nonnegative weights $w$ and forms

$$
D=I-\mathbf{1}w^T,\qquad v'=Dv,\qquad C'=DCD^T.
$$

NaN marks missing cells. If any positive-weight cell is missing the result is empty. Other missing cells are dropped, and `indices` maps outputs to the original array. This keeps the reference footprint fixed as quality masks change. Model the original covariance for the full set of cells, including the tie points. Shared reference noise correlates sites even if their raw errors are independent. The result can be singular because the weighted reference mean is exactly zero. Use one target's pair history at a time or retain a basis of independent spatial contrasts. Motion of the reference itself changes the estimand.

**Temporal datum.** For $n$ acquisition dates and $m$ pairs, let row $k$ of $B$ have $-1$ at `from` and $+1$ at `to`. Remove masked pairs together with their covariance rows and columns. Retain the full acquisition list. Each connected component has an arbitrary offset. `Network(n,pairs,C,reference)` fixes the specified date to zero in its component and the lowest index to zero in every other component. `components()` includes isolated acquisitions. `datum(i)` identifies each local zero. An isolated date has `supported(i)==false`. The zeros stored in `displacements()` and `covariance()` for isolated dates are placeholders. `difference(a,b)` returns no estimate across components or for unsupported endpoints. Re-referencing within a component changes the coordinate values and covariance, while every estimable difference retains its value and uncertainty.

**Error model.** Supply any symmetric positive definite pair covariance $C$ to `Network`. With independent pair noise $\sigma_k>0$ and shared acquisition delays of positive semidefinite covariance $K$, `pair_covariance` constructs

$$
C=\operatorname{diag}(\sigma_k^2)+BKB^T.
$$

An acquisition entering two pairs with opposite signs generates negative covariance. A common additive delay at all dates cancels. For an unconstrained history, errors of the form $Bu$ lie in the motion subspace. They increase displacement uncertainty without appearing in loop misclosures. Closures alone cannot determine $K$. Supply an external noise estimate or run explicit sensitivity scenarios. `independent(sd)` squares its entries, including when building a diagonal $K$.

## Inversion and ambiguity

Delete the datum columns from $B$, giving $A$. For $C=LL^T$ the [numerical core](include/geography/deformation/adjustment.hpp) solves

$$
L^{-1}A\,P=Q_1R,\qquad
\hat x=P R^{-1}Q_1^T L^{-1}y,\qquad
V=P R^{-1}R^{-T}P^T .
$$

Column-pivoted QR follows Cholesky whitening. The fit uses the absolute supplied uncertainties, without rescaling them by the residual. A numerical rank below the graph rank is an error. The returned displacement covariance restores the deleted rows and columns with deterministic zeros. For a supported contrast the variance is $V_{aa}+V_{bb}-2V_{ab}$.

There are $m-n+c$ independent loops for $c$ components. The oriented fundamental cycles in `cycles()` come from a spanning forest. A cycle vector $f$ has signed edges, closure $f^Ty$ and standard deviation $\sqrt{f^TCf}$. Different cycles can share edges and their errors correlate. For inference, complete $Q_1$ with $Q_2$ and use the whitened closure map $H=Q_2^TL^{-1}$. Then $HB=0$ and $HCH^T=I$. `chi_square()` is $\|Hy\|_2^2$. It has a chi-square law with `degrees_of_freedom()` degrees of freedom under the specified Gaussian model and a fixed design.

For $G=H^TH$, `innovation(k)` gives the conditional prediction error when pair $k$ is withheld, its standard deviation and the standardized residual,

$$
d_k=(Gy)_k/G_{kk},\qquad s_k=1/\sqrt{G_{kk}},\qquad z_k=d_k/s_k .
$$

This accounts for correlation of the omitted pair with the retained data. A bridge edge is the only connection between two sets of dates. For it $G_{kk}=0$ and the result is empty. A large maximum over a network is a screening statistic. The overlapping tests require multiplicity control for formal inference.

For trial whole-fringe excesses $q$ and fringe spacing $h$, `profile` evaluates the minimized misfit $\|Hy-hHq\|_2^2$ without repeatedly inverting the network. The bounds in `SearchOptions` specify maximum absolute cycles per pair $K$, maximum changed pairs $s$ and an explicit work budget. An empty candidate list permits every pair. The default search considers zero plus each single $+1$ or $-1$ fringe. For $p$ eligible pairs it preflights the exact count

$$
\sum_{k=0}^{\min(p,s)}{p\choose k}(2K)^k .
$$

Exceeding the budget throws before the search. Distinct integer corrections that give identical signed sums on every fundamental cycle differ only by an acquisition potential. Their alias test uses integer arithmetic. `aliases` includes the best hypothesis itself. `tied` also includes different cycle signatures within the numerical score tolerance, scaled by $1+\chi^2_{\min}$. `alternative` is the best different signature, if one exists. `unique()` only means uniquely best in the bounded search. Neither confidence nor a cause follows from that flag. A slip affecting every link incident on one date with the appropriate signs is invisible to every closure. Continuous atmospheric, scattering and multilooking biases can also look like phase errors.

## Trend and viewing geometry

`kinematics(fit, time, annual, jumps, nuisance)` uses increasing times in years and returns the following coefficients in order.

1. Linear velocity in length per year.
2. If requested, annual sine and cosine coefficients with phase origin at the first date.
3. One step amplitude per specified date, taking effect at the first observation at or after that date.
4. An optional coefficient for a supplied acquisition covariate. A physically scaled perpendicular baseline can represent sensitivity to residual topographic error.

Every model column is differenced at the corresponding component datum. The fit uses all non-datum displacements and their full joint covariance. Components can share these parameters even if their levels are unknown. A jump confined to the gap between disconnected components has no support. Collinear columns and insufficient support fail explicitly. The temporal chi-square is the **additional** misfit from imposing this model. Add the network chi-square for the total misfit in pair space. Velocity and its uncertainty can change under a new epoch covariance even when the unconstrained displacement estimates do not.

For ground-to-satellite bearing $\alpha$ clockwise from geodetic north and incidence $\theta$ from the local upward vertical, both in radians, `range_direction` returns the derivative of range with respect to east, north and up displacement,

$$
\ell=(-\sin\theta\sin\alpha,-\sin\theta\cos\alpha,-\cos\theta).
$$

Use the look bearing at the ground. Satellite flight azimuth is a different angle. For measurements positive toward the satellite negate either the observation or the corresponding row, with matching covariance sign changes when reversing observations. Directions at separate sites refer to their local frames.

```cpp
#include <geography/deformation/motion.hpp>
#include <cmath>
#include <iostream>

int main() {
  using namespace geography::deformation;
  const ENU north{0,1,0}, up{0,0,1};
  const double z = -std::sqrt(.55);
  std::vector<Projection> observations{{{.6,.3,z},3.}, {{-.6,.3,z},1.}};
  Motion radar(observations, independent(Vector{1.,1.}));
  if (radar.rank()!=2 || radar.contrast(up)) return 1;
  observations.push_back({north,1.});
  Motion combined(observations, independent(Vector{1.,1.,2.}));
  const auto height = combined.contrast(up);
  if (!height) return 2;
  std::cout << height->value << ' ' << height->sd << '\n';
}
```

The two oblique looks determine east and a north-up combination. A north GNSS observation with standard deviation 2 in the same units resolves the remaining direction. Vertical displacement becomes $-1.7/\sqrt{0.55}$ with standard deviation $\sqrt{(0.5+0.09\cdot4)/0.55}$. A hard zero-north assumption would change both. `Motion::contrast` checks the row space by solving the transposed triangular system and returns an empty optional for an unresolved direction. Full covariance needs rank three. A nearly singular geometry can have full rank and large uncertainty.

To compare against a ground station pair, `relative_range` projects target and reference ENU estimates onto their own look directions. Its six-dimensional covariance orders target east, north, up before reference east, north, up. Cross-covariance is retained. Even a common error need not cancel when the look directions differ. Match the same time interval, datum, footprint and sign before comparing with radar. Shared calibration creates dependence between radar and GNSS that must also be considered in formal uncertainty analysis.

## Reproduce the observations

The headers and tests require C++20 and the sibling Calx checkout. From the infrastructure root, run the following commands. The optional [archive reader and independent numerical checks](examples/observations.py) need Python 3, h5py, NumPy and curl. Only `--fetch` accesses the network. The script verifies SHA-256 digests before parsing either cached or newly downloaded files. The seven inputs total about half a megabyte.

```sh
src=domains/geography/deformation
out="$PWD/build/geography-deformation"
mkdir -p "$out/tmp" "$out/cache"
export TMPDIR="$out/tmp" XDG_CACHE_HOME="$out/cache" PYTHONPYCACHEPREFIX="$out/cache"
cmake -S "$src" -B "$out/release" -DCMAKE_BUILD_TYPE=Release -DGEOGRAPHY_CHECKS=ON
cmake --build "$out/release" -j2 --target check_geography_interferometry check_geography_motion example_geography_deformation
ctest --test-dir "$out/release" --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 "$src/examples/observations.py" \
  "$out/release/example_geography_deformation" "$out/data" --fetch
```

Omit `--fetch` to work from the cache. Use `--case etna` or `--case iceland` to run a single study. The [C++ example](examples/observations.cpp) reads a small numerical stream from the script. Neither CTest nor the library needs HDF5, Python or external observations.

### Mount Etna, January 2003 to June 2010

The [KFTS-InSAR test archive](https://github.com/ManonDls/KFTS-InSAR/tree/e18fa84cd16992db5e157d4312cca3295223f1f5/testdata) of [Dalaison and Jolivet](https://doi.org/10.1029/2019JB019150) contains a real 20 by 20 pixel Envisat subset with 214 unwrapped pairs over 61 acquisitions. The script reads `Etna_sample.h5`, verifies the dates against elapsed years and uses the supplied `Jmat` incidence rows. Each pair goes from the column with coefficient $-1$ to that with $+1$, even when this order runs backwards in calendar time. NaNs are omitted independently at each pixel. The first acquisition is the temporal datum.

The example interprets the stored path-equivalent values in mm, following the [KFTS configuration](https://github.com/ManonDls/KFTS-InSAR/blob/e18fa84cd16992db5e157d4312cca3295223f1f5/configs/config_Etna.ini) and [stack preparation](https://github.com/ManonDls/KFTS-InSAR/blob/e18fa84cd16992db5e157d4312cca3295223f1f5/prepare_input.py). The small test archive does not provide an independent absolute motion datum or complete look geometry. Signs below follow the archive matrix. Avoid interpreting these rates as uplift, subsidence or absolute ground speeds.

Three scenarios use the same linear and annual model.

* **Pair noise only** assigns an independent 1 mm standard deviation per pair.
* **Shared dates** adds an independent 2 mm delay per acquisition. Its contributions correlate all pairs that use the same date.
* **Alternate patch** applies the shared-date model after subtracting the mean of cells at zero-based rows 17 and 18, columns 13 and 14. The input already has a spatial reference. This additional operation checks sensitivity to a specified footprint. For each pair take the pixel covariance as $0.8I+\mathbf1\mathbf1^T$ in square mm. Removing the four-cell patch gives a target variance of exactly 1 square mm and cancels the common term.

The standard deviations are modeling choices for the exercise. They are neither measured instrument noise nor the parameters of the original Kalman analysis. Results below report rates in mm/year. The uncertainty beside the shared-date rate is one formal standard deviation conditional on that covariance.

| Pixel (row, column) | Retained pairs | Closure $\chi^2$ / degrees | Pair noise only | Shared dates | Alternate patch |
|---|---:|---:|---:|---:|---:|
| (0, 0) | 202 | 380.76 / 143 | −2.286 | −3.002 ± 0.189 | −2.973 |
| (3, 8) | 212 | 91.46 / 152 | −1.833 | −2.188 ± 0.185 | −2.130 |
| (10, 10) | 207 | 429.56 / 147 | −0.621 | −0.669 ± 0.186 | −0.608 |
| (15, 10) | 214 | 58.59 / 154 | −0.408 | −0.369 ± 0.184 | −0.309 |

The data expose two failure modes. At (0, 0) the acquisition of 13 October 2004 is isolated, so there is no observed displacement there. At (3, 8) one pair is a bridge. Profiling zero and all single-pair errors of one fringe gives three tied hypotheses for that pixel, including the unchanged record. A ±28 mm error on the bridge can always be absorbed into the inferred history. The nominal 28 mm spacing follows the [5.6 cm Envisat ASAR wavelength](https://www.esa.int/da/articles/about-us/directorates/earth-observation-programmes/expert-s-roundtable-asar-interferometry-promises-hyper-accurate-measurements-from-orbit).

In a **separate injection test** the script checks recovery after adding one positive 28 mm error to the first retained pair at each pixel. All four planted errors are uniquely recovered within the single-slip search. This tests sensitivity on those four edges only. No such correction is applied to the observational table. The high closure misfit and maximum absolute standardized innovation of 9.62 at (10, 10) call for further quality control. A pure integer slip is only one possible cause. Formal trend uncertainties are sensitive to the supplied covariance and temporal model.

**Independent calculation.** The Python implementation uses transitive closure for the components and an SVD pseudoinverse of the unreduced incidence matrix. For these error scenarios, referencing the minimum-norm estimate with a within-component differencing matrix $D$ gives $\hat x=DB^+y$ and $V=D[B^+(B^+)^T+K]D^T$. The shared acquisition term lies in the incidence column space. The script compares every epoch and every covariance entry, projects the full bank of trial slips at once, then fits the temporal model directly in pair space by solving with $C$. This checks both stages without reusing the C++ factorization.

### Iceland, June 2015 to October 2021

The six `InSAR_vs_GPS_vels_T…_zenodo.txt` files come from [Cao, Jónsson, Hreinsdóttir and coauthors, *Data for Iceland Kinematics from InSAR*](https://zenodo.org/records/7434807), CC BY 4.0. The [associated paper](https://agupubs.onlinelibrary.wiley.com/doi/full/10.1029/2022JB025546) describes projecting continuous GNSS velocities into the Sentinel-1 lines of sight and using GNSS differences to adjust the radar reference and long-wavelength field. **These are agreement diagnostics after calibration.** They cannot measure accuracy against independent ground truth.

The text files give station labels and coordinates without column headers. We compare the last two velocity columns in mm/year and report sign-invariant diagnostics. Some labels repeat within a track. `agreement` averages repeated residuals within each station, then assigns equal weight to each distinct label. For $n$ unique sites with residuals $d_i$, it reports the bias, RMS and centered RMS as well as the differential score

$$
\operatorname{RMS}_{\rm pair}=
\sqrt{\frac{2}{n(n-1)}\sum_{i<j}(d_i-d_j)^2}
=\sqrt{\frac{2}{n-1}\sum_i(d_i-\bar d)^2}.
$$

This cancels an arbitrary common offset. The routine merges centered moments to compute all pair differences and block deletions without materializing a quadratic table. The example groups sites in one-degree latitude and longitude cells by flooring their coordinates. These cells are a sensitivity device. They do not imply independent errors or equal geographic areas. The last column gives the range of pair RMS after deleting one whole occupied cell at a time. At least two sites must remain after each deletion.

| Track | Records / sites / blocks | Raw scatter | Equal-site scatter | Pair RMS | Block deletion range |
|---|---:|---:|---:|---:|---:|
| 9 | 93 / 90 / 22 | 1.645 | 1.664 | 2.366 | 2.303–2.433 |
| 16 | 60 / 58 / 12 | 1.523 | 1.548 | 2.208 | 1.884–2.330 |
| 111 | 57 / 54 / 16 | 1.856 | 1.865 | 2.663 | 2.349–2.836 |
| 118 | 75 / 73 / 16 | 1.839 | 1.826 | 2.600 | 2.463–2.755 |
| 147 | 46 / 44 / 11 | 1.056 | 1.058 | 1.514 | 1.414–1.602 |
| 155 | 38 / 36 / 9 | 1.559 | 1.591 | 2.282 | 2.037–2.498 |

Scatter uses the population denominator. The independent script computes all pair differences explicitly and rebuilds each withheld set. The six raw track scatters are below 2 mm/year, consistent with the paper. The differential scores address a different quantity. Overlapping pairs and repeated stations across tracks must not be counted as independent replications. For an external assessment reserve separate stations before calibrating ramps, exclude the withheld GNSS from all processing, align epochs and footprints and propagate uncertainty from both systems.

## Checks and method selection

The [network checks](tests/check_interferometry.cpp) cover weighted triangles, common-mode cancellation, arbitrary correlated errors, sign reversal, disconnected components, profile equivalence, cycle aliases and 144 contrast checks across all permutations of four dates. The [motion checks](tests/check_motion.cpp) cover offsets across gaps, seasonal and topographic terms, geometry rank, GNSS covariance and block sensitivity. The fixed correlated example uses $C_{ij}=(1+0.1i)(1+0.1j)0.35^{|i-j|}$ with zero-based pair indices. Independent NumPy reference coefficients use $(A^T C^{-1} A)^{-1}A^TC^{-1}y$ on a small well-conditioned design. The C++ solver avoids squaring the condition number.

| Method | When to consider it |
|---|---|
| [Berardino et al., small baselines](https://doi.org/10.1109/TGRS.2002.803792) and [MintPy](https://yunjunz.github.io/files/Yunjun-2019-mintpy.pdf) | Build interferogram networks that retain coherence, inspect redundancy and integrate spatial error correction before inversion. |
| [LiCSBAS](https://www.mdpi.com/2072-4292/12/3/424) and [KFTS](https://doi.org/10.1029/2019JB019150) | Use large-area quality screening or sequential state updates when new acquisitions arrive. Forecasting across lost coherence depends on a process model. |
| [Systematic short-baseline phase bias](https://elib.dlr.de/190910/1/Characterizing-and-correcting-phase-biases-in-short-t_2022_Remote-Sensing-of.pdf) and [recent non-closure mitigation](https://www.sciencedirect.com/science/article/pii/S2666017225001105) | Investigate persistent fractional cycle errors and changes in scattering. A whole-fringe search cannot model all non-closure. |
| [Automatic three-dimensional unwrapping error correction](https://www.sciencedirect.com/science/article/abs/pii/S0924271624004830) and [a 2026 rock-glacier application](https://agupubs.onlinelibrary.wiley.com/doi/full/10.1029/2026GL124711) | Use the spatial information in neighboring pixels when the time network alone leaves ambiguous edges. |
| [Robust variance–covariance estimation for tropospheric turbulence](https://www.sciencedirect.com/science/article/pii/S0924271625001649) | Estimate noise structure with wider spatial samples when assumed delay models dominate uncertainty. |
| [Fuhrmann and Garthwaite on multi-geometry fusion](https://www.mdpi.com/2072-4292/11/3/241) | Assess sensitivity to viewing directions, horizontal motion and supplementary constraints before interpreting a map as vertical displacement. |

The dense implementation stores pair covariance and closure coordinates with quadratic space and cubic worst-case factorization time in the number of pairs. Spatial reference patches are also dense. Restrict them to selected cells or control sites. Whole-fringe search grows combinatorially even though each trial reuses the fitted network. The code omits spatial phase unwrapping, geocoding, atmospheric estimation and orbital processing. It provides no hazard classification or real-time warning threshold.
