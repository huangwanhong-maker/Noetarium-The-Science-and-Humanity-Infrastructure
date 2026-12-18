# Can a detector tell which way a record runs?

Consider six states on a ring. Each tick advances clockwise with probability 0.75, retreats with probability 0.10, or stays put. At stationarity every state has probability 1/6. A camera with two brightness levels records the labels `001011` around the ring. A short movie can hide the current completely.

| Consecutive frames | Full state | Binary camera | 12% label errors | Every second frame | Every fourth frame |
|---:|---:|---:|---:|---:|---:|
| 2 | 1.30969 | 0 | 0 | 0 | 0 |
| 3 | 1.30969 | 0 | 0 | 0 | 0 |
| 4 | 1.30969 | 0.10206 | 0.01913 | 0.00296 | 0.000109 |
| 6 | 1.30969 | 0.15929 | 0.03128 | 0.00951 | 0.000214 |
| 8 | 1.30969 | 0.18198 | 0.03666 | 0.01370 | 0.000261 |

Entries are relative entropy in nats per **observed interval**, dividing each word divergence by one less than its length. The first column of results uses the underlying state every tick. The last two columns subsample a noiseless binary camera. The hidden path spans more ticks at these strides. The score makes no assumption of Markov dynamics for the camera output.

Link `klimax::criticality`. This C++20 example compares a four-frame word with its time reverse.

```cpp
#include <klimax/criticality/hidden.hpp>
#include <iostream>

int main() {
  using namespace klimax::criticality::reversal;
  Hidden h{Law(6, 1.L/6), Rows(6, Law(6)), Rows(6, Law(2))};
  Symbols labels{0, 0, 1, 0, 1, 1};
  for (int i = 0; i < 6; ++i) {
    h.transition[i][i] = .15;
    h.transition[i][(i+1)%6] = .75;
    h.transition[i][(i+5)%6] = .10;
    h.detector[i][labels[i]] = 1;
  }
  Alphabet a(2, 4);
  auto result = predict(a, h);
  auto code = a.encode(Symbols{0, 0, 1, 0});
  std::cout << result.words[code] << ' ' << result.words[a.reverse(code)] << '\n'
            << result.measured.relative_entropy/3 << '\n';
}
```

## The reversal operation

In [`reversal.hpp`](include/klimax/criticality/reversal.hpp), `Alphabet(K,m)` represents $K^m$ ordered words, indexed as base-$K$ integers with the earliest symbol first. The optional third argument specifies an involution $r$ on individual symbols. Use the identity for even variables. For three velocity bins in negative, zero, positive order use `{2,1,0}`. Time reversal maps $(a_1,\ldots,a_m)$ to $(r(a_m),\ldots,r(a_1))$. Reversing positions alone can assign an arrow of time to a reversible process.

`count(record, lag)` slides one sample at a time through a regularly indexed sequence of optional symbols. A word spans $1+(m-1)\,\mathrm{lag}$ positions. A gap anywhere inside this span invalidates the word. Count separate records separately. Do not wrap across the end of a trial. Dimension limits are $K\ge2$, $m\ge1$ and $K^m\le2^{20}$.

`measure(alphabet, weights)` normalizes nonnegative weights and compares the resulting law $P$ to $Q(w)=P(Rw)$. The most imbalanced pair is identified by the code of its more frequent orientation, with code zero used if all differences vanish.

| Field | Expression | Range |
|---|---|---|
| `relative_entropy` | $\sum P\log(P/Q)$ | 0 to infinity |
| `jensen_shannon` | $D(P\Vert (P+Q)/2)$, equal to the two-sided average by involution | 0 to $\log 2$ |
| `variation` | half the sum of absolute differences | 0 to 1 |
| `triangular` | $\frac12\sum (P-Q)^2/(P+Q)$ over positive denominators | 0 to 1 |
| `unmatched` | total mass on words whose reverse is absent | 0 to 1 |

A single positive unmatched count makes empirical relative entropy infinite. The code keeps that distinction explicit. Bounded scores can still overstate the effect in a sparse catalogue. Compare them with a null that retains the sampling scheme.

## Exact benchmark for a partially observed process

[`hidden.hpp`](include/klimax/criticality/hidden.hpp) accepts a stationary probability vector $\pi$, row-stochastic transition matrix $T$ and memoryless emission probabilities $B_{ia}$. The optional hidden parity $s$ must obey $B_{ia}=B_{s(i),r(a)}$. The input is checked for this symmetry and stationarity. Predictions use $T^d$ for stride $d$ and sum all hidden trajectories by forward recursion. At most 1,024 hidden states and strides through one million are accepted. The dense calculation is practical for small examples. Storage for the returned word probabilities grows exponentially in $m$.

For the hidden states let $D_1=D(\pi\Vert s\pi)$ and let $D_2$ compare $\pi_iT_{ij}$ with $\pi_{s(j)}T_{s(j),s(i)}$. A stationary path with $n$ transitions has divergence $D_1+n(D_2-D_1)$. This follows by writing its probability as a product of pair probabilities divided by interior state probabilities. The initial term matters when the parity changes the stationary distribution. `hidden_sampled` uses $m-1$ transitions under $T^d$, `hidden_full` uses $d(m-1)$ transitions under $T$.

Both subsampling and the specified detector commute with reversal. The log-sum inequality therefore bounds the measured word divergence by the sampled state divergence, itself bounded by the full divergence. These are finite-trajectory statements. Converting an observed divergence to physical entropy production would require a thermodynamic model and a justified reverse protocol. A nearly reversible measurement can conceal a large hidden current.

## Comparing observed records

`Contrast(alphabet, blocks)` takes 2 to 21 nonempty count tables for independent experimental records. Use the **same ordered blocks** for every lag, alphabet and word length passed to `test(family)`. The null requires invariance of the joint data under independent reversal of any subset of the blocks. It allows dependence between the overlapping words within a block, and different block lengths.

For each unordered reversal pair $j$, let $d_{jb}$ denote the difference of its two counts in block $b$, $n_j$ its pooled total and $N$ the total number of words including palindromes. Reversing a block simply changes the sign of its differences. The pooled triangular statistic at signs $\epsilon_b$ is

$$
T(\epsilon)=\frac1N\sum_{j:n_j>0}\frac{(\sum_b\epsilon_b d_{jb})^2}{n_j}.
$$

A Gram matrix built from the weighted differences gives the statistic for all $2^{B-1}$ orientations, since simultaneous reversal leaves it unchanged. The trace gives the null mean. For comparisons across several settings, divide each statistic by its own null mean and take the maximum, retaining zero for a statistic that vanishes identically. `p` compares each statistic with its own orbit, `adjusted_p` uses the distribution of the maximum and `omnibus_p` tests the joint null. Ties count against rejection. The maximum test calibrates the declared family under the joint symmetry assumption. Undeclared searches for thresholds or block definitions require their own treatment.

## Melbourne precipitation

Use the same [hourly inputs, units, credit and checksum as the burst study](bursts.md#an-hourly-record-from-melbourne). Split into 17 UTC calendar years from 2009 through 2025. Encode zero precipitation, measurable amounts below 1 mm, and amounts of 1 mm or more as symbols 0, 1 and 2. Here an hourly accumulation has even parity.

| Length | Lag (h) | Words | Total variation | Unmatched mass | Raw probability | Maximum-adjusted probability |
|---:|---:|---:|---:|---:|---:|---:|
| 2 | 1 | 148,999 | 0.00163 | 0 | 0.000687 | 0.00157 |
| 2 | 3 | 148,965 | 0.00185 | 0 | 0.0104 | 0.0295 |
| 2 | 12 | 148,812 | 0.00577 | 0 | 0.000198 | 0.000519 |
| 4 | 1 | 148,965 | 0.00439 | 0 | 0.00146 | 0.287 |
| 4 | 3 | 148,863 | 0.00863 | 0 | 0.000137 | 0.148 |
| 4 | 12 | 148,404 | 0.01951 | 0 | 0.0000153 | 0.0175 |
| 6 | 1 | 148,931 | 0.01101 | 0.000712 | 0.000504 | 0.542 |
| 6 | 3 | 148,761 | 0.02275 | 0.000403 | 0.0000153 | 0.387 |
| 6 | 12 | 147,996 | 0.03650 | 0.000466 | 0.0000153 | 0.191 |

The largest raw total variation occurs with six symbols at 12-hour spacing. All three six-symbol catalogues contain unmatched words. The strongest adjusted comparison uses just two symbols at 12 hours. There are 12,770 light-to-dry pairs and 12,468 dry-to-light pairs there. The joint fraction is 34 of 65,536 orientations. This is a descriptive sensitivity experiment. Independent reversal of years would also reverse seasonal and diurnal forcing, and adjacent years can share anomalies. Weather model changes can alter the readout. None of the scores establishes an approaching transition.

## Finite proofs

[Lean certificates](../../../formal/lean/Noetarium/Mathematics/ReversalCertificates.lean) prove the total variation bound for integer path weights and rational memoryless sensors, including nontrivial parities. They establish the complementary-sign symmetry and exact second moment used above. They also explain the two blank scales in the ring. For stationary binary data, equality of the left and right `00` marginals forces equal probabilities for `001` and `100`. The same argument with `11` pairs equates `011` and `110`. Every other triple is its own reverse. This argument applies to the stationary law, while counts in one record can retain an endpoint effect. Run the [certificate audit](../../../formal/lean/Noetarium/Mathematics/) separately from the floating-point tests.

## Verification and literature

```sh
cmake -S foundations/klimax -B build/reversal -DKLIMAX_CHECKS=ON
cmake --build build/reversal --target check_klimax_reversal
ctest --test-dir build/reversal -R '^check_klimax_reversal$' --output-on-failure
python foundations/klimax/criticality/tests/reversal_reference.py build/reversal/check_klimax_reversal
python data/acquisition/fetch.py open-meteo-hourly --profile melbourne
python foundations/klimax/criticality/tests/reversal_reference.py build/reversal/check_klimax_reversal \
  --rain data/cache/open-meteo-hourly/melbourne/hourly.json
```

The [C++ checks](tests/check_reversal.cpp) include an irreversible cycle that becomes reversible under the appropriate state parity, an asymmetric stationary velocity distribution, missing intermediate samples, deterministic sensors and ties. The [independent NumPy and SciPy checks](tests/reversal_reference.py) run backward probability products over every word, compare 4,878 ring values and optionally rebuild all nine precipitation tables using sliding windows. They pool the reversed counts directly for every orientation.

* [Roldán and Parrondo](https://arxiv.org/abs/1201.5613) discuss relative entropy of stationary trajectories and inference from partial observations. [Random coarse-graining](https://arxiv.org/abs/2508.11586) also addresses uncertainty in the recording process. The finite calculation here assumes a known fixed emission kernel.
* [Dynamical correlation bounds](https://arxiv.org/abs/2608.03619) provide another route when long words are too sparse. The [2026 Earth subsystem study](https://www.nature.com/articles/s43247-025-03165-5) asks how time asymmetry changes near tipping. A single stationary comparison cannot establish a trend.
* A [2026 precipitation preprint](https://egusphere.copernicus.org/preprints/2026/egusphere-2026-7539/) investigates asymmetry across scales and rain-generating mechanisms. Gridded hourly records and five-minute instrumental series have different temporal and spatial support.
