# Noetarium Links Chemistry and Astronomy Through Molecular Spectra

**Summary:** Noetarium’s new tools connect the motion of molecules to signals that radio telescopes can detect. A new astrochemistry model shows how a cloud of carbon monoxide can fade from a radio spectrum even when the amount of gas stays the same.

**18 December 2026**

At first, the cloud appears as a bright line in a radio spectrum. Then the line fades into the background. Eventually a dark line takes its place. Throughout the experiment, the cloud contains the same amount of carbon monoxide and its temperature stays at 20 kelvin.

[Noetarium’s simulation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/docs/gallery-experiments/gas.cpp) changes the temperature of the radiation bathing the cloud. The model places the gas at successively earlier times in the history of the Universe. The [cosmic microwave background](https://arxiv.org/abs/1302.0844), the radiation left over from the early Universe, was warmer then. At a redshift of about 6.34, the background reaches 20 kelvin. The gas and the sky are equally bright at the frequency of the line. Against a hotter background, the gas appears in absorption.

![At three gas densities the carbon monoxide line crosses zero brightness relative to the background near redshift 6.34.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/matter-co.png)

*The carbon monoxide line changes from emission to absorption in all three model clouds. The crossing point depends on the chosen gas temperature. Noetarium calculation using LAMDA data and collision rates from Yang and colleagues.*

This is one of the first examples in Noetarium’s new astrochemistry library. It brings together molecular physics and astronomy by following how collisions and radiation change the rotation of a molecule. Those changes determine how much light the gas emits and absorbs. The calculation uses [molecular data from Leiden](https://home.strw.leidenuniv.nl/~moldata/CO.html), including rates for collisions between carbon monoxide and molecular hydrogen.

Astronomers can also work backwards, using molecules as thermometers. Noetarium applied a simple cooling model to [published measurements along five lines of sight to quasars](https://arxiv.org/abs/1012.3164). The measurements were consistent with the expected cooling of the microwave background as the Universe expanded, assuming that the radiation alone set the molecular excitation.

In a [separate simulation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/astrochemistry/lines/observing.md), the background temperature was set to 8.99 kelvin. Collisions with warm hydrogen gave the carbon monoxide extra energy. Attributing all that energy to radiation made the background appear 0.31 kelvin warmer than it was.

A different experiment starts with a file listing the positions of the three atoms in a water molecule. [Noetarium’s calculator](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/chemistry/examples/README.md) uses those positions to calculate the energy and forces and follow the atoms as they move. Their vibrations give rise to the molecule’s infrared spectrum.

![Peaks in two spectra from the same simulated water molecule show one bending vibration and two stretching vibrations.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/matter-water.png)

*One simulation records both the motion of the atoms and the current produced by their moving charges. The two views give different weights to the same vibrations. Noetarium simulation of an isolated water molecule.*

In the [water example](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/molecular-science/spectra/README.md), the angle formed by the two oxygen–hydrogen bonds opens and closes. Noetarium places this bending vibration near 2,341 inverse centimetres, within one inverse centimetre of an independent OpenMM calculation using the same model. The [NIST Chemistry WebBook](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7732185&Mask=800) gives a measured value near 1,595 for water vapour. The two programs agree closely on the behaviour of their model, yet both place the bend about 747 inverse centimetres too high.

<details>
<summary>Electron spin in a stretched hydrogen molecule</summary>

![Three calculated energy curves for hydrogen agree most closely near equilibrium and diverge as the two atoms move apart.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/chemistry-bond.png)

*Stretching a hydrogen molecule exposes differences between methods that give similar energies near equilibrium. The reference curve solves the two-electron problem within the chosen set of orbitals. Noetarium calculation.*

![The unrestricted energy curve drops below the restricted curve near 1.15 ångströms as the spin diagnostic rises from zero.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/matter-spin.png)

*Allowing electrons with opposite spins to occupy different spatial orbitals lowers the estimated energy of stretched hydrogen. The rising curve at right shows the loss of a pure singlet state in this approximation. Noetarium calculation.*

</details>

Other experiments follow the collective behaviour of molecules in a liquid and the changes in composition that accompany a reaction. One example starts with equal amounts of carbon monoxide and water vapour at a pressure of one bar. With four gases allowed to reach equilibrium, the fraction of carbon monoxide converted to carbon dioxide falls from about 92% at 500 kelvin to 32% at 2,000 kelvin.

<details>
<summary>Liquid structure, chemical equilibrium and molecular sampling</summary>

![Vapour fraction falls as pressure rises in a methane and ethane mixture. Carbon monoxide conversion falls as temperature rises in a separate gas reaction.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/chemistry-phases.png)

*The left panel follows methane and ethane at 220 kelvin. The right panel allows carbon monoxide, water vapour, carbon dioxide and hydrogen to reach equilibrium. Noetarium calculations.*

![Energy fluctuations in a model liquid and a peak in the distribution of distances between atoms near 0.371 nanometres.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/chemistry-fluid.png)

*The peak at right marks the preferred separation of neighbouring atoms in this simulated liquid. The left panel tracks energy during 12 picoseconds of motion after the heat bath is removed. Noetarium simulation.*

![Eleven overlapping groups of samples combine to trace a curve with two minima and a barrier between them.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/chemistry-umbrella.png)

*Each group samples a small region of a known energy landscape. Combining 13,200 samples recovers the shape of the barrier between the two wells. Noetarium numerical experiment.*

![A simulated particle moves between five temperatures. Its estimated probability of occupying the right well rises with temperature.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/matter-exchange.png)

*Swapping configurations between temperatures helps the simulation explore both wells. The exchange steps are a sampling procedure, so their spacing gives no physical crossing time. Noetarium numerical experiment.*

</details>

At an electrode, the observable is a current. In a [simulated voltage sweep](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/chemistry/electrochemistry/voltammetry.md), the voltage first falls and then rises. A peak in the current appears on each pass. Slowing the transfer of electrons across the surface widens the gap between those peaks from 59 to 223 millivolts across the rates tested.

![The positive and negative current peaks move farther apart as charge transfer slows. The second panel shows the response to an alternating voltage.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/matter-electrode.png)

*The same three rates of electron transfer enter two experiments. At left the voltage sweeps in both directions. At right a small alternating voltage probes a mixture at equilibrium. Noetarium electrochemistry model.*

<details>
<summary>Acid neutralisation and a reversible electrode reaction</summary>

![A titration curve changes slightly with ionic interactions. A separate voltage sweep gives a pair of opposite current peaks.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/chemistry-cells.png)

*The left panel follows the pH of a weak acid as a base is added. The right panel shows a reversible electrode reaction in a separate solution. Noetarium simulations.*

</details>

The astronomy update also gives readers a close look at what radio telescopes record. For the galaxy M87, Noetarium analysed [public Event Horizon Telescope observations](https://github.com/eventhorizontelescope/2019-D01-01) from 11 April 2017. Combining signals around a triangle of telescopes cancels phase errors introduced at individual stations. The resulting quantity, called the closure phase, carries information about the structure of the source.

![Radio measurements of M87 from telescope pairs and the changing closure phase for a triangle linking ALMA, SMT and LMT.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/matter-m87.png)

*The left panel contains 8,058 measurements from the Event Horizon Telescope. The right panel follows one telescope triangle over 395 selected observations. Its circular mean is 52.7 degrees. Noetarium analysis of Event Horizon Telescope Collaboration data.*

<details>
<summary>Image reconstruction from a simulated radio sky</summary>

![Three panels show a simulated telescope response, a blurred field and the reconstruction of three point sources.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/matter-clean.png)

*This separate test starts with three artificial sources and known phases. Removing the telescope response makes the fainter sources easier to distinguish. All three panels use simulated data. Noetarium reconstruction.*

</details>

Noetarium also uses [shifts in stellar spectra](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/astronomy/spectroscopy/README.md) to measure changes in a star’s velocity along our line of sight. On a larger scale, [distance measurements](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/astronomy/cosmology/distance_likelihood.md) from the DESI galaxy survey and the Pantheon+ supernova sample trace how cosmic expansion has changed over time. In a separate example, the gravitational waves from the neutron star merger [GW170817](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/astronomy/gravitational_waves/sirens.md) give a distance. The software combines that distance with an estimate of how fast the host galaxy is receding due to cosmic expansion. Together they constrain the present expansion rate.

![The left panel compares matter fractions fitted to two surveys. The right panel shows a broad distribution for the Hubble constant from GW170817.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/matter-distances.png)

*At left, DESI and Pantheon+ constrain the matter fraction in a flat cosmological model. At right, a separate analysis of one merger uses LIGO and Virgo distance samples and a historical estimate of the host velocity. Noetarium calculations.*

The microwave background returns in a calculation of the radio sky before the first stars. As neutral hydrogen cooled, it could absorb some of that radiation at a wavelength of 21 centimetres. Cosmic expansion stretches the wavelength on its way to us. In [Noetarium’s model](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/astronomy/cosmology/hydrogen21.md), the deepest dip falls near an observed frequency of 16.3 megahertz.

![Model temperatures in the early Universe and a predicted absorption trough about 40 millikelvin deep near 16.3 megahertz.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/204990792da5f3cf936688304b1da08ef869b34c/assets/gallery/matter-hydrogen.png)

*The predicted hydrogen signal dips about 40 millikelvin below the microwave background. The calculation covers the era before heating by stars. Noetarium model prediction.*

The draft libraries and examples are available on the [chemistry-waves branch](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/204990792da5f3cf936688304b1da08ef869b34c). The [chemistry guide](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/domains/chemistry/figures/README.md) covers five experiments that run without downloaded data. The [companion guide](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/204990792da5f3cf936688304b1da08ef869b34c/docs/gallery-experiments/README.md) supplies the data sources and commands for the other nine figures. Readers can inspect the numerical tables behind the charts and change the assumptions in each example.

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
