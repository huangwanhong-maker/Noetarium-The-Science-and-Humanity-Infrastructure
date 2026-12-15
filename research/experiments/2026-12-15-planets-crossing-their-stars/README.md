# Planets Crossing Their Stars: Sixty-Five Stars Searched Without Being Told

- **Status:** draft (2026-12-15), awaiting the user's review; nothing here is committed.
- **Activity:** research, and use: the astronomy domain's `transits` on real light.
- **Decision:** [ADR 0249](../../../development/decisions/0249-planets-crossing-their-stars.md) (proposed), with tyche's [decision 0039](../../../foundations/tyche/development/decisions/0039-periodic-boxes-and-trends-that-leave-them.md) (proposed).
- **Theory:** [domains/astronomy/theory/transits.md](../../../domains/astronomy/theory/transits.md).
- **Figures:** [gallery.md](gallery.md), and the gallery's [§62](../../../docs/gallery.md#62-planets-crossing-their-stars).

## 1. Question

Does a search for planets, written here from the literature and tuned on six stars, find in stars it has never seen the planets others have confirmed there, refuse what is not a planet, and stay silent where nothing is known? And how small a planet would it miss?

## 2. Material

- **Light.** Kepler's long-cadence light curves (Data Release 25), one reading every 29.4 minutes over up to four years. They are fetched star by star from MAST by [`data/products/light_curves.py`](../../../data/products/light_curves.py), each checked against its checksums and kept as four columns: 71 stars, 91 MB, in the data library's cache.
- **What is known of each star.** The classes of the stars, and the periods held against, are the NASA Exoplanet Archive's tables `cumulative` and `q1_q17_dr25_stellar`, read on 15 December 2026.
- **The code.** The astronomy domain's `transits`, on tyche's `time_series`; uncommitted, its version to be named at the commit. The program [`transits.cpp`](transits.cpp) is built by `science.engines`, and each file of results keeps the digest of the sources it was built from.

## 3. Method

### 3.1 Made on Six Stars, Tried on Others

**The method was fixed first.** It was made on six stars: Kepler-10, Kepler-62, HAT-P-7, Kepler-452, an eclipsing pair and a pulsator. They are in no count of §4.2 to §4.4.

**The stars were then chosen by a rule** ([`targets.py`](targets.py)), written before any of them was looked at. Within each class, the stars are put in the order of the SHA-256 of the star's number; the first ten are taken, or five.

| Class | What the archive says | Among |
|---|---|---|
| Planets | Every object of interest confirmed or a candidate, one confirmed with a period of 0.5 to 60 days | 1,752 |
| Pairs | One object, a false positive, flagged as another star's eclipse alone | 1,234 |
| Beside | One object, a false positive, flagged alone as an eclipse of a star beside it | 450 |
| Empty | No object of interest, twelve quarters or more, the number ending in 26 | 1,613 |

Each star was searched at every period from half a day to sixty. Its threshold was set by ten shuffled copies of its own light and one inverted copy, searched the same way, and every dip found was put to the nine tests.

**A dip is an object's** when its period is the object's, or a ratio of small whole numbers of it. It must be so near that over the record the two part by less than half a transit.

### 3.2 Three Trials

The method was tried three times. Each trial ran once, with the program as it then stood, and its file is kept as it came. Between trials the program was changed only where a trial had shown a fault. Each change was then tried on stars it had not seen.

| Trial | Stars | Program | File |
|---|---|---|---|
| First | 10 planets, 10 pairs, 5 beside, 10 empty | as made on the six stars | [`results/first.json`](results/first.json) |
| Second | the next 10 pairs | a dip whose tests against swings could not be asked is undecided | [`results/second.json`](results/second.json) |
| Third | the next 10 planets and 10 pairs, then the 3 stars that had shown faults | a swing refused is put back when later dips are judged | [`results/third.json`](results/third.json) |

Pairs were taken again because the faults were shown on pairs. Planets were taken again because the second change costs planets before swinging stars something, and a fresh sample says what.

### 3.3 What Is Missed

What is missed was measured on Kepler-10's own light, with the program of the third trial. Fifty artificial planets were put into each of 24 cells of period and radius, at any phase and any height across the disc, and looked for near their periods. Twenty-four of them were looked for again over every period, to hold the shortcut to the search it stands for.

```
python3 research/experiments/2026-12-15-planets-crossing-their-stars/targets.py            # the choice (needs the archive)
python3 research/experiments/2026-12-15-planets-crossing-their-stars/targets.py --fetch    # the light curves
python3 research/experiments/2026-12-15-planets-crossing-their-stars/run.py                # results/
python3 research/experiments/2026-12-15-planets-crossing-their-stars/figures.py            # the figures
```

The answers do not depend on the number of threads, and the shuffles are seeded. A trial's file is not made again by a later program; to search its stars with the program as it is now, move the file away. After the third trial, the far planets and the missed planets were run, a comment in `vetting.hpp` was corrected. The program built before and after is the same to the byte (SHA-256 `34bfb577…eee693`), so those three files carry the new digest of the sources.

## 4. Results

### 4.1 The Stars It Was Made On

Searched to the ends of their records ([`results/long.json`](results/long.json)):

| Star | Found, every one a candidate | Published |
|---|---|---|
| Kepler-10 | 0.837491 d (1.5 R⊕, S\* 118.6); 45.2942 d (2.4 R⊕, 86.2) | b 0.8374907 d, 1.47 R⊕; c 45.294301 d, 2.35 R⊕ |
| Kepler-62, to 300 d | 5.7149, 12.4419, 18.1641, 122.3863 and 267.2875 d (S\* 57.7, 9.1, 75.2, 32.2, 13.4) | b to f |
| Kepler-452, to 400 d | 384.8362 d (1.1 R⊕, S\* 8.8) | b 384.843 d |

Nothing else was found on these stars. Kepler-452 b crossed its star four times in the record and is found by its strength among some 236,000 periods. These stars were used while the method was made, so this shows only that what was made works where it was made.

### 4.2 The First Trial

Thirty-five stars, 68 minutes in all.

| Class | Stars | Objects | Found | Passed as planets | Refused | Other dips passed |
|---|---|---|---|---|---|---|
| Planets | 10 | 15 | 15 | 15 | 0 | none |
| Pairs | 10 | 10 | 8 (one at twice its period) | 0 | 8 | one, wrongly |
| Beside | 5 | 5 | 5 | 4 | 1 | none |
| Empty | 10 | 0 | | | | none |

Notes on the counts:

- **Planets.** Every object the archive lists on the planets' stars was found, at its period, with no other dip passed. One of the fifteen is only a candidate in the archive (KOI-2439.02, 7.5018 d, found at S\* 7.2, just above the threshold). The radii found are the archive's to a median ratio of 1.03, from 0.77 to 1.12. The periods differ from the archive's by less than 0.27 hours over the record.
- **Pairs.** Each object that was found was refused, most for a second eclipse a planet's reflected light could not give, the rest for their size or for odd and even eclipses that differ. Two were not found. Each stands on a star whose light swings so much that the search spent its signals on the swing, and each swing was refused for it.
- **Beside.** These are eclipses of a fainter star beside the one looked at. Four of the five pass, as the module says they will: the mission refused them by watching the star's image move during the dip, which needs the pixels.
- **Empty.** Five of the ten showed dips, fourteen in all. Every one was refused, for the star's own swinging or as an echo of a dip so refused, and nothing passed.

**One dip passed wrongly.** On KIC 2711114, a pair at 1.4294 d whose light also swings, a dip of 141 ppm at 0.7126 d (S\* 13.5, 1.8 R⊕) passed every test that was asked. But two that would have refused it were not asked. The dip and the mask about it filled half its period, leaving no phase to compare it with, so neither the star's swinging nor a second dip could be looked for. And the star's signals had taken two thirds of its light, so its own noise had never been measured, and the threshold was the mission's 7.1 alone. The program then let what was not asked count as passed.

### 4.3 The Second Trial

**The first change.** A signal is *undecided*, not a candidate, when a test that tells a dip from the star's own swings could not be asked: fewer than three events, no phase left to compare it with, or a star whose own noise was never measured. Ten more pairs were tried, 18 minutes in all.

| Class | Stars | Objects | Found | Passed | Refused | Undecided | Other dips passed |
|---|---|---|---|---|---|---|---|
| Pairs | 10 | 10 | 10 | 0 | 9 | 1 | on two stars, wrongly |

The change did its work at once. On KIC 3122985 the pair's own eclipse at 0.9935 d is left undecided for want of the star's noise. The first program would have passed it.

**It showed a second fault.** KIC 5450814 and KIC 7287391 are small stars, half the Sun's size, whose light swings at 6.61 and 4.94 days as turning spots would make it. On both, the swing came apart in the search:
- Its trough was found and refused for swinging, then set aside.
- The next parts of it were found at the same period and refused as its echoes.
- Then parts at periods a thousandth off were found, since spots drift. With the swing's other parts set aside, these no longer looked like a swing, and three passed: 6.6132 and 6.6069 d on the first star, 4.9443 d on the second, at 3.4 to 6.1 R⊕.

### 4.4 The Third Trial

**The second change.** A signal refused for swinging, and its echoes, are put back into the light when a later dip is compared with the rest of its phase, and the later dip is measured there too. The checks hold it on an artificial swinging star. There the swing comes apart in eight pieces, three of which would pass if each were judged without the others. The new rule refuses all eight, and a planet before the same star still passes. Ten more stars with planets, ten more pairs and the three stars that had shown the faults were then tried, 36 minutes in all.

| Class | Stars | Objects | Found | Passed as planets | Refused | Other dips passed |
|---|---|---|---|---|---|---|
| Planets | 10 | 15 | 14 | 14 | 0 | none |
| Pairs | 10 | 10 | 10 | 2 | 8 | none |
| The three that had shown faults | 3 | | | | | none |

Notes on the counts:

- **Planets.** Every confirmed planet in range was found and passed: fourteen, the two weakest KOI-392.02 at 12.6108 d (S\* 8.6) and KOI-2674.02 at 11.1727 d (S\* 9.3). The one missed is a candidate the archive has not confirmed, KOI-649.02. It is 0.92 R⊕ and 36.7 ppm deep, and was not found.
- **Faults.** On the three stars that had shown them, every piece of the swings is now refused, and KIC 2711114's dip is undecided.
- **Pairs.** Two passed as planets: KOI-1664.01 (44.6390 d, 28,862 ppm) and KOI-130.01 (34.1935 d, 12,384 ppm), at 19.2 and 21.7 R⊕ with the stars' radii as Kepler's catalogue of stars gives them. Each shows one eclipse a period and no second one, and passes every test there is. Two things tell against them, and neither is a test here:
  - **Their size:** 19 and 22 R⊕ by the radii here, where Jupiter is 11.2, larger than any planet known at such periods, though within the catalogue's limit of 30 that the size test follows. The archive's own radius for the first, from a larger radius for its star, is 50 R⊕.
  - **Their events disagree:** Birge's ratio, by which their depths scatter beyond their errors, is 4.2 and 6.6, where a planet's events agree. With a strength in the hundreds, the strength alone does not show it.

  A test on that scatter, or on the eclipse's shape, which is pointed where a planet's transit is flat, would be the next change. It is not made here, since no trial after this one would hold it to stars unseen.

### 4.5 What Is Missed

On Kepler-10's own light ([`results/complete.json`](results/complete.json), 11 minutes), the share of artificial planets found, of fifty in each cell:

| Radius (R⊕) \ period (d) | 0.5–1.5 | 1.5–5 | 5–15 | 15–50 |
|---|---|---|---|---|
| 2.8–4 | 100% | 100% | 100% | 100% |
| 2–2.8 | 100% | 100% | 100% | 100% |
| 1.4–2 | 100% | 100% | 98% | 98% |
| 1–1.4 | 100% | 98% | 96% | 88% |
| 0.7–1 | 98% | 90% | 96% | 70% |
| 0.5–0.7 | 94% | 94% | 58% | 14% |

Some notes on these shares:

- **What is missed.** Of 1,200 planets, 1,096 were found. Every one missed fell below the threshold. All but one of the 104 are smaller than the Earth or only graze the disc (an impact parameter above 0.9); the one is 1.02 R⊕ at 40.8 d, crossing near the edge.
- **Found but not kept.** Two were found and not kept. Each was refused as an echo of Kepler-10 b, whose period is a quarter or a half of theirs.
- **The shortcut.** It agrees with the full search on 23 of the 24 planets held to it. The one where they differ, 0.89 R⊕ at 25.37 d, the full search found at twice its period, where the shortcut does not look. So the shares above count as found some planets that a search over every period finds only at a multiple of their period.
- **Its star.** Kepler-10 is bright and quiet. On fainter stars, or stars that swing, the same planets are harder to find, and the second change costs planets before swinging stars something more. That cost is not measured here.

### 4.6 Time and Space

A star takes from under a second to six minutes on this machine, its eleven nulls included; the median was a minute and three quarters. Most of the time goes to the search for short periods, where the grid is densest. The 71 light curves take 91 MB. All the results take 1.2 MB, and the four figures 0.7 MB.

## 5. Caveats

- **The stars are few.** Thirty-five, ten and twenty-three: rates of a few in ten are measured to a few in ten. The planets found are the bright and the clear, since the planets' class takes stars whose planets the archive confirmed, mostly found by this kind of search.
- **A candidate is not a planet.** Of the 39 dips passed as candidates in the three trials, 29 are planets the archive confirms or lists as candidates. Six are its false positives: four beside, two pairs. Four are parts of swings, which the changes after them refuse.
- **The method changed twice on seeing results.** Each change was then tried on stars unseen, and each trial's file is the program as it then stood. The third trial is the program as it is now; no trial after it holds its last faults.
- **What the archive says is not the truth.** Its dispositions rest on more than the light, the pixels above all.

## 6. Files

| File | What |
|---|---|
| [`targets.py`](targets.py), [`targets.json`](targets.json) | The rule, and the stars it chose |
| [`transits.cpp`](transits.cpp) | The program: search, completeness and a light curve flattened, as JSON |
| [`run.py`](run.py) | The trials, the far planets, the missed planets, the summary |
| [`results/`](results/) | `first.json`, `second.json`, `third.json`, `long.json`, `complete.json`, `summary.json` |
| [`figures.py`](figures.py), [`gallery.md`](gallery.md) | The four figures and their captions |
