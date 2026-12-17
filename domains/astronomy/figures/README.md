# Astronomy gallery

The [gallery](../../../docs/gallery.md#63-astronomy-and-spaceflight) plots the numerical results of small C++20 examples. Each writes CSV to standard output. The Python renderer consumes those values directly. Run these commands from the repository root with CMake, a C++20 compiler, NumPy and Matplotlib available.

```sh
cmake -S domains/astronomy/figures -B build/sky-figures -DCMAKE_BUILD_TYPE=Release
cmake --build build/sky-figures --parallel 2
python domains/astronomy/figures/render.py build/sky-figures
```

Pass one or more names after the build path to regenerate selected figures. For example, `python domains/astronomy/figures/render.py build/sky-figures resonance` plots the three resonant trajectories. Run `build/sky-figures/figure_resonance` to inspect their coordinates. Multi-configuration generators put the executables in a configuration subdirectory. Use that directory as the build path when rendering.

The available names are `resonance`, `imaging`, `constrained`, `populations`, `lensing` and `coherent`. The first five work offline from source. The last uses [GWOSC strain for GW150914](../../../data/registry/gwosc-gw150914.json). Before rendering it or the full set, run `python data/acquisition/fetch.py gwosc-gw150914`. To render without the data, append `resonance imaging constrained populations lensing` to the Python command.

The images are static summaries of the experiments. The [survey](../theory/methods-survey.md) links each model to its assumptions and independent checks.
