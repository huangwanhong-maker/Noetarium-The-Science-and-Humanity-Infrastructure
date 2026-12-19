# How many Pacific temperature crossings survive annual sampling?

The January 2000 to December 2025 monthly record contains **six** complete crossings from a Niño 3.4 anomaly at or below −0.80 °C to one at or above +0.80 °C. Annual observations, retaining the two endpoints and averaging over the twelve sampling phases, show only **2.67**. A seasonal model conditioned on those sparse observations estimates 4.82. These are threshold crossings in a regional series. They do not establish a tipping point or classify official ENSO events.

## Evidence and split

The [NOAA Physical Sciences Laboratory monthly file](https://psl.noaa.gov/data/correlation/nina34.anom.data) used here identifies ERSST V6, 5°N–5°S and 170°W–120°W, relative to 1981–2010. [The replay](examples/pacific.py) checks the January 1948 through December 2025 values as signed little-endian 16-bit hundredths of a degree. Later additions are ignored. A historical revision will require the earlier cached series to reproduce these figures. This retrospective analysis uses a common revised product, including the climatology.

Fit on 1948–1999 only. Separate cold and warm extremes as above. Split the interior at −0.40, 0 and +0.40 °C, with ties going to the higher interior bin. Add 0.05 to each pooled transition cell, then normalize rows. The seasonal fit adds eight observations distributed as the pooled row to each calendar month's row before normalizing. The January prior adds 0.5 per state. Neither fit uses test transitions.

| Sampling interval in months | Observed | Pooled reconstruction | Seasonal reconstruction |
|---:|---:|---:|---:|
| 1 | 6.00 | 6.00 | 6.00 |
| 3 | 5.00 | 5.53 | 5.49 |
| 6 | 4.17 | 5.25 | 5.21 |
| 12 | 2.67 | 4.80 | 4.82 |

Each entry averages counts or posterior expected counts across starting phases. Condition on the measured bins and leave the other months hidden. The independent calculation multiplies the probability of completing a crossing by a complex variable. It evaluates this generating function at 160 roots of unity and inverts a Fourier transform to recover all 157 possible count probabilities for each of 44 model and schedule combinations.

A separate forecast experiment starts at the 216 intermediate test months with six months of follow-up. Predict which extreme comes first or whether neither is reached. The mean sum of squared probability errors across the three outcomes falls from 0.55294 to 0.53089 with seasonal transitions. The reference uses products of absorbing matrices. These overlapping windows share data. The scores describe this split and provide no independent replication or estimate of model uncertainty.

## Reproduction

```sh
cmake -S foundations/klimax -B build/klimax -DCMAKE_BUILD_TYPE=Release
cmake --build build/klimax --target check_klimax_passages check_klimax_excursions check_klimax_conditioned example_klimax_pacific
ctest --test-dir build/klimax -R 'passages|excursions|conditioned' --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 foundations/klimax/passages/examples/pacific.py \
  build/klimax/example_klimax_pacific build/klimax/cache --fetch
```

The first three commands run offline. The last uses NumPy and calls curl only with `--fetch` when the cache file `monthly` is absent.
