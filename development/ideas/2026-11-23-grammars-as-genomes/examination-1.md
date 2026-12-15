# Examination 1 of the Proposal Paper "Grammars as Genomes"

Status: `draft`. An independent examination for error, made on 2026-11-23 before the author's reading. Nothing in the paper or the prototypes was edited. Line numbers refer to the files in `docs/reports/2026-11-23-grammars-as-genomes/sections/`. Two side checks were run from copies of the prototypes kept outside the repository (described in A7, A8 and B2); the reimplementation of p2 reproduced p2's published result for the case it shared with the original (1 run of 12 regained) before the one change was made.

Findings are ordered by severity: A, errors that make a statement false; B, overstatements and claims the evidence or the cited work does not carry; C, minor points of precision and consistency; D, style.

## A. Errors That Falsify a Statement

### A1. The total-variation bound for keyed draws is false, and the paper's own example refutes it

`04-model.tex` 237-239: "under the coupling of Definition 6 that probability is bounded by the total variation between the old and the new weights of the production drawn there."

The coupling of Definition 6 is an exponential race (equivalently the Gumbel-max coupling). Take the Remark's own example, weights (1/2, 1/2, 0) changed to (0, 1/2, 1/2). Old winner = argmin(E1, E2), new winner = argmin(E2, E3), with E1, E2, E3 independent Exp(1) keyed by production. The winners agree only when E2 is least of the three, probability 1/3. So the draw changes with probability 2/3, while the total variation is 1/2. The bound fails on the paper's own example.

What is true: when a single production's weight changes and the others keep their ratios (the race is scale-invariant), the race is a maximal coupling and the change probability equals the total variation exactly. When several weights change, the race guarantees only P(change) <= 2 TV / (1 + TV) (the known bound for the Gumbel-max coupling, attained here: 2(1/2)/(3/2) = 2/3).

Correction: state the TV bound for the reweighting of one production (others proportionally renormalised), and 2TV/(1+TV) in general; or assume an explicit maximal coupling per address and say that it then needs shared randomness beyond the per-production key. The Remark (107-113) should also stop implying that the race achieves the TV rate in its example; it improves 1 to 2/3, not to 1/2.

### A2. Proposition 2 does not follow from Definition 10 as written; the proof has a gap

`04-model.tex` 189-191 (Definition 10) and 193-198 (Proposition 2); `07-appendices.tex` 9-16.

Definition 10 allows a restricted operator to "write reserved terminals and second members of guards into locked productions". Existing locked productions must stay unchanged, so the only place this clause can act is a newly created production, which is locked as soon as it contains a reserved terminal. Nothing requires the written theta to stand immediately after rho. Counterexample: the operator "a new module" creates X -> rho a theta and inserts X into S. The operator is restricted under Definition 10, the new production is locked, and every derivation now contains a theta preceded by a, contradicting the conclusion of Proposition 2.

The proof (appendix line 12) shows only that every occurrence "stays inside the locked productions"; soundness, as the appendix defines it, also needs theta immediately after rho in each occurrence, and that step is missing.

Correction: let a restricted operator write theta only as part of copying an existing locked production whole (under a new or the same left-hand side, the latter covering crossover and transfer between sound lineages), or only immediately after rho within one right-hand side; state soundness per occurrence ("each occurrence of theta is immediately preceded by rho in its right-hand side"); and drop "or any reserved terminal" redundancy in Definition 4 (a production containing a guarded pair already contains rho). The prototype's restricted operators (p1 `operate`) never write theta at all, so they satisfy the corrected definition, not the written one.

### A3. The strictness example of Proposition 4, and p1's debt check, use a notion of history that contradicts Definition 3

Definition 3 (`04-model.tex` 60-61): "read as a record, its result is a history H". The history is the result of a derivation, the terminal structure.

Proposition 4's example (`07-appendices.tex` 37-40): S -> A | B, A -> a, B -> a. Under Definition 3 both derivations have the same result "a", so the two history distributions are identical and the history divergence is 0, not 0.8 ln 9. The example works only if derivation trees are histories.

p1 (`p1_exact.py` lines 2-5, 93-102) likewise compares the divergence over derivation trees with that over yields; Section 5.1 calls these "history" and "manifestation". Under the paper's definitions the yield is the history, and p1 never applies a reading mu to records at all. So p1 tests the data processing inequality for the derivation-to-yield map, not for a reading of records.

Correction: either define the history as the derivation (the record of the generative process, which fits the thesis that a grammar encodes the process), and say so in Definitions 1 and 3; or redo the example with distinct histories and a non-injective reading, e.g. A -> a, B -> b, mu(a) = mu(b); the value 0.8 ln 9 = 1.758 nats is unchanged. Align Section 5.1's wording either way.

### A4. Consistency of a stochastic grammar is misdefined as rho(M) < 1

`04-model.tex` 64-66: "when the grammar is consistent: when the spectral radius of its first-moment matrix ... is below one [booth1973]".

Booth and Thompson give rho < 1 as sufficient and rho > 1 as implying inconsistency; rho = 1 can be consistent. Example: S -> S S (1/2) | a (1/2) has M = 1 and terminates with probability one (a critical branching process), with infinite expected size. The survey entry (part D) states the condition one-way.

Correction: "consistent (as it is when the spectral radius ... is below one, and is not when it exceeds one)". The remark that derivation sizes have finite moments needs rho < 1, which ML estimates give (Chi 1999).

### A5. The record comes from 19 submodules, not 20

`05-prototypes.tex` 103: "this paper's own repository and of the 20 repositories it holds as submodules, 407 commits in all".

`p3.json` lists 20 repositories including the root, and `.gitmodules` has 19 paths; `numbers.py` sets `p3-repos` to `len(repos)` = 20 including the root. The abstract's "commit records of 20 repositories" is right; Section 5.3 is wrong by one.

Correction: "this paper's own repository and the 19 repositories it holds as submodules (20 in all), 407 commits".

### A6. The two grammars of the cost check do not derive one phenotype

`05-prototypes.tex` 17: "Two grammars of one phenotype of 512 symbols were compared".

The modular grammar derives (a^8 b^8)^32; the shared grammar derives (ab)^256 (`p1_exact.py` 201-216). Only the size is shared (`numbers.py` asserts only equal `phenotype_size`).

Correction: "two grammars of phenotypes of the same size, 512 symbols". If the point is compactness against locality for one phenotype, a shared grammar of (a^8 b^8)^32 should be used instead.

### A7. "Both encodings met the added needs" is false for the direct encoding

`05-prototypes.tex` 93-94: "Both encodings met the added needs, the grammars to a median of 1.00 and the direct encoding to a median of 0.96, with some text outside valid modules remaining."

A rerun of control/direct (same seeds and code, best individual at the end of epoch 3) gives needs met 36, 34, 35, 35, 36, 34, 33, 35, 33, 36, 35, 35 of 36: all needs met in only 3 of 12 runs. The text outside valid modules is 0.3% to 6.1% of the string, worth at most 0.018 of fitness; the shortfall to 0.96 comes mainly from unmet needs (one to three missing).

Correction: "The grammars met every added need in every run; the direct encoding reached a median of 0.96, meeting all 36 needs in 3 of 12 runs and missing one to three in the rest."

### A8. The "valley" of the two-symbol change is an artefact of the selection's tie rule, and it is a plateau

`05-prototypes.tex` 89-92 (item 3), and 158-160 ("the valley that a coordinated change opens for any encoding"); also the conclusion's echo.

For the grammar, changing O to "[" leaves fitness at -0.3, exactly as before: the intermediate is neutral, a plateau, not a valley. Crossing it needs one neutral step followed by one improving step. p2's survivor selection is `sorted(scored + children, ..., reverse=True)[:MU]`; Python's sort is stable under `reverse=True`, so a parent wins every tie with a child of equal fitness and equal length. Together with the length tie-break, the population shrinks to minimal individuals (the best is a single module of three symbols in 11 of 12 runs, confirmed by rerun), after which a neutral variant can enter only by displacing a strictly worse parent, and none remains.

Side check: the same p2 code for change/grammar-incremental, reimplemented, reproduces the published 1 of 12; with one change, children placed before parents so that a child wins ties, the grammar regains fitness 1.00 in 12 of 12 runs.

So the result reflects the tie rule, not the encoding or the coordination. It also contradicts Section 3.4 (`03-life.tex` 44-45), which recommends accepting neutral variation ("variations that leave the project unchanged keep a population diverse at zero cost in fitness").

Correction: report the result with the selection rule stated, add the neutral-acceptance variant, describe the landscape as a neutral plateau, and drop "for any encoding" (two encodings and one selection scheme were tried). Note also that the direct encoding applies one or two edits per child (`mutate_direct`, `randint(1, 2)`) while the grammar applies exactly one, so "flat under single mutations for both encodings" does not describe the direct operator.

### A9. Taking up a production need not lower the debt

`04-model.tex` 273-274: "every production taken up moves into G_pi and lowers the debt".

The debt is a divergence between two distributions. Adding a production to G_pi changes the weights of its left-hand side and so the whole of P_{G_pi}; the divergence to P_{G_epsilon} can rise (for instance if the evolved grammar uses that production rarely and the person's grammar now gives it substantial weight). Nothing in the paper proves monotonicity.

Correction: "can lower the debt", or state conditions (e.g. the production is taken up with the weight it has in G_epsilon and the left-hand side's other weights are renormalised as there), with a proof.

### A10. The stochastic cost formula is an upper bound, not an equality

`04-model.tex` 237-238: "the expected cost is the sum over addresses of the probability that the draw at the address changes times the cost below it".

When draws change at an address and at one of its descendants, the descendant's subtree is counted twice, although it is re-derived once (and may no longer exist). Equality holds only if each address is counted when it is the highest changed address on its path.

Correction: "is at most the sum ..." or count only the highest changed addresses.

### A11. The kind called "release notes alone" carries many other acts

`05-prototypes.tex` 145-146: "another, with weight 17.0%, is the commit that adds to release notes alone."

In `p3.json` this kind has R and Rx likely (theta >= 0.5) and eleven further acts with probability 0.2 to 0.5 each (A, C, Do, F, I, K, Mr, O, R+, Rm, T). A sample from it carries several of them on average. `numbers.py` asserts only `acts_likely == ["R", "Rx"]`.

Correction: "the commit that adds to the release notes and their index, with a scatter of other acts".

### A12. The two-part code does not charge every production its right-hand side

`05-prototypes.tex` 116-117: "The two-part code charges each production its right-hand side and each weight half a log2 of the number of commits."

In `p3_record.py` the replay grammar is charged 24 bits per production (154 productions, 3,696 bits), while the independent and kinds grammars are charged 0 bits for their right-hand sides (`Kinds.rule_bits` returns 0). The ranking survives (charging kinds 5 x 24 + 5 bits adds about 125 bits to 3,409), but the description is wrong.

Correction: describe the encoding as implemented ("the shapes of the independent and kinds grammars are fixed by the alphabet and charged only their weights"), or charge them and report the new numbers.

### A13. Section 2.3 contradicts itself on EoH

`02-background.tex` 41-42: EoH is cited because "a model turns a short description into code, a form of development", and the next sentence says "In all of these each candidate is the artefact itself or a patch to it, so that what passes between generations is the artefact." In EoH the description (the "thought") is inherited with the code; the survey (part A) reads it as a genotype developed by a model.

Correction: "In all of these but EoH ...", and say what EoH lacks (its material is one function's description, uninduced, with development at the scale of one function).

### A14. A direct encoding's variations do not touch the whole

`01-introduction.tex` 20-21: "A direct encoding makes the whole project the chromosome, so that every variation and every evaluation touches the whole."

A point edit in a direct encoding touches one locus, and genetic-improvement patches are local. The paper's own Corollary and p2 show the opposite case: the maximally shared grammar's every mutation re-derives the whole, and the direct encoding's re-development cost is zero.

Correction: "so that every evaluation, and every copy, handles the whole".

### A15. "Every reference was verified by its identifier" is false

`00-front.tex` 40-41, with `07-appendices.tex` 45-46 ("each entry with its verified identifier") and the disclosure (53).

`vonneumann1966` and `lynch2007` have no DOI (marked [U] in part C; Lynch has only an ISBN); `huang2026generative` and `huang2026debt` are unpublished with no identifier; `chi1998` and `chi1999` have no DOI (ACL Anthology records); `mech1996` is in none of the four survey parts, so its DOI was not checked by the survey. The survey itself contains [U] entries (Kitano, Roff, Rosen 1991, von Neumann, Lynch 2007).

Correction: "Every reference with a registered identifier was checked against its registry; the books and working papers without one are marked in the survey", and check `mech1996` (doi:10.1145/237170.237279) with the rest.

### A16. The front note sends the reader to the wrong section for the reasons

`00-front.tex` 31-32: "the claim ... is left open, for reasons Section 5.4 gives." Section 5.4 states what the prototypes show and names the next experiments; it gives no reasons. The reasons (positive data only, intractability, regularity, the share held by the machinery) are in Section 1.3 (54-58), Section 6.2 and Section 6.3.

Correction: point to Sections 1.3, 6.2 and 6.3.

## B. Overstatements and Claims the Evidence or Sources Do Not Carry

### B1. "Check the propositions exactly"

Abstract (`paper.tex` 91), `01-introduction.tex` 47, `05-prototypes.tex` 5 and 157.

- Proposition 1 is not checked by p1 at all; only part (b) is illustrated by p3's replay grammar.
- Proposition 2 is checked on 20,000 deterministic derivations of random walks under operators stricter than Definition 10 (they never write theta), so the definition's permissive clause (A2) is never exercised.
- Proposition 3 is checked in a variant (|P| restricted to productions with a terminal), on two deterministic grammars in which every admissible mutation costs exactly the same (8 in the modular grammar, 512 in the shared one). The measured mean would match the formula under any choice distribution, so the check cannot detect an error in the averaging; nor does either grammar exercise the "nested occurrences counted once" case.
- Proposition 4 is checked in the derivation-to-yield setting (A3).

Correction: "check three of the propositions on enumerated or sampled cases, Proposition 3 in a variant restricted to the mutable productions".

### B2. The reserved-acts prototype has no selection

`05-prototypes.tex` 28-33: "was evolved in 500 lineages" and "evolution removes the person from the process within a few variations".

The lineages are random walks under the operators, with no evaluation or selection. A side check confirms the speed: 464 of 500 unrestricted lineages carried an unguarded commit within 40 variations, the first at a median of variation 5 (quartiles 2 and 11). "Within a few variations" is therefore supported; "evolution" and "evolved" are not. Also, an unguarded commit means one commit no longer waits on the hole, which is less than "removes the person from the process".

Correction: "under random variation without selection, an unguarded commit appeared within a median of five variations in 464 of 500 lineages".

### B3. "Failing on the future as the model says it must"

`05-prototypes.tex` 150-151. Proposition 1(b) says the replaying grammar's generativity is zero. It says nothing about coverage of held-out commits; had the future repeated the past, replay would cover all of it. The 51.4% coverage is an empirical finding about this record.

Correction: "its generativity zero, as Proposition 1(b) requires, and its coverage of the future 51.4%".

### B4. Coverage does not rank the kinds and independent grammars, and their full coverage is automatic

`05-prototypes.tex` 141 ("covers every held-out commit") and 160-161 ("coverage of the future and generativity can be computed and agree in ranking the three grammars").

Both product grammars cover 100.0%, by construction: the EM update (count + 0.5)/(n + 1) keeps every probability strictly inside (0, 1), so every set of acts has positive probability. Coverage separates replay from the others and ties the other two; the held-out code length (12.55 against 17.03 bits) is what ranks them.

Correction: name held-out bits per commit, not coverage, as the measure that agrees with the two-part code and generativity.

### B5. The generativity measure rewards concentration, and its third factor is nearly constant in p3

Definition 8 (`04-model.tex` 126-135). At a fixed time t, a material that puts all its mass on one unrecorded output that holds scores Gen_t close to 1, the maximum, above any grammar that spreads its mass over many new holding outputs. The text (5, 137-139, 155-156) presents the measure as capturing a generator that "goes on producing what is new"; Proposition 1 and its commentary do not address the degenerate maximiser, which part D's synthesis (16.2, item 3) asked the paper to construct. In p3 the ownness factor against the uniform law on 2^24 sets is 0.925 to 1.000 for all three grammars, so the ranking is carried by "new" and "holds" alone.

Correction: state the degenerate maximiser after Proposition 1 and say which variant (e.g. an entropy or coverage term, or generativity accumulated over draws) the programme will test; report in Section 5.3 that "own" barely varies against this background.

### B6. Language-model evolution is not "of modest size", and the cited works do not evolve prompts

`01-introduction.tex` 22-23: "evolve programs and prompts of modest size [lehman2022, romeraparedes2024, novikov2025]". AlphaEvolve evolves whole code files (survey part A calls it "the strongest current practice of evolving large artefacts"), and the Darwin Godel Machine, cited in 2.3, evolves whole agent codebases. None of the three keys evolves prompts (EvoPrompt and Promptbreeder do, and are in part A).

Correction: "evolve functions, whole files and agent repositories, each candidate being the artefact or a patch to it", citing zhang2025 too, and drop "prompts" or cite guo2023/fernando2023.

### B7. Generative encodings' generators are evolved, not designed in advance

`01-introduction.tex` 25: "their generators are designed in advance for a class of phenotypes". In Hornby and Pollack the L-system rules are the genome; in Stanley 2007 the CPPN is evolved. What is designed in advance is the formalism. Section 2.1 (16-19) itself says "The grammar itself has been evolved".

Correction: "their formalisms are designed in advance for a class of phenotypes".

### B8. "Development is free beyond evaluation and yields the same phenotype every time"

`02-background.tex` 22. Neural cellular automata, cited in the same paragraph (mordvintsev2020), grow by many sequential, stochastically masked updates (part A: "expression takes many sequential steps"); part A's own synthesis says the developmental literature treats expression "as free (GE, CPPNs) or as a fixed simulation (NCA, ontogeny)"; PEEL and GMPE sample stochastic grammars.

Correction: "In most of this work development is either free or a fixed simulation outside the account of cost".

### B9. Staged screening is not part of the formal account

`02-background.tex` 79-80 and the third claim: "one account of the cost of an evolutionary step that includes development, incremental re-development and staged screening". The model formalises re-derivation (Proposition 3); staged screening appears only as a recommended practice with citations (`04-model.tex` 233-236), with no definition, criterion or result.

Correction: "an account ... of incremental re-development, with staged screening named as its next part".

### B10. Bennett's depth does not say a phenotype is reproduced only by development

`06-discussion.tex` 9-10: "A deep phenotype is reproduced exactly only by running its development [bennett1990]". Logical depth concerns producing an object from a near-shortest description; a developed project can be stored and copied. The slow-growth law limits fast production from short descriptions, which is the relevant claim.

Correction: "A deep phenotype cannot be produced quickly from a short description".

### B11. Citations that claim more than the survey entry, or attach to the wrong work

- `03-life.tex` 23: "Lindenmayer's systems grew plants from rules [lindenmayer1968]". The 1968 paper models filamentous organisms (part C).
- `03-life.tex` 85: "A synthetic genome boots only in a living cell [gibson2010]". Gibson et al. booted one genome in one related recipient; "only" is a generalisation.
- `03-life.tex` 66: "organisms produce more zygotes than they rear and abort the weaker [kozlowski1989]". The paper models two hypotheses (bet-hedging and selective abortion); state it as a hypothesis.
- `03-life.tex` 65: "investment in maintaining the soma is limited by what reproduction requires [kirkwood1977]". Part C: the soma receives only enough to function through its expected life under extrinsic mortality.
- `03-life.tex` 74: "the division between germ and soma arose with the transition to multicellular individuals [buss1987, michod2007]". Buss stresses that plants, fungi and many colonial animals lack sequestration.
- `03-life.tex` 96-97: "Genomes ... bloat under drift in small populations [lynch2003, lynch2007]" is stated as settled; part C notes the comparative inference has been challenged.
- `03-life.tex` 57-58: heard2014 is cited in support of transgenerational passing; its thrust is that most marks are erased in mammals, with robust transmission in plants and nematodes.
- `04-model.tex` 170-171: "Fragment grammars make the trade between storing and computing an explicit parameter [odonnell2015]". O'Donnell infers the trade from the distribution of use; part B's "explicit parameter" is the proposal's use of it.
- `04-model.tex` 177: guo2022 is cited for "grammars typed so that every member generated is valid"; part B credits validity by typing to Kajino and grammar optimisation against chemical criteria to Guo (Section 2.4 splits them correctly).
- `04-model.tex` 175: leemans2013 for "process discovery per type of object". The inductive miner is single-type; discovery per type and merging is van der Aalst and Berti (2020), in part B.
- `04-model.tex` 111-112: "memoisation keyed by arguments ... [acar2006, mokhov2018]". Memoisation keyed by arguments is Pugh and Teitelbaum (1989), in part D.
- `04-model.tex` 141: boden2004 for "the exclusion of an inspiring set for ownness". The inspiring set is Ritchie's; Boden supplies P- and H-creativity.
- `04-model.tex` 69: mech1996 is in no survey part (see A15).
- `06-discussion.tex` 21: lautemann1990 is cited for intractable "optimisations"; it concerns the complexity of membership (parsing).
- `06-discussion.tex` 30: "costs as much as a listing where it is irregular [clune2011, wolpert1997]". Neither establishes a listing cost; that is the counting argument of li2019.
- `02-background.tex` 21: "fall behind direct encodings as regularity falls [clune2011]". Both survey entries say "loses its advantage"; check the paper before keeping "fall behind".
- `02-background.tex` 63: "The no-free-lunch theorems hold across all problems". State the content: averaged over all problems, all search algorithms perform alike.
- `01-introduction.tex` 13: alberch1991 and pigliucci2010 support development as a context-dependent dynamical process; they do not establish that it "costs time and resources" or depends on "an inherited machinery" (cavaliersmith2000 and stearns1992 would).

### B12. Table 1's limit for modularity belongs to indirect encodings

`03-life.tex` 123: Modularity, limit "Gains appear only on regular projects". That limit is Clune et al. (2011) on indirect encodings; Section 3.3 gives modularity no limit, and part C's limits are that the variation must itself be modular (Kashtan and Alon) and that the cost is imposed by the experimenter (Clune et al. 2013).

## C. Minor Points of Precision and Consistency

1. **"Development" has three meanings.** Definition 5: derivation plus realisation. `04-model.tex` 95: realisation is "development proper". Proposition 3, the Corollary, p1 and p2: "development" and "re-development" count derived symbols only, with no realisation. Use "re-derivation" in Proposition 3, the Corollary and the prototypes, or say each time that realisation is left out.
2. **Record, history, R_t.** Definition 1 makes a record one DAG; Definitions 7 and 9 take a record R as one history; Definition 8 and Figure 1 take R_t as a set of histories; p3 takes a set of commits. When R_t holds manifestations, n_t should read 1[mu(x) not in R_t].
3. **Definition 2** is titled "Manifestation" and defines "reading".
4. **Definition 3** defines a derivation as a sequence of replacements, but P_G is a distribution on derivation trees (each tree has many replacement orders). The result must also be acyclic to be a record in the sense of Definition 1.
5. **The Remark's example uses a weight of 0**, which Definition 3's w: P -> (0, 1] excludes; say "production absent" or use epsilon.
6. **Definition 6.** "a function of its address, of the production chosen and of a seed" is circular; it should be the productions of the node's label. The key must be the production's identity, stable under mutation of its right-hand side; otherwise a mutation of p re-keys the race at every node labelled by p's left-hand side. Proposition 3's confinement to U_p(D) (and the appendix's justification, line 27) holds for right-hand-side mutations, not for reweighting, which changes the race at every node of that label.
7. **Proposition 3** charges "one unit per leaf" without saying of which subtree; a mutation can change the region's size. The proof's "the start production lies on every path" should read "the production at the root" (several S-productions are allowed). The rows of (I - M)^{-1} give expected node counts, not region sizes |U_p|, so "usage" for cost (`04-model.tex` 232) needs the expected number of leaves below.
8. **Corollary 1** needs k >= 1. `p1_exact.py` line 211's docstring says 2**depth symbols; the grammar derives 2**(depth+1) (the paper is right).
9. **Proposition 1's commentary** (152-155) needs the uniform law to be a material's law for (c) to apply; for strings that is easy, for typed DAGs it should be said.
10. **"Estimated by sampling with stated variance"** (`04-model.tex` 272): the plug-in estimator of relative entropy can have infinite variance; state the condition.
11. **p2's incremental cost** charges only the new or duplicated module for an insertion and nothing for a deletion. Under Definition 6, whose addresses include child positions, an insertion or deletion in S's list shifts the address of every later module (p1's `Incremental` keys by path), so the charge assumes a cache keyed by content. Say so, or count the shifted modules.
12. **p2's table** repeats the same runs: epochs 1 and 2 use the same random streams in all three environments (`seed * 7919 + variant`), so their columns are one experiment printed three times.
13. **p2 item 3**: "much of what had been built was lost" understates it for the grammar (11 of 12 runs shrank to a single three-symbol module) and does not apply to the direct encoding, whose projects stayed at 227 to 409 symbols.
14. **numbers.py** "holds the statements made in words to the results" (`07-appendices.tex` 47): several statements are not asserted (the control claim of A7, "alone" of A11, "within a few variations").
15. **p3 details** for Appendix B: it needs git, reads with `--no-merges --no-renames`, and puts the only commit of each of five single-commit repositories in the held-out part (int(0.8 x 1) = 0). The EM estimates are smoothed ((count + 0.5)/(n + 1)), not maximum likelihood. Table 3's "none" for replay's held-out bits should be "infinite (coverage below 100%)".
16. **Section 6.4**: a consolidation "accepted by a person" that touches a locked production lies outside Definition 10, so Proposition 2's guarantee then depends on the person's edit being sound; say so.
17. **Section 2.6** drops the "as far as the survey found" qualifier that Section 2.4 keeps; the three claims should carry it.

## D. Style

No em dashes and no question marks were found in the sections. Negative constructions are rare and mostly definitional ("insufficient"). Two headings begin with a wh-word and may read as indirect questions: "What the Prototypes Show and Leave Open" (5.4) and "Where the Generativity Resides" (6.3); noun phrases such as "Findings and Open Tasks of the Prototypes" and "The Residence of Generativity" would keep the author's rule beyond doubt. Table 3's cell "none" (see C15) is the one negative word in a table.

## E. What Was Checked and Found Sound

- Proposition 1 and its proof; Proposition 4's inequality, its chain rule and the Pinsker bound; 0.8 ln 9 = 1.758 nats.
- Corollary 1: k + 1 productions and 2^(k+1) symbols; with k = 8, 9 productions and 512 symbols, d-bar = 9, cost 512, as in `p1.json`.
- The modular grammar's 97 productions, size 608, d-bar 3, formula 15.8, bound 5.3, restricted formula and measurement 8 (1.6%).
- p1's 2,000 grammars, 1,662 ambiguous, 1,645 strict, maximum excess 1.1e-16; 11,114 of 20,000 (55.6%) unguarded.
- Every value in `numbers.tex` against the results files, including the generation ratio 1.9 (279.5/149) and 23 of 24 grammar runs ending at 1.00.
- p3's counts (407 commits, 310 in the era of release notes, 238 and 72, 154 distinct sets, 48.6% unseen) and the table of grammars.
- In part D, Rothlauf and Oetzel do support "either neutral or disruptive".
