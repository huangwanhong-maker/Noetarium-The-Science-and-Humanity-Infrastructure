# Examination 1 of "Evolution as the Prolongation of Generativity"

Status: `draft`. An independent examination for error, 2026-11-23, of the paper in
`docs/reports/2026-11-23-generativity-outside-the-individual/` and of the prototypes and survey in this folder. No file
of the paper or the prototypes was changed; this report is the only file written.

## 1. What Was Examined and How

- **Sources.** The current `paper.tex` and `sections/*.tex` as rebuilt at 04:54 (front note, introduction, model,
  prototypes, discussion and appendices revised at about 04:49–04:53, after the examination began). The findings
  below cite the current lines. Since the examination began, three earlier findings have been resolved: Proposition 5
  now reads "for as long as $E_j > 1 - m/N$" (it read "within $1 - m/N$ of $e_j$", which was false), Proposition 3 no
  longer says that a need "gains nothing", and the front note was shortened.
- **Prototypes.** `pb_ecosystem.py`, whose docstring was edited at 04:46 during the examination. A comparison of its
  compiled code objects with the bytecode cached at 03:36 (source of 03:33:34, 33,919 bytes, before the results of
  03:34:32 were written) shows that only the module docstring changed. The stored results therefore come from the code
  as it stands. `pb_checks.py` and both results files are unchanged.
- **Method.** Proposition 1 was solved exactly in rational arithmetic as the stated three-state chain, on a grid of
  $10 \times 10 \times 11$ settings. Propositions 2–5 and the Corollary were rederived by hand. Proposition 4 was
  checked on the prototype's own recognition matrix at every vertex. Every rule of Definitions 2–5 was compared with
  `pb_ecosystem.py` line by line. The whole simulation was re-run five times in a scratch folder: once with random hash
  seeds, as the original was run, and three times with `PYTHONHASHSEED` fixed at 0, 1 and 2. Variant arms were run
  from a scratch copy with one line changed. Every statement in the prototype section was compared with
  `results/pb_ecosystem.json` and `results/pb_checks.json`. Every one of the 130 citation keys was compared with its
  survey entry. The five bibliography entries written by hand were checked against Crossref. Pages 2, 10–23 and 26 of
  the PDF were rendered at 100 and 220 dpi.
- **Severity.** *Error*: a statement that is false, or a result that cannot be reproduced. *Overstatement*: a claim
  stronger than its support. *Gap*: a missing hypothesis, definition or report. *Style*: the author's rules of
  writing.

## 2. The Most Serious Findings

1. The simulation is not reproducible from its stated seeds: outcomes depend on Python's per-process hash
   randomisation (finding 1).
2. Four statements in words, and the partial order of Figure 8, change when only the hash seed changes (findings 2–5).
3. Under "power over admission", the fall in recall through the change comes from access, which also follows
   recognition in that arm. The paper attributes it to the commons narrowing to the evaluator's practice
   (Proposition 3). With access held at 1, recall through the change is 0.94 against 0.64, while power still
   concentrates on population 3 in every run (finding 6).
4. The commentary on Proposition 1 misstates its bound (finding 13). The commentary on Proposition 4 says that every
   concentration is a trap, yet the vertex of population 5 in the prototype's own matrix is not one (finding 14).
5. jain1999 is cited for the reverse of what its survey entry reports (finding 35).

## 3. Findings: Errors, Overstatements and Gaps

### 3.1 Reproducibility and Robustness of the Prototype Results

**1. The results depend on Python's hash randomisation (error).** `06-prototypes.tex:4–7` says that every draw comes
from a stated seed, and `08-appendices.tex:101–103` says that the initial materials come "from its number alone, so
that every arm starts alike". In fact the runs also depend on the order in which Python iterates sets and frozensets
of string tuples, which changes with the per-process hash secret:
- `pb_ecosystem.py:359` assigns the initial jitter `init.uniform(0, 0.5)` to transitions in the iteration order of the
  frozenset `PRAC[(1, k)]`;
- lines 413, 423, 443, 480 and 495 insert new keys into a lineage's material in the iteration order of `set(shown)`,
  `vbig` and `set(path_bigrams(rec))`;
- `adjacency` (252–256) keeps that insertion order, and `walk` (267–268) maps one random number to a successor by
  cumulative weights in that order.

Evidence:
- For run seed 0, population 1, lineage 1 starts with $w(A, D) = 2.414$ under hash seed 0 and 2.045 under hash seed 1.
- The single run "none", seed 0, gives recall through the change 0.358, 0.410 and 0.484 under hash seeds 0, 1 and
  12345.
- A full re-run as the original was run (a pool whose workers draw their own hash secrets) changes every arm's
  medians. Examples, stored against re-run: "none" epoch 3 recall 0.279/0.230; "records" epoch 2 recall 0.461/0.503;
  "generators" epoch 2 recall 0.291/0.348; "experience" epoch 2 precision 0.640/0.580; persistence $a = 0.9$, epoch 2
  precision 0.713/0.639.
- Arms with the same run seed, run in different workers, do not start alike.
- The build's assertions in `numbers.py` would stop a rebuild from a re-run (lines 124, 125, 143, 144 and 207 fail in
  most replications), although no code has changed.

*Correction.* Iterate in sorted order (`sorted(PRAC[(1, k)])`, `sorted(set(shown))`, `sorted(vbig)`,
`sorted(set(path_bigrams(rec)))`), or fix `PYTHONHASHSEED` for the parent and the pool workers. Then re-run, and
report the spread across seeds and replications. Delete the claim that every arm starts alike, or make it true.

**2. "Precision through the change falls from 0.71 to 0.65" (overstatement amounting to an error).**
`06-prototypes.tex:187–189`, and the premise of the programme item at `07-discussion.tex:62–63`. Epoch-2 precision at
$a = 0.9, 0.95, 0.98, 0.99, 0.995, 0.999$:

| Run | Precision, epoch 2 |
|---|---|
| Stored | 0.713, 0.679, 0.674, 0.675, 0.670, 0.648 |
| Random hashes | 0.639, 0.703, 0.660, 0.664, 0.688, 0.637 |
| Hash seed 0 | 0.658, 0.687, 0.648, 0.624, 0.645, 0.643 |
| Hash seed 1 | 0.704, 0.679, 0.586, 0.656, 0.663, 0.643 |
| Hash seed 2 | 0.664, 0.669, 0.672, 0.654, 0.661, 0.639 |

The assertion `p_p2[0] == max(p_p2)` (`numbers.py:143`) fails in all four replications. Across seeds within one
replication, $a = 0.9$ against $a = 0.999$ gives a rank-sum $z = 0.46$, $p = 0.65$. The causal gloss "as stale records
are read again and refused" therefore rests on noise. The same holds for "recall through the change stays between
0.46 and 0.50": the range is 0.074 in the random-hash replication (assertion at line 144). Recall at the return rising
with persistence is robust (monotone in all five runs).

*Correction.* Delete the claimed cost in precision, or establish it with more seeds and a paired design. Recast the
last sentence of the paragraph and programme item 2 accordingly.

**3. The partial order of Figure 8 is decided by differences far below the noise (overstatement).**
`06-prototypes.tex:362–370`, Figure 8 (lines 372–406).
- Number of ordered pairs: 31 stored; 30, 29, 28 and 28 in the replications.
- The Hasse diagram differs from the drawn one in all four replications; the assertion at `numbers.py:207` fails.
- "Fixed relations, undominated, lie above all the others" fails under hash seeds 1 and 2: "trust adapting" is then
  undominated too.
  - Under hash seed 1, both epoch-3 medians are mathematically 0.968125 and differ only in the last binary digit
    (0.9681249999999999 against 0.968125). The exact comparison of floating-point medians in `numbers.py:199–200`
    therefore decides the order by rounding error.
  - Under hash seed 2, trust exceeds fixed relations by 0.0002 (0.96896 against 0.96875).
- The arrow "dependence, with closure" → "power over admission and budget" rests on epoch-2 recall 0.1992 against
  0.1958 and equality 0.2019 against 0.2000. Within one replication these differ at $p = 0.77$, and the arrow reverses
  in other replications.
- With cost as a fifth measure, the stored 4 pairs are (accountable, recognition), (dependence-closure, adaptive),
  (dependence-fixed, accountable) and (dependence-fixed, recognition). Two of these rest on 192.6 against 192.7
  thousand events. The count falls to 1 or 2 in the replications.

*Correction.* Order regimes only where the difference exceeds a stated tolerance, or a paired test across seeds
rejects equality. Report the order with that rule, or with intervals. The heading "Ordered by Evidence" then becomes
accurate.

**4. The paper calls large effects small (overstatement).**
- "[Static records] help little through the change, 0.46, since what they hold is the old practice"
  (`06-prototypes.tex:117–119`). Records give 0.46–0.50 against 0.30–0.34 without carriers in all five runs; the
  rank-sum test gives $z = 4.42$, $p < 0.001$. The reason given is also incomplete: the journal takes in each
  generation's records that held (`pb_ecosystem.py:446–449`), including those of the new practice.
- Shared experience "does little for a practice that returns, 0.30 against 0.28" (lines 121–122). In the replications
  it gives 0.30–0.33 against 0.22–0.23 ($z = 4.14$, $p < 0.001$). The stored 0.279 for "none" lies above the four
  replications' 0.219–0.230. The assertion `abs(r("experience", 3) - r("none", 3)) < 0.05` (`numbers.py:124`) fails in
  all four.

*Correction.* Report the effect sizes from replications, and drop "little" and the causal "since" clause, or test the
clause with a journal that stops taking deposits at the change.

**5. Counts presented as exact are seed-dependent (overstatement).**
- "Population 3 takes all power in every run" (`06-prototypes.tex:219`): 18 of 20 under hash seed 0.
- "in 19 of 20 runs" (line 215): 19–20 across runs.
- "in 17 of 20 runs" (line 316): 15–19.
- "The service is lacking in 28% of epoch 1" (line 317): 27–34%.
- The commons' epoch-3 recall "0.91" (line 123): 0.89 in three replications (assertion at `numbers.py:125`).

*Correction.* Report ranges over replications, or fix the hash seed and state it.

### 3.2 Causal Claims about the Relations

**6. The fall under "power over admission" comes from access, which the text omits (error).**
`06-prototypes.tex:214–218` says: "When power over admission follows recognition and budgets stay equal ... the
commons then admits only what population 3's practice allows, and recall through the change falls to 0.63 ... This is
Proposition 3 at work". In the code, access follows recognition whenever power does: `A = [qs[k] / top ...]` sits
inside `if cfg["power"]` (`pb_ecosystem.py:554`), and the arm is `dict(ALL, trust=True, power=True)` (line 149). The
arm's description, Table 7 and Figure 5 never say that access follows recognition there.

A scratch copy with access held at 1 was run (one line changed, 20 seeds, hash seed 0):

| Arm | Epoch-2 recall | Worst-off, epoch 2 | Commons reads | Runs won by population 3 |
|---|---|---|---|---|
| As coded | 0.640 | 0.208 | 2,284 | 20 |
| Access held at 1 | 0.944 | 0.874 | 7,200 | 20 |
| Fixed relations | 0.952 | 0.891 | 7,200 | none (equal power) |

So the fall comes from populations 1, 2 and 4 losing access when evaluator 3 refuses them. The commons still carries
the variety, because records admitted before the concentration survive ($a_Q = 0.98$). The gap of 0.30 is about ten
times the spread between replications. The same misattribution recurs at `06-prototypes.tex:413–414` ("over
admission alone it removes the variety the commons carries"), `07-discussion.tex:19–20` and, as an example of a
mechanism, at `01-introduction.tex:73–74`.

*Correction.* State in Definition 4(b) and in Section 6.5 which arms make access follow recognition. Attribute the
fall to access. Either add an arm with power over admission alone, or restate Proposition 3's relevance with the
timing (finding 25).

**7. "Both together keep the whole ecosystem generative" has no arm behind it (overstatement).**
`paper.tex:109–110`. The arms are none, each carrier alone, and all four (`06-prototypes.tex:113`); no arm has
records and commons alone. A variant run (hash seed 0) gives records with commons 0.919 and 0.944, worst-off 0.791 and
0.822. All four give 0.952 and 0.968, worst-off 0.891 and 0.914. The claim is roughly true, but the paper's evidence
is the all-four arm.

*Correction.* Write "all four carriers together", or add the arm and report it.

**8. The explanation of the cost effect is false (error).** `06-prototypes.tex:368–370` says that "a regime in which
most populations have lost their budgets develops less; ... concentrated power is cheaper in the way a smaller
ecosystem is cheaper". The total budget is conserved and reallocated ($B = E$).
- "Power over admission and budget" develops 21,564 records (sum of the epoch medians) against 21,600 under fixed
  relations.
- It costs less because its records are shorter: 7.11 events per record against 8.16. Population 3's cycles have no
  review (ASKCT, ADCT).
- Under dependence, records cut off at the survey give 4.95 events per record.

*Correction.* State that the concentrated regimes develop as many records, each shorter, because the surviving
practice's cycles are short.

**9. "The prototypes show it in every run" (overstatement).** `07-discussion.tex:35–36`, about the loss falling on
the powerful at the return.
- Stored winners at the end of epoch 3 under "dependence, unaccountable power": population 3 in 15 runs, population 2
  in 1, population 4 in 2, and the partner, population 5, in 2. The partner keeps its own service.
- In the random-hash replication, the dominant population lost its capacity entirely in 12 runs and in part in 3
  (population 3 held about 0.91 of power and met 0.25–0.86 of its needs).
- In 5 runs another population dominated; in one of these, population 1, whose epoch-1 practice needs no survey, met
  all its needs.

*Correction.* Write "in every run in which the dominant population's returning practice needs the survey", with the
count.

**10. "What one population needs after the change, another already holds" (overstatement).**
`06-prototypes.tex:70–71`, and the explanation at line 123.
- Every work alternative of epoch 2 does belong to another population's epoch-1 practice.
- Six of the eighteen epoch-2 needs are held whole by no other population: population 2's APMCTN and APMRCTN, and
  population 5's ADCT, ADCTN, ADKCT and ADRCTN.
- For APMCTN, ADCT and ADCTN, the transitions $(M, C)$ and $(D, C)$ are held by no other population in epoch 1. They
  are held by the population's own epoch-1 practice, since population 2 keeps PM and population 5 keeps D.

*Correction.* Write "each work alternative taken up after the change already belongs to another population's
practice", and add that some needs are held by the population's own earlier practice.

**11. "Shared experience speeds adaptation to the change" (overstatement).** `06-prototypes.tex:120`. The median
recovery is censored at 60 both with and without shared experience (Table 6: 69% and 79% unrecovered). What rises is
the level of recall, 0.41 against 0.30.

*Correction.* Write "raises recall through the change".

**12. The check of Proposition 4(c) cannot fail and iterates no map (gap).** `06-prototypes.tex:21` ("with appeals
every concentration stayed stable") and Table 3, line 35. `pb_checks.py:227–238` draws off-diagonal recognitions in
$[0, 0.9]$ with diagonal 1. It evaluates the vertex multiplier formula, which is below 1 by construction whenever
$s_{lk} < 1$, and runs no dynamics.

*Correction.* Iterate the map with appeals from starts near each vertex, including matrices with $s_{lk}$ near 1, or
describe the check as an evaluation of the multipliers.

### 3.3 The Formal Model

**13. The commentary on Proposition 1 misstates the bound (error).** `04-model.tex:178–179` says that the generative
life "is bounded by the carrier's own expected life when uptake is certain". The bound, reached at $u = 1$, is
$V = 1/\ell + a/(1-a)$: the lineage's own expected holding plus the carrier's expected remaining life. It exceeds the
carrier's expected life $1/(1-a)$ whenever $\ell < 1$; for example $\ell = 0.3$, $a = 0.5$ gives $4.33 > 2$, and
$\ell = 0.1$, $a = 0.5$ gives $11 > 2$. The proposition itself, its closed form and its proof are correct: the closed
form agrees exactly with the chain solved in rational arithmetic on a grid of $10 \times 10 \times 11$ settings, and
the Karamata step is valid.

*Correction.* "... and is bounded by the lineage's own expected holding plus the carrier's expected remaining life,
$1/\ell + a/(1-a)$, a bound reached when uptake is certain."

**14. "Every concentration of power is a trap once reached" fails on the prototype's own matrix (error).**
`04-model.tex:230–231`. Table 5 gives $s_{35} = s_{55} = 1$, so population 5's practice admits population 3's cycles as
fully as its own. At the vertex $e_5$ the multiplier towards population 3 is exactly $(1 - \eta) + \eta \cdot 1 = 1$,
and to second order population 3 grows. With $\eta = 0.1$, the map started at $E = (0, 0, 0.001, 0, 0.999)$ goes to
$e_3$ (independent iteration). Proposition 4(a) needs strict self-recognition, which fails at vertex 5. This invasion
is why population 3 wins from equal power (Table 3, last row). A related overstatement: `06-prototypes.tex:413` says
"Power that follows recognition concentrates, as Proposition 4 states". Proposition 4 states local stability of
vertices under strict self-recognition, and global convergence only under exclusive recognition. The prototype's
matrix is neither; its concentration from equal power is a numerical result (check c3).

*Correction.* "A concentration on a population whose practice admits its own records strictly better than any other
population's is a trap once reached (Proposition 4(a)); in the prototypes, population 5's practice admits population
3's cycles as fully as its own, so a concentration on 5 is invaded by 3." Replace "as Proposition 4 states" by "as
the check of the prototype's matrix shows".

**15. "An evaluation can only remove, so it keeps precision" (overstatement).** `04-model.tex:200–202`. In the
prototypes, precision is the share of developed records that hold, a ratio under the development walk. Pruning across
frames can lower it. Counterexample: $\pi_k = \{(\vdash, A), (A, D), (D, \dashv)\}$, and $H$ holds $(\vdash, A)$,
$(A, D)$, $(A, P)$, $(D, \dashv)$ and $(P, \dashv)$ with equal weights, so precision is 1/2. Let population $l$ refuse
$(A, D) \notin \pi_l$. Pruning it leaves only $(A, P)$ after A, and precision becomes 0. Proposition 2(b) proves only
that each language is kept or shrinks.

*Correction.* "An evaluation can only remove, so it keeps or shrinks the invalid language, and may cost a valid record
(and with it precision) when the frames differ."

**16. The Remark on integrity overstates what altered records add (overstatement).** `04-model.tex:254–255`: "which
adds transitions outside every practice". Of the 1,881 single-symbol alterations of the needs' cycles, made as the
journal alters entries, 26 (1.4%) lie wholly inside the components' union and hold under some practice. Six of them
hold under the reader's own practice; for example ADKRCT becomes ASKRCT, which population 4's epoch-2 practice
allows. The claim also sits uneasily with the reading at `06-prototypes.tex:180` that altered records "act as
variation".

*Correction.* "... which usually adds a transition outside every practice and occasionally a combination another
practice allows."

**17. Definition 5 differs from what the tables report (gap).** `04-model.tex:152–158` defines the worst-off value as
$\min_k R_k(t)$ and the inequality as the Gini coefficient of $(R_k(t))$, per generation. The code takes the minimum
over populations of each population's epoch-mean recall, and the Gini coefficient of the epoch means
(`pb_ecosystem.py:612`). In the random-hash replication:
- fixed relations, epoch 2: worst-off 0.873 as coded against 0.842 as defined; Gini 0.022 against 0.038;
- static records, epoch 2: worst-off 0.296 against 0.148; Gini 0.199 against 0.350.

*Correction.* Define the reported quantities over the populations' epoch-mean recalls, in Definition 5 and in the
captions of Tables 6 and 7.

**18. Recognition when a population submits nothing is undefined (gap).** Definition 4 defines $q_k$ as a share of
submissions. The code sets $q_k = 0$ when nothing was submitted (`pb_ecosystem.py:543`). Under budget-following power, a
population whose budget has gone to zero submits nothing, so its recognition and power keep falling whatever its
practice. The same happens to a population whose records are all blocked at the survey. This convention is part of
the collapse mechanism.

*Correction.* State it in Definition 4, or keep $\tilde{q}_k$ unchanged in generations without submissions, and say
which.

**19. Proposition 4(d) needs $c \ge 1/K$ (gap).** `04-model.tex:226`. With $c < 1/K$, no shares summing to one can all
be at most $c$, so the projection is undefined.

*Correction.* Add the hypothesis.

**20. "V increases in $a$ and in $u$" holds strictly only for $u > 0$ and $a > 0$ (gap, minor).** `04-model.tex:171`.
$V$ is constant in $a$ when $u = 0$, and in $u$ when $a = 0$. The proof says so (`08-appendices.tex:20, 29`).

*Correction.* "... increases in $a$ when $u > 0$, and in $u$ when $a > 0$."

**21. The fading time is off by one (minor).** `04-model.tex:51`. The least $n$ with $w\delta^n < \theta$ is
$\lfloor \log(\theta/w)/\log\delta \rfloor + 1$. The stated $\lceil \cdot \rceil$ gives 0 at $w = \theta$, while the
transition is still held.

**22. The grammar of Definition 2 lacks its start (minor).** `04-model.tex:30–32`. "A nonterminal for each kind" omits
the start $\langle\vdash\rangle$, whose productions carry $w(\vdash, y)$. The productions are written
$x \to y\langle y\rangle$, mixing terminal and nonterminal notation; $\langle x\rangle \to y\langle y\rangle$ and
$\langle x\rangle \to \varepsilon$ would be consistent.

**23. "Unit" is undefined in Definition 1 (minor).** `04-model.tex:18–19`. Meeting a need is defined through "a unit of
a record", and the segmentation into units is given only for the prototypes (lines 23–24).

**24. The second sentence of the Corollary is imprecise (minor).** `04-model.tex:195–197`.
- A failing record is refused only at its first transition outside $\pi_l$, so $l$'s refusals prune the transitions at
  which its records were refused, a subset of those its lineages "try".
- The refusals also prune transitions outside $\pi_k$.

*Correction.* "the allowed transitions that the refusals of $l$ prune from $k$ are exactly those of
$\pi_k \setminus \pi_l$ that $k$ holds and at which records of $l$'s lineages were refused".

**25. Proposition 3 should index each practice by the time of admission (gap).** `04-model.tex:206–212`. With changing
practices, the commons carries transitions of the evaluators' practices at the times of admission, and admitted
records outlive concentrations and changes ($a_Q = 0.98$). This is exactly what keeps the commons varied in the
variant of finding 6.

*Correction.* Write $\pi_e^{(t)}$ for the practice at admission, and add that a commons whose entries persist carries
what was admitted before a concentration.

**26. The replicator background statement is imprecise and inapplicable (minor).** `02-background.tex:107–108`: "its
discrete form, whose mean payoff rises for symmetric games". The Baum–Eagon and Losert–Akin result needs a symmetric
payoff matrix with nonnegative entries (a doubly symmetric game), not a symmetric game in the usual sense. The
model's $S$ is asymmetric ($s_{35} = 1$, $s_{53} = 0.25$), so the result does not apply to the power map.

*Correction.* Write "for symmetric payoff matrices", and say that the model's matrix lies outside that case.

### 3.4 Model and Code: Smaller Mismatches

Each of the following was verified in `pb_ecosystem.py`.

**27.** The partner population needs no service for its own survey records (line 392: `k == P["PARTNER"]`).
Definition 4(d) is silent on this.

**28.** The trial records of a founder ignore the service (line 519: `walk(adj, rng, P["CAP"], True)`), so in the
dependence arms a banked material can be judged on survey records the population cannot develop.

**29.** Mutation comes before decay (lines 529–533), while Definition 2(iii) states decay first; the effect is the
same. A founder gets its mutation (line 526) and can receive a second one in the same generation (line 529), whereas
Definition 2(iv) says "with one mutation".

**30.** Trust rises once per record and source (lines 413–421), not once per transition taken up, as Definition 4(c)
reads.

**31.** A population develops $M \cdot \mathrm{round}(N B_k / M)$ records (line 391), not $N B_k$. Below
$B_k = 1/60$ it develops none.

**32.** Under responsible closure, a partner that withdraws never resumes (line 561), and the service is lacking during
the delay. Definition 4(f) says neither.

**33.** A reader of the commons chooses among sources whose entry lists are non-empty, expired entries included (line
488), so a read can be wasted. The effect is negligible.

**34.** The arms of Section 6.5 are cumulative: trust adapts in every arm with power (lines 148–155), and access follows
recognition with power. Section 6.5 presents them as varying one relation each.

### 3.5 Citations

All 130 cited keys have entries. The five entries written by hand (baum1967, losert1983, taylor1978, hofbauer1998,
rogers2011) resolve on Crossref with matching titles, authors, volumes and pages. Table 2 reproduces the survey's
twelve requirements (part H, Section 13). The following attributions go beyond their survey entries.

**35. jain1999 is cited for the reverse of its finding (error).** `04-model.tex:263–264`: "A generator handed over
needs only an interpreter shared by its maker and its reader (jain1999)". The survey entry gives the complexity
hypothesis: informational genes, members of large complex systems, are seldom transferred, and transfer succeeds for
self-contained genes. A shared code is therefore not sufficient, and "needs only" contradicts the source. The use at
`03-carriers.tex:24–25` ("it needs an interpreter shared by its maker and its reader") is supported by vetsigian2006;
jain1999's point there is different.

*Correction.* "needs an interpreter shared by its maker and its reader \citep{vetsigian2006}, and transfers best when
it is self-contained \citep{jain1999}".

**36. "Its theory assumes truthful and tireless teachers" (fogarty2011) (overstatement).**
`07-discussion.tex:49–51`. Fogarty et al. model costly teaching between relatives and its value at intermediate
difficulty. The truthful teacher who answers every query is the survey's remark on L* (angluin1987).

*Correction.* Cite angluin1987 for that clause, or remove it.

**37. kirby2008: "compact and compositional" (minor).** `02-background.tex:19–20`. In that study compositional
structure emerged only when strings naming several meanings were filtered out, which enforces expressivity; unfiltered
languages became underspecified. The next clause (kirby2015) partly repairs this.

*Correction.* "compact, and compositional when expressivity is maintained".

**38. griffiths2007: convergence on the prior (minor).** `02-background.tex:21`. The result holds for learners who
sample from the posterior; learners who choose the most probable language depend on both the prior and the data.

**39. cisne2005: "recopied across changes of medium" (minor).** `02-background.tex:27`. Cisne treats copies as a
population with births and losses; changes of medium are reynolds1991's point.

**40. lennon2011: "seeds ... wait in banks for decades" (minor).** `01-introduction.tex:15–16`. The review concerns
microbial seed banks; plant seeds are cohen1966 and evans2005, and the entry does not mention decades. In kerfoot1999
the eggs are revived experimentally, not when conditions return.

**41. mcfallngai2013: "symbionts are maintained across generations" (minor).** `01-introduction.tex:16–17`. The entry
notes that many of these partners are acquired anew in each generation; bennett2015 supports heritable maintenance.

**42. huang2026mechanism (overstatement; uncertain, judged from the abstract only).** `01-introduction.tex:6–8`:
"relations through which one participant's activity maintains, transforms, constrains or enables the activity of
others". The abstract supports relations that enable activity across participants.

**43. huang2026evaluative (overstatement; uncertain, judged from the abstract only).**
- `04-model.tex:144–146`: "the two forms the author's working paper distinguishes". The abstract names several sources
  through which power forms (retained capacities, inherited dependencies, commitments, anticipated developments,
  control over conditions), not a distinction of two forms.
- `04-model.tex:148–150` lists the model's own rules (a hearing, a cap, floors) as the bounded, answerable authority
  "that the same paper argues for". The abstract supports bounded, answerable authority with preservation, transfer,
  criticism and responsible closure.

*Correction.* "which the model operationalises as ...".

**44. huang2026partial (minor).** `02-background.tex:102–104`: "Comparisons ... warranted by evidence are partial".
The abstract is about preserving warranted partial comparisons. "Often partial", as at `01-introduction.tex:39`,
matches it.

**45. vallinder2024 (minor).** `07-discussion.tex:47`, for the shared-prior confound. The survey states that confound
under perez2024a; vallinder2024 shows the dependence on the base model.

*Correction.* Add perez2024a.

**46. huang2026norms (minor).** `07-discussion.tex:26`, cited for the case for bounded, answerable authority. Its
abstract concerns unequal powers, review and amendment of norms; it fits recourse better than bounds.

### 3.6 Internal Consistency

**47. Eight or nine regimes (error).** `01-introduction.tex:64` says "eight regimes of relations";
`06-prototypes.tex:363` and the caption of Figure 8 (line 401) say nine, and nine are drawn.

**48. Access follows power or recognition (inconsistency).** `paper.tex:102–103` (abstract): "the budget of
development and the access to the commons follow power". Definition 4(b) makes access follow recognition;
`01-introduction.tex:41–42` and the caption of Figure 1 say "power and recognition".

**49. Material or service (minor).** `paper.tex:114`, `03-carriers.tex:50` and `07-discussion.tex:38–39` say that the
partner hands on its "material". Definition 4(f) (`04-model.tex:95–96`) and the code hand on the service: dependents
become self-sufficient at a cost.

**50. "Floor" names two quantities (minor).** It names $m$ (Table 8, "floor $m$"; `06-prototypes.tex:316`, "falls below
its floor") and $\varphi, \varphi_A$ (`04-model.tex:93`; Table 8, "Floors"; `06-prototypes.tex:325`, "the floor keeps
the partner able").

*Correction.* Call $m$ the maintenance threshold.

**51. What the prototypes measure (overstatement).** `05-archive.tex:59–61` ("the prototypes measure each ... uptake by
what was read and later held"), `05-archive.tex:52–53`, and Table 2, row 12 ("the prototypes count it"). The
prototypes count reads, refusals and altered records taken up. "Read and later held" enters only the trust rule for
the commons and is never reported.

**52. Persistence in Section 3 and in the model (minor).** `03-carriers.tex:72–75`: the journal keeps records "for as
long as its keeper maintains it", and the commons keeps contributions "while they are used". In the model both decay
at constant rates ($a$, $a_Q$) whatever their use.

**53. Table 8 omits parameters (gap).** `08-appendices.tex:106–125` omits the initial weight 2.0 with jitter
$U(0, 0.5)$ and the mutated weight 1.0, and does not say that "smoothing 0.3" is the weight of the new value.

### 3.7 Figures and Tables

No label, legend, arrow or box overlaps another in Figures 1–8. The legends of Figure 5(a) and Figure 6(b) clear the
curves at 220 dpi; the front note fits on one page.

**54. Figure 1(b) draws one dependence (minor).** `04-model.tex:132`, caption lines 139–140. One "service" arrow runs
to population 4, while the caption says the others depend. In the prototype, populations 2, 3 and 4 (epoch 1) and 1,
2 and 4 (epoch 2) have survey work.

**55. Figure 8 explains one tint of three (minor).** The caption (`06-prototypes.tex:401–404`) explains rose; sage is
unexplained, and "power over admission" is untinted.

**56. Table 6 shows a censoring value as a time (minor, misleading).** In the recovery columns (lines 140–145), "60" is
the censoring value: `recovery_time` returns 60 when no window qualifies, and the last window starts at 57. It reads
as recovery at generation 60.

*Correction.* Mark it as censored. The text at line 124 also compares epoch-1 precision, which the table omits.

**57. Figure 4 draws one realisation (minor).** It shows a precision trend that the replications do not reproduce
(finding 2).

*Correction.* Draw quartiles across seeds, or ranges across replications.

### 3.8 Style

**58. One listed construction remains (style).** `02-background.tex:52`: "no class containing all finite languages
and one infinite language is identifiable in the limit" is a "no ..." construction in the author's prose.

*Correction.* "every class containing all finite languages and one infinite language is unidentifiable in the limit
from a text".

**59. Milder negations remain (style, optional).** They are outside the listed forms: "without" (`paper.tex:111`;
`04-model.tex:176`; `06-prototypes.tex:114, 318`; `07-discussion.tex:10, 35, 63`), "unless" (`paper.tex:114`;
`06-prototypes.tex:7, 417`), "is unrelated to" (`04-model.tex:233`) and "when they are absent"
(`07-discussion.tex:29`). There are no em dashes, and no questions in titles, headings, captions or table headers.

## 4. Suggestions

- Fix the hash dependence (finding 1). Use common random numbers across arms, so that arms are compared on paired
  seeds. Raise the number of seeds where differences are small, and report replication ranges beside medians.
- Add the arms the claims need: power over admission with access fixed; records with commons; and the accountable
  bundle taken apart (appeal, cap, budget floor, access floor). Given finding 6, the access floor may do much of the
  accountable arm's work for recall through the change.
- Recast `numbers.py`'s assertions as tolerances that hold across replications. Several now encode one realisation
  (lines 124, 125, 143, 144, 207).
- Record in the survey or the appendix that the five hand-written references were checked. They resolve correctly; the
  front note's claim at `00-front.tex:37–38` is true but undocumented for them.
- In Definition 4, say which switches each arm sets: trust, power, budget, access, accountability, dependence,
  closure.
- Write "the lowest level of the local branch of the subregular hierarchy" at `04-model.tex:22–23`: the hierarchy has a
  local and a piecewise branch.

## 5. Statements Confirmed

- Propositions 1, 2, 4(a)–(c) and 5 as now stated, and their proofs. The fading formula and Corollary 1 hold up to
  findings 21 and 24.
- Every number in the text, Tables 3–7 and the figures' data agrees with the stored results; `numbers.tex` matches
  `numbers.py` applied to them.
- The check results: largest $|z|$ 2.63 over 27 settings, within chance (about 0.21 probability of a larger maximum);
  every grid inequality kept; 134 and 353; 1,999 of 2,000, and the exception as described; 2,000 of 2,000; population 3
  wins on the prototype's matrix.
- In all five runs, these statements hold: the claims of the integrity paragraph (verification keeps precision at the
  return; unverified reading raises recall through the change, 0.52–0.54 against 0.44–0.50, $p = 0.026$ within one
  replication); recall at the return rising with persistence; generators restoring part of a returning practice; the
  commons carrying the change; all four carriers best; the commons' cost in precision while practices hold;
  concentration under power over admission and budget; accountable power keeping the ecosystem plural; withdrawal in
  every run under unaccountable power; transfer in every run under closure; and the service kept under floors.
- The appendices' description of the programs, the parameter table's values, and the run time (about 50 s for all
  arms on this machine).

## 6. Scratch Files

The scripts and outputs behind these findings are in the session scratchpad folder
`C:\Users\Micro\AppData\Local\Temp\claude\be240b710108005c\0c7a207f-9b77-46b8-8655-66dfb1f11e5e\scratchpad\exam1\`:
`rerun.py` and `rerun2.py` (replications), `robust.py`–`robust3.py` (statements across replications), `variants.py`
with `pb_eco_mod.py` (variant arms), `props.py` (Propositions 1, 4 and 5), `misc.py` (cost, needs and alterations),
`worst.py` (Definition 5), `hashdep.py`, `initmat.py` and `pyccmp.py` (hash dependence and the code's provenance),
`cites.py` (citations) and `png/` (rendered pages).

## 7. Corrections

Made on 2026-11-23 after the examination. The simulation was rerun twice with 40 seeds; the two reruns agree exactly,
apart from a field added to the stored results between them (each run's service by epoch).

### 7.1 The Prototypes and the Build

- **1.** Every set is iterated in sorted order (`sorted(PRAC[(1, k)])`, `sorted(set(shown))`, `sorted(vbig)`,
  `sorted(set(path_bigrams(rec)))`); arms with the same seed now start alike, and the docstring and Appendix B say so.
  The rerun reproduces every stored value exactly.
- **2–5.** `numbers.py` now tests every difference it states with Wilcoxon's signed-rank test across seeds, paired by
  seed, at the 1% level, and every likeness by the same test failing to reject; the text gives the median paired
  difference and $p$ beside each. With 40 seeds the precision of the persistence sweep does fall (0.69 to 0.65,
  $p = 0.0061$; Page's test for a falling trend $z = 3.19$, $p < 0.001$), unevenly; the text says so and drops the
  causal gloss. Recall through the change is now reported as within the spread across seeds ($p = 0.55$). Static
  records raise recall through the change (+0.11, $p < 0.001$) and shared experience raises it at the return (+0.09,
  $p < 0.001$); "little" and the "since" clauses are gone. Counts are reported as they stand in the reproducible runs.
- **3.** The order of the regimes is decided by the same paired tests: 40 of 45 pairs ordered, transitive, in six
  tiers (a weak order); `numbers.py` asserts transitivity and the tiers and draws Figure 8 from them. With cost as a
  fifth measure 12 pairs remain.
- **6.** Access is a switch of its own. New arms: power over admission with access whole (recall through the change
  0.94; power on population 3 in 40 of 40 runs) and with access following recognition (0.67). The fall is attributed
  to access in the abstract, Sections 1, 6.5, 6.8 and 7.2, with Proposition 3 read at the times of admission.
- **7.** An arm of records with the commons added (0.93 and 0.94); "all four carriers together" in the abstract.
- **8.** The cost explained by record length: as many records developed, 8.2 and 6.2 events a record against 9.2.
- **9.** The discussion now states the count: 33 of 40 runs, those in which the service stays lacking through the
  return; in the 31 where population 3 dominates its recall is zero, and in the other 2 the dominant population meets
  about half of its needs.
- **10.** "Each work alternative taken up in epoch 2 already belongs to another population's practice in epoch 1";
  the 6 of 18 needs outside every other population's earlier practice are named in count, with their transitions.
- **11.** "Raises recall through the change".
- **12.** The appeal check draws other recognitions up to 0.99 and iterates the map with appeals from within 0.01 of
  each concentration: returned in 1,000 of 1,000, within 2,978 generations; multiplier at most 0.9995.
- **27–29, 31–32, 34.** The partner's own records are exempt (Definition 4(d)); a founder's trial records now obey
  the service (code); a founder takes one mutation and is spared the general one (code, Definition 2(iv)); mutation
  precedes decay (Definition 2(iii)); the budget is rounded per lineage; under closure the service lacks during the
  delay and a withdrawal is final; the arms are said to be cumulative (Appendix B).
- **30.** Trust is defined per record, as coded.
- **33.** Left as is (negligible).

### 7.2 The Formal Model

- **13.** The commentary on Proposition 1 gives the bound $1/\ell + a/(1-a)$ as the examiner wrote it.
- **14.** The commentary on Proposition 4 requires strict self-recognition and names the invasion of population 5's
  vertex by population 3; "as the check of the prototype's matrix shows" in Section 6.8.
- **15.** "Keeps or shrinks the invalid language, and may cost a valid record, and with it precision".
- **16.** "Usually adds a transition outside every practice and occasionally makes a combination that another
  practice allows".
- **17.** Definition 5 defines the worst-off value and the Gini coefficient over epoch means; Table 7's caption says so.
- **18.** $q_k = 0$ when a population submits nothing, stated in Definition 4.
- **19.** Proposition 4(d) assumes $c \ge 1/K$, and its proof uses it.
- **20.** "Increases in $a$ when $u > 0$, and in $u$ when $a > 0$".
- **21.** $\lfloor \log(\theta/w)/\log\delta \rfloor + 1$ from a weight $w \ge \theta$.
- **22.** The grammar has a start $\langle\vdash\rangle$ and productions $\langle x\rangle \to y\langle y\rangle$,
  $\langle x\rangle \to \varepsilon$.
- **23.** Definition 1 defines a segmentation into units.
- **24.** The Corollary and its proof as the examiner wrote them.
- **25.** Proposition 3 indexes each practice by its time of admission, and its proof follows.
- **26.** "For symmetric payoff matrices with nonnegative entries, a case the model's matrix of recognition lies
  outside".

### 7.3 Citations, Consistency, Figures and Style

- **35.** vetsigian2006 for the shared interpreter, jain1999 for self-containment, in Sections 3 and 4.
- **36.** angluin1987 for the truthful and tireless teacher; fogarty2011 for inclusive fitness.
- **37–41.** kirby2008 "compositional when expressivity is maintained"; griffiths2007 for learners who sample from
  their posterior; cisne2005 for copies with births and losses, reynolds1991 for changes of medium; seeds by
  cohen1966 and evans2005, microbial seed banks by lennon2011, resting eggs revived from sediments by kerfoot1999;
  symbionts "some passed on between generations and many acquired anew in each".
- **42–46.** huang2026mechanism "relations that enable activity across participants"; huang2026evaluative "which the
  model operationalises"; huang2026partial "often partial"; perez2024a added; huang2026norms for review and
  amendment of norms among unequal powers.
- **47–50.** Ten regimes throughout; access follows recognition and budgets follow power in the abstract, Section 1 and
  Figure 1; "service" for what the partner hands on; $m$ is the maintenance threshold.
- **51–53.** Section 5 and Table 2 say what the prototypes count; Section 3 says that the model gives the journal and
  the commons constant persistence; Table 8 adds the initial and mutated weights, the jitter, the recovery level and
  window, and the meaning of the smoothing.
- **54–57.** Figure 1(b) draws the service to populations 2, 3 and 4; Figure 8's caption explains its three tints,
  each decided by `numbers.py`; Table 6 prints a censored recovery as ">57" and adds precision in epoch 1; Figure 4
  draws interquartile ranges.
- **58.** "Every class containing all finite languages and one infinite language is unidentifiable in the limit".
- **59.** Most milder negations reworded; a few "without" remain where they name an arm.
- **Suggestions.** Hand-written references recorded as checked (Appendix B); "the lowest level of the local branch of
  the subregular hierarchy"; the accountable bundle taken apart is listed as an open task.
- **Layout.** The paper is 39 pages, with no overfull box; every figure page was rendered and inspected, and the
  legends of Figures 3, 5, 6 and 7 stand clear of the curves.
