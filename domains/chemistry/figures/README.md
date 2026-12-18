# Chemistry gallery

[Five experiments](../../../docs/gallery.md#64-computational-chemistry) use the same headers as the checks. The [program](experiment.cpp) emits CSV, and [the renderer](render.py) draws the curves. A C++20 compiler, CMake, Python, NumPy and Matplotlib suffice. No chemistry package or downloaded dataset is required.

```sh
cmake -S domains/chemistry -B build/chemistry -DCMAKE_BUILD_TYPE=Release -DCHEMISTRY_FIGURES=ON
cmake --build build/chemistry --target chemistry_figures --parallel 2
python domains/chemistry/figures/render.py build/chemistry/chemistry_figures
build/chemistry/chemistry_figures bond > bond.csv
```

Pass one or more experiment names after the executable path to render a subset. With a multi-configuration generator give the path to the actual executable. Random experiments use fixed seeds. C++ standard libraries can differ in the transformations of uniform random numbers.

| Name | Calculation |
|---|---|
| `bond` | H₂ over 0.7–8 bohr in STO-3G. Differences use the two-electron singlet solution in the same basis. |
| `fluid` | 108 Lennard-Jones atoms in a 1.82 nm periodic cube. Start from a cubic close-packed lattice, equilibrate at 110 K for 7 ps with Langevin friction 4 ps⁻¹, then propagate for 12 ps in isolation. The switch starts at 0.75 nm and ends at 0.88 nm. Energy changes are divided by the atom count. |
| `umbrella` | Exact independent draws on 81 discrete points with reduced potential $5(x^2-1)^2+0.75x$ and window biases $25(x-x_k)^2$. MBAR combines 11 windows. The plot sets each curve's minimum to zero and omits unsampled bins. |
| `cells` | Neutralize a monoprotic acid at fixed solvent mass, then in an independent calculation sweep the electrode from +0.4 to −0.4 V and back. The one-dimensional diffusion grid is 1 mm deep. |
| `phases` | First vary pressure for an equimolar methane–ethane mixture at 220 K. Then vary temperature at 1 bar with one initial mole each of CO and water vapour. Only CO, H₂O, CO₂ and H₂ are admitted in the gas calculation. |
