"""The record of ADR 0215's experiment: a corpus of language in place and relation, read in its three registers.

    python research/experiments/2026-12-05-language-in-place-and-relation/run.py [--replications 30]

Lays out Glossotheca's Melbourne template (the City's public art, real; a layer of residents, sayings and a made language,
invented and said to be) and asks the linguistics domain, through the API's engine, what the paper and the ADR report:

  1. the corpus: its parts, its faults (none), and its schema's word on it;
  2. readings of relations: Ana's love read holding, contested over Chen's denial and holding again; Ben's love begun, held by
     inertia and ended; Giulia's liking begun in 2003 and ended in 2025; standings by the declared rule;
  3. the reader's view: Ben's conversation withheld from the public, shown to his family in the winter months;
  4. the landscape: the City's inscriptions by language against the census's shares (the catalogue does not say the language of
     any inscription), and Hill numbers;
  5. shift: Abrams and Strogatz fitted to Mandarin against English only at three censuses (not identified), and paths;
  6. the relational dynamics: the relational event model fitted to the invented visits (drawn by a declared dyadic process with
     inertia 1.0 and nearness 1.5), held-out ranks, the relational state along time, the lives of visiting under a horizon and
     where relations stand;
  7. which process drew the record: replications of the visits drawn by the dyadic process and by a process that draws the
     resident first and the work second, each fitted by the engine's dyadic model and, independently here in NumPy, by the
     dyadic and the receiver-choice (sender-conditioned) conditional logits;
  8. the made language: Telari's motto parsed, its drawn sentences drawn again from their seeds, its daughter and their distance.

Writes results/values.json (every number the paper and the ADR quote) and results/*.json (what the engine answered).
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import math
import random
import sys
import tempfile
from collections import Counter
from datetime import datetime, timedelta, timezone
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))
from science import linguistics as lg  # noqa: E402

RESULTS = HERE / "results"
TEMPLATE = ROOT / "applications" / "glossotheca" / "plugins" / "melbourne" / "template.py"
PRODUCT = ROOT / "data" / "cache" / "products" / "languages-of-place" / "melbourne.json"
ALL = {"lowest": "C", "generated": True, "invented": True}  # every item counts, the invented layer among them
TRUE = {"inertia": 1.0, "popularity": 0.0, "nearness": 1.5}


def lay_out() -> tuple[dict, list[str], dict]:
    """The template laid out, its holdings kept in a temporary folder by their digests."""
    spec = importlib.util.spec_from_file_location("glossotheca_template_melbourne", TEMPLATE)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    held: dict[str, dict] = {}
    folder = Path(tempfile.mkdtemp(prefix="glossotheca-record-"))

    def keep(data: bytes, name: str, media_type: str) -> dict:
        digest = hashlib.sha256(data).hexdigest()
        (folder / digest).write_bytes(data)
        read = lg.inspect(folder / digest, media_type=media_type)
        held[digest] = {"name": name, "media_type": media_type, "bytes": len(data), "descriptor": read["descriptor"]}
        return {"sha256": digest, "name": name, "media_type": media_type, "bytes": len(data), "descriptor": read["descriptor"]}

    made = module.lay_out("public-art", keep)
    return made["corpus"], made["notes"], held


def km(a: dict, b: dict) -> float:
    """Great-circle distance in km (the engine's sphere of WGS 84's mean radius would differ in the fourth figure at most)."""
    p1, p2 = math.radians(a["lat"]), math.radians(b["lat"])
    dl = math.radians(b["lon"] - a["lon"])
    h = math.sin((p2 - p1) / 2) ** 2 + math.cos(p1) * math.cos(p2) * math.sin(dl / 2) ** 2
    return 2 * 6371.0088 * math.asin(math.sqrt(h))


# ---- 7. which process drew the record ------------------------------------------------------------------------------------------

def draw_visits(residents: list[dict], works: list[dict], n: int, seed: int, first: str) -> list[tuple[float, str, str]]:
    """n visits at uniform times over 2025-01-06 to 2026-11-30. 'pair': a pair drawn with odds exp(β·x) over every pair (Butts's
    dyadic process, the template's); 'sender': a resident drawn uniformly, then a work with odds exp(β·x) among the works."""
    rng = random.Random(seed)
    start = datetime(2025, 1, 6, tzinfo=timezone.utc).timestamp()
    span = datetime(2026, 11, 30, tzinfo=timezone.utc).timestamp() - start
    near = {(r["id"], w["id"]): -math.log1p(km(r["place"], w["place"])) for r in residents for w in works}
    count: Counter = Counter()
    out = []
    for t in sorted(start + rng.uniform(0, span) for _ in range(n)):
        def odds(r, w):
            return math.exp(TRUE["inertia"] * math.log1p(count[(r, w)]) + TRUE["nearness"] * near[(r, w)])
        if first == "pair":
            pairs = [(r["id"], w["id"]) for r in residents for w in works]
            r, w = rng.choices(pairs, weights=[odds(*p) for p in pairs])[0]
        else:
            r = rng.choice(residents)["id"]
            w = rng.choices([x["id"] for x in works], weights=[odds(r, x["id"]) for x in works])[0]
        count[(r, w)] += 1
        out.append((t, r, w))
    return out


def visits_corpus(residents: list[dict], works: list[dict], visits: list[tuple[float, str, str]]) -> dict:
    """A small corpus of the visits alone: the residents and works of the template, a diary entry and an attestation per visit."""
    items, atts = [], []
    where = {w["id"]: w for w in works}
    for k, (t, r, w) in enumerate(visits):
        iid = f"v{k:04d}"
        text = f"Stopped at {where[w]['name']}."
        items.append({"id": iid, "kind": "text", "languages": ["en"], "text": text, "producers": [{"entity": r, "role": "writer"}],
                      "when": datetime.fromtimestamp(t, timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"), "place": where[w]["place"], "origin": "invented"})
        atts.append({"id": f"a{k:04d}", "relation": "visits", "subject": r, "object": w, "holder": r, "basis": "self-report", "item": iid})
    return lg.corpus("visits", "visits drawn by a declared process", entities=[{"id": "en", "kind": "language", "name": "English"}] + residents + works,
                     items=items, attestations=atts)


def conditional_logit(X: list[np.ndarray], chosen: list[int], names: list[str]) -> dict:
    """McFadden's conditional logit by Newton's method: X[k] the alternatives' statistics at event k, chosen[k] the one chosen."""
    beta = np.zeros(X[0].shape[1])
    for _ in range(100):
        ll, g, H = 0.0, np.zeros_like(beta), np.zeros((beta.size, beta.size))
        for x, c in zip(X, chosen):
            u = x @ beta
            m = u.max()
            p = np.exp(u - m)
            z = p.sum()
            p /= z
            ll += u[c] - m - math.log(z)
            mean = p @ x
            g += x[c] - mean
            H -= (x * p[:, None]).T @ x - np.outer(mean, mean)
        step = np.linalg.solve(H, g)
        beta = beta - step
        if np.max(np.abs(step)) < 1e-10:
            break
    se = np.sqrt(np.diag(np.linalg.inv(-H)))
    return {n: {"beta": float(b), "se": float(s)} for n, b, s in zip(names, beta, se)} | {"log_likelihood": ll}


def fit_numpy(residents: list[dict], works: list[dict], visits: list[tuple[float, str, str]], conditioned: bool) -> dict:
    """Inertia log(1 + past visits of s to r), popularity log(1 + past visits to r), nearness −log(1 + d/1 km), as the engine
    states them, over the senders and receivers that appear in the record; every pair at risk (dyadic) or the sender's pairs alone
    (receiver choice: Stadtfeld and Block 2017's second step, which conditions on who acts)."""
    senders = sorted({r for _, r, _ in visits})
    receivers = sorted({w for _, _, w in visits})
    place = {x["id"]: x["place"] for x in residents + works}
    near = np.array([[-math.log1p(km(place[s], place[r])) for r in receivers] for s in senders])
    si = {s: i for i, s in enumerate(senders)}
    ri = {r: j for j, r in enumerate(receivers)}
    count = np.zeros((len(senders), len(receivers)))
    X, chosen = [], []
    for _, s, r in visits:
        a, b = si[s], ri[r]
        inertia = np.log1p(count)
        popularity = np.broadcast_to(np.log1p(count.sum(axis=0)), count.shape)
        if conditioned:
            x = np.stack([inertia[a], popularity[a], near[a]], axis=1)
            X.append(x)
            chosen.append(b)
        else:
            x = np.stack([inertia.ravel(), popularity.ravel(), near.ravel()], axis=1)
            X.append(x)
            chosen.append(a * len(receivers) + b)
        count[a, b] += 1
    return conditional_logit(X, chosen, ["inertia", "popularity", "nearness"])


def replications(c: dict, n_rep: int) -> dict:
    """The template's residents and the works they visited; the visits drawn again by either process, n_rep times each."""
    ents = {e["id"]: e for e in c["entities"]}
    visits = [a for a in c["attestations"] if a["relation"] == "visits"]
    residents = [ents[r] for r in sorted({a["subject"] for a in visits})]
    works = [ents[w] for w in sorted({a["object"] for a in visits})]
    residents = [{k: e[k] for k in ("id", "kind", "name", "place")} for e in residents]
    works = [{k: e[k] for k in ("id", "kind", "name", "place")} for e in works]
    rows = []
    for k in range(n_rep):
        for first in ("pair", "sender"):
            v = draw_visits(residents, works, 640, 20261205 + k, first)
            engine = lg.model(visits_corpus(residents, works, v), statistics=["inertia", "popularity"], relations=["visits"], nearness=True, layer=ALL)
            eng = {x["name"]: {"beta": x["beta"], "se": x["se"]} for x in engine["coefficients"]}
            dy = fit_numpy(residents, works, v, conditioned=False)
            rc = fit_numpy(residents, works, v, conditioned=True)
            rows.append({"replication": k, "process": first, "engine_dyadic": eng, "numpy_dyadic": dy, "numpy_receiver_choice": rc,
                         "engine_log_likelihood": engine["log_likelihood"]})
        print(f"  replication {k + 1}/{n_rep}", flush=True)

    def summary(process: str, fit: str) -> dict:
        out = {}
        for name in ("inertia", "popularity", "nearness"):
            b = np.array([r[fit][name]["beta"] for r in rows if r["process"] == process])
            s = np.array([r[fit][name]["se"] for r in rows if r["process"] == process])
            cover = np.mean(np.abs(b - TRUE[name]) <= 1.96 * s)
            out[name] = {"mean": float(b.mean()), "sd": float(b.std(ddof=1)), "mean_se": float(s.mean()), "coverage_95": float(cover)}
        return out

    agree = max(abs(r["engine_dyadic"][n]["beta"] - r["numpy_dyadic"][n]["beta"]) for r in rows for n in ("inertia", "popularity", "nearness"))
    return {"residents": len(residents), "works": len(works), "visits": 640, "replications": n_rep, "true": TRUE,
            "engine_against_numpy_largest_difference": agree,
            "summary": {p: {f: summary(p, f) for f in ("engine_dyadic", "numpy_dyadic", "numpy_receiver_choice")} for p in ("pair", "sender")},
            "rows": rows}


# ---- the record ----------------------------------------------------------------------------------------------------------------

def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--replications", type=int, default=30)
    args = ap.parse_args()
    RESULTS.mkdir(exist_ok=True)
    lg.build()
    product = json.loads(PRODUCT.read_text(encoding="utf-8"))
    V: dict = {}

    # 1. the corpus
    c, notes, held = lay_out()
    checked = lg.check(c)
    c = checked.get("corpus", c)
    items = c["items"]
    V["corpus"] = {
        "entities": len(c["entities"]), "items": len(items), "attestations": len(c["attestations"]), "materials": len(c["materials"]),
        "languages_declared": len(c.get("languages", [])), "protocols": len(c.get("protocols", [])), "consents": len(c.get("consents", [])),
        "faults": len(checked.get("faults", [])), "schema_problems": len(checked.get("problems", [])),
        "items_by_kind": dict(Counter(i["kind"] for i in items)), "items_by_origin": dict(Counter(i["origin"] for i in items)),
        "entities_by_kind": dict(Counter(e["kind"] for e in c["entities"])),
        "attestations_by_relation": dict(Counter(a["relation"] for a in c["attestations"])),
        "artworks_in_catalogue": len(product["artworks"]), "notes": notes,
        "holdings": {h["name"]: {"media_type": h["media_type"], "bytes": h["bytes"]} for h in held.values()},
        "sha256": hashlib.sha256(json.dumps(c, sort_keys=True, ensure_ascii=False).encode()).hexdigest(),
    }
    (RESULTS / "check.json").write_text(json.dumps({k: v for k, v in checked.items() if k != "corpus"}, indent=1, ensure_ascii=False), encoding="utf-8")
    print("corpus:", {k: V["corpus"][k] for k in ("entities", "items", "attestations", "materials", "faults")}, flush=True)

    # 2. readings of relations
    def read(rel, s, o, at, layer=None):
        r = lg.relation(c, rel, s, o, at=at, layer=layer if layer is not None else ALL)
        return {"at": at, "state": r["reading"]["state"], "by_inertia": r["reading"]["by_inertia"], "for": r["reading"].get("for", []),
                "against": r["reading"].get("against", []), "standing": r.get("standing")}
    V["readings"] = {
        "ana_loves_flinders": [read("loves", "ana", "art-011", t) for t in ("2025-12-01", "2026-03-15", "2026-04-15", "2026-07-01", "2026-12-31")],
        "ben_loves_340": [read("loves", "ben", "art-340", t) for t in ("2022-06-01", "2024-06-01", "2026-05-01", "2026-06-15", "2026-09-01")],
        "giulia_likes_356": [read("likes", "giulia", "art-356", t) for t in ("2002-06-01", "2010-01-01", "2025-11-01")],
        "ana_default_layer": read("loves", "ana", "art-011", "2026-07-01", layer={}),
        "ben_horizon_one_year": read("loves", "ben", "art-340", "2025-06-01", layer=ALL | {"horizon_days": 365}),
    }
    whole = lg.relation(c, "loves", "ana", "art-011", layer=ALL)
    V["readings"]["ana_spans"] = whole.get("spans")
    V["readings"]["ben_spans"] = lg.relation(c, "loves", "ben", "art-340", layer=ALL).get("spans")
    for key in ("ana_loves_flinders", "ben_loves_340"):
        print(key, [(r["at"], r["state"], r["by_inertia"]) for r in V["readings"][key]], flush=True)

    # 3. the reader's view
    def sees(reader, at, item="conv-ben"):
        v = lg.view(c, reader, at)
        shown = any(i["id"] == item for i in v["corpus"]["items"])
        return {"reader": reader, "at": at, "shown": shown, "why_withheld": v.get("withheld", {}).get(item), "place": v.get("places", {}).get(item),
                "items_shown": len(v["corpus"]["items"]), "exportable": v.get("exportable")}
    V["views"] = [sees({"id": "visitor"}, "2026-07-20"), sees({"id": "cousin", "roles": ["family"]}, "2026-07-20"),
                  sees({"id": "cousin", "roles": ["family"]}, "2026-11-20"), sees({"id": "keeper", "keeper": True}, "2026-11-20")]

    # 4. the landscape
    names = {e["id"]: i[7:] for e in c["entities"] if e["kind"] == "language" for i in e.get("identifiers") or [] if i.startswith("census:")}
    census = {lid: product["shares"][cat] for lid, cat in names.items() if cat in product["shares"]}
    real = lg.landscape(c, selection={"kinds": ["sign"], "made": False}, census=census, language="und", resolution=9, order=1)
    made = lg.landscape(c, selection={"kinds": ["sign"], "made": True}, census=census, language="telari", resolution=9, order=1)
    texts = lg.landscape(c, selection={"kinds": ["utterance", "conversation"], "made": True}, census=census, resolution=9, order=1)
    (RESULTS / "landscape.json").write_text(json.dumps({"signs_attested": real, "signs_with_made": made, "speech_with_made": texts}, indent=1, ensure_ascii=False), encoding="utf-8")
    V["landscape"] = {"signs_attested": {"visibility": real["visibility"], "diversity": real["diversity"]},
                      "signs_with_made": {"visibility": made["visibility"], "diversity": made["diversity"]},
                      "speech_with_made": {"visibility": texts["visibility"], "diversity": texts["diversity"]},
                      "census_english_only": product["shares"]["English only"], "census_mandarin": product["shares"]["Chinese languages: Mandarin"],
                      "census_persons_stated": product["stated"], "inscriptions_in_catalogue": sum(1 for a in product["artworks"] if a.get("inscription"))}

    # 5. shift
    obs = []
    for y in ("2011", "2016", "2021"):
        lang = eng = 0.0
        for s in product["series"]:
            for row in (s["years"].get(y) or {}).values():
                if row.get("name") == "Chinese languages: Mandarin":
                    lang += row["persons"]
                if row.get("name") == "Uses English only":
                    eng += row["persons"]
        obs.append({"t": int(y), "mandarin": lang, "english_only": eng, "share": lang / (lang + eng)})
    fit3 = lg.shift_fit([(o["t"], o["share"]) for o in obs], fix_a=True, a=1.31, s=0.45, c=0.1)
    fit2 = lg.shift_fit([(o["t"], o["share"]) for o in obs], fix_a=False, a=1.31, s=0.45, c=0.1)
    paths = {f"s={s}": lg.shift_run(list(range(2011, 2062)), obs[0]["share"], t0=2011, a=1.31, s=s, c=0.1) for s in (0.3, 0.45, 0.5, 0.55)}
    shares = [o["share"] for o in obs]
    monotone = all(a <= b for a, b in zip(shares, shares[1:])) or all(a >= b for a, b in zip(shares, shares[1:]))
    V["shift"] = {"observations": obs, "sa2s": len(product["series"]), "monotone": monotone, "fit_a_fixed": {k: fit3[k] for k in ("identified", "note", "parameters", "rmse") if k in fit3},
                  "fit_a_free": {k: fit2[k] for k in ("identified", "note", "parameters", "rmse") if k in fit2},
                  "paths": {k: {"x2061": p["path"][-1]["x"] if isinstance(p["path"][-1], dict) else p["path"][-1], "fixed_points": p["fixed_points"]} for k, p in paths.items()}}
    (RESULTS / "shift.json").write_text(json.dumps({"observations": obs, "fit_a_fixed": fit3, "fit_a_free": fit2, "paths": paths}, indent=1), encoding="utf-8")
    print("shift:", [round(o["share"], 4) for o in obs], fit3.get("identified"), flush=True)

    # 6. the relational dynamics of the template
    stats = {"inertia+popularity": ["inertia", "popularity"], "inertia+popularity+activity+recency": ["inertia", "popularity", "activity", "recency"]}
    models = {}
    for label, st in stats.items():
        for near in (False, True):
            m = lg.model(c, statistics=st, relations=["visits"], nearness=near, train_share=0.8, layer=ALL)
            models[label + ("+nearness" if near else "")] = m
    V["dynamics"] = {"models": {k: {"coefficients": m["coefficients"], "events": m["events"], "log_likelihood": m["log_likelihood"],
                                    "null_log_likelihood": m["null_log_likelihood"], "held_out": m.get("held_out"), "largest_risk_set": m["largest_risk_set"],
                                    "senders": len(m["senders"]), "receivers": len(m["receivers"])} for k, m in models.items()}}
    m = models["inertia+popularity+nearness"]
    print("model:", [(x["name"], round(x["beta"], 3), round(x["se"], 3)) for x in m["coefficients"]], m.get("held_out"), flush=True)
    ents = {e["id"]: e for e in c["entities"]}
    when = {i["id"]: (i["when"]["start"] if isinstance(i["when"], dict) else datetime.fromisoformat(i["when"].replace("Z", "+00:00")).timestamp()) for i in items if i.get("when")}
    vis = [a for a in c["attestations"] if a["relation"] == "visits"]
    residents = [ents[r] for r in sorted({a["subject"] for a in vis})]
    works = [ents[w] for w in sorted({a["object"] for a in vis})]
    template_visits = sorted((when[a["item"]], a["subject"], a["object"]) for a in vis)
    cut = int(math.floor(0.8 * len(template_visits)))
    V["dynamics"]["numpy_dyadic_on_template_train"] = fit_numpy(residents, works, template_visits[:cut], conditioned=False)
    V["dynamics"]["numpy_receiver_choice_on_template_train"] = fit_numpy(residents, works, template_visits[:cut], conditioned=True)

    tl = lg.timeline(c, "2025-01-01", "2026-12-31", steps=24, layer=ALL | {"horizon_days": 180}, relations=["visits"])
    tl_all = lg.timeline(c, "2025-01-01", "2026-12-31", steps=24, layer=ALL, relations=["loves", "likes", "dislikes", "remembers"])
    (RESULTS / "timeline.json").write_text(json.dumps({"visits_horizon_180": tl, "stances": tl_all}, indent=1), encoding="utf-8")
    V["dynamics"]["timeline_visits_horizon_180"] = tl.get("snapshots", tl)
    lives180 = lg.lives(c, "2026-11-30", relations=["visits"], layer=ALL | {"horizon_days": 180})
    lives90 = lg.lives(c, "2026-11-30", relations=["visits"], layer=ALL | {"horizon_days": 90})
    stance = lg.lives(c, "2026-11-30", relations=["loves", "likes"], layer=ALL)
    (RESULTS / "lives.json").write_text(json.dumps({"visits_horizon_180": lives180, "visits_horizon_90": lives90, "stances": stance}, indent=1), encoding="utf-8")

    def lives_summary(L):
        ls = L["lives"]
        return {"lives": len(ls), "ended": sum(1 for x in ls if x["ended"]), "median_days": L["survival"]["median_days"]}
    V["dynamics"]["lives"] = {"visits_horizon_180": lives_summary(lives180), "visits_horizon_90": lives_summary(lives90), "stances": lives_summary(stance)}
    fld = lg.field(c, "2026-06-01", resolution=9, relations=["visits"], layer=ALL | {"horizon_days": 180})
    (RESULTS / "field.json").write_text(json.dumps(fld, indent=1), encoding="utf-8")
    V["dynamics"]["field"] = {k: fld[k] for k in fld if k != "cells"} | {"cells": len(fld.get("cells", []))}
    print("lives:", V["dynamics"]["lives"], "field:", V["dynamics"]["field"], flush=True)

    # 7. which process drew the record
    rep = replications(c, args.replications)
    (RESULTS / "replications.json").write_text(json.dumps(rep, indent=1), encoding="utf-8")
    V["replications"] = {k: v for k, v in rep.items() if k != "rows"}
    for p in ("pair", "sender"):
        for f in ("engine_dyadic", "numpy_receiver_choice"):
            s = rep["summary"][p][f]["nearness"]
            print(f"  {p:6s} {f:22s} nearness {s['mean']:.3f} ± {s['sd']:.3f} (coverage {s['coverage_95']:.2f})", flush=True)

    # 8. the made language
    tel = next(l for l in c["languages"] if l["id"] == "telari")
    motto = next(i for i in items if i["id"] == "telari-motto")
    parsed = lg.parse(tel, motto["text"])
    drawn = [i for i in items if i.get("origin") == "generated"]
    again = [lg.generate(tel, seed=i["seed"], count=1)["sentences"][0] for i in drawn]
    fam = lg.family(c["languages"], distance="ldnd")
    coined = lg.coin(tel, count=8, seed=7)
    V["language"] = {"phonemes": len(tel["inventory"]), "lexicon": len(tel["lexicon"]), "productions": len(tel["syntax"]["productions"]),
                     "motto": motto["text"], "motto_bracketed": parsed.get("bracketed"), "motto_gloss": parsed.get("gloss"),
                     "motto_log_probability": parsed.get("log_probability"),
                     "drawn": len(drawn), "drawn_again_identical": all(a["text"] == i["text"] and a["language_digest"] == i["generator_digest"] for a, i in zip(again, drawn)),
                     "family": fam, "coined": coined.get("words", coined)}
    (RESULTS / "values.json").write_text(json.dumps(V, indent=1, ensure_ascii=False), encoding="utf-8")
    print("written", RESULTS / "values.json")


if __name__ == "__main__":
    main()
