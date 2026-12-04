# 0215. Language in Place and Relation: A Generative Relational Multimodal Corpus, the Linguistics Domain and Glossotheca

- **Status:** Proposed, built and awaiting the user's review (2026-12-05); nothing in it is committed until the user has read it.
- **Date:** 2026-12-05
- **Decided by:** Claude, overnight, at the user's request of 2026-12-05. Its design is the idea record [2026-12-05-language-in-place-and-relation](../ideas/2026-12-05-language-in-place-and-relation.md). The request:

  > "We will then move to perservation of language and language analysis in urban science. Specificlly, You can take more than 6 hours time (if necessary) to make a generative relational meta multimodal corpus. In which, allow to create new language. And GIS and visualization equiped. Each item, can associated with space/time/relational infomation (such relation of course can be relations to human, or other objects), i.e., "I love this art.", of cause the relation between the subject and the specific "art" can be save. Then, after built, even in GIS, the relational dynamics can be modeled and visualization. Each item can also save various kinds of materials, like video, audio, RDFdoc, image, etc. Please be careful and serious design and implementation."

  The user added a warning, "if need touch the archieve foundation we may need be careful, other session may together working inside", and a request for a paper "philosophical & academic & scientific interdisciplinary style". Every choice here is open to the user's revision.
- **Relates to:** [ADR 0214](0214-gis-urban-relational-history-corpus-and-archeion-events.md), written the same night by another session. It holds an event-centred corpus of urban historical materials, extends archeion with `events` and `preservation`, and adds Chronotope Studio (port 9160). The two were built without sight of each other. §5 says where they meet.

## 1. Context

The README's §4.6 plans computational linguistics in tier 1, and no domain of language existed. The request asks for more than a corpus of texts. It asks for:

- items located in space and time;
- the relations they attest, kept as relations ("the relation between the subject and the specific 'art'");
- materials of any medium;
- languages that may be made;
- the relations' dynamics modelled and drawn on a map;
- all of it built on the user's Generative Relational framework, which keeps what is manifest apart from what is related and from what obtains.

Three things in the infrastructure already pointed the way:

- the law domain's schema of facts and thesmos's taxonomy read records in the framework's three registers;
- the history domain grades statements A, B and C so that a model's word is never read as the record's (ADR 0110);
- kategoria's ontologies admit a schema declared as data and carry records along its revisions.

What did not exist was a model of relational events, a declared language, or a reading of what a sign's or a speaker's record says about a place's languages.

## 2. Decision

### 2.1 A Method in nomos: Relational Events (Its Decision 0023)

The attestations of relations, read in time, are a record of relational events. Their model, Butts's (2008), names no language and belongs in nomos, beside the conditional logit that fits it. The module `relational` holds:

- the record and its risk set, every fault named;
- the history's statistics (inertia, reciprocity, activity, popularity, recency, transitivity, closure and declared covariates), decayed by a half-life and entered as logarithms;
- the partial likelihood as a conditional logit over whole or sampled risk sets;
- held-out events ranked against the uniform rate;
- simulation.

46 checks.

### 2.2 The Linguistics Domain

A field at height 0 on the foundations alone, C++ from the start, in eleven modules (348 checks in 11 programs). Its theory note is `domains/linguistics/theory/language-in-place-and-relation.md`.

- **`core`.** Faults named; times after ISO 8601 with their precision; places on WGS 84 with an uncertainty; H3 cells.
- **`materials`.** Holdings by SHA-256 (archeion's `fixity`, read and never changed). Descriptors read from the bytes: WAV, PNG, JPEG, MP4's movie and track headers, UTF-8, Turtle and N-Triples by symploke. Anchors after W3C Web Annotation and Media Fragments, verified against the descriptor and the bytes.
- **`glossing`.** Interlinear glossed text held to the Leipzig rules.
- **`languages`.** Declared languages:
  - phonemes with features, an orthography and syllable templates;
  - a lexicon with etymologies, affixes, and a weighted context-free grammar;
  - parsing to a tree and a gloss, or to what could have come next;
  - sentences drawn from a seed with the grammar's digest, and words coined within the phonotactics;
  - daughters derived by ordered sound changes;
  - families joined by LDN and LDND and UPGMA.
- **`corpus`.** The corpus `noetarium.corpus/1`, its schema a kategoria ontology in three registers.
  - Attestations of relations carry a holder, a basis, a grade, a change and a valid time.
  - Relations are read at an instant under a layer: direct evidence first, otherwise the latest evidence persisting by inertia within a horizon from its end. Valid times are half-open, so a relation ended at an instant no longer holds there; an instant at the end of the latest evidence decides over a period closing there.
  - Spans, standing and the graph at an instant are read the same way. Standing is contested, established, attested, denied (strong evidence, all of it against), proposed or none.
  - Mentions are resolved, by place deixis only as a proposal.
  - Revisions of the schema carry the corpus as a left Kan extension.
- **`protocols`.** Access by protocol and consent (audience, embargo, season, precision of place, export, notices). A reader's view is monotone in the reader.
- **`landscape`.** Hill numbers with coverage. Each language's share of signs against a census by Wilson's interval, bounded where signs do not say their language. Moran's I over H3.
- **`vitality`.** UNESCO's nine factors as a profile never summed, and EGIDS by its questions.
- **`shift`.** Abrams and Strogatz's model: fixed points, paths, and a fit that says when it is not identified and when the shares turn.
- **`dynamics`.** Relational events read from attestations and fitted by nomos's `relational`, with nearness as a covariate; the state over time; lives by Kaplan and Meier; relations by H3 cell with Moran's I.
- **`linked`.** The corpus as RDF on symploke, read back exactly. An attestation is written only as a reified statement, with Web Annotation, PROV, Dublin Core, schema.org and OntoLex-Lemon beside it. A reader's view is exported only where its protocols allow.

### 2.3 The Layers Above

- **The API.**
  - `science/linguistics.hpp` and `science/linguistics_forms.hpp`, with an engine of its own (`api/cpp/engines/linguistics/`);
  - `science.linguistics`, which builds requests and makes the small materials an example needs (a formant synthesiser, said to be a sketch, and a PNG writer);
  - `check_linguistics.py`, 34 checks.
- **The data library.**
  - `data/products/languages_of_place.py`: the ABS Census's languages used at home by SA1 (G13, 2021) and the series by SA2 (T10, 2011–2021), SA1 boundaries, and the City of Melbourne's public art;
  - the registry entries `abs-census-2021-sa1-vic-languages`, `abs-census-tsp-sa2-vic-languages` and `melbourne-public-art`.
- **The visualization layer.** `visualization/js/corpus/`: interlinear text, derivation trees, relations on a plane or a ring with their states, lives, inventories as the IPA charts them, dendrograms, waveforms with regions, and timelines. 29 checks (`corpus-checks.mjs`).
- **The work.** Glossotheca (`applications/glossotheca`, port 9250), on the API's studio host and page, with five views of its own:
  - Corpus, Atlas, Relations, Languages and Analyses;
  - a bar of reading over every view;
  - several people with a sealed journal;
  - changes kept on the digest last read.

  Its plug-in *melbourne* lays out the template described in §1 of the experiment record. 32 checks run against a live server, beside static checks of the page.

### 2.4 What Was Placed Provisionally

Three general methods are kept in the domain for now, each to move when its library is free of other sessions' work:

- anchors and media descriptors belong in archeion;
- drawing derivations from a weighted grammar belongs in morphe's `formal`;
- UPGMA belongs in tyche's `multivariate`.

Archeion was used read-only, at the user's warning.

## 3. Alternatives Considered

- **Storing relations as facts** (a triple "Ana loves the statue"), with provenance attached. Rejected. It forces a choice of whose word to take, and it loses the difference between testimony, a report, an inference and a model's guess. The reading under a layer keeps all of them and lets a reader choose.
- **A relation's state by the latest attestation's start.** Built first, and replaced: §4 explains why.
- **A language as a lexicon and nothing more.** Rejected. A made language must parse, generate and derive daughters, or it cannot be checked. The same functions read a documenter's account of a living language.
- **The corpus in archeion, or in ADR 0214's corpus.** Deferred, not rejected: see §5.
- **Consent and protocols in thesmos**, as a community's norms of access. Thesmos's holdings and norms of access are close kin. The domain keeps its own for now, because a corpus's protocols must travel with exported records that no community's chronicle governs. This is an open question for the user.

## 4. Consequences

### 4.1 What the Experiment Shows

The record is `research/experiments/2026-12-05-language-in-place-and-relation/`, its numbers in `results/values.json`.

- **The corpus.** The template holds 618 entities, 1,229 items, 923 attestations and 6 materials, with no fault.
- **Readings.** Ana's love of the Flinders statue is contested from March to May 2026, when Chen's report meets her own word for the year, and holds after it. Ben's love holds by inertia from 2023 and ends in June 2026.
- **Views.** Ben's conversation is withheld from the public and from his family outside winter, and shown to his family in July.
- **The landscape.** The City's catalogue transcribes 93 inscriptions and says the language of none. Every language's visibility on its walls is undetermined.
- **Shift.** Mandarin's share against English only (0.0529, 0.0983, 0.0757 at the censuses of 2011, 2016 and 2021) rose and fell. No path of Abrams and Strogatz's model does that, so no parameters fit it.
- **Recovery.** The relational event model recovers the process that drew the invented visits (inertia 1.111 ± 0.100, nearness 1.637 ± 0.188, for 1.0 and 1.5), and held-out visits rank 4.5 times as well as at random.
- **Who acts first.** On 30 records drawn by a process that chooses the resident first, the dyadic model keeps inertia and loses nearness (0.123 ± 0.144; its intervals never cover 1.5). The receiver-choice model keeps it under both processes (1.315 ± 0.543 and 1.409 ± 0.532), at three times the spread. The theory note proves why (Proposition 5.6). The choice between the models is a claim about how the record was made.

### 4.2 What Was Found and Mended While Building

- **Inertia.** It first persisted the attestation that began last. After 2026, a denial for March to May, nested in Ana's affirmation for the whole year, then outlasted the affirmation. It now persists the evidence whose valid time ends last, with the horizon running from that end.
- **Undetermined signs.** They were first read as evidence that English and Mandarin are under-visible. They now bound each language's share (Manski's partial identification).
- **The shift fit.** It fitted turning shares as if a path could pass through them. It now says they turn.
- **The page.** It said a language of lower status is lost "from every start", which is false for a > 1. Native `append` printed "null" for absent children. Keeping a drawn sentence collided with the template's identifiers. All three are mended.
- **A second reading.** A separate session read the code for error and found eleven faults, each now mended with a check:
  - valid times were closed, so a relation ended at midnight still held at midnight; they are half-open, and an ending instant at a period's close decides;
  - denials alone were read as proposed; they are now *denied*;
  - signs whose language no record says were left out of the count; they are counted as undetermined, and left out of diversity;
  - the shift fit dropped declared terms, and read turns out of time order;
  - a withheld entity's declared language was still shown;
  - simulation let actors act after their risk set ended;
  - closure was counted without a four-cycle;
  - held-out ranks were read against a baseline that differed from theirs under ties;
  - a life was split where a spell was contested;
  - the landscape's selection read intervals as closed, and its common coverage counted the undetermined;
  - census kinds were undocumented at the API.

  Three are not mended and are said: the median life equals the horizon by construction, the shift series sets a language against English only, and the risk set is built from actors that appear.

### 4.3 The Paper

At the user's request, the design and the study are written up as a paper, `docs/reports/2026-12-05-language-in-place-and-relation/` (*Language in Place and Relation: A Generative Relational Multimodal Corpus of Languages in the City*, 49 pages, CC BY-NC 4.0, with an AI disclosure). It sets the design among the traditions it draws on (documentation, the linguistic landscape, urban multilingualism, archives, the philosophy of language and of testimony, the governance of data, made languages, models of relational dynamics and of shift). It reads the three registers through the epistemology of testimony and gives the formal account with its proofs. It reports the case in Melbourne and the errors found while building, with their common form, and closes with a discussion. Every number in it is written from the study's results by `values.py`, which also holds the text's claims to them.

### 4.4 What Is Not Built

- **Phonetics.** No formants or pitch are measured from recordings; the synthesiser is a sketch.
- **Variation and contact.** Variables, borrowing and code-switching are not modelled.
- **Documentation formats** beyond ELAN: Toolbox, FLEx and TEI.
- **Moves to the foundations.** Anchors to archeion, derivations to morphe, UPGMA to tyche (§2.4).
- **Models.** Relational events with durations or weights; the actor-oriented model's first step (who acts); a model of a language's spread in space.
- **A survey of a city's signs.** Without one, the landscape of a real place cannot be read.
- **A community.** No corpus of any community has been made under its own protocol.

### 4.5 Open Questions for the User

1. The names `linguistics` and Glossotheca, the colours (rose madder #B04A78, lapis #3F5FA0) and the port (9250).
2. Whether consent and protocols should be thesmos's.
3. Whether place deixis may ever confirm a referent without a person.
4. Which city and which community the corpus should serve first, and under whose protocol.
5. Whether the anchors should move to archeion now, given ADR 0214's extension of it.

## 5. Where This Meets ADR 0214

ADR 0214 holds historical materials as events, with plurimetric stamps, preservation profiles and a studio of its own. This record holds language: items that attest relations, declared languages, protocols and consent. They meet in three places.

- **Holdings.** Both keep files by their SHA-256 on archeion's fixity. The anchors of this domain could become archeion's, beside ADR 0214's events.
- **Relations in time.** ADR 0214 reads relational dynamics through flows on a complex. This record reads them as relational events with a partial likelihood. These are two models of one register, and each could be given the other's record.
- **Studios.** Chronotope Studio (9160) and Glossotheca (9250) are separate works. A corpus of language about historical places could be opened in both if they shared a format of holdings.

No change was made to ADR 0214's files. Whether to converge is the user's decision, after reading both.
