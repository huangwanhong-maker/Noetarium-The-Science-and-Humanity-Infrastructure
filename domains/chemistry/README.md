# Chemistry

*Draft · field at height 1 on [molecular science](../molecular-science/).*

The [method survey](theory/computational-chemistry.md) compares classical approaches with 2025–26 research. [Decision 0257](../../development/decisions/0257-molecular-motion-and-chemical-energies.md) describes the two libraries.

Start with [calculating energy from an XYZ file](examples/) or the [five numerical experiments](figures/). [Vapour–liquid equilibrium](phases/) includes a Peng–Robinson equation of state and isothermal flash calculations. [Nonideal liquids](phases/liquids.md) adds activity models, excess calorimetry, binary phase equilibria and a comparison with measured compositions. [Solution speciation](solutions/) follows proton exchange, electroneutrality and ionic strength. [Coupled mineral equilibria](solutions/speciation.md) track ion association, competing solids and changes in saturation when waters mix. [Titrations](solutions/titration.md) account for dilution and distinguish closed carbon from equilibration with a gas reservoir. [Surface equilibria](solutions/interface.md) connect pH and local electrostatic potential. The [electrochemistry library](electrochemistry/) computes reaction energies, currents, [kinetic voltammograms and complex impedance](electrochemistry/voltammetry.md). [Thermochemistry](../molecular-science/thermochemistry/) supplies molecular partition functions, gas properties and gas-phase equilibrium. Choose a consistent standard state before combining calculations.

[Atmospheric aerosol chemistry](aerosol/) follows organic vapours into particles, including competition among size classes, changes in temperature and dilution. It connects dry composition to humidity growth and cloud activation. The [Southern Ocean observation study](aerosol/ace.md) compares alternative particle mixing assumptions on later expedition dates.

[Thermochemical networks](thermonet/) reconcile calorimetry, equilibrium and heat-capacity measurements across temperatures, including shared measurement errors. An example predicts the melting temperature and fusion enthalpy of vanillin from vapor pressure and calorimetry.

[Isotope mass spectrometry](isotopes/) predicts fine and unresolved isotope patterns, integrates finite-resolution ion signals, separates two known sources and compares measurements with uncertainty on both axes. The examples use noble-gas spectra and atmospheric nitrate.

[Time-resolved spectroscopy](transients/) fits shared lifetimes, instrument response and wavelength-dependent time zero to signed transient spectra. The [perovskite film study](transients/film.md) checks predictions at omitted delays and lower excitation fluence, then measures how each acquisition affects the fit.

[Binary alloy equilibria](alloys/) connect composition and temperature to phase stability, chemical potentials, equilibrium heat capacity and latent heat. A tin–bismuth example compares predicted liquidus temperatures against differential scanning calorimetry.

[Powder X-ray diffraction](powder/) predicts lines from crystal structures, integrates finite detector bins and estimates phase abundances from measured reference patterns. The [mixture study](powder/mixtures.md) checks a single calibration against seven separately weighed mineral mixtures and tests an omitted phase.

## Build and test

From the repository root initialize the required foundation submodules, then configure this domain. Turning on molecular checks includes both libraries.

```sh
git submodule update --init foundations/calx foundations/morphe foundations/physis foundations/syntaxis
cmake -S domains/chemistry -B build/chemistry -DCMAKE_BUILD_TYPE=Release -DMOLECULAR_SCIENCE_CHECKS=ON
cmake --build build/chemistry --parallel 3
ctest --test-dir build/chemistry --output-on-failure
python domains/chemistry/tests/check_energy.py build/chemistry/chemistry_energy
build/chemistry/chemistry_energy rhf domains/chemistry/examples/h2.xyz --forces
```

The calculator supports [open-shell molecules](../molecular-science/open_shell/), including UHF energies and analytic forces. For periodic Coulomb interactions see [particle mesh Ewald](../molecular-science/mesh/). The calculator examples run separately. Use `ctest --test-dir build/chemistry -V` for detailed numerical residuals. All tests run offline with the stored fixtures. Optional reference generators have additional Python dependencies listed in each module. Each module is a header-only C++20 library such as `chemistry::solutions`. SI, molar and molecular units differ across the libraries. Each guide declares its input and output conventions.
