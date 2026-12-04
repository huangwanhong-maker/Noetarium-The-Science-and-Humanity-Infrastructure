"""Language in place and relation: a generative relational corpus with declared languages (ADR 0215).

The linguistics domain composed in ``api/cpp/science/linguistics.hpp`` and asked through its engine. A corpus
(``noetarium.corpus/1``) holds entities (persons, groups, artificial agents, languages, places, works, buildings, events), items
(what was said, signed, written or drawn from a grammar), materials (recordings, films, images, documents, graphs, by their
SHA-256), attestations of relations (``Ana loves this mural``: an item attests it, never establishes it), protocols and consents.
A declared language (an invented one among them) has phonemes, an orthography, phonotactics, a lexicon with etymologies,
affixes and a weighted grammar; it parses, glosses, generates, coins words and derives daughters by sound changes.

    from science import linguistics as lg
    tel = lg.language("telari", "Telari", inventory="t k m n s l r a e i o u".split(),
                      lexicon=[lg.entry("mi", "PRO", "1SG"), lg.entry("ola", "V", "love"), ...],
                      productions=["S -> PRO V NP @1", "NP -> DET N @1"], syllables=["CV", "V"])
    lg.parse(tel, "Mi ola ne irema.")["bracketed"]
    corpus = lg.corpus("lane", entities=[...], items=[...], attestations=[...])
    lg.graph(corpus, at="2026-12-10")["edges"]
    lg.write_trig(corpus)                       # W3C Web Annotation, OntoLex-Lemon, Ligt, PROV-O, GeoSPARQL beside the corpus's own

Everything the engine answers is computed by the domain; this module builds requests, reads holdings, and makes the small
materials (a WAV of a formant synthesiser, a PNG) the examples need. A language model may propose readings to a work, but
nothing here asks one.
"""

from __future__ import annotations

import hashlib
import math
import struct
import zlib
from pathlib import Path
from typing import Any, Iterable, Sequence

from .engines import ROOT, Engine

ENGINE = Engine(
    "api/linguistics",
    source=ROOT / "api" / "cpp" / "engines" / "linguistics" / "main.cpp",
    env="NOETARIUM_LINGUISTICS_ENGINE",
)

FORMAT = "noetarium.corpus/1"


def build(log=print) -> bool:
    """Compile the engine if stale; True when ready."""
    return ENGINE.build(log=log)


def ask(op: str, **kwargs: Any) -> dict[str, Any]:
    """Send `{op, ...}` to the engine and return its result."""
    if not ENGINE.program.exists():
        build(log=lambda *_: None)
    return ENGINE.ask(op, **kwargs)


# ---- building declarations ------------------------------------------------------------------------------------------------------

def entry(form: str, category: str, gloss: str, id: str | None = None, meaning: str = "", weight: float = 1.0,
          etymology: dict | None = None) -> dict[str, Any]:
    e: dict[str, Any] = {"id": id or form, "form": form, "category": category, "gloss": gloss, "meaning": meaning, "weight": weight}
    if etymology:
        e["etymology"] = etymology
    return e


def affix(id: str, form: str, gloss: str, categories: Sequence[str], position: str = "suffix", slot: int = 0) -> dict[str, Any]:
    return {"id": id, "form": form, "gloss": gloss, "categories": list(categories), "position": position, "slot": slot}


def language(id: str, name: str, inventory: Sequence[Any], lexicon: Sequence[dict], productions: Sequence[Any],
             syllables: Sequence[str] = ("CV", "V"), graphemes: dict[str, Any] | None = None, affixes: Sequence[dict] = (),
             constructed: bool = True, codes: Sequence[str] = (), labels: Sequence[str] = (), source: str = "",
             classes: dict[str, Sequence[str]] | None = None, start: str = "S", fold_case: bool = True) -> dict[str, Any]:
    """A declared language. Phonemes by their IPA symbols (or declared features); with no graphemes each phoneme is spelt by its
    symbol. Productions as 'A -> x y @weight', where x is a phrase, a word class (N, V) or a class with affixes (N+PL)."""
    lang: dict[str, Any] = {"id": id, "name": name, "constructed": constructed, "codes": list(codes), "source": source,
                            "inventory": list(inventory), "lexicon": list(lexicon), "affixes": list(affixes),
                            "phonotactics": {"syllables": list(syllables), "classes": {k: list(v) for k, v in (classes or {}).items()}},
                            "syntax": {"start": start, "productions": list(productions)}, "labels": list(labels)}
    g = graphemes or {p if isinstance(p, str) else p["symbol"]: [p if isinstance(p, str) else p["symbol"]] for p in inventory}
    lang["orthography"] = {"graphemes": [{"grapheme": k, "phonemes": v if isinstance(v, list) else [v]} for k, v in g.items()],
                           "fold_case": fold_case}
    return lang


def when(text: str) -> str:
    """A time as ISO 8601 text: 2026, 2026-12, 2026-12-05T10:00:00Z, or an interval 1890/1910."""
    return text


def place(lat: float, lon: float, radius: float = 0.0) -> dict[str, float]:
    return {"lat": lat, "lon": lon, "radius": radius}


def corpus(id: str, name: str = "", languages: Sequence[dict] = (), materials: Sequence[dict] = (), entities: Sequence[dict] = (),
           items: Sequence[dict] = (), attestations: Sequence[dict] = (), protocols: Sequence[dict] = (),
           consents: Sequence[dict] = (), schema: str = "") -> dict[str, Any]:
    c: dict[str, Any] = {"format": FORMAT, "id": id, "name": name, "languages": list(languages), "materials": list(materials),
                         "entities": list(entities), "items": list(items), "attestations": list(attestations),
                         "protocols": list(protocols), "consents": list(consents)}
    if schema:
        c["schema"] = schema
    return c


# ---- asking ---------------------------------------------------------------------------------------------------------------------

def check_language(lang: dict) -> dict:
    return ask("linguistics.language.check", language=lang)


def read_declaration(text: str) -> dict:
    return ask("linguistics.language.read", declaration=text)


def parse(lang: dict, sentence: str) -> dict:
    return ask("linguistics.language.parse", language=lang, sentence=sentence)


def generate(lang: dict, seed: int = 1, count: int = 1, max_depth: int = 12) -> dict:
    return ask("linguistics.language.generate", language=lang, seed=seed, count=count, max_depth=max_depth)


def coin(lang: dict, count: int = 10, seed: int = 1, min_syllables: int = 1, max_syllables: int = 3) -> dict:
    return ask("linguistics.language.coin", language=lang, count=count, seed=seed, min_syllables=min_syllables, max_syllables=max_syllables)


def derive(lang: dict, rules: Sequence[str], id: str, name: str = "") -> dict:
    return ask("linguistics.language.derive", language=lang, rules=list(rules), id=id, name=name or id)


def family(languages: Sequence[dict], leaves: Sequence[str] = (), distance: str = "ldnd") -> dict:
    return ask("linguistics.language.family", languages=list(languages), leaves=list(leaves), distance=distance)


def check_gloss(gloss: dict, labels: Iterable[str] = ()) -> dict:
    return ask("linguistics.gloss.check", gloss=gloss, labels=list(labels))


def check(c: dict) -> dict:
    return ask("linguistics.corpus.check", corpus=c)


def view(c: dict, reader: dict | None = None, at: Any = 0) -> dict:
    return ask("linguistics.corpus.view", corpus=c, reader=reader or {"id": "anyone"}, at=at)


def graph(c: dict, at: Any, layer: dict | None = None, contested: bool = True) -> dict:
    return ask("linguistics.corpus.graph", corpus=c, at=at, layer=layer or {}, contested=contested)


def relation(c: dict, relation: str, subject: str, object: str, at: Any = None, layer: dict | None = None) -> dict:
    req: dict[str, Any] = {"corpus": c, "relation": relation, "subject": subject, "object": object, "layer": layer or {}}
    if at is not None:
        req["at"] = at
    return ask("linguistics.corpus.relation", **req)


def timeline(c: dict, start: Any, end: Any, steps: int = 24, layer: dict | None = None, relations: Sequence[str] = ()) -> dict:
    return ask("linguistics.corpus.timeline", corpus=c, **{"from": start, "to": end}, steps=steps, layer=layer or {}, relations=list(relations))


def referents(c: dict, item: str, kind: str = "entity", radius: float = 50) -> dict:
    return ask("linguistics.corpus.referents", corpus=c, item=item, kind=kind, radius=radius)


def landscape(c: dict, selection: dict | None = None, compare: dict | None = None, language: str = "", census: dict | None = None,
              resolution: int = 9, order: int = 0) -> dict:
    req: dict[str, Any] = {"corpus": c, "selection": selection or {}, "resolution": resolution, "order": order}
    if compare is not None:
        req["compare"] = compare
    if language:
        req["language"] = language
    if census is not None:
        req["census"] = census
    return ask("linguistics.landscape", **req)


def vitality(profile: dict | None = None, answers: dict | None = None) -> dict:
    return ask("linguistics.vitality", **({"answers": answers} if answers is not None else {"profile": profile or {}}))


def shift_fit(observations: Sequence[tuple[float, float]], fix_a: bool = True, **parameters: float) -> dict:
    return ask("linguistics.shift.fit", observations=[{"t": t, "share": x} for t, x in observations], fix_a=fix_a, parameters=parameters)


def shift_run(times: Sequence[float], x0: float, t0: float = 0.0, **parameters: float) -> dict:
    return ask("linguistics.shift.run", times=list(times), x0=x0, t0=t0, parameters=parameters)


def model(c: dict, statistics: Sequence[str] = ("inertia", "popularity"), relations: Sequence[str] = (), one_mode: bool = False,
          train_share: float = 1.0, nearness: bool = False, layer: dict | None = None) -> dict:
    return ask("linguistics.dynamics.model", corpus=c, statistics=list(statistics), relations=list(relations), one_mode=one_mode,
               train_share=train_share, nearness=nearness, layer=layer or {})


def lives(c: dict, record_end: Any, relations: Sequence[str] = (), layer: dict | None = None) -> dict:
    return ask("linguistics.dynamics.lives", corpus=c, record_end=record_end, relations=list(relations), layer=layer or {})


def field(c: dict, at: Any, resolution: int = 9, relations: Sequence[str] = (), layer: dict | None = None) -> dict:
    return ask("linguistics.dynamics.field", corpus=c, at=at, resolution=resolution, relations=list(relations), layer=layer or {})


def write_trig(c: dict, reader: dict | None = None, at: Any = 0, readings: Sequence[Any] = (), layer: dict | None = None) -> dict:
    req: dict[str, Any] = {"corpus": c, "readings": list(readings), "layer": layer or {}}
    if reader is not None:
        req["reader"] = reader
        req["at"] = at
    return ask("linguistics.linked.write", **req)


def read_trig(text: str) -> dict:
    return ask("linguistics.linked.read", text=text)


def inspect(path: str | Path, material: dict | None = None, media_type: str = "") -> dict:
    return ask("linguistics.material.inspect", path=str(Path(path).resolve()), material=material or {}, media_type=media_type)


# ---- holdings -------------------------------------------------------------------------------------------------------------------

def sha256(path: str | Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def material(id: str, path: str | Path, media_type: str, title: str = "", licence: str = "", made_how: str = "",
             made_by: str = "", made_when: str = "", protocol: str = "", derived_from: str = "") -> dict[str, Any]:
    """A material described from its file by the engine (its digest and what its bytes say)."""
    got = inspect(path, media_type=media_type)
    return {"id": id, "sha256": got["sha256"], "media_type": media_type, "title": title, "licence": licence, "made_how": made_how,
            "made_by": made_by, "made_when": made_when, "protocol": protocol, "derived_from": derived_from,
            "descriptor": got["descriptor"]}


# ---- small materials for examples -----------------------------------------------------------------------------------------------

# Formant frequencies (F1, F2, F3 in Hz) of a few vowels, after Peterson and Barney (1952, Control methods used in a study of the
# vowels, JASA 24, 175–184), men's averages, rounded; used only to make example recordings audible, not as data.
VOWELS = {"i": (270, 2290, 3010), "e": (530, 1840, 2480), "a": (730, 1090, 2440), "o": (570, 840, 2410), "u": (300, 870, 2240)}


def synthesise(phonemes: Sequence[str], path: str | Path, rate: int = 16000, vowel_s: float = 0.16, consonant_s: float = 0.06,
               pitch: float = 120.0) -> dict[str, Any]:
    """A crude formant synthesiser (a glottal pulse train through three resonators, Klatt 1980's cascade form simplified) that
    writes a 16-bit mono WAV: vowels voiced at their formants, consonants as short bursts of shaped noise. It makes a declared
    language's generated sentence audible in an example; it is not a model of speech. Returns the segments' times."""
    import random
    rng = random.Random(len(phonemes) * 7919 + sum(map(ord, "".join(phonemes))))
    samples: list[float] = []
    segments = []

    def resonate(x: list[float], f: float, bw: float) -> list[float]:
        r = math.exp(-math.pi * bw / rate)
        c2, c3 = 2 * r * math.cos(2 * math.pi * f / rate), -r * r
        a = 1 - c2 - c3
        y1 = y2 = 0.0
        out = []
        for v in x:
            y = a * v + c2 * y1 + c3 * y2
            out.append(y)
            y2, y1 = y1, y
        return out

    for p in phonemes:
        t0 = len(samples) / rate
        if p in VOWELS:
            n = int(vowel_s * rate)
            period = int(rate / pitch)
            src = [1.0 if i % period == 0 else 0.0 for i in range(n)]
            y = src
            for f, bw in zip(VOWELS[p], (90, 110, 170)):
                y = resonate(y, f, bw)
            env = [math.sin(math.pi * i / n) ** 0.5 for i in range(n)]
            samples += [v * e for v, e in zip(y, env)]
        elif p == " ":
            samples += [0.0] * int(0.08 * rate)
        else:
            n = int(consonant_s * rate)
            noise = [rng.uniform(-1, 1) for _ in range(n)]
            centre = 2500 + 150 * (sum(map(ord, p)) % 12)
            y = resonate(noise, centre, 900)
            samples += [0.25 * v * math.sin(math.pi * i / n) for i, v in enumerate(y)]
        segments.append({"phoneme": p, "t0": round(t0, 4), "t1": round(len(samples) / rate, 4)})
    peak = max(1e-9, max(abs(v) for v in samples))
    data = b"".join(struct.pack("<h", int(32767 * 0.8 * v / peak)) for v in samples)
    with open(path, "wb") as f:
        f.write(b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVE")
        f.write(b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, rate, rate * 2, 2, 16))
        f.write(b"data" + struct.pack("<I", len(data)) + data)
    return {"path": str(path), "seconds": len(samples) / rate, "segments": segments}


def png(path: str | Path, width: int, height: int, pixel) -> str:
    """A PNG of RGB pixels given by pixel(x, y) -> (r, g, b), written with the standard library alone."""
    rows = b"".join(b"\x00" + bytes(c for x in range(width) for c in pixel(x, y)) for y in range(height))

    def chunk(kind: bytes, body: bytes) -> bytes:
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))
    return str(path)
