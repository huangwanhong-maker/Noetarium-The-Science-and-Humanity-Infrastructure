# Criticality and the observation process

*Methods survey and experiments · December 2026*

A forest looks less green after a fire. A series of wet hours forms a burst. A lattice magnet responds sharply to a change in temperature. These observations pose different questions. A detectable change in a time series, a loss of local stability and a singularity in a large-system limit need different evidence. This guide connects the [earlier survey of structured systems](../research/literature/reports/Critical%20transitions%20in%20structured%20systems.md) to implementations, independent checks and recent work. Research directions are identified separately. Links to arXiv identify the manuscript consulted.

## What could be changing?

| Question | Quantity to compare | Implementation and main check |
|---|---|---|
| How many crossings are hidden by sparse observations? | Complete excursions, returns, unresolved departures and transition probabilities | [Finite-record paths](../foundations/klimax/passages/) and [Pacific anomalies](../foundations/klimax/passages/pacific.md). Reconstruct a coarsened monthly series and check the count distribution with a generating function. |
| Does a change signal arrive in time? | Predictive evidence, lead windows, false alerts and unobserved follow-up | [Online monitoring](../foundations/klimax/warnings/) separates a departure from a conditional model from a timely event warning. |
| Does recovery from a small perturbation slow? | Dominant decay rate in physical time, with an observation model | [Kinesis transitions](https://github.com/huangwanhong-maker/kinesis/tree/89f29c96c6148c131c3d0ed8e71caf9cf1c7fd74/transitions) and [repeated trials](../foundations/klimax/criticality/relaxation.md). Change the observation fraction, noise spectrum and treatment of shared inputs. |
| Can a system fail to follow a moving equilibrium? | Path of the forcing, lag and basin membership under alternative ramp speeds | [Climate rate experiments](../domains/climate/rtipping/include/climate/rtipping/rtipping.hpp) and [basin overturning](../domains/climate/overturning/include/climate/overturning/overturning.hpp). Compare a sequence of frozen equilibria with the driven path. |
| Would a proposed monitor distinguish two mechanisms? | Expected log likelihood ratio after removing nuisance baselines, sampling covariance of reported indicators | [Spatial and temporal indicators](../foundations/klimax/fluctuations/indicators.md). Keep recording errors and the reporting schedule in both models. |
| Is a finite system approaching a continuous equilibrium transition? | Dimensionless moment ratios and response peaks across sizes | [Ising densities of states](../foundations/klimax/criticality/). Separate finite-size drift, correlation between samples and overlap of reweighted histograms. |
| Do complex zeros move towards the physical axis? | First zero, ratios and size drift, with uncertainty from whole blocks | [Lee–Yang and Fisher zeros](../foundations/klimax/zeros/) from finite histograms. Check counts against contours, compare with cumulants and include a model with a nonzero limiting edge. |
| When do connected patches span a region? | Crossing or winding probability, connectivity, loss upon removal | [Percolation](../foundations/klimax/criticality/percolation.md) and [landscape connectivity](../domains/geography/landscape/). Compare a periodic reference with the actual mask, grid and neighborhood. |
| Can activity persist indefinitely? | Survival, extinction hazard, conditional law, interior occupancy | [Absorbing rings](../foundations/klimax/criticality/activity.md). Vary size and observation horizon independently. |
| Does one event raise the rate of later events? | Triggering mass, background rate and response timescale | [Point-process likelihood and calibration](../foundations/klimax/triggering/). Refit the timescale under a null model and test sensitivity to the catalogue and prehistory. |
| Is a cascade scale invariant? | Size and duration laws, conditional shapes and size-dependent cutoffs | [Burst analysis](../foundations/klimax/criticality/bursts.md). Rebuild the catalogue at several sampling scales. Score competing distributions on later events. |
| Is the recorded process time asymmetric? | Divergence between forward and reversed word laws at several lags | [Finite detectors and reversal](../foundations/klimax/criticality/reversal.md). Include parity and detector errors. Preserve dependence within experimental records. |
| Has a spatial or seasonal pattern changed? | Spatial mode, break probability, phase, annual multiplier | [Satellite trajectories](../domains/geography/trajectories/) and [seasonal food webs](../domains/ecology/foodweb/). Vary the seasonal model and compare against withheld data. |
| Would an earlier intervention matter? | Feasible actions, lead time, probability of any service breach, loss | [Adaptive policies](../domains/policy/pathways/) and [urban service allocation](../domains/urban-science/services/). Recompute after survey costs, delays and missing observations. |

## Recovery and observability

For a locally stationary process $dX=-\kappa X\,dt+\sigma\,dW$ with $\kappa>0$, the variance is $\sigma^2/(2\kappa)$ and the lag-$h$ correlation is $\exp(-\kappa h)$. A fall in $\kappa$ raises both at fixed $\sigma$ and fixed sampling interval. A change in $\sigma$ alone raises the variance. A change in the memory of the forcing can raise both. This is the basis for [classical early warnings](https://www.nature.com/articles/nature08227) and for comparing against [red noise alternatives](https://doi.org/10.1103/PhysRevX.14.021037).

At a fold, linearizing $\dot x=\mu-x^2$ at the stable root gives $\kappa=2\sqrt\mu$. Estimating distance to this fold requires the normal form in calibrated units, slow driving and a local noise model. At a Hopf bifurcation one must track oscillatory modes. A discrete flip can make lag-one autocorrelation more negative. [Noise-induced and rate-induced crossings](https://arxiv.org/abs/1103.0169) can occur with a stable local linearization. A [2026 overturning study](https://www.nature.com/articles/s41558-026-02730-w) examines failure to track a stable state under rapid forcing. A threshold inferred from an equilibrium curve alone does not settle the response to a particular ramp.

In a vector system with drift $A$, forcing covariance $Q$ and stable stationary covariance $C$, the linear model gives
$$
AC+CA^\top+Q=0,\qquad C_Y(h)=H e^{Ah}C H^\top\quad(h>0)
$$
for an instantaneous linear sensor $H$ with independent white observation error. Add the measurement covariance at zero lag. If the noise fails to excite a slow direction, or the observation projects it away, a real loss of stability can be nearly invisible. The spatial mean can suppress a growing pattern whose perturbations sum to zero. A nonnormal drift can also amplify finite perturbations as every eigenmode decays. [Recent work on dimensionality and inertia](https://arxiv.org/abs/2609.01164) and [the distinction between tipping and Turing patterns](https://www.sciencedirect.com/science/article/pii/S016727892600196X) motivate checking both the loading of a measured mode and its dynamics.

A spatial average can miss a slowing mode altogether. In the [two-site calculation](../foundations/klimax/fluctuations/) the variance of the mean stays at 3.75 while expected variance across the sites rises from 1.67 to 867.84. The difference between sites becomes slow. A common shock driving both sites equally leaves it unexcited. Before interpreting an empirical trend, compare [fluctuations with spatial differences in the equilibrium](https://arxiv.org/abs/2608.15476), specify the observation windows and ask which [dispersion rates can be estimated from noisy data](https://arxiv.org/abs/2510.01959).

**A controlled failure.** In the [count experiment](gallery.md#6717-a-shared-input-and-an-apparent-slowdown) the true multiplier is 0.91. With a shared periodic drive the pooled estimate is 0.97479 with trial jackknife standard error 0.00079. Centering synchronized trials by time gives 0.90152 with standard error 0.00607. The first fit looks far more precise. Synchronization makes the second comparison possible. Removing a common response would be a poor choice if it were the scientific target.

**Current research.** One [variance-based proposal](https://arxiv.org/abs/2602.10817) compares linear with diverging power-law trends. A [likelihood approach](https://arxiv.org/abs/2607.05976) estimates a model-based indicator. A [learned detector](https://www.nature.com/articles/s42005-025-02172-4) uses surrogate historical sequences. Evaluate each with the same forcing ranges, masks, chronology and false-alarm budget. Include nulls with a change in measurement quality alone. A [2026 assessment of non-equilibrium warnings](https://arxiv.org/abs/2609.10378) discusses limits of the slowly moving equilibrium picture. An estimate conditional on one bifurcation model cannot supply an unconditional date for a transition.

## Size, survival and scaling

A finite Ising system has a finite partition sum. A sharp specific-heat peak or a single ratio crossing can therefore be studied without a singularity. In [the exact calculation](gallery.md#6715-where-finite-lattices-agree) the Binder crossings of successive boxes drift from inverse temperature 0.49162 for sides 2 and 3 to 0.44543 for sides 6 and 7. The infinite square lattice has $\beta_c\simeq0.44069$. For inference, hold the side ratio and boundary convention fixed when possible, compare more than one observable, test corrections to scaling and repeat the entire fit under deletion of long independent blocks. The [finite-size guide](../foundations/klimax/criticality/) supplies the formulas and transfer calculation.

In a finite contact process without external activation, the all-inactive state is absorbing. Three possible sampling rules lead to three answers.

1. Average all runs, assigning zero after extinction. The mean activity tends to zero.
2. Inspect the final frame of runs alive at a late time. The limiting conditional distribution is the normalized positive left eigenvector of the killed generator.
3. Inspect a frame far from both ends of a long surviving path. Weight the second distribution by the corresponding right eigenvector and normalize. States with better prospects of future survival receive extra weight.

The [twelve-site experiment](gallery.md#6720-snapshots-and-surviving-paths) displays all three. A field archive that discards failed or discontinued sites can create similar selection. Independent monitoring of closures or extinctions is essential before interpreting the trajectory of survivors.

In the [Ridgecrest calculation](../foundations/klimax/triggering/#ridgecrest-worked-example), allowing a declining background changes estimated branching from 0.838 to 0.331 for the same 473 events. On later data the upper limit of a model-based confidence set changes from 0.9980 to 1.0512 on omitting one of two entries a millisecond apart. The catalogue supports clustering. A physical interpretation of the threshold at one needs stronger assumptions about external activity, event detection and timing.

In a cascade catalogue, an exponent near a familiar value can accompany several mechanisms. [Rain events](https://arxiv.org/abs/1010.4201) motivate checking the observation scale, and [threshold experiments](https://arxiv.org/abs/1610.08324) demonstrate how an instrument can split bursts. The [Melbourne comparison](gallery.md#6824-which-size-distribution-predicts-later-storms) changes the fitted exponent from 1.300 to 0.972 by widening the time bin. A finite-support power law can have either exponent. Estimate the probability of excluded events separately if the objective is flood risk. Excluding all totals above 10 mm makes a conditional score unsuitable for assessing damage from the largest storms.

## Spatial evidence and resilience

The [2026 ecological review](https://www.nature.com/articles/s42254-026-00987-w) and [terrestrial early-warning assessment](https://doi.org/10.1029/2025RG000900) place local processes and observing systems in a broader ecological setting. Start with a spatial unit and a mechanism. A map of land classification, a graph of dispersal routes and a sample of tree cohorts encode different processes even when their outlines match.

* **Vegetation.** Match the [satellite observation footprint](../domains/geography/remote_sensing/) with independent disturbance history and [forest remeasurement](../domains/ecology/forest/dynamics/). Report growth, recruitment, mortality and removals alongside any greenness index. Test whether ageing, land use, cloud selection or changing sensor support can explain an apparent change in persistence. Compare [rainforest resilience estimates](https://www.nature.com/articles/s41558-022-01287-8) with the measurement questions in [remote sensing across scales](https://www.nature.com/articles/s41467-023-44609-w).
* **Connectivity.** On a periodic lattice a cluster can wind around a direction. In a bounded landscape the relevant event might be a connected route between two named refuges. On an actual grid, [missing cells can change the largest patch](gallery.md#6823-missing-pixels-and-connected-patches) substantially. A change in threshold or resolution can move a bottleneck. Compare fixed boundaries and sampled null maps that preserve relevant spatial dependence.
* **Topology.** [Zigzag persistence](https://github.com/huangwanhong-maker/morphe/blob/8f9df6732435751f6f89c697c0279148121caa09/topology/zigzag.md) tracks components or holes through additions and deletions. A pair of image sequences can have equal component counts at each date and different maps between dates. Validate the correspondence between cells before using these maps. Persistence length alone gives no recovery rate.
* **Water and services.** A return interval at one station, a [supply shortfall](../domains/hydrology/water_security.md) and a disruption to [network service](../domains/urban-risk-management/water/) require different loss functions. Route a hazard through demand, infrastructure and repairs before estimating disruption. [Multi-stage policy comparisons](../domains/policy/pathways/) expose whether better information arrives early enough to make an action feasible.

Two examples reveal how model judgments enter. At [Wallaby Creek](gallery.md#6825-vegetation-recovery-between-satellite-visits), a documented fire helps validate a change interval. It cannot determine the best model of later recovery. In [Baltimore](gallery.md#6826-how-a-coverage-flag-affects-a-service-constraint), omitting a historical interval containing an annual coverage flag moves a hypothetical monitored policy across its service constraint. Comparing with or without that interval is a sensitivity analysis. A calibrated probability for a future coastal project would require a local projection, an exposure model and defensible scenario weights.

## Direction of time and quantum records

A [2026 time-irreversibility study](https://www.nature.com/articles/s43247-025-03165-5) considers changes in directional statistics near transitions in Earth subsystems. First ask whether the observation channel can see direction at all. For a stationary binary record the probability of `001` equals that of `100` by stationarity of the `00` marginal. The corresponding identity for `11` handles `011` and `110`. Every other triple is its own reverse. Thus a [camera with just two labels](gallery.md#6722-a-directional-current-hidden-in-binary-data) needs a longer word even to have a chance of seeing a direction. The [Lean proofs](../formal/lean/Noetarium/Mathematics/ReversalCertificates.lean) also show when a rational detector can only decrease the variation distance. A sensor with hysteresis or time-asymmetric filtering would require a different model.

An open quantum system adds a choice of measurement instrument. A small relaxation gap, a long current correlation time, a large photon count variance and coexistence in a biased trajectory ensemble are distinct observations. Before attributing a slow signal to a dissipative transition, check the stationary subspace, which modes the detector couples to, how counts saturate, and how both size and observation time change the result.

| Calculation | Control |
|---|---|
| [Stationary projection and resolved jumps](https://github.com/huangwanhong-maker/physis/blob/99642e725436b726beb5508ac420c346e9cf6f31/quantum/open_algebra.md) | Separate conserved operators from long-lived transients. Compare steady flux with ordered correlations. |
| [Stationary current spectra](https://github.com/huangwanhong-maker/physis/blob/b6b1f6439318cba6a3af72a96685acc31e2bd998/quantum/currents.md) | Check a detector with zero overlap on the slow mode. Separate simultaneous noise from ordered correlations and account for sampling aliases in repeated exposures. |
| [Finite detector records](https://github.com/huangwanhong-maker/physis/blob/99642e725436b726beb5508ac420c346e9cf6f31/quantum/records.md) | Recompute the full record distribution with finite efficiency, feedback and saturation. The exposure model assumes zero dead time. Compare with the unconditioned evolution. |
| [Structured environments](https://github.com/huangwanhong-maker/physis/blob/99642e725436b726beb5508ac420c346e9cf6f31/quantum/heom.md) | Converge bath representation and hierarchy depth independently. A control pulse can reveal memory hidden in a single decay. |
| [Molecular transition paths](../domains/molecular-science/kinetics/) | After coarse graining, compare implied relaxation, first passage and the duration of successful paths across time lags. Test on held-out trajectories. |

[Current fluctuations near dissipative transitions](https://arxiv.org/abs/2502.01136) and [trajectory cumulant expansions](https://arxiv.org/abs/2209.13377) suggest useful numerical benchmarks. The finite calculations here provide checks on observation and conditioning. Establishing a many-body transition would require a separate size sequence and error analysis.

## Prospective evaluation

In the [Rijke tube replay](../foundations/klimax/warnings/experiments.md), a change detector flags four of thirteen events in the 0.10 to 2 second window. Requiring 0.50 seconds of lead leaves one hit. Both policies remain silent on the ten controls, but these three-second runs give far fewer opportunities to raise a false alert than the longer ramps.

A useful warning changes a feasible decision before the event. Compare complete procedures under the same chronology.

1. **Declare the event, target and horizon.** Record how an event is dated, how consecutive alarms are combined, any refractory period and which data were actually available at issuance. Retain sites and runs without events. Conditioning on a later collapse can bias the apparent warning rate, as illustrated by [Boettiger and Hastings](https://doi.org/10.1098/rspb.2012.2085).
2. **Specify competing explanations.** For a rising variance include changing forcing intensity, changing correlation time, changing instruments and a stationary null. For spatial fragmentation include fixed occupation with changing spatial correlation and missing data. For driven dynamics compare a stable moving state with a local bifurcation.
3. **Reproduce the observation process.** Sample null and alternative simulations at the actual times. Apply the same exposure integration, rounding, censoring, QA mask, interpolation and detrending. Repeat any search over indicators, windows and cutoffs inside every simulation. Do not use a centered smoother with future observations to date an operational alarm.
4. **Keep independent units for assessment.** Separate whole runs, monitoring sites or later periods according to the intended deployment. Use a gap at split boundaries when predictors share raw samples. Report event sensitivity, false alarms per observed year, lead-time distribution, missed events and years with inadequate coverage. For probabilities examine reliability, log score and Brier score against a simple baseline.
5. **Test what a negative result means.** Inject a declared change into simulated records, rerun the full procedure and estimate power under the observed missingness. Low detection power makes absence of a warning inconclusive. Show sensitivity to window length, noise color, spatial support and any assumed critical direction.
6. **Report consequences.** Include costs and timing of observation, harms from false alarms and distribution of service losses across affected groups. Compare waiting, acting and gathering another measurement with the same constraints. Historical calibration can fail after the forcing regime or measurement network changes.

### Reproduce the core checks

Initialize the foundation submodules and use a C++20 toolchain. The first command set runs fifteen core criticality and warning test programs. The broader [field runner](../development/tools/check-field-methods.mjs) also exercises related environmental and policy modules and audits the [finite certificates](../formal/lean/Noetarium/Mathematics/).

```sh
cmake -S foundations/klimax -B build/criticality -DCMAKE_BUILD_TYPE=Release
cmake --build build/criticality --target check_klimax_criticality check_klimax_relaxation \
  check_klimax_percolation check_klimax_absorbing check_klimax_bursts check_klimax_reversal \
  check_klimax_fluctuations check_klimax_exposure check_klimax_indicators check_klimax_inference \
  check_klimax_triggering check_klimax_triggering_calibration \
  check_klimax_warnings check_klimax_evidence check_klimax_episodes
ctest --test-dir build/criticality --output-on-failure \
  -R '^check_klimax_(criticality|relaxation|percolation|absorbing|bursts|reversal|fluctuations|exposure|indicators|inference|triggering|triggering_calibration|warnings|evidence|episodes)$'
node development/tools/check-field-methods.mjs --offline --lean
```

The [gallery guide](gallery-experiments/README.md) separates fully specified numerical examples from data-dependent comparisons. Each linked method guide identifies what its tests hold fixed. Reference data are retrieved separately and archived inputs remain outside version control.
