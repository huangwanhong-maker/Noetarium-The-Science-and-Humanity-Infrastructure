# A one-minute transfer hold at Utrecht Centraal

Should an outbound train wait for people transferring from a late arrival? In a retrospective scenario for February 2025, a one-minute cap saved **136.86 passenger-minutes per morning** with 60 free boarding places and **cost 20.14** with 35. One day accounted for 3,771 of the 3,832 passenger-minutes saved in the first case. Moving the train clocks by half a minute erased that day's gain. These results show what needs measuring before a dispatch decision.

## Reproduce

Run from the repository root with CMake, C++20, Python 3.10+, NumPy and curl. The Python comparison downloads about 64 MB on first use. Cached archives must agree with the digests below. The CTest target runs offline.

```sh
work=build/earth-next/urban-next
mkdir -p "$work/tmp"
export TMPDIR="$PWD/$work/tmp" PYTHONDONTWRITEBYTECODE=1
cmake -S domains/urban-science -B "$work/guide" -DCMAKE_BUILD_TYPE=Release -DURBAN_SCIENCE_CHECKS=ON
cmake --build "$work/guide" --target check_urban_reliability example_urban_utrecht --parallel 2
ctest --test-dir "$work/guide" --output-on-failure -R '^check_urban_reliability$'
python3 domains/urban-science/reliability/examples/check_utrecht.py \
  --binary "$work/guide/example_urban_utrecht" --cache "$work/data"
```

The [Python adapter and reference](examples/check_utrecht.py) validate, subset and combine Dutch train service records. [The C++ program](examples/utrecht.cpp) reads daily service slots on standard input and returns clock diagnostics, queue measures, policy comparisons and resampling estimates. The archives stay in the cache.

## What was recorded

Source credit goes to **[Rijden de Treinen, Train Archive](https://www.rijdendetreinen.nl/en/open-data/train-archive)** under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The archive uses real-time NS service updates. The archive describes scheduled call times, delay in minutes and stop-level cancellations. The represented clocks here add the recorded delay to the schedule. Exact door-closing times and observed passenger transfers are unavailable in these fields.

| Monthly compressed CSV | SHA-256 |
|---|---|
| [January 2025](https://opendata.rijdendetreinen.nl/public/services/services-2025-01.csv.gz) | `665276d6b5169b65eea9f12751d0a99e878cb0c72ed1158a766421883d0a5fbf` |
| [February 2025](https://opendata.rijdendetreinen.nl/public/services/services-2025-02.csv.gz) | `f851a3e153f863f649f0fb0421ab550780c1fd5d152c4a3fafbd91da466bfb4e` |

The transformations are specific to these exports.

1. Select NS Intercity runs. Join the stops by `Service:RDT-ID` and check their order. For feeders take Gouda (GD) to Utrecht Centraal (UT) with scheduled UT arrival from 07:00 through 09:59. For receiving services take UT to Ede-Wageningen (ED) with scheduled UT departure from 06:00 through 11:59. Keep the stated service date and offset-aware elapsed time from midnight (UTC+01 throughout these two months).
2. Require an uncancelled departure from the first station **and** an uncancelled arrival at the second for an operated segment. Retain cancelled scheduled opportunities. The timetable is reconstructed from retrospective records, which can include service revisions and replacements.
3. Within each direction, collapse runs sharing a service date and scheduled UT minute into one opportunity. Every such slot has at most one distinct active combination of train number and UT clock. The script checks this before combining. This handles replacement IDs and seven repeated active outbound records. For another corridor, simultaneous trains could represent separate capacities.
4. Preserve all 59 dates. January 20 has scheduled outbound slots with no operated segment. February 22 and 23 have no listed outbound slot in this selection. Other trains, buses or diversions could serve those journeys. A missing slot in this slice says little about service on the rest of the network.

| Direction | Matched runs | Operated runs | Scheduled slots | Operated slots |
|---|---:|---:|---:|---:|
| From GD | 1,246 | 1,160 | 1,181 | 1,160 |
| To ED | 1,563 | 1,412 | 1,479 | 1,405 |

## Timing alone

Assume a four-minute transfer. Each operated feeder targets its first schedulable departure, including any that was subsequently cancelled. A transfer counts as made on the represented clocks when the group is ready by departure. Boarding capacity is ignored at this stage. As a sensitivity calculation, let both clocks vary independently over ±30 seconds. This interval is a modeling choice. The archive supplies no rounding-error distribution.

| Month | Operated feeders | With target | Target operated | Met | Certain within ±30 s | Possible within ±30 s |
|---|---:|---:|---:|---:|---:|---:|
| January | 609 | 609 | 582 | 563 | 553 | 568 |
| February | 551 | 530 | 498 | 476 | 467 | 483 |

Of the 530 February targets, 32 were cancelled and 22 were missed on the represented clocks. Another 21 operated feeders lacked a planned target. For the 530 with targets, the average of the individual lower and upper wait bounds using **any** eligible departure was 319.58 to 469.92 seconds. In January it was 736.26 to 872.71 seconds. Censoring occurs at noon. These are per-feeder envelopes, with no claim that the endpoints are jointly attainable.

## Passenger scenarios and chronological evaluation

The [model](README.md) starts each morning with an empty queue. It assumes 60, 120 and 60 local passengers uniformly over each of the hours starting at 07:00, 08:00 and 09:00. Each operated feeder adds 16 riders after the walk. A cancelled feeder adds none, so the cost of losing access upstream is outside this calculation. Include all local and transfer demand even on dates without a timetable target. Nobody abandons or chooses another route. Ignore walk time in the cost, which makes comparisons meaningful only **within** a scenario.

The candidate maximum holds are 0, 60, 120, 180 and 240 seconds. A hold can protect an intended cohort already at the interchange and able to finish walking within the cap. Protect up to 120 seconds of the original gap to each following train. Count queue time accrued to noon plus every added train-second weighted by an equivalent through load. No additional priority is given to transfers. This rule presumes known operating status and arrival reports, feasible holds and no downstream operational feedback.

Use January alone to minimize the worst extra cost against each scenario's best cap, over the three scenario rows below and any through weight between 50 and 200. The weight is a cost parameter, independent of available boarding places. The five January worst regrets are 2,946, 1,691, 3,236, 5,143 and 6,440 passenger-minutes. **Select 60 seconds** before reading any February service days in the C++ replay.

The table gives February changes per day in passenger-minutes, selected cap minus no added hold. Negative values favor holding. Loads, walks, capacity, access to service and background demand are scenarios. The exercise provides temporal evaluation on observed calendars. It cannot identify the causal effect of an unobserved intervention.

| Places | Walk | Through 50 | Through 100 | Through 200 | Still waiting at noon across 28 dates, both policies |
|---:|---:|---:|---:|---:|---:|
| 60 | 4 min | −149.36 | −136.86 | −111.86 | 816 |
| 35 | 4 min | +7.64 | +20.14 | +45.14 | 968 |
| 60 | 6 min | −37.14 | −13.93 | +32.50 | 816 |

In the first row 14,720 of 15,536 modeled riders board by noon. The selected rule moves seven departures by one minute each. Aggregate queue time falls from 341,723 to 337,191 passenger-minutes, including a drop of 3,088 among transfers. The share waiting more than 15 minutes falls from 23.88% to 23.67%. Here the lower and upper fractions coincide because those still waiting have already reached the threshold. These figures describe the chosen service slice. The two dates without outbound slots contribute substantial censoring.

### How much depends on one disrupted morning?

At through weight 100 the first scenario improves on five days, ties on 22 and worsens on one. On February 14 an inbound scheduled for 07:12 has a reported delay of eight minutes. The group is ready at 07:24 for a represented 07:23 departure. Moving that departure opens places for the group and reduces the later backlog. Removing this date leaves an average change of **−2.26 passenger-minutes** on the other 27 dates.

As an additional stress test after selection, move all inbound timestamps 30 seconds earlier and all outbound timestamps 30 seconds later. Leave local arrivals fixed. The daily mean becomes −46.70. The opposite shift gives −7.77. In both cases the February 14 change becomes zero. These coherent shifts illustrate sensitivity within the timestamp envelope. They do not optimize policy cost over every admissible clock.

The paired circular bootstrap uses 30,000 draws with seed 2025 and a 95% percentile interval for the 28 February daily changes. All weekly resamples can also be enumerated. Each interval spans zero.

| Block length in days | Exact conditional standard error | Lower percentile | Upper percentile |
|---:|---:|---:|---:|
| 1 | 132.38 | −413.36 | 9.11 |
| 3 | 127.37 | −410.21 | 8.14 |
| 7 | 117.28 | −408.04 | 6.21 |

These are descriptive resampling diagnostics for this short calendar. Four weeks, weekday patterns and a rare disrupted morning provide limited evidence for extrapolation. The intervals condition on the selected policy, schedule reconstruction and assumed passenger scenario. They exclude uncertainty about actual demand, remaining capacity and train operating constraints.

## Independent numerical checks

The Python comparison uses the same extracted records as C++. It checks the analysis, while data accuracy remains dependent on the archive and common extraction.

- For every date, scan the readiness range at half-second spacing and account for right limits. The pinned service clocks and the uncertainty endpoints are integer seconds. Compare transfer counts and first-service wait bounds.
- Reconstruct all 885 daily cases using a sorted list of one-person arrival intervals, with half-person intervals for the 112 additional clock-shift replays. The decision clocks, arrival rates and capacities ensure boarding cuts align with interval boundaries. Integrate at CDF knots independently of the C++ quantile search. Check ordinary cases for passenger mass, boarded mass, queue and transfer seconds, 90th percentile, upper-decile average, both tail bounds, vehicle seconds and delayed departures. Check shift cases for queue time, boarded mass and added vehicle time.
- Search all integer through weights from 50 to 200, including the two endpoints sufficient for the continuous worst regret. Confirm all witnesses and the chosen policy. Independently form circular shifts of the paired days and enumerate all $28^4=614{,}656$ weekly means. Check the mean, variance and ranks of the simulated percentiles against that distribution.
