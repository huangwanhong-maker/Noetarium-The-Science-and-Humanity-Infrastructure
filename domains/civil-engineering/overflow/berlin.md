# Berlin overflow monitoring and a hypothetical capture tank

**Would delayed water-quality readings improve capture?** For the equipment assumed here, a gate fitted to 2010–11 records captured slightly less chemical oxygen demand (COD) than passive storage on the 2012 records. Both policies admitted exactly the same total volume. A gate fitted to account for uncertain concentrations nearly tied the passive case.

These results compare hypothetical operating rules on measured inflows. There are no observed intervention outcomes here. See [the methods guide](README.md) for physical balances, control, perfect foresight, storage sizing and interval calculations.

## Data and boundary

The source is Nicolas Caradot, Andreas Matzinger and Hauke Sonnenberg, Kompetenzzentrum Wasser Berlin, [*Time series of flow measurement and water quality monitoring at a large combined sewer overflow in Berlin*, version 1](https://doi.org/10.5281/zenodo.8305312), 2023, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The MIA-CSO project collected the data. The source credits Veolia Water and Berliner Wasserbetriebe for funding. The calculations below convert units, partition the observations chronologically and replay hypothetical equipment settings.

The [Python driver](examples/berlin.py) reads `KWB_STA_CAL_Export_V2.csv` from the [Zenodo record](https://zenodo.org/records/8305312). The release contains 22 pre-separated events, spanning May 2010 to August 2012.

* There are 1,210 rows. Each event has consecutive one-minute timestamps. We interpret each row as a constant 60-second block with `Q` in m³/s and `COD` in mg/L. Both columns are complete and nonnegative. A block average of the product is approximated by the product of these reported values.
* COD is an estimate from optical measurements with local calibration. [Lepot et al.](https://doi.org/10.1016/j.watres.2016.05.070) discuss calibration uncertainty. A monitoring record may include smoothing or reconstruction that would not be available live. Delayed access to the reported values is an illustrative sensor model.
* Several windows begin or end with nonzero flow. We sum the observed windows as supplied, including the last minute. We do not infer missing tails, interpolate across event gaps or annualize totals. Each event begins with a reset tank, so the experiment cannot estimate continuous-year readiness.
* The measured overflow is the inflow to a proposed side inlet. Assume the intake does not alter upstream hydraulic conditions. That assumption needs separate investigation for a real diversion. These results have no operational control or construction authority.

## Reproduce

The C++20 checks are offline. The optional case uses `curl`, Python 3, NumPy and SciPy with HiGHS. From the repository root run

```sh
build=build/earth-next/civil-next/reproduce
mkdir -p "$build/tmp" "$build/cache"
export TMPDIR="$PWD/$build/tmp" PYTHONPYCACHEPREFIX="$PWD/$build/cache"
cmake -S domains/civil-engineering -B "$build" -DCIVIL_ENGINEERING_CHECKS=ON \
  -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" -j2 --target check_civil_engineering_overflow_balance \
  check_civil_engineering_overflow_scheduling check_civil_engineering_overflow_control \
  check_civil_engineering_overflow_uncertainty example_civil_engineering_berlin
ctest --test-dir "$build" -R '^check_civil_engineering_overflow_' --output-on-failure
OPENBLAS_NUM_THREADS=1 python3 domains/civil-engineering/overflow/examples/berlin.py \
  "$build/overflow/example_civil_engineering_berlin" --cache "$build/cache" --download
```

Omit `--download` to reuse a local copy. The driver checks SHA-256 `4ef2e6533fab61a75432153bce94203b9adb05b5f285ffdde561b20ceb78b13d` before reading any records. The archive's published MD5 is `f21ca8437d250dee53c65916174464ce`. The source data stay outside the module.

## Rules and evaluation

The [C++ experiment](examples/berlin.cpp) assumes a 1,000 m³ empty tank, a 1.25 m³/s inlet and 0.10 m³/s of downstream transfer. All settings are illustrative. We use a single conservative load represented by COD, and assume no reactions or settling within a window.

1. **Passive.** Admit as much volume as physically possible each minute.
2. **Delayed rule.** Unless the previous minute's reading is below a specified threshold, admit passively. While the reservation remains active, a low reading reduces the target storage ceiling. If the tank already exceeds it, continue admitting up to pump throughput. The first minute has no prior reading and defaults to passive admission.
3. **Ideal.** Maximize total admitted COD with perfect knowledge of the whole window and the same equipment. This benchmark can retroactively decide which water to bypass. It is an upper bound on captured mass for the model.

For fitting, events 1–12 (2010–11) have equal weights. The grid includes passive operation plus 720 combinations of reserve fractions 25%, 50%, 75% and 100%, thresholds from 50 through 1,500 mg/L in steps of 50, and reservation durations 5, 10, 15, 30, 60 or 1,440 minutes. Each candidate must capture at least 95% of passive **volume in every training event**. Among 219 feasible candidates, maximizing mean admitted COD selects a threshold of 250 mg/L, a 75% reserve and a 10-minute duration.

Events 13–22 (2012) do not enter the fitting routine. The split and scenarios are exploratory. The events come from one monitored location, with no random sampling design. The table measures transfer of a rule between time periods on this extract. It gives no confidence level for a new year or catchment.

### What happened

All masses are kilograms of COD. “Stored” is the sum of separate end-of-window inventories. “Transferred” is the amount pumped downstream during the observed windows. Neither quantity measures actual treatment removal.

| Period | Method | Volume admitted (m³) | Admitted (kg) | Transferred (kg) | Stored (kg) | Peak bypass (m³/s) |
|---|---|---:|---:|---:|---:|---:|
| Training | Passive | 13,426 | 4,335.14 | 1,038.68 | 3,296.46 | 2.06 |
| Training | Delayed rule | 13,426 | 4,375.24 | 1,043.32 | 3,331.92 | 2.15 |
| Training | Ideal | 13,426 | 4,600.87 | 1,087.72 | 3,513.15 | 2.57 |
| Holdout | Passive | 12,398 | 6,309.50 | 1,905.76 | 4,403.73 | 3.39 |
| Holdout | Delayed rule | 12,398 | 6,296.27 | 1,903.98 | 4,392.29 | 3.39 |
| Holdout | Ideal | 12,398 | 7,595.09 | 2,382.55 | 5,212.54 | 3.44 |

The training record contains 29,895 m³ and 6,666.91 kg. The entire fitted advantage of **40.10 kg** comes from event 8. Leaving that window out and refitting selects passive operation. The original rule is reselected in 9 of 12 single-event deletions. The other two omissions that change it are events 3 and 6.

The 2012 record contains 47,770.8 m³ and 20,040.52 kg. Event 18 loses 14.25 kg of capture and event 20 gains 1.02 kg. The remaining eight windows have unchanged captured mass. Peak bypass rises by 0.35 m³/s in event 18 even though the largest peak across all windows is unchanged. Perfect information would allow a large improvement in event 22 alone, from 599.35 to 1,422.89 kg. That gap cannot be credited to a real sensor or controller.

### Measurement and operating uncertainty

To assess accounting error, fix each policy's decisions and allow the actual COD in each minute to vary independently by up to ±20% around its recorded level. Pair the same possible concentration across both policies. These bounds describe specified perturbations, without a statistical coverage claim. They do not represent measured sensor accuracy.

The main fitted advantage on the 2012 records lies between **−38.10 and +11.65 kg**, or −0.237 to +0.072 percentage points of incoming load. The interval straddles zero. A common calibration multiplier across all minutes would preserve the sign. Here different minutes may have errors of opposite signs.

We also refit to maximize worst-case mean advantage on the training records. With ±20% uncertainty the selected rule reserves 50% of storage for 10 minutes at the same threshold. Its minimum training advantage is 0.505 kg per event. Under ±50% uncertainty the passive candidate wins. The 20% rule in the table below is the only refit used for a separate holdout comparison.

| One change to the holdout replay | Passive (kg) | Delayed rule (kg) | Difference (kg) | Paired ±20% range (kg) |
|---|---:|---:|---:|---:|
| None | 6,309.50 | 6,296.27 | −13.23 | [−38.10, 11.65] |
| 25% more flow in each minute | 6,517.62 | 6,504.40 | −13.23 | [−38.39, 11.94] |
| Five-minute delay | 6,309.50 | 6,253.19 | −56.31 | [−103.62, −9.00] |
| Pump unavailable throughout | 4,927.32 | 4,917.38 | −9.93 | [−40.38, 20.51] |
| Signal reads 20% low | 6,309.50 | 6,284.50 | −25.00 | [−61.68, 11.68] |
| Start with 500 m³ and 100 kg in each tank | 3,958.88 | 3,977.77 | +18.89 | [−40.84, 78.62] |
| Refit allowing ±20% accounting error | 6,309.50 | 6,309.92 | +0.42 | [−4.15, 5.00] |

The five-minute lag loses load capture across the entire ±20% range. With a half-full initial tank, the reported advantage comes at a cost of 146.4 m³ less water admitted. During a full pump outage every captured kilogram remains in storage. Previously stored mass is excluded from the admission objective.

The signal bias changes decisions while keeping nominal accounting concentrations fixed. The uncertainty intervals then vary those accounting concentrations conditional on the resulting actions. For systematic errors affecting both measurement and operation together, replay physically consistent joint scenarios.

### Sizing and readiness

Consider a hypothetical goal of capturing 50% of incoming COD in **every** observed window. The smallest tank under ideal operation is a lower bound for this facility. Passive capture gives a sufficient tank size. We hold the 1.25 m³/s inlet and 0.10 m³/s pump fixed and compute each event's requirements independently. The maxima are

| Windows | Ideal lower bound, approximately (m³) | Passive requirement, approximately (m³) |
|---|---:|---:|
| Training | 2,031 | 2,115 |
| Holdout | 2,960 | 2,960 |

These values are rounded to illustrate scale. The script prints numerical brackets. Event 20 limits both holdout cases. The two thresholds are only about 0.26 m³ apart because selective admission offers little advantage on that window. Other events have substantially different limits. For example, the two requirements in event 22 are about 1,536 m³ and 2,196 m³.

There is a separate inlet limit. Even an unbounded tank cannot admit 70% of the load of events 18, 20 or 21. The measured-flow ceiling in event 20 is 59.43%. With flows scaled up 25% at unchanged concentration it falls to 48.72%. Storage alone cannot meet even the 50% test in that scenario. Check whether a larger diversion would change upstream conditions before examining alternative inlets.

For a different operating constraint, suppose the 1,000 m³ tank has to empty within one hour after each window ends. With no further inflow and continuous pumping at 0.10 m³/s, the last in-window inventory must be at most 360 m³. Constraining the ideal schedule this way reduces the maximum admitted COD from 7,595.09 to 5,058.07 kg over the ten later windows. The passive and fitted schedules above have no such terminal requirement, so their totals cannot serve as feasible benchmarks for this deadline.

[Berlin's adaptation assessment](https://www.berlin.de/sen/uvk/_assets/klimaschutz/publikationen/adapting_to_the_impacts_of_climate_change_in_berlin.pdf#page=16) identifies combined sewer overload during heavy rainfall as a concern. Multiplying the measured overflow by 1.25 is an imposed stress test. There is no conversion here from an emissions scenario or rainfall intensity to a local sewer hydrograph. [Sandoval et al.](https://kompetenz-wasser.de/en/forschung/publikationen/612) discuss how rainfall characteristics and antecedent dry periods relate differently to Berlin overflow flow, concentration and load. A climate assessment would need joint event and dry-period scenarios, runoff and sewer hydraulics, and assumptions about future pollution sources.

## Verification

The four [offline checks](tests/) include

* analytical mixing with constant, increasing, decreasing and zero storage, subdivision into 1,000 equal substeps per block, direct transfer, pump outage, near-emptying and invalid schedules,
* enumeration of feasible integer admission histories in 1,400 small networks with variable pump rates, initial contents, signed rewards and terminal constraints,
* delayed and missing readings, separation of sensor and accounting data, training weights, binding volume floors and uncertain concentration comparisons,
* all 102,400 interval corners across 200 nine-block examples, including zero lower loads.

For integer data the scheduling optimum can be attained by integer volumes because the balance and capacity formulation is a network flow with integral bounds. The example also checks fractional cases against continuous optimization.

The [independent Python calculation](examples/berlin.py) verifies 2,124 numerical values plus sizing brackets, terminal limits and schedule feasibility. It recomputes the candidate grid and single-event deletions using free space rather than stored volume. It integrates the mixed mass equation numerically using SciPy DOP853 for wet blocks, and checks dry, filling and emptying limits separately. The linear programs use HiGHS with these variables for each minute $i$.

| Variable | Bound |
|---|---|
| Admission $x_i$ | Between zero and inlet-eligible flow volume |
| Pumped volume $y_i$ | Between zero and transfer capacity |
| Final storage $s_i$ | Between zero and tank capacity $B$, with an optional tighter terminal ceiling |

The constraint is $s_i=s_{i-1}+x_i-y_i$. Allowing unused pump capacity does not improve the admissible inflows. Pumping earlier can only free storage and the objective rewards admissions. Maximize admitted COD for a fixed tank. To verify the ideal sizing result, minimize $B$ subject to the COD target directly. A separate Brent root search checks passive sizing. For the relative uncertainty bounds, a linear-fractional transformation scales every concentration multiplier by the inverse incoming load and fixes scaled incoming load at one. This reference uses no ordering of marginal slopes.

The numerical comparisons use absolute tolerance $10^{-7}$ and relative tolerance $10^{-9}$. Sizing brackets have width at most 0.001 m³ and are checked against the independent solutions with 0.000001 m³ allowance. The public run was checked with NumPy 2.1.3 and SciPy 1.15.3. These tests establish consistency of the calculations on the given inputs. Field validation of a proposed controller would require synchronized independent measurements, testing of actual gates and pumps, and downstream treatment and river monitoring.
