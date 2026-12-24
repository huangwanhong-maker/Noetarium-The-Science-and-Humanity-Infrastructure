# Noetarium Tests the Effects of Partial Sky Coverage and Missed Photons

**Summary:** Noetarium’s new computational tools show how gaps in a sky map can create an apparent polarisation signal and how missed photons can obscure a pattern in light from a single emitter. The update also introduces ways to check mathematical proofs, compare genome references and calculate how molecules respond to electric fields.

**18 December 2026**

In Noetarium’s latest experiment, a polarisation signal appears when the view of a simulated sky narrows to two regions around the poles. With the whole sky in view, the signal disappears.

Astronomers separate the polarisation of light across the sky into two kinds of patterns, called E and B modes. The simulated sky contains only E modes. The edges of the visible regions cause some of that pattern to register as B. Astronomers call this effect leakage.

Noetarium’s [sky analysis tools](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/0ced44fff90990d090bfb9687d3e1435d7541b4b/domains/astronomy/cosmology/spin_spectra.md) calculate how the shape of the observed region and the telescope’s beam affect the measured power. After correction, the expected B power returns to zero within numerical precision in all four bands of angular scales tested. This result describes an average over many possible skies. Individual maps can still show fluctuations.

![A simulated polarisation spectrum shows apparent B power after a sky mask is applied. The corrected average returns to zero in four bands.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/0ced44fff90990d090bfb9687d3e1435d7541b4b/assets/gallery/matter-mask.png)

*The model observes two polar caps with different weights. At left, some E power appears as B. The green line at right shows the corrected average for each band. Noetarium simulation.*

A second experiment follows a single source of light. Each time the source emits a photon, it must gain energy again before it can emit another. This brief pause makes closely spaced pairs of photons rare, a phenomenon known as photon antibunching.

The [photon counting model](https://github.com/huangwanhong-maker/physis/blob/b7635a3eb47a707929138b4fb82e464bd8ee3004/quantum/open_algebra.md) keeps the source fixed and changes the detector. To see the effect, imagine counting photons over repeated intervals of the same length. For independent arrivals at a constant rate, the variance of the count equals its mean. The pause between emissions makes the counts more regular.

At the longest interval tested, the ratio of variance to mean was 0.57 for a detector that caught every photon. With a detector that caught 35% of the photons, the ratio rose to 0.85. Missing photons made the same source look closer to a stream of independent arrivals.

![The intensity correlation recovers after an emission. The count variance relative to the mean rises towards one as detection efficiency falls.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/0ced44fff90990d090bfb9687d3e1435d7541b4b/assets/gallery/matter-counts.png)

*The left panel shows how the emission rate returns to its usual level after a photon is emitted. The right compares photon counts at 100% and 35% detection efficiency. Noetarium model of a two-level emitter.*

In both simulations, the source stays the same while the observer sees less of it. Noetarium’s [new survey of computational mathematics and its applications](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/0ced44fff90990d090bfb9687d3e1435d7541b4b/docs/computational-mathematics-and-fields.md) explores a related problem in public datasets, where the choice of records can change the result.

One example draws on the [NANOGrav Collaboration’s 15-year study of pulsars](https://arxiv.org/abs/2306.16213). Astronomers study small departures from the expected arrival times of radio pulses to look for the influence of gravitational waves. Noetarium’s [analysis of the released spectra](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/0ced44fff90990d090bfb9687d3e1435d7541b4b/domains/astronomy/gravitational_waves/pulsar_timing.md) shows why the limits of a published table matter. At each frequency, the table covers only a certain range of signal strengths. For a model with a fixed spectral slope, fitting all 30 frequencies would exclude the signal strengths favoured by the lowest frequencies.

The example fits the first 14 frequencies, matching the number used for the common signal in the original analysis. It estimates the signal amplitude under an assumed pattern of correlations between pulsars. The evidence for that pattern comes from the collaboration’s timing analysis.

In a [comparison of human genome references](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/0ced44fff90990d090bfb9687d3e1435d7541b4b/domains/genomics/comparative/reference_archive.md), the choice of entries reverses the result. The UCSC Genome Browser lists the length of each named sequence in a reference. Counting every entry puts the reference called hg38 ahead of hs1 by about 92 million positions. Counting only the 25 names shared by both tables puts hs1 ahead by about 29 million. These totals describe the span of the coordinate systems researchers use to locate DNA sequences.

In molecular science, the update examines what happens when two charged sites polarise each other. An electric field shifts the distribution of charge at each site, creating a small electric dipole. Each dipole in turn changes the field experienced by its neighbour.

In a [model pair](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/0ced44fff90990d090bfb9687d3e1435d7541b4b/domains/molecular-science/polarization/polarization.md) separated by 0.20 nanometres, the response to a field along the pair was about 23% stronger than the sum of the two isolated responses. With the field turned perpendicular to the pair, the response was about 13% weaker.

![The energy of induction changes when the two dipoles interact. Their joint response depends on the direction of the applied electric field.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/0ced44fff90990d090bfb9687d3e1435d7541b4b/assets/gallery/matter-dipoles.png)

*The left panel isolates the energy due to polarisation. Other forces also influence the spacing of atoms in a molecule. The right panel compares the response along and across the pair. Noetarium calculation.*

For some mathematical problems, readers can check a result with pencil and paper. Take the equations **xy = 1** and **y² = x**. Substituting the second into the first gives **y³ = 1**. [Noetarium’s algebra software](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/algebra/tests/check_ideals.cpp) can also supply an identity that a separate program can check directly.

**y³ − 1 = (xy − 1) + y(y² − x)**

Both terms on the right vanish when the original equations hold. A test changes one coefficient in a generated proof and checks that the verifier rejects it. The [Lean proof assistant](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/0ced44fff90990d090bfb9687d3e1435d7541b4b/formal/lean/Noetarium/Mathematics/README.md) independently checks the displayed identity as part of a collection of twelve mathematical statements.

Another example compares two ways to share information among three sites at the corners of a triangle. In one, all three sites share a label. The other uses links between pairs of sites. Each arrangement can be represented by an array of numbers called a tensor.

One familiar test splits the sites into two groups and measures the rank of the resulting matrix. Every split gives the same rank for both arrangements. A [geometric cost calculation](https://github.com/huangwanhong-maker/morphe/blob/327dae9dd6684c944981c62239a0bc5bcdda83a3/algebra/arithmetic_tensor.md) also takes the distances between sites into account. With 1,024 possible labels, it assigns a cost of 60 to a label shared by all three sites. For the sum of the three pairwise links, the cost is at most 59.51 in the same units.

Under Theorem 1.1 of the [*Arithmetic Tensor Geometry* preprint](https://github.com/openai/math/blob/main/preprints/Arithmetic-tensor-geometry-December-11-2026/README.md), the gap rules out converting the pairwise construction into the shared label by linear operations applied separately at each site. The rank comparisons alone leave that question open.

![The geometric cost of a shared label exceeds the upper bound for three pairwise links starting at ten bits among the sizes tested.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/0ced44fff90990d090bfb9687d3e1435d7541b4b/assets/gallery/matter-labels.png)

*The sites form a triangle with sides of length 3, 4 and 5. The first positive gap among the powers of two tested occurs at ten bits, or 1,024 labels. Noetarium calculation using the preprint’s cost bounds.*

The [18 December update](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/0ced44fff90990d090bfb9687d3e1435d7541b4b) also adds calculations for fields on discrete spacetimes, tests of how four species might be related and methods for storing molecular interactions more compactly. The [reproduction guide](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/0ced44fff90990d090bfb9687d3e1435d7541b4b/docs/gallery-experiments/README.md) provides commands for repeating all four illustrated experiments with synthetic inputs. Readers can inspect the numbers behind each plot, including the apparent B signal before and after the correction for sky coverage.

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
