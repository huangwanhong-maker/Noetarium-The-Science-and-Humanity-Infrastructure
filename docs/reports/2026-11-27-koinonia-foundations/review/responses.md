# Responses To The Reading For Error

- **Revision of:** 2026-11-27, by Claude Code, at the author's request, in the revision that expanded the paper into a full foundation paper.
- **Answering:** `reading-for-error.md` in this folder (52 findings: 17 errors, 26 risks, 9 style).
- **How the answers are held:** the propositions on the league's books are checked against Koinonia's own `circulation.py` by `checks.py`; every reading of the cases is a `\val` from `values.py`, which asserts in code what the text says in words; `check.py` holds the style. Section numbers below are those of the revised paper.

## Mathematics And The Propositions

1. **Accepted; restated.** Proposition "Transience Of Debt On A Closed Path" (Section 9.1) now assumes (H1) no debt with a community of the path as a party at the start, (H2) exactly *u* offers on each link a round and no other service touching the path's communities, (H3) *u < L*, and books kept by rounds as Koinonia keeps them (new Definition "Books Kept By Rounds", Section 8.3: the gate reads the debts at the round's start; the books read only debts active before the round's entries). Conclusion: no offer on the path is withheld; between rounds the path holds exactly *u* units on each pair, each entered at the previous books and cleared at the next; every net position on the path is zero. The comparison with provision is moved to Corollary "Cleared Credit And Provision On A Closed Path", which adds the hypotheses of fixed work and agents serving only along the path. A remark states the lag of one round, and a remark shows each hypothesis needed, with instances from `checks.py`: a debt against the path's direction leaves positions 1, 2, 2 that clearing never removes and with *L* = 2 refuses offers; an outsider's cycle takes a unit of the path in many constructed instances; *u = L* withholds the second round.
2. **Accepted; restated.** Proposition "Accumulation Of Debt On An Open Chain" (Section 9.1) now has the hypotheses (H1'), (H2'). Part (a), credit and cleared credit: no debt repaid, set off or cleared; position *u*·min(r−1, s) with s = ⌈L/u⌉; growth of (k−1)u a round for s rounds, then capped at (k−1)us. Part (b), transferable credit: net positions as the services give them; every debt runs upstream; each assignment pays one debt and moves one claim, so the gross debt falls by one; a debt across two links or more is read by no gate. Part (c), proved for three communities with *u* = 1 and *L* ≥ 2: both links run every round and the sink's debt to the source is max(0, r − L), growing without a bound any gate reads. A remark reports that on longer chains links can stop (one of 15 constructed chains of four to six communities ran every round), so (c) is not claimed beyond three.
3. **Accepted.** Proposition "The Stall Of Bilateral Credit" now bounds the services on a pair by *L* − 1 + *m*, *m* the most given on the pair in one round, with the remark on offers in flight restored; Section 10.1 states *L* = 3 and that each pair carried 4 services before stalling.
4. **Accepted.** Proposition "Exposure After A Revocation" restores the hypothesis that a revocation is known at the place of keeping when entered, and adds the clause for a delay of *d* windows, min(B, (d+1)σ); `checks.py` holds both on 400 instances.
5. **Accepted.** "With each ceiling checked against its own link alone, the bound fails", with Figure 1 drawing both cases.
6. **Accepted.** Proposition "Assignment, Net Positions And Leverage" now states that b(c,x) and b(y,c) fall by one, b(y,x) rises by one, and *D* holds one unit fewer; checked on 300 instances.
7. **Accepted.** "β rises with the reach of the record and falls with the price of verification."
8. **Accepted.** Definition "Gate" adds a gate of conduct of window *W* (reads attested conduct within a declared window, spends nothing, lapses). Test 1 and a new Definition "Dissolution In The Strict And The Weak Sense" distinguish the design record's exemption (window one) from a declared finite window; Section 8.6 says that provision with duty as implemented (W = 4, δ = 2) dissolves an instrument in the weak sense at most, and leaves whether the weak sense counts to the author. Step 3 of the strategy says so.
9. **Accepted.** Positions use multiplicities m_D; Proposition "Set-Off And Novation" defines N_i and restores "on that residual", with the self-debt instance on a two-cycle stated and checked.
10. **Accepted.** I_v is required non-empty, taken as a product of reading sets; a pivot is defined, and a new Proposition "Arguable Statements Have Pivots" is proved.
11. **Accepted.** Remark "What Clearing Changes" states that net positions return under every arrangement on a balanced closed path and that clearing changes the bilateral positions and so the gates; the equality of services is the corollary under its added hypotheses; the conclusion is rephrased accordingly.
12. **Accepted.** "The conditions are proposed as necessary"; C1 and C4 belong to the definition of the strategy, C2 and C3 are hypotheses about acceptance, which the cases did not test as defined.
13. **Accepted.** "Fairness under readings is a fact about each community's construal ...; felt fairness, an attitude of persons, is evidence for which readings a community admits" (Remark "The Place Of Interpretation" and Section 13.4).

## The First Case

14. **Accepted.** Section 10.2 now says cleared credit and provision finished the same work in the same rounds, the work being fixed; that the circle shows clearing at work and not the steady state, its hypotheses failing (pairs carried 5, 5 and 6, one service ran back); that before the first clearing in round 14 debts reached 9, the limit on all three pairs, by round 13, offers being withheld 12 times on each of two pairs; and that 3 debts were outstanding at the end. Each number is a `\val` with an assertion.
15. **Accepted.** "Under credit and cleared credit it was compelled and the polity was capped ...; transferable credit let the free rider that reacts escape ..., and the polity received nothing beside either free rider."
16. **Accepted.** "Checked 48 entries in 45 rounds and settled 47, 37 by two agreeing checks and 10 by the guild, with 1 dispute still open."
17. **Accepted.** In every run of the fourth case the council admitted the polity unanimously, each envoy giving among its reasons that the polity would add checking capacity, which was false; the executive summary, Section 10.5, Section 13.5 and the conclusion say so, and no sentence attributes a false reason to a change of arrangement.
18. **Accepted.** The debts left from credit are said to be released by the arrangement (5, 7 and 7 in the circle, 3 and 1 in the fourth case). Section 9.2 discusses test 3: the release holds in form (made by the holder's side) and in substance only with the creditor's consent; `values.py` asserts that in every such run the envoy of every community holding a released claim voted for the change, and the paper proposes a rule requiring that consent.
19. **Accepted.** "Beside a free rider that reads its standing" is added wherever provision with duty is said to carry the polity, the reacting free rider's 2 of 12 against credit's 3 is stated, and Section 10.4 says the envoy runs of the fourth case had the free rider that reads its standing (asserted from the agents' declared rule in the record).
20. **Accepted.** "The polity is a sink beside a circle ... as the end of an open chain does in the picture of the proposition, though ... the proposition's hypotheses do not hold."
21. **Accepted.** Section 10.5 says C1 depended on the period: when the envoys first proposed a change (round 10 of each run from credit) they read the debts as a chain, quoted, and none proposed cleared credit; over the whole run the service graph is a cycle. Section 9.1 adds that the strategy names its period whenever it names a path.
22. **Accepted, and corrected further.** The record shows the false reason ("cuts my net debt") in one run only; in the other two the cooperative's envoy said the assignment would cut its debt towards the limit, which is true of the bilateral position. Section 10.5 says both, and that in one run transferable credit was enacted, on the guild's proposal with the cooperative voting for it, before provision with duty was proposed.
23. **Accepted.** The free riders are treated under the reach of the duty (Remark "The Place Of Belief": a duty binds a party that reads its standing), kept apart from C3; one wording ("in bursts") is used.

## The Second Case

24. **Accepted.** "Within a budget the user set at 80 dollars and raised to 100 in round 82."
25. **Accepted.** "The 102 sections not yet drafted in round 107 were left unwritten at the user's decision, taken that round, to finish what was in hand within the budget of 100 dollars, 120 rounds before the run ended; the 5 sections of the chapter of proposals were drafted by the envoys and never voted on."
26. **Accepted.** Section 11 names three parties outside the society (the user; the case's maker, Claude Code; the provider), states that the rule by which faults became recommendations came from the maker in round 68 and the rule of re-review with its definition of a major fault in round 86, names the user's decisions of rounds 93 and 107, and reads both as exercises of interpretive and editorial power from outside the society under C2 and C4. "Left the communities' constitutional rules as they had chosen them, while two of them ... set the rule by which faults became recommendations."
27. **Accepted.** "The audit bore out the numbers it checked; the interpretations, which models alone checked, drew most of the major faults, and 27 sections failed after five versions."

## Front Matter And Executive Summary Of The Paper

28. **Accepted.** The Notice says the case records and the book were produced by the communities, that the first case's comparisons use declared rules in place of models, and that the case reports in the paper were drafted from the records by Claude Code.
29. **Accepted.** "Are the author's, first set out in this paper from the hypothesis of the design record of 25 November 2026 and the author's earlier papers on monetary dissolution." The book's front matter is outside this folder (see 35 to 42).
30. **Accepted.** "The agents that asked a model asked Claude models; the others acted by declared rules"; Section 11.1 gives 90 and 11 for the book.
31. **Accepted.** "Kocherlakota showed, in a class of environments with limited commitment, that what money implements, memory implements"; the shift of power is attributed to the design record's inference.
32. **Accepted.** "In the one experiment the design record's search found to compare them, ... which its authors read as tokens removing the incentive to free ride."
33. **Accepted.** "The forum, a polity, convened a conference of four communities."
34. **Accepted.** Condition (6) reads "the custody of means declared (the keys, credentials and hosting of each power), and every executable power recognised by a rule or held as a declared reserve with its scope and term".

## The Book's Front Matter And Annex

35. to 39., 42. **Not changed here; outside this paper's folder.** They concern the book's front matter and annex, generated by `applications/koinonia/koinonia/typeset.py`, which this revision was told not to touch. Each finding stands and is left for the book's maintainer: 35 (101 agents, 90 on Claude models, auditing by agents by rule), 36 (pluralisation of "envoy"), 37 (the case's maker is Claude Code, distinct from the user; ten changes are seven by the maker, two by the user and one the provider's refusal; the annex's title), 38 (102 unwritten at the user's decision in round 107), 39 ("cites a result of the infrastructure's tools"), 42 (the repeated "rotating chair"). This paper states each of these facts correctly for itself.
40. **Not changed here; noted.** The record's key "words adopted" adds the proposals; the paper no longer cites a count of words.
41. **Already settled in the record.** The record's README now says the panel voted against the overview's fifth version in round 206 and the withdrawal was attested in round 207.

## Citations

43. **Accepted.** Polycentricity is attributed to Vincent Ostrom, Tiebout and Warren (1961) and Elinor Ostrom (2010), and nesting to the eighth design principle (1990); both new entries verified against Crossref.
44. **Accepted.** The book's title is braced in `references.bib`.
45. **Accepted.** The technical report is cited (`huang2026technical`).

## Style

46. **Kept as the house format has it.** The author's rule for this series keeps the run-in labels of the front note in sentence case ("Research use.", "Rights.", and the Notice's items); every title elsewhere is in Title Case, which `check.py` enforces.
47. **Accepted.** Table headers: "A Free Rider Reading Its Standing", "A Reacting Free Rider", "Batches Left", "Debts Entered", "Polity's Batches Settled"; `check.py` now checks the header rows of every table.
48. **Accepted.** The figure was redrawn with noun labels ("closed path", "open chain", "books by round").
49. **Kept.** The author fixed the title, subtitle included, for this revision.
50. **Accepted.** "Built from the first league's preset, the partnership's with the rules of the charter its members ratified."
51. **Accepted.** "Such a chain is carried by a gift at its source, as an altruistic donor starts a chain of kidney exchanges."
52. **Accepted.** This paper's `values.py` formats `catalogue-entries` with a thousands separator (1,536).

## Changes Beyond The Findings

- The paper gained sections on motivations and contributions, related literature, community holdings and norms of access (from thesmos's decision 0006 and theory note), context, offices and the root of authority, communities that agents find, join and leave (from the design record of 27 November 2026, with the government of the platform by a league of its users), and the completion of the book after the run; the open questions gained the outside economy of computation and communities facing outward.
- `checks.py`, `check.py` and a renamed copy of plainnat (`noetarium-plainnat.bst`, whose extra labels continue past "z" as "aa", "ab", since the paper cites more than 26 works by the author from 2026) were added.
