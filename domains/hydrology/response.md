# How much of an outlet discrepancy is timing?

A measurement at a downstream gauge may peak after the upstream release. Translate the record, route it through storage or estimate a distribution of travel times. All three approaches here conserve the supplied volume, including water still in transit when observations stop.

The C++20 target `hydrology::response` uses [finite-interval routing](include/hydrology/response.hpp) and [constrained identification](include/hydrology/response_fit.hpp). Time can be in seconds, hours or another consistent unit.

## Starting with a pulse

```cpp
#include <hydrology/response_fit.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace hydrology::response;
  Experiment a{{2.}, {{0,2,.3}, {2,3,.6}}};
  Experiment b{{0.,4.}, {{1,2,.4}, {3,5,1.4}}};
  Identification fit(std::array{a,b}, 4);
  auto k = fit.estimate().kernel;
  auto q = route(k, Vector{10., 20.}, 3);
  for (double v : q.received) std::cout << v << ' ';
  std::cout << "with " << q.after_window << " arriving later\n";
  auto perturb = fit.response(Vector{1.,0.,0.,0.});
  std::cout << "same active bins between " << perturb.lower << " and "
            << perturb.upper << '\n';
  return std::abs(q.after_window - 18.) < 1e-10 ? 0 : 1;
}
```

The first experiment averages the first two bins and observes the third individually. In the second, supply begins one bin later. The joint solution $(0.1,0.2,0.3,0.4)$ delivers 1, 4 and 7 of the 30 supplied units in the first three intervals.

### Forward calculations

For supply $x_i$ in interval $i$, a weight $k_j$ arrives $j$ intervals later. The causal convolution is $q_t=\sum_{j=0}^{t} k_j x_{t-j}$ over the specified lags. Use interval volumes, or interval-mean discharges on a uniform grid. For discharge, multiply all sums by the time step to obtain volumes.

| Function | Use |
|---|---|
| `delay(count,step,lag)` | Pure translation. Fractional lags split a uniform input pulse between adjacent bins. |
| `cascade(count,step,shape,scale,lag)` | Delay followed by a gamma travel-time distribution. Integer shape gives that many identical linear reservoirs with the stated residence time. |
| `route(k,x,window)` | Report received amounts for the requested number of bins and the remaining known and unresolved amounts. Omitting the window gives all convolution bins. |
| `pullback(k,x,score)` | Apply the transpose of the convolution derivative to a vector of scores on the reported arrivals. For a redistribution from bin $i$ to $j$, subtract the two weight derivatives. |

The [USACE hydrologic engineering manual](https://www.publications.usace.army.mil/portals/76/publications/engineermanuals/em_1110-2-1417.pdf#page=66) describes storage cascades and unit hydrographs. Time averaging matters for a short reach. For shape $a$, scale $b$ and step $d$, let $P$ be the regularized lower incomplete gamma function and $A(t)=tP(a,t/b)-abP(a+1,t/b)$ for $t>0$, zero otherwise. The cumulative fraction delivered by time $t$ after the pure lag is $[A(t)-A(t-d)]/d$. Difference successive cumulative fractions to get the discrete response. A complementary expression with the upper incomplete gamma preserves small late fractions. This integrates **uniform supply over the first interval**, including outflow during that interval.

The ledger distinguishes known arrivals after the requested window from the unknown distribution of `Kernel::tail`. Even a long window cannot place an unspecified tail in time. Check that the sum of `received` plus `after_window` plus `unresolved` equals total supply. Use more bins when the unresolved fraction matters.

## Estimating a response from observations

Pass separate `Experiment` records for independent events. Each starts with zero prior supply. A `Measurement{first,end,value,weight}` records the arithmetic mean discharge or mean amount per bin over `[first,end)`, with a positive precision weight. Missing readings are omitted. Readings after the end of the supply record can capture recession. The input must be nonnegative. Negative observed values are allowed to accommodate sensor noise. Account separately for base flow or stored water present at the start.

Each row of $X$ averages a shifted supply over one measurement window. For smoothing strength $\rho$ and first difference matrix $D$, solve

$$
\min_{k\ge 0,\,\mathbf{1}^T k=1}
\tfrac12\left(\|W^{1/2}(Xk-y)\|^2+\rho\|Dk\|^2\right).
$$

`Identification` uses a feasible active set. Eliminate the unit-sum constraint within the current support and solve the resulting column contrasts by pivoted QR. Move to the first blocking zero if needed. Otherwise admit the bin with the most negative reduced cost. For gradient $g$ the returned `gap` is $g^Tk-\min_j g_j$ up to rounding, an upper bound on objective suboptimality in exact arithmetic. `weighted_error` and `penalty` report the two squared terms before halving. The iteration budget prevents returning an unchecked solution.

- Inspect `rank` relative to the number of bins minus one. It measures the contrasts supported by observations **before smoothing**. An unresolved unrestricted contrast triggers an error without smoothing. Adding a penalty can select a unique answer while the data remain ambiguous.
- `response(direction)` perturbs unweighted observation values in event and reading order. On the same active set the fitted weights depend affinely on this perturbation. A QR solve gives the derivative. Intersect the ranges where every free weight and every excluded bin's reduced cost remain nonnegative. The returned interval ends at the first boundary in each direction, within numerical tolerance. A zero margin can end the interval at the current estimate. These bounds describe local sensitivity, without statistical coverage.
- A finite set of fitted weights forces all supply to arrive within that lag range. Vary the support and smoothness before treating individual bins as meaningful. [Dooge and Nash's contributions to hydrology](https://www.tandfonline.com/doi/full/10.1080/02626667.2025.2536013) give context for ill-conditioned inversion. [Differentiable river routing](https://agupubs.onlinelibrary.wiley.com/doi/full/10.1029/2025JH000760) connects gradients with larger process models. This solver assumes a fixed linear response shared across storms and a known input series.

## Street experiment

The [laboratory replay](inundation/street.md) estimates water leaving a street. Compare this with the connected pipe outlet from [WASHTREET](https://zenodo.org/records/3935914). Use five-second means, calibrate on the 50 mm/h trial alone and apply the same response to the 30 and 80 mm/h trials. We inspected the raw discrepancies in all three trials before selecting this comparison. The two additional storms provide a transfer check. A prospective evaluation would require new records.

The [case program](examples/response.cpp) compares direct export, integer delays of 0–235 s, cascades of one to four reservoirs with individual times of 5–150 s in five-second increments, and 48 free weights. The grid searches use training squared error. The empirical penalty is 5% of the training input's sum of squares, so measuring both series in different common units rescales the penalty consistently.

For the 10 cm street grid, the selected delay is 90 s and the selected cascade has three 30 s reservoirs. The free response has mean lag 89.76 s and 35 positive weights. A common offset on all training readings can vary from about −0.03831 to +0.00283 L/s before the support changes. This is a narrow range in the positive direction.

| Mean absolute error in L/s | Direct | Delay | Cascade | Free response |
|---|---:|---:|---:|---:|
| 30 mm/h | 0.09265 | 0.04442 | 0.04225 | 0.04224 |
| 50 mm/h, fit | 0.12109 | 0.05133 | 0.04746 | 0.04721 |
| 80 mm/h | 0.14262 | 0.06444 | 0.06232 | 0.06340 |

Timing accounts for part of the discrepancy. The cascade performs slightly better than the flexible model at 80 mm/h. The 5 cm grid gives the same delay and cascade selection, with a free mean lag of 88.82 s. At 10 cm, simulated total export exceeds measured outlet volume over the ten minutes by 25.63, 28.54 and 28.06 L. Each fitted empirical response delays less than 0.36 L beyond that window. Neither the response nor this comparison identifies the source of the remaining difference. Unknown starting storage, hydraulic pathways, rain and instrument processing can all affect it.

The [delivery audit](delivery.md) relaxes the fixed response and asks how large a gauge tolerance is necessary even when each parcel may have a different delay.

### Reproduce

Use the [street commands](inundation/street.md#reproduction) with `--save`. Run these commands from the repository root with Python, NumPy and SciPy.

```sh
b=build/hydrology
cmake -S domains/hydrology -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --parallel 2 --target check_hydrology_response \
  check_hydrology_response_fit example_hydrology_response
ctest --test-dir "$b" -R '^check_hydrology_response' --output-on-failure
python domains/hydrology/examples/response.py "$b/street" "$b/example_hydrology_response"
python domains/hydrology/examples/response.py "$b/street" "$b/example_hydrology_response" --spacing .05
```

The [Python comparison](examples/response.py) uses Gaussian quadrature, explicit convolution matrices, SLSQP and a bordered solve on the support selected by SLSQP. It checks both parameter grids, every prediction, the volume ledger and offset perturbations. The largest fitted weight difference was below $7\times10^{-15}$ on both street grids. Offline tests cover [routing, tails and adjoints](tests/check_response.cpp) and [inverse problems](tests/check_response_fit.cpp), including 100 small fits compared with every nonempty support and fresh solutions at both sensitivity endpoints.
