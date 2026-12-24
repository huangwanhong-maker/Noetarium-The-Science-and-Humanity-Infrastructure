# Noetarium Revisits the First Gravitational Wave Detection

**Summary:** Noetarium’s new astronomy tools recover the seven-millisecond delay between two detectors that recorded a black hole merger in 2015. The update also lets researchers test planet searches against simulated starlight, model how gravity bends light from distant galaxies and follow a spacecraft after a missed manoeuvre near the Moon.

**18 December 2026**

On 14 September 2015, a ripple in spacetime reached the LIGO detector in Livingston, Louisiana. About seven milliseconds later it reached the detector in Hanford, Washington. That small difference is the starting point for a new Noetarium example built from the [public recordings of GW150914](https://gwosc.org/eventapi/html/GWTC-1-confident/GW150914/v3/), the [first direct detection of gravitational waves](https://arxiv.org/abs/1602.03837).

Each instrument recorded the same black hole merger against a different background of local noise. Noetarium’s software takes 32 seconds of data from each site and compares both records with a model of the wave. It tries 101 possible delays, looking for the timing that best explains the two signals together.

The strongest match puts Hanford **7.01 milliseconds after Livingston**, with a combined signal-to-noise ratio of 23.90. The [replay](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ee004116e2a7d771e2a1ad89f634f534178183fe/domains/astronomy/gravitational_waves/coherent.md) uses one waveform and a known interval around the event. Its peak tells readers which delay fits best under those assumptions. Establishing how often noise alone could produce such a peak takes a separate experiment.

![The Livingston filter peaks before Hanford. The combined signal is strongest at a delay of 7.01 milliseconds.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ee004116e2a7d771e2a1ad89f634f534178183fe/assets/gallery/astronomy-coherent.png)

*The two detector responses appear at left. At right, each point shows the best joint match for one arrival delay. Noetarium analysis of Gravitational Wave Open Science Center data (LIGO, Virgo and KAGRA).*

That distinction matters in a planet search, too. A planet crossing its star briefly dims the light we receive. When the crossing time is uncertain, astronomers can look for a dip at several plausible times. Every additional time they check gives random noise another chance to resemble a transit.

In a [simulated follow-up study](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ee004116e2a7d771e2a1ad89f634f534178183fe/domains/astronomy/astrometry/followup.md), the software tried seven possible crossing times. The researchers first judged the strongest dip against a threshold designed to give a 5% false-alarm rate for a single prediction. Across six combinations of stellar brightness and exposure time, the search flagged 15% to 21% of the simulated light curves that contained no transit. When the researchers calibrated the threshold using all seven predictions together, the false-alarm rate fell to between 4.25% and 5.63%. These figures apply to the simulated conditions. Real stars also vary in brightness, and instruments can introduce patterns of their own.

The update builds on Noetarium’s earlier work with Kepler light curves. Researchers can now [fit one proposed orbit](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ee004116e2a7d771e2a1ad89f634f534178183fe/domains/astronomy/astrometry/joint_orbit.md) to three kinds of observation. A companion can pull the star across the sky, change its speed towards or away from us and block some of its light. The fit tests whether the same orbit accounts for all three effects.

Measuring a star’s position starts with individual pixels. In a simulated image, the software finds twelve stars and uses eleven of them to translate between detector coordinates and positions on the sky. The twelfth star supplies an independent check. Its measured centre falls about 0.014 pixel from the predicted position in this example.

![A simulated field of twelve stars beside a plot of position errors, with the independent test star marked by a diamond.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ee004116e2a7d771e2a1ad89f634f534178183fe/assets/gallery/astronomy-imaging.png)

*The diamond marks the star left out of the position fit. The plot at right shows how far each measured centre lies from its predicted position, in pixels. Noetarium simulation.*

A series of position measurements can also reveal how a star moves through the Milky Way. The new tools combine those measurements with estimates of distance and velocity to trace an orbit in a model of the Galaxy’s gravity. One experiment keeps gravity fixed and changes the mix of stellar orbits. In this model, the population with more stars travelling on elongated orbits is also the most concentrated towards the centre.

![Three stellar populations in the same gravitational field differ in central density and in the balance between radial and sideways motion.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ee004116e2a7d771e2a1ad89f634f534178183fe/assets/gallery/astronomy-populations.png)

*Each model contains the same total number of stars. The red curve represents a population with a stronger preference for radial motion. Noetarium stellar dynamics model.*

For individual stars, Noetarium now follows changes in radius, luminosity and internal composition with age. The [stellar models](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ee004116e2a7d771e2a1ad89f634f534178183fe/domains/astronomy/stars/tracks.md) also predict how a star oscillates and when material can pass between members of a binary system. In a comparison with the independent MIST stellar models at 4.57 billion years, luminosity estimates differed by up to 8.5% across the three masses tested.

Across much larger distances, the gravity of intervening matter bends light and subtly distorts the apparent shapes of galaxies. Neighbouring galaxies can also share a preferred orientation of their own. Noetarium’s [galaxy survey tools](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ee004116e2a7d771e2a1ad89f634f534178183fe/domains/astronomy/large_scale_structure/survey.md) let researchers hold the distribution of matter fixed and see how these intrinsic alignments change the signal attributed to gravitational lensing.

![Two predicted lensing spectra and the changes in galaxy and shape correlations when intrinsic alignments enter the model.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ee004116e2a7d771e2a1ad89f634f534178183fe/assets/gallery/astronomy-lensing.png)

*In this model, adding intrinsic alignments reduces the predicted correlation between galaxy shapes more than the correlation between positions and shapes. Noetarium calculation.*

A separate experiment tested how well the software estimates its own uncertainty. Researchers generated 512 artificial skies, each with a known value for a single parameter controlling the strength of the galaxy and shape correlations. The software calculated a 95% confidence interval for each sky before reading the answer key. Under the experiment’s Gaussian assumptions, 488 of the 512 intervals contained the correct value.

Closer to home, the new orbital simulations show how a change of viewpoint can transform a familiar path. A small body can take the same average time as a planet to travel around a star. Viewed from a frame that turns with the planet, one such body appears to loop around the planet like a moon. It remains in orbit around the star.

![Tadpole, horseshoe and quasi-satellite paths plotted in a reference frame that rotates with the planet.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ee004116e2a7d771e2a1ad89f634f534178183fe/assets/gallery/astronomy-resonance.png)

*Each path covers 96 planetary orbits. The gold point is the star and the black point is the planet. The apparent loop at right is a quasi-satellite orbit. Noetarium simulation.*

In Noetarium’s navigation example, a simulated spacecraft misses its first scheduled correction on an orbit around the L1 point between Earth and the Moon. At the next checkpoint it is 543 metres from the planned path, compared with 423 metres when the correction goes ahead. The controller replans the remaining manoeuvres. By the end of the 11.7-day circuit, the spacecraft is within 27 centimetres of its target.

Recovery comes at a cost. Adding up the size of each velocity change gives a total of 10.44 millimetres per second, up from 6.94 on the uninterrupted flight. Both runs stay within the same budget of 12 millimetres per second. The [simulation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ee004116e2a7d771e2a1ad89f634f534178183fe/domains/navigation/cislunar/constrained.md) gives the controller exact knowledge of the spacecraft’s position and velocity.

![Position error and cumulative velocity change for a simulated Earth–Moon orbit with all corrections and with the first correction missed.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ee004116e2a7d771e2a1ad89f634f534178183fe/assets/gallery/astronomy-constrained.png)

*The first recovery manoeuvre reaches its individual limit of 3 millimetres per second. The dashed horizontal line at right marks the budget for the entire orbit. Noetarium simulation.*

The draft tools are available on Noetarium’s [astronomy development branch](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/ee004116e2a7d771e2a1ad89f634f534178183fe). The [reproduction guide](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ee004116e2a7d771e2a1ad89f634f534178183fe/domains/astronomy/figures/README.md) shows how to run the six examples and inspect the numbers behind each chart. Five run offline from source. The gravitational wave example uses the public Hanford and Livingston records.

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
