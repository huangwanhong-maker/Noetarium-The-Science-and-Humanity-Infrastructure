# Examination 3 of the Proposal Paper "Grammars as Genomes"

Status: `draft`. A third independent examination for error, made on 2026-11-23 on the revision that adds Section 5 (representations of a record, the geometric and spin-foam versions), the fifth and sixth prototypes, and the integration of the author's working papers. Nothing in the paper, the prototypes or the results was edited. Line numbers refer to `docs/reports/2026-11-23-grammars-as-genomes/sections/` (and `paper.tex` for the abstract). Numbering follows the built paper: Definitions 9 (Lane drawing), 10 (Geometric key), 11 (State sum); Propositions 5 (geometric version), 6 (spin-foam form), 7 (locality), 8 (closure); Corollary 1 (tilted grammar); Figures 8 and 9; Tables 4 (representations), 8 (P5) and 9 (P6).

Side checks, run from scripts in the session scratchpad that import the prototypes unchanged (`exam3/p5_instrument.py`, `exam3/p5_rhythm.py`, `exam3/p6_instrument.py`): P6's random stream was replayed to see which derived records were compared; P5's grammar was replayed from its rules and lane maps; P5 was rerun with the slow review switched off, with and without jitter; the closed forms of Section 7.6 were recomputed.

Findings are numbered once through the report. Part I holds the findings (errors, overstatements, gaps, style); Part II holds suggestions that correct nothing false.

# Part I. Findings

## A. Errors

### 1. The fifth prototype's explanation of its extra rules is false, and its induced grammar does not tell rhythm from tempo

`06-prototypes.tex` 336-344 (and Table 8); `045-versions.tex` 102-104.

The text says the geometric version "needs more rules than the topological one, 20 against 15, for a little less compression, since it tells rhythms apart". Three facts contradict it.

- Rerun with the slow review switched off (same records, same random stream, jitter kept), the geometric version learns the same 20 rules and leaves the same 97 symbols (45 symbols in its rules against 44). The rhythm is not what makes the extra rules. With the jitter also off, the geometric version learns 15 rules (101 symbols left); the prototype's own run without jitter but with slow reviews gives 20 (`p5.json`, `without_jitter`). The effect is confounded: in the reported run, timing noise near cell edges and the random pauses split the longer windows' keys, so greedy compression prefers short windows.
- No induced rule distinguishes a slow review. The 20 rules are listed by the side check: the only rules containing a review are X5 = (R, X4) and X6 = (R, X2), each of two elements, and a window of two elements always has normalised times (0, 1), key times (0, 20) (`p5_geometric.py` 74). The rule (C, T) was made before any rule with R, so the window (R, C, T) of Figure 8 never forms. A slow review is the same rule X5 placed with a three times longer span, exactly as the text says of a change of tempo. In the induced grammar, rhythm and tempo are both carried by placements.
- The evidence offered for telling rhythms apart (12 order keys splitting into 25 geometric keys; 6 of 6 rhythm pairs split) comes from keys of whole cycles computed outside the induction (`refinement_of`, lines 163-193), and cycles of 7 or 8 events exceed `KMAX = 6`. Of the 13 extra whole-cycle keys, 7 are jitter (25 with jitter against 18 without).

Severity: error (an unsupported causal claim, and a claim about the version that its induced grammar contradicts). Correction: say that the geometric key of a whole cycle tells rhythm from tempo (6 of 6 pairs, 0 of 14 tempo groups split without jitter), while the grammar induced at `KMAX = 6` by greedy compression absorbs both into placements; drop "since it tells rhythms apart", or report the run with slow reviews off. In Section 5.2 qualify "a cycle whose review takes three times as long is another rule": it holds for patterns of at least three events that contain the review and a later event, which P5's induced grammar does not form.

### 2. The factorisation check covered 39 records, not 40, and not the largest one reported

`06-prototypes.tex` 364 (Table 9) and 372-373; `p6_spin_foams.py` 175, 183-187.

The whole record's sum is computed only when `len(faces) <= 12`; otherwise `whole` is `None` and the comparison is skipped, while the maxima of couplings, faces and panels are taken over all 40 records. Replaying the random stream: 39 records were compared (19 of 20 over Z2, 20 of 20 over Z3); the one skipped record has 36 couplings, 15 faces and 3 panels. The compared records have at most 33 couplings and 11 faces, and 16 panels. Table 9's "40 derived records ... up to 36 couplings and 15 faces, 19 panels" describes the generated records, not the checked ones.

Severity: error in the reported scope. Correction: "39 derived records over Z2 and Z3, up to 33 couplings and 11 faces, 16 panels", or compute the large record's sum by elimination (Proposition 8's method, cost 2 to the largest scope) so that all 40 are compared.

### 3. Table 4 assigns representations to prototypes that do not use them

`045-versions.tex` 15-17 and 33-34 (Table 4).

- "Sequence of kinds ... P3, P4" and "the word read by ... the third and fourth prototypes": P3 reads each commit as a set of kinds of act (`p3_record.py` 106, 234-235, `frozenset`), and Section 7.3 calls its grammars "a regular grammar of depth two over sets of acts". No sequence is read.
- "Typed complex ... P1, P2": Section 7's own opening (`06-prototypes.tex` 10-11) says "The first four use strings, sets and sequences of kinds in place of complexes". P1's grammars are string grammars (`p1_exact.py` 253-262) and P2's project is a string of modules.

Severity: error (inconsistent with the code and with Section 7). Correction: Sequence of kinds, P4 (and P5's chains); Typed complex, none yet (the first task of the programme) or P6 for couplings and faces alone; add a row or a note "Set of kinds per commit, P3".

### 4. "Intransitivity of matching under a tolerance" misnames the effect the fifth prototype measures

`045-versions.tex` 107-109; `06-prototypes.tex` 343-344.

The geometric key matches two patterns when their rounded normalised times are equal (Definition 10). Equality of keys is an equivalence relation, hence transitive. What rounding costs is discontinuity at the edges of the grid's cells: times arbitrarily close but on either side of an edge get different keys. The prototype's text says exactly this ("each of the splits is a time pushed across the edge of a cell of the grid") and then attributes it to intransitivity. Intransitivity belongs to matching within a tolerance without a grid (|q - q'| <= sigma), the relation of Kuramochi and Karypis that the survey (Part E, Section 8) contrasts with quantisation.

Severity: error (conceptual mislabel). Correction: "on noisy drawings up to the splitting of patterns whose times lie near the edge of a cell"; in Section 5.2, "rounding to a grid keeps matching transitive at the price of splitting patterns near the edges of its cells; matching within a tolerance would keep them together and lose transitivity".

### 5. The survey is said to have four parts and the background five bodies of work; it has five parts, and Section 2 omits the literature of the new section

`02-background.tex` 3; `08-appendices.tex` 170 and 243; `00-front.tex` 39-43.

Section 2 says "five bodies of work, surveyed in four verified parts". Appendix B says the survey "is in survey/, in five parts", Appendix C says "the five parts of the survey", and the folder holds parts A to E. Section 2 has six subsections on bodies of work before the companion papers. The literature of Part E (lattice gauge theory, spin foams, group field theory and tensor models, elimination along tree decompositions, partition functions of weighted grammars, drawings of process records in lanes), on which Section 5 rests, appears neither in Section 2 nor in the front note's list "generative and developmental encodings ..., grammar induction, process mining, developmental biology and the theory of evolvability".

Severity: inconsistency (minor error). Correction: "six bodies of work, surveyed in five verified parts"; add a subsection or a paragraph on state sums, spin foams and drawings in lanes to Section 2, and add these fields to the front note.

### 6. The history complex is credited with a triangulated grammar it does not state

`04-grammars.tex` 453-456.

"A grammar of triangulated 2-complexes, glued along edges or rewritten by Pachner's moves, ...; it is the instance for histories read as event 2-complexes [huang2026history]." The abstract of `huang2026history` describes finite cell complexes in which occasions are vertices, repeated presences are worldline edges and sustained ties are two-cells; in the History Complex these two-cells are lenses bounded by two worldline edges, not triangles, and the abstract states no grammar. The triangulated grammar is the infrastructure's grammars of 2-simplices (Table 3's source cell).

Severity: overstatement (misattribution). Correction: "a grammar of 2-complexes (triangulated, as in the infrastructure's grammars of 2-simplices) could serve histories read as cell complexes [huang2026history], whose two-cells are sustained ties". The parallel phrase at 3-8 ("as the history complex reads historical records: its vertices are events ..., its edges are typed couplings ..., its faces are primitives") is best followed by a clause saying that the history complex's edges are worldlines and its two-cells ties.

## B. Overstatements

### 7. "Prototypes check three of them" understates and contradicts Tables 8 and 9

`paper.tex` 119-120 (abstract); `01-introduction.tex` 58; `06-prototypes.tex` 386.

The fifth prototype checks Proposition 5 (invariance, the tempo and rhythm statements of (b) on whole cycles, the replay bound of (c)), and the sixth checks Propositions 6, 7 and 8 and Corollary 1 (Table 9 names them). The abstract's "check three of them", the contribution "check three propositions" and Section 7.7's "The checks confirm three of the propositions" all count P1 alone.

Severity: overstatement by omission, an internal inconsistency. Correction: "check seven of them and a corollary", or "the first checks three of them ... and the fifth and sixth check the propositions of the two versions".

### 8. Three of the fifth prototype's checks are weaker than their words

`06-prototypes.tex` 332-339; Table 8 rows 322, 324; `p5_geometric.py` 70-75, 114-116, 132-146, 200-202, 226.

- "replays every record, the kinds, the lanes and the order exactly": `expand_node` copies each stored child (`placed = dict(child)`, line 139), so kinds and lanes are compared with themselves; the lane map `first_lanes` is stored and never read, `kind` and `r` are unpacked and unused, and lines 114-116 are a no-op. Only the order of flattening and the times are tested. A replay that takes kinds from the rule and lanes from the lane map (side check) gives the same result, so the claim is true, but the code does not establish it.
- "every pair of geometric keys that agreed had agreeing order keys": the geometric key is `order_key + (times,)` (line 75), so this holds by construction and is no evidence for Proposition 5(b).
- "the rules learned and the number of uses of each were the same every time": the code compares only the sorted list of (rule length, uses) (lines 200-202, 226). The side check, on 20 fresh maps, found the rule keys themselves identical, so the claim is true; the stated check is weaker.

Severity: gap in the evidence (claims true on recheck). Correction: replay kinds from the rule and lanes from the placement's map; compare the rule keys under the maps; describe the refinement check as holding by construction, or test it on keys built independently.

### 9. "For a little less compression" depends on leaving out the rules

`06-prototypes.tex` 337-338; Table 8 row 321; `numbers.py` 271.

The comparison counts the symbols left at the top level (97 against 95). Counting the rules' own symbols, the geometric grammar has 44 + 97 = 141 symbols and the topological 50 + 95 = 145 (rule lengths: geometric 17 of length 2, 2 of 3, 1 of 4; topological 9 of 2, 1 of 4, 2 of 5, 3 of 6), so by total size the geometric version is the smaller. It also stores a placement for each of its 386 applications, which the topological version does not.

Severity: overstatement (the direction of the comparison depends on the measure). Correction: report total sizes, or say "two more symbols left at the top level, with fewer symbols in its rules".

### 10. Table 9's "random complexes" are random incidence tables

`06-prototypes.tex` 363; `p6_spin_foams.py` 154-162.

`check_duality` draws each face as a random signed set of 2 to 4 couplings, with no vertices and no closed boundary. The character identity of Proposition 6 holds for any integer incidence matrix, so the check is valid for it, but it does not exercise the reading of the labellings as the second homology, which needs closed boundaries.

Severity: overstatement (minor). Correction: "60 random signed incidences of faces on couplings over Z2, Z3 and Z4".

### 11. "Tilting by Z-bar multiplies every face by c-hat(0) > 1" holds for the example's weight only

`045-versions.tex` 245.

Definition 11 admits any positive w with positive Fourier coefficients; c-hat(0) is the mean of w and can be any positive number (halve w). For the example, c-hat(0) is the mean of exp(beta cos(2 pi k/N)), which exceeds 1 by Jensen's inequality since the cosines average to 0 for N >= 2 (cosh 0.8 = 1.337 for N = 2). Severity: overstatement (minor). Correction: "multiplies every face by c-hat(0), which exceeds one for the example's weight".

### 12. "Counts its closed shells" overstates a weighted sum

`paper.tex` 114 (abstract); `07-discussion.tex` 118.

The relative state sum is the sum over 2-cycles S of tanh^|S| beta (Proposition 6), a weighted sum; it counts the 2-cycles only in the flat limit beta to infinity. Section 5 itself says the weight "measures" the closed shells (`045-versions.tex` 209), and the 2-cycles over Z2 need not be surfaces. Severity: overstatement (minor). Correction: "weighs its closed shells" or "sums over its closed shells".

### 13. "The product over applications gives 4.279" includes the closure faces' trivial factors

`06-prototypes.tex` 378-379; `p6_spin_foams.py` 371.

The code's `product` is the product of the gates' sums times c-hat(0)^3 for the three closure faces: cosh^2 0.8 * cosh^3 0.8 = cosh^5 0.8 = 4.279. The product over the applications alone, Proposition 7(b)'s product, is cosh^2 0.8 = 1.789, since no application holds the closure faces. The ratio 1.129 is exactly the record's relative weight because cosh^5 0.8 = c-hat(0)^|F|. Severity: overstatement (imprecise). Correction: "the product over applications, each closure face counted at its trivial factor c-hat(0), gives 4.279", or in relative terms "the applications' relative weights multiply to 1 where the record's is 1.129".

### 14. Pareto tiers on point estimates do not keep only the comparisons the evidence warrants

`05-generativity.tex` 140-144 (with `huang2026partial`).

"a selection that keeps the materials no other dominates, in tiers, keeps the comparisons the evidence warrants and leaves the rest open, as the author's inquiry ... asks". Generativity, cost and debt are estimated (generativity from 20,000 samples in P3 and P4; Section 8.7 lists estimators with stated variance as future work). Non-dominated sorting on point estimates keeps every observed dominance, warranted or not. The cited abstract asks for preserving warranted partial comparisons and distinguishes evidential warrant; it does not name tiers. Severity: overstatement (mild). Correction: "a selection that ranks one material above another only where the evidence warrants the dominance, for instance where the estimates' intervals separate, keeps ..."

### 15. The restricted operators exclude edits of norms; they do not make persons perform them

`05-generativity.tex` 166-170.

"The restricted operators leave every such change to an act that a person performs and the record keeps." Definition 17 and Proposition 10 exclude edits of locked productions; who then performs such an edit and whether it is recorded is the governance arrangement of Section 8.4, not a consequence of the operators (the preceding sentences at 163-165 say so). The phrase "questions of the formation of evaluative norms" also reads a guard, a procedural rule on who must act before a commit, as an evaluative norm; the link to `huang2026norms` holds if the acceptance is read as an evaluation, which may be said. Severity: overstatement (mild). Correction: "The restricted operators exclude every such change, which the arrangement of Section 8.4 leaves to an act that a person performs and the record keeps."

### 16. "A larger group ... has fewer and more general rules" is a tendency

`045-versions.tex` 22-23.

Under greedy compression a coarser key can give as many rules as a finer one: in the side check, with neither slow reviews nor jitter, both versions learn 15 rules. Severity: overstatement (minor). Correction: "tends to have fewer and more general rules".

## C. Gaps in Definitions and Proofs

### 17. Definition 10's replacement places boundary events, which already have their places

`045-versions.tex` 70-74, 93-95; `08-appendices.tex` 50-54.

"the replacement places the i-th event of Q-hat at (b + a q-hat_i, pi(l-hat_i))" applies to every event of Q-hat. In a replacement at boundary events (Definition 4, which Section 5.2 says the geometric version uses), the boundary events are identified with events that already have a time and a lane; placing them again conflicts whenever the rounded time differs from the actual one, or when two applications share the boundary event. For the same reason "the innermost application that contains the event" in Proposition 5(c) and its proof is not unique: a boundary event shared by two sibling applications is contained in both. The fifth prototype contracts whole windows and has no boundary events, so it does not meet the case.

Severity: gap. Correction: let the placement position the internal events of Q-hat only, the boundary events keeping their positions, and replace "the innermost application that contains the event" by "the application in which the event is internal".

### 18. Definition 10 keys patterns of events only, and its right-hand side omits the couplings

`045-versions.tex` 61-75; `06-prototypes.tex` 307-310; `p5_geometric.py` 121-123.

After the first compression step the sentential forms hold nonterminal cells, and later patterns contain them. Definition 10 gives such cells neither a time nor a lane, so their keys are undefined; P5 uses the time and lane of the cell's first event, a convention the paper should state (Section 7.5 also describes its windows as "consecutive events"). The right-hand side Q-hat is listed as "kinds, canonical lanes and canonical times", without the couplings C_Q that the key contains and that the replacement must create (and without the boundary sequence, which examination 2 (C5) asked keys to carry). P5's key also omits C_Q; on these chains the couplings are fixed by the kinds, so the omission is harmless there.

Severity: gap. Correction: define the time and lane of a nonterminal cell in a pattern (the first event's, or the start of its placement); let Q-hat carry its couplings, faces and boundary sequence.

### 19. The key omits faces, so the refinement and the replay are proved only for patterns without them

`045-versions.tex` 36 (Table 4), 44-50, 61-70, 89-95, 99-102.

Definition 9 draws events and couplings and Definition 10's key lists kinds, lanes, couplings and times; neither holds faces. Proposition 5(b) is restricted to chains, but the sentence that follows ("The geometric version is thus a refinement of the grammar of records") drops the restriction, and two patterns with one geometric key and different faces would be one rule geometrically and two topologically. Proposition 5(c) appeals to Proposition 3, which needs the occurrences of one key to be copies of one right-hand side; without faces in the key that fails for patterns with faces. Table 4 lists faces neither as kept nor as forgotten by the lane drawing.

Severity: gap. Correction: add the faces of Q (as sets of positions with their kinds) and its boundary to the key and to Q-hat, which makes (b) hold beyond chains; or restrict (c) and the refinement claim to patterns without faces and list faces under "Forgets" in Table 4.

### 20. Proposition 5(b) needs three hypotheses it does not state

`045-versions.tex` 44-47, 89-90; `08-appendices.tex` 44-47.

(i) Distinct actors must have distinct lanes: Definition 9's "let each actor have a lane" allows two actors on one lane, and then the lanes up to renaming do not determine the actors up to renaming that the topological key holds. (ii) "Chain" is undefined (a path of causal couplings, presumably). (iii) The proof's "the listing by time is the causal order" needs times to increase strictly along causal couplings; with a tie, the tie-break by kind can list two coupled events against their causal order. Severity: gap. Correction: state an injective map from actors to lanes, define a chain, and read Definition 2(iv) as strict increase.

### 21. Proposition 8 is stated in a setting that Definition 3 excludes

`045-versions.tex` 252-260; `08-appendices.tex` 93-104; `p6_spin_foams.py` 260-292.

Under Definition 3 every face lies along couplings of one right-hand side (Proposition 7's hypothesis "as Definition 3 requires"), so no record of L(Gamma) has faces across applications. The closure couplings of the prism join internal events of two different gates, which no production can create, since a right-hand side couples only its own events and its boundary events. The proposition then assigns faces to "the deepest node ... whose subtree created all its couplings", which is undefined for couplings no node created; P6 assigns them to the root by fiat (line 292). Section 8.6 lists "closure faces generated by productions" as further work, which confirms that the setting lies outside the present grammar.

Severity: gap. Correction: state the setting: a derived record to which couplings and faces across applications are added, each added coupling assigned to a node of the derivation tree (for instance the lowest common ancestor of its ends' creators); then the proof goes through as written. Also, at 257, "each node summing the variables created in its subtree that no face assigned above it uses" literally includes variables already summed lower down; write "the variables of its scope that no face assigned above it uses".

### 22. Corollary 1 divides by inside values that can be zero, and the placement is not an element of the group

`045-versions.tex` 231-239; 71-74.

(i) w''(p) divides by Z'(X); a label from which no finite derivation tree exists has Z'(X) = 0. Add "every label derives at least one record". (ii) A placement's lane map sends the canonical lanes 1, ..., m into Lambda; it is an injection, not a role-preserving permutation of Lambda, so "g = (a, b, pi) in H_lane" holds only after extending pi; and a pattern whose events share one instant has span a = 0, outside Aff+. (iii) q-hat_i in sigma Z intersected with [0, 1] requires 1/sigma to be an integer or a rounding rule: for sigma = 0.4 and q = 1, [2.5] rounded up gives q-hat = 1.2. (iv) Proposition 5(a) holds in exact arithmetic; in floating point an affine map can move a normalised time across a cell edge. Severity: gaps (minor). Corrections as stated.

## D. Minor Points of Precision

23. **Figure 8(b) draws the second rule off its grid** (`045-versions.tex` 152, 159). The acceptance of X' is drawn at 0.923 x 8 = 7.38, between ticks, while the canonical time is 0.90 (tick 18 at 7.2), as the label beneath says. Draw it at 0.90, or say that the dot marks the unrounded time.
24. **"The four statements of Section 5"** (`06-prototypes.tex` 351). Section 5 holds five statements, Proposition 5 among them; refer to Section 5.3, which needs a label.
25. **Table 9's tilt row** (`06-prototypes.tex` 366; `p6_spin_foams.py` 245). The 88 trees not summed by the state sum are weighted by the product of the production factors, the factorisation itself, so for them the check tests only the cancellation of inside values. Say "252 of them by the state sum, the rest by the production factors".
26. **The tetrahedron's labels over Z_N** (`045-versions.tex` 210-212). With the prototype's orientations the admissible labellings of p7 are (t, t, -t, -t, 0) for t in Z_N (side check, N = 2 to 5). "Four faces whose labels can all be the same non-zero element" holds over Z2 or when the faces are oriented as the boundary of the tetrahedron; say "oriented coherently".
27. **Newton's method** (`045-versions.tex` 243-244). The cited convergence from zero is for the decomposed method, the nonterminals grouped into classes of mutual recursion (Nederhof and Satta; Etessami and Yannakakis decomposed Newton). Add "decomposed".
28. **Oeckl and Pfeiffer prove the non-abelian duality on lattices** (`045-versions.tex` 213-214). Its transfer to the 2-complex of a record is a lemma of the paper's own (survey Part E, entry on Oeckl and Pfeiffer); write "on lattices, by a derivation local to links and plaquettes that carries over to records".
29. **"Closure faces raise the cost by the width of the interfaces they span"** (`045-versions.tex` 266). The cost is exponential in the scope; write "raise the exponent of the cost".
30. **"Relative value"** (Definition 11, line 195) and **"relative weight"** (lines 212, 244-249) name one quantity; use one term.
31. **"Gate"** names three different things: the nonterminal Gate (check, review, accept, commit), the primitive gate (draft, accept, commit) and, in Figure 8 and at `045-versions.tex` 80, the rule of review, acceptance and commit. Write "the end of a gate" or "a gate's review, acceptance and commit" in Section 5.2.
32. **Table 8, "permutations of lanes"** (line 324). The prototype permutes the agents' lanes only (`p5_geometric.py` 221-223), as the text says; say so in the table.
33. **"The admissible labellings were the products of each application's"** (`06-prototypes.tex` 373). The code compares their numbers; equality of the sets follows from the counts and the inclusion that the block structure gives. "Their numbers were the products" states what was checked.
34. **Uncertain: the dotted chart's relative ratio attributed to Song and van der Aalst (2007)** (`045-versions.tex` 56-57). The survey (Part E, Section 7) took the time options from the ProM plug-in's documentation (2009), the workshop paper having no DOI and its details coming from another paper's reference list. If the 2007 paper does not describe the option, cite the documentation beside it. Not confirmed either way.

## E. Style

No em dashes, no question marks in prose, and no question forms in titles, headings, captions or table headers were found. Constructions of the forms "no ...", "never" and "not" in the author's prose, each with an affirmative form at hand:

35. `045-versions.tex` 58: "take no part in the execution semantics" -> "lie outside the execution semantics".
36. `045-versions.tex` 85: "let no two events of one kind in a pattern share an instant" -> "let the events of each kind in a pattern fall at distinct instants".
37. `045-versions.tex` 106: "its group never mixes time with lanes" -> "its group acts on time and on lanes separately".
38. `045-versions.tex` 201 and 209: "has no cells of dimension three" -> "has cells of dimension at most two".
39. `045-versions.tex` 257: "that no face assigned above it uses" -> "that only faces assigned within its subtree use".
40. `045-versions.tex` 340 (Figure 9 caption): "bounds no face" -> "lies outside every face".
41. `06-prototypes.tex` 341: "split none" -> "kept every group whole".
42. `05-generativity.tex` 142: "the materials no other dominates" -> "the undominated materials".
43. `08-appendices.tex` 7 ("no face, coupling or nonterminal cell ... loses a cell"), 40 ("never share an instant"), 65 ("with no cells of dimension three"), 79 ("a coupling that bounds no face"), 133 ("into no production other than such copies"), 226 ("had not set it out formally" -> "if the author's earlier work left it to be set out formally").

# Part II. Suggestions

These correct nothing false; they would strengthen the paper or its prototypes.

44. Report, in Table 8, the total size of each grammar (rules, top-level symbols and placements) and the run with the slow review switched off, so that the effect of rhythm is separated from that of noise.
45. Give P5 a way to form rules that carry a review's duration against another interval: raise `KMAX` to the longest cycle (8), or choose among keys by gain per distinct key so that (C, T) does not absorb the acceptance before (R, C, T) forms; then test whether the induced rules, and not only whole-cycle keys, tell rhythm from tempo.
46. Remove the dead lines 114-116 of `p5_geometric.py` and the unused unpacking at 138.
47. The survey (Part E, Section 9.3) advises saying, when the melonic analogy is borrowed, that melonic graphs are branched polymers, so that a grammar modelled on them generates tree-like complexes by construction (`045-versions.tex` 270-273, `07-discussion.tex` 86-88).
48. Appendix C (243-246) says the examinations' findings "were corrected in this version"; once the findings above are dealt with, the sentence should say which remain.
49. `numbers.py` comments name Figures 10 and 11 for what are now Figures 11 and 12 (lines 125, 177); harmless for the build.

# Part III. What Was Checked and Found Sound

- **Closed forms of Section 7.6**: tanh 0.8 = 0.664037, tanh^4 = 0.194432, Z-hat(p7) = 1 + tanh^4 = 1.194432; w''(p6) = 0.7 / 1.058330 = 0.661420, w''(p7) = 0.338580; Z'(Project) = 0.4 x 1.058330 / (1 - 0.6 x 1.058330) = 1.159806; w''(p1) = 0.365002, w''(p2) = 0.634998 (expected cycles 2.74 against 2.5, so "projects grow longer" holds); Z-bar(p6) = cosh 0.8 = 1.337435, Z-bar(p7) = cosh^5 + sinh^4 cosh = 5.111224, recursion factor 0.6 x 1 x (0.7 x 1.337435 + 0.3 x 5.111224) = 1.481743; prism cosh^5 = 4.279207, cosh^5 + sinh^5 = 4.831697, ratio 1.129110 = 1 + tanh^5 0.8. Over Z3 the prism has 3 admissible labellings, as `p6.json` reports.
- **Proofs**: Proposition 6 (the expansion, the Gauss law as the boundary map, H_2 = Z_2 with no 3-cells, positivity giving Z-hat >= 1, the Bessel coefficients, cosh and sinh for N = 2); Proposition 7 (block-diagonal boundary map, independence of disjoint variables); Corollary 1 (the cancellation of inside values, given item 22(i)); Proposition 8's elimination (scopes, running intersection, the cost), given the setting of item 21; Proposition 5(a) and the bound |q - q'| <= sigma of (b); (c)'s bound a sigma / 2 per event, given items 17 to 19.
- **P5 against the code and `p5.json`**: every value of Table 8 and of the text; the bound 0.72 is that of the widest application of any depth (span 28.80, nesting depth 3); a genuine replay keeps every event within 0.33 of its own bound; tempi and rhythms are the same in the run without jitter, since `uniform(-0, 0)` consumes one draw.
- **P6 against the code and `p6.json`**: every value of Table 9 and of the text, apart from item 2; the closure error 1.3 x 10^-13 is the Z3 prism's 1.27 x 10^-13; the 340 and 252 trees (sum over 1 to 4 cycles of 4^n; trees with at most 14 faces).
- **Figure 8**: 2/2.5 = 0.80; 6/6.5 = 0.923, rounded to 0.90; the replayed acceptance 15.5 + 6.5 x 0.9 = 21.35 lies within 6.5 x 0.025 = 0.1625 of 21.5; the durations match the prototype's base durations. **Figure 9**: over Z2 the admissible labellings of p7 are (0,0,0,0,0) and (1,1,1,1,0), the gate's face 0, as drawn.
- **Cited works against survey Part E**: Drouffe and Zuber's expansion on an abstract oriented cell complex (their eqs. 2.21-2.23); Bonzom et al.'s G = 1 + lambda lambda-bar G^(D+1) and (D+1)-ary trees (eq. 4.25); Courcelle and Engelfriet on bounded tree-width; Smith and Johnson's positive weights and finite partition function; Dechter; Aji and McEliece; BPMN's lanes left to the modeller and absent from the execution semantics; Fiser et al.'s similarity, relaxed embedding, polar grid and quantisation error.
- **The working papers**: `huang2026evaluative` (`07-discussion.tex` 45-48), `huang2026archival` (72-75), `huang2026jurisprudential` (`04-grammars.tex` 397-400; `05-generativity.tex` 169) and `huang2026cw` (`04-grammars.tex` 3-6; `01-introduction.tex` 33-35) are each credited with what their abstracts state. `huang2026outside` exists in draft (`docs/reports/2026-11-23-generativity-outside-the-individual/`), and its abstract supports "a relation among populations that adapts".
- **Counts**: twelve propositions and two corollaries, as the abstract, the introduction and the conclusion say; every cross-reference of Section 5 resolves to the intended object.

# Part IV. Corrections Made

Made on 2026-11-23 after this examination; the paper was rebuilt (60 pages) with every assertion of `numbers.py` holding.

- 1: `p5_geometric.py` now runs variants of the same drawing (without jitter, without the slow review, without both) and records total sizes; without both, the geometric version learns 15 rules like the topological one, and with either source of timing variation alone it learns 20. It measures whether the induced rules tell rhythm (the smallest application joining each review to its acceptance): with windows from two positions, all 26 slow cycles share that rule with normal cycles, at windows of up to 6 and of up to 8; with windows of at least three, the rules differ under jitter and 7 of 19 slow cycles share a rule without jitter, the slow review moving the acceptance from 0.938 to 0.958 of the window, both in cell 19. Section 7.5 and Table 8 report this; Section 5.2 now says that whole-cycle keys tell rhythm from tempo and that induced rules do so only from patterns of three positions and at a resolution finer than the tolerance; Proposition 5(b) gains the statement that a pair is shapeless.
- 2: `p6_spin_foams.py` compares all 40 records, 39 by the spin-foam sum (with the numbers of admissible labellings) and the largest by elimination; Table 9 says so.
- 3: Table 4 now assigns the set of kinds of a commit to P3, sequences of kinds to P4 and P5, the typed complex to P6; Section 5.1 follows.
- 4: "intransitivity" replaced: rounding to a grid keeps matching transitive at the price of splitting patterns near the edges of its cells.
- 5: Section 2 says six bodies of work in five parts and gains a subsection on state sums, spin foams and drawings of records; the front note names the fields.
- 6: the triangulated grammar is credited to the infrastructure's grammars of 2-simplices; the history complex is described as cell complexes whose edges are worldlines and whose two-cells are ties.
- 7: the abstract says the prototypes check seven propositions and a corollary; the introduction and Section 7.7 follow.
- 8: the replay rebuilds kinds from the rules and lanes from the placements' maps; invariance compares the rule keys in order and their uses; the refinement on whole cycles is described as holding by construction.
- 9: Table 8 reports total sizes (141 against 145); the text says the geometric grammar is the smaller in total.
- 10 to 16: corrected as proposed (signed incidences; c-hat(0) exceeding one for the example; "weighs its closed shells"; the prism's comparison in relative weights with closure faces at their trivial factor; selection ranking only warranted dominances; the restricted operators exclude norm edits, left to the arrangement of Section 8.4; "tends to have").
- 17 to 22: Definition 10 places internal events only, keys nonterminal cells by their first event, carries couplings, faces and boundary in the right-hand side and faces in the key, requires 1/sigma integral, and makes the lane map an injection with a > 0; Proposition 5 states its hypotheses (distinct lanes for distinct actors, strictly increasing times, exact arithmetic) and holds for every pattern; Proposition 8 states its setting (added couplings assigned to nodes) and the elimination's rule; Corollary 1 requires every label to derive a record.
- 23 to 34: Figure 8 draws X' at 0.90; Section 5.3 has a label and is cited; the tilt row names the production factors; the labelling of the tetrahedron is stated for coherent orientations; decomposed Newton; Oeckl and Pfeiffer on lattices; the exponent of the cost; "relative weight" throughout; "the end of a gate"; the agents' lanes; numbers of labellings; the dotted chart's affine view stated without attribution to Song and van der Aalst.
- 35 to 43: each construction rephrased affirmatively.
- Suggestions 44 to 47 and 49 adopted; 48 by this record and Appendix C.
