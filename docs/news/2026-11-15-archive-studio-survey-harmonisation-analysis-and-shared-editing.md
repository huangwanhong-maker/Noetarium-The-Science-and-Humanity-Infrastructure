# Archive Studio adds survey harmonisation, analysis tools and shared editing

15 November 2026 · Research News

**Summary:** Noetarium has expanded Archive Studio with survey codebooks, category harmonisation, qualitative and statistical tools, and editing by several people. The update also adds high-resolution image viewing, archival description standards and custody checks, bringing source inspection and analysis into the same project while recording who changed what.

Researchers using Noetarium’s Archive Studio can now compare survey definitions, code text passages and run analyses alongside the materials they are studying. New collaboration features let several people describe and examine a collection together, with roles and a journal recording their changes.

The update, committed on 15 November, extends the studio introduced earlier that day. It connects existing archival and analytical libraries to the interface, adds tiled image viewing and recognised description formats, and introduces dedicated Arrangement and Datasets views. [Release notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/03d4a4ce6e2791f555ca6d06bca67af4593dc54d/development/release-notes/2026-11-15.md).

Its expanded demonstration remains deliberately fictional. *Papers of the reading room* now includes two survey waves with codebooks, comparative data on reading rooms, text coded by two people, and a large register image generated for the example. Planted inconsistencies show what the checks can detect.

The image viewer is one visible change. A 4,800-by-3,400-pixel imitation register can be examined in tiles, allowing readers to move between the whole page and details at the source image’s resolution.

![Archive Studio displays a close view of a synthetic register beside its descriptive record and recorded custody.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/03d4a4ce6e2791f555ca6d06bca67af4593dc54d/assets/gallery/archive-studio-11-deep-zoom.jpg)

*The register was generated for the demonstration. Tiled viewing exposes detail already present in the image; it does not reconstruct a historical document. Screenshot: Noetarium, MIT licence.*

The implementation uses the International Image Interoperability Framework, or IIIF. Its Image API specifies requests for regions, sizes and other image transformations, while its Presentation API describes how digital objects and their parts are presented. Archive Studio can serve its images through IIIF and import supported manifests with images and annotations. [IIIF Image API](https://iiif.io/api/image/3.0/), [Presentation API](https://iiif.io/api/presentation/3.0/).

Description forms now offer Records in Contexts and CIDOC CRM alongside Dublin Core. The forms are generated from declared graph constraints, so the same definitions guide entry and check the resulting descriptions. A creator can, for example, be recorded through a production event, preserving a relationship more specific than a name in an isolated field. [Design record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/03d4a4ce6e2791f555ca6d06bca67af4593dc54d/development/decisions/0120-the-archive-studio-continued.md).

Archival organisation also becomes visible. The Arrangement view presents a hierarchy of collections, series, files and items. The example includes a file whose end date falls after that of its containing series; the checker identifies the affected unit. Finding aids can be imported or exported in EAD, and selected material can be packaged in BagIt for transfer.

Custody records are checked handover by handover. Another planted fault names a person transferring a holding they were never recorded as possessing. The studio identifies the break rather than silently treating the chain as intact. This tests consistency with the supplied custody record and file digests; it cannot independently establish that the recorded handovers occurred.

For social researchers, the new Datasets view addresses a different source of uncertainty: what a table’s values actually mean.

A codebook can be drafted from a table, edited, or imported from DDI-Codebook 2.5. It describes variables, response categories, missing values and other constraints. The studio compares the table with that description cell by cell and displays frequencies.

In the fictional 1932 survey, satisfaction is coded from 1 to 5, with 9 declared as “no answer”. One response contains 7. The checker identifies that undeclared value while treating 9 as a recognised missing response. This separates a documented absence from a value that does not fit the coding scheme.

The second survey illustrates why matching column names is insufficient for comparison. The earlier survey records “purpose”; the later one uses “reason” and adds “teaching” as a separate category.

![Two fictional survey variables are matched through a correspondence grid, producing four shared categories.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/03d4a4ce6e2791f555ca6d06bca67af4593dc54d/assets/gallery/archive-studio-19-harmonise.jpg)

*The researcher’s declared correspondence joins the later survey’s study and teaching categories in the common classification. The original categories remain visible in the mapping. Screenshot: Noetarium, MIT licence.*

The harmonisation interface lets researchers specify which categories should correspond. In the example, the earlier “study” category is linked to both “study” and “teaching” in the later survey. The software derives four common categories from those choices.

The consequence is explicit: the common classification cannot preserve the later survey’s distinction between studying and teaching. The calculation supplies a mapping consistent with the declared correspondence; judging whether that correspondence is substantively justified remains the researcher’s task. [Dataset implementation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/03d4a4ce6e2791f555ca6d06bca67af4593dc54d/applications/archive-studio/datasets.py).

The studio also brings analytical tools into the project. Qualitative comparative analysis, or QCA, examines combinations of conditions across cases. Other tools support set calibration, concept lattices, case comparisons and weighing rival explanations.

The demonstration contains 20 invented reading rooms described by conditions such as evening opening, heating, staffing and a catalogue. Its QCA output identifies two combinations: evening opening with heating, or a catalogue with staff. Those patterns were deliberately built into the example data. Recovering them demonstrates the workflow and provides a software check; it is not a finding about what makes real libraries well used.

![Archive Studio shows comparative-analysis solutions for the invented reading-room dataset, including consistency and coverage.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/03d4a4ce6e2791f555ca6d06bca67af4593dc54d/assets/gallery/archive-studio-20-qca.jpg)

*The displayed combinations reproduce the constructed example. Results depend on the supplied memberships and analysis settings. Screenshot: Noetarium, MIT licence.*

The QCA tool retains alternative minimal models where they occur and reports the cases, consistency and coverage associated with its solutions. Researchers set the conditions and thresholds rather than having those choices concealed in the output. [QCA tool](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/03d4a4ce6e2791f555ca6d06bca67af4593dc54d/applications/archive-studio/tools/cases/qca.py).

Text analysis is tied to the reading views. A researcher can code a passage and retain who assigned the code; the resulting records can be analysed for agreement between coders and patterns across cases. The example deliberately gives its two coders disagreements.

Statistical tools include scale reliability, item response theory, factor analysis, latent classes and linear mixed models. A disclosure-checking tool groups records by selected identifying attributes and reports whether the groups meet a chosen k-anonymity threshold. That is a specific diagnostic, not a general guarantee that a dataset is safe to release. [Application documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/03d4a4ce6e2791f555ca6d06bca67af4593dc54d/applications/archive-studio/README.md).

Shared editing adds a social dimension to this work. When enabled, readers can view the archive, contributors can describe and annotate it, and keepers can also arrange holdings and invite others. Pages show who is present and receive notifications of changes.

Edits to the same linked-data file are merged through added and removed statements. This can retain separate contributions without replacing the whole file, although combining statements does not resolve disagreements about their meaning. The project journal records who changed what, with entries linked by hashes so that inconsistencies in the recorded chain can be checked.

JSON-LD support adds another route for reading and exporting linked data. The integration still has limits: general accounts, per-holding access and retention rules, IIIF search and authentication, and some JSON-LD operations remain unfinished.

For future research, the potential lies in keeping preparation decisions close to their consequences. A disputed transcription, a revised code, a merged survey category or a broken custody chain can be examined within the same project as an analysis. That could make collaborative interpretation easier to review and reproduce.

The current evidence consists of constructed examples and project software checks. Evaluation on real collections, larger datasets and sustained collaborative use remains necessary to establish how well the studio serves those aims.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

