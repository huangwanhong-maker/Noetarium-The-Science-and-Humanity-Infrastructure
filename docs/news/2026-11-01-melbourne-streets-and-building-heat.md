# New urban workbench maps Melbourne's pedestrian flows and models street changes and building heat

*The Science Infrastructures combines public city records with editable models of streets, buildings and the events that change them.*

1 November 2026

Melbourne's streets rise and fall like channels of water in a new scientific visualization. Their changing height represents pedestrian activity: the morning rush, the lunchtime peak and the quieter hours of a holiday. Alongside that view, users can open a passage through a modelled block, change the state of a shop and examine how heat moves between adjoining buildings.

These capabilities belong to the Urban Building Workbench, the latest application in The Science Infrastructures. Six commits made on 31 October and 1 November introduce urban-science and architecture tools, expand the workbench into an editable district model and reorganize its interface. The [development record](https://github.com/huangwanhong-maker/The-Science-Infrastructures/blob/8b494cd5326091e4ec747bceda12f93e5a67e540/development/release-notes/2026-10-31.md) documents the additions.

The work brings together two kinds of investigation: examining patterns in public records, and constructing scenarios whose assumptions can be changed. Keeping those activities distinguishable is central to interpreting what the software shows.

![Melbourne's centre in the Urban Building Workbench, with pedestrian rhythms shown as raised channels along streets](https://raw.githubusercontent.com/huangwanhong-maker/The-Science-Infrastructures/8b494cd5326091e4ec747bceda12f93e5a67e540/assets/gallery/urban-01-tide.jpg)

*The Street Oceanography view represents fitted pedestrian activity as a water-like height: one metre for every hundred crossings per hour. This is a display scale, not a flood model. Buildings are lowered to reveal the streets. Image: The Science Infrastructures; pedestrian data: City of Melbourne; map data: © [OpenStreetMap contributors, ODbL](https://www.openstreetmap.org/copyright).*

The workbench begins with a three-dimensional map of Melbourne's centre. Building footprints, streets, parks and water come from OpenStreetMap. Its clock follows Melbourne's local time, with sunlight calculated for the selected date and hour. The reviewed city model contains about 15,000 buildings, although most heights in this snapshot are defaults, visibly distinguished from mapped heights.

Its first plug-in, Street Oceanography, draws on the [City of Melbourne's pedestrian-counting records](https://data.melbourne.vic.gov.au/explore/dataset/pedestrian-counting-system-monthly-counts-per-hour/). It fits recurring calendar patterns to the counts, producing a baseline that rises and falls through the day and week. Users can compare that baseline with a recorded hour, or colour streets by when their usual activity peaks.

The oceanographic analogy supplies a visual language for the comparison. A street's regular rhythm becomes its tide; the difference between a recorded count and that baseline becomes its surge. In a gallery example for Christmas Day 2025, the observed levels sit well below the marks indicating the calendar-based expectation. The contrast shows where an ordinary recurring pattern fails to describe a particular day.

![Recorded pedestrian activity on Christmas Day compared with the fitted baseline](https://raw.githubusercontent.com/huangwanhong-maker/The-Science-Infrastructures/8b494cd5326091e4ec747bceda12f93e5a67e540/assets/gallery/urban-04-surge.jpg)

*Christmas Day 2025 at 13:00: the coloured channels show recorded counts, while dark marks show the fitted baseline. Their separation makes the departure visible. Image: The Science Infrastructures; pedestrian data: City of Melbourne; map data: © [OpenStreetMap contributors, ODbL](https://www.openstreetmap.org/copyright).*

Directional counts also drive an animation of movement along instrumented streets. The figures represent aggregate flows using an assumed walking speed. They do not reconstruct individual journeys. Nor do the sensors form a complete boundary around the city: a person may cross several counting lines, and some arrivals pass through none of them. The [plug-in documentation](https://github.com/huangwanhong-maker/The-Science-Infrastructures/blob/8b494cd5326091e4ec747bceda12f93e5a67e540/applications/urban-building-workbench/plugins/street-oceanography/README.md) makes these sampling limits explicit.

Other analyses compare rhythms with weather, holidays, opening hours and the mix of businesses. The city's [Census of Land Use and Employment](https://data.melbourne.vic.gov.au/explore/dataset/business-establishments-with-address-and-industry-classification/) supplies establishment locations and industry classifications. These records help connect a street's activity with its surroundings, while questions about visitors' purposes or relationships between shops remain model assumptions rather than information held by the counters.

On Swanston Street, a separate crowd model propagates pedestrian density through crossings. Walkers enter at a rate taken from a counting location, queue at red signals and advance at green. Users can increase the incoming crowd or open the carriageway to pedestrians and compare the resulting queues.

The model offers a controlled way to explore bottlenecks. Its present assumptions also explain a known limitation: walkers continue along the corridor without turning into side streets, so it can overstate flow farther along Swanston Street. Comparing such a scenario with observations would be part of evaluating its usefulness for a real intervention.

![A model of pedestrians moving through crossings on Swanston Street](https://raw.githubusercontent.com/huangwanhong-maker/The-Science-Infrastructures/8b494cd5326091e4ec747bceda12f93e5a67e540/assets/gallery/urban-05-waves.jpg)

*The Swanston Street example models queues and releases at crossings, with controls for crowd size and available walking space. The displayed walkers follow the model. Image: The Science Infrastructures; input counts: City of Melbourne; map data: © [OpenStreetMap contributors, ODbL](https://www.openstreetmap.org/copyright).*

The second plug-in, Landscape Dynamics, changes what a map can be used to investigate. It represents a district of the Hoddle Grid as connected junctions, street segments and blocks. Users can subdivide a street, open a passage through a block or join two blocks across a street. The software checks the resulting mathematical structure and retains the sequence of edits.

Users can also set the initial state: pedestrians at a junction, the warmth of a block or building, whether stores are open and whether a rule is in force. A model then runs on the edited district from a chosen hour. This makes it possible to examine changes to the layout alongside changes in its use. The [district-workspace decision](https://github.com/huangwanhong-maker/The-Science-Infrastructures/blob/8b494cd5326091e4ec747bceda12f93e5a67e540/development/decisions/0063-the-district-as-a-complex-to-work-on.md) describes the operations.

Events are recorded as part of the process. A passage may be permitted, built and subsequently recognised through use. In the declared scenario, that recognised status prevents its removal. This is an explicit modelling rule about how a place's interpretation changes its possible future; it is not a finding about how Melbourne's institutions actually behave.

A spacetime view stacks the district's successive states above the map, using height to represent time. Traffic patterns become successive layers, store openings become intervals along vertical paths, and a new passage appears from the moment it is created. The view helps readers follow changes that would be difficult to reconstruct from a single snapshot.

The workbench also examines what a simplified description leaves out. A model that removes shops from its account of street movement, for example, must still account for people who enter a shop and return later. Their delayed return gives the reduced description a memory. The accompanying mathematical analyses investigate when simplification preserves the behaviour of the specified model and when it loses relevant information.

Architecture adds another scale of interaction. In the project's district example, 440 building volumes are connected by 565 shared walls. Heat can pass between neighbours, exchange with the air and ground, and enter through modelled solar gains. Individual buildings can also be filled with generated rooms whose connections and temperatures change over a day.

Those rooms are regular layouts fitted to building geometry; they are not surveyed interiors. Material properties and other thermal conditions are declared assumptions. The implementation can keep an account of heat when rooms are combined or divided, but credible predictions for particular buildings would require better geometry, material data and comparison with measurements.

The 1 November interface revision organizes these analyses into focused tabs, with results visible first and methods, conditions and limitations available beneath them. This makes the distinction between a recorded pattern and a constructed scenario easier to follow.

The same development cycle establishes plans for six further domains: molecular science, cell biology, microbiology, physiology, developmental biology and ecology. Their directories describe scope and dependencies. They remain [planned domains](https://github.com/huangwanhong-maker/The-Science-Infrastructures/blob/8b494cd5326091e4ec747bceda12f93e5a67e540/development/decisions/0061-the-domains-of-life.md), rather than newly implemented biological simulators.

For urban research, the immediate value is a common setting in which records, assumptions and alternative layouts can be examined together. For teaching and public discussion, the visualizations could make pedestrian patterns and the consequences of a model's choices easier to understand. The reusable mathematics of connected spaces, transport and timed events also offers methods that later applications can draw on.

The workbench remains draft research software, and its landscape models use declared rates rather than rates learned from observations. Its contribution at this stage is an inspectable set of experiments: users can change a layout or assumption, follow the calculation and identify what evidence would be needed to judge the result.

---

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Email:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
