"""Writes numbers.tex for the foundation paper from the two case records, the checks of its propositions and the completion.

The values of the league's cases and of the book are the ones the earlier paper's values.py computes from its records
(research/experiments/2026-11-26-koinonia-cases and research/experiments/2026-11-26-koinonia-book): that script is run first, so that
every journal is verified again, every chronicle replayed and every value recomputed, and its numbers are read back. The values this
paper adds are read here from the same records (the case summaries and societies, the book's record and its decision record), from
Koinonia's own constants, from checks.py (the propositions held to the work's books on constructed instances) and from the completion
of the book after the run, whose journal is verified on the way. What the text says in words about these values is asserted below,
so that a change of a record stops the build.

    python values.py            # the build: runs the earlier paper's values.py, verifying every journal and chronicle
    python values.py --reuse    # drafting only: reads the earlier paper's last numbers.tex without running it again
"""

from __future__ import annotations

import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
EARLIER = HERE.parent / "2026-11-26-koinonia"
BOOK = HERE.parent / "2026-11-26-koinonia-book"
CASES = ROOT / "research" / "experiments" / "2026-11-26-koinonia-cases"
BOOKREC = ROOT / "research" / "experiments" / "2026-11-26-koinonia-book"
COMPLETION = BOOK / "completion"
sys.path[:0] = [str(ROOT / "applications" / "koinonia")]


def read_values(path: Path) -> dict[str, str]:
    return dict(re.findall(r"\\setval\{([^}]*)\}\{(.*)\}\s*$", path.read_text(encoding="utf-8"), flags=re.M))


def words_list(items: list) -> str:
    items = [str(x) for x in items]
    return items[0] if len(items) == 1 else ", ".join(items[:-1]) + " and " + items[-1]


def summary(run: str) -> dict:
    return json.loads((CASES / run / "data" / "summary.json").read_text(encoding="utf-8"))


def society(run: str) -> dict:
    return json.loads((CASES / run / "data" / "society.json").read_text(encoding="utf-8"))


def main() -> int:
    if "--reuse" not in sys.argv:
        run = subprocess.run([sys.executable, "values.py"], cwd=EARLIER, capture_output=True, text=True, encoding="utf-8")
        if run.returncode != 0:
            print(run.stdout[-2000:], run.stderr[-2000:])
            return 1
    V = read_values(EARLIER / "numbers.tex")
    V["catalogue-entries"] = f"{int(V['catalogue-entries'].replace(',', '')):,}"

    # ---- the book as now set: its page count from the second pass of its build ------------------------------------------------
    log = (BOOK / ".build" / "xelatex-pass-2.txt").read_bytes()
    text = log.decode("utf-16") if log[:2] == bytes([0xFF, 0xFE]) else log.decode("utf-8", "replace")
    pages = re.search(r"Output written on .*?\((\d+) pages", text.replace("\n", ""))
    assert pages, "the book's build log names its pages"
    V["book-pdf-pages"] = pages.group(1)

    # ---- shares this paper states ------------------------------------------------------------------------------------------------
    reviews = int(V["book-reviews"])
    V["book-revise-share"] = f"{100 * int(V['book-reviews-revise']) / reviews:.0f}"
    V["book-adopted-share"] = f"{100 * int(V['book-adopted']) / int(V['book-sections']):.0f}"
    V["book-wrong-share"] = f"{100 * int(V['book-audit-wrong']) / int(V['book-audited']):.2f}"
    council = int(V["book-petitions-tools"]) - int(V["book-tools-declined"]) - int(V["book-tools-uncarried"])
    V["book-tools-council"] = str(council)
    V["book-tools-unbuilt"] = str(council - int(V["book-tools-admitted"]) - int(V["book-tools-unsound"]))
    assert int(V["book-tools-unbuilt"]) >= 0, "the council admitted at least the tools built"
    assert int(V["book-adopted"]) + int(V["book-withdrawn"]) + int(V["book-unwritten"]) + int(V["book-proposals"]) == int(V["book-sections"])
    V["book-left"] = str(int(V["book-withdrawn"]) + int(V["book-unwritten"]))

    # ---- Koinonia's declared constants --------------------------------------------------------------------------------------------
    from koinonia import circulation as C
    V["limit"], V["window"], V["default"] = str(C.LIMIT), str(C.WINDOW), str(C.DEFAULT)

    # ---- the first case, read again from its record ------------------------------------------------------------------------------
    two = summary("two-claude")["work"]
    V["two-settled"] = str(two["agreed"] + two["adjudicated"])
    assert two["entries"] == two["agreed"] + two["adjudicated"] + two["open"] and two["open"] == 1, "48 checked, 47 settled, one open"

    credit = summary("three-60-credit-stand-in")["circulation"]
    along = {k: v for k, v in credit["by pair"].items() if k in ("commons>cooperative", "cooperative>guild", "guild>commons")}
    assert len(set(along.values())) == 1, "under credit each pair of the circle gave the same number of services"
    V["tri-credit-pair"] = str(next(iter(along.values())))
    assert int(V["tri-credit-pair"]) > C.LIMIT, "the text says the services on a pair exceeded the limit by the offers in flight"
    cleared = summary("three-60-cleared-credit-stand-in")["circulation"]
    pairs = sorted(v for k, v in cleared["by pair"].items() if k in ("commons>cooperative", "cooperative>guild", "guild>commons"))
    V["tri-cleared-pairs"] = words_list(pairs)
    V["tri-cleared-back"] = str(cleared["by pair"].get("guild>cooperative", 0))
    assert len(set(pairs)) > 1 and int(V["tri-cleared-back"]) == 1, "the text says the pairs carried unequal numbers and one service ran back"
    w = cleared["withheld"]
    V["tri-cleared-withheld-pairs"] = str(len(w))
    V["tri-cleared-withheld-each"] = str(w["commons>cooperative"])
    assert set(w) == {"commons>cooperative", "cooperative>guild"} and w["commons>cooperative"] == w["cooperative>guild"]
    # the debts outstanding round by round, and the first round of clearing, from the league's record
    soc = society("three-60-cleared-credit-stand-in")
    lg = next(c for c in soc["communities"] if c["preset"] in ("first-league", "league"))
    first_clear = min(a["turn"] for a in lg["record"] if a["kind"] == "release" and a["fields"].get("why") == "cleared")
    level, peak, peak_turn = 0, 0, 0
    deltas: dict[int, int] = {}
    for a in lg["record"]:
        f = a["fields"]
        if a["kind"] == "commit" and f.get("matter") == "service":
            deltas[a["turn"]] = deltas.get(a["turn"], 0) + 1
        elif a["kind"] in ("accept", "release") and f.get("id", "").startswith("s-"):
            deltas[a["turn"]] = deltas.get(a["turn"], 0) - 1
    for t in range(0, first_clear):
        level += deltas.get(t, 0)
        if level > peak:
            peak, peak_turn = level, t
    V["tri-cleared-first-clearing"], V["tri-cleared-peak"], V["tri-cleared-peak-round"] = str(first_clear), str(peak), str(peak_turn)
    assert peak == 3 * C.LIMIT, "the text says the debts reached the limit on all three pairs before the first clearing"

    released = {}
    for name in sorted(p.name for p in CASES.iterdir() if p.is_dir() and "envoys-from-credit" in p.name):
        released[name] = summary(name)["circulation"]["released by the arrangement"]
        V[name.replace("three-envoys-", "env3-").replace("four-envoys-", "env4-") + "-released"] = str(released[name])
    # the change that released the debts was voted for by the envoy of every community that held a released claim
    for name in released:
        lgr = next(c for c in society(name)["communities"] if c["preset"] in ("first-league", "league"))
        rec = lgr["record"]
        when = min(a["turn"] for a in rec if a["kind"] == "release" and a["fields"].get("why") == "dissolved")
        enacted = [a for a in rec if a["kind"] == "amend" and a["turn"] <= when][-1]["fields"]["id"]
        yes = {a["author"].split("/")[0] for a in rec if a["kind"] == "vote" and a["fields"].get("id") == enacted and a["fields"].get("value") == "yes"}
        # a release is entered by the creditor's clerk, so the creditor is the community of the release's author
        creditors = {a["author"].split("/")[0] for a in rec if a["kind"] == "release" and a["fields"].get("why") == "dissolved"}
        assert creditors and creditors <= yes, f"{name}: a creditor's envoy did not vote for the change that released its claims"
    firsts = set()
    for name in released:
        if name.startswith("three"):
            lgr = next(c for c in society(name)["communities"] if c["preset"] in ("first-league", "league"))
            firsts.add(min(a["turn"] for a in lgr["record"] if a["kind"] == "propose" and "circulation" in a["fields"].get("change.compact", "")))
    assert len(firsts) == 1, "the text says the envoys first proposed a change in the same round of each run from credit"
    V["env3-first-proposal-round"] = str(firsts.pop())
    V["env3-released-list"] = words_list([released[n] for n in sorted(released) if n.startswith("three")])
    V["env4-released-list"] = words_list([released[n] for n in sorted(released) if n.startswith("four")])
    assert all(v > 0 for v in released.values()), "every run from credit left debts that the change of arrangement released"
    for name in ("four-envoys-from-credit-1", "four-envoys-from-credit-2", "four-envoys-from-gift-1"):
        riders = {a.get("abroad") for a in society(name)["agents"].values() if a.get("home") == "cooperative" and a["role"] == "checker"}
        assert riders == {"when it would be refused"}, "the text says the envoy runs of the fourth case had the free rider that reads its standing"
    assert int(V["four-reacts-provision-with-duty-polity-settled"]) < int(V["four-reacts-credit-polity-settled"])
    assert V["four-reacts-transferable-credit-polity-settled"] == "0" == V["four-reads-standing-transferable-credit-polity-settled"]

    # ---- the second case: budget, decisions from outside the society -------------------------------------------------------------
    bk = json.loads((BOOKREC / "summary.json").read_text(encoding="utf-8"))
    adr = (ROOT / "development" / "decisions" / "0172-a-book-written-by-communities.md").read_text(encoding="utf-8")
    assert "The user's budget for the work's models is eighty dollars" in adr
    V["book-budget-first"] = "80"
    raised = next(re.search(r"The user raised the budget for the work's models to one hundred dollars at round (\d+)", i["text"])
                  for i in bk["interventions"] if "raised the budget" in i["text"])
    V["book-budget-raised"], V["book-budget-raised-round"] = "100", raised.group(1)
    user = [i for i in bk["interventions"] if i["by"] == "the user"]
    maker = [i for i in bk["interventions"] if i["by"] == "the case's maker"]
    provider = [i for i in bk["interventions"] if i["by"] == "the provider"]
    assert len(user) == 2 and len(maker) == 7 and len(provider) == 1
    V["book-user-words-round"], V["book-user-finish-round"] = str(user[0]["turn"]), str(user[1]["turn"])
    assert "half the density first declared" in user[0]["text"] and "finish what is in hand" in user[1]["text"]
    assert f"The {V['book-unwritten']} sections not yet drafted are not written" in user[1]["text"]
    V["book-maker-rounds"] = words_list([i["turn"] for i in maker])
    fault_rules = [i["turn"] for i in maker if "recommendation follow from the faults" in i["text"] or "rule of re-review" in i["text"]]
    V["book-maker-fault-rounds"] = words_list(fault_rules)
    assert fault_rules == [68, 86]
    V["book-maker-faults-round"], V["book-maker-rereview-round"] = (str(t) for t in fault_rules)
    V["book-provider-refused"] = re.search(r"\((\d+) calls refused\)", provider[0]["text"]).group(1)
    bsoc = json.loads((BOOKREC / "book-run" / "data" / "society.json").read_text(encoding="utf-8"))
    agents = list(bsoc["agents"].values()) if isinstance(bsoc["agents"], dict) else bsoc["agents"]
    on_models = [a for a in agents if a.get("policy") == "model"]
    by_rule = [a for a in agents if a.get("policy") == "rule"]
    assert len(on_models) + len(by_rule) == int(V["book-agents"]) and {a["provider"] for a in on_models} == {"anthropic"}
    assert {a["role"] for a in by_rule} == {"secretary", "auditor", "book keeper"}, "the text names the roles of the agents by rule"
    V["book-agents-model"], V["book-agents-rule"] = str(len(on_models)), str(len(by_rule))
    V["book-rounds-after-decision"] = str(int(V["book-rounds"]) - int(V["book-user-finish-round"]))

    # ---- the completion of the book after the run ---------------------------------------------------------------------------------
    plan = json.loads((COMPLETION / "plan.json").read_text(encoding="utf-8"))
    V["completion-to-complete"] = str(len(plan))
    assert len(plan) == int(V["book-left"]), "the completion takes the sections the run left"
    prev, entries = "0" * 64, 0
    authors: set[str] = set()
    providers: set[str] = set()
    for line in (COMPLETION / "journal.jsonl").read_text(encoding="utf-8").splitlines():
        e = json.loads(line)
        by = e.get("by")
        if isinstance(by, dict):
            by = " / ".join(str(by.get(k, "")) for k in ("agent", "model", "provider", "run by"))
        if isinstance(by, str) and by.count(" / ") >= 2:
            authors.add(by.split(" / ")[0])
            providers.add(by.split(" / ")[2])
        seal = e.pop("seal")
        assert e["previous"] == prev, "the completion's journal does not chain"
        assert hashlib.sha256(json.dumps(e, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")).hexdigest() == seal, \
            "an entry of the completion's journal does not seal"
        prev, entries = seal, entries + 1
    V["completion-journal"] = f"{entries:,}"
    V["completion-authors"] = str(len(authors))
    V["completion-providers"] = str(len(providers))
    V["completion-provider-names"] = words_list(sorted(providers)) if providers else "none"
    assert len(providers) >= 2, "the text says agents of more than one provider took part in the completion"
    audits = [json.loads(p.read_text(encoding="utf-8")) for p in (COMPLETION / "audit").glob("*.json")] if (COMPLETION / "audit").is_dir() else []
    V["completion-holding"] = str(sum(1 for a in audits if a.get("ok")))
    reviews_dir = COMPLETION / "reviews"
    latest = [json.loads(p.read_text(encoding="utf-8")) | {"sid": p.stem} for p in reviews_dir.glob("*.json")] if reviews_dir.is_dir() else []
    V["completion-reviewed"] = str(len(latest))
    cross = 0
    for rv in latest:
        writer = json.loads((COMPLETION / "sections" / f"{rv['sid']}.json").read_text(encoding="utf-8")).get("by") or {}
        cross += (rv.get("by") or {}).get("provider") not in (None, "", writer.get("provider"))
    V["completion-reviewed-across"] = str(cross)
    stewards = [p for p in json.loads((COMPLETION / "participants.json").read_text(encoding="utf-8")).values() if p.get("role") == "steward"] \
        if (COMPLETION / "participants.json").is_file() else []
    V["completion-stewards"] = str(len(stewards))
    V["completion-steward-provider"] = words_list(sorted({p["provider"] for p in stewards})) if stewards else "none"

    # ---- the completion's record as evidence for the diagnosis of Section 7 -------------------------------------------------------
    acts = [json.loads(line) for line in (COMPLETION / "journal.jsonl").read_text(encoding="utf-8").splitlines()]
    kinds = {e["act"] for e in acts}
    # the completion's journal as one series of conduct and acts (Section 9): requests, runs and reads beside takings and reviews
    by_kind = {k: sum(1 for e in acts if e["act"] == k) for k in kinds}
    for key, kind in (("requests", "request"), ("runs", "run"), ("reads", "read"), ("takes", "take"), ("review-acts", "review")):
        V[f"completion-{key}"] = f"{by_kind.get(kind, 0):,}"
    assert by_kind.get("take", 0) > 0 and by_kind.get("review", 0) > 0 and by_kind.get("run", 0) > by_kind.get("take", 0), \
        "the text says the journal held runs of the bench beside takings and reviews"
    V["completion-invitations"] = str(sum(1 for e in acts if e["act"] == "invite"))
    V["completion-role-acts"] = str(sum(1 for e in acts if e["act"] in ("apply", "assign")))
    V["completion-briefings"] = f"{sum(1 for e in acts if e['act'] == 'request' and str((e.get('data') or {}).get('path', '')).startswith('/api/briefing')):,}"
    assert not kinds & {"petition", "claim", "propose", "vote"}, "the text says the journal holds no act by which a question was put to a body"
    V["completion-act-kinds"] = str(len(kinds))
    written_by: dict[str, int] = {}
    for p in (COMPLETION / "sections").glob("*.json"):
        prov = (json.loads(p.read_text(encoding="utf-8")).get("by") or {}).get("provider", "")
        written_by[prov] = written_by.get(prov, 0) + 1
    V["completion-written"] = str(sum(written_by.values()))
    V["completion-written-by"] = words_list([f"{n} by agents of {k}" for k, n in sorted(written_by.items(), key=lambda kv: -kv[1])])
    assert V["completion-reviewed-across"] == V["completion-reviewed"], "the text says every review was made by an agent of another provider than the writer's"

    # ---- thesmos's decision 0006, as it reports its checks ------------------------------------------------------------------------
    d6 = (ROOT / "foundations" / "thesmos" / "development" / "decisions" / "0006-holdings-and-the-norms-of-access.md").read_text(encoding="utf-8")
    V["holdings-prop8-registers"] = re.search(r"Proposition 8 on ([\d,]+) random registers", d6).group(1)
    V["holdings-prop10-registers"] = re.search(r"Proposition 10 on ([\d,]+)\)", d6).group(1)
    m9 = re.search(r"Proposition 9 on (\d+) random chronicles of (\d+) acts", d6)
    V["holdings-prop9-chronicles"], V["holdings-prop9-acts"] = m9.group(1), m9.group(2)
    V["thesmos-checks"] = re.search(r"(\d+) in all", d6).group(1)
    assert all(w in d6.lower() for w in ("visibility", "transmission", "profile")), "the text says visibility, transmission and the profile are built under decision 0006"

    # ---- the status the text states for the redesign (Section 10, Table "status") ------------------------------------------------
    # Phases 1 to 8 of the design are built: thesmos's decisions 0006 to 0014, each accepted provisionally, kategoria's decision 0005
    # with kybernesis's 0007, and the communities domain under ADR 0173. Phases 9 to 13 (the engine's sessions and the archive's views,
    # the gateway, the platform league, the completion re-founded, the evaluation) are planned. When any of these changes, the status
    # table, the sections that mark parts as planned, the summary, the abstract and the conclusion must change with it, and these
    # assertions stop the build until they do.
    thesmos, kategoria = ROOT / "foundations" / "thesmos", ROOT / "foundations" / "kategoria"
    decisions = thesmos / "development" / "decisions"
    built = {"0006": "holdings-and-the-norms-of-access", "0007": "passports", "0008": "a-taxonomy-of-behaviour",
             "0009": "presentation-and-recognition", "0010": "levels-of-description-and-epistemic-behaviour-by-agreement",
             "0011": "items-routes-and-rulings", "0012": "posted-work", "0013": "transmission-counts-and-compacts",
             "0014": "orders-terms-and-seats"}
    D = {n: (decisions / f"{n}-{slug}.md").read_text(encoding="utf-8") for n, slug in built.items()}
    for n, text in D.items():
        assert "Accepted, provisionally" in text, f"the status table says thesmos's decision {n} is built and accepted provisionally"
    assert not list(decisions.glob("0015-*.md")), \
        "thesmos's decision 0015 is now recorded: update the status table of Section 10, the summary, the abstract and the conclusion"
    assert "a council elected from an assembly is a position of its own" in (thesmos / "docs" / "theory.md").read_text(encoding="utf-8")
    # the taxonomy's machinery moved to kategoria (its decision 0005, Gate A5), kybernesis re-based on it (its decision 0007)
    k5 = (kategoria / "development" / "decisions" / "0005-ontologies.md").read_text(encoding="utf-8")
    assert "Accepted, provisionally" in k5 and "Gate A5" in k5, "the text says the machinery is in kategoria under decision 0005"
    assert list((ROOT / "foundations" / "kybernesis" / "development" / "decisions").glob("0007-*.md")), \
        "the text says kybernesis's ontology stands on kategoria's module (its decision 0007)"
    assert (thesmos / "behaviour").is_dir() and (thesmos / "schema" / "behaviour-5.json").is_file() \
        and not (thesmos / "schema" / "behaviour-6.json").exists(), "the text says the base taxonomy in force is its fifth version"
    # Phase 8, the communities domain (ADR 0173), and what building it corrected in the design
    adr173 = (ROOT / "development" / "decisions" / "0173-communities-of-every-order-registries-organisations-and-trajectories.md").read_text(encoding="utf-8")
    assert "Accepted, provisionally" in adr173 and "These wait for Phases 9 to 13" in adr173, "the text says Phase 8 is built and 9 to 13 wait"
    for said in ("The maintainer is held for a term", "opening an item is not an effect the ground produces by law",
                 "a draw on a metered holding is a reading that reaches the drawer's provider", "is a position of its own"):
        assert said in adr173, f"the text reports the correction found in building: {said}"
    assert "refuses every act that would pass them" in adr173, "the text says the fold refuses every act that would overfill a body"
    presets = ROOT / "domains" / "communities" / "presets" / "data"
    for p in ("household", "organisation", "foundation", "treaty-organisation", "platform-league", "completion"):
        assert (presets / f"{p}.json").is_file(), f"the text says the preset {p} exists"
    for module in ("registries", "organisations", "trajectories"):
        assert (ROOT / "domains" / "communities" / module).is_dir(), f"the text says the communities domain holds {module}"
    # Phases 9 to 13 planned: each assertion stops the build when its phase lands
    api = (ROOT / "api" / "cpp" / "science" / "communities.hpp").read_text(encoding="utf-8")
    assert '"communities.open"' not in api and '"communities.view"' not in api, \
        "the API's sessions exist (Phase 9): update the status table and the sections that mark the sessions as planned"
    work = ROOT / "applications" / "koinonia" / "koinonia"
    assert not (work / "gateway.py").exists(), "Koinonia's gateway exists (Phase 10): update the status table and the protocol"
    assert not (work / "platform.py").exists(), "the platform league is founded at the node (Phase 11): update the status table"
    assert not (work / "completion.py").exists(), "the completion is re-founded (Phase 12): update the status table and its subsection"
    assert not list((ROOT / "research" / "experiments").glob("*agents-find-and-join*")), \
        "the evaluation has a record (Phase 13): update the status table and report its results"

    # the declared mechanisms of power, read from the domain's theory note; the worth of one origin's reports against reports counted apart
    note = (ROOT / "domains" / "communities" / "theory" / "an-international-society.md").read_text(encoding="utf-8")
    table = note[note.index("| Mechanism | Parameters | Result |"):note.index("Tenure is read by replaying")]
    rows = [r for r in table.splitlines()[2:] if r.startswith("| ")]
    assert [r.split("|")[1].strip() for r in rows] == ["tenure by office", "long offices", "acts of force by origin",
        "authorship of amendments", "rulings by origin", "petitions by origin", "voting power"], "Table mechanisms lists the note's"
    V["power-mechanisms"] = {7: "seven"}[len(rows)]
    once, apart = re.search(r"The checks find (\d+) for three reports of one origin through \$\(0\.9, 0\.1\)\$, (\d+) counted apart", note).groups()
    assert int(once) == round(0.9 / 0.1) and int(apart) == round((0.9 / 0.1) ** 3)
    V["origin-once"], V["origin-apart"] = once, apart

    # ---- the pre-registered evaluation (the design's Section 13), read from the design record --------------------------------------
    design = (ROOT / "development" / "ideas" / "2026-11-27-communities-that-agents-find-and-join" / "design.md").read_text(encoding="utf-8")
    ev = design[design.index("## 13. Evaluation"):design.index("## 14.")]
    tests = re.findall(r"^\| (T\d) ", ev, flags=re.M)
    measures = re.findall(r"^\| (M\d+) \|", ev, flags=re.M)
    assert tests == ["T1", "T2", "T3", "T4"] and measures == [f"M{i}" for i in range(1, 16)], "the text names tests T1 to T4 and M1 to M15"
    m3 = re.search(r"\| M3 \|.*?\| (\d+) s, (\d+) s and (\d+) s for (\w+) writers and (\d+) s for the steward,.*?"
                   r"\| median within (\d+) minutes, each within (\d+),", ev)
    V["eval-m3-writers"] = words_list(list(m3.group(1, 2, 3)))
    V["eval-m3-writer-count"], V["eval-m3-steward"], V["eval-m3-median"], V["eval-m3-each"] = m3.group(4, 5, 6, 7)
    m5 = re.search(r"\| M5 \|.*?\| (\d+) of (\d+) standing reviews", ev)
    V["eval-m5-reviewed"], V["eval-m5-standing"] = m5.group(1), m5.group(2)
    V["eval-m6-share"] = re.search(r"\| M6 \|.*?\| at least (\d+)% \|", ev).group(1)
    V["eval-m1-kinds"] = re.search(r"\| M1 \|.*?\| at least (\w+) kinds relayed", ev).group(1)
    V["eval-m2-kinds"] = re.search(r"\| M2 \|.*?\| (\w+) kinds \(", ev).group(1)
    assert "M1, M2, M8 and M13 are nought in every test" in ev and "M3 meets its target in T1 and T2" in ev, \
        "the text states the design's criteria of success as Section 13.3 states them"

    # the behaviour journal of the book's run, written with a thousands separator
    V["book-journal"] = f"{int(V['book-journal'].replace(',', '')):,}"

    # ---- the propositions held to the work's books -------------------------------------------------------------------------------
    run = subprocess.run([sys.executable, "checks.py", "--json"], cwd=HERE, capture_output=True, text=True, encoding="utf-8")
    if run.returncode != 0:
        print(run.stdout[-3000:], run.stderr[-2000:])
        return 1
    checks = json.loads((HERE / "checks.json").read_text(encoding="utf-8"))
    assert not checks["failures"]
    for k, v in checks["counts"].items():
        V["check-" + k] = f"{v:,}"
    assert checks["counts"]["limit"] == C.LIMIT

    lines = ["% Written by values.py from the two case records, the checks and the completion; do not edit."]
    lines += [f"\\setval{{{k}}}{{{v}}}" for k, v in sorted(V.items())]
    (HERE / "numbers.tex").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"{len(V)} values written.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
