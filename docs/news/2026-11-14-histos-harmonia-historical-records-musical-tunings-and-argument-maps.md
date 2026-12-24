# Histos Harmonia links historical records, musical tunings and argument maps

14 November 2026 · Research News

**Summary:** Noetarium’s new Histos Harmonia workspace combines historical timelines, source tracking, audible tuning experiments and formal argument maps. It offers a framework for research and teaching that makes the status of each claim visible. Its first historical dataset remains a model-generated draft awaiting verification against sources.

Noetarium has introduced Histos Harmonia, an open-source workspace where readers can follow connections between historical ideas, examine their recorded evidence, hear how musical tunings differ and explore the structure of a dispute. The update brings history, musicology and philosophy into a shared interface, with separate tools for historical interpretation, mathematical calculation and argument analysis.

Committed on 14 November, the release adds a historical-record system, an archive desk and activities for learning and exhibition. Its first example, *Tuning and temperament*, provides 102 historical objects and 137 relations connecting them, alongside records describing how objects emerged. [Release notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/66b25f8f9fe66d577db7a1202adcf85f8cfbf7cf/development/release-notes/2026-11-14.md).

The example also makes the project’s present limits unusually visible. All 245 statements counted by the application remain language-model proposals, with none established against sources. The default view, which displays established material only, therefore opens empty. Readers must deliberately include proposals to explore the demonstration. The software supplies a working framework; the historical research needed to substantiate this first record remains to be done. [Record documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/66b25f8f9fe66d577db7a1202adcf85f8cfbf7cf/domains/history/records/README.md).

![Histos Harmonia places proposed historical objects on a timeline, with coloured connections and four questions about the selected object.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/66b25f8f9fe66d577db7a1202adcf85f8cfbf7cf/assets/gallery/histos-harmonia-02-the-loom.jpg)

*The “loom” arranges the demonstration record across time and disciplines. Its dotted connections represent proposals, including the selected object’s historical relationships. Screenshot: Noetarium, MIT licence.*

A historical object can be a person, instrument, composition, theory, institution or problem. Each is approached through four questions: what problem did it answer; why did that problem arise then and there; what made an answer possible; and to whom did it matter?

This gives instruments, practices and material conditions a place beside ideas and their authors. A history of tuning, for example, can ask how tools for measuring or calculating intervals relate to the problems musicians faced. The application records such relationships explicitly, while leaving their historical justification to the evidence entered by researchers.

Three views offer different routes through the same material. The “loom” arranges objects across time in strands grouped by discipline, tradition or kind. A map follows their recorded locations through time, using present-day coastlines. A dependency view traces the premises associated with a selected object and the later objects connected to it.

These connections describe the record as entered. A missing connection cannot demonstrate that two historical developments were independent, and tracing dependencies cannot establish what would really have happened without an invention or institution. Where an answer is missing, the interface identifies a silence in the record. [Application documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/66b25f8f9fe66d577db7a1202adcf85f8cfbf7cf/applications/histos-harmonia/README.md).

The archive desk makes the evidence behind statements inspectable. A keeper can add sources, attach assertions to them, deposit materials with rights and access information, and review a log of changes. Deposited files are identified by their content hashes, allowing later alteration to be detected.

Statements receive one of four statuses: established, attested, proposed or disputed. Under the application’s rules, confirmation from documentary evidence or multiple sources can establish a statement, while a qualifying denial marks it disputed. Model-generated assertions cannot establish or dispute a claim.

A keeper can also ask the desk to find a supplied quotation within a named holding. This checks whether the passage occurs in that material; deciding whether it supports the historical claim still requires judgement. The status labels organise that review process rather than certify historical truth. [Evidence rules](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/66b25f8f9fe66d577db7a1202adcf85f8cfbf7cf/domains/history/theory/historical-objects.md).

Structural checks provide another layer of scrutiny. A schema expressed through category theory allows the project’s kategoria library to check the organisation of the record. Other checks examine matters such as references, permitted chronology and cycles in dependencies. These can expose inconsistencies in how knowledge is represented, while source criticism addresses whether the account is justified.

Musicology adds a more immediately audible experiment. The Practise activity lets readers choose a reference pitch, play a tuning’s scale, fifths and major thirds, and compare it with another tuning. The browser synthesises tones from the computed frequencies.

![The Practise activity displays quarter-comma meantone tuning, playback controls and each fifth’s departure from a pure interval.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/66b25f8f9fe66d577db7a1202adcf85f8cfbf7cf/assets/gallery/histos-harmonia-05-practise.jpg)

*The musical calculation shows the trade-off within a quarter-comma meantone construction: most fifths are slightly narrowed, while one is markedly wider. Dates and attributions elsewhere in the demonstration remain proposed. Screenshot: Noetarium, MIT licence.*

In the displayed twelve-note quarter-comma meantone construction, eight major thirds have the pure frequency ratio 5:4. Eleven fifths are approximately 5.38 cents narrower than a pure fifth, while the remaining “wolf” fifth is about 35.68 cents wider. A cent is one hundredth of an equal-tempered semitone.

The combination of numbers and sound offers a way to investigate why a tuning involves compromises. These are properties of the specified mathematical construction; establishing how particular historical musicians tuned their instruments requires separate evidence. [Musicology and philosophy design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/66b25f8f9fe66d577db7a1202adcf85f8cfbf7cf/development/decisions/0111-musicology-and-philosophy-founded.md).

The philosophy activity examines a different kind of relationship. Readers can follow a question, competing positions and arguments for or against them. The implementation draws on Phan Minh Dung’s established framework for abstract argumentation, which studies the acceptability of arguments through their attack relationships. [Dung’s original paper](https://www.cs.ait.ac.th/~dung/Site/Publications_files/n-games.pdf).

The resulting labels show how arguments fare within the supplied map under the chosen formal rules. They do not determine whether a philosophical position is true. Their practical use is to make the encoded objections and dependencies available for inspection and discussion.

![Histos Harmonia’s exhibit mode presents the first stop of a guided path, with a large explanatory sentence and navigation controls.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/66b25f8f9fe66d577db7a1202adcf85f8cfbf7cf/assets/gallery/histos-harmonia-08-a-path.jpg)

*An exhibit mode turns a declared path through the record into a sequence of stops. This demonstration retains the proposed status of its historical content. Screenshot: Noetarium, MIT licence.*

Guided paths and an exhibit mode extend the workspace towards classrooms and museums. Authors can attach explanatory documents and interactive activities to objects, ask a question before revealing an answer, or arrange a sequence of stops through a record.

For future research and public education, the potential lies in keeping explanation, evidence and experiment close together. A reader could move from a claim to its supporting material, then examine a relevant mathematical example or argument. That could help make both reasoning and uncertainty easier to discuss, although the release does not establish improved learning outcomes.

Histos Harmonia remains a draft application intended for one institution on one machine. It does not yet provide shared account roles or the collection-format interoperability needed to replace established archival systems. Its next substantive challenge is to populate this framework with carefully sourced records, so that the same interface can support documented historical inquiry as well as demonstrations.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

