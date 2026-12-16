# 0254. Astrodynamics: Orbits Designed, Flown, Met and Found

- **Status:** Proposed, awaiting the user's review (2026-12-17).
- **Date:** 2026-12-17
- **Decided by:** the user asked, "Could us implement all astrodynamics and related algorithms?" Claude chose what "all" holds in a first pass, where each part belongs, and the references it is held to.
- **Relates to:**
  - [ADR 0026](0026-domains-as-libraries.md) and the principle of reuse before writing (CLAUDE.md §2.1): general laws to the foundations, named bodies to a domain;
  - [ADR 0049](0049-the-spacetime-of-the-earth-and-the-moon.md): the frames, SGP4 and the ephemeris that this stands on;
  - calx's decision [0024](https://github.com/huangwanhong-maker/calx/blob/main/development/decisions/0024-the-methods-beneath-astrodynamics.md), physis's [0034](https://github.com/huangwanhong-maker/physis/blob/main/development/decisions/0034-the-mechanics-of-flight-in-space.md) and tyche's [0040](https://github.com/huangwanhong-maker/tyche/blob/main/development/decisions/0040-assimilation-begun-and-a-normal-point-in-a-disc.md), all proposed.

## 1. Context

The infrastructure could say where a body of the Solar System or a catalogued satellite is. It could not design an orbit, send anything anywhere, tell whether two objects will meet, or find an orbit from what a station measures. physis had Kepler's motion and its elements; navigation had frames, SGP4 and the attitude of vehicles.

## 2. Decision

### 2.1 Foundations First

| Library | Its decision | Content |
|---|---|---|
| calx | 0024 | DOP853 with dense output and events; systems of equations with steps of least norm, and least squares; Riccati's equations; second-order cone programs |
| physis | 0034 | the flow of a field with its derivative; transfers, encounters, relative motion, first orbits, low thrust, the restricted three-body problem with its families and manifolds, perturbations, regularisation and entry; several bodies, harmonics and polyhedra, post-Newtonian and secular motion; `control` begun: regulators, attitude, guidance |
| tyche | 0040 | `assimilation` begun: filters, the smoother, particles, the batch solution; a normal point in a disc |

### 2.2 The Navigation Bridge

It holds frames, time and the ephemeris already, so the modules that need named bodies are its own.

| Module | Content |
|---|---|
| `satellites` | **design**: sun-synchronous, repeating and frozen orbits, Walker's constellations, coverage and eclipses; **forces**: EGM96 to any degree, the Sun, the Moon, sunlight, relativity and air, about the Earth as it turns; **visibility**: passes, ground tracks, eclipses; **conjunctions**: close approaches, the probability of a collision and its greatest, the least impulse that avoids it; **tracking**: an orbit fitted to ranges, rates and angles |
| `interplanetary` | **transfers**: legs between planets on DE440, $C_3$ and the asymptote, porkchops, Tisserand's reading of flybys; **tours**: powered flybys or flybys with a manoeuvre in each leg, searched by heuresis's SHADE |
| `cislunar` | a field of the Sun, the Earth, the Moon and planets about any centre; the turning frame of two true primaries; the restricted problem's orbits carried into it by multiple shooting; a flight aimed at a place |

The bridge now declares tyche and heuresis beside calx and physis. The theory note is [`theory/astrodynamics.md`](../../domains/navigation/theory/astrodynamics.md).

### 2.3 Data

`icgem-egm96`: the coefficients of EGM96 to degree 360, from the International Centre for Global Earth Models. The code keeps them to degree 4, so that nothing needs the file to run.

## 3. Alternatives Considered

- **A domain of astrodynamics.** Rejected for now. Its laws name no body, and its bodies' places, frames and times are the bridge's already. The modules may be extracted if they grow.
- **Binding an existing library** (Orekit, GMAT, poliastro, SPICE's own routines). Rejected as the implementation, since fields, jets and ephemerides here are one system in C++; their published examples serve as references.
- **The benchmarks of ESA's GTOP as they are,** on their own ephemeris. Kept as a check only (§4.2).

## 4. Consequences

### 4.1 Checks

| Library | New checks | The whole suite |
|---|---|---|
| calx | 49 in 4 programs | 52 of 52 programs |
| physis | 257 in 14 | 125 of 125 programs |
| tyche | 22 in 2 | 75 of 75 programs |
| navigation | 77 in 3: `satellites` 37, `interplanetary` 26, `cislunar` 14 | 7 of 7 programs |

### 4.2 What It Shows

- **From the published dates alone,** patched conics on DE440 give Mars 2020's $C_3$ as 14.57 km²/s² (14.5 flown), New Horizons' speed at Pluto as 13.775 km/s (13.78), and Voyager 2's distances from Jupiter, Saturn and Uranus within 4%, 3% and 0.3%.
- **ESA's Cassini benchmark owes its record to its ephemeris.** Its best tour spends exactly two of Venus's years between two flybys of Venus. On such a leg the orbit's direction is that of the small gap by which the planet's place fails to close (the theory note's Proposition 2). GTOP's planets move by elements of date, whose equinox moves. On such elements the search here finds the published 4.9307 km/s; on DE440 the best found is 5.304 km/s.
- **The near-rectilinear halo orbit chosen for NASA's Gateway** is carried for 236 days among the true Earth, Moon and Sun with its gaps closed to 0.02 mm. Flown alone, the periodic orbit's own state leaves it after four turns.
- **A collision avoided:** in an invented close approach, an impulse of 7.5 mm/s one and a half revolutions before moves the miss to six deviations, and none a hundredth smaller does.

### 4.3 What Was Found While Building

- An orbit with Kepler's circular speed is not round about a flattened Earth: it falls 20 km each half revolution into denser air, and at 300 km decays 29% too fast. A check of drag caught it.
- Landsat's "705 km" is a nominal height. The design agrees with its published mean motion to 20 m in the semi-major axis.
- An orbit flown alone for long in a field of points can fall so near the Moon that an accurate integrator does not finish.
- Several reference numbers remembered by Claude were wrong, and each was settled by an independent computation.

### 4.4 What It Is Not

- **Not for flight.** The air's density does not know the Sun's activity; the solid and ocean tides are left out; nothing has been compared with a flight dynamics system's operational output.
- **Not "all".** Not built: finite-burn and low-thrust legs between planets; tours with deep manoeuvres searched; station-keeping; quasi-periodic orbits; resonant families named; satellite navigation signals; re-entry of tumbling debris; aerocapture's guidance; a catalogue screened all against all.

## 5. What Comes Next

1. A work in which an orbit or a transfer is designed, seen and flown: the Celestial Atlas, Cosmopoiesis, or a work of its own.
2. A density of the air that follows the Sun, and the tides, so that a real satellite's tracking can be fitted.
3. Low-thrust and deep-manoeuvre tours, with the resonant legs stated by their flybys.

## 6. Questions for the User

1. Do these modules stay in the navigation bridge, or does astrodynamics become a domain of its own?
2. Are the names `satellites`, `interplanetary` and `cislunar` right, and `control` and `assimilation` in the foundations?
3. Which of §5 comes first?
4. Should the finding about ESA's benchmark (§4.2) be written as a short note for others to read?
