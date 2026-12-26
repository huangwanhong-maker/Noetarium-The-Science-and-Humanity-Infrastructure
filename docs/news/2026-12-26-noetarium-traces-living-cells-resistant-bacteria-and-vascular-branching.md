# Noetarium Traces Living Cells, Resistant Bacteria and Vascular Branching

**Summary:** A three-tier protein cascade sharpens a mild cellular signal into an all-or-nothing switch, while matching artery radii to a cubic branching law keeps wall shear identical at every junction. Noetarium’s new life-science modules connect molecular kinetics to bacterial resistance and whole-organ blood flow.

**26 December 2026**

Inside a living cell, a faint chemical cue often has to trigger an unambiguous decision, such as dividing or halting repair.

In [Noetarium’s cellular signalling model](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/domains/cell-biology/theory/cellular-systems-dynamics.md), a three-stage MAPK enzyme cascade takes a gentle first-tier response with an effective Hill steepness of 2.30. Passing through the second tier raises the steepness to 8.97. At the third tier, it reaches 27.77, converting a gradual change in input into a sharp switch.

Downstream of signalling, the cell’s energy budget sets hard limits on growth and gene expression. Under oxygen-rich respiration, a [flux-balance metabolic network](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/domains/cell-biology/metabolism/include/cell_biology/metabolism/metabolism.hpp) yields 32 molecules of ATP per molecule of glucose while conserving every internal chemical moiety.

When an enzyme bottleneck restricts pyrimidine synthesis in the coupled model, intracellular UTP drops to 0.06 millimolar. That depletion feeds directly into [Noetarium’s cotranscriptional initiation model](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/domains/genomics/regulation/include/genomics/regulation/five_prime_expansion.hpp), shifting the promoter escape probability to 0.52 and activating 5′-end transcript expansion.

![MAPK signalling cascade amplification, Hodgkin-Huxley spikes, cell-cycle homeostasis and the metabolic UTP bridge to cotranscriptional initiation](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig1_cell_biology_and_5prime_bridge.png)

*Simulated cellular signalling, membrane excitability, mitotic period homeostasis (138.65 minutes) and metabolic coupling to transcription initiation. Noetarium calculation.*

At the population scale, microbes obey equally rigid quantitative trade-offs.

In [Noetarium’s microbiology modules](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/domains/microbiology/theory/growth-microbiome-phages-and-infection.md), a continuous-culture chemostat maximises biomass productivity at a dilution rate of 0.844 per hour, just below the washout threshold. Inside growing cells, linear proteome allocation links the ribosome fraction directly to a steady growth rate of 0.871 per hour.

When antibiotic-resistant mutants arise spontaneously before a drug is added, the timing of each mutation matters. Early mutations produce large resistant jackpots, lifting the variance-to-mean ratio of mutant counts to 7.42 in the exact Luria–Delbrück distribution, compared with 1.00 for a Poisson process.

Exposure to intermediate antibiotic doses creates a further risk. In the pharmacodynamic survival model, concentrations between 0.21 and 8.0 micrograms per millilitre open a Mutant Selection Window in which susceptible bacteria decline while resistant mutants continue to grow.

![Chemostat washout, Scott-Hwa proteome growth laws, Luria-Delbrück jackpot distribution and the antibiotic Mutant Selection Window](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig2_microbiology_laws_and_msw.png)

*Microbial chemostat productivity, linear proteome allocation, fluctuation statistics and sub-inhibitory resistance selection. Noetarium simulation.*

Moving from single cells to multicellular organs, the new [physiology domain](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/domains/physiology/theory/hemodynamics-gas-exchange-and-homeostasis.md) couples blood-flow physics directly onto Noetarium’s existing anatomical vascular trees.

Across a branching tree whose parent and daughter vessels follow Murray’s cubic law (fitted exponent 3.000), Kirchhoff-exact Poiseuille flow produces identical wall shear stress in every segment, with a coefficient of variation of 0.00. Departing from the cubic exponent immediately creates uneven shear across generations.

At the whole-body scale, a three-element arterial Windkessel model reproduces a systolic-to-diastolic pressure pulse of 122.1 over 74.3 millimetres of mercury (mean 95.5 mmHg). Across mammals from mice to whales, Kleiber allometry keeps the expected lifetime heartbeat count invariant near 1.50 billion.

![Vascular branching shear uniformity under Murray's law, arterial Windkessel pressure waveform, haemoglobin oxygen binding and mammalian scaling](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/research/experiments/2026-12-25-multiscale-life-earth-and-aesthesis/fig3_physiology_vascular_murray_and_windkessel.png)

*Poiseuille flow on an anatomical vessel tree, arterial pulse wave, Bohr oxygen shift and mammalian cardiovascular allometry. Noetarium calculation.*

Together with newly added tissue histology, Krogh capillary oxygen diffusion, microbial pangenomes and 3D protein dihedral geometry, the release brings all four previously planned core life-science domains into active code. Interactive versions of the cellular, microbial and vascular simulations run locally in the [Earth–Life Multiscale Workbench](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/19a4ade1cba2bbd7854a1241d06b6c237ee086c0/applications/biosphere-earth-lab/README.md).

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
