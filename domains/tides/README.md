# Tides and coastal high waters

*Draft, bridge at height 3.* Link `tides::analysis` for C++20 tools to analyze water levels and currents. The first two guides cover [harmonic estimation and surge dependence](analysis.md) and [three years at Charleston](charleston.md). Read sea levels on one vertical datum and times on one uniform clock. These offline research calculations have no operational flood warning or navigation function.

```sh
cmake -S domains/tides -B build/tides -DCMAKE_BUILD_TYPE=Release
cmake --build build/tides --parallel 2
ctest --test-dir build/tides --output-on-failure
```

## 1. Scope

| Module | Scope |
|---|---|
| `potential` | The tide-generating potential in spherical harmonics, the equilibrium tide, and the Doodson arguments |
| `constituents` | Tidal constituents and nodal modulation |
| [`analysis`](analysis.md) | Implemented. Irregular harmonic regression, current ellipses, high-water cycles, surge dependence and threshold exposure |
| `dynamic` | Dynamic ocean tides |
| `atmospheric` | Atmospheric tides |

The other four modules remain planned. Supply the constituent speeds, modulations, reference epoch, water levels and datum externally.

## 2. Dependencies

The implemented checks and estimators use Calx verification and linear algebra. The full bridge has the following intended scientific inputs.

| Source | What tides uses from it |
|---|---|
| astronomy | Ephemerides of the Moon and the Sun |
| geodesy | The figure and rotation of the Earth |
| oceanography | Bathymetry and ocean dynamics |
| meteorology | The atmosphere's response, for atmospheric tides |
| physis | `gravitation` |

## 3. Used By

The tide-predicting machine and the tide predictor (planned applications). Related seed idea: [the tidal spectrum as a lattice](../../development/ideas/2026-10-21-tidal-spectrum-as-lattice.md).
