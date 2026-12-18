# Did upland forest area change between 2011 and 2016?

The mapped labels in this USGS sample imply a net decrease of about
4,012 km² after expansion to the assessment frame. The primary reference
labels imply a larger decrease of **35,061 km²** with a design standard
error of **14,062 km²**. Both estimates use exactly the same pixels.
Choosing among the recorded alternatives can reverse the sign of the
reference estimate.

This is a two-date land-cover account for one release. Forest here means
NLCD Level I class 40, which includes deciduous, evergreen and mixed
upland forest. Woody wetlands belong to a separate category. The endpoints
cannot establish permanent deforestation, cause, biomass change or the
timing of a disturbance. A temporarily cleared stand may regrow.

## Run the assessment

From the repository root, with CMake, a C++20 compiler, Python 3, curl and
the Python packages NumPy, SciPy and pyshp available, run

```sh
b=build/earth-next/forest-change
src=domains/geography/map_audit
mkdir -p "$b/tmp"
export TMPDIR="$PWD/$b/tmp" PYTHONDONTWRITEBYTECODE=1
cmake -S "$src" -B "$b/gcc" -DCMAKE_BUILD_TYPE=Release -DGEOGRAPHY_CHECKS=ON
cmake --build "$b/gcc" --target check_geography_map_audit example_geography_nlcd
ctest --test-dir "$b/gcc" --output-on-failure
python3 "$src/examples/check_nlcd.py" --binary "$b/gcc/example_geography_nlcd" \
  --cache "$b" --fetch
```

Only `--fetch` requests a download. Omit it to repeat the analysis offline
with the cached `NLCD2016RefData.zip`. The C++ tests always run offline.
The [Python reader and numerical checks](examples/check_nlcd.py) verify the
archive SHA-256 before reading its DBF in memory. The expected digest is
`d8fef70312928e0b993bf9ca50b585943532035ac170c97e0ca35fa838c03599`.
The [C++ example](examples/nlcd.cpp) receives the frame counts and one row
per pixel on standard input. The comparison was tested with NumPy 2.1.3,
SciPy 1.15.3 and pyshp 3.0.2.post1.

## Frame, response and data checks

The source is the US Geological Survey's 2023 release of the
[NLCD 2016 accuracy assessment points](https://doi.org/10.5066/P96HHBIE)
for the conterminous United States. The [USGS catalog entry](https://data.usgs.gov/datacatalog/data/USGS%3A6553bd41d34ee4b6e05c3fe5)
and [Wickham et al. (2021)](https://doi.org/10.1016/j.rse.2021.112357)
describe the sampling and response designs. The maps for both nominal years
come from the **2016** release. A 2011 map taken from a different release
would change the comparison.

* There are 4,629 distinct locations in 21 map-based strata. Fifteen
  strata represent stable categories and six address change, including
  changes outside the targeted themes. For example, forest becoming urban
  goes into the urban gain stratum. Restricting forest loss calculations
  to the forest loss stratum would miss some transitions by design.
* The frame has 8,658,519,089 pixels of 30 m × 30 m or 7,792,667.1801 km².
  It excludes coastal water and the Great Lakes. There was no separate
  stable perennial ice/snow stratum. We use the published assessment frame.
* For each `Strata` value, recover the population by rounding the sum of
  `Weight` and verify both the implied inverse inclusion probability and
  its reciprocal against every `Weight` and `IncProb`. Several stratum
  sizes differ from the printed Table 3. For example, the weights for
  stratum 16 imply 146,896,579 pixels, compared with 146,679,429 printed.
  The weighted reconstruction matches the published grand total, and the
  assessment below reproduces independent published accuracy results.
* Use `LC2011L1` and `LC2016L1` for the map, `Lpri11L1` and `Lpri16L1` for
  the primary reference, and `Lalt11L1` and `Lalt16L1` for the alternate.
  As in section 2.3 of the paper, keep the two dates paired within the same
  interpretation. No cross-pairing is used.
* Four alternate 2016 Level I entries contain codes 52 (three pixels) or
  81 (one pixel). Assign them to their parent classes 50 and 80. Primary
  Level I entries already belong to the expected legend. Deriving them
  anew by grouping the supplied Level II codes instead would change five
  primary entries in 2011 and four in 2016. Two of these would change
  forest membership in 2011. The resulting net estimate is −34,815 km².
  We retain the released Level I entries as the main analysis.

## Replicate the published accuracy first

For a binary event of **any** Level I class change, the unweighted share
of changed reference pixels in the sample is 13.8475%. Applying the design
weights gives **3.0380%** with SE 0.2815 percentage points. The sample
deliberately represents some rare change categories at higher rates.

| Map event | No change in primary reference | Change in primary reference |
|---|---:|---:|
| No change | 94.7579% | 1.5975% |
| Change | 2.2041% | 1.4405% |

Each cell measures a percentage of the whole frame. Mapped change covers
3.6446%. The two off-diagonal cells represent different disagreements,
so their difference estimates the map's area bias. Mapped change exceeds
primary-reference change by 47,271 km² with SE 22,033 km².

The script checks all four cells, the change share SE, and the three
accuracy measures and their SEs against the rounded results in Table 10.
It also checks Table 6 for eight-class primary agreement on each date
(78.8% in 2011, 79.0% in 2016, both with SE 0.8 percentage points).

| Binary event | Overall agreement | User's accuracy | Producer's accuracy |
|---|---:|---:|---:|
| Any Level I change | 96.20 (0.28) | 39.52 (1.54) | 47.42 (4.42) |
| Forest loss | 99.26 (0.14) | 66.28 (2.97) | 55.74 (7.58) |
| Forest gain | 99.03 (0.11) | 25.40 (2.77) | 35.86 (7.36) |

Values are percentages with SE in percentage points. For forest gain,
only about one in four mapped gains agrees with a primary reference gain.
Most pixels are outside the gain class, which explains the high overall
agreement. The second and third rows here use the simple class-40 event
definitions above. A protocol that accepts either reference label when
judging each map prediction answers a different question.

## Preserve the paired changes

| Upland forest quantity | Primary reference area (km²) | Sampling SE (km²) |
|---|---:|---:|
| Opening | 2,274,227 | 40,173 |
| Closing | 2,239,166 | 40,686 |
| Gain | 44,659 | 8,797 |
| Loss | 79,720 | 10,904 |
| Gross change | 124,380 | 13,959 |
| Net change | −35,061 | 14,062 |

Estimates are rounded individually. The estimated covariance of gain and
loss is −726,288 km⁴. It enters gross and net variances with opposite signs.
Subtracting independently sampled opening and closing estimates would lose
much of the precision available from the same pixels observed twice.

A few gains carry substantial weight. In stratum 10, mapped as stable
shrubland, **two gains in 395 pixels** account for 46.5% of the design
variance of gain. Twelve strata have zero sampled gains. Their empirical
variance contribution is zero even though the population may contain
gains. A conservative 95% interval from simultaneous hypergeometric bounds
for primary gain is 15,745 to 300,457 km². Admitting both interpretations
widens this to 4,655 to 380,708 km² if the candidate sets cover the truth.
The wide bounds reflect both sparse evidence and the conservative
allocation of error probability over 21 strata. They suggest a reason to
seek more independent evidence in large mapped stable strata.

## Reference uncertainty and a review exercise

These are three separate analyses, each with different assumptions.

* **Sensitivity.** Allow either recorded interpretation at each sampled
  location. The sharp range for expanded net forest change on this fixed
  sample is **−82,031 to +43,616 km²**. This range has no probability
  attached. Each endpoint represents an extreme assignment across pixels.
  It establishes that the sign depends on the chosen interpretations.
* **Probability scenario.** Give each primary pair weight 0.75 and its
  alternate weight 0.25. Under the independent label model the result is
  −27,134 km² with model and sampling uncertainty equivalent to a standard
  error of 12,248 km². These probabilities are illustrative. We have no
  calibration that turns the interpreters' confidence into probabilities,
  and a common interpretation bias could affect many pixels at once.
* **Simulated random review.** Treat the map as a cheap measurement and
  retain the primary reference on a random subset of size
  $\lfloor n_h/2\rfloor$ in each stratum. NumPy's `default_rng(491021)`
  retains 2,308 primary interpretations. The corrected net estimate is
  −25,518 km². First-phase and review SEs are 13,177 and 13,215 km², giving
  a combined SE of 18,662 km² by adding variances. This exercise simulates
  a smaller reference budget. No additional observations were collected.

The [method guide](README.md) gives the formulas and assumptions. For a
comparison involving multiple disturbance maps, see the [2026 evaluation of
operational satellite products for Brazilian primary forests](https://doi.org/10.3389/frsen.2026.1818592).
Transferring an assessment requires the same disturbance definition,
spatial support, time window and reference protocol.

## Independent verification

The Python calculation forms indicator arrays, computes within-stratum
covariances with NumPy and compares the full C++ area and covariance
estimates, contrasts, ratios, diagnostics and uncertainty ranges. For
integer confidence limits it inverts SciPy hypergeometric survival
probabilities and verifies each boundary with exact sums of integer
binomial products. The latter matters because the floating-point inversion
alone differed by up to two pixels in this large frame during testing.

The [offline tests](tests/check_map_audit.cpp) additionally enumerate
all 30 nested review samples in a five-pixel population and all 16 possible
latent truths over six samples in a four-pixel probability model. They
compare the reported mean variance with the actual mean squared error and
check conservative coverage for every population and sample size through
16 pixels.
