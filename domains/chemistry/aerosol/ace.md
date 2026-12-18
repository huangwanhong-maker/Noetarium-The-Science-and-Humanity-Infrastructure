# Antarctic expedition CCN comparison

Can a single hygroscopicity fitted to earlier observations transfer to later parts of a Southern Ocean voyage? Use contemporaneous particle size distributions to estimate how many particles activate at the measured supersaturation. The prediction concerns the number in an instrument at prescribed conditions. A future date's size spectrum and instrument temperature are still required.

## Observations and processing

The input data come from the Antarctic Circumnavigation Expedition study of aerosols and climate (ACE-SPACE), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). This exercise converts units, pairs measurements, screens spectra and derives aggregate errors. The data authors welcome contact about scientific use.

- [Schmale et al. (2019), sub-micron particle size distributions, version 1.0](https://zenodo.org/records/2636700). Use the 100-bin scanning mobility particle sizer (SMPS) file and diameter boundaries. Its five-minute timestamps denote the **end** of each interval. Midpoints span approximately 11–400 nm. The separate instrument with a smaller size range is excluded.
- [Tatzelt et al. (2020), cloud condensation nucleus measurements, version 1.1](https://zenodo.org/records/4415495). Use only the five number-concentration files. Their five-minute timestamps denote the **start** of each interval. The archived critical diameters and κ values were derived using CCN counts, so including those products as predictors would leak the response.

1. Match each CCN interval end to the nearest five-minute SMPS grid point, resolving ties toward the earlier end. The maximum time offset is 150 seconds. Drop pairs missing that scan or spanning the split. No interpolation through gaps. There are 3,064 initial matches among 6,072 CCN records.
2. Integrate each supplied density in cm⁻³ per unit $\log_{10}d$ by the documented width $1/64$. The script verifies the rounded boundaries against that width. For a partial scan, use zero for individual non-detections as a lower estimate. Entirely missing scans are excluded. Require at least 70 finite bins out of 100 to limit exposure to missing runs. Only seven primary pairs have all 100 bins above detection.
3. Some spectra contain exceptional spikes. With the coverage rule, the median total is about 274 cm⁻³ and the maximum exceeds 1.8 million cm⁻³. The primary analysis sets aside totals above 10,000 cm⁻³. This exploratory screen uses the predictor only. It is an analysis choice, with no claim that the archived extremes are instrument failures. The comparison below includes a run without it.
4. Convert measured CCN at standard conditions from m⁻³ to cm⁻³. Use SMPS concentrations as distributed. The SMPS file specifies cm⁻³ but gives no equivalent explicit standard-state correction. A volume-basis mismatch can affect the fitted parameters. Use measured column temperature, pure-water surface tension from IAPWS and a fixed liquid density of 997 kg/m³. Divide the reported supersaturation percent by 100.
5. Fit through 31 January 2017 UTC. Test from 1 February onward. The primary analysis has 865 calibration pairs across 27 UTC days and 2,008 later pairs across 41 days. Fourteen test counts exceed the integrated particle spectrum. Keep them in scoring, with no clipping to the model range.

Only the main SMPS range is used. Coarser particles can also activate. In particular the experiment omits the aerodynamic–mobility spectrum merge used for the archive's derived products. Instrument response, the mobility-to-sphere assumption, sparse tails and the offset between intervals can all affect agreement.

## Held-out comparison

Use a separate training mean for each supersaturation as a baseline. Evaluate two fixed κ choices, then fit a shared κ and a two-population external mixture by equally weighted least squares on [the activation model](activation.md). The grid contains 0.02 to 1.50 in steps of 0.02. The upper-class share is continuous and constant across sizes, times and supersaturations.

The single fit selects κ = 0.40. The pair selects 0.02 and 0.72 with 74.17% in the upper class. Training root mean square error falls from 36.64 to 33.19 cm⁻³. The pair performs worse on later observations and puts one endmember on the grid boundary. That fit provides little basis for assigning chemical identities to the two groups.

All errors in the table are in cm⁻³. Bias is prediction minus observation.

| Model | Mean bias | Mean absolute error | Root mean square error |
| --- | ---: | ---: | ---: |
| Training mean by setpoint | −5.82 | 48.79 | 64.93 |
| Fixed κ = 0.30 | −15.77 | 18.21 | 25.09 |
| Fixed κ = 0.60 | +8.85 | 12.15 | 21.77 |
| Fitted κ = 0.40 | −5.36 | 10.81 | 16.20 |
| Fitted pair | −13.72 | 17.43 | 22.49 |

The pooled ranking masks dependence on setpoint. At the three lowest supersaturations, fixed κ = 0.60 gives smaller test RMSE than the fitted single value.

| Supersaturation | Records | Fixed κ = 0.60 | Fitted κ = 0.40 | Fitted pair |
| --- | ---: | ---: | ---: | ---: |
| 0.15% | 388 | 12.44 | 12.66 | 15.57 |
| 0.20% | 413 | 9.54 | 14.55 | 23.88 |
| 0.30% | 394 | 11.36 | 12.45 | 24.14 |
| 0.50% | 399 | 18.19 | 15.09 | 19.92 |
| 1.00% | 414 | 40.26 | 23.34 | 26.82 |

### Sensitivity and limits

- Requiring at least 90 finite bins leaves 293 training and 816 test records. Refitting the single model gives κ = 0.42 and test RMSE 17.00. The fitted pair gives 23.27.
- Removing the total concentration screen adds two training and ten test records. Both models then select the lower endpoint κ = 0.02 and test RMSE rises to 538.75. The setpoint means score 64.98. The primary result depends strongly on excluding the extreme spectra.
- The SMPS documentation quotes about 3% sizing and 10% concentration uncertainty. Holding κ = 0.40 fixed, scaling all test diameters down or up by 3% gives respective RMSE 18.34 and 15.21. Scaling all test concentrations down or up by 10% gives 24.82 and 20.23. These systematic offsets do not establish statistical confidence limits.

One chronological split cannot establish transportability to other cruises. Nearby samples may share the same air mass and are serially dependent. The observed comparison evaluates only dry-spectrum activation under these screens. The separate gas uptake and curvature examples use synthetic inventories.

## Reproduction and independent check

The optional script needs Python, NumPy, SciPy and curl. It downloads seven files, checks pinned SHA-256 digests, and feeds aligned records to the C++ executable via standard input. Data stay in the named ignored build directory. From the repository root, run

```sh
cmake -S domains/chemistry -B build/chemistry -DCMAKE_BUILD_TYPE=Release -DCHEMISTRY_CHECKS=ON
cmake --build build/chemistry --target example_chemistry_ace
python3 domains/chemistry/aerosol/tests/ace.py build/chemistry/ace-data \
  build/chemistry/example_chemistry_ace --download
```

Omit `--download` on later runs. [The C++ calculation](examples/ace.cpp) fits on the training rows alone. [The independent Python calculation](tests/ace.py) minimizes the curvature required to attain the prescribed saturation ratio over wet sizes, without using the C++ stationarity equation. It interpolates cumulative spectra with NumPy, refits both models and checks parameters, training errors and each later prediction. The largest observed numerical discrepancy in the screened predictions was below $2\times10^{-12}$ cm⁻³. Numerical agreement checks the implementation and cannot establish that the instrument or physical assumptions are valid.
