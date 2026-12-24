# Noetarium learns street patterns, generates layouts and analyses building shapes

8 November 2026 · Research News

**Summary:** Noetarium’s new Geometric syntax tool identifies repeated street patterns, reconstructs their organisation and generates alternative networks. It also analyses blocks and building footprints as arrangements of triangles. Powered by the new syntaxis library, the update makes learned rules and parsing steps visible, while documenting limits in geometric matching, data coverage and interpretation.

Noetarium has added a tool that learns repeated patterns in street networks and turns them into geometric rules. The new Geometric syntax plug-in can replay how those rules describe a place, test them against another network and generate alternative layouts. A companion analysis breaks city blocks and building footprints into triangles to examine how their shapes fit together.

The update connects a new mathematical library, syntaxis, with Noetarium’s urban-science and architecture components and its existing 3D workbench. In a gallery demonstration covering a 500-metre radius around central Melbourne, the tool learns 24 rules from a graph containing 1,329 nodes and 1,193 segments. Replaying the recorded derivation recovers every connection in that input graph. [Development record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/7a23ac45a6af170617eaa286a0186874bd8caa68/development/decisions/0083-syntaxis-grammars-whose-words-are-geometric.md)

![Melbourne’s street graph with coloured rule instances and a panel showing the learned grammar.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/7a23ac45a6af170617eaa286a0186874bd8caa68/assets/gallery/syntax-01-derivation.jpg)

*The Melbourne demonstration identifies 24 rules. Coloured columns mark where rules were applied, while the panel shows their patterns and a tree of the derivation. The columns are analytical marks, not proposed buildings. Image: Noetarium.*

A geometric grammar describes how small arrangements of points and connections can be combined into larger structures. Here, a pattern can recur at a different position, orientation or scale and still be recognised as the same form. The software searches for repeated arrangements, replaces them with compact symbols, and continues looking for patterns among the resulting parts.

The work develops Wanhong Huang’s preliminary G³ geometric graph grammar project within Noetarium’s architecture. Its methodological starting point includes the 2016 research *Learning Geometric Graph Grammars* by Marek Fišer and colleagues, which demonstrated learning and generating geometric structures from graph patterns, including urban networks. The new implementation adds probabilistic generation, geometric context conditions and analysis of triangle arrangements. [Project provenance](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/7a23ac45a6af170617eaa286a0186874bd8caa68/development/decisions/0083-syntaxis-grammars-whose-words-are-geometric.md); [Original research](https://www.cs.purdue.edu/cgvlab/www/resources/papers/Fiser-2016-Learning_Geometric_Graph_Grammars.pdf)

The Melbourne example illustrates how the compression works. Under the library’s measure—counting nodes and edges in the remaining graph and its rules—the description is 74% of the original graph’s size. This measures compactness of the structural representation. It does not measure the size of a saved file, and the method does not guarantee the shortest possible description.

Users can watch the process rather than seeing only its final score. A slider moves through the recorded steps, highlighting the street segments involved and showing where each rule was applied. Grammars, derivations and parsing results can be saved. This makes it possible to examine which patterns produced a result and to retain that explanation alongside the output.

The tool also moves beyond describing a single network. Rules with similar shapes can be grouped into categories and assigned probabilities based on how often they were used. Sampling these alternatives produces new geometric networks. A context-aware mode conditions choices on the parent category and rejects proposed additions that would cross existing edges. These are candidate structures generated from learned rules; their traffic performance, accessibility and engineering feasibility still require separate evaluation.

Blocks and buildings receive a different representation. The update adds polygon triangulation to Noetarium’s geometry library, physis. The workbench uses this to divide outlines into triangles and classify their shapes by angles, using 15-degree bins in the illustrated examples. It then examines which triangle classes occur and how they attach to neighbouring pieces.

![Melbourne blocks divided into coloured triangles, with a panel describing their shape classes and information measures.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/7a23ac45a6af170617eaa286a0186874bd8caa68/assets/gallery/syntax-04-blocks.jpg)

*Blocks become arrangements of triangle classes. The illustrated sample contains 335 triangles in 22 classes; the panel also reports excluded faces and the outcome of generating a new patch. Colours describe geometric classes, not land use or neighbourhood quality. Image: Noetarium.*

This representation gives the software a way to quantify local regularity. In the illustrated block sample, the neighbouring triangle and attachment position provide about 1.5 bits of information about a triangle’s class. In a separate building-footprint example, the corresponding value is about 0.8 bits. The figures describe dependence within those particular geometric representations; they are not general scores of urban order, beauty or liveability.

The same learned relationships can generate new patches of triangles. The software reports how many attempts it made and whether it reached the requested size. In the block screenshot, none of 400 draws reached the target, so the largest patch is shown. Reporting that outcome helps distinguish a selected illustration from a typical or guaranteed result of the model. [Plug-in methods and limitations](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/7a23ac45a6af170617eaa286a0186874bd8caa68/applications/urban-science-workbench/plugins/syntax/README.md)

A separate syntax analyser exposes the underlying mathematics through controlled examples. It can learn from repeating structures, parse rotated and enlarged copies, and display the resulting hierarchy. Another demonstration begins with one triangle, applies several subdivision rules, and recovers a sequence of construction steps from the final pieces.

![The syntax analyser reconstructs a hierarchy from a synthetic arrangement of triangles.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/7a23ac45a6af170617eaa286a0186874bd8caa68/assets/gallery/syntax-08-triangles.jpg)

*An explicitly generated example contains 82 triangles formed by three kinds of subdivision. The analyser works backwards through the pieces and recovers the original triangle. This is a mathematical demonstration, not an inferred history of Melbourne’s development. Image: Noetarium.*

These capabilities are supplied by syntaxis, Noetarium’s ninth foundation library. Its initial release contains seven modules and is written in C++20 under the MIT licence. The project reports 70 checks, including replay of learned structures, recognition after rotation and rescaling, and recovery of triangle constructions. These checks concern the implementation on specified examples, rather than independent validation of its usefulness for planning. [Syntaxis documentation](https://github.com/huangwanhong-maker/syntaxis/blob/5cb14015f294ab654314a1bff9fda2e888cc2685/README.md)

Several limitations affect how results should be read. Matching depends on a geometric tolerance, and rounding can cause similar patterns to receive different classifications. The parser makes greedy choices: failing to derive a structure does not prove that no valid derivation exists. Footprints currently omit courtyard holes, and self-crossing outlines are excluded and counted. Bridges and other crossings without shared junctions can also complicate interpreting graph faces as actual city blocks. Information estimates become unreliable when the relevant configurations occur only rarely. [Theory and assumptions](https://github.com/huangwanhong-maker/syntaxis/blob/5cb14015f294ab654314a1bff9fda2e888cc2685/docs/theory.md)

For urban research, the opportunity is to turn visual impressions of repetition into explicit, inspectable questions. Researchers could compare which motifs recur across neighbourhoods, examine how a grammar learned in one place describes another, or test how conclusions change with the study boundary and matching tolerance.

For design and public discussion, the potential benefit is a clearer account of how an alternative layout was produced. A generated pattern can be traced to rules and choices that people can inspect. Assessing whether that pattern serves residents would require additional evidence about access, safety, environmental conditions and local priorities.

The architecture leaves room for wider scientific use. Molecular graphs and three-dimensional complexes are proposed future applications, while a complete parser for small inputs remains planned. Conventional Space Syntax measures of street integration and choice are also listed as subsequent urban-science work. The present release establishes an exploratory system for learning, generating and explaining geometric structure, with its rules visible on the map.

*Image credits: Noetarium: The Science and Humanity Infrastructure. Geographic sources credited in the screenshots include Overture Maps Foundation, OpenStreetMap contributors, Google Open Buildings, Microsoft, JRC GHS-BUILT-H, EOX Sentinel-2 cloudless, NASA Black Marble, Mapzen terrain and ETOPO 2022. Underlying data retain their respective licences.*

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
