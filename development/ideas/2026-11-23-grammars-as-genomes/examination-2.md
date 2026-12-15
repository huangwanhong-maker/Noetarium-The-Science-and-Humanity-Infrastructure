# Examination 2 of the Proposal Paper "Grammars as Genomes"

Status: `draft`. A second independent examination for error, made on 2026-11-23 on the revised paper (new Section 4, revised Section 5, fourth prototype, schema verified by kategoria), before the author's reading. Nothing in the paper, the prototypes or the schema was edited. Line numbers refer to `docs/reports/2026-11-23-grammars-as-genomes/sections/`. Numbering follows the rendered paper: Definitions 1 to 16 (Ontology 1, Record 2, Grammar 3, Replacement 4, Reduction 5, Invariance 6, Compression 7, Merging 8, Reading 9, Development 10, Keyed draws 11, Compactness 12, Generativity 13, Restricted operators 14, Region 15, Debt 16), Propositions 1 to 8 (Reduction 1, Invariance 2, Replay 3, Merging 4, Bounds 5, Reserved acts 6, Cost 7, Debt 8), Figures 1 to 11, Tables 1 to 6.

Side checks, run from copies outside the repository: p4 was rerun and reproduced `p4.json` exactly; the languages of p4's grammars were enumerated; p2's per-run results were read from `p2.json`; the seven hand-written references outside the survey were checked against Crossref (all seven DOIs resolve to the cited work).

Findings are ordered by severity: A, errors that make a statement false; B, overstatements and claims the evidence or the cited work does not carry; C, minor points of precision and consistency; D, style.

## A. Errors That Falsify a Statement

### A1. Proposition 6 is still false as stated: Definition 14 lets a restricted operator write an unguarded commit

`05-generativity.tex` 142-146 (Definition 14), 148-154 (Proposition 6); `08-appendices.tex` 57-61.

Definition 14 allows an operator to "write events of the kinds ρ and θ into copies of locked productions alone". Nothing requires a written θ event to receive a γ coupling from an internal ρ event. Counterexample on the running example: copy p6 whole under its existing left-hand side Gate (allowed), then write into the copy a second commit c′ coupled from the boundary draft by *keeps* only (allowed: θ written into a copy of a locked production). The copy is locked, the operator is restricted, the new alternative of Gate is reachable, and every record that uses it holds a commit with no *accepts* coupling from any acceptance. Guard-soundness fails, contradicting "every material reachable from G0 by restricted operators is guard-sound". (If a copy counts as a locked production once made, the first clause forbids changing it afterwards, and the writing clause can act only as part of the copying; the counterexample is then one operator that copies and writes at once, and the conclusion is the same.)

The proof's step "the events of kind θ lie in locked productions alone, before and after the operator. So guard-soundness is preserved" is a non sequitur: lying in a locked production is weaker than being γ-coupled from an internal ρ event in it. A second hole: "copy a locked production whole ... (as crossover and transfer between lineages do)" does not require the source lineage to be guard-sound for the same guards; a locked production transferred from a lineage with other guards can carry an unguarded θ. This is examination 1's A2 in a new form; Appendix C (150-153) says that gap "was corrected".

Correction: let a restricted operator write a θ event only together with a γ coupling from an internal ρ event of the same production (or forbid writing θ, as p1's operators do), and let copies come only from guard-sound materials with the same guards. Then the proof's induction goes through as written.

### A2. Proposition 1(a) fails for productions whose cells lie between boundary events: the dangling condition is incomplete

`04-grammars.tex` 281-286 (Definition 5), 288-296 (Proposition 1); `08-appendices.tex` 3-9.

Definition 5 constrains only internal events ("every internal event of R is incident in H only to cells in m(R)"). A cell of m(R) whose vertices are all boundary events, a coupling between two boundary events or a face bounded by such couplings, may still be incident to cells outside m(R). p4 (Figure 3) is exactly such a production: its right-hand side is one *answers* coupling between the two boundary events, so the condition is vacuous. In a record whose ontology has a primitive with a side along *answers*, reducing by p4 deletes the coupling while the face outside m(R) keeps a side along it: H′ is not a typed complex (as a functor on Rec, *along* has no value), and H′[e/R] adds a fresh coupling to which that face is not attached, so H′[e/R] ≇ H. The proof's "the removed cells were incident only to cells of m(R)" is not implied by the stated condition. (The running example's ontology has no primitive along *answers*, so the example itself is unaffected; the proposition is stated for every grammar.)

The converse half of (a) also needs the attachment of the replaced cell to be repetition-free: Definition 3(i) attaches a cell to "a sequence of events", not necessarily distinct, and if two entries coincide the copy of R is not injective, so it is not an occurrence.

Correction: require that every cell of m(R) other than the boundary events is incident in H only to cells of m(R) (DPO's dangling condition for all removed cells), and that nonterminal cells are attached to distinct events. Part (b) then holds as proved (in derived records a coupling's faces lie in the same right-hand side copy, as the proof implicitly uses).

### A3. The running example is ill-typed under Definition 2(ii) and the schema's equations

`04-grammars.tex` 73-74 (Definition 2(ii)), Figure 2 (89-120), Figure 3 (183-187, 197-198); `schema/records.cat` 98-100.

Definition 2(ii) types a coupling by a kind "whose ends are the kinds of the coupling's ends", and the schema enforces it by equality (`from . ckind = kind . src`, `to . ckind = kind . tgt`). In the running example:

- *answers* runs ask → draft in Figure 2, in `records.cat` (`to : answers -> draft`) and in p4, but ask → survey in p5 (185-186). No single coupling kind can have both targets; a record derived through p5 fails `to . ckind = kind . tgt`, the same kind of failure as the *Mistyped* record kategoria refuses.
- *weighs* runs review → accept in Figure 2 and in `records.cat` (`from : weighs -> review`), but check → accept in p6 (198). Every record the grammar derives breaks `from . ckind = kind . src` against the ontology of the verified cycle.

Moreover, the cycle of Figure 2, verified as a functor in Table 2, is not in L(Γ) for the grammar of Figure 3: no production creates a *review* event, and every derived record holds the opening request o and a *follows* coupling to each cycle's ask, which Figure 2 lacks.

Correction: give p5's first coupling its own kind (for instance *asks* : ask → survey); give p6 the *review* step of Figure 2 (check → review → accept), or rename p6's coupling and add its kind to the ontology; and either draw Figure 2 as a yield of the grammar or say that it is a record outside L(Γ). If couplings are to be typed up to specialisation (ask → generation), the schema must contain the order of kinds, which `Record` does not (it is a separate category `Kinds`), and the typing equations become inequalities.

### A4. Figure 7's caption misdescribes its own merge: the merged states do not have the same futures

`04-grammars.tex` 593-598, with the text at 545-551.

The caption says merging joins "the states that have the same futures (those reached inside a cycle, and those reached after one)". In the drawn prefix tree, the states reached inside a cycle have the accepted futures {G, GVG} (after U), {G} (after UGV), {GUG} (after V) and {G} (after VGU); the states after a cycle are final, final, not final (after VG) and final. Under k-tails as the text defines it (Biermann and Feldman), no k gives the drawn partition: at k = 0 every non-final state merges into one, the start and the state after VG among them; at every k ≥ 1 the state after U and the state after V differ, as do the state after UG (final) and the state after VG (not final). The drawn automaton is the one that merges states by the last symbol read (a first-order Markov chain over U, V, G), which is what turns VG into an accepted record.

Correction: "merging the states reached by the same symbol (after U, after V, after G)", and say that this is a merge by pasts, not k-tails; or draw the automaton k-tails actually gives.

## B. Overstatements and Claims the Evidence or Sources Do Not Carry

### B1. The DPO formulation is stated on a schema that has no nonterminal cells, and "a record is a functor" overstates the schema

`04-grammars.tex` 319-325.

- "a production is a span L ← I → R of monomorphisms, with L a nonterminal cell on its boundary events" in the functor category on Rec: Rec (Figure 5, `records.cat` 60-81) has tables of events, couplings, sides, primitives and the ontology, but none for nonterminal cells and their attachments, so L and R are not Rec-instances. The claim needs an extended schema (a table of cells with one arrow per tentacle, or a tentacle table with positions), which kategoria has not checked.
- "A record is a functor Rec → FinSet ... which keeps every equation": the equations express the typing of ends and sides and the performer, but not that a face's sides form a closed path, nor acyclicity of causal couplings, nor times, nor the specialisation order. Every record gives such a functor; not every such functor is a record. The cyclic order, kept "beside the schema" as an attribute, takes the objects out of a presheaf topos into attributed C-sets, where the adhesivity argument "functors into Set form a topos" no longer applies directly.

Correction: "every record determines such a functor"; state DPO on the schema extended by cells and tentacles, with the attribute handled as in attributed C-sets (Brown et al. 2022), and say that this extension is not yet verified.

### B2. "A change of the ontology is a functor F : Rec → Rec′" conflates the ontology with the schema

`04-grammars.tex` 326-328 and 376-378.

In this formulation the kinds are rows of each instance (the *Cycle* instance lists `Kind = {ask, ...}`), so adding or renaming a kind of event or coupling changes the instance, not the schema, and is not a functor between schemas. The verified example (Rec → RecordPlaced, adding Workspace and Version) is a change of the schema; the text calls it "a later ontology". Correction: "a change of the schema is a functor"; for a change of the ontology, use a map of the ontology's rows (a morphism of the type complex) and say how records move along it.

### B3. The verification is described as checking all five equations by derivation; it checked two

`04-grammars.tex` 372-373: "the schema is a category with its five equations, each equation holding by a derivation that a separate checker replays". `records.cat` checks two (lines 82-83), and Table 2 says "Two typing equations checked". Correction: "the schema is a category presented by its five equations; two of them were checked by a derivation that a separate checker replays".

### B4. Work of the infrastructure is attributed to Fiser et al. (2016)

`02-background.tex` 48-49; `04-grammars.tex` 422-425, 448, 525-526, 543-544.

The infrastructure's own theory note (`foundations/syntaxis/docs/theory.md`) separates what it takes from Fiser et al. from what it adds:
- *Exact replay* (525-526, "whose learned grammar replays its input exactly"): syntaxis obtains it by recording the connection for each instance (its Definition 3.1, "which is what makes the derivation exact"), positions only to rounding; Fiser et al.'s own expansion is the relaxed embedding, which "differs from Proposition 3.3's replay" (its Definition 4.1).
- *Categories by a coarse key* (543-544): syntaxis's Definition 4.2, credited there to Stolcke and Omohundro with shape as the criterion, not to Fiser et al.
- *Parsing* (02-background 48-49, "derive and parse graphs with them"): the analyser is syntaxis's module `parsing`.
- Table 3's Source cell "fiser2016" for "connection recorded per instance".

Correction: credit the replay with recorded connections, the categories and the analyser to the infrastructure's foundation, and Fiser et al. with learning rules from one plane graph by compression up to similarity and with the relaxed embedding.

### B5. Lautemann's tractable class is misstated, and the running example falls outside it

`04-grammars.tex` 300-302: "a grammar meant to be parsed is kept in a restricted class, with connected right-hand sides of bounded size". Every right-hand side of a finite grammar has bounded size, and connected right-hand sides do not make membership polynomial. Lautemann's polynomial case concerns the generated graphs (bounded degree and connected, or more generally logarithmic separability). In the running example the opening request o is coupled to every cycle's ask, so its degree is unbounded. Correction: state the condition on the generated records (bounded degree and connectivity, or bounded separability) and note that records with a hub event such as o need another parser or a reported heuristic.

### B6. The failure of greedy compression to respect units is attributed to the wrong works

`06-prototypes.tex` 289-291: "Greedy compression thus crosses the boundaries of the units of a process, the failure that the structure function and fragment grammars name [vereshchagin2004, odonnell2015]". Survey part B (item "Compactness does not fix structure") attributes that failure to de Marcken (1996, compression recovers units only under conditions) and Goldwater et al. (2009, a learner without the right dependencies stores collocations as units), and says that the structure function and fragment grammars "state what else must be weighed". Correction: cite de Marcken (1996) and Goldwater et al. (2009) for the failure, and the other two for what must be weighed against it.

### B7. The fourth prototype's conclusions credit compression with what merging alone did, and the two-part code does not choose a stopping point among the compressions

`06-prototypes.tex` 290-291 and 301-302.

- 301-302: "The planted records show compression and merging recovering a grammar close to the one that generated them". The recovered grammar is merging *without* compression (raw-1); every compressed grammar merged afterwards generalises less (generativity 0.000, 0.141, 0.417 against 0.560). Correction: "merging alone recovering ...; compression before merging recovering less, the longer it runs".
- 290-291: "compression for induction stops before it does, at a point that the two-part code of the merged grammar can choose". The two-part codes of the merged compressions are 999, 1,006 and 1,103 bits at thresholds 3, 10 and 30 (`p4.json`), the opposite order to their generativity: among compressed grammars the code prefers the one that generalises nothing. The code chooses only "no compression" (928 bits). Correction: say so; a stopping point chosen by the code is not shown.
- The understatement in the other direction is worth stating: raw-1's language equals the planted language (all 232 records of length at most 14 agree, enumerated in the side check); the remaining gap (11.14 against 11.07 held-out bits, generativity 0.560 against 0.611) is in the weights.

### B8. The second prototype's grammar is not "the form an induction returns"

`06-prototypes.tex` 56-59: "This is the form an induction returns on a record of modules, the shared productions being the brackets". Under Definition 7 a pattern of one cell has gain m(1 − 1) − 1 = −1, so compression never makes the productions O → ⟨ and C → ⟩, and Re-Pair does not either. The shared bracket productions are designed into the genome. Correction: "a form chosen to hold the brackets as shared productions; an induction by compression would not return it", or show an induction (merging) that does.

### B9. Appendix C says the first examination's gap in a proof was corrected

`08-appendices.tex` 150-153. See A1: the gap persists in a new form. Correction: correct A1, or say which findings remain open. Likewise "Eight propositions are proved" (abstract, `01-introduction.tex` 51-52, conclusion) should wait for A1 and A2.

## C. Minor Points of Precision and Consistency

1. **"Locked" counts boundary events, so every production of the running example is locked** (`04-grammars.tex` 135 and Figure 3). Every right-hand side contains an event of the reserved kind *ask*: p1, p2, p4 and p5 as the boundary event o or a, p3 as an internal ask, p6 as accept. Under Definition 14 no production of the example can then be varied. Even with "internal event", p3 is locked by its internal ask, while Figure 3 marks only p6. Correction: "locked when its right-hand side contains an internal event of a reserved kind", and mark p3, or make the person's ask a boundary obligation rather than an internal event of p3.
2. **Definition 1 gives every kind a performer**, but *request* (ask by a person; prompt, report by agents) and *act* have specialisations with different performers, contradicting "every event of kind κ is an event of kind κ′". Give performers to the most specific kinds only, or make the performer a set.
3. **Definition 2(iv) refers to "couplings of causal kinds"**, which Definition 1 does not mark.
4. **Definition 3's guard repeats guard-soundness**: a guard is defined to satisfy the very condition Proposition 6 then calls guard-sound, so "G0 guard-sound" is automatic. Define a guard as the triple of kinds alone. "A free kind" is undefined (presumably not reserved).
5. **Definition 7's key must include the boundary**: occurrences of one key may differ in which events are incident outside them; one production X → Q with a fixed boundary sequence cannot reduce both, and an internal event incident outside violates Definition 5. Key the pattern together with its marked, ordered boundary.
6. **Definition 14, copying under an existing left-hand side**, needs the same boundary type.
7. **Definition 8's admissibility is used nowhere.** A renaming merge leaves every right-hand side's events as they were, so it preserves guard-soundness whatever it merges; yet merges rename cells inside locked productions and are not restricted operators, so Proposition 6 does not cover grammars produced by merging. Say what admissibility is for, and add merges to Proposition 6.
8. **Proposition 2** needs the procedure to be deterministic (or the statement to be about sets of reductions). For the geometric instance, keys "rounded at a tolerance" are invariant only away from the boundaries of the rounding cells, as syntaxis's own Proposition 5.2 says ("up to the rounding"); Table 3 lists them as keys in the sense of Definition 6.
9. **The Remark's weights** (1/2, 1/2, ε) and (ε, 1/2, 1/2) do not sum to one (`05-generativity.tex` 64-65); the race is scale-invariant, but Definition 3 requires sums of one. In the appendix (45-47), "the draw changes only when k is drawn after and not before, with probability q_k − p_k" also needs the inclusion "k drawn before implies k drawn after" (true, since ξ_k/q_k ≤ ξ_k/p_k ≤ ξ_j/p_j ≤ ξ_j/q_j); state it.
10. **Wrong proposition cited** (`04-grammars.tex` 527-528): "its language is the record (Proposition 5(b))". The language is Proposition 3; Proposition 5(b) gives generativity zero. Also "the records".
11. **"Figure 4 shows a derivation tree of two cycles and its yield"** (238): the figure shows the tree only.
12. **The start's label** is S in Definition 3(iii) and *Project* in the text (214) and Figure 3.
13. **Table 2's row "The placed schema; the inclusion"** covers four statements (category, functor, full, faithful) with three verdicts; the table shows 16 verdicts for 17 statements.
14. **Table 3 and 431-433**: the infrastructure's grammars of 2-simplices identify triangles up to similarity (letters as angle triples, syntaxis Definition 6.1), not up to combinatorial isomorphism. The Source cell implies the existing instance; say that the combinatorial group is the planned one.
15. **"The structure of a drawing is metric in the plane"** (430-431): Sim⁺(2) keeps shape, not distance. Write "geometric up to similarity".
16. **Context-freeness for complexes** (230-232) is cited to work on hypergraphs; it holds here because faces lie within one right-hand side (141-145). Say so.
17. **Section 4.8 says each merge is kept when it shortens the two-part code** (547-548); p4 chooses k globally, all k-tails merges at once.
18. **p4's k-tails** keep continuation markers ("…") in the tails (`p4_act_grammar.py` 134-143), a stricter test than Biermann and Feldman's accepted futures. State it in Appendix B.
19. **Figure 7 caption**: "Compression folds repeated pairs" while the figure shows triples (U → A D K); either show the nested pairs or say "repeated patterns".
20. **Figure 11 caption**: "one state ... holds nothing"; 2 of 20,000 samples hold (0.0001).
21. **lack2005** (02-background 51-52; 04-grammars 322-323): the theorem that every topos is adhesive is Lack and Sobociński (2006), "Toposes are adhesive"; the 2005 paper suffices for functor categories into Set, which is what the paper uses. Write "categories of functors into Set are adhesive". Section 2.4 also inverts the history: the adhesive setting predates Ehrig et al. (2006), whose theory is stated in it.
22. **patterson2022**: "the attributed form of such instances is a standard data structure" (321-322). The paper describes and implements acsets; write "is implemented as a data structure".
23. **`records.cat` comment** (166-167): the record pushed forward along Place is said to have "no workspace and no version". The left Kan extension gives each event a fresh workspace and each workspace a fresh version, since `at` is total. The paper does not repeat the comment.
24. **Seven references are hand-written outside the survey** (fiser2016, lack2005, spivak2012, patterson2022, brown2022, moulton2018, biermann1972, in `make_bib.py`). Their DOIs resolve to the cited works (checked against Crossref), but the survey holds no entry saying what each establishes, which Section 2's "surveyed in four verified parts" implies.
25. **Residual uses of "development" for re-derivation**: `07-discussion.tex` 8-9 ("what incremental development saves").

## D. Style

No em dashes, no question marks, and no question forms in headings, captions or table headers were found. Clear negative constructions with an affirmative form at hand:

1. `04-grammars.tex` 236: "and is not when it exceeds one" → "and is inconsistent when it exceeds one".
2. `06-prototypes.tex` 297: "lost within a few variations when they are not" → "when they are unrestricted".
3. Figure 11: tick label "merged, no chunks" → "merged, uncompressed"; caption "holds nothing" → "almost none of whose samples hold".
4. Table 3: "Edges may not cross", "Triangles may not overlap" → "Edges disjoint except at nodes", "Triangles disjoint in their interiors".

## E. Findings of Examination 1 and Their State

Corrected: A1 (the race's bound now 2TV/(1+TV), TV exactly for one reweighting), A3, A4, A5, A6, A7, A8 (tie rules, plateau, neutral variants), A9, A10, A11, A12, A13, A14, A15, A16; B1 to B10, B12; in B11 every item except the one below; C2, C3, C5, C6, C7, C10, C11, C12, C13, C15, C16, C17; D.

Remaining:
- **A2**, in a new form (A1 above); Appendix C says it was corrected.
- **B11, odonnell2015**: Section 2.5 (63-64) still says fragment grammars "make the trade between storing and computing a parameter"; the survey says they formalise the trade and infer storage from the distribution of use. The new citation at `06-prototypes.tex` 290 is B6 above.
- **C1** in part: C25 above.
- **C4** in part: L(Γ) is "the set of records derived", but nothing makes a derived complex acyclic or timed; the context condition appears only in Table 3.
- **C8**: `p1_exact.py` 211 still says the shared grammar derives 2**depth symbols (it derives 2**(depth+1)); the paper is right.
- **C9**: Proposition 5(c)'s commentary still assumes a material whose law is uniform over records of bounded size; for typed complexes up to isomorphism no grammar with product weights need realise it.
- **C14** in part: `numbers.py` asserts most statements now, but not raw-1's guard kept at 1.000 nor the "single module of 3 symbols" in 11 of 12 runs (it asserts the median).

## F. What Was Checked and Found Sound

- The Remark's J formula, J ≥ (1 − TV)/(1 + TV) via Σmin/Σmax, the bound 2TV/(1+TV) attained at 2/3 in the example, and the single-reweighting case equal to TV, the least over couplings (with the step noted in C9).
- Proposition 3 (given C5), Proposition 4, Proposition 5 (a) to (d) including the accumulated measure; the claim that Gen_t is maximised by a material concentrated on one unrecorded holding record (Σ P²/(P + U) is convex in P, so its maximum over the simplex is at a vertex).
- Proposition 7 and Corollary 1 (k + 1 productions, 2^(k+1) symbols); the cost bound at the end of Section 5.4 with the highest changed addresses.
- Proposition 8, its strictness example (0.8 ln 9 = 1.758 nats), the chain rule and Pinsker's bound.
- Booth and Thompson's condition stated one-way and Chi and Geman for maximum likelihood.
- Table 2 against `schema/figures/README.md` (17 statements, objects and arrows, both refusals, the Kan extension "universal against the functors tried"), apart from C13.
- Every value of Section 6 against `p1.json` to `p4.json` and `p2.log`: 47 of 48; regained 1 of 12 under the parent rule; 11 of 12 runs at 3 symbols; control direct 6 of 12, missing 1 to 4; the generation ratio 1.9; p3's table and kinds; p4's table, the chunk ADRCTADKRCT, CT the first production, the guard kept by every chunked grammar by construction. p4's forward probability over chunk expansions, its two-part code and its generativity compute what the paper says; no bug changes a reported number.
- The p2 tie rules: `children + scored` or `scored + children` under Python's stable sort with `reverse=True` implement "child wins" and "parent wins" as stated.
