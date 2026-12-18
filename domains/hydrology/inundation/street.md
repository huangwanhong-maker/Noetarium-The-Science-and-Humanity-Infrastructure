# A street under three measured rainfalls

Can a gridded [inundation model](README.md) reproduce where measured rainfall goes on a street? The CITEEC facility in A Coruña has an elevated sidewalk, a sloping roadway, two gully pots, a lateral channel and underground pipes. We used the measured rain and point elevations and left the observed discharges and depths out of the simulation. This is a test of a specified model, without parameter fitting.

## Measurements and attribution

Use [WASHTREET, Zenodo record 3935914](https://zenodo.org/records/3935914) by Juan Naves, Jose Anta, Joaquín Suárez and Jerónimo Puertas, distributed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). See the [experimental paper](https://www.nature.com/articles/s41597-020-0384-z) and [their street-scale modelling study](https://doi.org/10.1016/j.jhydrol.2019.05.003). The derived comparisons here interpolate observations, sample a grid and average over time. All raw files stay in a local cache.

**Data version matters.** In [record 3256325](https://zenodo.org/records/3256325), the two processed gully columns in HY05 average 0.378 and 0.114 L/s from 180 to 280 s. In record 3935914 they average 0.140 and 0.341 L/s. The later series have the ordering seen in [the hydraulic test description, Figure 4](https://zenodo.org/records/3935914/files/4_Hydraulic_tests_description.pdf#page=5). The [adapter](examples/street.py) uses the later archive and its columns as released. It checks SHA-256 for all three files. Do not mix the older hydraulic ZIP with the later RAR file.

Each trial includes 300 s of simulated rain and 300 s of recession. The six trials used two configurations.

| Nominal mm/h | Gully and surface gauges | Connected pipe outlet |
|---:|---|---|
| 30 | HY01 | HY02 |
| 50 | HY03 | HY04 |
| 80 | HY05 | HY06 |

For odd-numbered tests, measurement diverted each gully away from the pipe system. The connected outlet is measured in a different run. Never add it to those gully measurements. The published measurements include instrument calibration and smoothing. Small negative readings are retained in the comparison.

## Assumptions

- Follow [the plan in Figure 2](https://zenodo.org/records/3935914/files/1_Physical_model_description.pdf#page=2). Use the nominal $5.7\times5.8$ m surface rectangle, with $x$ from −1.2 to 4.5 m and $y$ from 0 to 5.8 m. This excludes the outflow channel and uses the drawn dimensions inside the larger installation. The upper row of the grid faces the outflow channel at high $y$.
- Interpolate the 210 point elevations on separate triangulations for sidewalk and road. This preserves the kerb step. Surveyed points with $x<-0.02$ m belong to the sidewalk, allowing for the small offsets of points along the foot of the kerb. Interpolate each map of 144 rainfall measurements linearly and use nearest values beyond the convex hull. No normalization to the nominal intensities is applied.
- Use an initially dry, impermeable street, uniform Manning $n=0.016$ s/m$^{1/3}$ and a dry exterior along the high-$y$ edge. All other exterior faces reflect. The maximum step is 0.25 s, reduced by the local wave speeds. A uniform dissolved tag checks transport. It does not model experimental sediment.
- In the [C++ case](examples/street.cpp), place a 0.30 m square at $x=0.02$ m to 0.32 m with lower edge $y=1.4$ or $5.0$ m. Divide the effective aperture $0.6\times0.09$ m² and weir factor $1.7\times1.2$ m$^{3/2}$/s among the associated cell centres. Both stores drain freely through ideal outlets. These rating parameters are modelling assumptions. They were not inferred from this facility.
- Compare integrated five-second inlet volumes with mean observed flow during the same half-open intervals. Compare the S7–S12 street depths with their cells at interval ends, assigning points on vertical cell boundaries to the east. The model's total surface export is an upstream proxy for the connected pipe outlet. It lacks pipe travel time, calibration deposits, pipe storage and independent timing adjustments.

## Results

Steady-window means over 180–280 s are in L/s. Each cell gives **observed / 10 cm grid / 5 cm grid**.

| Nominal rain | Gully 1 | Gully 2 | Connected outlet and surface export |
|---:|---:|---:|---:|
| 30 mm/h | 0.047 / 0.045 / 0.053 | 0.144 / 0.105 / 0.119 | 0.168 / 0.250 / 0.250 |
| 50 mm/h | 0.087 / 0.071 / 0.085 | 0.244 / 0.177 / 0.197 | 0.359 / 0.408 / 0.408 |
| 80 mm/h | 0.140 / 0.110 / 0.130 | 0.341 / 0.252 / 0.275 | 0.528 / 0.586 / 0.586 |

The full 600 s comparison includes 120 intervals and six surface depths per trial. Entries below are **10 cm / 5 cm** mean absolute errors.

| Rain | Gully 1 (L/s) | Gully 2 (L/s) | Outlet proxy (L/s) | Pooled depth (mm) |
|---:|---:|---:|---:|---:|
| 30 | 0.009 / 0.011 | 0.033 / 0.030 | 0.093 / 0.092 | 0.986 / 0.937 |
| 50 | 0.014 / 0.012 | 0.046 / 0.040 | 0.121 / 0.120 | 1.369 / 1.280 |
| 80 | 0.022 / 0.016 | 0.060 / 0.052 | 0.143 / 0.141 | 1.414 / 1.317 |

Grid refinement reduces the pooled depth error in all three cases. It increases the first gully's error at 30 mm/h. Both grids understate second-gully capture and overstate steady total discharge. At 80 mm/h, halving both inlet parameters lowers 10 cm grid capture from 0.110 to 0.096 L/s at the first gully and from 0.252 to 0.211 L/s at the second. More water exits through the lateral edge. This is a sensitivity experiment, with no observed partial blockage.

The 10 cm grid receives 74.95, 122.45 and 175.82 L across the three storms. Independent integration checks imposed rain and every five-second volume balance. The remaining simulated pond is about 0.2 L per storm. Numerical closure does not validate the physical partition. Investigate shallow-flow friction, grating ratings, local elevation data, pipe response and uncertainty in observations before extrapolating outside the experiment.

## Reproduction

From the repository root, use Python 3.11 or later, NumPy, SciPy, `curl` and `bsdtar` with RAR5 support. The adapter reads selected files through stdout. The `--fetch` flag downloads about 9 MB and `--save` writes five-second results to the same ignored cache. Either flag is optional after the first download.

```sh
b=build/hydrology
cache=build/hydrology/street
cmake -S domains/hydrology -B "$b" -DCMAKE_BUILD_TYPE=Release
cmake --build "$b" --target example_hydrology_street
casefile=domains/hydrology/inundation/examples/street.py
binary="$b/inundation/example_hydrology_street"
python "$casefile" "$cache" "$binary" --fetch --save
python "$casefile" "$cache" "$binary" --spacing .05 --save
python "$casefile" "$cache" "$binary" --rain 80 --opening .5
```

A saved row contains interval end time, rain volume, remaining surface plus store volume, lateral and two inlet exports, six model depths, step count, two observed inlet flows, connected outlet flow and six measured depths. Model volumes are in m³ and depths in m. Observed flows use L/s and observed depths mm.
