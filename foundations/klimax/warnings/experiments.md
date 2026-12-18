# A change in the model and a warning in time

The [warning calculations](README.md) separate a statistical test from the policy that issues an alert. The following two studies test both ideas. Each rate and time window belongs to this illustration.

## Reproduction

From the repository root with its submodules, run the offline checks and synthetic example. The last command optionally downloads about 200 MB to the indicated ignored directory and verifies each SHA-256. It needs curl, Python 3, NumPy and SciPy. Omit `--fetch` to require existing data.

```sh
out="$PWD/build/earth-next/sentinel"
mkdir -p "$out/tmp" "$out/cache"
export TMPDIR="$out/tmp" PYTHONPYCACHEPREFIX="$out/cache" XDG_CACHE_HOME="$out/cache"
export OPENBLAS_NUM_THREADS=1
cmake -S foundations/klimax -B "$out/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$out/build" -j2 --target check_klimax_warnings check_klimax_evidence \
  check_klimax_episodes example_klimax_response example_klimax_pressure
ctest --test-dir "$out/build" --output-on-failure -R '^check_klimax_(warnings|evidence|episodes)$'
"$out/build/example_klimax_response"
python foundations/klimax/warnings/examples/pressure.py \
  "$out/build/example_klimax_pressure" "$out" --fetch
```

## Which mechanism changed?

[The simulation](examples/response.cpp) uses $X_t=\phi_t X_{t-1}+\sigma_t F_t$ from zero, with $F_t=q_t F_{t-1}+\sqrt{1-q_t^2}Z_t$ and independent standard normal $Z_t$. Each of 600 runs has 240 responses. Use the same standard normal draws across scenarios. The null uses $\phi=0.2$, $\sigma=1$, $q=0$. Except for the constant high-persistence scenario, changes start at response 121.

Test whether the conditional mean has one constant coefficient in $[-0.5,0.5]$, no intercept, and one constant innovation standard deviation of at least 0.25. Use level 0.05 with predictors centered at 0.8, coefficient precision 1, gamma shape 2 and rate 1, retentions 1, 0.98 and 0.90, and share 0.01. In the same runs, test the wider null allowing **any** constant coefficient. Report counts of runs that ever cross the threshold and the median first crossing among band rejections.

| Scenario | Reject band | Reject wider null | Empty slope intersection | Median first band crossing |
|---|---:|---:|---:|---:|
| Unchanged | 0 | 0 | 0 | — |
| Constant $\phi=0.92$ throughout | 600 | 0 | 1 | 25 |
| Step to $\phi=0.92$ | 597 | 580 | 585 | 146 |
| Linear ramp to $\phi=0.97$ over 120 steps | 314 | 298 | 305 | 229 |
| Noise SD triples | 600 | 600 | 600 | 130 |
| Forcing becomes correlated, $q=0.90$ | 600 | 600 | 600 | 149 |

The last two scenarios keep $\phi=0.2$. The coefficient band alone is a poor discriminator of slowing. Rejecting the wider null flags a failure of the assumed constant Gaussian regression. In contrast, a persistent process can remain compatible with a single coefficient outside the band. Even then, a confidence sequence can exclude the true coefficient on some runs. The simulation checks behavior at these inputs. The conditional likelihood argument gives the error guarantee under its assumptions.

## Rijke tube measurements

[Pavithran and Sujith](https://pubmed.ncbi.nlm.nih.gov/33754769/) studied rate dependence of early warning signals. Use the [thermoacoustic archive distributed with Bury and colleagues' study](https://github.com/ThomasMBury/deep-early-warnings-pnas/tree/d56b5df879efbd557dad38aca1281cd00dc404c9/test_empirical/thermoacoustic/data/thermo_experiments). This is a separate retrospective analysis with a new event definition and scoring rules.

* The [constant-voltage log](https://github.com/ThomasMBury/deep-early-warnings-pnas/blob/d56b5df879efbd557dad38aca1281cd00dc404c9/test_empirical/thermoacoustic/data/thermo_experiments/quasi_static_experiments/log_quasi.txt) identifies runs 1–10 as lacking a transition to sustained oscillation. Use all ten. Each lasts three seconds. Exclude 11–19, where oscillation is already established.
* The [ramp log](https://github.com/ThomasMBury/deep-early-warnings-pnas/blob/d56b5df879efbd557dad38aca1281cd00dc404c9/test_empirical/thermoacoustic/data/thermo_experiments/Rate%20dependent%20transitions/pressure%20data/log.txt) describes more trials than there are archived pressure files. Use all 13 available ramp traces, IDs 1 and 6–17. They span 5–120 seconds including post-ramp measurements.
* [The driver](examples/pressure.py) checks timestamps against 10 kHz and converts voltage to pressure in Pa using $1000/0.2175$. Each 500-sample block gives its population standard deviation $S_i$. An alert from this statistic becomes available at the **end** of the block. Date onset at the **start** of the first of two consecutive blocks with $S_i>100$ Pa. This date uses later observations for event adjudication. Stop scoring issues at that date. No pressure in either threshold-crossing block can earn warning credit.

### Two policies

[The replay](examples/pressure.cpp) processes complete streams in order and applies the event mask afterward.

1. **Relative level.** Divide $S_i$ by the average of the first five blocks and take the natural logarithm. After warm-up require two consecutive scores above the largest post-warm-up maximum among the fixed-voltage controls. For each control, exclude that entire control from calibration. The cutoff for ramps is about 0.18161. Reset at half the cutoff.
2. **Regression change.** Starting with the second block, model $\log S_i$ using an intercept and $\log S_{i-1}$. Allow every constant slope. Use a standard deviation floor of 0.01, level 0.05 and three predictors centered at zero with both precisions 0.04, gamma shape 2 and rate 0.005, retentions 1, 0.95 and 0.80 and share 0.01. Trigger when log evidence exceeds $\log 20$ and reset at zero.

Both rules skip ten blocks after an issue and require a reset before another. They produced no issues on the ten short controls. The different fixed voltages, much longer ramp observations and shared calibration prevent treating this as a certified false-positive rate on the ramps. The constant Gaussian null is also a strong idealization of the driven log amplitudes.

### Does the warning arrive in time?

For 13 ramp events, match at most one issue to each event. Score three inclusive lead windows using the **same** issue stream. Follow-up ends at the event. A late alert whose prediction horizon extends beyond onset has incomplete follow-up for new events.

| Lead window (s) | Policy | Issued | Timely | False | Redundant | Censored |
|---|---|---:|---:|---:|---:|---:|
| 0.10–2 | Relative level | 79 | 1 | 78 | 0 | 0 |
| 0.10–2 | Regression change | 12 | 4 | 8 | 0 | 0 |
| 0.50–2 | Relative level | 79 | 1 | 78 | 0 | 0 |
| 0.50–2 | Regression change | 12 | 1 | 8 | 0 | 3 |
| 0.10–10 | Relative level | 79 | 8 | 68 | 3 | 0 |
| 0.10–10 | Regression change | 12 | 6 | 6 | 0 | 0 |

On ramp 6 the change test first alerts at 35.9 s, with onset at 87.8 s. The alert is too early for any of these windows. On ramps 13–15 it alerts 0.35 s before onset. Increasing the required lead to 0.50 s loses all three hits. Shorter records can lack a full ten seconds of opportunity. All events remain in the denominator. No event here establishes a true bifurcation date or a safe operating threshold.

### Independent checks

Python refits the null using SVD least squares at every prefix, computes the competing predictive densities by weighted normal equations and checks trigger times using exceedance runs. It verifies the cutoff, all 8,697 predictive steps, running maxima, lead times and event classifications. The maximum absolute log-evidence difference from the C++ square-root update was about $2.1\times10^{-8}$ in the reference run. All 23 traces are reused for illustration. Interpreting the rules as a prospective comparison requires independent experiments and prespecified endpoints, thresholds and lead windows.
