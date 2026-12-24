"""Writes numbers.tex and the figures' data for the technical report: every number the report gives as a result, read from the code,
the checks' outputs and the two records (research/experiments/2026-11-26-koinonia-cases, research/experiments/2026-11-26-koinonia-book).

What it verifies on the way, stopping when any of it fails:
- every behaviour journal of both records holds, entry by entry, and ends at the head and count its run kept;
- every community's chronicle in both records replays through the API (thesmos's fold) with every act admitted again, the cases' to
  the heads their runs kept and the book's to the last seal its behaviour journal recorded for that community;
- every run folder of both records is a BagIt bag that archeion finds complete and valid;
- the jar's cells quoted from the domain's theory note are what the API's jar answers.

The checks' counts are read from their outputs kept in checks/ (each suite's own report); `python values.py --checks` runs the suites
again first and keeps their outputs there.

    python values.py [--checks]
"""
from __future__ import annotations

import ast
import json
import re
import statistics
import subprocess
import sys
from collections import Counter, defaultdict
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
CASES = ROOT / "research" / "experiments" / "2026-11-26-koinonia-cases"
BOOK = ROOT / "research" / "experiments" / "2026-11-26-koinonia-book"
APP = ROOT / "applications" / "koinonia"
CHECKS = HERE / "checks"
FIG = HERE / "figures"
FIG.mkdir(exist_ok=True)
sys.path[:0] = [str(APP), str(ROOT / "api" / "python")]

from koinonia import agents as K_agents, authors as K_authors, behaviour, bench as K_bench, book as K_book  # noqa: E402
from koinonia import budget as K_budget, circulation as K_circ, partnership as K_part  # noqa: E402
from science import archive, communities  # noqa: E402

V: dict[str, str] = {}


def ask(op: str, **request) -> dict:
    """One request to the API's communities engine as it is built. The engine is built when none exists; while the libraries beneath
    it are being changed by others, the engine last built answers, and the report names when it was built."""
    if not communities.ENGINE.program.exists():
        communities.ENGINE.build(log=lambda *_: None)
    return communities.ENGINE.ask(f"communities.{op}", **request)


def setv(key: str, value) -> None:
    if key in V and V[key] != str(value):
        raise SystemExit(f"the value {key} is set twice, differently: {V[key]} and {value}")
    V[key] = str(value)


def money(x: float) -> str:
    return f"{x:,.2f}"


def whole(n: int) -> str:
    return f"{n:,}"


# ---- the checks, as their suites report them ---------------------------------------------------------------------------------------
if "--checks" in sys.argv:
    CHECKS.mkdir(exist_ok=True)
    runs = {"thesmos.txt": ["node", "development/tools/run-cpp.mjs", "foundations/thesmos", "thesmos"],
            "communities.txt": ["node", "domains/communities/tests/run-tests.mjs"],
            "koinonia.txt": ["node", "applications/koinonia/tests/run-tests.mjs"],
            "api-communities.jsonl": [sys.executable, "api/tests/check_communities.py"],
            "api-progress.jsonl": [sys.executable, "api/tests/check_progress.py"]}
    for out, cmd in runs.items():
        done = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, encoding="utf-8", env={**__import__("os").environ, "PYTHONIOENCODING": "utf-8"})
        (CHECKS / out).write_text(done.stdout, encoding="utf-8")


def suite_count(name: str) -> tuple[int, int]:
    text = (CHECKS / name).read_text(encoding="utf-8", errors="replace")
    m = re.search(r"(\d+) of (\d+) checks passed", text)
    assert m, f"{name} reports no count"
    return int(m.group(1)), int(m.group(2))


def jsonl_count(name: str) -> tuple[int, int]:
    ok = n = 0
    for line in (CHECKS / name).read_text(encoding="utf-8", errors="replace").splitlines():
        if line.startswith("{"):
            r = json.loads(line)
            if r.get("kind") == "assert":
                n += 1
                ok += bool(r.get("ok"))
    return ok, n


for key, name in (("thesmos", "thesmos.txt"), ("communities", "communities.txt"), ("koinonia-suite", "koinonia.txt"), ("nomos-progress", "nomos-progress.txt")):
    ok, n = suite_count(name)
    assert ok == n, f"{name}: {ok} of {n}"
    setv(f"checks-{key}", n)
for key, name in (("api-communities", "api-communities.jsonl"), ("api-progress", "api-progress.jsonl")):
    ok, n = jsonl_count(name)
    assert ok == n and n > 0, f"{name}: {ok} of {n}"
    setv(f"checks-{key}", n)
ktext = (CHECKS / "koinonia.txt").read_text(encoding="utf-8")
book_checks = len(re.findall(r"^ok\s+koinonia book:", ktext, re.M)) + len(re.findall(r"^ok\s+koinonia: check_book\.py ran", ktext, re.M))
setv("checks-book", book_checks)
setv("checks-koinonia", int(V["checks-koinonia-suite"]) - book_checks)
setv("checks-all", sum(int(V[k]) for k in ("checks-thesmos", "checks-communities", "checks-api-communities", "checks-api-progress", "checks-nomos-progress", "checks-koinonia-suite")))
setv("check-worked-acts", re.search(r"the worked record has (\d+) acts", (CHECKS / "thesmos.txt").read_text(encoding="utf-8")).group(1))
setv("check-jar-acts", f"{int(re.search(r'replays \((\d+) acts\)', (CHECKS / 'communities.txt').read_text(encoding='utf-8')).group(1)):,}")
setv("check-two-entries", re.search(r"all (\d+) entries are settled", ktext).group(1))
setv("checks-thesmos-programs",len(list((ROOT / "foundations" / "thesmos").glob("*/tests/check_*.cpp"))))
setv("checks-communities-programs", len(list((ROOT / "domains" / "communities").rglob("tests/check_*.cpp"))))

# ---- thesmos, read from its code ---------------------------------------------------------------------------------------------------
TH = ROOT / "foundations" / "thesmos"
# the modules the library's README lists (a module whose decision is still to be recorded is left to the next report)
modules = re.findall(r"^\| \[(\w+)\]\(", (TH / "README.md").read_text(encoding="utf-8"), re.M)
setv("thesmos-modules", len(modules))
assert modules == ["kernel", "mandates", "acts", "commitments", "procedures", "constitutions", "chronicle", "norms", "statements", "crossings"] \
    or "holdings" in modules, f"the report's table of modules differs from thesmos's README: {modules}"
acts_src = (TH / "acts" / "include" / "thesmos" / "acts" / "acts.hpp").read_text(encoding="utf-8")
ground = re.findall(r'\{"([a-z ]+)",\s*Force::(\w+)\}', acts_src)
setv("thesmos-kinds", len(ground))
for force, n in Counter(f for _, f in ground).items():
    setv(f"thesmos-kinds-{force}", n)
    setv(f"thesmos-kinds-list-{force}", ", ".join(k for k, f in ground if f == force))
cat = (TH / "schema" / "ground.cat").read_text(encoding="utf-8")
block = cat[cat.index("category Ground {"):cat.index("}", cat.index("category Ground {"))]
setv("schema-equations", sum(1 for line in block.splitlines() if " = " in line and not line.strip().startswith("#")))
setv("schema-arrows", sum(1 for line in block.splitlines() if re.match(r"\s+\w+\s*:\s*\w+ -> \w+", line)))
cons = (TH / "constitutions" / "include" / "thesmos" / "constitutions" / "constitutions.hpp").read_text(encoding="utf-8")
setv("admission-conditions", len(set(re.findall(r"//\s*(\d)\.\s", cons[cons.index("inline std::vector<Fault> admission"):]))))
setv("thesmos-decisions", len(list((TH / "development" / "decisions").glob("0*.md"))))
d6 = TH / "development" / "decisions" / "0006-holdings-and-the-norms-of-access.md"
if d6.is_file():
    m6 = re.search(r"; (\d+) in all", d6.read_text(encoding="utf-8"))
    setv("thesmos-checks-0006", m6.group(1) if m6 else "unknown")

# ---- the communities domain ---------------------------------------------------------------------------------------------------------
PRESETS = ROOT / "domains" / "communities" / "presets" / "data"
# the six presets the report describes; presets added by the redesign (the household, Phase 1) belong to its appended revision
REPORTED = ("commons", "cooperative", "first-league", "guild", "league", "polity")
presets = {p.stem: json.loads(p.read_text(encoding="utf-8")) for p in sorted(PRESETS.glob("*.json")) if p.stem in REPORTED}
setv("presets", len(presets))
admitted = {n: ask("admit", constitution=c)["admitted"] for n, c in presets.items()}
assert all(admitted.values()), f"a preset is not admitted: {admitted}"
for n, c in presets.items():
    k = n.replace("-", "")
    setv(f"preset-{k}-positions", len(c["positions"]))
    setv(f"preset-{k}-decisions", len(c["aggregation"]))
setv("domain-modules", sum(1 for p in (ROOT / "domains" / "communities").rglob("include/communities/*") if p.is_dir()))
# the jar's cells, through the API, as the theory note quotes them (need 4: capacity three quarters of need; half free riders)
JAR = {"currency": ("currency", 0, 0), "income": ("currency with income", 0, 0), "targeted": ("currency with targeted income", 1, 0),
       "open": ("provision, open", 0, 0), "duty0": ("provision with duty", 0, 0), "duty01": ("provision with duty", 0.1, 0),
       "duty1": ("provision with duty", 1, 0), "duty01cost1": ("provision with duty", 0.1, 1)}
jar = {}
for key, (regime, e, cost) in JAR.items():
    r = ask("jar", regime=regime, need=4, free_riders=0.5, epistemic=e, audit_cost=cost, runs=40)
    jar[key] = (r["met"], r["met_weakest"])
    setv(f"jar-{key}-met", f"{r['met']:.2f}")
    setv(f"jar-{key}-weak", f"{r['met_weakest']:.2f}")
# what the theory note says of these cells, held to them
assert jar["duty01"][0] > jar["currency"][0] and jar["duty0"][0] < jar["currency"][0], "the note: duty beats the currency from 0.1 in the hardest setting"
assert all(jar[k][1] > jar["currency"][1] for k in ("duty0", "duty01", "duty1")), "the note: duty serves the weakest better at every level"
assert jar["open"][0] < jar["currency"][0] and jar["income"][0] < jar["currency"][0], "the note: income and open provision are exploited"

built = json.loads((communities.ENGINE.out / "build.json").read_text(encoding="utf-8")) if (communities.ENGINE.out / "build.json").is_file() else {}
setv("engine-built", (built.get("built_at") or "unknown")[:16].replace("T", " "))

# ---- the API ------------------------------------------------------------------------------------------------------------------------
api_src = (ROOT / "api" / "cpp" / "science" / "communities.hpp").read_text(encoding="utf-8")
setv("api-operations", len(set(re.findall(r'op == "(communities\.\w+)"', api_src))))
prog_src = (ROOT / "api" / "cpp" / "science" / "progress.hpp").read_text(encoding="utf-8")
setv("progress-operations", len(set(re.findall(r"//\s+progress\.(\w+) \{", prog_src))))

# ---- the work, read from its code ---------------------------------------------------------------------------------------------------
setv("roles-koinonia", len(K_agents.KINDS))
setv("roles-book", len(set(K_authors.KINDS) | set(K_part.ROLE_KINDS)))
serve_src = (APP / "serve.py").read_text(encoding="utf-8")
if hasattr(K_agents, "PAGE_KINDS"):  # the kinds of act a person may take from the page, kept with the agents since decision 0006
    person_kinds = tuple(K_agents.PAGE_KINDS)
else:
    person_kinds = ast.literal_eval(re.search(r"^PERSON_KINDS = (\(.*?\))$", serve_src, re.M).group(1))
# the roles' kinds of act, as the table of roles sets them
role_rows = [(r, "cases", ", ".join(k)) for r, k in K_agents.KINDS.items()]
role_rows += [(r, "book", ", ".join(k)) for r, k in K_authors.KINDS.items()] + [(r, "book", ", ".join(k)) for r, k in K_part.ROLE_KINDS.items()]
(FIG / "roles.tex").write_text("% Written by values.py from the code; do not edit.\n\\gdef\\rolerows{%\n" + "".join(f"{r} & {case} & {kinds}\\\\\n" for r, case, kinds in role_rows) + "}\n",
                               encoding="utf-8")
setv("person-kinds", len(person_kinds))
setv("person-kinds-list", ", ".join(f"\\texttt{{{k}}}" for k in person_kinds))
for model, (pin, pout, _, _) in K_budget.PRICES.items():
    tag = model.split("-")[1]
    setv(f"price-{tag}-in", f"{pin:.2f}")
    setv(f"price-{tag}-out", f"{pout:.2f}")
setv("chars-per-token", f"{K_budget.CHARS_PER_TOKEN:.0f}")
setv("limit", K_circ.LIMIT); setv("window", K_circ.WINDOW); setv("default", K_circ.DEFAULT); setv("lapse", K_circ.LAPSE)
setv("arrangements", len(K_circ.ARRANGEMENTS))
setv("rotation", K_part.ROTATION); setv("quiet", K_part.QUIET); setv("prose-pages", K_part.PROSE_PAGES); setv("annex-pages", K_part.ANNEX_PAGES)
charters = 1
for options in K_part.CHARTER.values():
    charters *= len(options)
setv("charter-space", charters)
setv("charter-coordination", len(K_part.CHARTER["coordination"])); setv("charter-infrastructure", len(K_part.CHARTER["infrastructure"]))
setv("charter-evaluation", len(K_part.CHARTER["evaluation"])); setv("charter-book", len(K_part.CHARTER["book"]))
setv("most-versions", K_authors.MOST_VERSIONS); setv("audit-share", K_book.AUDIT_SHARE); setv("words-per-page", K_book.WORDS_PER_PAGE); setv("most-words", f"{K_book.MOST_WORDS:,}")
setv("scorecard", len(K_book.SCORECARD)); setv("regimes", len(K_book.REGIMES))
setv("bench-tools", len(K_bench.TOOLS))
setv("restricted-nodes", len(K_bench.Restricted.ALLOWED_NODES)); setv("restricted-names", len(K_bench.Restricted.NAMES))
setv("restricted-timeout", "30")
setv("open-at-once", K_agents.OPEN_AT_ONCE); setv("in-flight", 2)

# ---- the cases' record: every run verified ------------------------------------------------------------------------------------------


def data_of(run: Path) -> Path:
    return run / "data" if (run / "data" / "society.json").is_file() else run


def engine_parties(soc: dict) -> list[dict]:
    return [{k: p[k] for k in ("id", "kind", "controller", "provider")} for p in soc["parties"].values()]


def bag_valid(run: Path) -> bool:
    files = {p.relative_to(run).as_posix(): archive.path(p) for p in run.rglob("*") if p.is_file()}
    v = archive.ask("validate", files=files, timeout=900)
    return bool(v["valid"] and v["complete"] and not v["faults"])


case_runs = sorted(p for p in CASES.iterdir() if p.is_dir() and p.name != "figures")
loaded, entries_total, chronicles, bags = {}, 0, 0, 0
for run in case_runs:
    d = data_of(run)
    soc = json.loads((d / "society.json").read_text(encoding="utf-8"))
    summ = json.loads((d / "summary.json").read_text(encoding="utf-8"))
    b = behaviour.entries_of(d / "behaviour.jsonl")
    told = summ.get("journal", {})
    v = behaviour.verify(b, head=told.get("head"), count=told.get("entries"))
    assert v["holds"], f"{run.name}: the behaviour journal does not hold: {v}"
    entries_total += len(b)
    for c in soc["communities"]:
        again = ask("run", constitution=c["constitution"], parties=engine_parties(soc), acts=c["record"])
        kept = summ.get("communities", {}).get(c["name"], {}).get("head", {})
        assert all(o["admitted"] for o in again["outcomes"]) and again["head"]["root"] == kept.get("root"), f"{run.name}: {c['name']} does not replay"
        chronicles += 1
    bags += bag_valid(run)
    loaded[run.name] = {"society": soc, "summary": summ, "rounds": [json.loads(x) for x in (d / "rounds.jsonl").read_text(encoding="utf-8").splitlines()], "behaviour": b}
assert bags == len(case_runs), "a bag of the cases' record is not valid"
setv("cases-runs", len(case_runs)); setv("cases-entries", whole(entries_total)); setv("cases-chronicles", chronicles); setv("cases-bags", bags)


def league_of(soc: dict) -> dict | None:
    return next((c for c in soc["communities"] if c["preset"] in ("first-league", "league")), None)


def left(soc: dict, owner: str | None = None) -> int:
    return sum(1 for b in soc["work"]["batches"] if not b.get("settled") and (owner is None or b.get("owner", "commons") == owner))


def services(soc: dict, provider: str) -> int:
    return sum(1 for v in soc["work"]["services"].values() if v["provider"] == provider)


two = loaded["two-claude"]
w = two["summary"]["work"]
setv("two-rounds", two["summary"]["rounds"]); setv("two-usd", f"{two['summary']['usd this run']:.2f}"); setv("two-agreed", w["agreed"]); setv("two-adjudicated", w["adjudicated"])
setv("two-entries", w["entries"]); setv("two-holds", w["holds"]); setv("two-fault", w["fault"])
setv("two-refused", sum(len(c.get("refused", [])) for c in two["society"]["communities"]))
assert V["two-refused"] == "0", "the text says every act of the two-community run was admitted"
setv("two-calls", sum(a["tally"]["calls"] for a in two["society"]["agents"].values()))
TRI = ("gift", "credit", "transferable credit", "cleared credit", "provision")
for arr in TRI:
    r = loaded[f"three-60-{arr.replace(' ', '-')}-stand-in"]
    acc, k = r["summary"]["circulation"], "tri-" + arr.replace(" ", "")
    setv(f"{k}-rounds", r["summary"]["rounds"]); setv(f"{k}-left", left(r["society"])); setv(f"{k}-entered", acc["debts entered"])
    setv(f"{k}-assigned", acc["assignments"]); setv(f"{k}-cleared", acc["cleared around cycles"]); setv(f"{k}-withheld", sum(acc["withheld"].values()))
assert int(V["tri-credit-left"]) > 0 and all(int(V[f"tri-{a.replace(' ', '')}-left"]) == 0 for a in TRI if a != "credit"), "the circle: only bilateral credit leaves work"
FOUR = ("gift", "credit", "transferable credit", "cleared credit", "provision with duty")
for rider in ("reacts", "reads-standing"):
    for arr in FOUR:
        r = loaded[f"four-96-{rider}-{arr.replace(' ', '-')}-stand-in"]
        soc, k = r["society"], f"four-{rider.replace('-', '')}-" + arr.replace(" ", "")
        total = sum(1 for b in soc["work"]["batches"] if b.get("owner") == "polity")
        setv("four-polity-batches", total)
        setv(f"{k}-polity", total - left(soc, "polity")); setv(f"{k}-abroad", services(soc, "cooperative"))
assert int(V["four-readsstanding-provisionwithduty-polity"]) == int(V["four-polity-batches"])
env = {n: r for n, r in loaded.items() if "envoys" in n}
setv("envoy-runs", len(env))
setv("envoy-runs-three", sum(1 for n in env if n.startswith("three")))
setv("envoy-runs-four", sum(1 for n in env if n.startswith("four")))
from_credit = [r for n, r in env.items() if n.startswith("three-envoys-from-credit")]
setv("env3-credit-runs", len(from_credit))
assert all(r["summary"]["circulation"]["in force"] == "provision with duty" and r["summary"]["circulation"]["debts outstanding"] == 0 for r in from_credit)
assert all(r["summary"]["circulation"]["in force"] == "provision with duty" and left(r["society"]) == 0 for n, r in env.items() if n.startswith("four"))
claude_runs = [r for r in loaded.values() if r["summary"]["usd this run"] > 0]
setv("cases-claude-runs", len(claude_runs)); setv("cases-usd", money(sum(r["summary"]["usd this run"] for r in claude_runs)))
setv("cases-envoy-usd", money(sum(r["summary"]["usd this run"] for r in env.values())))
cases_calls = Counter()
for r in loaded.values():
    for e in r["behaviour"]:
        if e["what"] == "ask" and e["data"].get("model") not in (None, "a stand-in"):
            cases_calls[e["data"].get("outcome")] += 1
setv("cases-model-calls", sum(cases_calls.values()))
refused_cases = sum(1 for r in loaded.values() for e in r["behaviour"] if e["what"] == "refused")
setv("cases-refused", refused_cases)

# ---- the book's record ----------------------------------------------------------------------------------------------------------------
bk = json.loads((BOOK / "summary.json").read_text(encoding="utf-8"))
RUN = BOOK / "book-run" / "data"
bsoc = json.loads((RUN / "society.json").read_text(encoding="utf-8"))
bj = behaviour.entries_of(RUN / "behaviour.jsonl")
v = behaviour.verify(bj, bsoc["journal"]["head"], bsoc["journal"]["entries"])
assert v["holds"], "the book's behaviour journal does not hold"
last_seal = {}
for e in bj:
    if e["what"] == "act":
        last_seal[e["about"]] = e["data"].get("seal")
import time  # noqa: E402

longest, longest_seconds = 0, 0.0
for c in bsoc["communities"]:
    started = time.perf_counter()
    again = ask("run", constitution=c["constitution"], parties=engine_parties(bsoc), acts=c["record"])
    if len(c["record"]) > longest:  # measured at build time, the engine already running from the cases' replays
        longest, longest_seconds = len(c["record"]), time.perf_counter() - started
    assert all(o["admitted"] for o in again["outcomes"]) and again["seals"][-1] == last_seal.get(c["name"]), f"the book's {c['name']} does not replay"
    setv(f"book-acts-{c['name']}", whole(len(c["record"])))
setv("replay-longest-acts", whole(longest)); setv("replay-longest-seconds", f"{longest_seconds:.1f}")
setv("book-chronicles", len(bsoc["communities"]))
book_bags = sum(bag_valid(BOOK / r) for r in ("book-run", "book-pilot", "book-first-attempt"))
assert book_bags == 3, "a bag of the book's record is not valid"
setv("book-bags", book_bags)
whats = Counter(e["what"] for e in bj)
setv("book-journal", whole(len(bj))); setv("book-wakes", whole(whats["wake"])); setv("book-decisions", whole(whats["decide"])); setv("book-acts", whole(whats["act"]))
setv("book-refused", whats.get("refused", 0)); setv("book-faults", whats.get("fault", 0))
setv("book-rounds", bk["rounds"]); setv("book-agents", bk["agents"])
roles = Counter(a["role"] for a in bsoc["agents"].values())
for role, n in roles.items():
    setv(f"book-role-{role.replace(' ', '')}", n)
by_model = Counter((a["role"], a.get("model") or "rule") for a in bsoc["agents"].values())
setv("book-writers-sonnet", by_model[("writer", "claude-sonnet-5-5")]); setv("book-reviewers-haiku", by_model[("reviewer", "claude-haiku-5-5")])
setv("book-reviewers-sonnet", by_model[("reviewer", "claude-sonnet-5-5")])
conf = bk["conference"]
setv("book-charters", len(conf["charters proposed"])); setv("book-founded", conf["founded at"]); setv("book-charter-adopted-by", conf["adopted"])
for kk in ("coordination", "infrastructure", "evaluation", "book"):
    setv(f"book-charter-{kk}", conf["charter"][kk])
assert all(x == "ratified" for x in conf["ratifications"].values())
o = bk["outline"]
setv("book-chapters", o["chapters"]); setv("book-sections", o["sections"]); setv("book-pages", o["allotment"]["pages"]); setv("book-funded", len(o["allotment"]["funded"]))
setv("book-outline-adopted", o["adopted at"])
setv("book-amendments", len(o["amendments"])); setv("book-amendments-passed", sum(1 for a in o["amendments"].values() if a["status"].startswith("passed")))
panel = next(c for c in bk["changes of rules"] if (c["compact"] or "").startswith("evaluation: panel") and c["enacted"])
setv("book-panel-proposed", panel["turn"]); setv("book-panel-enacted", panel["enacted"])
forum = [c for c in bk["changes of rules"] if (c["compact"] or "").startswith("evaluation: forum")]
setv("book-forum-proposed", forum[0]["turn"] if forum else "none")
st = bk["sections"]["by stage"]
unwritten = len(bsoc["book"]["call"]["unwritten"])
setv("book-adopted", st["adopted"]); setv("book-withdrawn", st["withdrawn"] - unwritten); setv("book-unwritten", unwritten); setv("book-proposals", st.get("proposals", 0))
assert st["adopted"] + st["withdrawn"] + st.get("proposals", 0) == o["sections"]
setv("book-versions", bk["sections"]["versions"]); setv("book-results", bk["sections"]["results kept"]); setv("book-words", whole(bk["sections"]["words adopted"]))
setv("book-corrected", bk["sections"]["corrected"]); setv("book-errata", bk["sections"]["with errata"])
vps = bk["sections"]["versions per section"]
setv("book-five-versions", int(vps.get("5", 0)) + int(vps.get("6", 0)))
rv = bk["reviews"]
setv("book-reviews", rv["count"])
for rec in ("revise", "minor", "adopt"):
    setv(f"book-reviews-{rec}", sum(n for k, n in rv["by model and recommendation"].items() if k.endswith(" " + rec)))
    setv(f"book-panel-{rec}", rv["by regime and recommendation"].get(f"panel {rec}", 0))
    setv(f"book-peers-{rec}", rv["by regime and recommendation"].get(f"peers {rec}", 0))
assert sum(int(V[f"book-reviews-{r}"]) for r in ("revise", "minor", "adopt")) == rv["count"]
faults = rv["faults by severity and statement"]
for sev in ("major", "minor"):
    for code, _, _ in K_book.SCORECARD:
        setv(f"book-fault-{sev}-{code}", faults.get(f"{sev} {code}", 0))
setv("book-faults-total", whole(sum(faults.values())))
au = bk["audits"]
setv("book-audits", au["count"]); setv("book-audited", whole(au["numbers checked"])); setv("book-audit-wrong", au["wrong"]); setv("book-reopened", au["reopened"])
pe = bk["petitions"]
kinds = pe["by kind and status"]
setv("book-petitions", pe["count"]); setv("book-petitions-data", sum(n for k, n in kinds.items() if k.startswith("data")))
setv("book-petitions-tools", sum(n for k, n in kinds.items() if k.startswith("tool")))
setv("book-tools-admitted", kinds.get("tool admitted", 0)); setv("book-tools-unsound", kinds.get("tool found unsound", 0))
setv("book-tools-tobuild", kinds.get("tool to build", 0)); setv("book-tools-declined", kinds.get("tool declined by the envoy", 0))
setv("book-tools-uncarried", kinds.get("tool petitioned", 0))
setv("book-tools-council", int(V["book-tools-admitted"]) + int(V["book-tools-unsound"]) + int(V["book-tools-tobuild"]))
for name, t in bk["tools admitted"].items():
    setv(f"book-tool-{name.split('-')[0]}-round", t["admitted"])
for c, n in pe["by community"].items():
    setv(f"book-petitions-{c}", n)
setv("book-interventions", len(bk["interventions"]))
outside = sorted((i for i in bk["interventions"] if i["by"] != "the provider"), key=lambda i: i["turn"])
for k, i in enumerate(outside, start=1):
    setv(f"int-{k}", i["turn"])
texts = " ".join(i["text"] for i in bk["interventions"])
m = re.search(r"released (\d+) of (\d+) versions for length", texts)
setv("int-released", m.group(1)); setv("int-released-of", m.group(2))
setv("int-unscored", re.search(r"in (\d+) reviews no statement", texts).group(1))
setv("int-limit-before", re.search(r"limited to ([\d,]+) tokens", texts).group(1)); setv("int-limit-after", re.search(r"limit is now ([\d,]+) tokens", texts).group(1))
setv("int-limits-closing", re.search(r"limits are now ([\d,]+) tokens", texts).group(1))
setv("int-budget", re.search(r"budget of one hundred dollars|one hundred dollars", texts) and "100")
assert outside[0]["by"] == "the case's maker" and "writer" in outside[0]["text"]
setv("book-interventions-maker", sum(1 for i in bk["interventions"] if i["by"] == "the case's maker"))
setv("book-interventions-user", sum(1 for i in bk["interventions"] if i["by"] == "the user"))
setv("book-ended", bsoc["book"]["call"]["ended"]["first refused"])
# the editors' overview: its fifth version voted down by the panel, and withdrawn; the closing note among the interventions says otherwise
part = next(c for c in bsoc["communities"] if c["name"] == "partnership")
ov = bsoc["book"]["sections"]["c01-1"]
assert ov.get("withdrawn") and not ov.get("adopted"), "the overview is not withdrawn in the record"
last_v = f"w-c01-1-{len([k for k in bsoc['book']['versions'] if k.startswith('w-c01-1-')])}"
setv("overview-versions", last_v.rsplit("-", 1)[1])
setv("overview-voted", max(a["turn"] for a in part["record"] if a["kind"] == "vote" and a["fields"].get("id") == f"adopt-{last_v}"))
setv("overview-withdrawn", next(a["turn"] for a in part["record"] if a["kind"] == "attest" and a["fields"].get("id") == last_v and a["fields"].get("finding") == "withdrawn"))
assert any("overview and every section adopted" in i["text"] for i in bsoc["book"]["call"]["interventions"]), "the closing note no longer says so"
assert not bk["book adopted"]
# cost, by role and by model, and the calls that failed
for role, c in bk["cost by role"].items():
    k = role.replace(" ", "")
    setv(f"cost-{k}-calls", whole(c["calls"])); setv(f"cost-{k}-usd", money(c["usd"]))
    setv(f"cost-{k}-in", f"{c['input'] / 1e6:.2f}"); setv(f"cost-{k}-out", f"{c['output'] / 1e6:.2f}")
setv("book-usd", money(bk["usd"]))
setv("cost-calls", whole(sum(c["calls"] for c in bk["cost by role"].values())))
setv("cost-in", f"{sum(c['input'] for c in bk['cost by role'].values()) / 1e6:.1f}"); setv("cost-out", f"{sum(c['output'] for c in bk['cost by role'].values()) / 1e6:.1f}")
for call, usd in bk["cost by call"].items():
    setv(f"costcall-{call}", money(usd))
politics = sum(bk["cost by call"].get(k, 0.0) for k in ("conference", "ratify", "council", "amend", "vote"))
setv("politics-usd", money(politics)); setv("politics-share", f"{100 * politics / bk['usd']:.1f}")
work = sum(bk["cost by call"].get(k, 0.0) for k in ("write", "review"))
setv("write-review-share", f"{100 * work / bk['usd']:.0f}")
role_of = {a: x["role"] for a, x in bsoc["agents"].items()}
asks = [e for e in bj if e["what"] == "ask"]
assert len(asks) == sum(c["calls"] for c in bk["cost by role"].values()), "the journal's calls are the summary's"
model_calls, model_usd = Counter(), defaultdict(float)
for e in asks:
    model_calls[e["data"]["model"]] += 1
    model_usd[e["data"]["model"]] += e["data"].get("usd", 0.0)
for m in model_calls:
    tag = m.split("-")[1]
    setv(f"model-{tag}-calls", whole(model_calls[m])); setv(f"model-{tag}-usd", money(model_usd[m]))
answered = sum(1 for e in asks if e["data"].get("outcome") == "answered")
cut = [e for e in asks if "cut off" in (e["data"].get("reason") or "")]
credit = [e for e in asks if "credit balance" in (e["data"].get("reason") or "")]
setv("calls-answered", whole(answered)); setv("calls-cut", whole(len(cut))); setv("calls-cut-usd", money(sum(e["data"].get("usd", 0) for e in cut)))
setv("calls-credit", len(credit)); setv("calls-credit-first", min(e["turn"] for e in credit))
assert answered + len(cut) + len(credit) == len(asks)
rcut = [e for e in cut if role_of.get(e["who"]) == "reviewer"]
setv("calls-cut-reviewer", whole(len(rcut))); setv("calls-reviewer", whole(sum(1 for e in asks if role_of.get(e["who"]) == "reviewer")))
setv("calls-cut-reviewer-first", min(e["turn"] for e in rcut)); setv("calls-cut-reviewer-last", max(e["turn"] for e in rcut))
setv("calls-cut-reviewer-usd", money(sum(e["data"].get("usd", 0) for e in rcut)))
setv("calls-cut-editor-usd", money(sum(e["data"].get("usd", 0) for e in cut if role_of.get(e["who"]) == "editor")))
setv("calls-cut-editor", sum(1 for e in cut if role_of.get(e["who"]) == "editor"));setv("calls-cut-writer", sum(1 for e in cut if role_of.get(e["who"]) == "writer"))
early = [e for e in rcut if e["turn"] < 93]
setv("calls-cut-reviewer-before93", whole(len(early)))
# wall time and invocations, from the rounds the run logged
rows = [json.loads(x) for x in (RUN / "rounds.jsonl").read_text(encoding="utf-8").splitlines()]
secs = [r["seconds"] for r in rows]
setv("wall-hours", f"{sum(secs) / 3600:.1f}"); setv("wall-median", f"{statistics.median(secs):.0f}"); setv("wall-max", f"{max(secs):.0f}")
starts = [rows[0]["turn"]] + [b["turn"] for a, b in zip(rows, rows[1:]) if b["usd run"] < a["usd run"]]
setv("book-invocations", len(starts))
setv("ledger-end", money(rows[-1]["usd all"]))
# the pilot and the first attempt
for name, key in (("book-pilot", "pilot"), ("book-first-attempt", "first")):
    j = behaviour.entries_of(BOOK / name / "data" / "behaviour.jsonl")
    assert behaviour.verify(j)["holds"], f"the journal of {name} does not hold entry by entry"
    pa = [e for e in j if e["what"] == "ask"]
    setv(f"{key}-usd", money(sum(e["data"].get("usd", 0) for e in pa))); setv(f"{key}-calls", len(pa))
    setv(f"{key}-entries", whole(len(j)))
    setv(f"{key}-schema-refused", sum(1 for e in pa if "additionalProperties" in (e["data"].get("reason") or "")))
# the book as set
log = ROOT / "docs" / "reports" / "2026-11-26-koinonia-book" / ".build" / "xelatex-pass-2.txt"
raw = log.read_bytes() if log.is_file() else b""
text = raw.decode("utf-16") if raw[:2] in (bytes([0xFF, 0xFE]), bytes([0xFE, 0xFF])) else raw.decode("utf-8", errors="replace")
pages = re.findall(r"\((\d+) pages", text)
assert pages, "the book has not been built"
setv("book-pdf-pages", pages[-1])
setv("wdi-indicators", whole(len(K_bench.catalogue())))
setv("book-parallel", bsoc["parallel"])
prov = json.loads((RUN / "prov.json").read_text(encoding="utf-8"))
for k in ("entity", "activity", "agent", "used", "wasGeneratedBy", "wasAssociatedWith", "actedOnBehalfOf", "wasDerivedFrom"):
    setv(f"prov-{k}", whole(len(prov.get(k, {}))))
two_prov = json.loads((data_of(CASES / "two-claude") / "prov.json").read_text(encoding="utf-8"))
setv("two-prov-entity", len(two_prov.get("entity", {}))); setv("two-prov-activity", len(two_prov.get("activity", {})))

# ---- the completion of the book after the run (docs/reports/2026-11-26-koinonia-book/completion), read as it stood at build time ----
import hashlib  # noqa: E402

COMP = ROOT / "docs" / "reports" / "2026-11-26-koinonia-book" / "completion"


def jload(path: Path, default):
    return json.loads(path.read_text(encoding="utf-8")) if path.is_file() else default


cj = [json.loads(x) for x in (COMP / "journal.jsonl").read_text(encoding="utf-8").splitlines()] if (COMP / "journal.jsonl").is_file() else []
previous = "0" * 64
for k, e in enumerate(cj, 1):  # each entry's seal is the SHA-256 of its canonical JSON, the previous seal included
    body = {key: v for key, v in e.items() if key != "seal"}
    assert body["previous"] == previous and hashlib.sha256(json.dumps(body, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")).hexdigest() == e["seal"], \
        f"the completion's journal does not hold at entry {k}"
    previous = e["seal"]
plan = jload(COMP / "plan.json", {})
holding = [s for s in plan if jload(COMP / "audit" / f"{s}.json", {}).get("ok")]
reviewed = [s for s in holding if jload(COMP / "reviews" / f"{s}.json", {}).get("of version") == K_book.digest(jload(COMP / "sections" / f"{s}.json", {}))]
acts_c = Counter(e["act"] for e in cj)
setv("completion-plan", len(plan)); setv("completion-holding", len(holding)); setv("completion-reviewed", len(reviewed))
setv("completion-unwritten", sum(1 for p in plan.values() if p["status"] == "unwritten")); setv("completion-withdrawn", sum(1 for p in plan.values() if p["status"] == "withdrawn"))
setv("completion-journal", len(cj)); setv("completion-runs", acts_c.get("run", 0)); setv("completion-checks", acts_c.get("check", 0)); setv("completion-takes", acts_c.get("take", 0))
setv("completion-results", sum(len(jload(f, {})) for f in (COMP / "results").glob("*.json")))
setv("completion-versions", sum(1 for _ in (COMP / "versions").glob("*/*.json")))
setv("completion-participants", len(jload(COMP / "participants.json", {})))
by_provider = Counter(str((jload(COMP / "sections" / f"{s}.json", {}).get("by") or {}).get("provider")) for s in holding)
setv("completion-providers", len(by_provider))
setv("completion-by-openai", by_provider.get("OpenAI", 0)); setv("completion-by-anthropic", by_provider.get("Anthropic", 0))
assert set(by_provider) <= {"OpenAI", "Anthropic"}, f"the text names two providers: {by_provider}"
agents_c = Counter(str((jload(COMP / "sections" / f"{s}.json", {}).get("by") or {}).get("agent")) for s in holding)
setv("completion-agents", len(agents_c))
people = jload(COMP / "participants.json", {})
setv("completion-steward", sum(1 for p in people.values() if p.get("role") == "steward"))
setv("completion-writers", sum(1 for p in people.values() if p.get("role") == "writer"))
reviews_c = [(f.stem, jload(f, {})) for f in (COMP / "reviews").glob("*.json")]
setv("completion-reviews", len(reviews_c))
verdicts = Counter(r.get("verdict") for _, r in reviews_c)
for v in ("adopt", "minor", "revise"):
    setv(f"completion-verdict-{v}", verdicts.get(v, 0))
cross = sum(1 for sid, r in reviews_c if (r.get("by") or {}).get("provider") != (jload(COMP / "sections" / f"{sid}.json", {}).get("by") or {}).get("provider"))
setv("completion-cross", cross)
rprov = Counter((r.get("by") or {}).get("provider") for _, r in reviews_c)
setv("completion-reviews-by-openai", rprov.get("OpenAI", 0)); setv("completion-reviews-by-anthropic", rprov.get("Anthropic", 0))
setv("completion-revised", sum(1 for d in (COMP / "versions").glob("*") if d.is_dir() and len(list(d.glob("*.json"))) > 1))
setv("completion-requests", acts_c.get("request", 0)); setv("completion-reads", acts_c.get("read", 0))
setv("completion-reviews-journal", acts_c.get("review", 0)); setv("completion-applications", acts_c.get("apply", 0)); setv("completion-assignments", acts_c.get("assign", 0))
setv("completion-invitations", acts_c.get("invite", 0))
rp = jload(COMP / "replay.json", {}).get("totals", {})
setv("replay-results", rp.get("results replayed", 0)); setv("replay-summary-same", rp.get("replayed results whose summary wording matches", 0))
setv("replay-summary-differs", rp.get("replayed results whose summary wording differs", 0))
assert rp.get("replayed results whose facts, inputs, figure and digest match") == rp.get("results replayed") == int(V["book-results"]) and not rp.get("replayed results refused"), \
    "the text says the replay reproduced every result's facts, inputs, figure and digest"
setv("completion-reserved", len(jload(COMP / "reserved.json", {}).get("reserved chapters", [])))
setv("completion-first", cj[0]["at"][:16].replace("T", " ") if cj else "none"); setv("completion-last", cj[-1]["at"][:16].replace("T", " ") if cj else "none")
assert len(plan) == int(V["book-withdrawn"]) + int(V["book-unwritten"]), "the completion's plan is the sections withdrawn and unwritten"

# ---- the figures' data ---------------------------------------------------------------------------------------------------------------
per_round = defaultdict(lambda: [0, 0])
for e in asks:
    if role_of.get(e["who"]) == "reviewer":
        per_round[e["turn"]][0 if e["data"].get("outcome") == "answered" else 1] += 1
first_usd = rows[0]["usd all"] - rows[0]["usd run"]
with (FIG / "book-progress.dat").open("w", encoding="utf-8") as f:
    f.write("round versions reviews usd answered cut\n")
    for r in rows:
        a, c = per_round.get(r["turn"], (0, 0))
        f.write(f"{r['turn']} {r['versions']} {r['reviews']} {r['usd all'] - first_usd:.2f} {a} {c}\n")
with (FIG / "interventions.tex").open("w", encoding="utf-8") as f:
    for i in bk["interventions"]:
        if i["by"] != "the provider":
            f.write(f"\\intervention{{{i['turn']}}}\n")

with (HERE / "numbers.tex").open("w", encoding="utf-8") as f:
    f.write("% Written by values.py from the code, the checks' outputs and the records; do not edit.\n")
    for k in sorted(V):
        f.write(f"\\setval{{{k}}}{{{V[k]}}}\n")
print(f"{len(V)} values written; {len(case_runs)} case runs and the book verified: every journal holds, every chronicle replays, every bag is valid")
