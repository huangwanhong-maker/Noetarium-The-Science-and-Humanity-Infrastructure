# New robot simulations test lunar hopping, underwater swimming and walking on ice

*The Science Infrastructures adds articulated robots that sense their surroundings, extends Cosmopoiesis beneath Earth's surface and expands its genome-analysis tools.*

31 October 2026

A rabbit-shaped robot hops across a simulated lunar surface. A swimming machine propels itself through modelled seawater. On virtual Greenland ice, a four-legged robot uses its feet to estimate how much grip the ground provides. These are the latest robotics examples in The Science Infrastructures, an open-source project developing shared tools for scientific computing.

The additions, committed between 29 and 31 October, extend Cosmopoiesis, the project's companion simulation environment, with bodies, motors, controllers and contact with their surroundings. The same updates add views of Earth's interior and broaden the Genome Workbench. The [31 October release notes](https://github.com/huangwanhong-maker/The-Science-Infrastructures/blob/e7e810baa608bd75b1c3342eb8292f87f1f68bb4/development/release-notes/2026-10-31.md) describe the new robot models.

![The simulated lunar hopping robot in Cosmopoiesis, beside its control and dynamics panel](https://raw.githubusercontent.com/huangwanhong-maker/The-Science-Infrastructures/e7e810baa608bd75b1c3342eb8292f87f1f68bb4/assets/gallery/cosmo-23-rabbit-world.jpg)

*The lunar hopper appears at its simulated site at Reiner Gamma. Its panel shows the commanded motion, joint torques and trajectory. The dynamics are planar, with the robot displayed in a three-dimensional world. Image: The Science Infrastructures / Cosmopoiesis; lunar imagery: NASA/GSFC/ASU, via NASA Trek.*

The lunar hopper is modelled as a 1.69-kilogram mechanism with six links, five geared motors, compliant feet and an elastic tendon at the ankle. Its controller can stand, hop in place, move forward and settle into a sitting posture. Motor limits constrain its commands: under Earth's gravity, the model refuses a requested hop because the ankle cannot supply the required torque.

Users can compare three numerical methods for calculating the same body's movement. One derives the motion from a discrete action; the others use Runge–Kutta and semi-implicit Euler integration. The interface displays their computational costs and energy accounts, allowing users to examine how the choice of calculation affects a result.

The model has already exposed a design problem worth investigating. According to the project's calculations, sitting stretches the ankle tendon so that the motor must hold it continuously, dissipating about 12 watts in its windings. The [design note](https://github.com/huangwanhong-maker/The-Science-Infrastructures/blob/e7e810baa608bd75b1c3342eb8292f87f1f68bb4/domains/robotics/theory/legged.md) identifies possible remedies, including a different tendon arrangement, a brake or a revised sitting posture. This is a finding within the model that could guide a future prototype.

The robots also confront a problem that arises whenever a simulation reaches beyond available measurements. A geographic location does not, by itself, reveal the friction beneath a foot or the stiffness of the material it touches.

The new environment represents those properties with assumptions and uncertainty. It then draws a particular simulated ground from that description. The robot receives an initial estimate, while its feet encounter the generated ground and supply readings that update its estimate. The controller uses this revised knowledge when deciding how much force to ask of the contact.

In one gallery example, the quadruped begins with an assumed friction coefficient of 0.15 for ice. After 400 simulated readings, its estimate at its forefeet is 0.296, compared with the local value of 0.317 set by the simulation. Those numbers describe an inference exercise within a constructed environment. They are not measurements of Greenland's ice. The [environment design](https://github.com/huangwanhong-maker/The-Science-Infrastructures/blob/e7e810baa608bd75b1c3342eb8292f87f1f68bb4/development/decisions/0059-robots-in-their-environments.md) keeps the initial assumption, readings, estimate and simulated truth separate.

![The simulated quadruped trotting on a ground strip at a Greenland site](https://raw.githubusercontent.com/huangwanhong-maker/The-Science-Infrastructures/e7e810baa608bd75b1c3342eb8292f87f1f68bb4/assets/gallery/cosmo-26-dog-ice.jpg)

*The quadruped trots on a model of icy ground. Marks on the strip record its feet's readings; the side panel shows its legs and contact forces. The ground is a local simulation surface, rather than the full terrain beneath the globe. Image: The Science Infrastructures / Cosmopoiesis.*

This separation gives researchers a controlled way to investigate whether an estimator recognizes an unfamiliar surface and whether its stated uncertainty is useful. The implementation uses probabilistic conditioning to update ground properties. Learning here means revising an estimate from sensor readings and using it in the controller.

A new lunar rover demonstration applies the same approach to mapping. In a saved example, a virtual magnetometer collects 449 readings during a roughly 4.5-kilometre survey of Reiner Gamma. The mission updates its estimate of a magnetic field whose unresolved component was generated for the simulation. Its uncertainty map shows what the survey has learned under the chosen statistical model, providing a basis for comparing survey routes and sampling strategies.

The swimming robot makes another limitation visible. Its head and four driven links move through water represented by forces acting along strips of the body. The model includes drag and the additional inertia associated with accelerating surrounding water. A travelling wave along the joints produces motion.

However, the project reports that the model needs much more tail motion per unit of forward speed than efficient biological swimmers. Its reported Strouhal number—a measure relating stroke frequency and amplitude to swimming speed—is about 2.5, compared with the 0.2–0.4 range discussed for cruising swimmers in [published biomechanics research](https://pubmed.ncbi.nlm.nih.gov/14562101/). The project attributes the discrepancy to thrust associated with momentum shed into the wake that the current model omits. The visible wake marks in the interface are therefore not a complete simulation of fluid flow.

![The swimming robot in a simulated Pacific setting, beside a view of its articulated body](https://raw.githubusercontent.com/huangwanhong-maker/The-Science-Infrastructures/e7e810baa608bd75b1c3342eb8292f87f1f68bb4/assets/gallery/cosmo-25-fish.jpg)

*The swimming example displays joint motion, motor torques and a current. The coloured sea surface represents temperature data, rather than the water's natural colour. Image: The Science Infrastructures / Cosmopoiesis; temperature layer: GHRSST MUR, NASA JPL/PO.DAAC, via NASA GIBS.*

All three articulated robot examples currently constrain their dynamics to a plane. Their appearance within a three-dimensional globe does not establish unrestricted three-dimensional motion or traversal of its detailed terrain. The documented results concern software models and computational checks; physical robot validation remains a further step.

Cosmopoiesis also now exposes the Earth beneath a selected location. The implementation combines [CRUST1.0](https://igppweb.ucsd.edu/~gabi/crust1.html), a global crustal model on a one-degree grid, with the [Preliminary Reference Earth Model](https://www.sciencedirect.com/science/article/pii/0031920181900467) below the crust. Users can examine density and seismic-wave speeds, inspect a column towards the centre and draw sections through a region.

The sections place modelled layers beside earthquake locations from the [Global Centroid Moment Tensor catalogue](https://www.globalcmt.org/). Examples across Japan and the Andes connect surface geography with the pattern of earthquakes beneath subduction zones. The crustal layers retain the steps between the source model's cells, making its resolution apparent. These views assemble existing scientific models and records; they do not constitute new measurements of the deep Earth.

![A section through Japan and the Japan Trench displayed beside the globe](https://raw.githubusercontent.com/huangwanhong-maker/The-Science-Infrastructures/e7e810baa608bd75b1c3342eb8292f87f1f68bb4/assets/gallery/cosmo-19-beneath-japan.jpg)

*A section through the Japan Trench shows crustal layers and nearby earthquake centroids. Models: CRUST1.0 and PREM; earthquake catalogue: Global CMT. Image: The Science Infrastructures / Cosmopoiesis. Earth imagery sources and their terms are listed in the [project gallery credits](https://github.com/huangwanhong-maker/The-Science-Infrastructures/blob/e7e810baa608bd75b1c3342eb8292f87f1f68bb4/docs/gallery.md#10-credits).*

The Genome Workbench has expanded in parallel. A new Grammar view examines symmetries in DNA sequences and the genetic code. Additions to the underlying libraries support grammar-based RNA secondary-structure analysis, sequence classification, whole-genome comparison and haplotype analysis. The [development record](https://github.com/huangwanhong-maker/The-Science-Infrastructures/blob/e7e810baa608bd75b1c3342eb8292f87f1f68bb4/development/decisions/0047-group-grammars-and-advanced-genome-analysis.md) also documents eleven amendments to the preliminary group-grammar manuscript. The RNA models are deliberately limited: they omit stacking energies and crossing base-pair structures, among other features of more detailed folding methods.

A governance change accompanies the technical work. A [30 October project record](https://github.com/huangwanhong-maker/The-Science-Infrastructures/blob/e7e810baa608bd75b1c3342eb8292f87f1f68bb4/development/decisions/0057-a-project-of-serendip-commons-society.md) places the infrastructure under the stewardship of Serendip Commons Society, while recording that contributors retain their copyright and contribute under the MIT licence. A contributor register makes the terms and third-party material explicit. The stated arrangement supports continued development by others, including outside the Society.

For engineering, the simulations offer an early setting in which to examine motor demands, contact assumptions and sensing strategies. For teaching, they connect visible movement with equations, numerical choices and uncertainty. Shared libraries also allow a method developed for one application to become available to another.

The applications remain draft research software. Establishing how reliably they represent real robots and environments will require comparisons with hardware and field measurements. Publishing the models, source data and documented shortcomings gives other researchers a concrete starting point for that work.

---

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Email:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
