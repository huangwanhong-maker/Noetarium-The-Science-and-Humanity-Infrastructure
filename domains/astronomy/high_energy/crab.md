# Does one Crab spectrum transfer across five instruments?

A curved spectrum fits the combined counts closely enough to recover the archived parameters. It still underpredicts the H.E.S.S. source counts when trained on the other instruments. The test below separates **recovery of a published fit** from **prediction for an unseen instrument**.

## Observations and replay

[Nigro et al. (2019)](https://doi.org/10.1051/0004-6361/201834938) published a [joint analysis](https://arxiv.org/abs/1903.06621) of the Crab Nebula. Use the [archived high-level spectra and responses](https://github.com/open-gamma-ray-astro/joint-crab/tree/e395425f94e1357f956700d2b59d4902ca63e71d/results/spectra). Credit the original instrument teams and follow their data terms. The script fetches only 40 named files from this revision and verifies a SHA-256 over their sorted names and bytes. No observation files are bundled.

```sh
cmake -S domains/astronomy -B build/crab -DCMAKE_BUILD_TYPE=Release
cmake --build build/crab --target example_astronomy_crab
OPENBLAS_NUM_THREADS=1 python domains/astronomy/high_energy/examples/crab.py \
  build/crab/high_energy/example_astronomy_crab build/crab/observations --fetch --wide
```

Use curl for the first download and Python with Astropy, NumPy and SciPy. Drop `--fetch` to require local inputs. Drop `--wide` to omit the second selection.

The ten observations comprise one Fermi-LAT spectrum, one stacked FACT spectrum, four H.E.S.S., two MAGIC and two VERITAS spectra. [The reader](examples/crab.py) joins each source and control pair to its area and sparse migration matrix. It verifies units, channel IDs and true-energy edges, multiplies area by the source exposure and forms the background ratio from both exposures and `BACKSCAL` columns. For Fermi-LAT the response already incorporates exposure with a nominal one-second multiplier.

Keep channels with zero `QUALITY` in both files and reconstructed bounds entirely within 0.03–30 TeV. This yields 388 pairs, including empty bins. Retain the full true-energy response into these channels. The wider test admits all 453 quality-selected pairs. A channel may receive photons from outside the reconstructed band.

## Joint fit

[The executable](examples/crab.cpp) estimates a common spectrum at a pivot of 1 TeV, profiling an independent background in each pair. Here $A$ is in $10^{-11}$ photons cm$^{-2}$ s$^{-1}$ TeV$^{-1}$. The integrated photon flux $F$ from 0.1 to 10 TeV uses the same scale without TeV$^{-1}$. Errors are local standard errors. $W$ is the unpenalized Poisson deviance.

| Model | $A$ | Index | Curvature | $W$ | $F$ |
| --- | ---: | ---: | ---: | ---: | ---: |
| Power law | 3.2543 | 2.3278 | fixed 0 | 572.82 | 52.02 ± 1.24 |
| Log parabola | 3.8484 | 2.50537 | 0.23622 | 462.66 | 60.15 ± 1.63 |
| Log parabola with energy shifts | 3.8235 | 2.51468 | 0.24248 | 442.78 | 60.15 ± 3.16 |

The [archived joint fit](https://github.com/open-gamma-ray-astro/joint-crab/blob/e395425f94e1357f956700d2b59d4902ca63e71d/results/fit/fit_joint.yaml) gives 3.84913, 2.50537 and 0.23621. The script requires agreement within 0.001 for amplitude and 0.00002 for index and curvature. Different integration and optimization choices can matter below the reported statistical errors. Widening the selection moves the unshifted estimates to 3.85138, 2.51089 and 0.24141.

For a sensitivity test, allow a single log-energy shift per instrument with independent Gaussian scales 0.05 for Fermi-LAT and 0.10 for the others. The assumed scales are illustrative. The penalty adds 2.03 to the last deviance. The central photon flux barely moves while its uncertainty nearly doubles. The [response model](README.md#forward-response) holds area and migration tables fixed. A common shift can be absorbed exactly by changing the log-parabola parameters. External calibration therefore matters even with many counts.

## Leave one instrument out

Fit the remaining runs from scratch. Freeze the spectrum and evaluate the unseen instrument through its own response. For the conditional log score, use its OFF observations and independent gamma priors on the OFF means with shape 0.5 and rate 0.01. Higher scores favor the corresponding prediction **within a row**. For a separate diagnostic, fit one nonnegative multiplier to the frozen log-parabola source counts and profile the backgrounds. Brackets mark a rise of one unit in deviance.

| Withheld | ON | OFF | Power law log score | Curved log score | Curved multiplier |
| --- | ---: | ---: | ---: | ---: | ---: |
| Fermi-LAT | 578 | 39 | −156.13 | −106.64 | 1.267 [1.215, 1.320] |
| FACT | 691 | 2455 | −140.02 | −111.92 | 0.750 [0.699, 0.802] |
| H.E.S.S. | 458 | 640 | −225.86 | −220.09 | 1.316 [1.251, 1.382] |
| MAGIC | 784 | 909 | −199.08 | −182.71 | 1.004 [0.962, 1.047] |
| VERITAS | 288 | 192 | −139.32 | −138.32 | 0.900 [0.845, 0.957] |

Curvature improves all five log scores. The multiplier is close to one for MAGIC, while FACT and H.E.S.S. move in opposite directions. Even allowing shifts on the training instruments leaves their respective multipliers near 0.79 and 1.25, with unseen shifts fixed at zero. These differences can reflect responses, spectral shape, background assumptions or epoch. The intervals omit training uncertainty and the fits share observations. They cannot independently diagnose calibration offsets or establish a detection significance.

## Numerical checks

For each selection Python repeats 18 fits and 15 held-out evaluations. It integrates in linear energy with a 24-point rule, brackets the background score by bisection, combines BFGS with a nonlinear score solve, and differences the score for the information matrix. Adaptive integration checks band moments and a direct Poisson and negative-binomial convolution checks predictions. The C++ calculations instead integrate in log energy, profile analytically and use exact second derivatives. The comparison covers 4,251 scalar values and another 4,836 in the wider selection, including each joint fit's expected signal, profiled background and deviance by channel. The input parser and selection are shared. An error in those steps could affect both calculations.
