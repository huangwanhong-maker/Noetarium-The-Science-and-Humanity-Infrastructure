# astronomy

*Status: draft. Field, height 2.* The positions and motions of the bodies of the sky, and later their physics.

## 1. Scope

| Module | Scope | Status |
|---|---|---|
| `ephemerides` | An evaluator for the JPL DE format (SPK); the bodies of the Solar System; osculating orbits; small bodies | draft (JavaScript: `spk.js`, `bodies.js`, `kepler.js`; C++: DAF files, SPK segments of types 2 and 3 summed to the common centre of target and observer, NAIF's binary PCK of type 2; held to JPL Horizons) |
| `positional` | Apparent places, the celestial sphere, rising, transit and setting; the Sun seen from the Earth | draft (JavaScript: `sky.js`, `sun.js`) |
| `rotation` | The IAU rotation models of the Sun, the Moon and the planets (Archinal et al. 2018) | draft (JavaScript: `rotation.js`; C++: the IAU models, and the Moon's principal-axes and mean-Earth frames of DE440 from NAIF's PCK and frame kernel, held to NAIF's worked example to 0.44 m) |
| `galaxies` | The supergalactic frame, tidal indices and groups of galaxies | draft (JavaScript: `galaxies.js`) |
| `transits` | Planets crossing their stars: the geometry and the light of a transit; a light curve read and flattened; the search for periodic dips whose events agree, held to nulls made from the star's own light; what a planet would not do (nine tests, each failure with its reason); and what the search misses, measured by planets put into the light | draft (C++: `geometry.hpp`, `light.hpp`, `light_curve.hpp`, `search.hpp`, `vetting.hpp`, `injection.hpp`; [ADR 0249](../../development/decisions/0249-planets-crossing-their-stars.md), proposed) |
| `astrometry` | Astrometric reduction of images | planned |
| later | Astrophysics and cosmology | planned |

## 2. Dependencies

- **Domains:** metrology (time scales and frames); geodesy (the observer's place).
- **Foundations:** physis (mechanics, gravitation and geometry); calx (numerical methods, random streams, threads); tyche (periodic boxes in uneven series, running trends, intervals for a proportion), and morphe beneath it.

## 3. Code

`js/index.js` exports `bodies.js`, `spk.js`, `kepler.js`, `rotation.js`, `sky.js`, `sun.js` and `galaxies.js`. Reading the ephemeris kernel is the domain's part; fetching it is the application's.

The checks, against JPL Horizons, Meeus, Tully (2015) and Karachentsev et al. (2013), are run by:

```
node domains/astronomy/tests/run-tests.mjs
```

The ephemeris checks need DE440s (`python data/acquisition/fetch.py jpl-de440s`), and those of the galaxies their catalogues (`tully-2mass-groups`, `ungc`). The reference values are in `tests/fixtures/`, fetched again by `fetch_horizons.py`, `fetch_orientation.py` and `fetch_subsolar.py`.

The C++ (header-only, targets `astronomy::ephemerides`, `astronomy::rotation`, [ADR 0049](../../development/decisions/0049-the-spacetime-of-the-earth-and-the-moon.md), and `astronomy::transits`) runs in the same suite, against Horizons' states and orientations (`tests/fixtures/horizons.txt`, `orientation.txt`, made by `tests/cpp_fixtures.py`) and NAIF's example of the Moon's frames; the Moon's checks need NAIF's kernels (`python data/acquisition/fetch.py naif-lunar-frames`).

`transits` has 81 checks in four programs: the light lost against quadrature in thirty digits and the durations against closed forms and Kepler-10 b; the flattening on an artificial star whose spots, jumps, pauses and noise are known; the search and every test on stars made to pass it, to fail it or to leave it unasked, a swinging star with a planet and without among them; and the planets put in, near their periods and blind. Those on Kepler-10's own light need it (`python data/products/light_curves.py 11904151`, about 1 MB).

## 4. Notes

- [Relations between galaxies: supergalactic frame, tidal index, Hubble flow](theory/galaxy-relations.md)
- [The subsolar point, the terminator and twilight](theory/subsolar-point-and-twilight.md)
- [Planets crossing their stars](theory/transits.md)

## 5. Open Questions

- The Sun is computed twice: from DE440 in `sky.js`, and by the Astronomical Almanac's low-precision theory in `sun.js`, which needs no ephemeris file. `sun.js` also keeps its own sidereal time, where `sky.js` uses metrology's. One position of the Sun, at a declared accuracy, should serve both.
- Transits: the star's image followed during a dip, from the target pixel files, which would refuse an eclipse of a fainter star beside the one looked at; the transit's model fitted, with its limb darkening and eccentricity, and the dip's shape judged by it; TESS's light curves; transits that come early and late.

## 6. Used By

the navigation bridge (its catalogue of frames); climate (orbital forcing, planned) and tides (planned); the Celestial Atlas, the Earth Atlas and Cosmopoiesis.
