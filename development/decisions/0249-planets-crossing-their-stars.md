# 0249. Planets Crossing Their Stars

- **Status:** Proposed, awaiting the user's review (2026-12-15).
- **Date:** 2026-12-15
- **Decided by:** the user asked to begin astronomy on a machine whose disk and computing are limited, "what we can implement now, and test". Claude measured the machine, tried several beginnings for size, and proposed the search for transiting planets; the user answered "yes! please begin." The choices recorded in §2 are Claude's.
- **Relates to:** [ADR 0026](0026-domains-as-libraries.md) (the domain), [ADR 0048](0048-the-inference-foundation-tyche.md) (tyche, whose decision [0039](https://github.com/huangwanhong-maker/tyche/blob/main/development/decisions/0039-periodic-boxes-and-trends-that-leave-them.md) holds the general method), [ADR 0012](0012-selectable-parameterised-datasets.md) (the data library).

## 1. Context

The astronomy domain knew where the bodies of the Solar System are, and nothing of the light of a star. The machine has about 46 GB free on the disk of the repository, eight threads, and no graphics card that could be relied on. That rules out surveys of images, which are measured in terabytes, and models trained on them.

A star's brightness over time is small: four years of Kepler's, a reading every 29.4 minutes, are about a megabyte. It is public. It holds planets that others have confirmed, so that a search can be tested against what is known. And the search is a piece of statistics that can be understood whole, where each false finding has a reason.

## 2. Decision

### 2.1 Foundations first

tyche's `time_series` gains the search for a periodic box in an uneven series and the running trends that leave short events standing (its decision 0039, proposed). Neither names a star.

### 2.2 The domain's module `transits`

C++, header-only, `astronomy::transits`:

| Header | Content |
|---|---|
| `geometry.hpp` | The star's density fixes the orbit's size at each period, and so how long a transit may last |
| `light.hpp` | The light a planet takes from a star darkened toward its limb, averaged over an exposure |
| `light_curve.hpp` | A light curve read, and flattened: flags, gaps, the star's slow course, its scatter, its correlated noise |
| `search.hpp` | The strongest periodic dip found, set aside, and the rest searched again, until what is left is what noise gives |
| `vetting.hpp` | Nine tests of what a planet would not do, after the last Kepler catalogue's (Thompson et al. 2018); each failure with its reason |
| `injection.hpp` | Planets put into the star's own light and looked for: what the search misses |

Its theory note is [`theory/transits.md`](../../domains/astronomy/theory/transits.md).

**A dip is ranked by its strength,** $S^* = S/q$, its depth over its error divided by how far its events disagree. A light curve holds accidents, and at a search's $10^5$ periods some train of boxes always meets one; ranked by $S$, accidents filled the list. A train that holds one accident has $S^* = 1$ however deep the accident is.

**Three thresholds are held together:** the mission's 7.1; what the star's own light reaches with its blocks shuffled; and the strongest periodic *rise*, since nothing that crosses a star brightens it.

**A candidate is all that is claimed.** One light curve cannot tell a planet from an eclipse of a fainter star beside the one looked at. The module says so, and the trial shows it. A dip is *undecided* where a test that tells it from the star's own swings could not be asked. A swing the search took apart is put back into the light when a later dip is judged. Both rules came from the trials (§2.4).

### 2.3 The data library

- `formats/fits.py` reads FITS 4.0, astronomy's format, which the library had planned: headers, images, binary tables, checksums.
- `products/light_curves.py` fetches a star's light curve from MAST by its number, verifies the checksums, keeps four columns as `noetarium.light-curve/1`, and keeps no FITS file. The registry names the service and its terms.

### 2.4 The trial

The method was made on six stars. Then it was fixed, and tried on thirty-five others chosen by a rule written down first: ten with planets, ten pairs of stars, five with a pair eclipsing beside them, ten with nothing known ([record](../../research/experiments/2026-12-15-planets-crossing-their-stars/README.md)). Where a trial showed a fault, the program was mended and tried again on stars it had not seen, chosen by the same rule. Each trial's results are kept as its program gave them.

- **The first trial** (35 stars):
  - **Planets:** all fifteen objects on the planets' stars were found at their periods and passed, with nothing else passed there.
  - **Pairs:** eight of the ten pairs were found, every one refused; the other two stood on stars whose light swings.
  - **Beside:** four of the five eclipses beside the star passed, as they must.
  - **Empty:** nothing passed on the stars with nothing known.
  - **One wrong pass:** a dip on a swinging pair, because two tests that would have refused it could not be asked and the program let them count as passed.
- **The second trial** (ten more pairs), with such dips undecided:
  - **The first fault, mended:** the change left undecided an eclipse the first program would have passed.
  - **A second fault:** on two small stars whose light swings with turning spots, the swing came apart in the search. Its parts at periods a thousandth off passed, three in all, once the first part had been set aside.
- **The third trial** (ten more planets' stars, ten more pairs, and the three stars that had shown faults), with refused swings put back:
  - **Planets:** all fourteen confirmed planets in range were found and passed; one unconfirmed candidate of 0.92 Earth radii was not found.
  - **The faults:** every part of the swings was refused.
  - **Pairs:** two of the ten passed. Each shows one eclipse a period, at 19 and 22 Earth radii, and passes every test the module has. Their events disagree, which no test reads yet.
- **What is missed,** on Kepler-10's own light: 1,096 of 1,200 artificial planets were found. Nearly every one missed is smaller than the Earth or only grazes the disc; at 0.5 to 0.7 Earth radii and 15 to 50 days, 14% are found.

## 3. Alternatives Considered

- **A classifier trained on the mission's labels** (Shallue and Vanderburg's and its successors). Not now. It learns to repeat the catalogue's judgements, needs the search before it, and gives no reason for a refusal. It can be added above this one, and this one's tests are what it would be compared with.
- **Supernovae, star clusters, gravitational waves.** Each is also within the machine's means: cosmology from some 1,550 supernovae (a few megabytes), a cluster's distance and age from Gaia, the first gravitational wave by matched filtering. Transits come first because their answer can be checked planet by planet. The others are proposed as next steps, not decided here.
- **`lightkurve`, `wotan` and `transitleastsquares`.** Good, and in Python. The search runs some twenty times for each star when its nulls are counted, and belongs in C++ with the rest of the domain; they remain references.
- **The pixels themselves** (target pixel files), which would show the star's image move when a neighbour is eclipsed. Deferred: ten times the data for each star, and a module of its own.
- **Astrology**, which the conversation that opened this request also raised, has a place here only as a subject of the history of ideas. It predicts nothing that this module could test.

## 4. Consequences

- The domain declares tyche, and morphe beneath it. Navigation, planetary science and climate stand above astronomy and are unaffected: navigation was built again, and its four checks pass.
- New checks: 81 in the domain, 59 in tyche, 27 in the data library, all passing. The domain's one earlier C++ check passes. The JavaScript suites and the script that checks the dependency rules need Node, which this machine lacks, and were not run.
- A star takes from under a second to six minutes on this machine, its eleven nulls included, a minute and three quarters at the median; most of it is the search for its shortest periods. The 71 light curves take 91 MB.

## 5. Not Built

The movement of the image during a dip; a fit of the transit's model, with the shape of the dip judged by it; a test on how far a dip's events disagree, by which the third trial's two passing pairs stand out; the cost of the rule on swings to planets before swinging stars, measured by planets put in; TESS's light curves; transits that come early and late; a catalogue of one's own over thousands of stars; a work that shows a star's light and its dips on a page.

## 6. Open for the User

1. Whether the module's name, `transits`, and the form `noetarium.light-curve/1` stay.
2. What comes next: supernovae, clusters or gravitational waves beside this, or the pixels and TESS above it.
3. Whether these dips deserve a place in a work: the Celestial Atlas, whose stars have names and places already, is the natural one.
4. Whether to mend what the third trial left: a test on the scatter of a dip's events, or on its shape. It would need a fourth trial on stars unseen.
