"""Writes numbers.tex and the figures' data: every number the paper reports, read from the case record
(research/experiments/2026-11-26-koinonia-cases), with each run's behaviour journal verified and each community's chronicle
replayed against its seals. What the text says in words about the results is held to them below, so that a change of a
result stops the build.

    python values.py
"""
from __future__ import annotations

import json
import sys
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
RECORD = ROOT / "research" / "experiments" / "2026-11-26-koinonia-cases"
sys.path[:0] = [str(ROOT / "applications" / "koinonia"), str(ROOT / "api" / "python")]

from koinonia import behaviour  # noqa: E402

V: dict[str, str] = {}
FIG = HERE / "figures"
FIG.mkdir(exist_ok=True)
ARRANGEMENTS = ("gift", "credit", "transferable credit", "cleared credit", "provision", "provision with duty")


def data_of(run: Path) -> Path:
    return run / "data" if (run / "data" / "society.json").is_file() else run


def load(name: str) -> dict | None:
    run = RECORD / name
    if not run.is_dir():
        return None
    d = data_of(run)
    out = {"name": name, "society": json.loads((d / "society.json").read_text(encoding="utf-8")),
           "rounds": [json.loads(x) for x in (d / "rounds.jsonl").read_text(encoding="utf-8").splitlines()],
           "summary": json.loads((d / "summary.json").read_text(encoding="utf-8")),
           "behaviour": behaviour.entries_of(d / "behaviour.jsonl")}
    return out


def setv(key: str, value) -> None:
    if isinstance(value, float):
        value = f"{value:.2f}"
    V[key] = str(value)


def league_of(soc: dict) -> dict | None:
    return next((c for c in soc["communities"] if c["preset"] in ("first-league", "league")), None)


def left(soc: dict, owner: str | None = None) -> int:
    return sum(1 for b in soc["work"]["batches"] if not b.get("settled") and (owner is None or b.get("owner", "commons") == owner))


def services(soc: dict, provider: str | None = None, target: str | None = None) -> int:
    return sum(1 for v in soc["work"]["services"].values() if (provider is None or v["provider"] == provider) and (target is None or v["target"] == target))


def sequence(soc: dict) -> list[tuple[int, str, str]]:
    """The changes of arrangement the league's council enacted: (round, arrangement, proposer's community), in order. An
    enactment of the arrangement already in force (a second proposal of it, considered after the first was enacted) is a
    reaffirmation, not a change, and is left out."""
    lg = league_of(soc)
    if lg is None:
        return []
    texts = {a["fields"].get("id"): (a["fields"].get("change.compact", ""), a["author"]) for a in lg["record"] if a["kind"] == "propose"}
    out, current = [], soc["work"]["regime"]
    for a in lg["record"]:
        if a["kind"] == "amend" and a["fields"].get("id") in texts:
            text, author = texts[a["fields"]["id"]]
            word = text[len("circulation: "):].split(" (")[0]
            if word != current:
                out.append((a["turn"], word, author.split("/")[0]))
                current = word
    return out


def outstanding_series(soc: dict, n: int) -> list[int]:
    lg = league_of(soc)
    delta = [0] * (n + 2)
    for a in (lg or {}).get("record", []):
        f = a["fields"]
        if a["kind"] == "commit" and f.get("matter") == "service":
            delta[a["turn"]] += 1
        elif a["kind"] in ("accept", "release") and f.get("id", "").startswith("s-"):
            delta[a["turn"]] -= 1
    out, level = [], 0
    for t in range(n + 1):
        level += delta[t]
        out.append(level)
    return out


def votes(soc: dict) -> list[dict]:
    lg = league_of(soc)
    return [{"turn": a["turn"], "who": a["author"].split("/")[0], "id": a["fields"].get("id"), "value": a["fields"].get("value")}
            for a in (lg or {}).get("record", []) if a["kind"] == "vote"]


def quotes(run: dict) -> list[dict]:
    """The envoys' recorded words and reasons, from the behaviour journal: what each chose and why, and what each said."""
    out = []
    for e in run["behaviour"]:
        if e["what"] == "decide" and e["data"].get("chose") and e["who"].endswith("/envoy"):
            out.append({"turn": e["turn"], "who": e["who"], "chose": e["data"]["chose"]["chose"], "why": e["data"]["chose"]["why"]})
    return out


# ---- the catalogue ---------------------------------------------------------------------------------------------------------------
setv("catalogue-entries", sum(1 for _ in (ROOT / "domains" / "urban-science" / "indicators" / "catalogue.tsv").open(encoding="utf-8")) - 1)

# ---- verification of every run ---------------------------------------------------------------------------------------------------
runs = sorted(p.name for p in RECORD.iterdir() if p.is_dir() and p.name != "figures")
loaded = {n: load(n) for n in runs}
entries_total, holds_all = 0, True
from science import communities  # noqa: E402

replays_all, chronicles = True, 0
for n, run in loaded.items():
    b = run["behaviour"]
    entries_total += len(b)
    told = run["summary"].get("journal", {})  # verified against the head and count the run kept, so that a truncation is found
    v = behaviour.verify(b, head=told.get("head"), count=told.get("entries")) if b else {"holds": False}
    holds_all = holds_all and v["holds"]
    soc = run["society"]
    parties = [{k: p[k] for k in ("id", "kind", "controller", "provider")} for p in soc["parties"].values()]
    kept_heads = run["summary"].get("communities", {})
    for c in soc["communities"]:  # replayed from its record, each chronicle must admit every act again and reach the head the run kept
        again = communities.run(c["constitution"], parties, c["record"])
        same_head = again["head"]["root"] == kept_heads.get(c["name"], {}).get("head", {}).get("root")
        replays_all = replays_all and same_head and all(o["admitted"] for o in again["outcomes"])
        if not same_head:
            print(f"{n}: {c['name']} does not reach the head the run kept")
        chronicles += 1
setv("runs", len(runs))
setv("journal-entries", f"{entries_total:,}")
setv("chronicles", chronicles)
assert holds_all, "a behaviour journal does not hold"
assert replays_all, "a chronicle does not replay as it was kept"
setv("verified", "every seal holds")

# ---- two communities ---------------------------------------------------------------------------------------------------------------
two = loaded.get("two-claude")
if two:
    soc, w = two["society"], two["summary"]["work"]
    setv("two-entries", w["entries"]); setv("two-rounds", two["summary"]["rounds"]); setv("two-usd", two["summary"]["usd this run"])
    setv("two-agreed", w["agreed"]); setv("two-adjudicated", w["adjudicated"]); setv("two-holds", w["holds"]); setv("two-fault", w["fault"]); setv("two-open", w["open"])
    setv("two-pending", w["disputes open"])
    # the text says every open finding is a dispute still under adjudication when the run reached its limit of rounds
    assert w["open"] == w["disputes open"] and two["summary"]["rounds"] == 45, "the two-community run differs from what the text says"
    rule_over = model_over = rule_upheld = model_upheld = 0
    for d in soc["work"]["disputes"]:
        adj = (d.get("adjudication") or {}).get("verdict")
        for v in d["verdicts"]:
            if v["verdict"] in ("fault", "doubt"):
                is_rule = v["provider"] == "rule"
                if adj == v["verdict"]:
                    rule_upheld += is_rule; model_upheld += not is_rule
                elif adj is not None:
                    rule_over += is_rule; model_over += not is_rule
    setv("two-rule-overruled", rule_over); setv("two-rule-upheld", rule_upheld)
    setv("two-model-overruled", model_over); setv("two-model-upheld", model_upheld)
    setv("two-calls", sum(a["tally"]["calls"] for a in soc["agents"].values()))
    notes = [e for e in two["behaviour"] if e["what"] == "act" and e["data"].get("kind") == "say"]
    setv("two-notes", len(notes))

# ---- the triangle -------------------------------------------------------------------------------------------------------------------
series = {}
for arr in ARRANGEMENTS[:5]:
    run = loaded.get(f"three-60-{arr.replace(' ', '-')}-stand-in")
    if not run:
        continue
    soc, acc, key = run["society"], run["summary"]["circulation"], "tri-" + arr.replace(" ", "-")
    setv(f"{key}-rounds", run["summary"]["rounds"]); setv(f"{key}-left", left(soc)); setv(f"{key}-services", acc["services"])
    setv(f"{key}-entered", acc["debts entered"]); setv(f"{key}-repaid", acc["repaid in kind"]); setv(f"{key}-bypassing", acc["paid by assignment"]); setv(f"{key}-setoff", acc["set off"])
    setv(f"{key}-cleared", acc["cleared around cycles"]); setv(f"{key}-assigned", acc["assignments"]); setv(f"{key}-outstanding", acc["debts outstanding"])
    setv(f"{key}-withheld", sum(acc["withheld"].values()))
    series[arr] = outstanding_series(soc, len(run["rounds"]))
n = max(len(v) for v in series.values())
with (FIG / "triangle-debts.dat").open("w", encoding="utf-8") as f:
    f.write("round " + " ".join(a.replace(" ", "") for a in series) + "\n")
    for t in range(n):
        f.write(f"{t} " + " ".join(str(v[t] if t < len(v) else v[-1]) for v in series.values()) + "\n")
assert int(V["tri-credit-left"]) > 0 and all(int(V[f"tri-{a}-left"]) == 0 for a in ("gift", "transferable-credit", "cleared-credit", "provision"))
assert int(V["tri-transferable-credit-assigned"]) > 0 and int(V["tri-cleared-credit-cleared"]) > 0 and int(V["tri-cleared-credit-assigned"]) == 0

# ---- the free rider and the polity, for each declared free rider --------------------------------------------------------------------
FOUR = ("gift", "credit", "transferable credit", "cleared credit", "provision with duty")
rows = {}
for rider in ("reacts", "reads-standing"):
    for arr in FOUR:
        run = loaded.get(f"four-96-{rider}-{arr.replace(' ', '-')}-stand-in")
        if not run:
            continue
        soc, key = run["society"], f"four-{rider}-" + arr.replace(" ", "-")
        polity_total = sum(1 for b in soc["work"]["batches"] if b.get("owner") == "polity")
        setv("four-polity-batches", polity_total)
        settled = polity_total - left(soc, "polity")
        lg = league_of(soc)
        attested = sum(int(a["fields"].get("value", 0)) for a in lg["record"] if a["kind"] == "attest" and a["fields"].get("object") == "cooperative")
        setv(f"{key}-rounds", run["summary"]["rounds"]); setv(f"{key}-polity-settled", settled); setv(f"{key}-guild-left", left(soc, "guild"))
        setv(f"{key}-abroad", services(soc, provider="cooperative")); setv(f"{key}-attested", attested)
        setv(f"{key}-withheld", sum(soc["work"]["withheld"].values())); setv(f"{key}-assigned", run["summary"]["circulation"]["assignments"])
        setv(f"{key}-done", "done" if left(soc) == 0 else f"{left(soc)} left")
        rows[(rider, arr)] = (settled, services(soc, provider="cooperative"))
        assert not any(a["fields"].get("object") == "polity" for a in lg["record"] if a["kind"] == "attest"), "the notary attested the polity"
with (FIG / "four-bars.dat").open("w", encoding="utf-8") as f:
    f.write("x reactspolity reactsabroad standingpolity standingabroad\n")  # x: the arrangement's place, 1 to 5, in the order of FOUR
    for i, arr in enumerate(FOUR, start=1):
        a, b = rows.get(("reacts", arr), (0, 0)), rows.get(("reads-standing", arr), (0, 0))
        f.write(f"{i} {a[0]} {a[1]} {b[0]} {b[1]}\n")
P = int(V["four-polity-batches"])
for rider in ("reacts", "reads-standing"):  # what the text says of both free riders
    k = f"four-{rider}-"
    assert int(V[k + "gift-abroad"]) == 0 and int(V[k + "gift-polity-settled"]) == 0
    assert int(V[k + "credit-abroad"]) > 0 and 0 < int(V[k + "credit-polity-settled"]) < P
    assert int(V[k + "cleared-credit-abroad"]) > 0 and int(V[k + "cleared-credit-polity-settled"]) < P
assert int(V["four-reacts-transferable-credit-abroad"]) == 0
assert int(V["four-reads-standing-provision-with-duty-polity-settled"]) == P
assert int(V["four-reacts-provision-with-duty-polity-settled"]) < int(V["four-reacts-credit-polity-settled"]) + 2

# ---- envoys deciding ---------------------------------------------------------------------------------------------------------------
envoy_runs = {}
usd_total = 0.0
for name, run in loaded.items():
    if "envoys" not in name:
        continue
    soc = run["society"]
    usd_total += run["summary"]["usd this run"]
    seq = sequence(soc)
    envoy_runs[name] = {"seq": seq, "final": run["summary"]["circulation"]["in force"], "start": soc["work"]["regime"],
                        "debts": run["summary"]["circulation"]["debts outstanding"], "rounds": run["summary"]["rounds"], "left": left(soc),
                        "usd": run["summary"]["usd this run"], "votes": votes(soc), "quotes": quotes(run),
                        "assigned": run["summary"]["circulation"]["assignments"], "cleared": run["summary"]["circulation"]["cleared around cycles"]}
    key = name.replace("three-envoys-", "env3-").replace("four-envoys-", "env4-")
    setv(f"{key}-final", envoy_runs[name]["final"]); setv(f"{key}-changes", len(seq)); setv(f"{key}-debts", envoy_runs[name]["debts"])
    setv(f"{key}-rounds", envoy_runs[name]["rounds"]); setv(f"{key}-left", envoy_runs[name]["left"]); setv(f"{key}-usd", envoy_runs[name]["usd"])
    setv(f"{key}-sequence", " $\\to$ ".join([envoy_runs[name]["start"]] + [s[1] for s in seq]))
    if name.startswith("four-envoys"):
        setv(f"{key}-polity-settled", sum(1 for b in soc["work"]["batches"] if b.get("owner") == "polity") - left(soc, "polity"))
        setv(f"{key}-abroad", services(soc, provider="cooperative"))
    n_r = run["summary"]["rounds"]
    with (FIG / f"{key}.dat").open("w", encoding="utf-8") as f:
        f.write("round debts settled\n")
        for t, (d, r) in enumerate(zip(outstanding_series(soc, n_r), [0] + [x["work"]["holds"] + x["work"]["fault"] for x in run["rounds"]])):
            f.write(f"{t} {d} {r / 10:.1f}\n")
    spans, current, since = [], envoy_runs[name]["start"], 0
    for t, word, _ in seq:
        spans.append((since, t, current)); current, since = word, t
    spans.append((since, n_r, current))
    (FIG / f"{key}-spans.tex").write_text("".join(f"\\span{{{a}}}{{{b}}}{{{w}}}\n" for a, b, w in spans), encoding="utf-8")
(HERE / "envoys.json").write_text(json.dumps(envoy_runs, ensure_ascii=False, indent=1), encoding="utf-8")
setv("envoy-usd", usd_total)
from_credit = [r for n, r in envoy_runs.items() if n.startswith("three-envoys-from-credit")]
from_gift = [r for n, r in envoy_runs.items() if n.startswith("three-envoys-from-gift")]
setv("env3-credit-runs", len(from_credit)); setv("env3-gift-runs", len(from_gift))
setv("env3-credit-moved", sum(1 for r in from_credit if r["seq"]))
setv("env3-credit-ended-without-debt", sum(1 for r in from_credit if r["debts"] == 0))
setv("env3-gift-kept", sum(1 for r in from_gift if not r["seq"]))
setv("env3-gift-credit-appeared", sum(1 for r in from_gift if any("credit" in s[1] for s in r["seq"])))
setv("env3-gift-finals", ", ".join(sorted(Counter(r["final"] for r in from_gift).elements())))
setv("env3-usd", sum(r["usd"] for n, r in envoy_runs.items() if n.startswith("three-envoys")))
setv("env4-usd", sum(r["usd"] for n, r in envoy_runs.items() if n.startswith("four-envoys")))
assert all(r["debts"] == 0 for r in from_credit) and all(r["seq"] for r in from_credit), "the text says every run from credit left it, with no debt left"
assert int(V["env3-gift-credit-appeared"]) == 0, "the text says no credit appeared from gift"
four_runs = [(n, r) for n, r in envoy_runs.items() if n.startswith("four-envoys")]
assert len(four_runs) == 3 and all(r["left"] == 0 and r["final"] == "provision with duty" for _, r in four_runs), \
    "the text says every run of the fourth case ended in provision with duty with all work done"
proposed = [q["chose"] for _, r in four_runs for q in r["quotes"]]
assert not any(isinstance(c, list) and any(x in ("propose credit", "propose transferable credit") for x in c) for c in proposed), \
    "the text says no envoy of the fourth case proposed credit"
assert all(int(V[n.replace("four-envoys-", "env4-") + "-polity-settled"]) == int(V["four-polity-batches"]) for n, _ in four_runs)
setv("env3-credit-finals", ", ".join(sorted(Counter(r["final"] for r in from_credit).elements())))
assert len({r["final"] for r in from_credit}) == 1, "the text says every run from credit ended in one arrangement"
setv("env3-credit-final", from_credit[0]["final"])
setv("env3-credit-via-transferable", sum(1 for r in from_credit if any(s[1] == "transferable credit" for s in r["seq"])))
setv("env3-credit-assigned", sum(r["assigned"] for r in from_credit))

# ---- spending ---------------------------------------------------------------------------------------------------------------------
claude_runs = [r for n, r in loaded.items() if r["summary"]["usd this run"] > 0]
setv("claude-runs", len(claude_runs))
setv("claude-usd", sum(r["summary"]["usd this run"] for r in claude_runs))

# ---- the case of a book written by communities (ADR 0172) ---------------------------------------------------------------------
BOOK = ROOT / "research" / "experiments" / "2026-11-26-koinonia-book"
bk = json.loads((BOOK / "summary.json").read_text(encoding="utf-8"))
bsoc = json.loads((BOOK / "book-run" / "data" / "society.json").read_text(encoding="utf-8"))
bjournal = behaviour.entries_of(BOOK / "book-run" / "data" / "behaviour.jsonl")
assert behaviour.verify(bjournal, bsoc["journal"]["head"], bsoc["journal"]["entries"])["holds"], "the book's journal does not hold"
ch = bk["conference"]["charter"]
setv("book-rounds", bk["rounds"]); setv("book-agents", bk["agents"]); setv("book-journal", bk["journal entries"])
setv("book-charters", len(bk["conference"]["charters proposed"])); setv("book-founded", bk["conference"]["founded at"])
setv("book-coordination", ch["coordination"]); setv("book-infrastructure", ch["infrastructure"]); setv("book-evaluation", ch["evaluation"]); setv("book-book-rule", ch["book"])
assert all(v == "ratified" for v in bk["conference"]["ratifications"].values()), "the text says every community ratified the charter"
o = bk["outline"]
setv("book-chapters", o["chapters"]); setv("book-sections", o["sections"]); setv("book-pages", o["allotment"]["pages"]); setv("book-funded", len(o["allotment"]["funded"]))
setv("book-amendments", len(o["amendments"])); setv("book-amendments-passed", sum(1 for a in o["amendments"].values() if a["status"].startswith("passed")))
panel = [c for c in bk["changes of rules"] if (c["compact"] or "").startswith("evaluation: panel") and c["enacted"]]
assert panel and panel[0]["by"] == "guild/envoy", "the text says the guild's envoy proposed the panel"
setv("book-panel-proposed", panel[0]["turn"]); setv("book-panel-enacted", panel[0]["enacted"])
st = bk["sections"]["by stage"]
book_unwritten = len(bsoc["book"]["call"]["unwritten"])
book_withdrawn = st.get("withdrawn", 0) - book_unwritten
setv("book-adopted", st.get("adopted", 0)); setv("book-withdrawn", book_withdrawn); setv("book-unwritten", book_unwritten); setv("book-proposals", st.get("proposals", 0))
assert st.get("adopted", 0) + st.get("withdrawn", 0) + st.get("proposals", 0) == o["sections"], "every section is adopted, withdrawn, unwritten or a proposal"
setv("book-versions", bk["sections"]["versions"]); setv("book-results", bk["sections"]["results kept"]); setv("book-words", bk["sections"]["words adopted"])
setv("book-corrected", bk["sections"]["corrected"]); setv("book-errata", bk["sections"]["with errata"])
rv = bk["reviews"]
setv("book-reviews", rv["count"])
setv("book-reviews-revise", sum(v for k, v in rv["by model and recommendation"].items() if k.endswith(" revise")))
setv("book-reviews-minor", sum(v for k, v in rv["by model and recommendation"].items() if k.endswith(" minor")))
setv("book-reviews-adopt", sum(v for k, v in rv["by model and recommendation"].items() if k.endswith(" adopt")))
setv("book-major-inference", rv["faults by severity and statement"].get("major S3", 0))
assert int(V["book-major-inference"]) == max(v for k, v in rv["faults by severity and statement"].items() if k.startswith("major")), "inference is the commonest major fault"
au = bk["audits"]
setv("book-audited", au["numbers checked"]); setv("book-audit-wrong", au["wrong"]); setv("book-reopened", au["reopened"])
pe = bk["petitions"]
setv("book-petitions", pe["count"])
setv("book-petitions-data", sum(v for k, v in pe["by kind and status"].items() if k.startswith("data")))
setv("book-petitions-tools", sum(v for k, v in pe["by kind and status"].items() if k.startswith("tool")))
setv("book-tools-admitted", len(bk["tools admitted"]))
setv("book-tools-unsound", sum(v for k, v in pe["by kind and status"].items() if k == "tool found unsound"))
setv("book-tools-declined", sum(v for k, v in pe["by kind and status"].items() if k == "tool declined by the envoy"))
setv("book-tools-uncarried", sum(v for k, v in pe["by kind and status"].items() if k == "tool petitioned"))
assert int(V["book-tools-admitted"]) == sum(v for k, v in pe["by kind and status"].items() if k == "tool admitted")
setv("book-usd", f"{bk['usd']:.2f}"); setv("book-usd-writing", f"{bk['cost by role']['writer']['usd']:.2f}"); setv("book-usd-reviewing", f"{bk['cost by role']['reviewer']['usd']:.2f}")
setv("book-interventions", len(bk["interventions"]))
setv("book-interventions-maker", sum(1 for i in bk["interventions"] if i["by"] == "the case's maker"))
setv("book-interventions-user", sum(1 for i in bk["interventions"] if i["by"] == "the user"))
setv("book-ended", bsoc["book"]["call"]["ended"]["first refused"])
assert not bk["book adopted"], "the text says the book was not adopted as a whole"
log = ROOT / "docs" / "reports" / "2026-11-26-koinonia-book" / ".build" / "xelatex-pass-2.txt"
import re as _re
raw = log.read_bytes() if log.is_file() else b""
text = raw.decode("utf-16") if raw[:2] in (bytes([0xFF, 0xFE]), bytes([0xFE, 0xFF])) else raw.decode("utf-8", errors="replace")  # PowerShell writes UTF-16
pages = _re.search(r"\((\d+) pages\)", text)
assert pages, "the book has not been built"
setv("book-pdf-pages", pages.group(1))

# ---- the instructions the models were given, quoted from the code ---------------------------------------------------------------
from koinonia import agents as _agents, circulation as _circulation  # noqa: E402


def tex(text: str) -> str:
    for a, b in (("\\", "\\textbackslash{}"), ("&", "\\&"), ("%", "\\%"), ("$", "\\$"), ("#", "\\#"), ("_", "\\_"), ("{", "\\{"), ("}", "\\}"), ("~", "\\textasciitilde{}"), ("^", "\\textasciicircum{}")):
        text = text.replace(a, b)
    return text.replace("<", "\\textless{}").replace(">", "\\textgreater{}")


with (HERE / "prompts.tex").open("w", encoding="utf-8") as f:
    f.write("% Written by values.py from applications/koinonia; do not edit.\n")
    for title, text in (("A checker's work", _agents.CHECK_SYSTEM), ("An adjudicator's work", _agents.ADJUDICATE_SYSTEM),
                        ("A checker's initiative", _agents.INITIATIVE_SYSTEM), ("An envoy in the league's council", _circulation.ENVOY_SYSTEM)):
        f.write(f"\\paragraph{{{title}.}}\n\\begin{{quote}}\\small {tex(text)}\\end{{quote}}\n")

with (HERE / "numbers.tex").open("w", encoding="utf-8") as f:
    f.write("% Written by values.py from the case record; do not edit.\n")
    for k in sorted(V):
        f.write(f"\\setval{{{k}}}{{{V[k]}}}\n")
print(f"{len(V)} values written; {len(runs)} runs, {entries_total} journal entries, every seal holds, every chronicle replays")
