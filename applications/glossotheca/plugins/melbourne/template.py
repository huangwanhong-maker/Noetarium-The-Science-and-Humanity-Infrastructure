"""Melbourne's public art and the languages of home, laid out as a corpus (ADR 0215).

Two layers, kept apart by what every item, entity and attestation says of itself.

The real layer is the City of Melbourne's catalogue of public artworks, fountains and monuments, and of outdoor artworks (CC BY 4.0,
read by data/products/languages_of_place.py). Each artwork is an entity at its place and of its date; each artist, as the City
names them, an agent (the City does not say whether a name is a person's or a group's); each catalogue record an item of the City's,
its title a mention of the work, attesting that the artist made it at the date the City gives (grade A: a structured source); each
inscription the City transcribed a sign, transcribed, whose language the record does not say (und). Nothing of the real layer is
written that the City's record does not say.

The invented layer is every other thing, and each part of it says it is invented: fourteen residents (invented persons with invented
homes in real SA1s), what they told an invented intake (the language they use at home, where they live), the visits they make to
the artworks near the lane by a declared process (a resident goes back to what they have visited, and to what is near home: the
process is written below, so that a relational event model fitted to the record can be held to it), what they say of the works
in six languages, a quarrel that leaves one relation contested, a conversation kept for a family in winter, and Telari, a language
of signs one resident made: its motto, its sentences drawn from its grammar by the domain's sampler with their seeds and the
grammar's digest, a synthesised recording of the motto, the lane's sign in Telari and English as an image and in a short film, a
transcription of the recording, and a Turtle description of the sign. A layer that admits no invented or generated items reads the
City's record alone.
"""

from __future__ import annotations

import io
import json
import math
import random
import subprocess
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import linguistics as lg  # noqa: E402

PRODUCT = ROOT / "data" / "cache" / "products" / "languages-of-place" / "melbourne.json"
LANE = (-37.81637, 144.96925)        # Hosier Lane, Melbourne: where the invented lane's story is told
INVENTED = "invented for Glossotheca's example"
SEED = 20261205


def km(a: tuple[float, float], b: tuple[float, float]) -> float:
    (la1, lo1), (la2, lo2) = a, b
    p1, p2 = math.radians(la1), math.radians(la2)
    h = math.sin((p2 - p1) / 2) ** 2 + math.cos(p1) * math.cos(p2) * math.sin(math.radians(lo2 - lo1) / 2) ** 2
    return 2 * 6371.0088 * math.asin(math.sqrt(h))


def date_of(text: str):
    """The City's date as an ISO time and a note: 1937 → 1937; 1977-79 → 1977/1979; c1935 or c. 2000 → the year, said to be
    approximate; unknown or none → nothing."""
    t = (text or "").strip()
    if not t or t.lower().startswith(("unknown", "various", "n/a")):
        return None, "the City gives no date"
    circa = t.lower().startswith("c")
    digits = "".join(ch if ch.isdigit() or ch in "-–/" else " " for ch in t).split()
    if not digits:
        return None, f"the City's date {t!r} does not read as a year"
    first = digits[0].replace("–", "-")
    if "-" in first or "/" in first:
        a, _, b = first.replace("/", "-").partition("-")
        if len(a) == 4 and b:
            b = a[: 4 - len(b)] + b if len(b) < 4 else b
            if b >= a:
                return f"{a}/{b}", f"the City's date {t!r}" + (", approximate" if circa else "")
        first = a
    if len(first) == 4:
        return first, f"the City's date {t!r}" + (", approximate" if circa else "")
    return None, f"the City's date {t!r} does not read as a year"


def slug(text: str) -> str:
    s = "".join(ch.lower() if ch.isalnum() else "-" for ch in text)
    while "--" in s:
        s = s.replace("--", "-")
    return s.strip("-")[:48] or "unnamed"


def iso(t: datetime) -> str:
    return t.strftime("%Y-%m-%dT%H:%M:%SZ")


def mention(text: str, quote: str, entity: str, mid: str, basis: str, grade: str = "A", by: str = "") -> dict:
    begin = text.index(quote)
    return {"id": mid, "begin": begin, "end": begin + len(quote), "quote": quote, "entity": entity, "basis": basis, "grade": grade, "by": by}


# ---- the real layer -------------------------------------------------------------------------------------------------------------


def real_layer(product: dict) -> tuple[list, list, list, list]:
    entities: list[dict] = [
        {"id": "city-of-melbourne", "kind": "group", "name": "City of Melbourne", "identifiers": ["https://data.melbourne.vic.gov.au/"],
         "note": "the publisher of the catalogue of public artworks (CC BY 4.0)"},
        {"id": "en", "kind": "language", "name": "English", "axes": {"status": "living"}, "identifiers": ["iso639-3:eng", "census:English only"]},
        {"id": "und", "kind": "language", "name": "Undetermined", "identifiers": ["iso639-2:und"],
         "note": "the language of a text whose record does not say it (ISO 639-2's und)"},
    ]
    items: list[dict] = []
    attestations: list[dict] = []
    artists: dict[str, str] = {}
    works: list[dict] = []
    for k, a in enumerate(product["artworks"]):
        wid = f"art-{k + 1:03d}"
        when, said = date_of(a["date"])
        e = {"id": wid, "kind": "artwork", "name": a["title"] or f"Untitled ({a['source']})", "place": lg.place(a["lat"], a["lon"], 5.0),
             "identifiers": [f"melbourne-public-art:{a['id']}"], "note": "; ".join(x for x in [a["structure"], a["address"], said] if x)}
        if when:
            e["when"] = when
        entities.append(e)
        works.append({"id": wid, "lat": a["lat"], "lon": a["lon"], "title": e["name"], "when": when})
        title = e["name"]
        text = title if not a["description"] else f"{title}\n{a['description']}"
        rid = f"rec-{k + 1:03d}"
        items.append({"id": rid, "kind": "text", "languages": ["en"], "text": text, "producers": [{"entity": "city-of-melbourne", "role": "publisher"}],
                      "place": lg.place(a["lat"], a["lon"], 5.0), "origin": "attested",
                      "mentions": [mention(text, title, wid, "m-title", "the record's title names the work", "A", "city-of-melbourne")],
                      "note": f"the City's catalogue record ({a['source']}), its title then its description; when the City wrote it is not recorded"})
        name = (a["artist"] or "").strip()
        if name and name.lower() not in ("unknown", "artist unknown", "n/a"):
            aid = artists.setdefault(name, f"artist-{slug(name)}")
            if when:
                attestations.append({"id": f"made-{k + 1:03d}", "relation": "made", "subject": aid, "object": wid, "holder": "city-of-melbourne",
                                     "basis": "report", "item": rid, "valid": when, "grade": "A", "note": said})
        if a["inscription"]:
            items.append({"id": f"ins-{k + 1:03d}", "kind": "sign", "languages": ["und"], "text": a["inscription"], "place": lg.place(a["lat"], a["lon"], 5.0),
                          "origin": "transcribed", "note": "the inscription as the City transcribed it; its language is not recorded (its letters are Latin)"})
    taken: set[str] = set()
    for name, aid in sorted(artists.items(), key=lambda kv: kv[1]):
        if aid in taken:
            continue
        taken.add(aid)
        entities.append({"id": aid, "kind": "agent", "name": name, "note": "an artist as the City's catalogue names them; whether a person or a group is not said"})
    return entities, items, attestations, works


# ---- the invented layer ---------------------------------------------------------------------------------------------------------

RESIDENTS = [
    # id, name, the language they use at home (an entity id), their words of intake in that language and in English
    ("ana", "Ana", "en"), ("ben", "Ben", "en"), ("chen", "Chen Wei", "cmn"), ("linh", "Linh", "vi"), ("giulia", "Giulia", "it"),
    ("eleni", "Eleni", "el"), ("kai", "Kai", "yue"), ("mei", "Mei", "cmn"), ("sam", "Sam", "en"), ("priya", "Priya", "en"),
    ("tom", "Tom", "en"), ("zara", "Zara", "en"), ("omar", "Omar", "en"), ("hana", "Hana", "en"),
]
LANGUAGES = {
    "cmn": ("Mandarin Chinese", "iso639-3:cmn", "census:Chinese languages: Mandarin"),
    "yue": ("Cantonese", "iso639-3:yue", "census:Chinese languages: Cantonese"),
    "vi": ("Vietnamese", "iso639-3:vie", "census:Vietnamese"),
    "it": ("Italian", "iso639-3:ita", "census:Italian"),
    "el": ("Greek", "iso639-3:ell", "census:Greek"),
}
# What each says of a work near the lane: (resident, language, words, an English translation, relation, change, intensity).
# Written for the example; each is an invented utterance and says so.
SAYINGS = [
    ("ana", "en", "I love this art.", None, "loves", "holds", 0.9),
    ("chen", "cmn", "我很喜欢这件艺术作品。", "I really like this artwork.", "likes", "holds", 0.7),
    ("linh", "vi", "Tôi rất thích tác phẩm này.", "I really like this work.", "likes", "holds", 0.7),
    ("giulia", "it", "Mi piaceva quando l'hanno messa, ma ora questa scultura non mi piace più.", "I liked it when they put it up, but now I don't like this sculpture any more.", "likes", "ends", None),
    ("eleni", "el", "Θυμάμαι την ημέρα που την έστησαν.", "I remember the day they put it up.", "remembers", "holds", None),
    ("kai", "yue", "我好鍾意呢件藝術品。", "I really like this piece of art.", "likes", "holds", 0.8),
    ("sam", "en", "Honestly, I can't stand that thing.", None, "dislikes", "holds", 0.6),
    ("mei", "cmn", "每次路过这件作品，我都会看一看。", "Every time I pass this work, I look at it.", "likes", "holds", 0.5),
]


def nearest(works: list[dict], point: tuple[float, float], n: int) -> list[dict]:
    return sorted(works, key=lambda w: km(point, (w["lat"], w["lon"])))[:n]


def invented_layer(product: dict, works: list[dict], telari: dict, keep, notes: list[str]) -> tuple[list, list, list, list, list, list, list]:
    rng = random.Random(SEED)
    entities: list[dict] = []
    items: list[dict] = []
    attestations: list[dict] = []
    materials: list[dict] = []
    protocols = [{"id": "open", "name": "Open: anyone may read, map and export it"},
                 {"id": "family-winter", "name": "Ben's family, in winter (declared by the speaker; invented)", "audience": "members", "roles": ["family"],
                  "months": [6, 7, 8], "place": "cell:8", "exportable": False, "notices": ["Family only, at the speaker's word"]}]
    consents = []
    for code, (name, iso_code, census) in LANGUAGES.items():
        entities.append({"id": code, "kind": "language", "name": name, "axes": {"status": "living"}, "identifiers": [iso_code, census]})
    entities.append({"id": "telari", "kind": "language", "name": "Telari", "language": "telari", "axes": {"status": "constructed"},
                     "note": f"a constructed language, {INVENTED}: said to have been made by Hana in 2025 as a language of signs for the lane"})
    entities.append({"id": "pcfg-sampler", "kind": "artificial_agent", "name": "Telari's grammar, sampled",
                     "note": "the linguistics domain's sampler of a weighted grammar (ADR 0215): a sentence drawn from a seed, with the grammar's digest"})
    entities.append({"id": "lane-group", "kind": "group", "name": "The lane's residents (invented)", "note": INVENTED})

    # Homes: SA1s within 2.5 km of the lane, chosen by a seeded draw; each resident lives at its centroid, said with a radius of 200 m.
    near = [s for s in product["sa1s"] if km(LANE, (s["lat"], s["lon"])) < 2.5 and s["persons"] > 100]
    homes = rng.sample(near, len(RESIDENTS))
    start = datetime(2025, 1, 6, tzinfo=timezone.utc)
    for (rid, name, lang), home in zip(RESIDENTS, homes):
        pid = f"sa1-{home['code']}"
        if not any(e["id"] == pid for e in entities):
            entities.append({"id": pid, "kind": "place", "name": f"SA1 {home['code']} ({home['sa2_name']})", "place": lg.place(home["lat"], home["lon"], 200.0),
                             "identifiers": [f"asgs2021:sa1:{home['code']}"], "note": "a real SA1 of the 2021 Census; that an invented resident lives there is invented"})
        entities.append({"id": rid, "kind": "person", "name": name, "place": lg.place(home["lat"], home["lon"], 200.0), "note": f"a person {INVENTED}; their home at an SA1's centroid"})
        words = f"At home I mostly speak {next((e['name'] for e in entities if e['id'] == lang), 'English')}, and I live near {home['sa2_name']}."
        iid = f"intake-{rid}"
        given = start - timedelta(days=rng.randint(1, 4))
        items.append({"id": iid, "kind": "conversation", "languages": ["en"], "text": words, "producers": [{"entity": rid, "role": "speaker"}, {"entity": "lane-group", "role": "interviewer"}],
                      "when": iso(given), "origin": "invented", "protocol": "open",
                      "mentions": [mention(words, home["sa2_name"], pid, "m-home", "the place named, resolved to the SA1 of the home", "B", "lane-group")],
                      "note": f"an intake {INVENTED}"})
        attestations.append({"id": f"speaks-{rid}", "relation": "speaks", "subject": rid, "object": lang, "holder": rid, "basis": "self-report", "item": iid})
        attestations.append({"id": f"lives-{rid}", "relation": "lives_in", "subject": rid, "object": pid, "holder": rid, "basis": "self-report", "item": iid, "mentions": ["m-home"]})
        attestations.append({"id": f"member-{rid}", "relation": "member_of", "subject": rid, "object": "lane-group", "holder": "lane-group", "basis": "report", "item": iid})
        consents.append({"id": f"consent-{rid}", "person": rid, "scopes": ["archive", "research", "public", "map"], "given": iso(given)[:10],
                         "note": f"a consent {INVENTED}"})

    # Visits by a declared process: 640 events at times drawn uniformly from January 2025 to November 2026 among the 60 works nearest the lane; at each, a pair of a
    # resident and a work is drawn with odds exp(1.0 · log(1 + the resident's past visits to it) + 1.5 · nearness), nearness = −log(1 + d / 1 km)
    # from the resident's home: Butts's relational event model, with the inertia and nearness the domain's model fits, so that what it finds
    # can be held to what made the record. (A process that draws the resident first and then the work is another model; fitted by this one,
    # its nearness is not recovered: the experiment of ADR 0215 shows both.)
    pool = nearest(works, LANE, 60)
    homes_of = {rid: (h["lat"], h["lon"]) for (rid, _, _), h in zip(RESIDENTS, homes)}
    count: dict[tuple[str, str], int] = {}
    span = (datetime(2026, 11, 30, tzinfo=timezone.utc) - start).total_seconds()
    times = sorted(start + timedelta(seconds=rng.uniform(0, span)) for _ in range(640))
    for k, t in enumerate(times):
        pairs = [(r[0], w) for r in RESIDENTS for w in pool]
        weights = [math.exp(1.0 * math.log1p(count.get((r, w["id"]), 0)) - 1.5 * math.log1p(km(homes_of[r], (w["lat"], w["lon"])))) for r, w in pairs]
        rid, w = rng.choices(pairs, weights=weights)[0]
        count[(rid, w["id"])] = count.get((rid, w["id"]), 0) + 1
        words = f"Walked past {w['title']} again." if count[(rid, w["id"])] > 1 else f"Stopped at {w['title']}."
        iid = f"visit-{k + 1:04d}"
        items.append({"id": iid, "kind": "text", "languages": ["en"], "text": words, "producers": [{"entity": rid, "role": "writer"}], "when": iso(t),
                      "place": lg.place(w["lat"], w["lon"], 10.0), "origin": "invented", "protocol": "open",
                      "mentions": [mention(words, w["title"], w["id"], "m-work", "the work named", "A", rid)], "note": f"a diary entry {INVENTED}, drawn by the declared process"})
        attestations.append({"id": f"att-visit-{k + 1:04d}", "relation": "visits", "subject": rid, "object": w["id"], "holder": rid, "basis": "self-report", "item": iid, "mentions": ["m-work"]})
    notes.append(f"640 visits drawn by the declared relational event model (inertia 1.0, nearness 1.5) among 14 residents and the 60 works nearest the lane, seed {SEED}")
    end = times[-1]

    # What they say of works near the lane, each at the work.
    close = nearest(works, LANE, 12)
    for k, (rid, lang, words, english, relation, change, intensity) in enumerate(SAYINGS):
        w = close[k % len(close)]
        when = start + timedelta(days=60 + 70 * k, hours=rng.randint(9, 18))
        iid = f"say-{rid}"
        quote = {"en": "this art" if "this art" in words else "that thing", "cmn": "这件艺术作品" if "艺术" in words else "这件作品", "vi": "tác phẩm này", "it": "questa scultura",
                 "el": "την έστησαν", "yue": "呢件藝術品"}[lang]
        item = {"id": iid, "kind": "utterance", "languages": [lang], "text": words, "producers": [{"entity": rid, "role": "speaker"}], "when": iso(when),
                "place": lg.place(w["lat"], w["lon"], 8.0), "origin": "invented", "protocol": "open",
                "mentions": [mention(words, quote, w["id"], "m1", "deixis: said standing at the work", "A", rid)], "note": f"an utterance {INVENTED}"}
        if english:
            item["translations"] = {"en": english}
        items.append(item)
        att = {"id": f"att-{rid}", "relation": relation, "subject": rid, "object": w["id"], "holder": rid, "basis": "self-report", "item": iid, "mentions": ["m1"], "change": change}
        if intensity is not None:
            att["intensity"] = intensity
        if change == "ends":
            att["valid"] = iso(when)[:7]
            attestations.append({"id": f"att-{rid}-began", "relation": relation, "subject": rid, "object": w["id"], "holder": rid, "basis": "self-report", "item": iid,
                                 "change": "begins", "valid": w["when"] or "2019",
                                 "note": "she liked it from when it was put up: the year is the City's date for the work" if w["when"] else "she liked it from when it was put up; the City gives no date, and 2019 is a declared guess"})
        attestations.append(att)
    ana_work = close[0]

    # Ana's recording of "I love this art.", synthesised, and the words anchored in it.
    tmp = Path(tempfile.mkdtemp(prefix="glossotheca-"))
    wav = lg.synthesise(list("ai lo diis a"), tmp / "ana.wav")
    held = keep((tmp / "ana.wav").read_bytes(), "ana-i-love-this-art.wav", "audio/wav")
    materials.append({"id": "rec-ana", "sha256": held["sha256"], "media_type": "audio/wav", "title": "Ana: “I love this art.” (synthesised, invented)", "licence": "CC0-1.0",
                      "made_how": "generated", "made_by": "glossotheca", "made_when": "2026-12-05", "protocol": "open", "descriptor": held["descriptor"]})
    for it in items:
        if it["id"] == "say-ana":
            it["anchors"] = [{"material": "rec-ana", "fragment": f"t=0,{wav['seconds']:.3f}"}]

    # A quarrel: Chen says Ana no longer loves the work, Ana says she does; the relation is contested over the months that meet.
    q = start + timedelta(days=480)
    words = "Ana hasn't loved that art since March, she told me so."
    items.append({"id": "say-chen-of-ana", "kind": "utterance", "languages": ["en"], "text": words, "producers": [{"entity": "chen", "role": "speaker"}],
                  "when": iso(q), "place": lg.place(ana_work["lat"], ana_work["lon"], 8.0), "origin": "invented", "protocol": "open",
                  "mentions": [mention(words, "Ana", "ana", "m-ana", "the name", "A", "chen"), mention(words, "that art", ana_work["id"], "m-art", "deixis", "B", "chen")],
                  "note": f"a report {INVENTED}"})
    attestations.append({"id": "att-chen-denies", "relation": "loves", "subject": "ana", "object": ana_work["id"], "holder": "chen", "basis": "report", "item": "say-chen-of-ana",
                         "change": "denies", "valid": "2026-03/2026-05", "mentions": ["m-ana", "m-art"]})
    words = "I've loved it all this year. Chen got that wrong."
    items.append({"id": "say-ana-again", "kind": "utterance", "languages": ["en"], "text": words, "producers": [{"entity": "ana", "role": "speaker"}],
                  "when": iso(q + timedelta(days=9)), "place": lg.place(ana_work["lat"], ana_work["lon"], 8.0), "origin": "invented", "protocol": "open",
                  "mentions": [mention(words, "it", ana_work["id"], "m-it", "anaphora: the work she stood at", "B", "ana")], "note": f"an utterance {INVENTED}"})
    attestations.append({"id": "att-ana-again", "relation": "loves", "subject": "ana", "object": ana_work["id"], "holder": "ana", "basis": "self-report", "item": "say-ana-again",
                         "valid": "2026", "mentions": ["m-it"], "intensity": 0.9})

    # Ben's conversation, kept for his family in winter: a love that began and ended.
    words = "I loved that fountain once; not since June."
    bw = close[1]
    items.append({"id": "conv-ben", "kind": "conversation", "languages": ["en"], "text": words, "producers": [{"entity": "ben", "role": "speaker"}],
                  "when": "2026-07-14T19:30:00Z", "place": lg.place(bw["lat"], bw["lon"], 8.0), "origin": "invented", "protocol": "family-winter",
                  "mentions": [mention(words, "that fountain", bw["id"], "m1", "deixis", "B", "ben")], "note": f"a conversation {INVENTED}, kept for his family in winter"})
    attestations.append({"id": "att-ben-began", "relation": "loves", "subject": "ben", "object": bw["id"], "holder": "ben", "basis": "self-report", "item": "conv-ben",
                         "change": "begins", "valid": "2023"})
    attestations.append({"id": "att-ben-ended", "relation": "loves", "subject": "ben", "object": bw["id"], "holder": "ben", "basis": "self-report", "item": "conv-ben",
                         "change": "ends", "valid": "2026-06"})

    # Telari: the motto Hana wrote, glossed by the grammar; sentences drawn from the grammar; the lane's sign; a recording; a film; a
    # transcription; a Turtle description.
    tel_digest = lg.check_language(telari)["digest"]
    motto = "Mi ola ne irema."
    parsed = lg.parse(telari, motto)
    g = parsed["gloss"]
    g.update({"language": "telari", "translation": "I love this art."})
    items.append({"id": "telari-motto", "kind": "text", "languages": ["telari"], "text": motto, "producers": [{"entity": "hana", "role": "author"}],
                  "when": "2025-03-02T10:00:00Z", "place": lg.place(LANE[0], LANE[1], 20.0), "origin": "invented", "protocol": "open", "glosses": [g],
                  "translations": {"en": "I love this art."}, "note": f"Telari's motto, {INVENTED}"})
    drawn = lg.generate(telari, seed=2025, count=6)["sentences"]
    for k, s in enumerate(drawn):
        p = lg.parse(telari, s["text"])
        gl = dict(p["gloss"], language="telari")
        items.append({"id": f"telari-drawn-{k + 1}", "kind": "text", "languages": ["telari"], "text": s["text"], "producers": [{"entity": "pcfg-sampler", "role": "generator"}],
                      "when": iso(datetime(2025, 3, 2, 11, tzinfo=timezone.utc) + timedelta(minutes=k)), "origin": "generated", "generator": "telari",
                      "generator_digest": s["language_digest"], "seed": 2025 + k, "protocol": "open", "glosses": [gl],
                      "note": "a sentence drawn from Telari's grammar; its seed and the grammar's digest say how to draw it again"})
    notes.append(f"six Telari sentences drawn from seed 2025 (grammar digest {tel_digest[:12]}…)")

    # The sign, drawn as an image; the film of it with the motto heard; the transcription; the Turtle description.
    sign_text = "Mira ola ne selu.\nWe love this lane."
    sign_png, region = draw_sign(["Mira ola ne selu.", "We love this lane."])
    held = keep(sign_png, "lane-sign.png", "image/png")
    materials.append({"id": "img-sign", "sha256": held["sha256"], "media_type": "image/png", "title": "The lane's sign in Telari and English (drawn, invented)", "licence": "CC0-1.0",
                      "made_how": "generated", "made_by": "glossotheca", "made_when": "2026-12-05", "protocol": "open", "descriptor": held["descriptor"]})
    mwav = lg.synthesise(list("mi ola ne irema"), tmp / "motto.wav")
    held = keep((tmp / "motto.wav").read_bytes(), "telari-motto.wav", "audio/wav")
    materials.append({"id": "rec-motto", "sha256": held["sha256"], "media_type": "audio/wav", "title": "Hana saying Telari's motto (synthesised, invented)", "licence": "CC0-1.0",
                      "made_how": "generated", "made_by": "glossotheca", "made_when": "2026-12-05", "protocol": "open", "descriptor": held["descriptor"]})
    film = make_film(sign_png, tmp / "motto.wav", tmp)
    if film:
        held = keep(film, "lane-sign.mp4", "video/mp4")
        materials.append({"id": "film-sign", "sha256": held["sha256"], "media_type": "video/mp4", "title": "The sign, with the motto heard (made with ffmpeg, invented)",
                          "licence": "CC0-1.0", "made_how": "generated", "made_by": "glossotheca", "made_when": "2026-12-05", "protocol": "open", "descriptor": held["descriptor"]})
    else:
        notes.append("ffmpeg was not found: the sign has no film")
    eaf = elan(motto, mwav["seconds"], "telari-motto.wav")
    held = keep(eaf.encode("utf-8"), "telari-motto.eaf", "text/xml")
    materials.append({"id": "doc-eaf", "sha256": held["sha256"], "media_type": "text/xml", "title": "A transcription of the motto's recording, in ELAN's form (invented)",
                      "licence": "CC0-1.0", "made_how": "generated", "made_by": "glossotheca", "made_when": "2026-12-05", "protocol": "open", "descriptor": held["descriptor"]})
    ttl = turtle(sign_text)
    held = keep(ttl.encode("utf-8"), "lane-sign.ttl", "text/turtle")
    materials.append({"id": "doc-ttl", "sha256": held["sha256"], "media_type": "text/turtle", "title": "The sign described in Turtle (invented)", "licence": "CC0-1.0",
                      "made_how": "generated", "made_by": "glossotheca", "made_when": "2026-12-05", "protocol": "open", "descriptor": held["descriptor"]})
    begin = eaf.index(motto)
    anchors = [{"material": "img-sign", "fragment": "xywh=pixel:%d,%d,%d,%d" % region}, {"material": "doc-ttl"}]
    if film:
        anchors.append({"material": "film-sign", "fragment": "t=0,%.3f&xywh=pixel:%d,%d,%d,%d" % ((min(4.0, mwav["seconds"] + 1.0),) + region)})
    items.append({"id": "lane-sign", "kind": "sign", "languages": ["telari", "en"], "text": sign_text, "producers": [{"entity": "hana", "role": "maker"}, {"entity": "lane-group", "role": "commissioner"}],
                  "when": "2025-04-12T09:00:00Z", "place": lg.place(LANE[0], LANE[1], 6.0), "origin": "invented", "protocol": "open", "anchors": anchors,
                  "translations": {"en": "We love this lane."}, "glosses": [dict(lg.parse(telari, "Mira ola ne selu.")["gloss"], language="telari", translation="We love this lane.")],
                  "note": f"a sign {INVENTED}: Telari above, English below"})
    for it in items:
        if it["id"] == "telari-motto":
            it["anchors"] = [{"material": "rec-motto", "fragment": f"t=0,{mwav['seconds']:.3f}"},
                             {"material": "doc-eaf", "fragment": f"char={begin},{begin + len(motto)}", "exact": motto}]
    attestations.append({"id": "att-hana-loves-lane", "relation": "loves", "subject": "hana", "object": "lane-group", "holder": "hana", "basis": "self-report", "item": "lane-sign",
                         "note": "the sign's words, as its maker's"})
    attestations.append({"id": "att-hana-speaks-telari", "relation": "speaks", "subject": "hana", "object": "telari", "holder": "hana", "basis": "self-report", "item": "telari-motto"})
    attestations.append({"id": "att-telari-used", "relation": "used_at", "subject": "telari", "object": "lane-place", "holder": "lane-group", "basis": "observation", "item": "lane-sign"})
    entities.append({"id": "lane-place", "kind": "place", "name": "The lane (Hosier Lane, Melbourne)", "place": lg.place(LANE[0], LANE[1], 60.0),
                     "note": "a real lane; the story told of it here is invented"})
    notes.append(f"the invented record runs from {iso(start)[:10]} to {iso(end)[:10]}")
    return entities, items, attestations, materials, protocols, consents, notes


def draw_sign(lines: list[str]) -> tuple[bytes, tuple[int, int, int, int]]:
    """The lane's sign as a PNG: enamel on a brick wall, the Telari line above the English. Returns the bytes and the Telari line's
    box in pixels."""
    from PIL import Image, ImageDraw, ImageFont
    W, H = 720, 400
    img = Image.new("RGB", (W, H), (164, 92, 74))
    d = ImageDraw.Draw(img)
    for y in range(0, H, 24):
        off = 0 if (y // 24) % 2 == 0 else 36
        for x in range(-off, W, 72):
            d.rectangle([x + 2, y + 2, x + 70, y + 22], fill=(150 + (x * 7 + y) % 25, 82 + (x + y * 3) % 18, 66 + (x * 3) % 14))
    d.rounded_rectangle([60, 80, 660, 320], radius=18, fill=(250, 244, 236), outline=(60, 40, 70), width=6)
    fonts = [p for p in ("/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf", "/usr/share/fonts/truetype/noto/NotoSerif-Bold.ttf",
                         "/usr/share/fonts/truetype/lato/Lato-Bold.ttf") if Path(p).exists()]
    big = ImageFont.truetype(fonts[0], 48) if fonts else ImageFont.load_default()
    small = ImageFont.truetype(fonts[0], 30) if fonts else ImageFont.load_default()
    b1 = d.textbbox((0, 0), lines[0], font=big)
    x1 = (W - (b1[2] - b1[0])) // 2
    d.text((x1, 130), lines[0], font=big, fill=(120, 30, 80))
    b2 = d.textbbox((0, 0), lines[1], font=small)
    d.text(((W - (b2[2] - b2[0])) // 2, 222), lines[1], font=small, fill=(60, 40, 70))
    box = d.textbbox((x1, 130), lines[0], font=big)
    out = io.BytesIO()
    img.save(out, format="PNG")
    return out.getvalue(), (box[0] - 8, box[1] - 8, box[2] - box[0] + 16, box[3] - box[1] + 16)


def make_film(png: bytes, wav: Path, tmp: Path) -> bytes | None:
    """A short film of the sign, slowly approached, with the motto heard: H.264 and AAC in MP4, made with ffmpeg."""
    (tmp / "sign.png").write_bytes(png)
    out = tmp / "sign.mp4"
    try:
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-loop", "1", "-framerate", "25", "-i", str(tmp / "sign.png"), "-i", str(wav),
                        "-filter_complex", "[0:v]scale=720:400,format=yuv420p[v];[1:a]apad=pad_dur=1.5[a]", "-map", "[v]", "-map", "[a]",
                        "-t", "4", "-c:v", "libx264", "-preset", "veryfast", "-crf", "24", "-c:a", "aac", "-b:a", "96k", "-movflags", "+faststart", str(out)],
                       check=True, timeout=120)
        return out.read_bytes()
    except (OSError, subprocess.SubprocessError):
        return None


def elan(text: str, seconds: float, media: str) -> str:
    """A transcription in the form of ELAN's annotation documents (EAF 3.0): one tier of the utterance, one of its words."""
    words = text.rstrip(".").split()
    step = int(seconds * 1000 / len(words))
    slots = "".join(f'\n    <TIME_SLOT TIME_SLOT_ID="ts{k}" TIME_VALUE="{k * step}"/>' for k in range(len(words) + 1))
    ws = "".join(f'\n    <ANNOTATION><ALIGNABLE_ANNOTATION ANNOTATION_ID="w{k}" TIME_SLOT_REF1="ts{k}" TIME_SLOT_REF2="ts{k + 1}"><ANNOTATION_VALUE>{w}</ANNOTATION_VALUE></ALIGNABLE_ANNOTATION></ANNOTATION>'
                 for k, w in enumerate(words))
    return f"""<?xml version="1.0" encoding="UTF-8"?>
<ANNOTATION_DOCUMENT AUTHOR="glossotheca (invented example)" DATE="2026-12-05T00:00:00+00:00" FORMAT="3.0" VERSION="3.0">
  <HEADER MEDIA_FILE="" TIME_UNITS="milliseconds"><MEDIA_DESCRIPTOR MEDIA_URL="{media}" MIME_TYPE="audio/x-wav"/></HEADER>
  <TIME_ORDER>{slots}
  </TIME_ORDER>
  <TIER LINGUISTIC_TYPE_REF="utterance" TIER_ID="Telari">
    <ANNOTATION><ALIGNABLE_ANNOTATION ANNOTATION_ID="u0" TIME_SLOT_REF1="ts0" TIME_SLOT_REF2="ts{len(words)}"><ANNOTATION_VALUE>{text}</ANNOTATION_VALUE></ALIGNABLE_ANNOTATION></ANNOTATION>
  </TIER>
  <TIER LINGUISTIC_TYPE_REF="words" TIER_ID="Telari words">{ws}
  </TIER>
  <LINGUISTIC_TYPE GRAPHIC_REFERENCES="false" LINGUISTIC_TYPE_ID="utterance" TIME_ALIGNABLE="true"/>
  <LINGUISTIC_TYPE GRAPHIC_REFERENCES="false" LINGUISTIC_TYPE_ID="words" TIME_ALIGNABLE="true"/>
</ANNOTATION_DOCUMENT>
"""


def turtle(text: str) -> str:
    lit = text.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")
    return f"""@prefix dcterms: <http://purl.org/dc/terms/> .
@prefix schema: <https://schema.org/> .
@prefix ex: <https://noetarium.org/examples/glossotheca/> .

ex:lane-sign a schema:CreativeWork ;
  dcterms:title "The lane's sign (invented)"@en ;
  schema:text "{lit}" ;
  dcterms:language "qaa-x-telari", "en" ;
  dcterms:created "2025-04-12"^^<http://www.w3.org/2001/XMLSchema#date> ;
  schema:locationCreated [ schema:latitude {LANE[0]} ; schema:longitude {LANE[1]} ] ;
  dcterms:description "A sign invented for Glossotheca's example: Telari above, English below."@en .
"""


# ---- the corpus -----------------------------------------------------------------------------------------------------------------


def lay_out(name: str, keep) -> dict:
    """The template's corpus, its holdings kept by `keep(bytes, file name, media type)`, which answers {sha256, descriptor, ...}."""
    if name != "public-art":
        raise KeyError(f"the plug-in has no template {name}")
    if not PRODUCT.is_file():
        raise KeyError("the languages of Melbourne are not made: run python data/products/languages_of_place.py (after fetching its four datasets)")
    product = json.loads(PRODUCT.read_text(encoding="utf-8"))
    telari = json.loads((HERE / "telari.json").read_text(encoding="utf-8"))
    daughter = lg.derive(telari, ["k > x / V_", "s > ʃ / _i", "a > ɑ / _#"], "telari-b", "Lower Telari")["language"]
    daughter["source"] = f"Telari carried through three sound changes ({INVENTED}): a daughter for the family tree"
    notes: list[str] = []
    e1, i1, a1, works = real_layer(product)
    e2, i2, a2, materials, protocols, consents, notes = invented_layer(product, works, telari, keep, notes)
    e2.append({"id": "telari-b", "kind": "language", "name": "Lower Telari", "language": "telari-b", "axes": {"status": "constructed"},
               "note": f"Telari's daughter by sound changes, {INVENTED}"})
    corpus = lg.corpus("melbourne-public-art", "Public art and the languages of home: Melbourne, with an invented layer",
                       languages=[telari, daughter], materials=materials, entities=e1 + e2, items=i1 + i2, attestations=a1 + a2,
                       protocols=protocols, consents=consents)
    notes.insert(0, f"{len(product['artworks'])} artworks from the City's catalogue, {sum(1 for x in i1 if x['kind'] == 'sign')} inscriptions, "
                    f"{sum(1 for x in a1 if x['relation'] == 'made')} attestations of who made what")
    return {"corpus": corpus, "notes": notes}
