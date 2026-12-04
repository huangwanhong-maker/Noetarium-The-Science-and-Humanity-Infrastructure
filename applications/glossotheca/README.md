# Glossotheca

Status: **draft** (2026-12-05), proposed by [ADR 0215](../../development/decisions/0215-language-in-place-and-relation.md) and awaiting the user's review; the name, colour and port are provisional. A work of the infrastructure: a project-based studio for a corpus of language in place and relation. A project is a corpus: what people said, signed and wrote, each item at its time and place with its producers, its words and glosses, the materials that hold it (recordings, films, images, transcriptions, linked data), and the relations it attests between people and between people and things; the languages it is in, made ones among them; and what can be read from it about a place's languages and the dynamics of its relations.

It serves **research** (a corpus kept and read in three registers, its relations modelled), **use** (documentation kept with its materials, protocols and consent) and **learning** (a made language whose sounds, words and grammar can be changed and watched at work).

*Caveat.* The studio computes what follows from what a corpus declares. An item attests a relation and never establishes it; a declared language is a model of a language, never the language. The Melbourne template's people, utterances, signs and Telari are **invented** for the example and say so in every part; no content of any Indigenous language is written here.

## 1. Concepts

**An item is a manifestation.** The corpus never holds that a person loves a work of art. It holds that an item, said by that person at a place and an instant, attests that relation: whose stance it is (the holder), on what basis (a self-report, a report of another, an observation, an inference, a generation), at what grade (A, B or C) and over what time. Items that attest the same relation corroborate it; an item that ends or denies it is kept beside them.

**A relation is read, not stored.** Its state at an instant (holds, ended, denied, contested or not read) is read from its attestations up to that instant under a layer of evidence (which grades and which origins count; how long a relation persists by inertia once said to hold), and its standing (established, attested, proposed, contested) from how many items of what grade attest it. The relational state at an instant is the graph of what holds then; the dynamics are the sequence of those graphs.

**A mention is resolved, never assumed.** "This art" is a range of the item's text with its quote. Its referent is named, or proposed by place deixis (the works within reach of where it was said, nearest first) until a person confirms it.

**A material is a holding and an anchor is verified.** Every file is kept by its SHA-256, its descriptor read from its bytes where the format allows (WAV, PNG, JPEG, MP4, UTF-8, Turtle). An item lies in it by an anchor after W3C Web Annotation and Media Fragments (a span of time, a region of an image, both in a film, a range of characters with its quote, a node of an RDF document), checked against the material.

**Access follows protocols and consent.** A protocol says who may see an item (the public, members in roles, keepers), from when, in which months, how precisely a place may be shown and whether it may leave the corpus, with the notices its community gives; a person's consent is given by scope and may be withdrawn. Every reading is a reader's view, the most restrictive deciding.

**A language is declared, and may be new.** Sounds with their features, a spelling, syllable shapes, words with their histories, affixes and a weighted grammar. The studio parses in it, glosses by the Leipzig rules, draws sentences from a seed (each kept with its grammar's digest and seed, so that anyone draws it again), coins words its sounds allow, derives a daughter by sound changes, and joins a family by distance.

## 2. The Page

Five views of its own, beside the studios' map, table, chart and board. A bar of reading stands above every view but the languages: the lowest grade admitted, whether items drawn from a grammar and invented ones count, how long a relation persists by inertia, and a clock with its span.

| View | Shows |
|---|---|
| Corpus | The items, found by their words or translations, kind, language and origin, as the archive's people, anyone or a member of a family reads them; an item opened with its mentions marked in its text, translations, interlinear gloss, the relations it attests with each one's reading, and its materials: a recording's waveform with the item's span, an image with its region, a film with its box, a text with its range highlighted, a Turtle document as written |
| Atlas | The corpus where it stands, on its own plane: the census's share of a language at home by SA1 beneath, the works as they stand by the clock's date, persons at home, items by a glyph for their origin, and the relations read at the clock's instant as arcs drawn by how they stand; a work, a person, an item, an arc or an SA1 opened at the side |
| Relations | The relations read at the instant as a graph (by place where every entity has one, otherwise agents within and what they relate to without), each arc's state told by its line and in its title; the number holding and contested along the clock's span; a relation chosen, its life: spans, the attestations that decide it, each with its item, grade and whether the layer admits it |
| Languages | A declared language: its consonants and vowels as the IPA charts them, its words and grammar; a sentence parsed into its tree and gloss, or answered with what could have come next; sentences drawn and kept as items; words coined; a daughter derived and kept; the family of the corpus's languages joined by LDND; a language made or changed in a form the engine reads before it is kept |
| Analyses | The languages of the place (Hill numbers, signs on the walls against languages at home by Wilson's interval, where a language is found with Moran's I); a language's vitality as a person declares it (UNESCO's nine factors kept as a profile, EGIDS by its questions); shift between two languages at three censuses (Abrams and Strogatz, said not to be identified, and a path from declared parameters); relational dynamics (a relational event model with inertia, popularity, activity, recency and nearness, judged on held-out events; how long relations last; where they stand) |

Several people may work on one corpus (`--people`): roles, keys, a sealed journal of every change, and what the others did told to each page (the API's studio host, ADR 0120). A change is kept on the corpus's digest last read; one made over another's is refused with the current corpus.

## 3. Plug-ins: Places

A plug-in is a directory under `plugins/` with a `plugin.json` naming its templates and a `template.py` whose `lay_out(name, keep)` returns a corpus, keeping its materials through `keep(bytes, name, media type)`.

- **melbourne:** *Public art and the languages of home.* The City of Melbourne's catalogue of public artworks, fountains and monuments (CC BY 4.0), read as a corpus: each work an entity at its place and date, each artist an agent, each catalogue record an item of the City's that attests who made what (grade A), each transcribed inscription a sign whose language the record does not say. Beside it the 2021 Census's languages used at home by SA1, and the series of 2011, 2016 and 2021 by SA2 (ABS, CC BY 4.0), read by the atlas and the analyses and never written into the corpus as items. On top, a layer every part of which is invented and says so: fourteen residents who visit the works near their homes by a declared relational event model, sayings in six languages (Ana's "I love this art." among them, with a synthesised recording), a quarrel over whether a love ended, a conversation kept for a family in winter, and Telari, a language of signs made for a lane, with a daughter, a sign, a recording, a short film, a transcription in ELAN's form and a description in Turtle.

## 4. Running It

```
python applications/glossotheca/serve.py            # http://127.0.0.1:9250/
python applications/glossotheca/serve.py --people   # several people, with keys
```

The page asks for its recipe at the first start: the linguistics engine built (`science.engines`, into `data/cache/engines/api/linguistics/`, shared with the API's scripts), and the data library's languages of Melbourne fetched (`data/products/languages_of_place.py`: ABS DataPacks G13 and the time series T10 by SA1 and SA2, SA1 boundaries, the City's public art) into `data/cache/products/languages-of-place/`. Projects are kept under `data/cache/glossotheca/projects/`: `corpus.json` (`noetarium.corpus/1`, as the engine wrote it back), `holdings/` by SHA-256 with `holdings.json`, and the project's journal.

The routes, under `/api/projects/<p>/`: `corpus` (GET; PUT with the digest last read), `ask` (an operation of the engine, the project's corpus put in by the server; no operation that reads a file is asked from a page), `holdings` (GET; POST a file, inspected by the engine), `holdings/<sha256>` (with ranges), `export.trig` (a reader's view as TriG, refused where its protocols forbid it), `example` (a template laid out); and without a project, `/api/templates` and `/api/ask` for a language's operations.

## 5. Checks

`node applications/glossotheca/tests/run-tests.mjs` checks the page statically (its modules and elements, the five views, that no view sends the corpus or asks to read a file, that changes are kept on the digest last read, that every class is styled), each plug-in's manifest and Telari's declaration, then runs `tests/check_glossotheca.py` (32 checks, runnable alone): the template laid out with no fault, its holdings served by their digests and in ranges, Ana's love read holding, Chen's denial contested, Ben's love begun and ended, his conversation withheld from the public and shown to his family in winter with its export refused, Telari's motto parsed and every drawn item drawn again from its seed, the relational event model recovering the coefficients the invented visits were drawn with, a stale change refused, and a person's holding inspected. The page was driven in headless Chrome over every view, by day and by night (not in the suite).

## 6. Design

The page is a scriptorium's: vellum (#FAF6F3) and ink, rose madder (#B04A78) only on what is chosen or in the hand, lapis (#3F5FA0) for what is read and anchored, by night an ink-dark ground (#1C1A26); hairlines and serif type. An origin is told by a glyph and a word (● attested, ◐ transcribed, ◇ drawn from a grammar, ☆ invented) as well as a tone; a relation's state by its line and in words; invented items, when admitted, are said to be in the bar of reading. The colours are provisional until the user chooses.
