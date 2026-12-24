# Law Studio links evidence and legal interpretations to a plan of proof

15 November 2026

**Summary:** Noetarium has introduced Law Studio, a workspace that connects source documents, legal rules and competing interpretations with what remains to be proved. An invented cross-border health-data dispute demonstrates its approach. Language models can suggest evidence and readings, while human review and explicit assumptions govern how those proposals enter the case.

Noetarium, the open-source science and humanities infrastructure, has added a legal workspace that makes the dependencies of an argument visible: which documents support a fact, which provision supplies a rule, and which interpretation changes the conclusion. Introduced in the project's latest commit, Law Studio brings those connections into a single matter and produces a plan showing what remains to be established or challenged.

Its first substantial example concerns an Irish company's nightly transfer of coded health records to a processor in the United States. The people, companies and documents are invented. The legal texts are real, represented through rules and interpretations written by the project's authors. That distinction defines what the application does: it calculates consequences within a stated model of a case, with the reasoning available for inspection. [Project documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6f43074f676181f9cccd95a36803e69ae82b531d/applications/law-studio/README.md).

![Law Studio's outline of the invented privacy dispute, showing rules, facts, exceptions and alternative readings.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6f43074f676181f9cccd95a36803e69ae82b531d/assets/gallery/law-studio-08-outline.jpg)

*The fictional matter unfolds as an outline. A reader can inspect the rule behind a question, its exceptions and the facts or interpretations still in dispute. Screenshot: Noetarium, MIT licence.*

The example draws on Chapter V of the General Data Protection Regulation, which addresses transfers of personal data to third countries and international organisations. The application's scheme also incorporates selected provisions from the EU's standard contractual clauses and selected court interpretations. These sources provide a demanding demonstration: an answer depends on the relationship between facts, safeguards and the meaning assigned to legal terms. [GDPR, Chapter V](https://eur-lex.europa.eu/legal-content/EN/TXT/PDF/?from=E&uri=CELEX%3A32016R0679).

Four fictional documents supply the case file: a complaint to a supervisory authority, an extract from a data-processing agreement, a letter from the processor's counsel and a transfer-impact assessment. Within the authored scheme, questions include whether the recipient can identify patients and whether supplementary measures provide effective protection. The workspace keeps disputed factual claims distinguishable from the interpretations under which they matter.

The resulting question—whether the transfer may be prohibited—is labelled “arguable” in the initial demonstration. The Plan of proof view shows four routes to establishing that claim and three to resisting it. Each route names facts to establish, facts to disprove and, where needed, a reading to defend. A shared requirement is highlighted across routes, allowing a reader to see which unresolved point recurs throughout the argument.

One displayed route to resisting the claim depends on establishing effective supplementary measures. Another combines a factual proposition about access in practice with a particular interpretation of how practice counts. These are alternatives generated from the supplied scheme and record; their number does not establish that every possible legal argument has been captured. The practical attraction is the visible connection between an unresolved question and the work needed to address it.

![The plan of proof for the fictional transfer case, with four routes to establishing the claim and three to resisting it.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6f43074f676181f9cccd95a36803e69ae82b531d/assets/gallery/law-studio-13-plan.jpg)

*Alternative routes are displayed side by side, with their required facts and readings. These are outputs of the example's encoded assumptions, not findings about an actual transfer. Screenshot: Noetarium, MIT licence.*

The workspace divides the work among five connected views: Matter, Evidence, Law, Readings and Plan of proof. Small arguments can appear as diagrams; larger ones unfold as outlines. Selecting a rule leads to its cited provision, while selecting a fact exposes the material offered for and against it. The Law view places provisions beside their formal representation, making that translation available for scrutiny.

Interpretation is itself part of the record. A matter declares its forum, relevant legal orders and date. Under the application's authority rules, holdings can be treated as binding, persuasive or excluded; a holding later than the question's date is left out. Competing readings and the parties' arguments remain visible. These classifications depend on the declared authority model, whose adequacy is another question reviewers can examine. [Design decision](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6f43074f676181f9cccd95a36803e69ae82b531d/development/decisions/0121-the-law-studio.md).

Documents have a separate evidential history. The application records file digests, links marked passages to factual propositions and follows declared chains of custody. A smaller demonstration, concerning an invented park bylaw, includes a custody transfer by an office that never held the exhibit. The resulting inconsistency weakens its evidential position while leaving the document visible. Such checks can expose problems within a recorded history; they do not independently establish a document's authenticity.

Language models enter this workflow through proposals. A model can read a document against the matter's listed facts and suggest supporting or opposing passages. The software searches for each quoted passage in the source text, allowing for whitespace differences, and refuses quotations it cannot locate. The retained suggestions wait for a person to accept or reject them before they count as evidence in the evaluation. Model-generated interpretations likewise remain proposals until adopted as an argument.

This creates a specific review point: the reader sees both the proposed connection and the words offered to support it. Finding those words verifies their occurrence, however, not that they support the claim, preserve the relevant context or represent the whole document fairly. Those questions still require judgment. The committed tests exercise the review boundary with a stand-in model, including a fabricated quotation that must be refused; they do not measure accuracy across real legal case files. [Evidence proposal checks](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6f43074f676181f9cccd95a36803e69ae82b531d/applications/law-studio/tests/check_models.py).

![A model's proposed passages in the invented complaint, alongside Accept and Reject controls.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6f43074f676181f9cccd95a36803e69ae82b531d/assets/gallery/law-studio-15-model.jpg)

*Suggested passages remain marked as proposals awaiting review. The complaint and its allegations were written for the demonstration. Screenshot: Noetarium, MIT licence.*

For research, the opportunity is to make disagreements more precisely examinable. Researchers could hold a case record constant, vary a declared interpretation and inspect which conclusions change. Teachers could ask students to identify a missing premise or challenge a document's evidential role. Teams studying data governance could use a shared matter to make their assumptions explicit before debating a result. These are potential uses of the design, rather than demonstrated improvements in professional performance.

The present scope is limited. The privacy scheme omits parts of data-protection law, including the lawfulness of processing itself and detailed onward-transfer rules. Scanned documents without a text layer cannot yet be read, and collection-scale functions such as privilege logs and review with certified recall remain unfinished. Whether the formalisation faithfully represents the law also requires substantive examination beyond checking that quotations exist.

The contribution is a reviewable structure connecting documents, disputed propositions, legal readings and the remaining burden of argument. Its broader value will depend on whether practitioners and researchers can use that structure to find omissions, expose mistaken assumptions and explain their reasoning to others.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
