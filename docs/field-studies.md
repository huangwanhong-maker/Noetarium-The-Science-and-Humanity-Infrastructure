# Field studies and numerical experiments

*Methods and verification guide · 19 December 2026*

Start with the question you want to answer. The study links give the inputs, assumptions and independent comparisons. Each study stands on its own. For the calculations behind the figures, see the [gallery recipes](gallery-experiments/).

## Three ways to start

- **A project decision.** Follow [urban water from event to service](environment-and-resilience.md#urban-water-from-event-to-service). Separate the storm, the hydraulic response, the loss of service and the consequences for households. Inspect the assumed capacities and the measurement times before comparing options.
- **An observation.** Use the [criticality survey](criticality-and-observation.md) to distinguish a changing physical process from a change in sampling, resolution or missingness. The [Palau example](../domains/oceanography/reef_heat/palau.md) shows how much the timing of reports can reveal about missing satellite readings.
- **A mathematical model.** Start with [shape, response and motion](shape-response-and-motion.md) or [computational mathematics and fields](computational-mathematics-and-fields.md). Look for a quantity that should stay fixed across representations. Check it first on an exactly solvable example.

## Observing the Earth and planning services

| Question | First calculation | What to check next |
| --- | --- | --- |
| Do two maps describe the same places? | [Polygon intersections](../domains/geography/overlay/), [conservative remapping](../domains/geography/remap/) and [overlapping swaths](../domains/geography/remap/swaths.md) | Distinguish totals, densities and category labels. Compare counts against [withheld census areas](../domains/geography/disaggregation/melbourne.md). |
| Is an apparent satellite change credible? | [Optical and radar measurements](../domains/geography/remote_sensing/), [deformation](../domains/geography/deformation/) and [lake altimetry](../domains/geography/altimetry/swot.md) | Inspect masks and repeated passes, then compare [fire severity windows](../domains/geography/burn_scar/fires.md) or [sampled map errors](../domains/geography/map_audit/nlcd.md). |
| Could the monitoring network have missed an event? | [Regional extremes](../domains/climate/footprints/), [Pacific network design](../domains/climate/reconstruction/pacific.md) and [Arctic moisture transport](../domains/climate/moisture/arctic.md) | Withhold stations, years or complete flight segments. Compare the spatial coverage and the time lag in each test. |
| How sensitive is a forest estimate to sampling? | [Tree measurements and carbon](../domains/ecology/forest/), [allometry](../domains/ecology/forest/allometry/harvest.md), [tree rings](../domains/ecology/tree_rings/arizona.md) and [flux records](../domains/ecology/flux/harvard.md) | Propagate shared calibration errors. Check transfer across [forest regions](../domains/ecology/distributions/forest.md) and distinguish recorded flux from filled gaps. |
| Which species and services could disappear together? | [Meadow survey design](../domains/ecology/survey/dune.md), [food webs](../domains/ecology/foodweb/), [ecosystem accounts](../domains/ecology/accounts/) and [conservation](../domains/ecology/conservation/) | Compare joint detection with per-species targets. State the geographic and temporal boundary of each account. |
| Where does runoff go? | [Terrain routing](../domains/geography/terrain/routing.md), [street flooding](../domains/hydrology/inundation/street.md), [sewer overflow](../domains/civil-engineering/overflow/berlin.md) and [river oxygen](../domains/hydrology/river_oxygen.md) | Balance water and pollutant mass separately. Carry sensor delay into the control comparison and inspect [delivery constraints](../domains/hydrology/delivery.md). |
| Who can reach an urban service? | [Heat and shade](../domains/urban-science/heat_routes/), [timetables](../domains/urban-science/journeys/), [Utrecht transfers](../domains/urban-science/reliability/utrecht.md) and [Dublin bicycles](../domains/urban-science/bikeshare/dublin.md) | Vary departure time, congestion and boarding capacity. Compare [segregation](../domains/urban-science/segregation/) and [service allocation](../domains/urban-science/services/). |

## Decisions, economics and resilience

| Question | Methods | Evidence boundary |
| --- | --- | --- |
| When should a project act? | [Scenario discovery](../domains/policy/discovery/), [robust appraisal](../domains/policy/robustness/), [contingent decisions](../domains/policy/commitment/) and [liquidity](../domains/policy/liquidity/) | Use information available on the decision date. Test delayed delivery and payment timing. |
| How much need could remain hidden? | [Overlapping deprivation](../domains/social-provision/overlap/mpm.md), [changes between surveys](../domains/social-provision/overlap/mobility.md) and [distributional analysis](../domains/economics/distribution/) | Keep population definitions aligned. A range over hypothetical populations can remain wide even when each published rate is exact. |
| Who benefits from an intervention? | [Staggered adoption](../domains/economics/adoption/), [synthetic controls](../domains/economics/synthetic/), [eligibility thresholds](../domains/economics/cutoffs/evaluation.md) and [selection](../domains/economics/principal/) | Check support, pre-treatment trends and changes in who is observed. State the target group for every contrast. |
| How should scarce resources be allocated? | [Policy learning](../domains/economics/targeting/), [maize support](../domains/climate-risk/harvest.md), [commuting](../domains/economics/commuting/) and [trade equilibrium](../domains/economics/equilibrium/) | Evaluate the chosen rule on separate records. Prices, travel patterns and resource use may change after allocation. |

## Physical measurements and mathematical structure

| Question | Worked methods | Discriminating check |
| --- | --- | --- |
| Does a finite record support a transition? | [Recovery](../foundations/klimax/criticality/relaxation.md), [percolation](../foundations/klimax/criticality/percolation.md), [partition zeros](../foundations/klimax/zeros/) and [early warning](../foundations/klimax/warnings/experiments.md) | Vary size, exposure and background. Score lead time, false alerts and unobserved follow-up. |
| Which chemical parameters are identifiable? | [Thermochemical networks](../domains/chemistry/thermonet/), [alloy equilibria](../domains/chemistry/alloys/), [isotope envelopes](../domains/chemistry/isotopes/) and [transient spectra](../domains/chemistry/transients/film.md) | Check energy cycles and common calibration. Hold out an instrument setting or an excitation condition. |
| How does a molecular system move? | [Kinetic paths](../domains/molecular-science/kinetics/), [wavepackets](../domains/molecular-science/quantum_dynamics/wavepackets.md) and [free energies](../domains/molecular-science/reweighting/) | Inspect norm, probability flux, sampling overlap and correlations between windows. |
| Can an open quantum system predict new records? | [Reservoirs, records and thermal transport](shape-response-and-motion.md#physics), [channel divisibility](https://github.com/huangwanhong-maker/physis/blob/1c4597b6f8c2b7e113f38372ef050f485e7e9d0d/quantum/divisibility.md) and [process tomography](https://github.com/huangwanhong-maker/physis/blob/1c4597b6f8c2b7e113f38372ef050f485e7e9d0d/quantum/tomography.md) | Test admissibility and uncertainty, then predict measurements withheld from the fit. |
| What survives changes of scale or basis? | [Algebra and topology](shape-response-and-motion.md#algebra-and-topology), [matroid geometry](https://github.com/huangwanhong-maker/morphe/blob/34842e5a6aa9d77667e6a2a9e4e976e5419143e3/algebra/matroid_geometry.md), [landscape persistence](../domains/geography/landscape/persistence.md) and [moving frames](https://github.com/huangwanhong-maker/physis/blob/1c4597b6f8c2b7e113f38372ef050f485e7e9d0d/geometry/cartan.md) | Compare exact reductions with independent enumeration. Test orientation and refinement before interpreting a transport discrepancy. |
| Which astronomical signal survives a new instrument? | [Light curves](../domains/astronomy/variability/), [velocities](../domains/astronomy/radial_velocity/), [transits](../domains/astronomy/transit_inference/kepler.md), [Crab spectra](../domains/astronomy/high_energy/crab.md) and [sky localization](../domains/astronomy/localization/gw170817.md) | Compare aliases, calibration and withheld counts. See the broader [astronomy and cosmology survey](../domains/astronomy/theory/methods-survey.md). |

## Reproduce the checks

Use an initialized checkout with the pinned foundation submodules, Node.js, CMake and a C++20 compiler. Start at the repository root. The following command selects the decision projects and uses an empty reference cache.

```sh
node development/tools/check-field-methods.mjs --suite=decisions --offline --verbose
```

Use `--suite=environment` or `--suite=fields` for the other groups. Combine flags to select more than one group. Omit the suite flag to run all three. With the repository's Lean toolchain installed, run

```sh
node development/tools/check-field-methods.mjs --offline --lean --verbose
```

The [runner](../development/tools/check-field-methods.mjs) builds under `build/field-methods`. Its verbose output distinguishes checks that ran from optional comparisons skipped for missing inputs. To include prepared observation tables, omit `--offline` and see the [reference instructions](computational-mathematics-and-fields.md#9-reproducing-the-checks). The larger Python and data replays have separate commands in the study guides. Keep caches and generated tables in ignored directories.

### Verification record

At [the survey mobility revision](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/c8fea7bb8c123be8dfcae6ebd67900af0b88b122) the focused selection comprised 215 physical and mathematical programs, 107 environmental programs and 46 decision programs. A clean source export with the pinned dependencies passed 31,729 checks offline. With the available reference cache and the two prepared Melbourne and Stripe 82 inputs, the same 368 programs passed 32,115 checks. The separate top-level CMake selection passed 336 programs. The selections overlap.

The [Lean audit](../formal/lean/Noetarium/Mathematics/) covers finite identities in nine modules. It checks theorem dependencies. Numerical code, data preparation, sampling assumptions and empirical conclusions require their own checks. See [the ten most recent gallery calculations](gallery-experiments/#decisions-with-incomplete-observations) for side-by-side examples.
