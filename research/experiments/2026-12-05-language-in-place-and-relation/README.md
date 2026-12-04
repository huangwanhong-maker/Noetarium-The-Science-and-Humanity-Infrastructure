# A Corpus of Language in Place and Relation, Read in Its Three Registers

- **Status:** draft (2026-12-05), awaiting the user's review; nothing here is committed.
- **Activity:** research.
- **Decisions:** [ADR 0215](../../../development/decisions/0215-language-in-place-and-relation.md) (proposed); nomos's [decision 0023](../../../foundations/nomos/development/decisions/0023-relational-events.md) (proposed).
- **Theory:** [domains/linguistics/theory/language-in-place-and-relation.md](../../../domains/linguistics/theory/language-in-place-and-relation.md).
- **Work:** Glossotheca ([applications/glossotheca](../../../applications/glossotheca/)), its Melbourne template.
- **Paper:** [docs/reports/2026-12-05-language-in-place-and-relation](../../../docs/reports/2026-12-05-language-in-place-and-relation/README.md), *Language in Place and Relation: A Generative Relational Multimodal Corpus of Languages in the City*.

## 1. Question

The linguistics domain reads a corpus in three registers:

- items and their materials are manifest;
- the relations items attest are relational, and are read, never stored;
- the persons, works and languages the items speak of are referred to, never established.

This record asks what that reading does on one corpus, and where it fails, in eight parts:

1. **The corpus.** Is a corpus of real catalogue records, census tables and an invented layer held to its schema without fault?
2. **Readings.** Does the reading of a relation follow what was said: holding, contested, ended, silent?
3. **Views.** Does a protocol hold one conversation back from the public and show it to a family in winter?
4. **The landscape.** What does the City's catalogue say about the languages on Melbourne's walls?
5. **Shift.** What does Abrams and Strogatz's model make of Mandarin's share at three censuses?
6. **Dynamics.** Does the relational event model recover the process that drew a record of visits, and what do its lives and places say?
7. **Who acts first.** What does the fit mean when the record was drawn by another process?
8. **A made language.** Are the made language's sentences parsed, and drawn again from their seeds?

## 2. Material

**Real.**

- **The City of Melbourne's public artworks, fountains and monuments** (CC BY 4.0): 463 works, each with its place and the City's date. Its records attest who made what: 225 attestations at grade A. They also transcribe 93 inscriptions, none of which is recorded with its language.
- **The ABS Census** (CC BY 4.0), through `data/products/languages_of_place.py`:
  - languages used at home in 2021 by SA1 (G13), with 412,258 persons stating one in the area;
  - the series of 2011, 2016 and 2021 by SA2 (T10), for 51 SA2s about the corpus.

**Invented, and said to be in every part** (origin `invented`, admitted only by a layer that asks for it):

- 14 residents at the centroids of real SA1s, with their intakes and consents;
- 640 visits to the 60 works nearest a lane, drawn by a declared relational event model (inertia 1.0, nearness 1.5, popularity 0; seed 20261205);
- sayings in six languages, among them Ana's "I love this art." with a synthesised recording;
- a quarrel over whether Ana's love ended, and Ben's conversation, kept for his family in winter;
- Telari, a language of signs made for the lane, with a daughter by three sound changes, six drawn sentences, a sign, a film, a transcription in ELAN's form and a description in Turtle.

No content of any Indigenous language is written. No label of any people's is used.

**How it is read.** `run.py` lays out the template exactly as Glossotheca does and asks the domain through the API's engine (`science.linguistics`). It writes every number below into `results/values.json` and the engine's answers into `results/*.json`. `figures.py` draws the four figures and copies the page's screenshots (`shots/`, taken in headless Chrome) into `assets/gallery/`.

## 3. Results

### 3.1 The Corpus

| Part | Count |
|---|---|
| Entities | 618: 463 artworks, 114 agents (the City's artists), 14 persons, 15 places, 9 languages, 2 groups, 1 artificial agent (the sampler) |
| Items | 1,229: 463 catalogue records (attested), 93 inscriptions (transcribed), 667 invented, 6 drawn from Telari's grammar |
| Attestations | 923: 640 visits, 225 made, 15 speaks, 14 lives in, 14 member of, 6 loves, 6 likes, 1 remembers, 1 dislikes, 1 used at |
| Materials | 6: two WAV recordings, a PNG, an MP4, an ELAN transcription, a Turtle document |
| Declared languages, protocols, consents | 2, 2, 14 |
| Faults; the schema's problems | 0; 0 (the corpus read as a kategoria record of 1,853 facts and 4,127 links) |

### 3.2 Readings

Every item is admitted, with an infinite horizon unless said otherwise (figure `glossotheca-01-readings.jpg`).

| Relation | Instant | State | By |
|---|---|---|---|
| Ana loves the Flinders statue | 2025-12-01 | holds | inertia, from her saying of 2025 |
| | 2026-03-15, 2026-04-15 | contested | her word for 2026 against Chen's report for March to May |
| | 2026-07-01, 2026-12-31 | holds | her word for 2026, directly |
| | after 2026 | holds | inertia from the end of her word, which outlasts Chen's |
| Ben loves art-340 | 2022-06-01 | none | nothing said yet |
| | 2024-06-01, 2026-05-01 | holds | inertia, from "it began in 2023" |
| | 2026-06-15 | ended | his word, directly |
| | 2026-09-01 | ended | inertia |
| Giulia likes art-356 | 2010-01-01 | holds | inertia, from 2003 |
| | 2025-11-01 | ended | her word |

- **Under the default layer**, which admits grades A and B and no invented item, Ana's love is *none*. The corpus holds no testimony a default reader admits.
- **With a horizon of one year**, Ben's love is *none* in June 2025, since his "began in 2023" no longer speaks.
- **Standing.** Every invented relation's standing is *proposed*: no invented item is strong (theory, Proposition 3.8).

### 3.3 Views

Ben's conversation is under the protocol `family-winter`: members in the role *family*, in June, July and August, places shown at H3 resolution 8, not to be exported.

| Reader | Instant | Ben's conversation | Items shown | Exportable |
|---|---|---|---|---|
| a visitor | 2026-07-20 | withheld: "members in its roles only" | 1,228 | yes |
| a cousin (family) | 2026-07-20 | shown, its place as a cell of resolution 8 | 1,229 | no |
| a cousin (family) | 2026-11-20 | withheld: "not seen in this month" | 1,228 | yes |
| a keeper | 2026-11-20 | shown, its place as a cell of resolution 8 | 1,229 | no |

### 3.4 The Landscape

The City's 93 transcribed inscriptions are all *undetermined*: not one record says its language. Every census language is therefore read **undetermined**, its share bounded between 0 and 1 (figure `glossotheca-04-landscape.jpg`). The census shares are English only 66.3%, Mandarin 6.8%, Vietnamese 2.9%, Cantonese 2.2%, Greek 1.9% and Italian 1.6%.

*Found while building.* The first version of the domain read English and Mandarin as *under-visible* here, because none of the 93 signs is recorded in either. The catalogue's silence was being read as a fact about the walls. The domain now bounds a language's share by its own signs plus every undetermined one, and reads a census share inside the bound as undetermined (theory, Proposition 7.2; `check_landscape`, six new checks).

With the invented layer admitted, the 25 utterances and conversations are in six languages: English 19, Mandarin 2, and one each of Greek, Italian, Vietnamese and Cantonese. Each language's share lies within its interval about its census share. Hill numbers: 6, 2.52, 1.69 observed; Chao1 13.7 [6.9, 68.3] at coverage 0.84. These are invented sayings, kept for the form alone.

### 3.5 Shift

Mandarin against English only, summed over 51 SA2s (figure `glossotheca-03-shift.jpg`):

| Census | Mandarin | English only | Share x |
|---|---|---|---|
| 2011 | 17,041 | 305,039 | 0.0529 |
| 2016 | 37,394 | 343,144 | 0.0983 |
| 2021 | 31,833 | 388,752 | 0.0757 |

- **The share rose and fell.** Every path of a one-dimensional autonomous flow is monotone (theory, Proposition 7.5), so no parameters of the model fit these numbers. With a fixed at 1.31, the least squares run to the bound s = 1 (c 0.061, rmse 0.0164). With a free, they run to a → 0 (rmse 0.0092). The engine now says that the shares turn, beside "not identified".
- **Declared paths.** Paths from x = 0.0529 in 2011, with a = 1.31 and c = 0.1, fall toward 0. The interior unstable points are x* = 0.656, 0.500 and 0.344 for s = 0.45, 0.50 and 0.55. The paths reach x = 0.0072, 0.0103 and 0.0149 by 2061. These are readings, not forecasts.
- **What turned the share** lies outside the model: arrivals and departures, perhaps students absent in a year of closed borders. The record does not test that explanation.

*Found while building.* The page said that a language of lower status "is lost from every start". With a > 1 that is false: a share starting above x* prevails. The page now says so.

### 3.6 Relational Dynamics of the Template

The relational event model is fitted to the first 80% of the 640 visits and judged on the last 128. The risk set has 14 × 60 dyads at every event.

| Statistics | Coefficients (± se) | Log-likelihood (null −3,447.5) | MRR held out (uniform 0.0087) |
|---|---|---|---|
| inertia, popularity | 1.395 ± 0.096, −0.131 ± 0.096 | −3,348.9 | 0.0370 |
| inertia, popularity, nearness | **1.111 ± 0.100, −0.073 ± 0.097, 1.637 ± 0.188** | −3,312.8 | **0.0394** |
| inertia, popularity, activity, recency | 1.144, −0.079, 0.648 ± 0.093, −0.005 | −3,322.9 | 0.0372 |
| all five | 1.087, −0.070, 0.134 ± 0.141, 0.054, 1.414 ± 0.305 | −3,312.3 | 0.0394 |

- **Recovery.** The declared model recovers the values the visits were drawn with: inertia 1.0, nearness 1.5, popularity 0.
- **Ranking.** Held-out visits rank 4.5 times as well as at random. 6.25% (8 of 128) fall within the first five of 840 dyads.
- **What absorbs a missing covariate.** Without nearness, inertia rises to 1.40 and activity stands in for the sender's position (0.65). With nearness, activity falls to 0.13, which is not significant.
- **An independent fit.** NumPy's own conditional logit, on the same training events, gives the engine's numbers.

**State along the clock.** With a horizon of 180 days, the visits holding rise from 29 at the end of January 2025 to 108 at the end of 2026. By then they join 14 residents and 51 works, 7.7 per resident.

**Lives.** With a horizon of 180 days there are 442 lives of visiting, 305 of them ended. The Kaplan–Meier median is exactly 180 days. With a horizon of 90 days there are 516 lives, median 90. A habit renewed within the horizon lives on; one not renewed lives exactly the horizon. The median is the declaration's, not the record's (theory, Definition 5.7, remark). The stances (loves, likes) have 8 lives, 2 ended, median 1,247 days; Ana's love, contested for a spell in 2026, is one life, since a contest within a life does not end it.

**Places.** On 1 June 2026, at H3 resolution 9, the visits holding stand in 6 cells. Moran's I is −0.169 (expected −0.2), permutation p = 0.461: too few cells to say anything.

### 3.7 Who Acts First

Thirty records of 640 visits each were drawn on the template's residents and works. Each record was drawn by the dyadic process (a pair drawn with odds exp(β·x)) and by a sender-first process (a resident uniformly, then a work with those odds). Each was fitted by the engine's dyadic model and, in NumPy, by the dyadic and the receiver-choice conditional logits (figure `glossotheca-02-who-acts-first.jpg`). Every NumPy dyadic fit agrees with the engine's to 2 × 10⁻⁸.

| Process drawn | Model fitted | Nearness, mean ± sd | Covering 95% | Inertia, mean ± sd |
|---|---|---|---|---|
| pair | dyadic | 1.468 ± 0.184 | 97% | 1.007 ± 0.104 |
| pair | receiver choice | 1.409 ± 0.532 | 90% | 1.010 ± 0.102 |
| sender first | dyadic | **0.123 ± 0.144** | **0%** | 0.992 ± 0.071 |
| sender first | receiver choice | 1.315 ± 0.543 | 93% | 0.994 ± 0.073 |

- **The dyadic model on a sender-first record.** It keeps inertia and loses nearness almost entirely. Its intervals never cover the value the records were drawn with. Proposition 5.6 says why: the dyadic model credits a resident's being near many works with making that resident act, and a uniform choice of resident contradicts that, so the coefficient is pulled down.
- **The receiver-choice model.** It is right under both processes, at about three times the spread. It gives up what who acts says about β, which is information only when the dyadic process is true.

On the template's own training events, the receiver-choice fit gives nearness 0.773 ± 0.519, within two standard errors of 1.5, where the dyadic fit gives 1.637 ± 0.188. Which to report is a claim about how the record was made, not a matter of fit.

### 3.8 The Made Language

- **Telari.** 13 phonemes, 25 words and 7 weighted productions.
- **The motto.** *Mi ola ne irema.* parses as [S [PRO Mi] [VP [V ola] [NP [DET ne] [N irema]]]], log-probability −1.086, glossed `1SG love PROX art`.
- **Drawn sentences.** All 6 are drawn again identically from their grammar's digest (a111533a53df…) and their seeds.
- **The daughter.** Lower Telari is derived by k > x / V_, s > ʃ / _i and a > ɑ / _#. It lies at LDN 0.128 and LDND 0.144 from Telari over 25 concepts, three changes apart.
- **Coined words.** Eight words the phonotactics allow, from seed 7: *aele, po, repe, oru, aae, umi, samo, usi*.

## 4. What Was Mended

Running the record found three faults in the domain and two on the page. An independent reading of the code (a separate session of the same model, given the code and not these conclusions) then found eleven more, of which those that bear on a reading or a number are listed second. All were mended before the numbers above were taken.

**Found by running the record.**

- **The inertial reading.** It took the latest-*starting* attestation, so that after 2026 a denial for March to May, nested in Ana's affirmation for the year, outlasted it. It now persists the evidence whose valid time ends last, and the horizon runs from that end (theory, Definition 3.2 and its remark; `check_corpus`, five new checks).
- **Undetermined signs.** They were read as evidence that a language is absent. They now bound its share (§3.4).
- **Shares that turn.** These were fitted as if the model could pass through them. The fit now says they turn (§3.5; `check_shift`, two new checks).
- **The page.** It misstated the basins of the shift model (§3.5). It also showed the old reading of undetermined signs.

**Found by the independent reading.**

- **Periods read closed.** Valid times were read as closed intervals, so a holding through 2025 and an ending in 2026 met on the first of January and read as contested there. They are now read half-open, as the calendar's periods are; and an ending stated at the instant a period of holding closes decides after it (theory, Definition 3.2 and its remarks; `check_corpus`, five new checks).
- **Strong denials alone** gave the standing *proposed*. They now give *denied*.
- **Signs whose record names no language at all** escaped the bound: only signs marked `und` were bounded by. Every selected item with no language is now counted as undetermined, and the undetermined are left out of the classes of diversity (the City's 93 inscriptions were counted as one "language"; `check_landscape`, four new checks).
- **A declared turnover** was dropped from the shift fit, and its reported fixed points belonged to another model; shares given out of the order of time were read as turning (`check_shift`, two new checks). The record declares no turnover, so its fit is unchanged.
- **Made languages leaked through views.** A declared language travelled to every reader, though its entity was withheld; it now travels with its entity (`check_protocols`, three new checks).
- **A contested spell split a life**, counting as a death. A life is now a run of spans that hold or are contested.
- **In nomos's `relational`:** a simulation let a sender act after it had left (68 of 200 seeds), its check testing only arrivals; closure counted a shared receiver that was the receiver itself, so that it was no four-cycle; held-out ranks with ties were scored at the mid-rank against a uniform baseline that breaks ties at random. All three mended, with three new checks; the record's draws and ranks are unchanged, since its residents never leave and its scores do not tie.
- **Not mended, and said:** the median life is the horizon by construction (§3.6 says so); the census's English only is set against items that bear English among their languages, which a sign in several languages inflates (none of the template's sayings is in more than one); the risk set is built from the actors that appear in the record, as the theory's Definition 5.1 states.

## 5. Reproduction

```
python data/products/languages_of_place.py                                         # the census and the City's works, once
python research/experiments/2026-12-05-language-in-place-and-relation/run.py       # about ten minutes, 30 replications
python research/experiments/2026-12-05-language-in-place-and-relation/figures.py
```

## 6. Limits

- **The visits, sayings, people and Telari are invented.** What §3.6 and §3.7 show is what the methods do on a record whose making is known, not anything about Melbourne's residents.
- **The census counts one language per person**, the main one at home.
- **The catalogue transcribes inscriptions without their languages.** A reading of Melbourne's linguistic landscape needs a survey of its signs, which this record does not have.
- **Three censuses neither identify nor fit the shift model.** No conclusion about Mandarin in Melbourne is drawn from it.
