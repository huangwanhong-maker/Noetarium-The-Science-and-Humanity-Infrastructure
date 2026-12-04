"""Checks of language in place and relation at the API's edge (api/cpp/science/linguistics.hpp, its engine, and
api/python/science/linguistics.py; the linguistics domain, ADR 0215), run by api/tests/run-tests.mjs. The engine is the API's
own, built where a C++ compiler is found.

Telari, a language made for the checks, is declared in JSON, checked, read back from its declaration with the same digest, parses a
sentence into its tree and gloss, refuses one with what could have come next, draws the same sentence from the same seed, coins
words its phonotactics allows and derives a daughter whose words its sound changes made. A corpus of a lane of murals (every
person and item invented) holds Ana's "I love this art." anchored in a recording the synthesiser made, its mention of the mural,
and Ben's love that began and ended: the engine reads the relations at instants (Ben's by inertia, then ended), their spans and
standing, what the public sees when Ben's conversation is for his family in winter, the corpus as TriG read back the same, and a
view whose protocol forbids export refused. The landscape, vitality, shift and dynamics answer with their forms; a holding's bytes
are inspected against its declaration. One JSON object a line, as check_client.py reports.

    python api/tests/check_linguistics.py
"""

from __future__ import annotations

import json
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import linguistics as lg  # noqa: E402
from science.engines import EngineError, toolchain  # noqa: E402


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "linguistics: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


if not toolchain():
    emit({"kind": "skip", "name": "linguistics: no C++ compiler (g++ natively or in WSL)"})
    sys.exit(0)
try:
    lg.build(log=lambda *_: None)
except EngineError as e:
    assert_("the engine builds", False, e)
    sys.exit(0)

tel = lg.language("telari", "Telari", inventory="t k m n s l r a e i o u".split(),
                  lexicon=[lg.entry("mi", "PRO", "1SG"), lg.entry("ola", "V", "love", id="olan"), lg.entry("ne", "DET", "PROX"),
                           lg.entry("irema", "N", "art"), lg.entry("kota", "N", "house")],
                  affixes=[lg.affix("PL", "s", "PL", ["N"])],
                  productions=["S -> PRO V NP @1", "NP -> DET N @2", "NP -> DET N+PL @1"], source="invented for these checks")

# ---- languages ----
c = lg.check_language(tel)
assert_("a language declared in JSON has no faults", c["faults"] == [], c["faults"])
back = lg.read_declaration(c["declaration"])
assert_("read back from its declaration with the same digest", back["digest"] == c["digest"] and len(c["digest"]) == 64)
p = lg.parse(tel, "Mi ola ne irema.")
assert_("a sentence parsed into its tree", p["accepts"] and p["bracketed"] == "[S [PRO Mi] [V ola] [NP [DET ne] [N irema]]]", p.get("bracketed"))
assert_("and glossed after Leipzig", p["gloss"]["glosses"] == ["1SG", "love", "PROX", "art"], p.get("gloss"))
p2 = lg.parse(tel, "Mi ola ne iremas.")
assert_("an affix read in the parse", p2["accepts"] and p2["gloss"]["glosses"][-1] == "art-PL", p2.get("gloss"))
bad = lg.parse(tel, "Mi ola mi.")
assert_("a sentence refused, with what could have come next", not bad["accepts"] and "DET" in bad["expected"], bad)
g1, g2 = lg.generate(tel, seed=5, count=3), lg.generate(tel, seed=5, count=3)
assert_("the same seed draws the same sentences, each parsed by the grammar",
        [s["text"] for s in g1["sentences"]] == [s["text"] for s in g2["sentences"]] and all(lg.parse(tel, s["text"])["accepts"] for s in g1["sentences"]),
        g1)
assert_("each carries the digest of the grammar it was drawn from", all(s["language_digest"] == c["digest"] for s in g1["sentences"]))
words = lg.coin(tel, count=12, seed=3)["words"]
assert_("twelve new words, none already in the lexicon, each spelt", len(words) == 12 and all(w["form"] and w["form"] not in {"mi", "ola", "ne", "irema", "kota"} for w in words), words)
d = lg.derive(tel, ["k > x / V_", "a > ɑ"], "telari-b", "Lower Telari")
dl = d["language"]
assert_("a daughter derived by sound changes, its words changed and their etymology kept",
        d["faults"] == [] and any(e["form"] == "xotɑ" or e["form"] == "kotɑ" for e in dl["lexicon"]) and dl["lexicon"][0]["etymology"]["kind"] == "inherited", d)
fam = lg.family([tel, dl, lg.derive(dl, ["m > n"], "telari-c")["language"]])
assert_("a family's distances and tree", len(fam["pairs"]) == 3 and fam["tree"]["newick"].endswith(";"), fam)
gl = lg.check_gloss({"language": "telari", "text": "Mi olan.", "words": ["Mi", "olan"], "segmented": ["mi", "ola-n"], "glosses": ["1SG", "love"]})
assert_("a gloss whose morphemes and glosses differ in number is a fault (Leipzig rule 2)", any("2" in f["what"] or "number" in f["what"] for f in gl["faults"]), gl)

# ---- a corpus ----
tmp = Path(tempfile.mkdtemp(prefix="linguistics-"))
wav = lg.synthesise(list("ai lo"), tmp / "ana.wav")
rec = lg.material("rec.ana", tmp / "ana.wav", "audio/wav", title="Ana speaking (synthesised)", licence="CC0-1.0", made_how="generated")
assert_("a recording described from its bytes", rec["descriptor"]["medium"] == "audio" and rec["descriptor"]["sample_rate"] == 16000 and len(rec["sha256"]) == 64, rec)
corpus = lg.corpus(
    "lane", "A lane of murals (invented)", languages=[tel], materials=[rec],
    entities=[{"id": "ana", "kind": "person", "name": "Ana"}, {"id": "ben", "kind": "person", "name": "Ben"},
              {"id": "mural", "kind": "artwork", "name": "A mural of birds", "place": lg.place(-37.81642, 144.96912, 3)},
              {"id": "en", "kind": "language", "name": "English"}, {"id": "tel", "kind": "language", "name": "Telari", "language": "telari"}],
    items=[{"id": "i1", "kind": "utterance", "languages": ["en"], "text": "I love this art.", "producers": [{"entity": "ana", "role": "speaker"}],
            "when": "2026-12-05T10:00:00Z", "place": lg.place(-37.81641, 144.96910, 5),
            "anchors": [{"material": "rec.ana", "fragment": "t=0,%.3f" % wav["seconds"]}],
            "mentions": [{"id": "m1", "begin": 7, "end": 15, "quote": "this art", "entity": "mural", "basis": "deixis", "grade": "A"}], "protocol": "open"},
           {"id": "i2", "kind": "conversation", "languages": ["en"], "text": "I loved it once; not since June.", "producers": [{"entity": "ben", "role": "speaker"}],
            "when": "2026-12-06T15:30:00Z", "place": lg.place(-37.8165, 144.9692, 8), "protocol": "quiet"}],
    attestations=[{"id": "a1", "relation": "loves", "subject": "ana", "object": "mural", "holder": "ana", "basis": "self-report", "item": "i1", "mentions": ["m1"], "intensity": 0.9},
                  {"id": "a2", "relation": "loves", "subject": "ben", "object": "mural", "change": "begins", "holder": "ben", "basis": "self-report", "item": "i2", "valid": "2025-01"},
                  {"id": "a3", "relation": "loves", "subject": "ben", "object": "mural", "change": "ends", "holder": "ben", "basis": "self-report", "item": "i2", "valid": "2026-06"}],
    protocols=[{"id": "open", "name": "Open"},
               {"id": "quiet", "name": "Family, in winter", "audience": "members", "roles": ["family"], "months": [6, 7, 8], "exportable": False,
                "notices": ["TK Family", "TK Seasonal"], "place": "cell:8"}],
    consents=[{"id": "k.ana", "person": "ana", "scopes": ["archive", "research", "public", "map"], "given": "2026-12-01"},
              {"id": "k.ben", "person": "ben", "scopes": ["archive", "public", "map"], "given": "2026-12-01"}])
ck = lg.check(corpus)
assert_("the corpus has no faults", ck["faults"] == [], ck["faults"])
assert_("written back as the same corpus", lg.check(ck["corpus"])["corpus"] == ck["corpus"])
gr = {(e["relation"], e["subject"], e["object"]): e for e in lg.graph(corpus, "2026-12-10")["edges"]}
assert_("in December, Ana loves the mural on her own word", gr.get(("loves", "ana", "mural"), {}).get("reading", {}).get("state") == "holds", gr)
assert_("Ben's love not read then: it ended in June", ("loves", "ben", "mural") not in gr)
mar = {(e["relation"], e["subject"], e["object"]): e for e in lg.graph(corpus, "2026-03-01")["edges"]}
assert_("in March it held, by inertia from its beginning", mar.get(("loves", "ben", "mural"), {}).get("reading", {}).get("by_inertia") is True, mar)
rel = lg.relation(corpus, "loves", "ben", "mural")
assert_("its span from January 2025 to June 2026", len(rel["spans"]) == 1 and rel["spans"][0]["state"] == "holds", rel)
pub = lg.view(corpus, {"id": "anyone"}, "2027-07-10")
assert_("the public does not see Ben's conversation, and is told why", "i2" in pub["withheld"] and all(i["id"] != "i2" for i in pub["corpus"]["items"]), pub["withheld"])
fam_view = lg.view(corpus, {"id": "cousin", "roles": ["family"]}, "2027-07-10")
assert_("his family does, in winter, its place shown as a cell", any(i["id"] == "i2" for i in fam_view["corpus"]["items"]) and fam_view["places"].get("i2") == "cell:8", fam_view["places"])
t = lg.write_trig(corpus, readings=["2026-12-10"])
assert_("the corpus written as TriG", not t["refused"] and "oa:FragmentSelector" in t["text"] and "/reading/" in t["text"])
rb = lg.read_trig(t["text"])
assert_("read back the same", rb["faults"] == [] and lg.check(rb["corpus"])["corpus"] == ck["corpus"], rb["faults"])
ref = lg.write_trig(corpus, reader={"id": "cousin", "roles": ["family"]}, at="2027-07-10")
assert_("a view whose protocol forbids export refused, its notices said", ref["refused"] and ref["notices"] == ["TK Family", "TK Seasonal"], ref)
tl = lg.timeline(corpus, "2025-02-01", "2026-12-10", steps=2)["snapshots"]
assert_("the state over time: Ben's love alone, by inertia, then Ana's alone", [s["holds"] for s in tl] == [1, 1, 1] and [s["subjects"] for s in tl] == [1, 1, 1], tl)
near = lg.referents(corpus, "i1", "artwork", 20)["proposals"]
assert_("the mural proposed as what Ana's item may mention, by place only", near and near[0]["entity"] == "mural", near)
ls = lg.landscape(corpus, {"kinds": ["utterance", "conversation"]})
assert_("the languages of the lane counted", ls["diversity"]["counts"].get("en") == 2, ls)
v = lg.vitality(answers={"identity": "home", "all_parents_transmit": False, "youngest": "grandparents"})
assert_("EGIDS by its tree: 8a Moribund, with its path", v["level"] == "8a" and v["label"] == "Moribund" and len(v["path"]) == 3, v)
vp = lg.vitality(profile={"language": "x", "grades": [2, None, 3, 2, 1, 2, 3, 4, 1], "speakers": 1200})
assert_("UNESCO's profile read, never summed: the weakest factors named", vp["lowest"] == 1 and vp["weakest"] == [5, 9] and vp["transmission"] == "severely endangered", vp)
run = lg.shift_run([0, 50, 100, 200], 0.3, a=1.31, s=0.4, c=0.2)
fit = lg.shift_fit([(t, x) for t, x in run["path"]], fix_a=True, s=0.5, c=0.1)
assert_("Abrams–Strogatz fitted back from its own path", abs(fit["parameters"]["s"] - 0.4) < 0.02 and fit["identified"], fit)
three = lg.shift_fit([(2011, 0.2), (2016, 0.18), (2021, 0.15)])
assert_("three censuses do not identify three parameters, and it says so", not three["identified"] and "not identified" in three["note"], three)
lv = lg.lives(corpus, "2026-12-31", ["loves"])
assert_("lives: Ben's ended, Ana's censored", len(lv["lives"]) == 2 and sum(1 for x in lv["lives"] if x["ended"]) == 1, lv)
ins = lg.inspect(tmp / "ana.wav", material={**rec, "descriptor": {**rec["descriptor"], "sample_rate": 44100}})
assert_("a holding's bytes found to disagree with what was declared of them", any("sample" in f["what"] or "rate" in f["what"] for f in ins["faults"]), ins)
try:
    lg.check(lg.corpus("x", items=[{"id": "q", "kind": "utterance", "origin": "dreamt"}]))
    assert_("an origin not known refused", False)
except EngineError as e:
    assert_("an origin not known refused, with where", "origin" in str(e) and "q" in str(e), e)
