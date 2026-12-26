# Noetarium Compares Ageing Populations, Planetary Interiors and Energy Waste

**Summary:** One population can record a higher overall death rate than another even when its mortality is lower at every single age. Across demography, planetary science and engineering, Noetarium’s new modules separate headline averages from underlying physical and statistical laws.

**26 December 2026**

When comparing two populations, a higher crude death rate does not always mean worse health.

In [Noetarium’s demographic decomposition module](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/domains/demography/theory/mortality-decomposition-migration.md), an older population records a higher aggregate crude death rate than a younger one even though its age-specific death rate is strictly lower in every age band. Kitagawa decomposition isolates the exact rate effect from the age-composition shift, exposing the reversal as Simpson’s paradox.

Companion demographic models compute continuous Gompertz–Makeham mortality schedules (yielding life expectancy at birth of 77.8 years, a modal age at death of 85.8 years and Keyfitz entropy of 0.157), Lee–Carter mortality forecasts, household headship projections and Rogers–Castro migration schedules whose young-adult labour peak falls at age 23.5.

A similar distinction between surface averages and hidden structure governs the interiors and atmospheres of planets.

In [Noetarium’s comparative planetary models](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/domains/planetary-science/theory/interiors-and-atmospheres.md), a uniform rocky sphere has a dimensionless moment-of-inertia factor of 0.400. Concentrating iron into an Earth-like core pulls that figure down to 0.347, allowing planetary core radius to be inverted directly from gravity and rotation data.

Elsewhere in the Solar System, tidal flexing inside Jupiter’s moon Io generates a surface heat flux of 2.24 watts per square metre. Around Earth, an Eddington two-stream grey greenhouse lifts radiative equilibrium from 255 kelvin to 288.0 kelvin, while Jeans thermal escape yields an escape parameter of 14.1 for hydrogen against 195.5 for nitrogen, showing why terrestrial atmospheres lose light hydrogen rapidly yet retain heavier nitrogen over geological time.

![Gompertz-Makeham mortality and Rogers-Castro migration schedules alongside planetary moment-of-inertia factors and Eddington grey atmospheres](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig8_demography_and_planetary_worlds.png)

*Parametric human mortality and migration curves paired with differentiated two-layer planetary interiors and radiative-convective atmospheres. Noetarium calculation.*

Headline efficiencies can mislead just as sharply in energy engineering.

A modern gas furnace converting 95% of fuel energy into indoor heat sounds close to the physical limit. Evaluated by [Noetarium’s Second-Law exergy module](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/domains/industrial-ecology/theory/energy-and-circularity.md) at a 0 °C outdoor reference temperature, however, burning high-grade chemical fuel to warm a room to 22 °C achieves only 6.8% Second-Law efficiency.

Under the same outdoor conditions, an electric heat pump operating at a coefficient of performance of 4.0 reaches 29.8% Second-Law efficiency, more than four times higher. In material accounting, raising per-cycle recycling retention to 80% multiplies a material’s cumulative service life fivefold through the exact geometric series 1 / (1 − r).

The same engineering and precision suite links microscopic mechanics to civil safety and global navigation.

A single kinesin-1 molecular motor modelled as a Brownian ratchet stalls against a load of 4.93 piconewtons. For accelerating landslides and structural creep, Fukuzono inverse-velocity regression forecasts exact collapse at day 100.0 from early velocity readings. A 2D pin-jointed truss solver closes Clapeyron’s work–energy balance to 1.1 × 10⁻¹⁶ joules, doubling atmospheric CO₂ adds 3.71 watts per square metre of radiative forcing, and flying the great circle from Tokyo to San Francisco instead of holding a constant compass bearing saves 455.4 kilometres.

![Kinesin Brownian-ratchet motor curves, closed-loop circularity multiplier, Fukuzono failure warning and N-layer atmospheric greenhouse stack](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig9_mechanics_exergy_trusses_and_precision.png)

*Molecular motor load-velocity curve, recycling service multiplier, inverse-velocity slope warning and multi-layer radiative balance. Noetarium calculation.*

Every calculation is wired into the root CMake test suite and backed by independent SymPy checks and machine-checked Lean 4 proofs.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
