# Noetarium Maps Competing Orbits from the Same Sightings

**Summary:** Two orbits fit every sighting of a simulated object circling the Sun. Noetarium’s new astronomy software predicts where to look next to tell them apart. Other experiments trace the rotation of a red giant, the passage of a radio burst through space and the imprint of early sound waves on the distribution of matter.

**19 December 2026**

In a new Noetarium simulation, an observer orbiting the Sun records the direction of a moving object three times over 31 days. The software finds two orbits that put the object in exactly the same spot in the sky on each of those dates.

The difference lies along the line of sight. At the middle sighting, the nearer orbit places the object 0.444 astronomical units from the observer. The farther one puts it at 1.119 astronomical units, more than twice the distance. One astronomical unit is roughly the distance from Earth to the Sun.

Noetarium’s [orbit calculation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/288c8105d97d29702639ad2fef37070c04523a42/domains/astronomy/astrometry/orbit_determination.md) accounts for the time light takes to reach the observer and follows both paths forward. By day 67, counting from the middle sighting, the predicted positions are 5.36° apart. A fourth sighting on that date could distinguish the two orbits.

![Two orbits cross the same three lines of sight. The predicted sky positions coincide on the observation dates and separate by 5.36 degrees on day 67.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/288c8105d97d29702639ad2fef37070c04523a42/assets/gallery/matter-orbit-branches.png)

*The left panel looks down on the plane of the observer’s orbit. At right, black dots mark the three sightings. The blue and red endpoints show where each orbit predicts the object will appear on day 67. Noetarium simulation.*

The more distant orbit generated the simulated sightings. The nearer orbit fits those three measurements just as well.

The orbit calculation is part of Noetarium’s expanded [survey of astronomical methods](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/288c8105d97d29702639ad2fef37070c04523a42/domains/astronomy/theory/methods-survey.md). Another experiment uses the vibrations of a red giant to distinguish between two ways the star might rotate.

Sound waves in the outer layers of a red giant can couple to waves driven by buoyancy in its interior. The resulting vibrations, known as [mixed modes](https://arxiv.org/abs/1203.0689), carry information about both regions. Rotation can split a single peak in the star’s spectrum of vibrations into three nearby peaks.

Noetarium’s [model red giant](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/288c8105d97d29702639ad2fef37070c04523a42/domains/astronomy/stars/asteroseismology.md) keeps the core spinning at the same rate in two simulations. In one, the outer layers keep pace with the core. In the other, they rotate at one sixth of its rate. Near frequencies where sound waves resonate in the outer layers, the three peaks spread further apart in the first simulation and draw closer together in the second.

![Gaps between the periods of neighbouring vibrations fall near acoustic resonances. The separation of rotational peaks responds differently to two rates of rotation in the outer layers.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/288c8105d97d29702639ad2fef37070c04523a42/assets/gallery/matter-mixed-modes.png)

*The periods of the 62 mixed modes are unevenly spaced. Correcting for how the waves move between the interior and the outer layers recovers the 79.32-second spacing built into the model. Vertical dashed lines mark acoustic resonances. Noetarium simulation.*

A brief flash of radio waves can reveal something about the space between its source and Earth. Free electrons along the way delay lower radio frequencies more than higher ones. The pulse arrives as a sweep through the receiver’s frequency channels.

In [Noetarium’s simulation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/288c8105d97d29702639ad2fef37070c04523a42/domains/astronomy/cosmology/dispersion.md), the pulse lasts eight milliseconds in any one channel. Its leading edge takes about 185 milliseconds to sweep from 1.65 to 1.02 gigahertz. The program tries different delays to bring the signals back into alignment. Even with gaps in the recording, it recovers both the original start time and the dispersion measure, a quantity that depends on how many free electrons the pulse encounters along its path.

![A bright streak curves from high to low radio frequencies across a noisy recording. The best alignment occurs at a start time of 35 milliseconds and a dispersion measure of 75 parsecs per cubic centimetre.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/288c8105d97d29702639ad2fef37070c04523a42/assets/gallery/matter-burst.png)

*Grey bands mark missing samples in the 64-channel recording. The best fit places the start of the pulse 35 milliseconds into the recording at the highest frequency and recovers the original dispersion measure of 75 pc cm⁻³. Noetarium simulation.*

Electrons in the Milky Way, in the galaxy that emitted the burst and in the space between them all contribute to the delay. A survey that accepts only a limited range of delays can therefore favour some lines of sight over others.

In a [separate population model](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/288c8105d97d29702639ad2fef37070c04523a42/domains/astronomy/cosmology/include/astronomy/cosmology/burst_population.hpp), all the bursts originate at the same cosmic distance, corresponding to a redshift of 0.65. The simulated survey accepts only bursts within a chosen range of extragalactic dispersion. It retains 71.7% of them. Astronomers using the sample to estimate how much ionised gas lies between galaxies would need to account for the missing bursts.

![Dispersion and scattering build up at different rates with redshift. The shaded range in a separate model contains 71.7% of the bursts.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/288c8105d97d29702639ad2fef37070c04523a42/assets/gallery/matter-electron-column.png)

*Free electrons delay the pulse and scatter radiation. The left panel shows how these effects accumulate at different rates. At right, the model accepts bursts with extragalactic dispersion measures between 500 and 850 pc cm⁻³. The green curve shows the distribution among the bursts that pass. Noetarium calculation.*

On much larger scales, sound waves that travelled through the early Universe left a characteristic spacing in the distribution of matter. Astronomers use this pattern, known as baryon acoustic oscillations, as a ruler for measuring cosmic distances. As gravity draws matter towards denser regions, large-scale motions blur the pattern.

Noetarium’s [reconstruction experiment](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/288c8105d97d29702639ad2fef37070c04523a42/domains/astronomy/large_scale_structure/reconstruction.md) starts with a known pattern and follows it as matter moves. The program estimates those movements from the final distribution and shifts the simulated particles back. Across the scales shown, the average correlation with the initial distribution rises from 0.778 to 0.982. A value of one would mean perfect correlation.

![Reconstruction brings the oscillations closer to their original amplitude and improves agreement with the initial matter distribution across the plotted scales.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/288c8105d97d29702639ad2fef37070c04523a42/assets/gallery/matter-reconstruction.png)

*Two simulations start with the same wave phases. One includes an acoustic ripple and the other supplies a smooth reference. The right panel gives equal weight to each of 26 bands when averaging the correlations. Noetarium simulations.*

The final experiment uses [published measurements from the Dark Energy Spectroscopic Instrument](https://arxiv.org/abs/2503.14738), or DESI. At six redshifts, the survey measures the acoustic ruler both across the sky and along the line of sight.

Redshift measures how much the light has stretched on its journey. In a spatially flat universe, the rate at which the distance measured across the sky changes with redshift should match the distance scale measured along the line of sight. Testing that relation between measurements requires a choice about how smoothly the distance curve can bend.

Noetarium [fits the same data twice](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/288c8105d97d29702639ad2fef37070c04523a42/domains/astronomy/cosmology/expansion.md). At redshift one, both fits agree with the prediction of flat geometry within one standard deviation. Allowing a less smooth curve makes the estimated uncertainty about 2.6 times as large. Both calculations use the same twelve measurements and account for the correlations between them.

![Two fits to DESI distances give a difference consistent with zero at redshift one, with a wider uncertainty band for the less smooth fit.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/288c8105d97d29702639ad2fef37070c04523a42/assets/gallery/matter-expansion.png)

*Ticks along the bottom mark the six measured redshifts. The dashed line shows the prediction for flat geometry. Shading spans one standard deviation on either side of each estimate for the chosen model. Noetarium calculation using DESI Data Release 2 measurements.*

The [reproduction guide](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/288c8105d97d29702639ad2fef37070c04523a42/docs/gallery-experiments/README.md) provides the commands and data sources for all six figures. For the orbit example, readers can inspect the forecast table to see how far apart the predicted positions would be on different nights.

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
