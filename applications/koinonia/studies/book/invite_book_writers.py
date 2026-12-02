"""Offer restored sources to eligible existing writers, one notice per polling interval."""

import argparse
import http.client
import json
from pathlib import Path
import re
import sys
import time

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "api" / "python"))

import studypath  # noqa: E402,F401
from koinonia import book, completion
from koinonia.dispatch import resource_notice
from koinonia.dispatch.client import ID, gateway_path
from koinonia.dispatch.host import save
from koinonia.dispatch.transport import LoggedCommunity, public_read
from koinonia.dispatch_waits import digest, dispatcher_locks, host_alive, item_path, load, now, saved_waits


ACTIVE = {"working", "dispatched", "starting-turn", "reconnecting"}
SECTION = re.compile(r"\bc\d+-\d+\b")
SOURCE = re.compile(r"\b(?:sources?|facts?|replicated results|evidence|prior (?:drafts?|versions?)|original versions?|bench|shelf)\b")
ACCESS = re.compile(r"\b(?:access(?:ed)?|obtain|routes?|consult|read|retrieve|where|provides?)\b")
LEGACY_GUIDANCE = re.compile(r"\b(?:section standard|delivery (?:fields|instructions|format)|deliver the completed section)\b")
PRIOR_SOURCE = re.compile(r"\b(?:prior|original|earlier|existing|previous) (?:drafts?|versions?)\b")


def reservations(run, state, pid=None):
    """Charge queued and active notices to their section until the writer's turn has ended."""
    reserved = set()
    pending = 0
    for path in (run / "resource-notices").glob("*/request.json"):
        entry = load(path)
        _, receipt = resource_notice.files(run, entry["writer"])
        attempt = load(receipt)
        agent = state.get(entry["writer"], {})
        if attempt.get("state") == "superseded":
            continue
        if attempt and (agent.get("state") in {"failed", "interrupted", "launch-failed"}
                        or (agent.get("ended", "") >= attempt["at"] and agent.get("state") not in ACTIVE)):
            continue
        deferred = load(path.parent / "deferred-listener.json")
        if (not attempt and deferred and deferred.get("pid") == pid
                and deferred.get("thread_id") == agent.get("thread_id")):
            continue
        reserved.add(entry["section"])
        if agent.get("state") not in ACTIVE:
            pending += 1
    return reserved, pending


def requested_source_holdings(store, acts, board):
    """Find verified current source holdings for open sections without making editorial judgments."""
    open_sections = {w["id"] for w in board if w.get("kind") == "section" and w.get("state") == "open" and not w.get("deliveries")}
    latest = {a["fields"]["holding"]: a for a in acts
              if a["kind"] in {"deposit", "modify"} and a["fields"].get("holding")}
    results, versions = set(), {}
    for holding, act in latest.items():
        f = act["fields"]
        sid = f.get("section")
        if sid not in open_sections or act["kind"] != "deposit" or act["author"] != completion.STEWARD["id"]:
            continue
        if f.get("within") == "facts" and holding == "results " + sid:
            if completion.carried_content(store, f).get("content"):
                results.add(sid)
        elif f.get("within") in {"first attempt", "adopted"} and completion.carried_content(store, f).get("content"):
            versions[sid] = holding
    return {sid: versions.get(sid) for sid in results}


def section_evidence(store, acts, board, cache):
    """Rank verified drafts and identify planned sections that could use an independent investigation."""
    sources = {}
    new_results = {}
    result_holdings = {}
    for act in acts:
        f = act["fields"]
        holding = f.get("holding")
        if act["kind"] == "deposit" and holding and f.get("kind") in {"result", "facts"} and f.get("digest"):
            result_holdings[holding] = f["digest"]
        if act["kind"] in {"deposit", "say", "report"} and f.get("item") and holding in result_holdings:
            new_results.setdefault(f["item"], set()).add(result_holdings[holding])
        if act["kind"] != "deposit" or act["author"] != completion.STEWARD["id"]:
            continue
        if f.get("holding") == "the plan of the completion":
            sources["plan"] = f
        elif f.get("section"):
            sources[(f["section"], f.get("within"))] = f
    if "plan" not in sources:
        return {}, {}
    plan = completion.carried_content(store, sources["plan"]).get("content") or {}
    ranks = {}
    research = {}
    for w in board:
        sid = w["id"]
        if w.get("kind") != "section" or w.get("state") != "open" or w.get("deliveries") or sid not in plan:
            continue
        previous = sources.get((sid, "first attempt")) or sources.get((sid, "adopted"))
        results = sources.get((sid, "facts"))
        review = sources.get((sid, "reviews"))
        if plan[sid].get("title") or plan[sid].get("question"):
            # Re-offer the same investigation only after its actual sources or plan change.
            research[sid] = {"priority": (0 if not previous else 1, 0 if plan[sid].get("question") else 1),
                             "basis": digest([sources["plan"]["digest"], (results or {}).get("digest"), sorted(new_results.get(sid, ()))])}
        if not previous or not results:
            continue
        key = (sid, sources["plan"]["digest"], previous["digest"], results["digest"], (review or {}).get("digest"))
        if key not in cache:
            version = completion.carried_content(store, previous).get("content") or {}
            recorded = completion.carried_content(store, results).get("content") or {}
            if not version or not recorded:
                continue
            facts = {f"{rid}: {name}": value for rid, result in recorded.items() for name, value in result.get("facts", {}).items()}
            claims = version.get("claims", [])
            rank = None
            if (claims and not book.version_faults(version, facts, plan[sid]["words"])
                    and all(book.claim_holds(c, facts)[0] for c in claims)):
                reviewed = completion.carried_content(store, review).get("content") if review else {}
                has_faults = bool((reviewed or {}).get("faults"))
                review_priority = 0 if has_faults and reviewed.get("verdict") == "minor" else (1 if has_faults else 2)
                rank = (review_priority, -len(claims))
            cache[key] = rank
        if cache[key] is not None:
            ranks[sid] = cache[key]
            research.pop(sid, None)
    return ranks, research


def choices(acts, board, roster, waits, state, run, reserved, supported, *, investigate=False, requested_only=False,
            question_body=None):
    facts = set()
    finished = set()
    questions = {}
    interests = {}
    for act in acts:
        party = act["author"]
        f = act["fields"]
        if act["kind"] == "deposit" and f.get("within") == "facts" and f.get("holding") == "results " + f.get("section", ""):
            facts.add(f.get("section"))
        elif act["kind"] in {"deliver", "leave"}:
            finished.add(party)
        elif act["kind"] == "question":
            questions[(party, f.get("id"))] = act
        elif act["kind"] == "commit":
            for key in ("item", "work"):
                if isinstance(f.get(key), str) and SECTION.fullmatch(f[key]):
                    interests.setdefault(party, []).append(f[key])
    available = {w["id"] for w in board if w.get("kind") == "section" and w.get("state") == "open"
                 and not w.get("deliveries") and (investigate or w["id"] in facts) and w["id"] not in reserved and w["id"] in supported}
    candidates = []
    for person in roster:
        writer = person["agent"]
        party = "author/" + writer
        args = waits.get(writer, {}).get("arguments", {})
        request, _ = resource_notice.files(run, writer)
        current = state.get(writer, {})
        # The first notice-capable host only armed mailboxes for its startup item waits. A parked
        # thread can have switched conditions since startup. Later hosts publish the listener explicitly.
        listening = current.get("resource_notice_listener", not current.get("thread_id"))
        if (not listening or person["role"] != "writer" or party in finished or current.get("state") != "waiting"
                or args.get("until") != "item_change" or request.exists() or not waits[writer].get("pending")):
            continue
        question = args["item"]
        question_act = questions.get((party, question), {})
        record = question_act.get("fields", {})
        if record.get("about") not in {"rule", "work", "route"} and not (requested_only and record.get("about") == "holding"):
            continue
        subject = str(record.get("subject", "")).lower()
        if requested_only and question_body:
            body = question_body(writer, question_act)
            if body is None:
                continue
            subject += " " + body.lower()
        named = SECTION.findall(subject)
        if requested_only:
            if len(set(named)) != 1 or named[0] not in available:
                continue
            if (not SOURCE.search(subject) or not ACCESS.search(subject) or re.search(r"\b(?:discharge|obligation|creditor|owed)\b", subject)
                    or re.search(r"\b(?:such as|for example|e\.g\.)\s+" + re.escape(named[0]), subject)
                    or (PRIOR_SOURCE.search(subject) and not supported[named[0]])):
                continue
            # Older resident controllers always send their previously loaded technical instructions.
            if not current.get("requested_sources_notice") and not LEGACY_GUIDANCE.search(subject):
                continue
            candidates.append(((0 if person["effort"] == "low" else 1, waits[writer].get("since", ""), writer),
                               writer, question, named[0]))
            continue
        related = list(dict.fromkeys([*named, *reversed(interests.get(party, []))]))
        sections = [s for s in related if s in available]
        if not sections and not named and any(word in subject for word in ("commit", "section", "draft", "source", "evidence")):
            sections = sorted(available, key=lambda s: (supported[s], s))
        if sections:
            rank = (supported[sections[0]][0], 0 if sections[0] in named else 1 if sections[0] in related else 2,
                    0 if person["effort"] == "low" else 1, writer)
            candidates.append((rank, writer, question, sections[0]))
    return sorted(candidates)


def own_question_body(logs, writer, act, cache):
    """Read a question's sealed text through its author's private route. Cache immutable bytes by seal."""
    question = act["fields"]["id"]
    key = ("own question", writer, question, act["seal"])
    if key in cache:
        return cache[key]
    path, route = gateway_path("GET", item_path(question) + "?content=1")
    status, _, view = LoggedCommunity(writer, logs).request("GET", path, route, None)
    if (status != 200 or view.get("author") != "author/" + writer or view.get("id") != question
            or not view.get("yours") or view.get("status") != "open"):
        return None
    if "content" in view and (view.get("question seal") != act["seal"] or view.get("question act") != act["n"]
                              or not isinstance(view["content"], str)):
        return None
    # Older gateways return just the subject. Only content bound to the public act may extend it.
    cache[key] = view.get("content", "")
    return cache[key]


def step(run, roster, acts, limit, store, archive_cache, focus=None, *, requested_only=False):
    snapshot = load(run / "recovery-status.json")
    if not host_alive(snapshot.get("pid")):
        return "waiting for recovery controller"
    state = snapshot["agents"]
    reserved, pending = reservations(run, state, snapshot["pid"])
    if pending + sum(v["state"] in ACTIVE for v in state.values()) >= limit:
        return "waiting for capacity"
    logs = run / "io-log"
    offset = max(0, len(acts) - 1)
    page = public_read("/c/completion/acts?after=" + str(offset), logs)
    rows = page["acts"]
    if any(a["n"] != n for n, a in enumerate(rows, start=offset + 1)):
        raise ValueError("Noncontiguous completion record")
    if acts and (not rows or rows[0]["seal"] != acts[-1]["seal"]):
        raise ValueError("Completion record changed before the observed head")
    acts.extend(rows[1:] if acts else rows)
    board = public_read("/c/completion/work", logs)["work"]
    if requested_only:
        supported, research = requested_source_holdings(store, acts, board), {}
    else:
        supported, research = section_evidence(store, acts, board, archive_cache)
    waits = saved_waits(run, [p["agent"] for p in roster if p["role"] == "writer"])
    request_text = {}

    def question_body(writer, act):
        body = own_question_body(logs, writer, act, archive_cache)
        if body is not None:
            request_text[(writer, act["fields"]["id"])] = (act["fields"].get("subject", ""), body)
        return body

    offers = [(choice, None) for choice in choices(acts, board, roster, waits, state, run, reserved, supported,
                                                  requested_only=requested_only, question_body=question_body)]
    past = [load(path) for path in (run / "resource-notices").glob("*/request.json")
            if load(path.parent / "attempt.json").get("state") != "superseded"]
    focused = None
    if research and not any(request.get("research") and request["section"] in reserved for request in past):
        previous = {(request["section"], request["research"]) for request in past if request.get("research")}
        ranks = {sid: record["priority"] for sid, record in research.items() if (sid, record["basis"]) not in previous}
        if focus and focus[0] in ranks and not any(r.get("focused series") == focus[1] and r["section"] == focus[0] for r in past):
            sid, code = focus
            catalogue = public_read("/c/completion/holdings/shelf?content=1&series=" + code, logs).get("content", {})
            if any(indicator.get("code") == code for indicator in catalogue.get("indicators", [])):
                focused = sid
                named = choices(acts, board, roster, waits, state, run, reserved, {sid: ranks.pop(sid)}, investigate=True)
                offers = [(choice, research[sid]["basis"]) for choice in named] + offers
        offers.extend((choice, research[choice[3]]["basis"]) for choice in
                      choices(acts, board, roster, waits, state, run, reserved, ranks, investigate=True))
    for (_, writer, question, section), research_basis in offers:
        client = LoggedCommunity(writer, logs)
        path = "/c/completion/briefing"
        http_status, _, brief = client.request("GET", path, path, None)
        if http_status != 200:
            continue
        required = {"commit", "deposit", "deliver"} | ({"use"} if research_basis else set())
        remaining = brief["you"]["mandate"].get("remaining", {}).get("bench runs")
        if research_basis and isinstance(remaining, (int, float)) and remaining <= 0:
            continue
        if not (brief["you"]["mandate"]["status"] == "standing"
                and any(p["position"] == "writer" for p in brief["positions"])
                and required.issubset({a["kind"] for a in brief["acts"]})):
            continue
        path = item_path(question)
        status, _, item = client.request("GET", path, path, None)
        if status != 200 or item.get("id") != question or item.get("status") != "open":
            continue
        if requested_only:
            if item.get("author") != "author/" + writer or not item.get("yours"):
                continue
            permitted = {(h["holding"], h["aim"]) for h in brief.get("holdings", []) if h.get("verdict") == "permitted"}
            if ("results " + section, "consult") not in permitted:
                continue
            original_subject, body = request_text[writer, question]
            if item.get("subject", "") != original_subject:
                continue
            subject = (item.get("subject", "") + " " + body).lower()
            if PRIOR_SOURCE.search(subject) and (supported[section], "consult") not in permitted:
                continue
            if "bench" in subject:
                if (("bench", "use") not in permitted or (isinstance(remaining, (int, float)) and remaining <= 0)
                        or not public_read("/c/completion/holdings/bench", logs).get("tools")):
                    continue
        work = public_read("/c/completion/work/" + section, logs)
        if work.get("state") != "open" or work.get("deliveries"):
            continue
        latest = load(run / "recovery-status.json")
        if latest.get("pid") != snapshot["pid"] or not host_alive(latest.get("pid")):
            return "waiting for recovery controller"
        current = latest["agents"]
        held, queued = reservations(run, current, latest["pid"])
        if queued + sum(agent["state"] in ACTIVE for agent in current.values()) >= limit:
            return "waiting for capacity"
        if section in held or current.get(writer, {}).get("state") != "waiting":
            continue
        result = resource_notice.queue(run, roster, saved_waits(run, [writer]), writer, question, section, research_basis,
                                       focus[1] if section == focused and research_basis else None, requested_sources=requested_only)
        return f"{result} {writer} {section}" + (" for research" if research_basis else "")
    return "no available writer and section pair"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", type=Path)
    parser.add_argument("--watch", action="store_true", help="Continue checking as work and membership change")
    parser.add_argument("--interval", type=int, default=90, help="Seconds between checks")
    parser.add_argument("--max-active", type=int, default=3, help="Maximum active and queued turns before offering another notice")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--research-first", nargs=2, metavar=("SECTION", "WDI_SERIES"),
                      help="Prefer one investigation of a named open section and exact public shelf series, then resume normal ranking")
    mode.add_argument("--requested-sources-only", action="store_true",
                      help="Answer writers who asked about access to restored sources for a single section of their choice")
    parser.add_argument("--store", type=Path, default=ROOT / "data" / "cache" / "koinonia" / "node",
                        help="Local node store with the digest-checked carried source archive")
    args = parser.parse_args()
    if args.interval < 1 or args.max_active < 1:
        parser.error("Interval and capacity must be positive")
    if args.research_first and (not SECTION.fullmatch(args.research_first[0])
                                or not re.fullmatch(r"[A-Z0-9][A-Z0-9._-]{0,69}", args.research_first[1])):
        parser.error("Expected a section ID and an exact WDI series code")
    run = args.run.resolve(strict=True)
    roster = json.loads((run / "roster.json").read_bytes())
    names = [p["agent"] for p in roster]
    if len(set(names)) != len(names) or any(not ID.fullmatch(n) or not n.startswith("gpt-") for n in names):
        parser.error("Expected distinct existing GPT book identities")
    acts = []
    archive_cache = {}
    with dispatcher_locks(run, ("resource-invitations",)):
        while True:
            try:
                outcome = step(run, roster, acts, args.max_active, args.store, archive_cache, args.research_first,
                               requested_only=args.requested_sources_only)
            except (OSError, http.client.HTTPException, ValueError, KeyError) as error:
                outcome = "retry after " + type(error).__name__
                if not args.watch:
                    raise
            save(run / "resource-invitations-status.json", {"at": now(), "outcome": outcome, "capacity": args.max_active})
            print(outcome, flush=True)
            if not args.watch:
                return
            time.sleep(args.interval)


if __name__ == "__main__":
    main()
