# Noetarium adds evidence tracing, policy analysis and linked data tools

15 November 2026 · Research News

**Summary:** Noetarium has added research libraries for preserving records, checking reasoning, tracing evidence and comparing policy choices. New tools also support qualitative case analysis, social-science data archives and linked data. Worked examples show how conclusions depend on document custody, interpretations of rules and the value of gathering further evidence.

Noetarium has expanded its open-source infrastructure with tools for a central problem shared by science, law and public policy: showing how a conclusion depends on the records, assumptions and interpretations behind it.

The latest commits add libraries for formal reasoning, evidence analysis, archival preservation, case-oriented inquiry and linked data, together with new law and policy domains. The work provides reusable computational components for future research applications. The dedicated social-data and legal workbenches remain to be built. [Release notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/258ba897af49c53732bee2b88d29497694ccfc09/development/release-notes/2026-11-15.md).

One illustrative software test follows a scanned deed through a recorded chain of custody. With the expected handovers intact, the evidence model supports a claim that the deed was signed. When a handover is changed to name someone who did not hold the document, the archive check fails and the model withdraws that support. A second exhibit with an intact chain can support the claim again.

This is a constructed test, not a real legal finding. Its significance is the connection it demonstrates: a problem in a source record can change the reasoning that depends on it, while the problematic exhibit remains available for inspection. [Exhibit example](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/258ba897af49c53732bee2b88d29497694ccfc09/domains/law/exhibits/tests/check_exhibits.cpp).

The new archival library, *archeion*, supplies the underlying tools. It checks files against their recorded hashes, follows custody and provenance, maintains journals in which alterations can be detected, and packages holdings for transfer. It also applies declared access and retention rules. These checks concern the integrity and recorded history of materials; deciding what a document establishes requires a further evidential argument.

![An illustrative legal record connects claims, documentary traces, holdings, procedural standing and a proceeding.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/258ba897af49c53732bee2b88d29497694ccfc09/assets/gallery/law-03-sample.jpg)

*The example separates claims from the materials held about them. Its diagram reports structural checks on the record’s organisation, not verification of the events described. Figure: Noetarium, MIT licence.*

The law domain preserves that distinction in its data model. It separates an occurrence, a finding produced through a procedure, and the documentary traces kept in an archive. A fact can carry several kinds of description at once, including its role in reasoning and its procedural standing.

The schema also distinguishes how a finding was reached. An admission and a finding based on proof can lead to the same recorded status through different routes. Category-theory checks examine whether records respect the schema’s relationships. Other modules test a docket against declared procedural rules and compare new decisions with a model of precedent. The rules and standards are supplied by the caller; the library does not encode a universal account of legal practice. [Law documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/258ba897af49c53732bee2b88d29497694ccfc09/domains/law/README.md).

![A diagram shows the declared routes from allegation through admission, presumption or proof to a finding and final status.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/258ba897af49c53732bee2b88d29497694ccfc09/assets/gallery/law-02-standing.jpg)

*Different routes to a finding remain distinct in the project’s formal schema. The diagram is a computational model of procedural standing, not a statement of any jurisdiction’s rules. Figure: Noetarium, MIT licence.*

Formal reasoning is handled by *apodeixis*. It checks derivations step by step against declared rules and can supply countermodels for supported classes of logical problem. It also examines what follows under different interpretations of an open term.

An illustrative rule about vehicles in a park, for example, can produce different outcomes for a bicycle depending on how “vehicle” is defined. The software identifies which readings support a conclusion. It labels a conclusion clear, arguable or untenable according to whether it follows under all, some or none of the admissible interpretations. Those labels describe the formalised case and its assumptions. [Logic library](https://github.com/huangwanhong-maker/apodeixis/blob/62a252118f769757448245972d2726023d6e7fa5/README.md).

The companion evidence library, *tekmerion*, links reports to their sources and the reasoning they support. It can compare explanatory scenarios, identify conflicting temporal statements and organise systematic reviews, including screening disagreements, extraction and updates. A new interface can request interpretations from a language model, but accepted responses remain attributed proposals. Checking that an answer uses the permitted readings does not establish that its interpretation is correct. [Evidence and interpretation design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/258ba897af49c53732bee2b88d29497694ccfc09/development/decisions/0114-evidence-based-policy-and-interpretation-by-models.md).

The policy domain applies these ideas to decisions about interventions. A theory of change records the steps through which an intervention is expected to produce an outcome, the evidence for each link and the conditions it needs. The software identifies weak links and gaps, combines study estimates, and records the argument for applying findings in a different setting.

Its decision tools then compare acting, rejecting an intervention or studying it first. A hypothetical school-meals example in the checks illustrates the trade-off: under one set of assumptions, uncertainty makes further study worthwhile; when waiting becomes sufficiently costly, acting immediately is preferred. These are conditional model results, not evidence about an actual school-meals programme. Costs, outcome values, effect uncertainty and discount rates are inputs that analysts must state. [Policy methods and checks](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/258ba897af49c53732bee2b88d29497694ccfc09/domains/policy/README.md).

The social-science additions broaden the kinds of evidence that can enter such work. *Zetesis* supports qualitative comparative analysis, coding passages, constructing concepts and typologies, selecting cases and tracing possible mechanisms within them. Its comparative analysis retains alternative equally minimal solutions, making it possible to inspect explanations that fit the declared criteria rather than silently selecting one.

Researchers supply the coding definitions, calibration anchors, thresholds and expectations. The resulting calculations make those choices inspectable; they do not remove the interpretive work of defining a case or judging a source. [Case-oriented inquiry library](https://github.com/huangwanhong-maker/zetesis/blob/ec185f3171de0f4232e439b4dd0428000d08f38a/README.md).

Quantitative additions include static tax-and-benefit microsimulation, psychometric models, mixed and latent-variable models, and estimates for areas with small survey samples. The microsimulation, for example, can compare declared tax or benefit rules on a weighted household sample while holding incomes and behaviour fixed.

Supporting data tools describe variables in codebooks, check files against those descriptions, compare dataset versions and record information lost when categories are harmonised. A new harvester retrieves study descriptions from the CESSDA Data Catalogue using its documented OAI-PMH endpoint. This provides discovery metadata; access to the underlying research data remains separate. [Social-science infrastructure design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/258ba897af49c53732bee2b88d29497694ccfc09/development/decisions/0116-the-layers-beneath-social-analysis-and-policy.md), [CESSDA endpoint documentation](https://datacatalogue.cessda.eu/documentation/oai-pmh-api.html).

The newest library, *symploke*, addresses how descriptions can be connected across collections. It implements tools for RDF, the established framework for expressing relationships between resources such as people, documents, objects and concepts. Shared identifiers and explicit relationships provide a basis for querying information across datasets. [W3C RDF primer](https://www.w3.org/TR/rdf11-primer/).

Symploke reads and writes several RDF formats, supports a core subset of SPARQL queries, checks declared constraints on graphs, and retains derivations for conclusions produced by its supported inference rules. Graph edits can be undone. The implementation is still partial: JSON-LD and SPARQL Update are among the planned additions, and the combined social-data and linked-data studio is a next step. [Linked-data design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/258ba897af49c53732bee2b88d29497694ccfc09/development/decisions/0118-symploke-linked-data.md).

For future research and public institutions, the potential value is a more inspectable chain of reasoning: what was preserved, who supplied a claim, which interpretation was used, and which assumptions could change a decision. Shared components could support that work across archives, social research and policy analysis without requiring each application to recreate the same methods.

The libraries remain drafts. Their reported software checks exercise mathematical properties and constructed examples; they do not establish the accuracy of real-world conclusions or the effectiveness of public decisions. The next challenge is to integrate these components into usable applications and evaluate them with carefully documented research cases.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

