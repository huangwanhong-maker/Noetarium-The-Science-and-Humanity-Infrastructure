# Law Studio maps competing accounts of a case through space and time

18 November 2026

**Summary:** Noetarium's Law Studio can now search for competing accounts of an event, check their movement constraints in space and time, and test retained accounts against evidence kept out of the search. An entirely fictional fire at a boathouse demonstrates the approach. The update is designed to make the assumptions behind a legal narrative inspectable; it does not produce legal advice or a court finding.

When a case turns on competing stories, the difficult question is rarely whether one story can be told. It is whether another account fits the evidence, the places and the times just as well. Noetarium's latest Law Studio update turns that question into an inspectable research workflow.

The open-source project has added a space-and-time view and a search for “theories of the case”: structured accounts of who did what, where and when. Each account must be compatible with the movements it assigns to people. Accounts can be compared under a declared legal scheme, and retained accounts can be tested against an item of evidence that the search did not see. The project calls the approach an experimental infrastructure for examining a record, rather than a way to determine what happened in a real case. [ADR 0127](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/f5ab1a61af809f4f5f5ef1b8cafe4fa0084ec80f/development/decisions/0127-theories-of-the-case-in-space-and-time.md)

Its demonstration is deliberately invented throughout: a fire at a boathouse, an ordinance about fire damage, and a small group of possible actors. The documents, places, witnesses and legal problem were written for the example. That choice is important. It allows the project to display how its assumptions work without implying that a person's movements, credibility or legal responsibility have been assessed outside the software.

At the centre is a view that places the scene on a floor and lets time rise above it. A sighting or report appears where and when it speaks, with a visual indication of its spatial and temporal uncertainty. Between reported positions, the application draws the region a person could have reached at their declared maximum speed. A horizontal plane can be moved through the cube to show the locations still possible at a selected instant.

![Law Studio's space-and-time view of the fictional boathouse fire, showing movement regions and whether people could reach the scene.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/f5ab1a61af809f4f5f5ef1b8cafe4fa0084ec80f/assets/gallery/law-theories-01-cube.jpg)

*The evidence for the invented fire is placed in a space-and-time cube. The panel at right reads whether each person could have been at the scene under the demonstration's declared meanings of place and time.*

The underlying idea comes from time geography, associated with Torsten Hägerstrand's work on how time and movement constrain possible paths. [Hägerstrand, 1970](https://doi.org/10.1111/j.1435-5597.1970.tb01464.x) Here, declared speeds and reported locations can rule a journey in or out under the model. They cannot establish an actual journey. The current implementation treats space as Euclidean and does not yet model streets, barriers or bridges.

The boathouse example shows why those distinctions matter. Corrie Vane can reach the relevant door under every declared reading of “at the scene” and “at the time.” Tom Ashby can reach the wider grounds but not the door during one narrower time window. The software identifies that timing choice as the pivot. These are results of the stated locations, speeds and definitions, not findings about a real person's alibi.

The new Theories view searches accounts that combine events, people, places, times and stances toward the evidence. It generates and changes candidates, rejects ones whose paths cannot be travelled, and retains the strongest coherent account in different categories. It therefore seeks the best account in which another person, an unnamed person or a different event is central, as well as one naming the accused. The design draws on the idea of maintaining diverse high-quality solutions in separate niches, associated with [MAP-Elites](https://arxiv.org/abs/1504.04909).

Narratives can otherwise be compared asymmetrically: one story receives detail while an alternative remains vague. Here an alternative must put events somewhere and sometime, account for the items it accepts, and disclose those it doubts. The search is not exhaustive; a scenario it does not find is not eliminated.

![The Theories view shows the field of accounts found for the fictional fire and the status of a legal question over those accounts.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/f5ab1a61af809f4f5f5ef1b8cafe4fa0084ec80f/assets/gallery/law-theories-05-field.jpg)

*After the demonstration search, each retained account has a relative plausibility within the accounts found and an indicated consequence under the example ordinance. These are outputs of the project's declared model, not probabilities of guilt or innocence.*

In the committed demonstration, the prosecution's account and a defence account are both coherent and receive the same score. The system also finds other accounts that differ in who caused the fire or whether a fault was involved. The question of fire damage is therefore “arguable over the theories found”: it is not clear under every retained account. The example's threshold for a “reasonable alternative” is set by its authors at 0.05. It is explicitly not a legal standard for any jurisdiction.

Scores have a narrow meaning. An account pays a cost for doubting an item, based on its declared credibility, and for unsupported events or unfilled story parts. The values rank the accounts found under those assumptions. They are not probabilities of guilt or truth. The current model also treats evidence items as independent, which can be unsuitable where reports share an origin.

The update also holds evidence back from the search. In the example, a fictional till roll places Vane at an inn shortly before the time assigned to the fire. Before a retained account is examined against it, the intended test is registered in a hash-chained journal. The prosecution account must doubt the till roll to remain coherent with its proposed journey; the defence account can admit it.

![A fictional till roll, disclosed late and kept outside the search, is opened in the space-and-time view.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/f5ab1a61af809f4f5f5ef1b8cafe4fa0084ec80f/assets/gallery/law-theories-08-held-back.jpg)

*The retained accounts are tested against an item withheld from the search. Registering the test first makes the separation inspectable, but a single held-back item does not independently validate an account.*

The procedure does not make the software an evidence validator. The record is fictional, possible accounts are not exhaustive, and failure to admit an item in a limited search does not prove that no compatible timing exists. Its value is narrower: an account is not judged only on material it was built to accommodate.

People and language models can both offer accounts. A person may write a theory in a small language and have it assessed against the same constraints. A model can propose a seed, variation, combination or refinement; the engine parses it against the matter's vocabulary and rejects invalid proposals. The model receives only search-visible evidence, never the held-back item, and its grade-C contributions do not decide the result.

That boundary may make the construction of a narrative more legible: which observation is believed, which journey is assumed, which alternative was tested, and which legal interpretation changes the conclusion. It could support research, teaching or preparation of a shared case record. These are prospective uses, not demonstrated improvements in legal practice.

The project cannot yet model routes constrained by roads, bridges or rivers, dependence between related items, or linked-data export to Archive Studio. More fundamentally, legal schemes, credibility values and thresholds require expert judgement outside the program. Law Studio is a laboratory for testing their consequences, not a machine that resolves a case.

*Images: Noetarium screenshots, MIT licence. The matter, people, places, documents and legal scheme shown are invented demonstration material.*

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
