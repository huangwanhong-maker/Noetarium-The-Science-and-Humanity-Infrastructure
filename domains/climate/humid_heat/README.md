# Humid heat from paired observations

The dry bulb measures air temperature. The **thermodynamic wet bulb** asks how far evaporation could cool that air to saturation at the local pressure. The answer depends on when moisture arrives. In [a week in Ghent](ghent.md), shuffling moisture at the same time of day gave very different distributions of humid-hour counts depending on whether a day's readings stayed together.

Link `climate::humid_heat` with C++20. The header-only library has no third-party runtime dependencies. All thresholds in the examples are descriptive choices for a short record. Neither the thermodynamic state nor the count model predicts physiological response.

## One observation and two kinds of uncertainty

[thermo.hpp](include/climate/humid_heat/thermo.hpp) uses Celsius, relative humidity (RH) in percent and **station pressure in pascals**. Convert hPa to Pa. A sea-level pressure field at an elevated site needs a separate reduction to measurement height.

```cpp
#include <climate/humid_heat/thermo.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace climate::humid_heat;
  const Air observation{30, 60, 101325};
  const State x = evaluate(observation);
  const Bounds range = envelope(observation, {.4, 4., 100.});
  // One shared error source and an independent pressure error.
  const std::array<ErrorMode, 2> modes{{{.2, -1., 0.}, {0., 0., 50.}}};
  std::cout << x.wet << " C, box " << range.lower << " to " << range.upper
            << ", local SD " << linearized_sd(x.slope, modes) << " K\n";
}
```

The wet bulb is about 23.813 °C. `State` also gives vapour partial pressure in Pa, water-to-dry-air mass ratio, specific enthalpy in kJ per kg dry air and partial derivatives of wet bulb with respect to each input. The derivatives have units K/K, K per **percentage point** and K/Pa.

- `envelope` takes nonnegative half widths. Its extrema are attainable over a rectangular input set. It clips the humidity interval to 0–100%. The other endpoints must stay in the model domain.
- `linearized_sd` propagates independent unit-variance error sources. Each `ErrorMode` is a column of the input error factor $B$. With wet-bulb gradient $g$, the output is $\|B^Tg\|_2$. A column can perturb both temperature and RH, including with opposite signs. A box width has no automatic SD interpretation. Near saturation or freezing the linear approximation can be poor.
- `at_fixed_vapour(a, replacement)` changes the dry-bulb reading and recomputes RH, leaving partial pressure unchanged. This models a temperature correction when the original temperature and RH describe the same air parcel. A separate humidity measurement referenced to a different temperature requires its own observation model.
- `contrast(a,b)` returns the change from `a` to `b` at a common pressure. It averages the two paths obtained by changing temperature first or last. For each of RH and vapour pressure as the second coordinate, the two contributions sum to the same total. This is a symmetric **accounting identity**. The selected moisture coordinate can even change a contribution's sign.

### Energy balance and branch limits

We use the SI perfect-gas relations in [ASHRAE Fundamentals, ch. 1](https://handbook.ashrae.org/Handbooks/F17/SI/f17_ch01/f17_ch01_si.aspx), particularly liquid saturation pressure (6), humidity ratio (21), enthalpy (30) and adiabatic saturation (31–33). For temperature $T$, pressure $p$, percent humidity $H$, liquid saturation pressure $s(T)$ and vapour pressure $e=s(T)H/100$, write

$$
r(e,p)=0.621945\,e/(p-e),\qquad
h(T,r)=1.006T+(2501+1.86T)r .
$$

At wet bulb $w$, put $r_* = r(s(w),p)$. The evaporated mass per unit dry air is $r_*-r$. It brings liquid enthalpy $4.186w$ per unit water mass. Solve

$$
F(w)=h(w,r_*)-h(T,r)-4.186w(r_*-r)=0.
$$

We bracket the root on $[0,T]$ and obtain the gradient by implicit differentiation, $w_x=-F_x/F_w$. Saturation gives $w=T$ exactly. The derivative

$$
F_w=1.006+4.186r-2.326r_*+(2501-2.326w)\,\partial_w r_*
$$

is positive on the supported domain. The last term alone exceeds $2.326 r_*$ there. Increasing temperature at fixed RH or increasing RH lowers $F$ at fixed $w$. To see the pressure sign, put $L=2501-2.326w$ and $D=2501+1.86T-4.186w$. At the root $Lr_*=Dr+1.006(T-w)$, and $s(w)\ge e$. Thus $F_p=-Lr_*/(p-s(w))+Dr/(p-e)\le0$. This monotonicity gives the two corners used for the bounds.

The module accepts finite dry temperatures 0–60 °C, RH 0–100% and pressure 50–115 kPa. `evaluate` requires a nonnegative liquid-branch wet bulb. A negative root, supersaturated cross state or inadmissible vapour-pressure pairing raises `std::domain_error`. Malformed inputs raise `std::invalid_argument`. We omit ice, condensate loading and nonideal enhancement factors. For nonnegative thresholds a cool, dry sample with a root below zero can still be classified as a miss by the sign of $F$.

**Measurement distinction.** Directly exposed wetted wicks exchange radiation and heat with moving air. The natural wet bulb in outdoor globe-based indices depends on wind, radiation, wick geometry and ventilation. A black globe responds to radiation and convection. Use the measured channels separately. See [Hellebosch et al. (2025)](https://doi.org/10.1175/JAMC-D-24-0243.1) for instrument comparisons and [Hellebosch et al. (2026)](https://doi.org/10.1371/journal.pclm.0000973) for the observation and simulation choices in a metre-scale urban model.

## Frequency and dependence

[frequency.hpp](include/climate/humid_heat/frequency.hpp) evaluates a closed joint threshold, $w\ge w_0$ and $T\ge T_0$. Omit the second threshold to count wet-bulb events alone. Each row counts equally. Aggregate to a common cadence first. A threshold on interval means differs from the number of minutes above a threshold within the interval.

```cpp
#include <climate/humid_heat/frequency.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace climate::humid_heat;
  // Two days, two clock slots per day. Moisture travels with warmth.
  const std::array<Air, 4> a{{{18,40,100000}, {18,40,100000},
                              {32,70,100000}, {32,70,100000}}};
  constexpr Threshold cut{23, 25};
  constexpr auto donor = Moisture::relative_humidity;
  auto f = frequency(a, cut, {.2, 2., 100.});
  auto free = pairings(a, cut, donor);
  auto days = block_pairings(a, 2, cut, donor);
  auto clock = clock_pairings(a, 2, cut, donor);
  std::cout << f.observed << " observed, attainable range "
            << free.least << " to " << free.most << '\n';
  std::cout << "mass on both hot slots hitting the threshold, days "
            << days.at_least(2) << ", independent slots " << clock.at_least(2) << '\n';
}
```

Two slots qualify. Both pairing models have mean one. Swapping entire days gives either zero or two hits, each with mass 1/2. Reassigning humidity independently at each clock gives mass 1/4 on two hits. The intermediate count becomes possible.

| Call | What changes | Result |
|---|---|---|
| `exceeds` | One input triple | Joint event indicator |
| `frequency` | Each triple ranges inside a tolerance box | Certain, observed and possible counts |
| `pairings` | Moisture values move freely across all rows | Observed count, sharp minimum and maximum, exact permutation mean and variance |
| `block_pairings` | Move whole moisture traces between equal-length blocks | Exact integer histogram, mean and variance |
| `clock_pairings` | Use a separate permutation for each slot within the blocks | Convolved probability distribution, mean and variance |

All matching methods hold dry bulb and station pressure fixed. `Moisture::relative_humidity` preserves the observed RH values but changes the distribution of vapour pressure. `Moisture::vapour_pressure` preserves the partial pressures, with RH recalculated at each receiving temperature. If pressure varies, holding vapour pressure fixed still permits changes in mixing ratio. We reject the entire pairing experiment if any allowed reassignment would be supersaturated. Clipping such values would alter the intended margins.

### Attainable counts from two sorted lists

For $n$ observations define $A_{ij}$ as the event indicator if row $i$ receives moisture reading $j$. The score under a permutation is $\sum_i A_{i,\pi(i)}$. Repeated values have distinct labels. Sort the donors by moisture. In every row hits form a suffix, possibly empty. Binary search gives the length $k_i$ of the preceding misses. Sort those lengths too.

1. In ascending $k_i$ order, match each row to its smallest available hit. Earlier columns that miss here will miss on all later rows. Exchanging any larger successful donor with the smallest one leaves at least as many successes available later.
2. For the lower bound, maximize misses. A row can use the smallest unused donor as a miss precisely when its zero-based index is below $k_i$. Saving that donor for a later row cannot increase the possible miss count.
3. Under uniform random matching the mean is $\sum_i(n-k_i)/n$. The variance equals the squared norm of the doubly centred matrix divided by $n-1$, the permutation identity behind [Hoeffding's combinatorial central limit theorem](https://doi.org/10.1214/aoms/1177729545). We use the finite moments without a normal approximation.

For two sorted rows with $d=k_i-k_j\ge0$, the squared distance between their row-centred versions is $d-d^2/n$. Hence

$$
\operatorname{Var}=\frac{\sum_{j<i} d(n-d)}{n^2(n-1)}.
$$

Accumulate $dk_j+d(n-k_i)$ by prefix sums. This keeps all terms nonnegative. The complete algorithm uses $O(n\log n)$ work and linear storage. A single row has zero variance.

### Preserving weather episodes and comparisons between sites

For $B$ blocks of $S$ slots supply $BS$ rows in block-major order. Use the same slot order and time zone on every day. The API cannot infer missing dates, repeated clock times or sensor gaps. Construct a complete common panel explicitly. For a site comparison, pass an aligned reference panel as the fifth argument. Both sites then receive the same permutation of dates, scoring **data minus reference**. Subtracting two independently randomized counts loses their spatial covariance.

For the whole-block model, let $q_{ij}$ be the score for receiving block $i$ and donor block $j$. Form a polynomial for each subset $U$ of used donors starting with $P_\emptyset=1$. For every unused $j$, add $z^{q_{|U|,j}}P_U$ to $P_{U\cup\{j\}}$, indexing blocks from zero. The full polynomial counts the $B!$ assignments by score. A signed offset handles paired differences. The independent-clock model computes these laws separately at each slot and multiplies the normalized polynomials. Both models give each receiver the same marginal donor probabilities and hence have the same mean. They need not agree on the variance, support or tail mass.

- Inspect `first`, `last()` and `counts` (whole blocks) or `probability` (independent slots). Index zero corresponds to `first`. Interior holes are retained. `at_least(k)` includes ties.
- The subset table uses $O(2^B BS)$ coefficients. The implementation allows 1–13 blocks and caps the full table at $2^{24}$ integer coefficients. The independent-clock convolution also caps panel size at 8,192 rows. Oversized workspaces raise `std::length_error`. The convolution uses `long double` and extremely small probabilities may underflow.
- Permutation mass describes a constructed distribution conditional on observed margins. Formal randomization inference additionally needs exchangeability under the proposed transformations. Weather fronts, seasonality and temporal trends can invalidate that assumption even for whole days. Neither an exceedance count nor its rearrangement distribution estimates a return period.

## Context and checks

- The [ASHRAE chapter](https://handbook.ashrae.org/Handbooks/F17/SI/f17_ch01/f17_ch01_si.aspx) and [Meyer and Thevenard's PsychroLib](https://doi.org/10.21105/joss.01137) provide external reference points. [Offline tests](tests/check_humid_heat.cpp) include chart example 1, a [PsychroLib SI regression value](https://github.com/psychrometrics/psychrolib/blob/master/tests/test_psychrolib_si.py), enthalpy closure, finite differences, uncertainty corners, exhaustive tiny matchings and a large hypergeometric case.
- Recent work on [separating dry and humid heat](https://doi.org/10.1029/2024EF005770) motivates checking whether moisture coincides with the hottest hours. A [2026 urban–rural station analysis](https://doi.org/10.1029/2026GL123910) examines differences through the diurnal cycle. Our clock and day experiments isolate the effect of preserving different parts of that dependence.
- Changes in [soil moisture](https://doi.org/10.1029/2024GL112467) and [rainfall timing](https://doi.org/10.1038/s41467-025-58694-6) can affect both temperature and humidity. Estimating these mechanisms requires land and weather data beyond a paired thermometer record. The [Ghent replay](ghent.md) illustrates the narrower claims available from two sites.
