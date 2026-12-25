# oceanography

*Status: draft. Field, height 2.* The ocean: its circulation, waves and water, its chemistry and life, and its floor.

## 1. Scope

| Module | Scope | Status |
|---|---|---|
| `physical` | Circulation and waves: the ocean column beneath a place (inertial period, mixed layer, sampling in time and depth); the propagation of wave energy; tsunami travel times, by shortest paths over the bathymetry | draft (JavaScript: `ocean.js`, `waves.js`, `tsunami.js`) |
| `water` | The upper ocean's water as a body in it meets it: its density presumed from the range of surface seawater (1020–1030 kg/m³) and its near-surface current assumed, each realised for a world's seed, as fields (`presumed.hpp`, ADR 0059) | draft (C++) |
| [`reef_heat`](reef_heat/) | Rolling satellite heat stress, consistency of overlapping reports, missing temperature bounds and transfer to reef loggers in [Palau](reef_heat/palau.md) | draft (C++) |
| `seawater` | Exact UNESCO (1983) EOS-80 seawater density $\rho(S,T,p)$, Bryden/Fofonoff potential temperature $\theta$, Brunt–Väisälä $N^2$, Millero freezing point, and Mackenzie (1981) sound speed (SOFAR deep sound channel) | draft (C++: `oceanography::seawater`, [ADR 0286](../../development/decisions/0286-developmental-biology-oceanography-geophysics-and-ecology-emergence-modules.md)) |
| `biogeochemistry` | Exact marine carbonate speciation from `(DIC, TA)` (Roy $K_1, K_2$, Millero $K_W$, Weiss $K_0$, Mucci $\Omega_{\text{arag}}$), ocean acidification, derived Revelle buffer factor, Martin (1987) biological pump & Redfield 106:16:1 | draft (C++: `oceanography::biogeochemistry`, [ADR 0286](../../development/decisions/0286-developmental-biology-oceanography-geophysics-and-ecology-emergence-modules.md)) |
| `seafloor` | Oceanic lithospheric thermal subsidence: Parsons–Sclater (1977) half-space $\sqrt{t}$ depth and conductive heat flow $q(t)$, exact cooling-plate Fourier series abyssal flattening ($d_\infty$, Stein–Stein GDH1), and plate thermal time constant $\tau_0 = L^2/(\pi^2\kappa)$ | draft (C++: `oceanography::seafloor`, [ADR 0290](../../development/decisions/0290-geodesy-rotation-seafloor-histology-and-aspic-logic-wave7.md)) |

## 2. Dependencies

- **Domains:** geodesy, for the geoid and other reference surfaces.
- **Foundations:** physis (`continuum`, `thermodynamics`, `chemistry`; `analysis` and `fields` for `water`); calx (numerical methods and device kernels).

## 3. Code

`js/index.js` exports `ocean.js`, `waves.js` and `tsunami.js`. The checks (the inertial period, the mixed layer by de Boyer Montégut et al.'s criterion, sampling in time and depth, deep-water group speed after Holthuijsen 2007, tsunami travel times over constructed oceans: great-circle times, walls, closed seas) are run by the command below, which also builds the C++ (`water`, its presumption's interval, its realisation's statistics, its current horizontal, its fields) with CMake and runs it on calx's verification:

```
node domains/oceanography/tests/run-tests.mjs
```

## 4. Notes

- [The ocean column](theory/the-ocean-column.md)
- [Wave energy propagation](theory/wave-energy-propagation.md)
- [Tsunami travel times](theory/tsunami-travel-times.md)
- [Seawater thermodynamics and marine carbonate biogeochemistry](theory/seawater-and-carbonate-biogeochemistry.md)
- [Oceanic lithospheric thermal subsidence and cooling-plate bathymetry](theory/seafloor-subsidence.md)

## 5. Used By

air-sea, tides and climate (planned); the Earth Atlas.
