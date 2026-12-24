# Noetarium adds formal checks for treaty interpretation and legislative drafting

29 November 2026

**Summary:** Noetarium has activated a draft legislation research module that compares treaty interpretations and candidate amendments while recording assumptions, evidence and procedural paths. A Law of the Sea case study links formal proofs with checks on multilingual readings, archival sufficiency and stakeholder consultation. Local AI models supply provisional proposals, while mathematical certificates apply to the specified model. The work provides a basis for research on transparent legal reasoning and the design of future legislation.

Noetarium has added research software for examining how legal conclusions depend on interpretations, records and procedures. Its new legislation module connects treaty analysis with the appraisal of draft amendments, using formal proof tools to expose consequences of the assumptions supplied to a model.

The [development](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/3c904d49d1cbacd430765b5678acdd32c6f1a6b4/development/decisions/0187-multi-space-reasoners-and-legislation-activation.md) brings together the project's law and policy components, a new interpretation foundation named hermeneia, and Lean 4 with Mathlib for mathematical verification. The intended research question is broader than whether a conclusion follows from a rule: which interpretation was used, what information it required and how the procedure reached its result also become explicit objects of examination.

The case study centres on Article 121(3) of the United Nations Convention on the Law of the Sea. That provision restricts exclusive economic zone and continental shelf entitlements for rocks unable to sustain human habitation or economic life of their own. The study places competing readings within a framework referencing Articles 31–33 of the Vienna Convention on the Law of Treaties, concerning interpretation, supplementary materials and authenticated language versions. [UNCLOS text](https://www.un.org/depts/los/doalos_publications/publicationstexts/UnclosCompendiumEngWeb.pdf), [Vienna Convention text](https://legal.un.org/ilc/texts/instruments/english/conventions/1_1_1969.pdf).

The prototype uses finite feature profiles, including a barren reef, an islet with artisanal activity, a reclaimed outpost and an inhabited island. Rival coded readings assign different outcomes to some profiles. Disagreement is retained as an explicit result, with each interpretation packaged alongside its assumptions, sources and provenance. A separate record describes institutional adoption, keeping a submitted interpretation distinct from an institution's decision to adopt it.

The [Lean case study](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/3c904d49d1cbacd430765b5678acdd32c6f1a6b4/formal/lean/CaseStudies/UNCLOS121.lean) makes that boundary concrete. Its feature types, alternative readings and procedural transitions are formal definitions. Proofs concern the consequences of those encodings. Legal experts still need to assess whether the chosen features, readings and evidentiary assumptions adequately represent an actual dispute.

One constructed example assumes that surveying a feature before reclamation preserves evidence of its natural condition, while surveying after reclamation cannot recover that baseline. Reversing the order changes the model's evidential record. The software can then check whether a simplified registry preserves enough distinctions to support subsequent decisions.

This becomes especially relevant when a rule changes. In the [drafting demonstration](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/3c904d49d1cbacd430765b5678acdd32c6f1a6b4/domains/legislation/drafting/include/legislation/drafting/drafting.hpp), a proposed clarification requires distinctions that an older registry has merged. The formal check identifies that the old summary is insufficient and that the model needs a more detailed classification. For legislative research, the example suggests a way to ask whether a proposed rule also requires changes in the information an administration keeps.

The demonstration compares three developer-specified amendment protocols:

| Candidate | What the constructed comparison examines |
| --- | --- |
| Economic-life clarification | Aligns the assigned multilingual readings, while making the legacy registry insufficient for the new decision rule. |
| Stricter natural-capacity criterion | Retains the legacy registry but flags a supplied compliance-evidence gap and excludes two modelled stakeholder channels. |
| Joint maritime stewardship | Adds a stewardship category and consultation requirements, while still requiring a more detailed registry. |

![The legislation prototype compares three constructed treaty-amendment protocols and their checks.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/3c904d49d1cbacd430765b5678acdd32c6f1a6b4/assets/gallery/legislation-04-drafting-impact.jpg)

*The case-study display compares coded amendments across legal classifications, registry requirements, consultation channels and policy assumptions. Its statuses concern the specified model. These protocols are research examples, not enacted treaty amendments. Image: Noetarium, MIT licence.*

The policy component checks a supplied theory of change linking a proposed amendment to possible consequences. The causal links, evidence grades and stakeholder exclusions in these examples are declared inputs. A favourable check therefore concerns the supplied account; it is not an observed reduction in disputes or evidence that states and coastal communities would accept a proposal.

Procedure is recorded separately from the final classification. Two modelled proceedings can reach the same ruling while one consults an artisanal-fisher channel and another blocks it. The reasoning trajectory retains the sequence and the exclusion. This allows a reviewer to examine differences that would disappear in a comparison of final answers alone. The channels are modelled roles, not evidence of consultation with actual affected communities.

Local neural models and a small language model can also contribute proposals. Their outputs remain at the infrastructure's provisional Grade C. In the recorded demonstration, the language model omits the economic-life alternative from the treaty wording; the adapter preserves the response and flags it for review. Mathematical bounds on an embedding score concern that score under stated assumptions, while its legal interpretation remains a separate question.

The release thus connects several kinds of scrutiny: the source and status of an interpretation, the adequacy of a record, the order of a procedure and the assumptions behind an amendment's expected effects. For future research on legislation, these connections could help identify where a proposed change needs better evidence, a revised administrative record or additional participation.

The [legislation domain](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/3c904d49d1cbacd430765b5678acdd32c6f1a6b4/domains/legislation/README.md) remains a draft research implementation. Search across candidate amendments under plural evaluative criteria is a planned later stage. The present contribution is a framework for making legal models and their limits inspectable, with expert interpretation, empirical investigation and legitimate institutional decision making still essential to any application beyond the constructed cases.

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
