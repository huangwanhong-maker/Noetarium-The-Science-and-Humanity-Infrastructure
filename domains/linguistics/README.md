# Linguistics

*Status: draft (2026-12-05), proposed by [ADR 0215](../../development/decisions/0215-language-in-place-and-relation.md) and awaiting the user's review.* The domain of language: the languages people speak, sign and write, and the ones they make; what they said, where, when and to whom; and what their words attest of how they stand to one another and to things. It is a field at height 0, on the foundations alone, C++ from the start. Its first work is Glossotheca (`applications/glossotheca`), a studio for a corpus of language in place and relation.

## 1. Purpose

The domain was founded at the user's request of 2026-12-05 for the preservation and analysis of language in urban science: "a generative relational meta multimodal corpus", in which a new language may be made; each item with its place, its time and the relations it attests ("I love this art." keeps the relation between the speaker and that work); materials of any medium (recordings, films, images, RDF documents); and the relations' dynamics modelled and drawn on a map.

It reads a corpus in the three registers of the user's Generative Relational framework, as the law domain's schema of facts and thesmos's taxonomy do:

- **manifest:** an item (an utterance, a sign, a text, a conversation) and the materials that carry it, each held by its SHA-256;
- **relational:** the relations an item attests, with who holds them, on what basis, at what grade and over what time;
- **ontological:** the persons, groups, languages, places and works the items speak of, referred to and never established.

A relation's state at an instant (holds, ended, denied, contested, none) and its standing (established, attested, proposed, contested) are read from its attestations under a declared layer of evidence, never stored. A declared language is a model of a language: a documenter's account of a living one, with its sources, or a maker's whole definition of a new one; both are read by the same functions.

Its theory note, [theory/language-in-place-and-relation.md](theory/language-in-place-and-relation.md), states the definitions and proves what the code relies on.

## 2. Modules

| Module | Holds | Status |
|---|---|---|
| `core` | Faults named as kategoria's problems; times after ISO 8601 (instants and intervals with their precision, into seconds of UTC); places on WGS 84 with an uncertainty; great-circle distance; H3 cells (physis) | draft: 23 checks |
| `materials` | Holdings by SHA-256 (archeion) with media type, rights and making; descriptors read from the bytes (WAV, PNG, JPEG, MP4's movie and track headers, UTF-8, Turtle and N-Triples by symploke) and compared with what was declared; anchors after W3C Web Annotation and Media Fragments (the whole, `t=`, `xywh=`, both, character ranges with their quote, a node of an RDF document), verified against the descriptor and the bytes | draft: 36 checks |
| `glossing` | Interlinear glossed text held to the Leipzig Glossing Rules (words and glosses aligned, morphemes and glosses aligned within a word, the standard abbreviations, a translation said to be put together from the glosses) | draft: 17 checks |
| `languages` | Declared languages: phonemes with their features (an IPA table for the common symbols, a new symbol declared with its own), an orthography read by longest match, syllable templates, a lexicon with etymologies, affixes with Leipzig labels, a weighted context-free syntax; parsing to a tree and a gloss or to what could have come next; drawing sentences from a seed, each carrying the grammar's digest; coining words the phonotactics allow; daughters derived by ordered sound changes, every inherited word keeping the rules that made it; families joined by LDN and LDND (Wichmann et al. 2010) and UPGMA | draft: 74 checks |
| `corpus` | The corpus `noetarium.corpus/1`: entities, items (producers, addressees, times, places, languages, mentions with their quotes, translations, glosses, anchors, origin), attestations (relation, subject, object, holder, basis, grade, change, valid time), materials, protocols, consents and declared languages; ids unique corpus-wide; its schema as a kategoria ontology in three registers, the corpus a record held to it; relations read at an instant under a layer, valid times half-open so that what ends at an instant no longer holds there, the latest evidence persisting by inertia within a horizon from its end (an instant at that end deciding over a period closing there); spans, standing (denied where all strong evidence is against) and the graph at an instant; mentions resolved by name, person, address or place deixis, the last a proposal with its distance | draft: 60 checks |
| `protocols` | Access by protocol and consent: an audience (the public, members in roles, keepers), embargoes, seasons, places shown exactly, as an H3 cell or not at all, export, notices (Local Contexts' labels among them, as their community applies them); consent by scope, withdrawn at a time; a reader's view at an instant, the most restrictive deciding, a keeper's view containing a member's containing the public's; a declared language withheld with the entity of its id | draft: 24 checks |
| `landscape` | The languages of a place: items of chosen kinds counted by language within a region and an interval, a sign in two languages once for each (Backhaus 2007), a sign whose language no record says counted as undetermined; Hill numbers observed and estimated with coverage (tyche's classes), the undetermined left out; each language's share of signs with Wilson's interval against its share at home in a census, read as over- or under-visible, and only bounded where signs do not say their language (a census share within the bound read undetermined); where a language is found on H3's grid, with Moran's I by permutation | draft: 27 checks |
| `vitality` | UNESCO's nine factors (2003) kept as a profile and never summed, its weakest named; the Expanded Graded Intergenerational Disruption Scale (Lewis and Simons 2010) by its tree of questions | draft: 23 checks |
| `shift` | Abrams and Strogatz's model (2003): its fixed points and their stability, a path from declared parameters, and its fit to shares over time, which says when the observations cannot identify its parameters and when they turn, which no path of the model does; declared terms kept through the fit | draft: 19 checks |
| `dynamics` | Relational events read from attestations and fitted by nomos's `relational` (Butts 2008), with the nearness of subject to object as a covariate, judged on held-out events; the trajectory of the relational state; lives of relations (Kaplan and Meier, those still holding censored); where relations stand on H3's grid; a life a run of holding and contested spells | draft: 14 checks |
| `linked` | The corpus as RDF on symploke (its own vocabulary written and read back exactly, compared up to blank nodes; W3C Web Annotation, PROV, Dublin Core, schema.org and OntoLex-Lemon written beside it for others); a reader's view exported only where its protocols allow | draft: 31 checks |
| `phonetics` | Acoustic phonetics: O'Shaughnessy Mel scale & exact inverse, Zwicker–Terhardt (1980) Bark critical-band scale, uniform vocal-tract quarter-wave formants $F_k = (2k-1)c/(4L)$, Fant (1960) source–filter resonator, and Vowel Space Area triangle in $(F_1, F_2)$ ([ADR 0293](../../development/decisions/0293-market-competition-and-acoustic-phonetics-wave10.md)) | draft |
| `variation` | Variables and their variants across speakers, places and time | planned |
| `contact` | Borrowing, code-switching and mixed languages read from a corpus | planned |
| `documentation` | Readers and writers of documentation formats beyond ELAN (Toolbox, FLEx, TEI) | planned |

## 3. Checks

`node domains/linguistics/tests/run-tests.mjs` builds and runs 348 checks in 11 programs, among them:

- times after ISO 8601 against counts by hand (a leap day, a month's and a year's length, an interval), refusals named, and instants written and read back over four centuries;
- descriptors read from bytes the checks make (a WAV of 22,050 frames at 11,025 Hz, a PNG and a JPEG of 640 × 360, an MP4 whose movie lasts 2.5 s), fixity refused when one byte changes, declared fields compared with those read, and anchors refused for every reason named;
- the Leipzig rules' faults named word by word;
- a made language parsing its sentences with the probability of their productions worked by hand, refusing one with the word classes that could follow, drawing the same sentence from the same seed, every one of 300 drawn sentences parsing back to its own tree; a family of six derived by declared sound changes, its LDN distances giving back its two branches by UPGMA and agreeing with the number of changes between its languages by an exact Mantel test;
- "this art" resolved by place to the works within reach of where it was said, nearest first;
- a relation's state at instants worked by hand: attested to hold, persisting by inertia within the horizon, ended by a report, begun again, contested where two attestations disagree, silent before anything is said, a denial for three months nested in an affirmation for the year outlasted by it, a relation ended at midnight no longer holding at midnight, an ending instant at a period's close deciding; its standing by the grades and origins of its items; a generated item drawn again from its grammar and seed, and refused once either changes;
- a revision of the schema admitted by kategoria and the corpus carried along it, what it drops said;
- on 400 random corpora and pairs of readers, a view never showing less to a reader holding more roles or keepership;
- the corpus written as TriG and read back exactly, isomorphic up to blank nodes; an attested relation written only as a reified statement, never as the triple;
- signs whose language no record says leaving every language's visibility undetermined rather than low, a language above its census share whatever they bear, and one below it only past the bound with all of them;
- Abrams and Strogatz fitted back from its own path, three observations said not to identify three parameters, and shares that rise and fall said to lie outside the model;
- relational events drawn from known coefficients, written into a corpus and recovered within three standard errors, held-out events ranked far better than at random; Kaplan and Meier's survival of three lives worked by hand.

## 4. Dependencies

The foundations alone: calx (`verification`, `linalg`, `solvers`), morphe (grammars, canonical forms), physis (H3), tyche (`classes`, `spatial`, `probability`), peira (`survival`), nomos (`relational`), apodeixis, kategoria (`ontologies`), archeion (`fixity`), symploke. No domain. Anchors, the drawing of derivations from a weighted grammar and UPGMA are general and are kept here for now (ADR 0215 §6): anchors belong in archeion, derivations in morphe's `formal`, UPGMA in tyche's `multivariate`; each moves when that library is free of other work.

## 5. References

Abrams and Strogatz (2003), *Nature* 424, 900; Anderson and Christen (2013), *Museum Anthropology Review* 7, 105–126; Backhaus (2007), *Linguistic Landscapes*; Bird and Simons (2003), *Language* 79, 557–582; Butts (2008), *Sociological Methodology* 38, 155–200; Carroll et al. (2020), *Data Science Journal* 19, 43; Chao and Jost (2012); Comrie, Haspelmath and Bickel (2008/2015), *The Leipzig Glossing Rules*; Himmelmann (1998), *Linguistics* 36, 161–195; International Phonetic Association (2015); Landry and Bourhis (1997), *Journal of Language and Social Psychology* 16, 23–49; Lewis and Simons (2010), *Revue Roumaine de Linguistique* 55, 103–120; UNESCO Ad Hoc Expert Group on Endangered Languages (2003); W3C (2012), *Media Fragments URI 1.0*; W3C (2017), *Web Annotation Data Model*; Wichmann et al. (2010), *Folia Linguistica* 44, 1. The survey `research/literature/reports/Corpora of language in place and relation.md` places the domain among the corpora and tools that exist.

## 6. Open Questions

- The domain's name, and whether computational linguistics (the README's §4.6, tier 1) is this domain or a module of it.
- Whether consent and protocols should be thesmos's (a community's norms of access) rather than the domain's.
- Whether place deixis may ever confirm a mention's referent without a person.
- Which city and which community the corpus should serve first, and under whose protocol. No content of any Indigenous language is written by the domain or its examples.
