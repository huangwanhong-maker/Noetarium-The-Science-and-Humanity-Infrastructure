# Noetarium Explores Flower Spirals and the Geometry of Growth

**Summary:** A change of less than one degree turns straight rows into interlocking spirals on a model flower head. Noetarium’s new developmental biology tools also track changes in leaf shape and show how cells exchange neighbours in a sheet of tissue.

**18 December 2026**

Place a dot near the centre of a flower head. Turn through five thirteenths of a revolution, move a little further out and place another. Thirteen turns bring you back to the original direction, now further from the centre. Keep going and thirteen straight spokes emerge.

In [Noetarium’s model](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/domains/developmental-biology/botany/README.md), that turn comes to about 138.46°. Reduce it to 137.51°, the golden angle, and the spokes give way to spirals that wind in opposite directions.

The model keeps all 377 points at their original distances from the centre of the curved flower head. The program measures the straight-line distance between every pair of points in three dimensions. In the spiral pattern, the closest pair is 3.85 times as far apart as the closest pair on the spokes.

![A top view of 377 points shows thirteen spokes at 138.46 degrees and interlocking spirals at the golden angle.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-spirals.png)

*Colour follows the order in which the model places the points, from the centre to the rim. The closest pair is separated by 0.0225 sphere radii on the left and 0.0866 on the right. Noetarium simulation.*

The flower head is one of the first experiments in Noetarium’s new [developmental biology software](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/domains/developmental-biology/README.md). A second set of tools follows [changes in shape over time](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/domains/developmental-biology/growth/trajectory.md). Take a growing leaf. A researcher can mark the base, tip and two margins in a series of images. The software accounts for differences in position, orientation and scale, leaving changes in the proportions of the leaf.

A [test of the method](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/domains/developmental-biology/growth/tests/check_trajectory.cpp) uses five synthetic observations of a shape changing at a known rate. Even after rotation and up to sixfold enlargement, the program recovers that rate and predicts the shape at a time between observations.

Marking the same leaf twice can reveal how much of an apparent left–right difference comes from where the researcher placed the marks. A [new example](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/domains/developmental-biology/growth/bilateral.md) uses two sets of measurements for each of three simulated leaves. The calculation separates a shared tendency towards one side from variation among leaves and variation between measurements.

At the scale of a few cells, a change in shape can also change which cells touch. In a [model tissue](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/domains/developmental-biology/tissues/README.md), cells A and B share a short horizontal boundary. The program replaces it with a vertical boundary of the same length. A and B lose contact, and cells C and D meet for the first time.

![The edge shared by cells A and B is replaced by an edge between cells C and D inside the same square.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-cells.png)

*Each of the two larger cells shrinks from 1.24 to 0.76 square units. Each smaller cell gains the same amount. The model prescribes the exchange and keeps the outer boundary fixed. Noetarium simulation.*

A series of images can show a shape changing over time. For an inherited trait, the observations may all come from the present. In Noetarium’s [evolutionary model](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/domains/evolution/phylogeny/comparative.md), researchers start with a measurement at each of three tips of a tree and work backwards to estimate the trait in their ancestors.

One model lets the trait drift at random. The other adds a tendency to return towards zero. For the ancestor shared by the two most closely related tips, the estimated value falls from 0.51 to 0.45. The shaded bands show how much uncertainty remains in each reconstruction.

![Two reconstructions of a trait on the same tree show different paths from a common ancestor to three measured tips.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-branches.png)

*Open circles mark the same three synthetic measurements in both panels. Each line traces the estimated mean along a branch. The shading extends one standard deviation on either side of the mean. Noetarium calculation.*

Astronomers face a related problem when they try to infer how stars move from where they are. Noetarium’s [model of a spherical stellar system](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/domains/astronomy/stellar_dynamics/distribution.md) holds the density of stars fixed while varying the preference for elongated orbits that carry stars towards and away from the centre.

A moderate preference is consistent with the density. Push it too far and the calculation calls for a negative number of stars on some tightly bound orbits. That impossible result rules out the proposed mix of orbits.

![One proposed distribution of stellar orbits dips below zero. A viable model gives three different velocity profiles.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-orbits.png)

*The shaded region on the left identifies the impossible distribution. The right panel compares motion along the line of sight with two components of motion across the sky, one radial and one tangential. Noetarium model.*

In chemistry, the update examines forces inside a gap just eight nanometres wide. A salt solution fills the space between [two parallel walls](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/domains/chemistry/solutions/confinement.md). With both walls held at +40 millivolts, the solution pushes them apart with a pressure of 13.54 kilopascals. Switching one wall to −40 millivolts reverses the force. The attraction amounts to 19.15 kilopascals.

![Potential profiles across a salt solution and the magnitudes of attraction and repulsion as the gap between the walls increases.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-walls.png)

*The left wall stays at +40 millivolts. The right panel plots the magnitude of each pressure, with the dashed line marking the eight-nanometre gap shown at left. Noetarium calculation.*

A second calculation begins with carbon monoxide and water vapour. As the gas heats up, reactions change the amounts of five gases in the mixture. Near 880 kelvin, those amounts change particularly quickly.

At that temperature, the [heat capacity of the sample](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/domains/molecular-science/thermochemistry/sensitivity.md) is about 78 joules per kelvin if the composition stays fixed. Allow the reactions to keep pace with the heating and the figure rises to about 361 joules per kelvin. Much of the added energy goes into changing the mixture.

![Gas composition changes rapidly near 880 kelvin, where the heat capacity of the reacting sample peaks.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-capacity.png)

*The model starts with one mole each of carbon monoxide and water vapour at a pressure of 240 kilopascals. The curves at right describe the heat capacity of the whole sample. Noetarium calculation using GRI-Mech 3.0 thermal data.*

The update also follows the vibrations of a single water molecule as light removes an electron. The resulting ion can stretch and bend in different combinations. Noetarium calculates how closely the initial vibrational state overlaps each possible final state. The squared magnitude of that overlap helps determine the strength of a line in the spectrum.

In a [two-mode model of water](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/domains/molecular-science/spectra/vibronic.md), the largest contribution comes from one quantum of stretching and eight quanta of bending. This combination accounts for 5.92% of the total weight, about 750 times the share for leaving both vibrations unexcited. The values agree with [calculations published by Christopher Wang and colleagues](https://arxiv.org/pdf/1908.03598#page=26).

![The largest circle marks one stretch quantum and eight bend quanta. Coloured bands show how the combinations contribute to the spectrum.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-vibronic.png)

*Circle area represents the weight of each vibrational state. The curve at right combines 1,225 states and gives each line an illustrative width. Noetarium calculation using molecular parameters from Wang and colleagues.*

A separate [quantum simulation](https://github.com/huangwanhong-maker/physis/blob/83e9c5a4117839b4519cc710402fc78e4c777127/quantum/gaussian.md) follows two coupled oscillators as they exchange energy with their surroundings. The model varies a property of the surroundings called squeezing, which reduces fluctuations in one component of the motion at the expense of another. The strongest squeezing gives the largest mean number of photons in each oscillator. It also produces the strongest early entanglement between the oscillators and the weakest entanglement by the end of the simulation.

![With the strongest squeezing, the photon population rises steadily. Entanglement peaks early and ends below both other curves.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-oscillators.png)

*The oscillators start in their lowest energy state. Each colour represents a different level of squeezing in their surroundings. The right panel measures entanglement using logarithmic negativity. Noetarium simulation.*

In a [chain of 31 quantum spins](https://github.com/huangwanhong-maker/physis/blob/83e9c5a4117839b4519cc710402fc78e4c777127/quantum/matrix_product.md), the calculation starts by flipping the middle spin. The probability of finding the flipped spin spreads towards both ends. Entanglement builds across a division near the centre well before it builds across one near an end.

![Probability spreads outwards from the middle of a spin chain. Entanglement grows first near the middle and later near the ends.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-transport.png)

*The green, blue and red curves track entanglement across divisions after the fifteenth, ninth and fourth spins from the left. The chain has open ends. Noetarium simulation.*

Some of the new mathematical tools work with shapes that readers can draw on paper. The parabola **y = x² − 1.25** touches the unit circle at two points. Raise it by one eighth of a unit and each point of contact splits into two crossings. The [algebra software](https://github.com/huangwanhong-maker/morphe/blob/8f5af1b560c0459a955d994d5a3b21483fb3a321/algebra/finite_schemes.md) keeps track of both the distinct points and the repeated solutions at each tangency.

![A parabola touches a circle twice in one position and crosses it four times after a small upward shift.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-intersections.png)

*Each point of tangency counts twice in the polynomial equations. The graph at right counts each distinct real point once. Noetarium calculation.*

On a [hyperbolic plane](https://github.com/huangwanhong-maker/physis/blob/83e9c5a4117839b4519cc710402fc78e4c777127/geometry/hyperbolic.md), the angles of a triangle add up to less than 180°. The shortfall gives a way to measure area. With the curvature set to −1 and angles measured in radians, the shortfall equals the area of the triangle. The program checks this relationship on 198 triangles.

![Three nested hyperbolic triangles have progressively smaller angles. The area rises as the angle sum falls.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-triangles.png)

*The disk represents a hyperbolic plane. The apparently curved sides follow the shortest paths between their endpoints in that geometry. Colours link each triangle to its area on the graph. Noetarium calculation.*

Another experiment takes a [ring-shaped surface](https://github.com/huangwanhong-maker/physis/blob/83e9c5a4117839b4519cc710402fc78e4c777127/geometry/periods.md) and makes a flat map of it. One coordinate runs around the hole and the other around the tube. A traveller leaving one side of the map reappears on the opposite side.

![A mesh on a distorted ring is shown beside its flat map, with matching colours identifying changes in relative area.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-periods.png)

*Each of the 2,112 triangles keeps its colour on the map. Warm colours mark triangles that occupy a larger share of the map than of the original surface. Noetarium calculation.*

Joining opposite edges also lets researchers study [repeating patterns](https://github.com/huangwanhong-maker/physis/blob/83e9c5a4117839b4519cc710402fc78e4c777127/geometry/flat_torus.md) by looking at a single tile. Each tile contains a single point source balanced by a uniform background. The contour lines trace the resulting potential. In a square arrangement, the potential has one minimum per tile. Change the arrangement to a hexagonal lattice, keeping the area per source fixed, and there are two minima.

![A square repeating cell has one potential minimum and two saddle points. A slanted cell of the same area has two minima and three saddles.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-green.png)

*Each black dot marks a point source. Yellow diamonds mark minima. At a white cross, the potential rises along one direction and falls along another. Both maps use the same colour scale. Noetarium calculation.*

A final experiment explores how the rules of movement determine the number of places a traveller can reach. On a square grid, walking east and then north brings you to the same place as walking north and then east. There are 48 destinations whose shortest route from the starting point takes exactly twelve steps.

Now imagine that paths never rejoin once they branch, and that every junction has four exits. After the first step, three choices take you further from the start. At twelve steps there are 708,588 destinations. Noetarium’s [counting method](https://github.com/huangwanhong-maker/morphe/blob/8f5af1b560c0459a955d994d5a3b21483fb3a321/algebra/rewriting.md) obtains both answers from the rules for combining moves.

![A square grid has 48 points at a shortest distance of twelve steps. A branching network has 708,588.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/88e66f26858426cd15e5748a1525444e32846c35/assets/gallery/matter-growth.png)

*Colours on the grid mark destinations one to five steps from the centre. The vertical scale at right is logarithmic, with each major tick marking a tenfold increase. Noetarium calculation.*

The grid example illustrates why the program needs a way to recognise different routes to the same destination. It rewrites a sequence of moves into a standard form. A [proof checked in Lean](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/formal/lean/Noetarium/Mathematics/README.md) establishes conditions under which equivalent sequences always reduce to the same form.

Noetarium’s [survey of shape, response and motion](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/docs/shape-response-and-motion.md) accompanies the [guide to reproducing the experiments](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/88e66f26858426cd15e5748a1525444e32846c35/docs/gallery-experiments/README.md). The programs save the numbers behind each figure. For the flower head, the table lists every point, its nearest neighbour and the distance between them.

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
