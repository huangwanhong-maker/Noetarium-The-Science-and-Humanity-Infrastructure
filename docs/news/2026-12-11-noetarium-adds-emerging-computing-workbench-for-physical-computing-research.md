# Noetarium Adds Emerging Computing Workbench for Physical Computing Research

**Summary:** Noetarium has added the Emerging Computing Workbench, bringing 134 experiments across 18 families of physical computing into one interface. Researchers can test model claims and trace the estimated energy of a result through converters, controllers, cooling and other supporting systems. Hardware models describe devices in their thermal environments, with editable assumptions, uncertainty ranges and explicit records of missing costs.

**11 December 2026**

Noetarium has introduced the Emerging Computing Workbench, an application for running physical-computing simulations and examining what their results cost under declared assumptions. It brings together experiments, model checks and energy accounts, extending the project's earlier work on spiking machines to a wider range of computing media.

The simulator collection covers computing with light, electronic and magnetic devices, chemistry, fluids, mechanical structures and quantum systems, among other families. New models also examine heat, geophysical processes, plasma and infrastructure. The workbench presents each experiment's parameters, sources and limits alongside its outputs, including series, fields and the claims it tests.

Those claims come from the existing monograph *Emerging Computing for Climate Changes* and related chemistry and fluid-computing manuscripts. The simulations reproduce examples and test where proposed relationships hold, fail or remain undecided. A successful software run can therefore report a failed scientific claim: the output makes that distinction visible.

For reservoir computing, which uses a medium's evolving state to process input histories, the tests include simpler alternatives. A nonlinear model is compared with its linear counterpart and with a delay line carrying recent inputs, using the same task and assessment settings. In one supplied optical delay-loop example, the model performs well at multiplying adjacent inputs but loses to simpler baselines on a longer-memory prediction task. Its usefulness depends on what it is asked to compute.

The energy account follows a result through eleven stages. These include encoding, the computational core, readout, memory and communication, drive, control, cooling, consumables, waiting, verification and embodied energy. Manufacturing costs are spread over an assumed lifetime of results. The calculation can also include repeated runs needed to meet stated error or success targets and a declared cost of checking the output.

Each input carries an interval, an evidence grade and a source or explanation. Researchers can inspect whether a figure comes from published information, a model or a declared assumption. A stage with no supplied cost remains marked as missing, making the reported total a lower bound. An explicitly zero stage carries its reason. This keeps gaps visible when a small computational energy is placed within a larger system account.

The workbench compares the computational core with the broader energy account and shows how each stands against a declared digital reference. Each comparison uses the experiment's own workload and reference operation count. The experiments tackle different tasks, so their accounts retain those individual conditions when displayed side by side.

The new Hardware view makes the surrounding equipment explicit. A system can contain lasers, converters, detectors, communication links, pumps, controllers and power supplies, with devices placed in declared thermal zones. Refrigeration accounts for the heat arriving in a zone and the temperatures between which it must be moved. Heating, power-supply losses and temperature-dependent device behaviour can also enter the calculation.

The accompanying catalogues provide 125 component presets, with figures drawn from cited publications, datasheets and stated assumptions. Three detailed example systems are supplied: a photonic interferometer on a laboratory bench, a superconducting processor with dilution refrigeration, and a chemical reservoir in an incubator. Under their declared assumptions, the examples attribute the largest energy contributions to the bench's controller, the refrigeration equipment and the incubator's heater respectively.

Researchers can choose a device, inspect its figures and change their intervals or declarations. Recalculating the account reuses the existing experiment's workload. Sweeps show how the estimate changes with ambient temperature, utilisation or another parameter. The software also reports faults such as invalid parameter ranges, exceeded cooling capacity or a cold zone receiving heat without declared refrigeration.

The interface distinguishes bounds that are exact within the stated mathematical model from enclosures needed when a parameter has competing effects. Ambient temperature, for example, can change both heating and cooling requirements. The displayed uncertainty concerns the declared model and its inputs; the release introduces no measurements made on physical hardware.

The Emerging Computing Workbench remains draft software. Detailed supplied hardware systems currently cover three examples, while the other experiment profiles can be translated into device descriptions. Common tasks carried across several computing media, additional digital baselines and calibration against measured systems remain further work. The immediate research use is to examine proposed computations together with their assumptions, supporting equipment and unresolved costs.

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
