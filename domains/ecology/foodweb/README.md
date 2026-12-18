# Food webs, carbon flows and disturbance response

A summer food web can show which resources support a fish population. A carbon account can trace material through recycling loops. Predicting recovery from disturbance requires an additional model of how rates change with biomass. This module keeps those three questions separate.

Link `ecology::foodweb` in C++20. The examples use the namespace of the same name. Matrices are dense, square and row major. **Rows donate to columns** in a feeding or transfer matrix. The derived diet matrix reverses that direction because a consumer looks back toward its food. In a community Jacobian, rows are responding populations and columns are perturbed populations.

| Question | Inputs | Header and functions |
|---|---|---|
| What supports each consumer? | Feeding weights, including any cannibalism | [trophic.hpp](include/ecology/foodweb/trophic.hpp) · `trophic`, `level_sensitivity`, `directionality`, `cascade` |
| How far can its level move under incomplete diet information? | Bounds on prey shares | [uncertainty.hpp](include/ecology/foodweb/uncertainty.hpp) · `trophic_envelope` |
| Where does carbon circulate or leave? | Transfers, inputs, exports, respiration | [flows.hpp](include/ecology/foodweb/flows.hpp) · `audit`, `close_boundary`, `throughflow`, `organization` |
| What local dynamics are compatible with these assumptions? | Biomass, fluxes, efficiency, saturation and external slopes, or an existing GLV system | [interactions.hpp](include/ecology/foodweb/interactions.hpp) · `linearize`, `glv_jacobian`, `relative_jacobian` |
| Can a small perturbation grow transiently? | Continuous-time Jacobian and the relevant disturbance | [stability.hpp](include/ecology/foodweb/stability.hpp) · `stability`, `pulse_gain`, `response`, `press`, `variability` |
| Does a repeating sequence of seasons recover? | Ordered matrices, durations and optional forcing | [seasonal.hpp](include/ecology/foodweb/seasonal.hpp) · `seasonal` |

## Chesapeake Bay application

The [public example](examples/chesapeake.cpp) uses the summer network in [Baird and Ulanowicz's Chesapeake Bay study](https://doi.org/10.2307/1943071), from the [Netzschleuder collection of Ulanowicz networks](https://networks.skewed.de/net/foodweb_ulanowicz). The archive contains 39 nodes and 177 directed carbon flows. The [reference script](tests/reference.py) verifies the edge list hash and the node types before analysis.

* **Carbon flows.** Keep all 36 internal compartments, including dissolved, suspended and sediment organic carbon. Use nodes 36, 37 and 38 as external input, export and respiration, respectively. Some compartment budgets differ slightly between inflow and outflow. The largest discrepancy relative to the larger margin is $5.1955\times10^{-5}$. With a declared ceiling of $6\times10^{-5}$, the example records 1.310463 additional input units and 0.535684 additional export units as balancing terms. These are bookkeeping assumptions. They represent neither observed imports nor measured stock changes.
* **Feeding.** Keep links into the 33 living compartments. The three organic pools can supply food. Transfers into them include detrital returns, so the example excludes those from the feeding matrix. This treats the pools as basal resources alongside phytoplankton and benthic diatoms. Basal attribution then stops at those resources. A share assigned to sediment organic matter says nothing about its ultimate primary origin.
* **Uncertainty.** Independently allow each positive prey share to vary from 90% to 110% of its observed share, capped at one, subject to the consumer's diet summing to one. Absent links remain absent. These intervals illustrate sensitivity to a specified diet model. They have no statistical coverage interpretation.

| Consumer | Trophic level | Lower | Upper | Variance of path length |
|---|---:|---:|---:|---:|
| Zooplankton | 2.1600 | 2.1383 | 2.1829 | 0.3217 |
| Oysters | 2.0828 | 2.0719 | 2.0943 | 0.1634 |
| Blue crab | 3.5345 | 3.4813 | 3.5878 | 0.6964 |
| Striped bass | 3.8644 | 3.8080 | 3.9224 | 0.5472 |

The balanced account gives **19.42% cycled throughflow** and 3.6313 expected compartment visits per unit of external input. The feeding network gives a weighted trophic incoherence of 0.30221 under the prey-averaged definition and a minimum mean squared step error of 0.01254 under the directed-network fit below. These statistics use different objectives. The public application makes no claim about dynamic stability because the flow archive alone cannot determine a Jacobian.

## 1. Feeding paths and uncertainty

### Worked example

Two resources feed consumer 2 in a 3 to 1 ratio. Consumer 3 eats both resource 1 and consumer 2. Suppose we know only that consumer 2 supplies 60% to 90% of consumer 3's diet.

```cpp
#include <ecology/foodweb/trophic.hpp>
#include <ecology/foodweb/uncertainty.hpp>
#include <iostream>

int main() {
  using namespace ecology::foodweb;
  Matrix f(4);
  f(0, 2) = 3;
  f(1, 2) = 1;
  f(1, 3) = 1;
  f(2, 3) = 3;
  auto t = trophic(f);
  auto bounds = DietBounds{t.diet, t.diet};
  bounds.lower(3, 2) = .6;
  bounds.upper(3, 2) = .9;
  bounds.lower(3, 1) = .1;
  bounds.upper(3, 1) = .4;
  auto e = trophic_envelope(bounds);
  auto loss = cascade(f, {0}, Vector(4, .5));
  std::cout << t.level[3] << ' ' << t.source(3, 0) << ' '
            << t.path_variance[3] << '\n'
            << e.minimum.level[3] << ' ' << e.maximum.level[3] << '\n'
            << loss.survivors.size() << '\n';
}
```

The first line prints `2.75 0.5625 0.1875`. The top consumer has level 2.75. Following random prey choices backward, the chance of reaching resource 0 is $0.75^2$. Path length has variance 0.1875. The next line gives the level range `2.6 2.9`. Removing resource 0 with a minimum retained diet of one half leaves one survivor, resource 1.

### What a level measures

For feeding weights $F_{ij}$ from prey i to consumer j, form $P_{ji}=F_{ij}/\sum_k F_{kj}$. A node with no incoming food has a zero row in $P$ and is treated as basal. Resolve missing diets before use. A recorded absence, a true basal resource and an unsampled diet can have different ecological meanings.

The fundamental matrix $N=(I-P)^{-1}$ counts expected visits, including the starting node. Each nonbasal node must have a path back to a basal resource. This condition allows cannibalism and feedback with an escape route. A closed consumer cycle has no finite basal hitting time, so `trophic` rejects it. For each starting consumer,

* `level` is $h=N\mathbf{1}$, equivalently one plus mean prey level for consumers and one for basal nodes.
* `source(i,b)` equals $N_{ib}$ in basal columns and zero elsewhere. Each row sums to one.
* `omnivory` is the variance of immediate prey levels $v_j=\sum_i P_{ji}(h_i+1-h_j)^2$. `effective_prey` is the exponential of diet entropy, with zero assigned to basal nodes.
* `path_variance` is $Nv$, by conditioning on the first step. A specialist feeding on an omnivore can inherit variation even when its own omnivory is zero.
* `incoherence` is the square root of the feeding-weighted mean of $(h_j-h_i-1)^2$. This extends the unit-link statistic of [Johnson and colleagues](https://wrap.warwick.ac.uk/id/eprint/64693/1/WRAP_Johnson_1404.7728v3.pdf). With no links the statistic is absent.

For a target k, `level_sensitivity(t,k)(i,j)` differentiates its level with respect to the log of one positive raw feeding weight. From $(I-P)dh=dP\,h$,

$$
\frac{\partial h_k}{\partial\log F_{ij}}=N_{kj}P_{ji}(h_i+1-h_j).
$$

The derivatives across all prey of a consumer sum to zero. Scaling its entire intake leaves the diet proportions unchanged. Missing links have zero sensitivity under a multiplicative perturbation.

### Network direction without basal nodes

`directionality` also applies to directed graphs without basal resources. It fits a height $z$ minimizing

$$
F_0=\frac{\sum_{ij} F_{ij}(z_j-z_i-1)^2}{\sum_{ij}F_{ij}}.
$$

Following [MacKay, Johnson and Sansom](https://pubmed.ncbi.nlm.nih.gov/33047061/), solve the Laplacian system with symmetric weights $F+F^\top$ and right side equal to incoming minus outgoing weight. Morphe identifies weak components. One height per component is pinned during the solve, then each component is centered separately. Self-loops incur unit error. At the optimum the weighted mean step equals $1-F_0$. The result is a relative height and a **mean square**, distinct from the root mean square above. Do not interpret a height as an absolute trophic position or compare offsets across components.

### Diet bounds

`DietBounds` contains lower and upper matrices in **consumer by prey** orientation. Zero upper rows are basal. Other rows must admit a distribution summing to one. Intervals for different consumers are independent. This does not model a common prey supply constraint across consumers.

For each extremum solve the Bellman equations $h_i=1+\operatorname{ext}_{p_i}p_i h$. The feasible set for row $p_i$ is its box intersected with the probability simplex. Start at the lower bounds and assign spare mass in increasing order of prey levels for a minimum, decreasing order for a maximum. Exchanging mass between any two prey proves this greedy update is optimal for the current levels. Alternate exact linear policy evaluation with these updates. A policy here is one entire choice of the diet matrix. See [Krak on imprecise Markov chains](https://arxiv.org/abs/2104.10188) for hitting-time computations.

To guarantee finite bounds, begin with basal nodes. Accept any row forced to move some mass to the accepted set, either by positive lower bounds there or by insufficient upper capacity elsewhere. Repeat. If nodes remain, the bounds admit or nearly admit a closed diet loop. The function rejects this case. For a finite optimum each returned endpoint includes a witness diet, the iteration count and the maximum absolute Bellman residual. With exact arithmetic and residual $r<1$, monotonicity bounds the true endpoint between $h/(1+r)$ and $h/(1-r)$. Computed residuals are floating-point diagnostics. Near-closed classes can be ill-conditioned. Failed convergence and poorly resolved absorption probabilities raise exceptions.

### Resource loss

`cascade` takes a set of primary removals and one minimum retained fraction per node. A surviving consumer needs a path from a surviving original basal resource and sufficient remaining weight relative to its original diet. Equality at the threshold survives. Losses occur simultaneously in rounds until no more nodes fail. Unsupported cycles cannot sustain themselves. `retained` reports fractions after all losses, even for removed consumers.

This is a static bottom-up stress test inspired by [energetic extinction thresholds](https://pubmed.ncbi.nlm.nih.gov/23685067/) and [recent empirical applications](https://pubmed.ncbi.nlm.nih.gov/41537986/). Predators cannot switch prey and the model omits population dynamics. [Drought-related rewiring](https://pubmed.ncbi.nlm.nih.gov/41286269/) illustrates why those assumptions matter.

## 2. Open ecosystem accounts

### Worked example

Two compartments exchange eight units one way and four back. The vectors after the matrix give boundary inputs, exports and dissipation, in that order.

```cpp
#include <ecology/foodweb/flows.hpp>
#include <iostream>

int main() {
  using namespace ecology::foodweb;
  Matrix f(2);
  f(0, 1) = 8;
  f(1, 0) = 4;
  Network w{f, {6, 2}, {1, 3}, {1, 3}};
  auto t = throughflow(w);
  std::cout << t.total << ' ' << t.cycling_index << ' '
            << t.average_visits << ' ' << organization(w).throughput << '\n';
}
```

This prints `20 0.32 2.5 28`. Each compartment has ten units of throughflow. The two transfer fractions are 0.8 and 0.4. Their product, 0.32, is the probability of returning to either starting compartment. External inputs total eight. Throughflow divided by inputs gives 2.5 expected visits. Counting every internal and boundary link once instead gives 28 units of throughput.

### Conservation, returns and fate

Use a common quantity, area and period. For carbon, respiration exits to the environment. A transfer moves carbon from one compartment to another. Avoid mixing energy, nitrogen and carbon in one matrix.

`audit` reports inflow, outflow and their difference by node. Genuine stock accumulation calls for a time-dependent model. `close_boundary` is an explicit scenario for small discrepancies. A surplus goes to the export channel, a shortfall to the input channel. The original network is unchanged. Both correction vectors are returned. This operation cannot identify which observation was in error.

`throughflow` requires every compartment to have positive throughflow and a path to a boundary exit, with relative balance error at most $10^{-11}$. Set $T_i$ equal to total outflow, including exports and dissipation. For internal transfers $F$, form $G_{ij}=F_{ij}/T_i$ and $N=(I-G)^{-1}$. This walk follows the material forward. Perfect mixing within compartments is assumed.

* `by_source(i,j)` equals external input i times $N_{ij}$. Summing over sources reproduces $T_j$.
* `to_export(i,j)` and `to_dissipation(i,j)` are fractions of an input entering at i that ultimately leave by each channel at j. Multiply $N_{ij}$ by that channel's share of j's outflow. Each combined row sums to one.
* The return probability is $1-1/N_{ii}$ because expected visits restart after a return. Finn's cycling index is the average of these probabilities weighted by throughflow. Self-transfers are included. [Network environ analysis](https://people.uncw.edu/borretts/documents/BorrettOsidele_2006_lanier_arXiv.pdf) and [enaR](https://besjournals.onlinelibrary.wiley.com/doi/full/10.1111/2041-210X.12282) describe related conventions.

Expected visits count transfers and entries. To study elapsed transit time, stocks and turnover rates are also required. See the [soil compartment models](../soils/include/ecology/soils/soils.hpp).

### Organization of flows

`organization` uses the joint distribution of link amounts divided by their sum $S$. The default boundary has one input source and two separate sinks for export and dissipation. Use `Boundary::internal_only` to exclude all external links. Capacity is $S$ times joint entropy. Ascendency is $S$ times mutual information between donor and recipient. Their difference is overhead. Entropies use bits, so the scaled indices have units of bits times flux. Relative ascendency is absent when capacity is zero. Comparisons require the same compartment aggregation and boundary convention. See [enaR's ascendency documentation](https://seelab.github.io/enaR/reference/enaAscendency.html).

## 3. Dynamics and perturbations

### Specify a community matrix

Provide a signed continuous-time Jacobian directly, call `glv_jacobian` on an interior equilibrium from [communities](../communities/include/ecology/communities/communities.hpp), or declare `FeedingModel` assumptions. The GLV construction checks the per-capita rate residual before returning $\operatorname{diag}(B^*)A$.

For `FeedingModel` use positive reference biomasses $B_i^*$, feeding amounts $F_{ij}$ in biomass per time, conversion efficiencies $e_{ij}$ and saturation parameters $s_j$ in $[0,1]$. With relative biomasses $x_i=B_i/B_i^*$ and baseline prey shares $P_{ji}$, assume a shared handling-time denominator

$$
f_{ij}(x)=F_{ij}\frac{x_i x_j}{1-s_j+s_j\sum_k P_{jk}x_k}.
$$

At the reference point the log derivative in direction k is $\delta_{ik}+\delta_{jk}-s_jP_{jk}$. `linearize` applies the resulting flux derivative as a loss to prey i and an efficiency-scaled gain to consumer j. It adds the specified own-biomass `other_slope` for each population. `other_net` reports the net non-feeding flux needed at the reference state for stationarity. Verify its sign and magnitude against independent production and loss information. This is a particular local closure motivated by [generalized food-web modelling](https://user.iiasa.ac.at/~dieckman/reprints/GrossEtal2009.pdf). It supplies no fitted parameters.

For a diagonal biomass matrix D, `relative_jacobian` returns $D^{-1}JD$. This preserves eigenvalues. Reactivity, transient gain and forcing covariance depend on the units. Transform both disturbances and observations consistently.

### Pulses, sustained pressures and variability

For deviations y satisfying $\dot y=Jy+u$, `stability` computes the largest real eigenvalue part a. If $a<0$, small disturbances decay asymptotically and the e-folding time is $-1/a$. Values near zero within a scale-relative tolerance are classified as unresolved. `reactivity` is the leading eigenvalue of $(J+J^\top)/2$, the maximum instantaneous growth rate of log Euclidean norm. A stable community can be reactive, as discussed by [Arnoldi, Loreau and Haegeman](https://pubmed.ncbi.nlm.nih.gov/26542944/) and in [work on complex communities](https://pubmed.ncbi.nlm.nih.gov/37938574/).

* `pulse_gain(J,t)` gives the largest singular value of $\exp(tJ)$ and a maximizing initial perturbation. This is gain at the chosen horizon. Finding a peak over time requires checking additional horizons.
* `response` propagates an initial deviation and constant forcing using an augmented matrix exponential, including when J is singular. For stable J, `press` gives the long-run response matrix $-J^{-1}$ to an additive forcing.
* For stable J and positive semidefinite white-noise covariance Q per time, `variability` solves $JC+CJ^\top+Q=0$. It distinguishes total variance $\operatorname{tr}C$ from variance of the sum $\mathbf{1}^\top C\mathbf{1}$. Synchrony divides the latter by the squared sum of standard deviations and is absent for zero variance.
* The companion equation $J^\top P+PJ+I=0$ gives $\operatorname{tr}C=\operatorname{tr}(PQ)$. Under unit trace of Q the largest total variance is the leading eigenvalue of P. Rank-one forcing along its leading eigenvector attains it. The implementation returns this direction and checks both equation residuals.

### Worked example · A seasonal reversal

```cpp
#include <ecology/foodweb/seasonal.hpp>
#include <iostream>

int main() {
  using namespace ecology::foodweb;
  Matrix a(2), b(2);
  a.a = {-1, 4, 0, -1};
  b.a = {-1, 0, -4, -1};
  auto u = stability(a);
  auto cycle = seasonal({{a, 1}, {b, 1}});
  std::cout << u.abscissa << ' ' << u.reactivity << ' '
            << pulse_gain(a, 1).amplification << '\n'
            << stability(.5 * (a + b)).abscissa << ' '
            << cycle.multiplier << '\n';
}
```

This prints `-1 1 1.55836` and `-1 1.88498`. The first season is stable and reactive. The second is also stable. Even the time-averaged matrix is stable. But the one-cycle propagator is

$$
e^B e^A=e^{-2}\begin{pmatrix}1&4\\-4&-15\end{pmatrix},
$$

whose spectral radius is $e^{-2}(7+\sqrt{48})>1$. Repeated switching amplifies some disturbances. This constructed example illustrates a property of noncommuting dynamics. It uses no Chesapeake parameter estimates.

`seasonal` composes the linear and constant parts of each season in time order. `multiplier` is the spectral radius of the full-period linear map M. The growth rate is its log divided by the period. For a resolved stable cycle and accumulated offset b, solving $(I-M)y=b$ gives the attracting periodic response at the first boundary. The function returns all season starts and the final closure error. The same state coordinates must apply across seasons. For a periodic baseline, supply matrices along that trajectory and deviations from it. See [periodic consumer–resource interactions](https://pmc.ncbi.nlm.nih.gov/articles/PMC10523078/) and [seasonal changes in natural food webs](https://pubmed.ncbi.nlm.nih.gov/39891499/).

All dynamic results are local to a stated reference state or path. They cannot determine nonlinear collapse thresholds, extinction probabilities or recovery from arbitrary large disturbances. [Recent work on food-web complexity and ecosystem functioning](https://pubmed.ncbi.nlm.nih.gov/42386959/) also motivates measuring actual function alongside network indices.

## Checks and reproduction

Calx supplies dense solves, QR, matrix exponentials, eigenvalues and Lyapunov equations. These routines suit small and medium networks. Many calculations require quadratic storage and cubic work. Nearly closed loops, poorly resolved diet shares, nonnormal matrices near stability boundaries and very long horizons can cause large numerical errors. Check physical and numerical residuals before interpreting a result.

From the repository root run

```sh
out=build/foodweb
cmake -S domains/ecology -B "$out" -G Ninja
cmake --build "$out" --target check_ecology_foodweb_trophic \
  check_ecology_foodweb_uncertainty check_ecology_foodweb_flows \
  check_ecology_foodweb_interactions check_ecology_foodweb_stability \
  check_ecology_foodweb_seasonal
ctest --test-dir "$out" -R '^check_ecology_foodweb_' --output-on-failure
```

The C++ checks run offline. They cover hand calculations, random network identities, finite-difference Jacobians and link sensitivities, exhaustive diet corners, rank-one noise attainment and seasonal composition. The optional independent [Python reference](tests/reference.py) uses NumPy and SciPy.

```sh
python3 domains/ecology/foodweb/tests/reference.py
cmake --build "$out" --target example_ecology_chesapeake
curl -fsSL https://networks.skewed.de/net/foodweb_ulanowicz/files/chesapeake.csv.zip \
  -o "$out/chesapeake.zip"
python3 domains/ecology/foodweb/tests/reference.py \
  --archive "$out/chesapeake.zip" --binary "$out/example_ecology_chesapeake"
```

For the public data, Python sums first-arrival paths and forward transfer powers, fits a weighted incidence matrix by least squares and checks nine system statistics and 13 metrics per internal compartment. It independently computes the diet bounds by two linear programs. Start one walk at every node, with total visits $x_i$ and transitions $y_{ij}$ from consumer i to prey j. Each node gets one initial visit plus all incoming transitions. Each nonbasal visit produces one outgoing transition. Enforce $L_{ij}x_i\le y_{ij}\le U_{ij}x_i$ and minimize or maximize total visits. A single extremal policy works for all starting nodes, so optimizing their positive sum tests every endpoint.
