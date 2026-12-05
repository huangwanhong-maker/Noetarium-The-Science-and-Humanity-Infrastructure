"""Writes numbers.tex: every number of the paper that reports a result, read from the results kept in the experiment's record
(research/experiments/2026-12-05-language-in-place-and-relation/results, written by its run.py). The paper sets them with
\\val{key}; a missing key stops the build. What the text says in words about the results is held to them by the assertions
below, so that a rerun that changed a finding stops here rather than in a reader's hands.

    python3 values.py
"""
from __future__ import annotations

import json
from datetime import datetime, timezone
from pathlib import Path

HERE = Path(__file__).resolve().parent
RESULTS = HERE.parents[2] / "research" / "experiments" / "2026-12-05-language-in-place-and-relation" / "results"
V: dict[str, str] = {}


def load(name: str):
    return json.loads((RESULTS / name).read_text(encoding="utf-8"))


def put(key: str, value) -> None:
    assert key not in V, key
    if isinstance(value, int):
        value = f"{value:,}"
    V[key] = str(value)


def fx(x: float, d: int = 3) -> str:
    return f"{x:,.{d}f}".replace("-", "\\textminus ")


def pct(x: float, d: int = 1) -> str:
    return f"{100 * x:.{d}f}\\%"


def day(t: float) -> str:
    return datetime.fromtimestamp(t, timezone.utc).strftime("%-d %B %Y")


v = load("values.json")
check = load("check.json")

# ---- the corpus
c = v["corpus"]
for k in ("entities", "items", "attestations", "materials", "consents", "protocols", "artworks_in_catalogue"):
    put(f"corpus-{k.replace('_', '-')}", c[k])
put("corpus-languages-declared", c["languages_declared"])
put("corpus-faults", c["faults"])
put("corpus-schema-problems", c["schema_problems"])
put("corpus-facts", check["counts"]["facts"])
put("corpus-links", check["counts"]["links"])
assert c["faults"] == 0 and c["schema_problems"] == 0 and check["faults"] == []
for k, n in c["entities_by_kind"].items():
    put(f"entities-{k.replace('_', '-')}", n)
for k, n in c["items_by_kind"].items():
    put(f"items-{k}", n)
for k, n in c["items_by_origin"].items():
    put(f"origin-{k}", n)
for k, n in c["attestations_by_relation"].items():
    put(f"att-{k.replace('_', '-')}", n)
for name, h in c["holdings"].items():
    put(f"bytes-{name.replace('.', '-')}", h["bytes"])
assert c["items_by_origin"]["transcribed"] == 93 == v["landscape"]["inscriptions_in_catalogue"]

# ---- readings
R = v["readings"]
for key, short in (("ana_loves_flinders", "ana"), ("ben_loves_340", "ben"), ("giulia_likes_356", "giulia")):
    for k, r in enumerate(R[key]):
        put(f"read-{short}-{k}-at", r["at"])
        put(f"read-{short}-{k}-state", r["state"] + (" (by inertia)" if r["by_inertia"] else ""))
ana = [(r["state"], r["by_inertia"]) for r in R["ana_loves_flinders"]]
assert ana == [("holds", True), ("contested", False), ("contested", False), ("holds", False), ("holds", False)], ana
ben = [(r["state"], r["by_inertia"]) for r in R["ben_loves_340"]]
assert ben == [("none", False), ("holds", True), ("holds", True), ("ended", False), ("ended", True)], ben
assert all(r["standing"] == "proposed" for key in ("ana_loves_flinders", "ben_loves_340", "giulia_likes_356") for r in R[key])
assert R["ana_default_layer"]["state"] == "none" and R["ben_horizon_one_year"]["state"] == "none"
assert R["ben_horizon_one_year"]["by_inertia"]
sp = R["ana_spans"]
assert [s["state"] for s in sp] == ["holds", "contested", "holds"] and sp[-1]["end"] is None
put("ana-span-start", day(sp[0]["start"]))
put("ana-contested-from", day(sp[1]["start"]))
put("ana-contested-to", day(sp[1]["end"]))
bs = R["ben_spans"]
assert len(bs) == 1 and bs[0]["state"] == "holds"
put("ben-span-start", day(bs[0]["start"]))
put("ben-span-end", day(bs[0]["end"]))

# ---- views
views = v["views"]
assert [w["shown"] for w in views] == [False, True, False, True]
assert [w["exportable"] for w in views] == [True, False, True, False]
put("view-shown", views[1]["items_shown"])
put("view-withheld", views[0]["items_shown"])
assert views[1]["items_shown"] == c["items"] and views[0]["items_shown"] == c["items"] - 1
put("view-cell", views[1]["place"].split(":")[1])

# ---- the landscape
L = v["landscape"]
put("census-persons", int(L["census_persons_stated"]))
put("census-en", pct(L["census_english_only"]))
put("census-cmn", pct(L["census_mandarin"]))
cen = {x["language"]: x["census"] for x in L["speech_with_made"]["visibility"]}
for lang in ("vi", "yue", "el", "it"):
    put(f"census-{lang}", pct(cen[lang]))
sa = L["signs_attested"]["visibility"]
assert all(x["reading"] == "undetermined" for x in sa if x["census"] is not None)
zero = next(x for x in sa if x["language"] == "en")
put("wilson-zero-upper", fx(zero["upper"], 4))
und = next(x for x in sa if x["language"] == "und")
put("wilson-und-lower", fx(und["lower"], 3))
sp_ = L["speech_with_made"]
assert all(x["reading"] == "within" for x in sp_["visibility"])
d = sp_["diversity"]
put("speech-items", d["items"])
put("speech-en", d["counts"]["en"])
put("speech-cmn", d["counts"]["cmn"])
put("hill-0", d["observed"][0])
put("hill-1", fx(d["observed"][1], 2))
put("hill-2", fx(d["observed"][2], 2))
put("chao1", fx(d["chao1"]["estimate"], 1))
put("chao1-lower", fx(d["chao1"]["lower"], 1))
put("chao1-upper", fx(d["chao1"]["upper"], 1))
put("speech-coverage", fx(d["coverage"], 2))
en = next(x for x in sp_["visibility"] if x["language"] == "en")
put("speech-en-share", pct(en["share"], 0))
put("speech-en-lower", pct(en["lower"]))
put("speech-en-upper", pct(en["upper"]))

# ---- shift
S = v["shift"]
put("shift-sa2s", S["sa2s"])
assert not S["monotone"]
for o in S["observations"]:
    t = o["t"]
    put(f"shift-{t}", fx(o["share"], 4))
    put(f"shift-{t}-cmn", int(o["mandarin"]))
    put(f"shift-{t}-en", int(o["english_only"]))
obs = [o["share"] for o in S["observations"]]
assert obs[0] < obs[1] > obs[2]
f3, f4 = S["fit_a_fixed"], S["fit_a_free"]
assert not f3["identified"] and not f4["identified"] and "turn" in f3["note"]
assert f3["parameters"]["s"] > 0.999999
put("shift-fixed-c", fx(f3["parameters"]["c"], 3))
put("shift-fixed-rmse", fx(f3["rmse"], 4))
put("shift-free-rmse", fx(f4["rmse"], 4))
assert f4["parameters"]["a"] < 1e-6
for s in ("0.45", "0.5", "0.55"):
    p = S["paths"][f"s={s}"]
    interior = next(q["x"] for q in p["fixed_points"] if 0 < q["x"] < 1)
    assert not next(q for q in p["fixed_points"] if 0 < q["x"] < 1)["stable"]
    put(f"shift-xstar-{s}", fx(interior, 3))
    put(f"shift-2061-{s}", fx(p["x2061"][1], 4))

# ---- dynamics
D = v["dynamics"]
M = D["models"]
names = {"inertia+popularity": "ip", "inertia+popularity+nearness": "ipn", "inertia+popularity+activity+recency": "ipar",
         "inertia+popularity+activity+recency+nearness": "all"}
for k, short in names.items():
    m = M[k]
    for x in m["coefficients"]:
        put(f"rem-{short}-{x['name']}", fx(x["beta"]))
        put(f"rem-{short}-{x['name']}-se", fx(x["se"]))
    put(f"rem-{short}-ll", fx(m["log_likelihood"], 1))
    put(f"rem-{short}-mrr", fx(m["held_out"]["mean_reciprocal_rank"], 4))
m = M["inertia+popularity+nearness"]
put("rem-events", m["events"])
put("rem-held", m["held_out"]["events"])
put("rem-null-ll", fx(m["null_log_likelihood"], 1))
put("rem-uniform-mrr", fx(m["held_out"]["uniform_reciprocal_rank"], 4))
put("rem-mrr-ratio", fx(m["held_out"]["mean_reciprocal_rank"] / m["held_out"]["uniform_reciprocal_rank"], 1))
put("rem-within5", pct(m["held_out"]["within_5"], 2))
rc = D["numpy_receiver_choice_on_template_train"]
put("rc-nearness", fx(rc["nearness"]["beta"]))
put("rc-nearness-se", fx(rc["nearness"]["se"]))
dy = D["numpy_dyadic_on_template_train"]
assert abs(dy["nearness"]["beta"] - next(x["beta"] for x in m["coefficients"] if x["name"] == "nearness")) < 1e-6
assert abs(rc["nearness"]["beta"] - 1.5) < 2 * rc["nearness"]["se"]
tl = D["timeline_visits_horizon_180"]
first = next(x for x in tl if x["holds"] > 0)
put("tl-first-holds", first["holds"])
put("tl-first-at", day(first["t"]))
put("tl-last-holds", tl[-1]["holds"])
put("tl-last-subjects", tl[-1]["subjects"])
put("tl-last-objects", tl[-1]["objects"])
put("tl-last-degree", fx(tl[-1]["mean_degree"], 1))
lv = D["lives"]
for k, short in (("visits_horizon_180", "180"), ("visits_horizon_90", "90"), ("stances", "stances")):
    put(f"lives-{short}", lv[k]["lives"])
    put(f"lives-{short}-ended", lv[k]["ended"])
    put(f"lives-{short}-median", lv[k]["median_days"])
assert lv["visits_horizon_180"]["median_days"] == 180 and lv["visits_horizon_90"]["median_days"] == 90
fd = D["field"]
put("moran-cells", fd["cells"])
put("moran-res", fd["resolution"])
put("moran-i", fx(fd["moran"]["I"], 3))
put("moran-expected", fx(fd["moran"]["expected"], 1))
put("moran-p", fx(fd["moran"]["p_permutation"], 3))

# ---- who acts first
RP = v["replications"]
put("rep-n", RP["replications"])
put("rep-visits", RP["visits"])
put("rep-residents", RP["residents"])
put("rep-works", RP["works"])
put("rep-agree", f"{RP['engine_against_numpy_largest_difference']:.0e}".replace("e-0", "\\times 10^{-").replace("e-", "\\times 10^{-") + "}")
SM = RP["summary"]
for proc in ("pair", "sender"):
    for fit, short in (("engine_dyadic", "dy"), ("numpy_receiver_choice", "rc")):
        for stat in ("nearness", "inertia"):
            s = SM[proc][fit][stat]
            put(f"rep-{proc}-{short}-{stat}", fx(s["mean"]))
            put(f"rep-{proc}-{short}-{stat}-sd", fx(s["sd"]))
            put(f"rep-{proc}-{short}-{stat}-cover", pct(s["coverage_95"], 0))
assert SM["sender"]["engine_dyadic"]["nearness"]["coverage_95"] == 0.0
assert SM["sender"]["engine_dyadic"]["nearness"]["mean"] < 0.3
assert SM["sender"]["numpy_receiver_choice"]["nearness"]["coverage_95"] >= 0.9
ratio = SM["sender"]["numpy_receiver_choice"]["nearness"]["sd"] / SM["pair"]["engine_dyadic"]["nearness"]["sd"]
assert 2.5 < ratio < 3.5, ratio

# ---- the made language
G = v["language"]
for k in ("phonemes", "lexicon", "productions", "drawn"):
    put(f"lang-{k}", G[k])
assert G["drawn_again_identical"]
put("lang-motto", G["motto"])
put("lang-motto-logp", fx(G["motto_log_probability"], 3))
pr = G["family"]["pairs"][0]
put("lang-ldn", fx(pr["ldn"], 3))
put("lang-ldnd", fx(pr["ldnd"], 3))
put("lang-concepts", pr["concepts"])
put("lang-changes", pr["changes_between"])
put("lang-coined", ", ".join(f"\\emph{{{w['form']}}}" for w in G["coined"]))

lines = ["% Written by values.py from the experiment's results; do not edit."]
for k in sorted(V):
    lines.append(f"\\setval{{{k}}}{{{V[k]}}}")
(HERE / "numbers.tex").write_text("\n".join(lines) + "\n", encoding="utf-8")
print(f"numbers.tex: {len(V)} values")
