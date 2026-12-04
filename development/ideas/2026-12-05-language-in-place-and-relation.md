---
status: seed
---

# Language in Place and Relation: A Generative Relational Multimodal Corpus, Its Design

*2026-12-05. Written by Claude (Opus 5.5) overnight, at the author's request; status seed, built in part the same night
([ADR 0215](../decisions/0215-language-in-place-and-relation.md), proposed). Nothing in it is committed until the author has read it.*

## 1. The Request

On 2026-12-05, before sleeping, the author asked:

> "We will then move to perservation of language and language analysis in urban science. Specificlly, You can take more than 6
> hours time (if necessary) to make a generative relational meta multimodal corpus. In which, allow to create new language. And GIS
> and visualization equiped. Each item, can associated with space/time/relational infomation (such relation of course can be
> relations to human, or other objects), i.e., "I love this art.", of cause the relation between the subject and the specific "art"
> can be save. Then, after built, even in GIS, the relational dynamics can be modeled and visualization. Each item can also save
> various kinds of materials, like video, audio, RDFdoc, image, etc. Please be careful and serious design and implementation."

and later, that a paper be drafted "philosophical & academic & scientific interdisciplinary style", with no limit of pages. They also
warned that another session may be working inside archeion, so that it be touched carefully.

## 2. Reading the Request

Six requirements are read from it, each named so that the design can be held to it.

- **R1, generative relational.** The corpus is built on the author's Generative Relational framework: what is manifest (an utterance,
  a recording, a sign) is kept apart from the relations it attests (a person's love of a work of art) and from what obtains, which is
  left open. Generative also in the plain sense: a declared language generates sentences, a parent language generates its daughters
  by sound changes, and a fitted model of relational events generates histories that can be measured as the record is.
- **R2, meta.** What kinds of things, items and relations there are is data the corpus declares, not code; a corpus may add kinds
  and relation types, and a revision of its schema carries its records along it.
- **R3, multimodal.** An item may keep materials of any kind (audio, video, image, RDF documents, text), each held by its digest, and
  the item is located inside each material by an anchor (a span of time, a region of an image, a range of characters, a node of a
  graph) that is verified against the material.
- **R4, space, time and relation.** Every item may carry when and where it was produced and by whom, and the relations it attests
  between people and objects; "I love this art" keeps a relation between the speaker and that work.
- **R5, new languages.** A person may declare a language that did not exist (constructed, emergent, a variety, a daughter derived by
  sound changes), with its sounds, spelling, words, forms and syntax, and the corpus checks, parses, glosses and generates in it.
- **R6, GIS and dynamics.** The relations' dynamics are modelled and drawn on a map, with a clock.

The context adds two more: **R7, preservation** (documentation standards, consent and community protocols of access, fixity, and
the vitality of languages), and **R8, urban science** (the languages of a city's people, its linguistic landscape, and shift).

## 3. Concepts

**An item is a manifestation.** The corpus never holds that a person loves a work of art. It holds that an item, said by that person
at a place and an instant, attests that relation, with whose stance it is (the holder), on what basis (a self-report, a report of
another, an observation, an inference, a generation), at what grade (A, B or C, after the history domain), and by whom it was
recorded. Two items that attest the same relation corroborate it; an item that ends or denies it is kept as well. What obtains is
left open, as archeion and the law domain leave it.

**A relation's history is read, not stored.** A relation is a triple (type, subject, object). Its state at an instant (holds,
ended, denied, contested, none) and its standing (established, attested, proposed, contested) are read from the attestations whose
valid time is not later than the instant, by a declared rule, under a declared layer (which grades and which origins count). It
therefore depends only on the past (causality), and the times at which it holds are a finite union of spans whose ends are
attestations' times. The relational state at an instant is the graph of the relations that hold then; the dynamics are the
sequence of those graphs.

**A mention is resolved, never assumed.** "This art" is a mention: a range of the item's text, its quote verified. Its resolution
names an entity and a basis: a name, the speaker (first person), the addressee, place deixis (the nearest entity of the kind asked
within a declared radius of where the item was produced, proposed by the corpus with its distance), pointing in a material (an
anchor in a video), or an annotator. A resolution by place deixis is a proposal until someone confirms it.

**The schema is a kategoria ontology.** Its registers are the framework's three, manifest < relational < ontological (as in the law
domain's schema of facts); items and materials are kinds in the manifest register, entities (persons, groups, artificial agents,
objects, works of art, buildings, places, languages) in the ontological register, where they are referred to and never established;
relation types are typed by the kinds of their ends. Entities, items and materials are the facts of a kategoria record and
attestations its links, so that kategoria's `problems` holds the corpus to its schema, and a revision admitted by kategoria carries
the corpus along it as the left Kan extension, what is lost and lacking named (R2).

**A language is declared and is also an entity.** A declared language has a kind (natural, constructed, emergent, variety, mixed),
codes where it has them (Glottocode, ISO 639-3, a script after ISO 15924), and, if its author wishes, a system: phonemes with their
features (an IPA table is held for the common symbols, a new symbol declared with its features), an orthography (graphemes to
phonemes, read by longest match), phonotactics (syllable templates over classes), a lexicon (each entry's etymology: inherited by
named sound changes, borrowed, or coined), morphology (affixes with Leipzig labels), and a syntax (a weighted context-free grammar
over the lexicon's categories). A daughter is generated from a parent by ordered sound changes, every inherited word keeping the
rules that made it, so that cognacy is known by construction and a distance between languages can be checked against the truth.
Items in a created language are checked against it, parsed, glossed and generated; generated items say by which grammar (its
digest) and seed, and regenerate exactly.

**A material is a holding; an anchor is verified.** A material is held by its SHA-256, with its media type, its technical
descriptor (an audio file's rate, channels and frames; an image's width and height; a video's size, frame rate and duration; a
text's characters; an RDF document's syntax), read from the bytes where the format allows (WAV, PNG, JPEG, UTF-8 text) and declared
otherwise. An anchor is a selector after W3C's Web Annotation and Media Fragments: the whole, a span of time, a region, a span with
a region, a range of characters with its quote, or a node of an RDF document. It is verified against the descriptor, and against the
bytes for a quote or a node.

**Access follows declared protocols and consent.** A protocol says who may consult an item or material (the public, members in
declared roles, keepers), from when, in which seasons, how precisely a person's place may be shown (exactly, at an H3 cell's
resolution, or not at all) and whether it may be exported. A producer's consent has scopes (archive, research, public, map) and may
be withdrawn. A reader's view is computed from them, the most restrictive deciding; a keeper's view contains a member's, which
contains the public's. Labels a community applies (after Local Contexts) are kept as its notices, with the rule they are read as;
the corpus never fabricates the content of a community's language.

## 4. Where Each Part Belongs

| Part | Place | Why |
|---|---|---|
| Relational event models (Butts 2008) on sampled risk sets, statistics of history, recall of held-out events, simulation | nomos, a module `relational` (its decision 0023) | a method of the social sciences, naming no language; the partial likelihood is nomos's conditional logit over the risk set |
| Languages, glossing, the corpus, protocols, landscape, vitality, shift, relational dynamics of the corpus, export | the domain `linguistics` (a field at height 0, planned by the README's §4.6 in tier 1) | each names language, speakers or their productions |
| Anchors and media descriptors | the domain's `materials` for now | general to archives: they belong in archeion, but another session may be working there tonight (the author's warning); moved when archeion is free |
| Drawing a derivation from a weighted context-free grammar | the domain's `languages` for now | general: belongs in morphe's `formal`, which holds another session's uncommitted work tonight |
| UPGMA | the domain's `languages` for now | general: belongs in tyche's `multivariate` |
| JSON of the corpus, its engine | the API (`science/linguistics.hpp`, `science.linguistics`) | composition for works and scripts |
| A formant synthesiser for created languages | the API's Python (`science.linguistics`) | a sketch of a created language's sound for listening, said to be one; no phonetics is claimed |
| The census's languages; the city's works of art (ELAN's EAF is written by the template; a reader is not built) | the data library | effectful edges |
| Interlinear glossed text, media with anchors, relations on a map, inventories, trees, timelines | the visualization layer's `corpus` | drawings any work may use |
| The work | Glossotheca (provisional name), on the studio host, port 9250 | a project-based studio with views of its own |

## 5. The Example, and What Must Not Be Invented

The example corpus stands in Melbourne's centre. Its works of art are the City of Melbourne's open data (if they can be fetched under
their licence), its languages at home the ABS Census (2021, and 2011 and 2016 where the time series can be read). Its people,
utterances and signs are **invented for the example and said to be** in every item (origin `invented`), shown under a layer a reader
switches on, so that no invented attestation is read as the record's. A constructed language is created in the corpus with a daughter
derived by sound changes, its audio synthesised (built: Telari and Lower Telari; a family of six is the domain's check). No content of any Indigenous language is invented; aggregate counts from the Census are
reported as the Census gives them.

## 6. Questions for the Author

1. The domain's name (`linguistics`, as planned), the work's name (Glossotheca), its colour and port.
2. Whether anchors should move to archeion now that its use is shown, and the sampler to morphe and UPGMA to tyche.
3. Whether the corpus's layers (which grades and origins count by default) should be the history domain's, or a corpus's own.
4. Whether place deixis may ever confirm a resolution without a person.
5. Whether consent and protocols should be thesmos's (a community's norms of access) rather than the domain's.
6. Which city and which community, if any, the corpus should serve first, and under whose protocol.
