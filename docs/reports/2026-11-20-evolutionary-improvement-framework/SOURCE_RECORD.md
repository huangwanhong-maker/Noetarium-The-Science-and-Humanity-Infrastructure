# Source record

This record documents the origin of the paper, the checks applied to it, the decisions taken in drafting, and the points awaiting the author's confirmation. It was written on 2026-11-20 and extended the same day for the revision on evidence and human participation (Section 1).

## 1. Origin

- **The proposal and its intuitions** are the author's, given in dialogue on 2026-11-19 and 2026-11-20. They are recorded, with the course of the discussion, in the design record `development/ideas/2026-11-19-an-ecology-that-improves-the-infrastructure.md` and its folder (ten conceptual figures and a first survey of related work).
- **The paper** was drafted from that record by Claude (Anthropic) at the author's request, as the front matter discloses. The author asked for a proposal paper that identifies the work as recursive self-improvement, distinguishes it by its coupling to a large external system, treats the fall into a permanent equilibrium as the thing to prevent, considers partial knowledge of the environment and natural processes such as turbulence, and discusses directions and open questions. The author also said of these intuitions: do not trust them directly. Sections 7.6 and 11.5 of the paper follow that instruction most closely.
- **The revision on evidence and human participation** (2026-11-20). After the first complete draft the author proposed the present title and held that the dynamics of the external world cannot be obtained directly by anyone: they are reconstructed from observable phenomena, which often depend on how others present them, so that the archiving, interpretation and presentation of evidence are central, and people should be able to affect how the world is estimated, represented and interpreted for the agents. The author pointed to the monograph *Humanist Evolutionary Evidence-Based Policymaking and Justice* (Knowledge Commons, 2026, DOI 10.17613/t6kkr-mgm86) and allowed the design to be revised where needed. The drafter had first answered that "reconstructed" was not yet earned by the paper, and then accepted the author's argument that reconstruction is the general epistemic condition; the paper was revised to state it.
- **What was read of the monograph.** The drafter read, from the author's editable source of version 1.0, the executive summary, the chapters on the evidence pipeline and on the epistemic and humanist framing, the sections of the meta-framework on human presence, the architecture, participation by stage, the operations of engagement and the nested levels, the first proposition of the philosophical foundations, and the sections on collection, interpretive, generative and transmission justice. The chapters on concepts, objectives, induction and criticality, the worked examples and the appendices were not read.
- **What the paper takes from the monograph:** the view of evidence as a chain of transformations by situated parties, and the observation map that depends on the observer's position (Section 3.3 and Equation 2); the result that a representation which merges two states with disjoint sets of justified decisions supports no rule justified in both (the second part of Proposition 6); four of its six capacities of human presence (Section 10.4); the four continuities that a transmitted record should keep (Section 10.5); and the remark that emergence gives no assurance of rights or non-domination (amendment 11). The monograph's architecture has eight stages, from collection to realised action; the paper's chain has five, ending at presentation, since evaluation and action belong in the paper to the lineages.
- **What the drafter added in the revision:** the word *witness* and the three roles of people at the membrane; the fourth condition of viability, contact; the record of a feed's chain as a rule of the ground; the acts of contribution, amendment, review and contest; the claim kind *predicts*, by which a reconstruction is staked against later records; the principle that people shape the representation of the world and the evaluation of lineages remains with the lineages; the second recursion, on perception, with the provision that the instruments of the chain reach it through the bedrock; Propositions 5 and 6 and Corollary 4; three readings, three hypotheses and two rows of reported failures; and the redrawn Figure 7.
- **Source snapshot.** The repository stood at revision `de3206b27e928861d8c47e3067cb02029612ec5e` when the paper was drafted. Neither the design record nor this folder had been committed.

## 2. Statements Resting on the Repository

| Statement in the paper | Evidence |
|---|---|
| Seventeen foundations | The repository's `CLAUDE.md`, §1 and §3.1, lists calx, morphe, physis, tyche, peira, nomos, eikon, heuresis, syntaxis, kategoria, kinesis, apodeixis, tekmerion, archeion, zetesis, symploke and kybernesis |
| Some forty-five domains declared in a partial order of six heights, most with code | `CLAUDE.md` §3.2 lists forty-five names at heights 0 to 5; those without code are marked planned in §5 |
| About sixteen thousand checks in mid-November 2026 | `CLAUDE.md` §9 records 16,300 checks in 69 suites, all passing, on 2026-11-15. The suites were not rerun for this paper |
| The rule that a model proposes and never judges | `CLAUDE.md` §1, under the needs, law and policy domains |

These are the paper's only statements about the infrastructure, and the framework is independent of its contents.

## 3. Formal Results

The nine propositions and four corollaries are proved in Appendix A. The proofs were written for this paper and were checked by rereading. Two were also checked numerically:

- Proposition 1's example: a ring of three types with rates $e^{c/2}$ and $e^{-c/2}$ gives the stationary current and the entropy production stated (worked by hand in the drafting).
- Proposition 3: the bound is evaluated in `experiments/models.mjs` (`trackingBound`) and compared with the growth attained (Table 8 of the paper). In every case the growth is at least the bound.

Corollary 2 was added in the second draft. Its proof is short, and it has not been checked by a second reader. Propositions 5 and 6 and Corollary 4 were added in the revision on evidence, and the propositions on symmetric rules, linear weights and upkeep, formerly 5 to 7, became 7 to 9. The new statements are the data-processing inequality, the chain rule of mutual information and an elementary statement on partitions, with short proofs checked by rereading; none was checked numerically, and the minimal models contain no evidential chain.

The propositions use known mathematics, and the paper says so. The attributions are: Kolmogorov's criterion and Schnakenberg's decomposition (Proposition 1); the weighted-majority and universal-portfolio bounds (Proposition 2); fixed-share tracking (Proposition 3); Kelly's result (Proposition 4); the data-processing inequality and Blackwell's comparison of experiments (Proposition 5); the author's monograph, for the insufficiency of a representation (Proposition 6, second part); the Sybil problem (Proposition 8).

## 4. Numerical Illustrations

- `experiments/models.mjs` holds the two minimal models, and `experiments/run.mjs` writes `experiments/results.json`. No language model takes part.
- The first model uses one seeded sequence of the environment for each rate of change, 400,000 turns. The second uses 25 seeds for each condition, 60,000 turns with the first 10,000 not recorded.
- Figures 13 and 14 and Tables 8 and 9 are made from `results.json`. The strips of Figure 14 are one run (seed 3) of each condition, recomputed when the figure is drawn.
- The finding that mechanisms against permanence rotate reliance without equalising it contradicted the drafter's expectation and is reported as such.

## 5. Figures

All fifteen figures were drawn for this paper by `figures/make.mjs`. Figures 2, 3, 4, 5, 7, 8, 9, 10, 11 and 15 redraw, at print size and with all prose moved to the captions, the conceptual figures of the design record. Figures 1, 6 and 12 are new, and Figures 13 and 14 are computed from the minimal models. `figures/manifest.json` lists each figure with the SHA-256 of its SVG. Each rendered figure was looked at before the paper was built, and the pages of the PDF were inspected as images. In the revision on evidence Figure 7 was drawn anew, as the evidential chain with the recursions on production and on perception, and panel (a) of Figure 15 was given the three roles of people at the membrane.

Conventions: a canvas 720 units wide for a text width of 162 mm, so that no lettering is smaller than 7 pt; Source Serif 4; solid rose for energy, dotted lilac for knowledge, sand for the ground and its facts, dashed moss for the environment, blue for people; no sentence inside a figure.

## 6. Literature

The literature was searched by AI search agents in six passes, each of which opened the records it reports.

| Pass | Date | Scope |
|---|---|---|
| First survey | 2026-11-19 | Self-improving agents, populations and economies of agents, critiques; in the design record's `related-work.md` |
| Verification of lock-in, evolutionary computation and machine learning | 2026-11-20 | 45 works checked against DOI records |
| Verification of theory | 2026-11-20 | Information theory, online learning, statistical mechanics, branching processes |
| Verification of books | 2026-11-20 | Catalogue records of 26 books |
| Second survey | 2026-11-20 | Recursive self-improvement coupled to environments; lock-in and disturbance; a check of novelty |
| Third survey | 2026-11-20 | Evolutionary improvement with language models and self-improving systems, Google's among them; the comparison of thirty-six systems |

Every entry of `refs/references.bib` was then checked by `refs/verify.py` against Crossref (by DOI, else by title and first author), arXiv (by identifier) and Open Library (for books), and `refs/make_ledger.py` wrote `refs/VERIFICATION_LEDGER.tsv`. The requests held only DOIs, arXiv identifiers, titles and first authors of the cited works. The ledger's statuses mean:

- `VERIFIED`: a record was opened, and title, first author and year agree with the entry;
- `PARTLY`: a record was opened and some field differs or could not be confirmed, as the row says;
- `UNVERIFIED`: no record was opened, and the entry is given as the literature commonly gives it;
- `AUTHOR-OWN`: the infrastructure's own repository.

Of the 224 entries, 206 are verified: 192 by the scripted check, 13 through a record that a search agent opened (proceedings pages, a workshop, a repository and reports that have no DOI or arXiv record), and one, the author's monograph, through the DataCite record of its DOI, read by hand, since the scripted check does not look up the author's own works. Eleven are partly verified: for nine older books and papers the record opened was a reprint or a catalogue entry that differs in year or lacks the publisher (`gunderson2002`, `harris1963`, `hayek1945`, `lewontin1983`, `odlingsmee2003`, `richardson1922`, `uexkull1934`, `un2015`, `wright1932`), and for two web publications the date or the page was not confirmed (`eth2025`, `vonarx2025`). Six are unverified and are given as the literature commonly gives them: `david1985`, `ficici1998`, `grefenstette1992`, `ray1991`, `un2017` and `vanvalen1973`. The fetched records are kept in `refs/records/`.

Three entries were corrected from their records: the authors of `lu2026`, the year of `fretwell1970` (1969 in the journal's record) and the publication details of `hardt2023` and `winters2025`. Fifteen author lists that the first draft gave in part were completed. One conventional date was kept against its record: Good's chapter is cited as 1965, and Crossref gives 1966.

The sixteen entries added in the revision on evidence were not found by a search. They are the monograph and fifteen standard works on evidence, situated observation, identification, signalling, forecasting and the governance of data, several of them taken from the monograph's bibliography; all fifteen matched their records (`maynardsmith2003` against a catalogue record that lists one of its two authors, and `cover2006` against a record dated 2005 for the edition printed in 2006). What the paper says of them rests on the drafter's knowledge of the works, which were not opened again for this paper, and Sections 2.11 and 12 state that the literatures concerned were not searched.

A bibliographic record confirms that a work exists as cited. It does not confirm what the paper says of the work. Statements about what a work reports rest on the search agents' reading of its abstract or text, and for the works of 2025 and 2026, most of them preprints, on that reading alone. They have not been read in full by the author.

### 6.1 Cautions on Particular Claims

- **Arthur (1989).** The paper says lock-in can be decided by chance events in a technology's early history. The abstract's own phrase is that an economy "can become locked-in, by 'random' historical events".
- **Kussell and Leibler (2005).** The paper uses the wording that the best rates of switching mimic the statistics of the environment's changes, which is the abstract's.
- **Donaldson-Matasci, Bergstrom and Lachmann (2010).** The information is described as an upper bound in general, attained in cases such as Proposition 4's.
- **Sella and Hirsh (2005).** Cited only for the mapping of evolution under a fixed fitness function onto equilibrium statistical mechanics. No formula is attributed to it.
- **Herbster and Warmuth (1998).** Proposition 3 is proved in the paper; the citation says the bound is "of the kind" obtained for the fixed-share method, since the form of their bound was confirmed only through a secondary source.
- **Borel's law.** The mean $1/(1-\varrho)$ is stated only for $\varrho < 1$.
- **Eglash (2016).** The distinction between distributive and generative justice and the three kinds of value are the abstract's. Their extension to artificial agents is the paper's, and the paper says so.
- **Schum (1994), Latour (1999), Bowker and Star (1999), Scott (1998), Haraway (1988), Fricker (2007).** Each is cited for the position by which it is generally known, in one sentence, from the drafter's knowledge; no passage was checked.
- **Blackwell (1953) and Cover and Thomas (2006).** Cited for the ordering of experiments by garbling and for the data-processing inequality. Proposition 5 is proved in the paper.
- **Wolfers and Zitzewitz (2004), Gneiting and Raftery (2007).** Cited for the aggregation of information by markets in predictions and for the scoring of interval forecasts. The paper's claim *predicts* is settled by a plain interval, which is not a proper scoring rule, and the text says that the reward for narrowness comes from carriers.
- **Carroll et al. (2020).** Cited for collective benefit and the authority of communities over data about them, two of the four CARE principles.
- **AlphaEvolve.** That its gains in training its own model are "moderate" and that such a loop takes months are the paper's own statements, as read by the search agent.
- **Reported figures.** The share of accepted changes that improve a measure without improving the task (about a quarter after ten steps, more than half after a hundred) is from Zhao et al. (2026); the cost of a run of the Darwin Gödel Machine is from its own paper. Both were read by a search agent.

### 6.2 The Comparison of Systems

Appendix E's three tables were compiled by the third survey's agent from each work's paper or abstract. Where the agent marked a detail as coming from its general knowledge and not from the page it opened, the table gives the entry at the level that the page supports. The classification into *yes*, *no* and *part* is the drafter's judgement on those readings.

### 6.3 Claims of Absence

Section 2.11 states the gaps that the proposal addresses. The first four rest on the second and third surveys; the fifth, that the systems surveyed take the record of the world as given, rests on the same surveys read again for that point, without a search of the literatures on evidence. The nearest works found are named in the paper: Wang et al. (2026) on self-improving agents in adaptive worlds, the Red Queen Gödel Machine on evaluators that turn over, TerraLingua on ecologies of agents without an objective, and Krink and Thomsen (2001) on disturbance drawn from a model of self-organised criticality. The surveys were wide and not systematic.

## 7. Interpretive Decisions

1. **The title** is the author's second proposal, made on 2026-11-20 after the first complete draft, with one word left out on the drafter's recommendation. The author's wording read "for Autonomous Science Infrastructure". "Autonomous" was omitted because the design keeps a membrane, a steward and a fixed budget, and because the word pulls against "Humanistically"; the author agreed to the retitling and may restore the word. The first draft's title, "Towards an Automatic Evolutionary Improvement Framework for an Integrated Science Infrastructure with LLM Agents", followed the author's first wording with spelling regularised.
2. **The paper is called a proposal paper**, with front pages after those of the author's technical report of 2026-11-19: a note, usage and scope, a notice, and a disclosure of AI assistance.
3. **"Recursion through an environment"** is the paper's name for the setting. "Closed recursion" is its name for the setting of existing work. Both are coinages.
4. **Turbulence** is kept as an image and not as a mechanism. The paper states what of the analogy holds and what does not (Section 7.6), and separates a second sense, natural processes as generators of prescribed disturbance, as a direction to be tested (Section 11.5).
5. **The theory is presented as a synthesis.** The second survey judged that the equivalence in Proposition 1 could be called folklore by some reviewers. The paper claims the connection and its use, not the mathematics.
6. **"Steward"** is the paper's word for the person at the boundary, whom the design record calls "the person". "Bedrock", "garden", "ground", "lineage" and the names of the stages are the design record's, and all are provisional.
7. **The design record's references to the author's intuitions by number** were removed. The paper states the principles in its own order.
8. **A paragraph on consideration of the agents themselves** closes Section 10.5. It raises the question and settles nothing. It is the drafter's addition, and the author may prefer to remove it.
9. **The word laboratory is avoided** for every part of the infrastructure, in keeping with the repository's convention.
10. **Style.** On the author's instruction of 2026-11-20 the paper was revised throughout: declarative structural headings, positive phrasing, paragraphs in place of most lists, emphasis reduced to theorem labels, and a formal register. The build was reduced to the LaTeX source and the PDF, and the appendix tables were set as longtables so that the appendices flow without gaps; the parameters of the ground became Appendix D and the comparison of systems Appendix E.

11. **"Witness"** is the drafter's word for a party whose observation, estimation, classification or reading stands behind a record, chosen to keep such parties apart from *sources*, which post needs. The five stages of the chain condense the monograph's account.
12. **The separation of representation from evaluation** is stated as a principle: people take part in every stage of the evidential chain, and no person scores a lineage. It carries the author's view that people should affect how the world is estimated, represented and interpreted for the agents, together with the earlier rule that every input is evidence about the outside.
13. **The monograph's title** is cited as its DOI record gives it, "Humanist Evolutionary Evidence-Based Policymaking and Justice". The title page of the source reads "Envolutionary".
14. **The monograph is called a companion.** The paper cites it as the source of its account of evidence and participation and does not summarise it further.

## 8. Points for the Author's Confirmation

- **The licence.** CC BY 4.0 for text and diagrams and MIT for the software, as in the technical report of 2026-11-19.
- **The disclosure of AI assistance.** Its wording attributes the proposal and the intuitions to the author and the formalisation, proofs, models, searches and drafting to the assistant.
- **The contact address** on the title page is the one used in the technical report.
- **The names** of the framework's parts, and the name of the whole, which the design record left open.
- **The description of the infrastructure** in Section 3.1, and whether the paper should name it.
- **The claims of novelty** in Section 2.11, which a reader in the field should test.
- **The title without "Autonomous"**, and whether the word should return.
- **The use made of the monograph**, the passages attributed to it, and the spelling of its title.
- **The word "witness"**, the claim kind *predicts*, and the fourth condition of viability, all new in the revision.
- **Propositions 5 and 6 and Corollary 4**, new in the revision.
- **Corollary 2**, new in this draft.
- **Whether to wait for the jar.** The design record advised waiting for the first results of the simulation before publishing. The author asked for the paper first. Its abstract and front matter say that nothing is implemented.
