---
status: seed
---

# Attractors Of Values And Norms Read From Language: Metrics Built On Them And A Humanist Evolutionary Search For City Planning And Policy Making

*Status: seed (2026-11-27). The user's idea, recorded in their words, with a first reading by the assistant that places it in the frame of the discussion paper* Values Formed In History *and in the modules that exist. The idea stands as a record; its implementation awaits the user's decisions. The reading is a proposal for the user to correct, and Section 6 lists the decisions that are theirs. The references in Section 7 are anchors for a survey; those marked [V] were verified in an earlier survey of this repository, and the rest are to be verified.*

## 0. Summary

Values and norms are carried in language: in what residents write to a consultation, in petitions, plans and council minutes, in laws, and in the deliberations of communities of agents. The user proposes to read them from language by the techniques of natural language analysis, to find their attractors (the configurations toward which the formation of values tends and in which it stays), to build metrics on those attractors, and to use the metrics in an evolutionary and humanist search for the plans and policies of cities.

The record reads the idea within the user's frame of values formed in history. A text is a record of a subject's history; an analyser of language is a reading of that history into value evidence, with a grade; and an attractor is an invariant set of the mechanism of value formation, a property of the law of formation that a record can be asked to show. On this reading the record states what a record identifies of an attractor, proposes metrics that keep every attractor apart, a search whose archive keeps options by the attractors they serve, the safeguards that make it humanist, and a verification against known truth.

## 1. The Idea In The User's Words

On 2026-11-27 the user wrote:

> Help me record an idea. Utilize natural language analysis tech. To anlaysis value/norm etc's attractor, on top of it build metrics, in an evolutionary and humanist way, search, optimize solutions for city planning and policy making.

## 2. Place In The Present Record

The idea joins three things the record already holds. The user's monograph *Humanist Evolutionary Evidence-Based Policymaking and Justice* (Huang 2026, DOI 10.17613/t6kkr-mgm86) keeps evidence, normative commitment and authority apart, and asks for human presence in the collection, interpretation and use of evidence. The discussion paper *Values Formed In History* (Huang 2026, `docs/reports/2026-11-27-humanist-evolutionary-decision/`) reads a subject's value structure $V = (P, \rho, \Pi, R)$ (principles as preorders on outcomes, admissible readings of open terms, procedural commitments, a repertoire of options) from its history $H$ by a declared reading $\kappa$; it defines a mechanism of value formation $M = (V_0, \sigma)$ as the fold $M(H \cdot r) = \sigma(M(H), r)$, and states seven humanist conditions, H1 to H7, on a decision procedure. The design of communities that agents find and join (`2026-11-27-communities-that-agents-find-and-join/design.md`, Definition 33) keeps a value reading as a holding that states its mechanism by digest, the records it read, its result, its grade and its readers.

The mechanisms of that paper read acts and records of conduct. The present idea adds language as a source of value evidence, and dynamics as the means of finding what is stable in it. It also gives a precise sense to the paper's phrase "a mechanism of value formation that is stable while its outputs evolve": the step map $\sigma$ is the law, the value structures are its states, and the attractors belong to the law. The survey of cultural transmission made for the companion paper on generativity (`2026-11-23-generativity-outside-the-individual/survey/part-f-culture.md`) already holds the theory of cultural attraction (Claidière, Scott-Phillips and Sperber 2014) and its measurement in chains of language models (Perez et al. 2024), which the idea extends from transmission to the formation of values in a population.

## 3. A First Reading

### 3.1 Readings Of Language Into Value Evidence

An analyser of language is a reading $\kappa$ in the paper's sense: a declared map from records (texts with their author, instant, place and source) to items of value evidence, each resting on the passages it read. Several families of technique supply readings, each with its own warrant. Dictionaries of values and moral foundations count declared terms; classifiers trained on annotated arguments assign value categories to a passage (Kiesel et al. 2022); embeddings place words and documents along semantic axes whose geometry carries cultural dimensions (Kozlowski, Taddy and Evans 2019; Garg et al. 2018); parsers of the institutional grammar read a norm as attribute, deontic, aim, conditions and sanction (Crawford and Ostrom 1995; Frantz and Siddiki 2022); argument mining and stance detection read who argues for what; and a language model can propose any of these readings at once.

The grade follows the paper's definition. A reading whose every item points to its passage and whose rule is declared (a dictionary, a classifier with its version, trained coders whose agreement is measured by zetesis's `coding` and nomos's agreement of coders) yields grade B. A reading proposed by a language model yields grade C whatever it rests on, is shown as proposed, and leaves every standing as it was (H1).

A reading maps a text into a declared *chart* of one component of a value structure, after the manner in which kinesis's `transitions` declares a chart for each kind of state. Four charts serve the idea. Weights among $K$ declared principles lie on the simplex $\Delta^{K-1}$ with Aitchison's geometry (tyche's `compositions`; heuresis's `spaces` holds the same simplex for search), $K$ fixed by a declared codebook such as Schwartz's nineteen refined values or the moral foundations. Orders among outcomes, the principles $\preceq_p$ themselves, lie in a finite set of preorders with Kemeny's distance. Norms lie in a set of statements of the institutional grammar, the form thesmos's `statements` reads. Readings of open terms (what "affordable", "safe" or "the neighbourhood" is taken to mean) are points of tekmerion's `construal`. Each reading declares its codebook, language, model and version, and is kept as a holding sealed by its digest.

### 3.2 Attractors Of A Mechanism Of Value Formation

Let $\mathcal{V}$ be a chart, $\mathcal{S}$ a population of subjects (persons, households, organisations, communities, communities of agents) and $v_S(t) \in \mathcal{V}$ the state of subject $S$ as a reading gives it. The mechanism $\sigma$, composed with the law by which records arrive (what a subject reads, hears and answers, which depends on its own state, on others' states and on the environment), defines a Markov kernel on $\mathcal{V}$, or on $\mathcal{V}^{\mathcal{S}}$ when subjects are coupled.

**Definition (attractor of value formation, provisional).** An *attractor* is a set $A \subseteq \mathcal{V}$ whose expected time of escape under the kernel exceeds, by a declared factor, the time of relaxation within it. In the limit of small noise it is a compact invariant set with an open basin. Its *basin* $B(A)$ is the set of states from which the kernel enters $A$ before any other attractor with high probability, its *mass* $w_A$ the share of subjects in the basin (weighted by the design of observation, Section 3.6), and its *depth* $\delta_A$ the escape time expressed as a barrier.

In the diffusion approximation $dv = b(v)\,dt + \sqrt{2D}\,dW$ on the chart's coordinates (isometric log-ratios for the simplex), the attractors are the wells of the landscape $U$ and the transfer operator's metastable sets. kinesis already estimates each object this needs: densities moved by a generator on a grid of cells (`densities`), laws learned from records (`induction`, `balance`), landscapes with Kramers's times and the transfer operator on a partition (`analysis`), and verdicts of signal, no signal or undecidable with their error rates (`transitions`). A norm cascade, the tipping of a community into a new convention (Finnemore and Sikkink 1998; Centola et al. 2018), is a critical transition between attractors and falls to `transitions` as it stands.

*Interpretation.* The definition adapts the user's Generative Relational framework. A text is a manifestation, and an attractor is a candidate relational object, to be admitted under the framework's three criteria: emergence (a coupling among subjects that produces the well, Section 3.3, I1), sufficient persistence (a depth beyond a declared horizon) and causal efficacy (later records drawn toward it). What values are in the ontological register stays open, as it does for facts in the law domain.

### 3.3 Identification Of Attractors From Records

Five statements govern what a record of language can show. They are stated here as claims for the design to prove or check.

**I1 (composition and attraction).** A cross-section of a population determines its density $\mu_t$ on the chart. A density with several modes is equally consistent with a law of zero drift acting on a fixed mixture of groups. Attraction is identified from records that follow the same subjects (repeated speakers, panels, a community's chronicle) or from chains of transmission, and a mode found in a cross-section is reported as a mode.

**I2 (circulation).** For a diffusion with constant $D$ and stationary density $p_s$, every drift $b' = b + j/p_s$ with $\nabla \cdot j = 0$ has the same stationary density. The landscape $U = -\log p_s$ is identified from the density, and the flux (cycles among values, fashions that return) is identified from trajectories alone; this is the decomposition into landscape and flux of non-equilibrium systems (Wang 2015).

**I3 (readings).** An attractor estimated under a reading moves with the reading. It stands as clear when it is found under every admissible reading, arguable when it is found under some, with the readings it turns on named, and untenable otherwise: the paper's proposition on the union of readings, applied to attractors through tekmerion's `construal`.

**I4 (self-confirmation).** Decisions chosen by their alignment with estimated attractors enter later records, and a drift estimated over those records absorbs the decisions' forcing, so that the reading confirms whatever it first favoured. Condition H7 answers it: records made under a decision taken under a reading are marked, and the law is estimated with decisions as a declared forcing $u$ in $b(v, u)$, so that the drift reported is that of the unforced mechanism.

**I5 (equal manifestations).** Two communities whose texts give one profile on the chart may hold different laws and different attractors; equality on the chart decides the manifestation and leaves the relational structure open.

### 3.4 Metrics Built On Attractors

Let $A_1, \dots, A_m$ be the attractors found, each with its mass, depth and a representative value structure $V^{(k)}$ (the principles held in its well, the readings of open terms taken there, the commitments its texts state). For an option $\pi$ of plan or policy, the evidence of its effects gives outcomes with their intervals, from a domain's model or from studies; this is its *fit* $F(\pi)$. Its *justification profile* is the vector

$$J(\pi) = \bigl(J_1(\pi), \dots, J_m(\pi)\bigr),$$

where $J_k(\pi)$ is the standing of $\pi$ (clear, arguable or untenable over the admissible readings) under the principles of $V^{(k)}$, with its place in each order $\preceq_p$. Fit and justification are reported apart (H3), and the profile is kept as a vector whose components stay apart (H5), as allocation's `verdicts` keep principles apart.

On the profile the metrics are declared and plural. The *undominated* options are the maximal elements of the product order on profiles. The *bridging* options are those arguable or better under every attractor, ranked by leximin over the attractors' standings, an order that is meaningful on an ordinal scale; they correspond to the bridging rankings of deliberative platforms (Small et al. 2021) and of collective notes, here computed from attractors of a population's formation of values. The *coverage* of an option at a threshold $\tau$ is $\sum_k w_k\,[J_k(\pi) \succeq \tau]$, reported together with the list of attractors deeper than a declared persistence that the option leaves untenable, so that a small and persistent attractor is named however little mass it holds. The *robustness* of an option is the share of admissible readings and of resampled estimates of the attractors under which its profile holds. Each metric declares its scale and is admitted by kybernesis's `scorecards` only where it is meaningful on that scale.

A forecast of how the population's values would move under the option (a backlash, a drift toward or away from an attractor) is computed by the learned law, reported beside the profile as information about acceptance, and excluded from every objective of the search (Section 3.6).

### 3.5 A Humanist Evolutionary Search

The search runs on heuresis's `evolution`, its genotypes those of the domain that holds the problem: rounds of allocation (allocation's `rounds` and `evolution`), scenarios of land use and transport (urban science's `luti`), massings within a lot's rules (architecture's `form`), statements of need (needs's `language`), options of a policy (the policy domain's `options`). Its archive keeps options by kind, the kind of an option being the set of attractors under which it is clear. The companion paper proves that an archive kept by kind preserves value-kinds that scalarised selection removes; here it leaves the city a menu that holds, for every configuration of the population's values, the best option found for it.

The conditions H1 to H7 give the search its form. Options are generated from repertoires (H2): proposals found in the texts themselves (a consultation's submissions, a petition's demand) enter as seeds credited to their authors, beside the domain's operators and a language model's proposals in its four roles (seed, mutate, cross, reflect), each of grade C. Evaluators are ordered by tiers of evidence (heuresis's `assessment`), measured effects above modelled ones, modelled ones above a model's judgement. People compare options person by person (ADR 0143), and their comparisons enter as evidence beside the search. The result goes to the subjects' own procedure $\Pi$ for decision, with routes for claims and for exit (H6); the search proposes and the procedure decides. Every run is sealed in archeion's journal with its readings, attractors and marks (H4, H7).

### 3.6 Safeguards

The method serves values that subjects hold and leaves their formation to them. Its decision variables are options of plan and policy; its objectives read justification under attractors estimated before the decision; and an objective that rewards bringing a population's values to a target is refused by a check, as the needs domain refuses the passage of its confirmation into its search.

An attractor is evidence of what subjects hold and will hold. Its warrant as justification is decided by the subjects' procedural commitments: an attractor of hostility to a group is reported as found, and enters justification only as far as the constitution of those concerned admits. Who writes is a mechanism of observation in peira's sense: a corpus is a coarsening of the population by who speaks, in which language and through which channel, so masses are weighted by design where the frame is known (peira's `surveys` and weighting), and groups absent from the corpus are reported as unobserved, as the diplomacy domain draws an unobserved tie as a broken ring.

Codebooks of values are culturally situated. Each is declared as data and revised as kategoria's `ontologies` revise a taxonomy, records carried along a revision as the left Kan extension with what is lost named; a reading's language is part of its source, and readings in several languages are compared before they are pooled. Texts written by persons are personal data: their access follows declared norms (archeion's access rules, thesmos's `holdings`), and what is released passes peira's `disclosure`.

## 4. Verification Against Known Truth

The method is checked first where the truth is known, as eikon is checked on phantoms and kinesis's detectors on test models with known answers. Synthetic corpora are generated from declared laws on the simplex (two wells; one well with a circulating flux; a fixed mixture of groups with zero drift; a slow approach to a fold), rendered as texts by a generator with declared vocabularies and then by a language model as a harder case, and read back by every reader. The expected verdicts are two attractors, one attractor with its flux, a mixture of fixed groups (I1) and a transition, each with its rates of false alarm and detection at the record's length.

Koinonia offers a second truth: communities of agents given declared value priorities deliberate, their talk is kept in the behaviour journal under a disclosure agreement, and the readers must recover the priorities and the attractors of each community's discourse. A third check calibrates readers against a measure of grade A: the European Social Survey's human values scale (Schwartz's portrait questionnaire, Davidov, Schmidt and Schwartz 2008), compared region by region and year by year with the readings of that region's texts. Attractors are then found on a discovery part of a real record and tested on a later period, prequentially, as the needs domain holds its statements to a confirmation used once.

## 5. Candidate Places In The Infrastructure

| Part | Candidate place | State |
|---|---|---|
| Readers of text into value evidence (dictionaries, classifiers, embeddings, models) | the data library and the API's Python, models in `.venv`, results kept as records; or the planned computational linguistics domain | to be decided |
| Human coding and its agreement | zetesis `coding`; nomos's agreement of coders | written |
| Norms read from text | thesmos `statements`; a model's parse of free text as grade C, held to its grammar | written in part |
| Readings of open terms | tekmerion `construal` | written |
| Value priorities as compositions | tyche `compositions`; heuresis `spaces` | written |
| Laws, landscapes, metastable sets and transitions | kinesis `densities`, `induction`, `balance`, `analysis`, `transitions` | written; a module for attractors of populations on a chart may be new |
| Who is heard | peira `surveys`, weighting, `disclosure` | written |
| Metrics and their meaningfulness | kybernesis `scorecards`; allocation `verdicts`; nomos `welfare` | written |
| Search | heuresis `evolution`, `assessment`; the domains' genotypes | written |
| Records, readings and marks | archeion's journal; kybernesis `record`; the value reading of Definition 33 | written in part |
| The composition | a module of the policy domain, sociology's planned `culture`, or a domain of its own | to be decided |
| Works | a view of the Policy Studio; a plug-in of the Urban Studio; Koinonia as a test bed | to be decided |

## 6. Decisions Left To The User

The first decision is the sense of "attractor": the invariant sets of a population's formation of values (Section 3.2), the bias of transmission toward stable forms in Sperber's theory of cultural attraction, or both, the second read as the special case in which $\sigma$ reconstructs a record it has received. The second is the charts and codebooks: priorities on a simplex under a declared codebook, orders among outcomes, norms in the institutional grammar, or all four with their readings kept apart. The third is whose language comes first: residents' texts (consultations, petitions), institutions' texts (plans, minutes, laws), agents' texts in Koinonia, or each read apart and compared. The fourth is the place of the composition and of the readers (Section 5), including whether the idea is the occasion to found the planned computational linguistics domain. The fifth is the first case and its corpus, with its licence checked; candidates are the petitions of a parliament with their signatures by constituency, the public comments on regulations, the open data of participatory platforms, and a city's consultation responses, cases in Japan excepted. The sixth is the idea's relation to *Values Formed In History*, as a family of mechanisms within that paper's programme or as a paper of its own, and whether the planned experiment on resilient urban energy and international climate action takes it up. The seventh is the budget for readings by a language model.

## 7. Anchor References

These are anchors for the survey that would precede a design; all except those marked [V] are to be verified.

- Centola D, Becker J, Brackbill D, Baronchelli A (2018). Experimental evidence for tipping points in social convention. *Science* 360(6393), 1116–1119.
- [V] Claidière N, Scott-Phillips TC, Sperber D (2014). How Darwinian is cultural evolution? *Philosophical Transactions of the Royal Society B* 369, 20130368.
- Crawford SES, Ostrom E (1995). A grammar of institutions. *American Political Science Review* 89(3), 582–600.
- Davidov E, Schmidt P, Schwartz SH (2008). Bringing values back in: the adequacy of the European Social Survey to measure values in 20 countries. *Public Opinion Quarterly* 72(3), 420–445.
- Finnemore M, Sikkink K (1998). International norm dynamics and political change. *International Organization* 52(4), 887–917.
- Frantz CK, Siddiki S (2022). *Institutional Grammar: Foundations and Applications for Institutional Analysis*. Palgrave Macmillan.
- Garg N, Schiebinger L, Jurafsky D, Zou J (2018). Word embeddings quantify 100 years of gender and ethnic stereotypes. *PNAS* 115(16), E3635–E3644.
- Graham J, Haidt J, Nosek BA (2009). Liberals and conservatives rely on different sets of moral foundations. *Journal of Personality and Social Psychology* 96(5), 1029–1046.
- Hegselmann R, Krause U (2002). Opinion dynamics and bounded confidence: models, analysis and simulation. *Journal of Artificial Societies and Social Simulation* 5(3).
- Huang W (2026). *Humanist Evolutionary Evidence-Based Policymaking and Justice*. DOI 10.17613/t6kkr-mgm86.
- Huang W (2026). *Values Formed In History*. Discussion paper, `docs/reports/2026-11-27-humanist-evolutionary-decision/`.
- Kiesel J, Alshomary M, Handke N, Cai X, Wachsmuth H, Stein B (2022). Identifying the human values behind arguments. *Proceedings of ACL 2022*, 4459–4471.
- Kozlowski AC, Taddy M, Evans JA (2019). The geometry of culture: analyzing the meanings of class through word embeddings. *American Sociological Review* 84(5), 905–949.
- [V] Perez J, Kovač G, Léger C, Colas C, Molinaro G, Derex M, et al. (2024). When LLMs play the telephone game: cultural attractors as conceptual tools to evaluate LLMs in multi-turn settings. *ICLR 2025*. doi:10.48550/arXiv.2407.04503.
- Schwartz SH, Cieciuch J, Vecchione M, et al. (2012). Refining the theory of basic individual values. *Journal of Personality and Social Psychology* 103(4), 663–688.
- Small C, Bjorkegren M, Erkkilä T, Shaw L, Megill C (2021). Polis: scaling deliberation by mapping high dimensional opinion spaces. *Recerca* 26(2).
- Sperber D (1996). *Explaining Culture: A Naturalistic Approach*. Blackwell.
- Tessler MH, Bakker MA, Jarrett D, et al. (2024). AI can help humans find common ground in democratic deliberation. *Science* 386(6719), eadq2852.
- Wang J (2015). Landscape and flux theory of non-equilibrium dynamical systems with application to biology. *Advances in Physics* 64(1), 1–137.
- Ziems C, Held W, Shaikh O, Chen J, Zhang Z, Yang D (2024). Can large language models transform computational social science? *Computational Linguistics* 50(1), 237–291.
