# Noetarium’s Design Studio links floor plans, furniture clearances and street sunlight

12 November 2026 · Research News

**Summary:** Noetarium has introduced Design Studio, where users draw and furnish a building while examining room dimensions, circulation, daylight and material quantities. The same design can be placed among mapped neighbours and connected to a street layout, allowing changes to building heights and public space to be explored through explicit geometric and sunlight calculations.

A wardrobe that leaves too little room beside a bed, a bedroom made too small by moving a wall, or a taller neighbour that shades a footpath: Noetarium’s new Design Studio brings these questions into one editable model of a building and its surroundings.

Committed on 12 November, the application lets users draw a building storey by storey, furnish its rooms, choose its roof and exterior, and inspect it through plans, elevations and a walk-through view. As the design changes, calculations report what those choices do to the spaces and their performance. [Release notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/development/release-notes/2026-11-12.md)

The approach begins with walls. Rooms are derived from the enclosed spaces those walls form, allowing shared boundaries, doors and connections to remain part of the same geometry. The studio measures floor areas inside the walls, window and openable areas, and routes between spaces. A user’s brief can specify the spaces wanted and how they should relate; the application reports which statements the drawing satisfies.

One gallery example shows the consequence of moving a bedroom wall. The brief asks for three bedrooms of at least nine square metres, but the edited plan provides only two that meet that request. The application identifies the shortfall, and undo restores the earlier arrangement. The requirement belongs to the example’s brief, rather than a universal definition of an acceptable bedroom. [Plan and brief](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/development/decisions/0095-the-design-studio.md)

The exterior is calculated from the drawing too. Users can select flat, shed, gabled or hipped roofs, change pitch and eaves, and choose cladding and roof finishes. Roof areas, heights and the walls beneath the roof follow those choices. Four elevations show the building’s sides at a common scale, while the three-dimensional view exposes how its openings, furnished rooms and garden fit together.

![Design Studio showing a furnished house with weatherboard walls, a tiled gabled roof and a panel of roof dimensions and finishes.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/assets/gallery/design-studio-16-from-the-street.jpg)

*The example house’s roof, exterior walls and openings follow its editable design. The panel reports roof area and height alongside choices of pitch, eaves and materials. Image: Noetarium, MIT licence; a software-rendered example, not a completed building.*

Inside, a catalogue provides 44 kinds of furniture, fixtures and garden objects. Each indoor piece has dimensions and a specified area of clear floor needed for use. The studio checks whether it fits within its room, overlaps another obstruction, has usable clearance and can be reached from a room door. In the wardrobe example, both the wardrobe and bed are highlighted because each occupies space the other needs.

Users can inspect and move pieces from inside the virtual building, or import their own binary glTF models. The clearance calculation still treats a piece as a rectangular footprint. Movement checks use a person of adjustable width on a five-centimetre grid; catalogue clearances are editable design defaults. They do not establish compliance with accessibility standards. [Interior methods](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/development/decisions/0096-what-stands-in-the-rooms.md)

![A plan highlighting a wardrobe and double bed whose required clear floor areas are obstructed.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/assets/gallery/design-studio-04-what-stands-in-the-rooms.jpg)

*Moving a wardrobe to the foot of the bed creates two clearance findings. Dashed outlines show the floor space requested by the furniture defaults; the panel explains the conflict. Image: Noetarium, MIT licence.*

The building can also acquire a geographic setting. A selected location brings in nearby buildings and roads from Overture Maps, while the user draws the lot boundary. The gallery demonstrates the workflow in Kyoto and Brooklyn. Where a neighbour lacks height information, the studio assumes six metres and labels the assumption. Overture’s schema makes height optional, so the surrounding geometry is not a uniformly surveyed model. [Application documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/applications/design-studio/README.md), [Overture building data](https://docs.overturemaps.org/schema/reference/buildings/building/)

With that setting, the studio calculates window sunlight for a selected day, visible sky and an estimated average daylight factor for each room. Daylight factor compares indoor illumination from the sky with an unobstructed outdoor reference; direct sunlight is considered separately. The current room calculation uses a simplified formula and declared glazing and surface properties. It does not reproduce the detailed distribution of light throughout a room. [Window calculations](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/development/decisions/0097-the-shell-of-a-drawn-building.md), [CIE definition](https://cie.co.at/eilvterm/17-29-121)

The street view extends the same investigation into public space. Users can lay out footpaths, cycle tracks, verges, traffic lanes, parking and public-transport space across a street. Sections show the buildings on either side, the space between their faces and the Sun’s direction. An accompanying view follows the street’s length, displaying building positions and estimated footpath sunlight. The measured gap between buildings does not establish ownership or the legal road boundary.

The software also asks how high an individual building could rise while preserving a chosen minimum of sunlight at footpath points that already meet it. In the Carroll Street demonstration, changing one neighbour’s modelled height from 14.8 to 30 metres reduces mean sunlight on one footpath from 1.24 to 1.11 hours on the selected December day. These are scenario results using the mapped surroundings and calculation assumptions. [Street methods and demonstration](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/docs/gallery.md#29-a-building-drawn-by-hand)

![Design Studio’s Carroll Street section, showing buildings, footpaths, verges and lanes, with a sunlight ray and a view along the street beneath.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ac0f7c344486b97fa61645c41b3dc4afef8e52cb/assets/gallery/design-studio-22-the-street-in-section.jpg)

*A section through the Brooklyn example connects a manually arranged street layout with surrounding building geometry. The lower view follows a 240-metre stretch. Image: Noetarium, MIT licence; buildings and ways: Overture Maps Foundation and © OpenStreetMap contributors, ODbL.*

Those height limits apply one building at a time, with the others held fixed. Raising several together can produce a different shadow pattern. The current calculations also omit roof volumes above wall height from obstruction tests, and the street analysis leaves out shade from trees and awnings. A tree visible in the scene therefore does not imply that its shadow enters the numerical result.

Other panels report material quantities, costs as ranges and heat transmission through the building fabric. The supplied cost rates are assumptions without an external pricing source. Rule sets are stored as files and report findings individually, but the included Victorian examples have not been checked clause by clause against official provisions. Their findings cannot establish regulatory approval. Detailed annual energy analysis, equipment networks and automated design assistants remain future work.

For research and education, the contribution is a shared design that connects geometry, human movement, building physics and geographic context. A changed wall can be examined through several consequences without rebuilding the example for each question. The underlying architecture and street calculations are exposed through reusable APIs, supporting further studies and comparisons with more detailed methods.

The potential public value is similarly practical: residents, students and designers could explore how a proposal affects usable rooms and the street outside, with assumptions available for discussion. The current release is draft software. Its next scientific challenge is to test those connected calculations against measured buildings and established reference methods, while preserving the ability to inspect how each result was obtained.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
