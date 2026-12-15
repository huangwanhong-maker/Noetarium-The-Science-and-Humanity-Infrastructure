# astronomy

*Status: draft. Field, height 2.* The positions and motions of the bodies of the sky, and their physics, begun with the surfaces of stars, what is left of them, and the shadows of black holes.

## 1. Scope

| Module | Scope | Status |
|---|---|---|
| `ephemerides` | An evaluator for the JPL DE format (SPK); the bodies of the Solar System; osculating orbits; small bodies | draft (JavaScript: `spk.js`, `bodies.js`, `kepler.js`; C++: DAF files, SPK segments of types 2 and 3 summed to the common centre of target and observer, NAIF's binary PCK of type 2; held to JPL Horizons) |
| `positional` | Apparent places, the celestial sphere, rising, transit and setting; the Sun seen from the Earth | draft (JavaScript: `sky.js`, `sun.js`) |
| `rotation` | The IAU rotation models of the Sun, the Moon and the planets (Archinal et al. 2018) | draft (JavaScript: `rotation.js`; C++: the IAU models, and the Moon's principal-axes and mean-Earth frames of DE440 from NAIF's PCK and frame kernel, held to NAIF's worked example to 0.44 m) |
| `galaxies` | The supergalactic frame, tidal indices and groups of galaxies | draft (JavaScript: `galaxies.js`) |
| `transits` | Planets crossing their stars: the geometry and the light of a transit; a light curve read and flattened; the search for periodic dips whose events agree, held to nulls made from the star's own light; what a planet would not do (nine tests, each failure with its reason); and what the search misses, measured by planets put into the light | draft (C++: `geometry.hpp`, `light.hpp`, `light_curve.hpp`, `search.hpp`, `vetting.hpp`, `injection.hpp`; [ADR 0249](../../development/decisions/0249-planets-crossing-their-stars.md), proposed) |
| `stars` | Stars: the grey surface of a star, its temperature and the darkening of its limb as a law that transits take; what is left of stars: white dwarfs of the degenerate electron gas, Newtonian and relativistic, with Chandrasekhar's mass and the heaviest relativistic one; neutron stars on Read et al.'s (2009) piecewise polytropes, all 34 fits of their Table III, with their heaviest stars, radii, redshifts and speeds of sound | draft (C++: `atmospheres.hpp`, `white_dwarfs.hpp`, `neutron_stars.hpp`, on physis's `radiation`, `thermodynamics` and `gravitation`; ADR 0251, proposed) |
| `black_holes` | The shadows of Kerr black holes on the sky: the angular gravitational radius, the shadow's diameter for any spin and inclination and its range (2√27 to 4(1 + √2) θ_g), and the two imaged holes, M87* and Sgr A*, against their rings | draft (C++: `shadows.hpp`, on physis's `gravitation`; ADR 0251, proposed) |
| `astrometry` | Astrometric reduction of images | planned |
| later | The rest of astrophysics, and cosmology | planned |

## 2. Dependencies

- **Domains:** metrology (time scales and frames); geodesy (the observer's place).
- **Foundations:** physis (mechanics, geometry; radiation's grey atmosphere, gravitation's equilibria and thermodynamics' cold matter for `stars`; gravitation's Kerr orbits for `black_holes`); calx (numerical methods, random streams, threads); tyche (periodic boxes in uneven series, running trends, intervals for a proportion), and morphe beneath it.

## 3. Code

`js/index.js` exports `bodies.js`, `spk.js`, `kepler.js`, `rotation.js`, `sky.js`, `sun.js` and `galaxies.js`. Reading the ephemeris kernel is the domain's part; fetching it is the application's.

The checks, against JPL Horizons, Meeus, Tully (2015) and Karachentsev et al. (2013), are run by:

```
node domains/astronomy/tests/run-tests.mjs
```

The ephemeris checks need DE440s (`python data/acquisition/fetch.py jpl-de440s`), and those of the galaxies their catalogues (`tully-2mass-groups`, `ungc`). The reference values are in `tests/fixtures/`, fetched again by `fetch_horizons.py`, `fetch_orientation.py` and `fetch_subsolar.py`.

The C++ (header-only, targets `astronomy::ephemerides`, `astronomy::rotation`, [ADR 0049](../../development/decisions/0049-the-spacetime-of-the-earth-and-the-moon.md), `astronomy::transits`, `astronomy::stars` and `astronomy::black_holes`) runs in the same suite, against Horizons' states and orientations (`tests/fixtures/horizons.txt`, `orientation.txt`, made by `tests/cpp_fixtures.py`) and NAIF's example of the Moon's frames; the Moon's checks need NAIF's kernels (`python data/acquisition/fetch.py naif-lunar-frames`).

`transits` has 81 checks in four programs: the light lost against quadrature in thirty digits and the durations against closed forms and Kepler-10 b; the flattening on an artificial star whose spots, jumps, pauses and noise are known; the search and every test on stars made to pass it, to fail it or to leave it unasked, a swinging star with a planet and without among them; and the planets put in, near their periods and blind. Those on Kepler-10's own light need it (`python data/products/light_curves.py 11904151`, about 1 MB).

`black_holes` has 11 checks, needing no data: the parsec, M87*'s θ_g against its paper's, the range of shadows against physis's, and both images' rings against the shadows of their stated masses and distances.

`stars` has 38 checks in three programs, needing no data. The grey surface: the Sun's from its nominal effective temperature; the limb's total light and a small planet's depth; a transit across a grey star, which the quadratic law fitted to its limb reproduces within 12 parts per million for a planet of a tenth of the star's radius, where Eddington's linear law is off by 105. White dwarfs: Chandrasekhar's mass against its closed form, the light stars' M R³ against the n = 3/2 polytrope's, the relativistic maximum and the inverse. Neutron stars: the 34 fits as Table III prints them (`stars/tests/fixtures/read2009-table3.txt`, copied from the paper's text); the crust's joins within what its printed digits allow; and every fit's heaviest star, its redshift and speed of sound, and its star of 1.4 M_☉, against the table.

## 4. Notes

- [Relations between galaxies: supergalactic frame, tidal index, Hubble flow](theory/galaxy-relations.md)
- [The subsolar point, the terminator and twilight](theory/subsolar-point-and-twilight.md)
- [Planets crossing their stars](theory/transits.md)
- [The grey surface of a star and its limb](theory/grey-atmospheres.md)
- [What is left of stars](theory/stars.md)
- [The shadows of black holes](theory/black-hole-shadows.md)

## 5. Open Questions

- The Sun is computed twice: from DE440 in `sky.js`, and by the Astronomical Almanac's low-precision theory in `sun.js`, which needs no ephemeris file. `sun.js` also keeps its own sidereal time, where `sky.js` uses metrology's. One position of the Sun, at a declared accuracy, should serve both.
- Transits: the star's image followed during a dip, from the target pixel files, which would refuse an eclipse of a fainter star beside the one looked at; the transit's model fitted, with its limb darkening and eccentricity, and the dip's shape judged by it; TESS's light curves; transits that come early and late.

## 6. Used By

the navigation bridge (its catalogue of frames); climate (orbital forcing, planned) and tides (planned); the Celestial Atlas, the Earth Atlas and Cosmopoiesis.
