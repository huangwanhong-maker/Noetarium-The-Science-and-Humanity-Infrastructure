# Astrochemistry

*Draft · bridge at height 3 between [molecular science](../molecular-science/) and [astronomy](../astronomy/).*

How bright is cold molecular gas against the microwave sky? [Rotational excitation](lines/) connects molecular energy differences, Einstein coefficients and state-resolved collision data to an observable spectrum. Density, velocity width, illumination and geometry can all change the answer at the same column density.

The [cross-domain survey](../../docs/chemistry-and-astronomy.md) compares these methods with recent research on molecular spectra, galaxy surveys and neutral hydrogen.

## Run the checks

The C++20 target is `astrochemistry::lines`. Analytic checks run offline. The additional comparison against pythonradex needs the registered CO table. Run from the repository root.

```sh
git submodule update --init foundations/calx foundations/morphe foundations/physis foundations/syntaxis foundations/tyche
python data/acquisition/fetch.py lamda-co
cmake -S domains/astrochemistry -B build/astrochemistry -DCMAKE_BUILD_TYPE=Release
cmake --build build/astrochemistry --parallel 3
ctest --test-dir build/astrochemistry -V
```

## Compute CO emission

```cpp
#include <astrochemistry/lines/excitation.hpp>
#include <iostream>

int main() {
  namespace ac = astrochemistry::lines;
  auto co = ac::load_lamda("data/cache/lamda-co/co.dat");
  ac::Cloud gas{30, {{2,3000}, {3,1000}}, 2e16, 2, 2.7255};
  auto result = ac::solve(co, gas);
  for (const auto& line : result.lines)
    std::cout << line.ghz << " " << line.excitation << " " << line.tau << " "
              << line.brightness() << " " << line.integrated() << "\n";
}
```

The example uses 30 K gas with 3,000 para-H₂ and 1,000 ortho-H₂ molecules per cm³, 2 × 10¹⁶ CO molecules per cm² along the diameter, 2 km/s full width at half maximum and a 2.7255 K blackbody. Columns give the rest frequency in GHz, excitation temperature in K, line-centre optical depth, central brightness in K and velocity integral in K km/s. Each line is treated separately.

See [observed flux and absorption thermometry](lines/observing.md) for a redshifted sphere and a fit to five quasar sightlines.
