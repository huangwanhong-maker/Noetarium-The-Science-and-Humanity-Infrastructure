# Archive Studio links documents, media and social research in one workspace

15 November 2026 · Research News

**Summary:** Noetarium’s new Archive Studio brings documents, images, recordings and tables into a shared research workspace. Users can annotate specific passages or regions, connect descriptions as linked data, query relationships and check metadata against declared rules. A catalogue view also brings social-science study descriptions into the same project.

Noetarium has introduced Archive Studio, an application for working with collections whose evidence takes several forms. A researcher can open a document, mark a region of an image or a passage in a recording, and connect those materials through descriptions that can be searched, checked and explored as a graph.

Committed on 15 November, the studio gives the project’s recently introduced linked-data library, symploke, a graphical workspace. It brings together three principal views: an archive of holdings, a graph of their descriptions and relationships, and a catalogue of social-science studies. [Archive Studio documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/d3899a626da91efc2d0c9442b71875c1ac2b2f75/applications/archive-studio/README.md).

The supplied demonstration, *Papers of the reading room*, contains four holdings: committee minutes, a room plan, a table of readers and a synthesised sound. The collection is invented throughout. Its purpose is to show how different materials can be kept, described and examined together.

![Archive Studio displays an invented collection as cards containing a waveform, committee minutes, a room plan and a table.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/d3899a626da91efc2d0c9442b71875c1ac2b2f75/assets/gallery/archive-studio-01-wall.jpg)

*The demonstration archive presents each holding in a form suited to its contents. The minutes, plan and table are fictional; the sound is synthesised. Screenshot: Noetarium, MIT licence.*

The archive view presents holdings as a wall of previews. Images appear as images, sound as waveforms, text through its opening lines and tables through their first rows. Selecting an item opens a reading view beside its descriptive record.

Fields such as title, creator, date, subject and rights use Dublin Core terms. An edit changes the underlying linked-data statements, and descriptive changes can be undone. Relationships can identify, for example, the collection an item belongs to or another holding to which it relates.

The same view lets a user recalculate a file’s SHA-256 hash and compare it with the digest recorded when the file entered the project. A match establishes that the bytes agree with that stored reference. It does not establish whether the document’s contents are accurate or its claimed provenance is genuine. [Holding and description implementation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/d3899a626da91efc2d0c9442b71875c1ac2b2f75/applications/archive-studio/archive.py).

Annotations make the connection between interpretation and source material more precise. On an image, a note can refer to a rectangular region. In audio or video, it can refer to a time span. In text, it can identify a passage.

![The invented room plan is open beside its descriptive record, a file-integrity check and an annotation identifying the map cases.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/d3899a626da91efc2d0c9442b71875c1ac2b2f75/assets/gallery/archive-studio-02-plan.jpg)

*An annotation marks a specific part of the plan, while the accompanying record links the image to the invented committee minutes. The displayed integrity check concerns the file’s bytes. Screenshot: Noetarium, MIT licence.*

The example marks the map cases on the room plan, highlights a statement about access to parish registers in the minutes, and identifies the second tone in the synthetic recording. These notes are stored as linked data alongside the holdings’ descriptions.

The implementation follows the W3C Web Annotation model, which provides a structure for associating a comment or other content with a resource or a selected part of it. That shared representation is intended to support reuse across software. Archive Studio currently stores its annotations in RDF files; full interchange with other annotation systems has not been demonstrated in this release. [W3C annotation model](https://www.w3.org/TR/annotation-model/).

The graph view exposes this structure directly. Holdings, people, collections and annotations appear as connected nodes. Selecting a node opens its statements and actions in place, allowing a researcher to follow a relationship, add a statement or remove one.

A query panel uses the supported SPARQL capabilities of symploke to retrieve information from the graph. The demonstration asks for holdings’ titles and makers, returns a table and highlights the resources matched by the query. A separate panel shows conclusions derived under the supported inference rules, drawing them with dashed links and identifying the rule used. [Studio design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/d3899a626da91efc2d0c9442b71875c1ac2b2f75/development/decisions/0119-the-archive-studio.md).

The validation view provides a particularly concrete example of the approach. The demonstration deliberately gives its synthetic sound the date “spring 1931” and leaves the table without a named creator. Its example description rules require a creator and permit dates in specified numeric formats. The checker therefore reports two failures and highlights the affected holdings.

![The graph’s validation panel identifies a date-format mismatch and a missing creator in the invented archive.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/d3899a626da91efc2d0c9442b71875c1ac2b2f75/assets/gallery/archive-studio-07-shapes.jpg)

*Two deliberately planted metadata faults are reported against the example’s declared rules. The graph highlights the associated holdings. Screenshot: Noetarium, MIT licence.*

Those rules are expressed using SHACL, the W3C language for checking RDF graphs against declared conditions. Here, the date test checks a text pattern; it does not decide whether a date is historically correct. An archive using approximate dates would need description rules suited to that purpose. [W3C SHACL specification](https://www.w3.org/TR/shacl/), [example validation rules](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/d3899a626da91efc2d0c9442b71875c1ac2b2f75/applications/archive-studio/examples/reading-room/linked/shapes.ttl).

The text editor addresses a different kind of error. It parses a linked-data file before saving it and reports the line and column when the syntax is invalid. Together, syntax checks and declared description rules help distinguish a file that cannot be read from a record that can be read but does not meet the project’s requirements.

A catalogue view extends the workspace towards social research. It searches study descriptions already harvested from the CESSDA Data Catalogue into the local cache. Users can follow a description to its originating archive or take its metadata into the current project.

Imported descriptions are written using DISCO, a vocabulary for discovering research studies, together with Dublin Core terms. They then become available to the project’s graph and queries. This imports a study’s description, not its underlying research data; access to those data remains with the originating archive. [Catalogue implementation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/d3899a626da91efc2d0c9442b71875c1ac2b2f75/applications/archive-studio/src/catalogue.js).

The studio also shares the project, table, map, chart and board infrastructure used by Noetarium’s other studios. More specialised integrations remain planned, including qualitative coding and comparative analysis, dataset harmonisation, and archeion’s archival arrangement, custody and transfer packages. Collaboration by several people on one archive and IIIF support for image collections are also outside the current release.

A companion commit announces online access to five existing applications: the Urban Science Workbench, Urban Studio, Economy Atlas, Market Studio and Design Studio. The release describes the public studio examples as read-only; keeping projects and running tools or custom scripts requires a local installation. Archive Studio itself is introduced as a locally run application. [Release and access notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/d3899a626da91efc2d0c9442b71875c1ac2b2f75/development/release-notes/2026-11-15.md).

For researchers and cultural institutions, the prospective value is continuity between a source, an annotation and the wider record. A comment on a drawing can remain attached to its region while participating in the same queries as the drawing’s creator, collection and related documents. Study descriptions can be considered alongside those materials without being confused with the data they describe.

The committed examples and software checks demonstrate these workflows on a small constructed collection. Evaluation with larger collections and working researchers remains ahead. The release nevertheless provides a concrete workspace in which to develop that research: one where materials can be read closely and their descriptions examined together.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

