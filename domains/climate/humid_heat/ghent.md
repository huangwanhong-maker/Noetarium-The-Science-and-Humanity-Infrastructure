# One week, two stations and 5,040 ways to pair days

On the Sterre campus in Ghent, the mean daytime black-globe temperature at an open paved site exceeded that under a nearby tree canopy by **8.94 °C** during a June 2023 heat wave. The air-temperature difference was **1.06 °C**. For calculated thermodynamic wet bulb it was only **0.43 °C**. The instruments themselves had differed by **0.25 °C** in that last quantity during an earlier comparison nearby. The smaller contrasts need particular care.

This is an independent reanalysis of [*Microscale heat stress observations in Ghent*](https://doi.org/10.5281/zenodo.13785282), Ian Hellebosch, Sara Top, Sacha Takacs, Koen De Ridder and Steven Caluwaerts, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). We select a common daytime window, derive thermodynamic states, compare instruments, decompose site differences and reassign moisture traces. The data remain in the local cache.

## Replay from the repository root

Use CMake 3.20+, a C++20 compiler, Python 3 with NumPy and SciPy, and `curl`. The regular checks run offline. The last command requests six CSV files on first use, about 330 kB. The [reader](examples/check_ghent.py) checks their SHA-256 digests even on a warm cache. A changed file stops the analysis.

```sh
work=build/earth-next/extra-heat
cmake -S domains/climate -B "$work/guide" -DCLIMATE_CHECKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/guide" --target check_climate_humid_heat example_climate_ghent --parallel 2
ctest --test-dir "$work/guide" -R '^check_climate_humid_heat$' --output-on-failure
python3 domains/climate/humid_heat/examples/check_ghent.py \
  --binary "$work/guide/example_climate_ghent" --cache "$work/data"
```

The [executable](examples/ghent.cpp) accepts the normalized data on standard input. The Python driver checks the time grid, sends both campaigns, reads each estimate and asserts agreement with a separate calculation.

## Choosing comparable observations

[Hellebosch et al. (2025), table 2 and figure 6](https://doi.org/10.1175/JAMC-D-24-0243.1) document the sensors and station locations. [The follow-up modelling study](https://doi.org/10.1371/journal.pclm.0000973) places the two sites in their wider urban setting. We use only Campbell 1, Campbell 2 and campus VLINDER station pressure. The two Campbell stations were near one another during the intercomparison, then at the canopy and open sites respectively.

| Window in 2023 | Days | Matched daytime pairs | Purpose |
|---|---:|---:|---|
| 27 May–1 June | 6 | 216 | Check instrument differences in similar surroundings |
| 9–15 June | 7 | 252 | Compare microenvironments during one episode |

Each CSV contains 96 quarter-hour labels per local day. VLINDER pressure has gaps in the June file, including early on 9 June and late on 13 June. Select labels **10:00 through 18:45** UTC+02 on every day, giving 36 complete slots per site and day. The reader rejects unexpected timestamps or missing primary measurements. No interpolation or borrowing pressure from another day enters the panel. The window omits nights and mornings. Coverage determined this choice, so it is unsuitable for estimating a calendar-day exceedance rate.

Take the passively shielded air temperature `Tap` in °C and percent `RH` as a paired reading. Use the same campus surface pressure `P` in Pa at both locations. The pressure series is an approximation to both sites' local pressures. Solve the [adiabatic saturation balance](README.md#energy-balance-and-branch-limits) on each quarter-hour mean state. A nonlinear function of an average can differ from the average of instantaneous solutions.

`Tg` is the observed temperature of a 0.15 m black globe. It integrates radiation and convection with a finite response time. Do not treat it as a direct measurement of air or radiant temperature. The paper also estimates a natural wet bulb using wind and radiation information. The present calculation targets a different quantity, thermodynamic wet bulb. The files' device-derived indices supply no independent ground truth for this calculation.

## What varies between sites?

Values are simultaneous Campbell 2 minus Campbell 1 means. All temperature differences are in kelvin.

| Quantity | Nearby instruments | Open minus canopy |
|---|---:|---:|
| Globe | −0.126 | +8.935 |
| Passive-shield air | +0.172 | +1.064 |
| RH, percentage points | +0.802 | −1.777 |
| Vapour pressure, Pa | +31.12 | +11.55 |
| Thermodynamic wet bulb | +0.253 | +0.426 |

**Humidity coordinate matters.** In 204 of 252 daytime pairs the open site had lower RH but higher vapour pressure. A warmer parcel can hold more vapour at saturation. Averaging the two orders of replacing temperature and humidity gives a temperature contribution of +0.777 K and an RH contribution of −0.351 K. Doing the same calculation in vapour-pressure coordinates gives +0.366 K for temperature and +0.060 K for moisture. Both sums describe the same +0.426 K difference.

**Instrument sensitivity.** Estimate a constant wet-bulb difference from the first three intercomparison days (+0.254 K). The final three days have a mean residual of −0.003 K after subtracting this offset. Applying it to the June open-site series would reduce the count at 18 °C from 92 to 68. This is a stress test. Shading, ventilation and the weather changed when the instruments moved. Transfer of the offset is unverified, so retain the unadjusted series for the primary analysis.

**Alternative temperature channel.** The actively ventilated `Taa` series has two gaps at the open site in the selected window. Restrict this comparison to its 250 complete pairs. The wet-bulb gap is 0.426 K for the original observations. Substitution of `Taa` yields 0.314 K if the original inferred vapour pressure is conserved, or 0.181 K if the original RH is conserved. These assumptions describe different sensor models.

## When do warmth and moisture coincide?

The following inclusive thresholds span the local readings. They have no safety or regulatory interpretation. Counts are numbers of qualifying 15-minute mean states among 252.

| Criterion in °C | Canopy | Open |
|---|---:|---:|
| Wet ≥ 17 | 112 | 140 |
| Wet ≥ 18 | 44 | 92 |
| Wet ≥ 18.5 | 34 | 46 |
| Wet ≥ 19 | 32 | 33 |
| Wet ≥ 19.5 | 5 | 32 |
| Wet ≥ 18 and dry ≥ 29 | 26 | 71 |

For an uncertainty sensitivity calculation use the magnitudes reported in [table 2 of the station paper](https://biblio.ugent.be/publication/01KA8MREGQG5PMD3JT4209Z1S7) as symmetric box half widths of 0.4 K, 4 percentage points RH and 100 Pa. At 18 °C, 30 canopy observations qualify throughout their boxes and 115 could qualify. At the open site the range is 33–147. For the combined threshold these ranges are 20–76 and 29–108. Manufacturer accuracy figures do not define calibrated simultaneous error bounds. These are sensitivity envelopes, with no reduction for averaging and no probability model for sensor drift.

### A count that changes its apparent rarity

At the open site the daily 18 °C wet-bulb counts were **23, 33, 36, 0, 0, 0, 0**. Keep the measured dry-bulb and total pressure records fixed. Assign each observed vapour pressure to a new row, without replacement. The following three experiments keep precisely the same moisture values.

| Permitted matching | Attainable count limits | Mean | SD | Mass at or above 92 |
|---|---:|---:|---:|---:|
| Any quarter-hour | 12–145 | 77.23 | 3.87 | Not computed |
| Same clock time, new permutation each slot | 35–114 | 76.43 | 3.83 | 0.00003124 |
| Same clock time, shared permutation for all 36 slots | 37–110 | 76.43 | 17.49 | 0.25675 |

The last two experiments give the same mean because any day's moisture is equally likely at a given clock time. In the final row a humid morning and afternoon move together. A high count becomes much less unusual. The 5,040 whole-day assignments retain the within-day dependence but exchange days freely, breaking the sequence of weather systems. These are conditional sensitivity calculations. Neither row supplies a calibrated significance test for this episode.

Moving both sites' vapour pressures with the same day permutation preserves the spatial pairing of the moisture fields. The observed open-minus-canopy difference is 48 slots. The permuted contrast has mean 27.57 and SD 14.73, with limits 2–65. Reassigning **RH** traces instead changes the mean difference to 31.86. The two experiments preserve different variables.

## Independent verification

The [C++ checks](tests/check_humid_heat.cpp) run without the record. In the optional replay the Python code uses the following independent routes.

- Solve the liquid-water enthalpy balance by vectorized secants with SciPy, checking closure and all 936 station records. Check both paths of each decomposition and the two shield substitutions.
- Solve every potential donor–receiver combination explicitly. Obtain minimum and maximum hit counts with [SciPy linear sum assignment](https://docs.scipy.org/doc/scipy/reference/generated/scipy.optimize.linear_sum_assignment.html), then compute the variance from the full doubly centred matrix. The library uses sorted thresholds and prefix sums.
- Enumerate all $7!$ permutations directly, including synchronous site contrasts. Compare every integer bin with the subset recurrence. Multiply integer polynomials for the independent clock distributions before normalization. Check 24 site-specific matching scenarios and 36 distributions per time model.

These checks verify the implementation conditional on the input data and shared thermodynamic relations. Two stations over one episode cannot isolate a causal canopy effect, establish climatological thresholds or represent an entire city.
