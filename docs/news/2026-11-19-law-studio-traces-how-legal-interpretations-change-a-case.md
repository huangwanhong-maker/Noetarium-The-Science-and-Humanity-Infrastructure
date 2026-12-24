# Law Studio traces how legal interpretations change a case

19 November 2026

**Summary:** Noetarium's Law Studio now searches for competing readings of legal rules and precedents, compares them under declared criteria and tests retained candidates against decisions withheld from the search. An entirely fictional park-bylaw case shows how court authority, inferred reasons and chosen values affect a conclusion, while a new visual workspace makes those dependencies available for inspection.

Noetarium has added a new kind of search to Law Studio: one that explores how a body of law could be interpreted for a particular case. Its new Doctrine view brings alternative readings, their consequences and their supporting assumptions onto the same screen. The update extends the project's earlier work on reconstructing events to the rules and precedents under which those events are judged. [Development decision 0133](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/259bf8af9c58e35f9a30e3d6a7cce982dc43062d/development/decisions/0133-theories-of-the-law.md)

The demonstration begins with a father cycling across a park to reach his son, who has fallen from a climbing frame. A bylaw prohibits vehicles but allows their use in an emergency. Does a bicycle count as a vehicle? Which earlier decisions matter? And what makes the journey an emergency? In *Council of Avalon v Dashwood*, every person, court, ruling and provision is invented, allowing the software's behaviour to be examined on a problem whose ingredients are fully declared.

The new module combines two choices into what it calls a doctrine. One is a reading of each open term, such as whether “vehicle” includes a pedal bicycle. The other is a proposed reason for an earlier decision where the record does not specify which factors determined its outcome. A precedent involving an injured child, for example, could be read as turning on the injury alone or on a combination of circumstances. Those choices change how far the precedent reaches.

That approach belongs to an established line of research. Trevor Bench-Capon and Giovanni Sartor's 2003 model examined legal reasoning as the construction, evaluation and application of theories connecting cases, rules and social values. John Horty's work examines how reasons in precedents constrain later decisions. The new implementation uses declared cases and factors to make such alternatives computable. [Bench-Capon and Sartor, 2003](https://doi.org/10.1016/S0004-3702(03)00108-5); [Horty, 2011](https://doi.org/10.1017/S1352325211000036).

![Law Studio's Doctrine view plots competing interpretations by their weighted misfit and declared worth, with one candidate's readings and score opened beside the field.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/259bf8af9c58e35f9a30e3d6a7cce982dc43062d/assets/gallery/law-doctrine-01-field.jpg)

*Each point represents a retained interpretation of the fictional case. The opened card shows its reading of “vehicle,” its proposed reasons for precedents and the components of its score. The shaded region depends on the example's chosen tolerance.*

The assessment has two main components. Fit records disagreements with earlier decisions, weighted by their declared authority for the forum, alongside conflicts between precedents and departures from binding readings. A second component measures how well each reading serves purposes declared for the matter. In the park example, those purposes are pedestrian safety and freedom to use the park.

The project takes inspiration from Ronald Dworkin's discussion of fit and justification, but its theoretical note explicitly limits what it computes: numerical worths supplied for stated purposes. A weighted score combines those worths with the fit penalties. It therefore exposes a choice about values; it does not establish the moral merits of an interpretation. The weights and the permitted distance from the best score are declarations that a user can examine. [Project theory note](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/259bf8af9c58e35f9a30e3d6a7cce982dc43062d/domains/law/theory/theories-of-the-law.md)

In the invented case, a narrow reading of “vehicle” agrees with the binding bicycle decision and disagrees with a persuasive ruling from another court. The declared weight of that disagreement is 0.3, compared with 1 for the broad reading's disagreement with the binding decision. Under the example's values and tolerance, the doctrines within the permitted score range all read the word narrowly, so the offence follows under none of them.

The emergency remains more complicated. Some equally well-scoring doctrines read a parent's earlier case as turning on a child's injury, supporting an emergency here. Others read a different precedent as turning on available alternatives, supporting the opposite conclusion. Still others leave it open. The interface shows which reasons produce each result. In this example the narrow vehicle reading already prevents the offence from following; under a broad reading, the emergency could determine the outcome.

![A board of fictional emergency precedents shows the factors present in each case, with the factors chosen as its reason ringed.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/259bf8af9c58e35f9a30e3d6a7cce982dc43062d/assets/gallery/law-doctrine-05-board.jpg)

*The same cases can constrain the new matter differently when their reasons are read differently. Here, the ringed combinations leave the emergency open. The later jogger precedent is withheld from the search.*

The evolutionary search generates candidates, changes their readings or reasons, combines them and keeps strong candidates in categories defined by their consequences. This draws on the idea behind MAP-Elites: retaining a variety of high-performing solutions across chosen categories. Here, the archive can keep a strong doctrine under which an offence follows beside one under which it does not. [Mouret and Clune, 2015](https://arxiv.org/abs/1504.04909)

The demonstration offers a useful check on that search. Its two readings and four unsettled precedent reasons yield just 162 possible doctrines, grouped into five kinds. A separate calculation visits every combination and identifies the best score in each kind, giving the search something exact to be compared against. That establishes performance on a small, specified problem. For larger spaces without enumeration, a doctrine the search misses remains a possible alternative.

The update also separates construction from testing within the program. Decisions dated after the matter, or explicitly set aside, are excluded from the search's scoring and selection. Each retained doctrine is tested on them once, with the intended test entered in a hash-chained journal before its result is written. The committed checks alter withheld outcomes and verify that the search archive remains unchanged across generations.

In the fictional sequence, the later Moreau ruling supports narrow readings and contradicts broad ones. A later jogger precedent distinguishes some doctrines that fit the earlier record equally well: one predicts its outcome, while another leaves it open. This is a constructed demonstration of the testing procedure. Later judgments can also change legal doctrine, so agreement with one is evidence of anticipation rather than proof that an earlier interpretation was correct.

![Law Studio's test ledger lists retained doctrines, their outcomes against the withheld decisions and the journal entries recording each test.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/259bf8af9c58e35f9a30e3d6a7cce982dc43062d/assets/gallery/law-doctrine-09-ledger.jpg)

*The ledger distinguishes a predicted decision, a contradiction and an outcome left open. All decisions shown belong to the invented demonstration; the journal records the program's own testing sequence.*

People can write and assess their own doctrines. Language models can also propose starting points, variations, combinations and refinements. Their prompts omit the withheld decisions, and proposals are parsed against the matter's vocabulary and labelled by source. These controls make a model's contribution inspectable within the search.

For research, the potential value is a way to study disagreement in detail: whether it comes from the selected authorities, an inferred reason, a declared purpose or the tolerance used to retain alternatives. In teaching, the fictional case could let students inspect how changing a reason changes a precedent's reach. For future public-facing legal tools, showing those dependencies could help people question how a conclusion was produced. Those uses remain to be evaluated with real records and legal expertise.

The release remains a prototype. Its factors and values are declared in advance; it does not yet extract case facts with supporting passages, represent richer orders of values, or search legal interpretations and factual accounts together. It provides a working environment for examining the consequences of explicit legal models. Its demonstration establishes neither legal advice nor accuracy on real disputes.

*Images: Noetarium screenshots, MIT licence. The matter, people, courts, provisions, decisions and documents shown are invented demonstration material. Scores, purposes, weights and tolerance belong to the example.*

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
