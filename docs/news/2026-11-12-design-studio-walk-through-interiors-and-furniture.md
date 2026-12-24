# Design Studio lets users furnish rooms, walk through them and check clearances

12 November 2026 · Research News

**Summary:** Noetarium’s Design Studio combines editable furniture, an eye-level walk-through and calculations of the space needed to use a room. Users can move and resize pieces, change upholstery and import models while inspecting clearance conflicts and routes from doors. The interior tools connect visual design with explicit, adjustable assumptions about movement and use.

A room can accommodate a bed and a wardrobe yet leave too little space to use either comfortably. Noetarium’s Design Studio now lets users investigate that distinction while furnishing a room and exploring it from within: objects have both a visible form and a specified area of floor needed for their use.

The interior tools, included in the project’s 12 November release, connect a floor plan to a furnished three-dimensional scene. Users can walk through the building, select a sofa from inside the living room, move it across the floor, and inspect whether the resulting arrangement leaves its requested clearance and a route from a room door. [Interior development record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/development/decisions/0096-what-stands-in-the-rooms.md)

The walk-through places the viewpoint at an eye height of 1.6 metres. A small plan shows the current position and viewing direction, helping users relate what they see to the layout above. Walls and obstructing furniture stop movement, while doors provide openings between rooms. The same building can also be viewed from above with its roof removed and walls cut low to expose the arrangement.

![An eye-level view through Design Studio’s furnished living and dining room toward the kitchen, with a small floor plan and room measurements alongside.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/assets/gallery/design-studio-07-the-living-room.jpg)

*The living room, dining area and kitchen share one editable building model. A small plan locates the viewer while the adjoining panel reports room measurements. Image: Noetarium, MIT licence; rendered demonstration.*

The catalogue contains 36 indoor furniture and fixture types, covering living rooms, dining spaces, kitchens, bedrooms, bathrooms and other uses. Eight outdoor types bring the full catalogue to 44. The furnished example house contains 29 pieces, including beds, seating, tables and kitchen elements. Each can carry its own dimensions and clearance requirements.

These dimensions also shape the supplied three-dimensional models. Making a sofa wider changes the model to match; kitchen cabinetry is constructed according to the piece’s size. Boards, tiles, woven surfaces and decorative imagery are drawn procedurally. Upholstered pieces offer colour choices, while room floors and wall finishes follow the current renderer’s rules. Arbitrary editing of every interior finish remains outside this version. [Application documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/applications/design-studio/README.md)

Furniture editing remains available inside the scene. A click selects a piece; dragging moves it over the floor, and placement near a wall can align its back to that wall. The selected object’s panel exposes its dimensions, required clear floor and available finishes. Changes can be undone, allowing users to try arrangements without losing the previous design.

![A selected sofa in Design Studio’s living room, with controls for dimensions, clear floor and upholstery colours.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/assets/gallery/design-studio-10-a-piece-in-hand.jpg)

*A sofa can be selected and edited from inside the room. Its panel combines appearance and dimensions with the clear floor it requires and the result of placement checks. Image: Noetarium, MIT licence.*

The analytical side asks four questions about an indoor piece: whether its footprint stays within its room, whether it overlaps an obstruction, whether its requested use space remains free, and whether that space can be reached from a room door. Door checks also examine obstructions near the swing and the space needed to stand behind it.

In the gallery demonstration, moving a wardrobe to the foot of a double bed produces two findings. The wardrobe occupies part of the bed’s requested clear floor, and the bed occupies part of the wardrobe’s. Both are highlighted on the plan, with the affected spaces outlined and the reasons written beside them. This gives the user a specific conflict to resolve by moving a piece, changing its dimensions or reconsidering the requested clearance.

![A plan highlighting a bed and wardrobe whose requested use spaces are obstructed by one another.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/assets/gallery/design-studio-04-what-stands-in-the-rooms.jpg)

*The wardrobe and bed fit physically into the bedroom but obstruct each other’s requested use space. The highlighted clearances are editable catalogue defaults. Image: Noetarium, MIT licence.*

Reachability is calculated by representing a person as a disc of adjustable diameter moving through free floor space. The current method samples that floor on a five-centimetre grid and identifies the connected areas reachable from a room’s doors. Narrow gaps close to the grid resolution can be classified either way. The default person width and furniture clearances are design assumptions, and the method does not assess wheelchair turning or certify accessibility. [Calculation method](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/domains/architecture/interior/include/architecture/interior/interior.hpp)

Users can bring in their own models as binary glTF files. The studio reads their dimensions and displays them in place of a catalogue model, although the calculation continues to represent each piece by a rectangular footprint. A detailed curved chair therefore does not acquire a correspondingly detailed collision boundary. The current model also cannot represent a stool tucked beneath a counter as two objects sharing floor space at different heights.

The work draws on an established research tradition. A 2011 study by Paul Merrell and colleagues demonstrated interactive furniture-layout suggestions based on interior-design guidelines. Noetarium’s development record cites that work; its present release concentrates on direct editing, inspection and geometric checks. Automated layout assistants remain a later stage. [Original research](https://graphics.stanford.edu/projects/furniture/)

For research and teaching, the useful connection is between what a room looks like and what its geometry permits. A learner can compare alternative layouts, vary the assumed space needed to pass, and inspect which objects become difficult to reach. Because the calculations are implemented in a reusable architecture module, future studies could compare different clearance rules or test the simplified movement model against observed behaviour.

For households and designers, the potential is an earlier, more concrete conversation about daily use: where someone stands at a counter, how a door opens beside furniture, or what remains passable after adding storage. Those benefits have not yet been established through a user study of this release. The draft provides the editable environment and explicit checks needed to begin that investigation. Lighting shown in these interior views is illustrative; fixture connections to water, drainage, power and ventilation remain future work.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
