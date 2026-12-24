# Noetarium trials reveal blind spots in checks for AI-generated scientific code

21 November 2026

**Summary:** Noetarium's new case studies examine AI regeneration of scientific software, numerical reporting and a fragment of economic theory. Across 63 regenerated code modules, existing tests rejected 22 of the 23 modules containing faulty functions, while tool-assisted challengers found the fault that passed. The studies also linked 113 quantitative statements to saved results and distinguished bounded theory checks from author acceptance. Their findings point to complementary roles for executable evidence, critical reading and human judgement in AI-assisted research.

Noetarium has tested a central idea behind its proposed project-evolution framework: whether a language model can rebuild scientific software from compact written instructions while preserving the details that make it useful. The trials found both successful reconstruction and weaknesses in the checks used to judge it.

The work covers three small JavaScript modules for the Sun's apparent position, spherical geometry and climate classification. Two further studies examined numerical statements in the design documents and claims about economic transfer networks. Reported as preliminary case studies, the results revise a design for populations of AI agents that would propose, develop and challenge work under recorded rules. [Case-study record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/94889840f48ea9b50090da6335f1b2103b7f082b/development/ideas/2026-11-20-a-generative-ecology-of-projects/case-studies/README.md)

For the code study, developers received one of three descriptions: an identity and interface, the repository's existing documentation, or a compact recipe extracted from the original implementation by a model. Developers saw neither the original code nor its tests. Seven versions were generated for each description of each module, giving 63 developments from two models in one family.

The framework calls the compact recipe a *genome*. Its purpose is to retain enough identity, rules, examples and development instructions to produce the working code again. This biological analogy describes a design mechanism; its success in the study was measured by agreement with the accepted implementation on hidden ordinary and boundary inputs, under stated tolerances.

![The proposed framework distinguishes the instructions for an agent and a project unit from their developed behaviour and working material.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/94889840f48ea9b50090da6335f1b2103b7f082b/development/ideas/2026-11-20-a-generative-ecology-of-projects/publication/fig-2-genome-and-body.png)

*The design separates a compact description from the code or other material developed from it. The case studies exercise selected mechanisms; the wider evolving system remains a proposal.*

The amount of information needed differed sharply between modules. All seven geometry versions regenerated from identity alone agreed with the reference throughout the hidden inputs. For the Sun module, that happened in three of seven identity-only versions and all seven versions from the compact recipe. For climate classification, no identity-only version matched throughout, while five of seven recipe-based versions did.

The project interprets these differences as evidence that a recipe's contribution must be judged against knowledge the generating model already supplies. Familiar formulas may be reconstructed from very little description. Particular conventions—an angle's direction, a returned label or a choice between classification variants—need to be carried explicitly.

Compression also left details unresolved. The climate recipe contained 525 words, compared with 2,350 words of existing documentation. Two recipe-based versions produced faulty classification functions: one differed in its rule and the other in a returned name. The longer documents preserved that function in all seven versions, but omitted a returned-label convention elsewhere. A shorter description therefore improved some aspects of reconstruction while leaving others vulnerable.

The study then examined the tests themselves. Mutation testing introduces small changes to a program and asks whether its tests detect them. Noetarium used a custom harness to change operators, comparisons, constants and functions. Its existing checks detected 114 of 165 distinguishable mutants in the Sun module, 103 of 119 in geometry and 55 of 127 in climate classification: approximately 69%, 87% and 43%. These rates describe the selected mutations and inputs. [Mutation-testing background](https://pitest.org/quickstart/basic_concepts/)

![Four panels show mutation detection, reconstruction from three descriptions, faulty functions surviving different filters and the challengers' experimental budget gains or losses.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/94889840f48ea9b50090da6335f1b2103b7f082b/development/ideas/2026-11-20-a-generative-ecology-of-projects/publication/fig-9-case-studies.png)

*The new results figure. Reconstruction scores in panel b concern functions agreeing with the reference on hidden inputs. Panel c shows faults surviving different filters in this sample. The “energy” in panel d is the experiment's accounting resource for stakes and challenges.*

Across the regenerated modules, 57 of 462 function implementations disagreed with the reference. Those faults appeared in 23 modules, of which the existing suite rejected 22. At first sight, that is a strong filter. But failing checks directly called only 29 of the 56 faulty functions inside the rejected modules; the other 27 were rejected along with their surrounding program.

An azimuth calculation illustrates the distinction. Two generated versions mirrored east and west. The existing azimuth check used a symmetric position where that mistake made no difference. Both programs failed elsewhere, so the pipeline rejected them while leaving the azimuth check's weakness hidden. This matters for a framework that makes and accepts claims about individual functions: rejecting a module provides different evidence from detecting each fault within it.

The one faulty function in a module that passed every existing check mishandled a daylight-classification boundary. Both AI challengers supplied a counterexample that the harness verified. Across all generated functions, the challengers together refuted 30 of the 57 faults, while a reviewer without the harness rejected nine. The record also found that challenges lost their experimental budget where faults were scarce, raising a practical question about how sustained checking should be supported.

These were small, scripted contests with stakes and recorded decisions. The more capable model was the stronger challenger, so the results could not separate model capability from the benefit of a different origin. They support further testing of the mechanisms rather than a general claim of independent AI scrutiny.

The second case study addressed the written record. It linked 113 selected quantitative sentences to result files and explicit calculations; the saved recomputation report matched all 113 after correction. Such links can reveal when a document and its underlying results drift apart.

Correct arithmetic still left interpretive errors. A later review in a second session of the same model reported twelve errors that the project confirmed, including mistaken descriptions of what the software checks had detected, missing assumptions and inconsistencies between documents. The record also discloses an inconsistent tolerance that was revised, with both analyses retained, and a plan that had not been sealed before the runs. [Release account of the corrections](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/94889840f48ea9b50090da6335f1b2103b7f082b/development/release-notes/2026-11-21.md)

The theory study explored transfer networks: mathematical relationships between movements of value, closed walks and the existence of prices. Its procedures used exact rational arithmetic. Generated implications were examined against 146,301 small networks and 20,000 larger randomly drawn networks. Claims surviving those examinations retain an explicit standing of support within that bound; separation claims carry concrete witnesses verified by the harness.

The resulting dossier preserves a further distinction between a checked statement and a result accepted into a person's theory. At the reviewed commit, the author had not accepted the generated statements. The study exercised a procedure for examining claims and preparing a dossier, while leaving the author's inquiry and acceptance untested. [Theory dossier](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/94889840f48ea9b50090da6335f1b2103b7f082b/development/ideas/2026-11-20-a-generative-ecology-of-projects/case-studies/dossier-transfer-networks.md)

![The inquiry design reserves asking, reading, accepting and signing to a person, alongside agents that propose, derive, draft and challenge statements.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/94889840f48ea9b50090da6335f1b2103b7f082b/development/ideas/2026-11-20-a-generative-ecology-of-projects/publication/fig-6-inquiry.png)

*Human roles in the proposed inquiry framework. The network case prepared statements with their evidential standing; it did not exercise the author's reserved acts shown here.*

The commit also introduces **debt of generativity**, a proposed name for the historical and relational gap that can grow when an automated process carries a project beyond what its originator has participated in or understood. The idea connects technical records with responsibility: preserving a project's name and producing acceptable outputs may leave questions about who can account for its development. It is a concept for further investigation, rather than a measured outcome of these trials. [Generativity proposal](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/94889840f48ea9b50090da6335f1b2103b7f082b/development/ideas/2026-11-21-the-debt-of-generativity.md)

For future scientific infrastructure, the prospective value lies in making reconstruction, checking and interpretation separately inspectable. These studies suggest concrete maintenance work: strengthen boundary tests, document conventions that code alone currently holds, and connect reported quantities to their sources. Larger unfamiliar modules, broader model comparisons and repeated development over time would help establish how far the approach can support reliable research. The current commit records the findings without changing the production modules.

*Correction, 22 November 2026: the two faulty climate classification functions differed for separate reasons, one in its rule and one in a returned name. The earlier wording attributed both to a lost part of the rule.*

*Figures: Noetarium project documentation, MIT licence. The results figure reports the committed case studies; the other two figures illustrate the proposed framework.*

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

