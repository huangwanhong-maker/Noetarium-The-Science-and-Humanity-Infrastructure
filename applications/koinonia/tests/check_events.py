"""Checks of the society's record of events and its spacetime at a node (ADR 0207; the communities domain's events), run by
applications/koinonia/tests/run-tests.mjs. No model is asked. One JSON object a line.

A node is opened with its root; persons take seats. Ana and ben petition to form a bakery; ben consents and the registrar admits it; cy,
holding no office, tries to answer a petition and is refused; ben's reading of the root is observed. A group that shows its holders to
its members alone is formed too. The society's record is read through the civic API: the keeper, at the computer that keeps the place,
reads every event; another address with no key reads the admitted acts alone, told how many are withheld; cy, with a key, reads those and
cy's own refused request, not ben's reading. The spacetime has a face for each meeting of a pair at an event in the reader's view, its
spins name the events, and the network just after the bakery's admission links the root and the bakery by the relation of being formed
within it. An outsider sees no position on any face to the private group, a member does. Reading changes no record, and a reading is kept
while the node's records stand.

    python applications/koinonia/tests/check_events.py
"""

from __future__ import annotations

import json
import sys
import tempfile
from itertools import combinations
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from nodecase import Clock  # noqa: E402

from koinonia import civic_api  # noqa: E402
from koinonia.behaviour import episode  # noqa: E402
from koinonia.civic import Civic  # noqa: E402
from koinonia.civic_api import HERE, Caller  # noqa: E402
from koinonia.node import Node  # noqa: E402


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "events: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


clock = Clock()
folder = Path(tempfile.mkdtemp(prefix="koinonia-events-"))
node = Node(folder, name="test-node", url="http://127.0.0.1:9231/", clock=clock, operator="keeper")
civic = Civic(node)
civic.open("agora", "keeper", "A place where groups are formed.")
for who in ("ana", "ben", "cy"):
    civic.person(who)
    clock.advance(5)

draft = civic.draft("community", "the bakery", "To bake bread together.", "ana", ["ben"])
clock.advance(5)
petition = civic.petition("agora", "ana", "community", "the bakery", draft["charter"], draft["holders"])
clock.advance(5)
consent = civic.act("agora", "ben", "attest", {"formation": petition["id"]})
clock.advance(5)
no = civic.act("agora", "cy", "answer", {"id": petition["id"], "outcome": "admitted"})
clock.advance(5)
decided = civic.act("agora", "keeper", "answer", {"id": petition["id"], "outcome": "admitted"})
clock.advance(5)
node.observe("agora", episode("ben", "read", route="groups/agora", method="GET", address="local"))
clock.advance(5)
closed_draft = civic.draft("community", "the quiet kitchen", "To cook without being seen.", "ben", ["ana"])
closed = closed_draft["charter"]
closed.setdefault("records", {}).setdefault("visibility", {})["holders"] = "members"
p2 = civic.petition("agora", "ben", "community", "the quiet kitchen", closed, closed_draft["holders"])
clock.advance(5)
civic.act("agora", "ana", "attest", {"formation": p2["id"]})
clock.advance(5)
civic.act("agora", "keeper", "answer", {"id": p2["id"], "outcome": "admitted"})
assert_("a bakery and a quiet kitchen are petitioned for, consented to and admitted; cy's answer to a petition is refused; ben's reading is recorded",
        petition["admitted"] and consent["admitted"] and decided["admitted"] and not no["admitted"] and "the bakery" in node.communities and
        "the quiet kitchen" in node.communities, [petition, consent, no, decided])

sizes = {n: (len(node.hosted(n).record), len(node.hosted(n).journal)) for n in node.communities}
everything, status = civic_api.get(civic, ["events"], {}, HERE)
events = everything.get("events", [])
sources = {s: sum(1 for e in events if e["source"] == s) for s in ("act", "refused", "observed")}
acts = sum(len(node.hosted(n).record) for n in node.communities)
assert_("the keeper at the computer that keeps the place reads every event: every group's acts, cy's refused answer and ben's reading, in the order of the "
        "node's instants, the record verified and nothing withheld",
        status == 200 and sources["act"] == acts and sources["refused"] >= 1 and sources["observed"] >= 1 and everything["withheld"] == 0 and
        [e["when"] for e in events] == sorted(e["when"] for e in events) and everything["verified"] and not everything["faults"] and
        set(everything["groups"]) == {"agora", "the bakery", "the quiet kitchen"},
        [status, sources, acts, everything.get("withheld"), everything.get("faults")])
refusal = next((e for e in events if e["source"] == "refused"), {})
assert_("cy's refused answer is an event of the root, of kind answer, by cy, with the fold's reason and no seal",
        refusal.get("author") == "cy" and refusal.get("kind") == "answer" and refusal.get("group") == "agora" and refusal.get("reason") and not refusal.get("seal"),
        refusal)

public, status = civic_api.get(civic, ["events"], {}, Caller(local=False))
mine, status_cy = civic_api.get(civic, ["events"], {}, Caller(local=False, person="cy"))
assert_("from another address with no key the admitted acts alone are read, the refused and the observed withheld and counted; the size is the view's, "
        "numbered from nought; the head is the whole record's",
        status == 200 and all(e["source"] == "act" for e in public["events"]) and public["withheld"] == sources["refused"] + sources["observed"] and
        public["size"] == len(public["events"]) == everything["size"] - public["withheld"] and
        [e["index"] for e in public["events"]] == list(range(public["size"])) and
        public["head"] == everything["head"] and "admitted acts" in public["view"],
        [public.get("size"), public.get("withheld"), public.get("view")])
assert_("cy, with a key, reads the admitted acts and cy's own refused answer, not ben's reading",
        status_cy == 200 and any(e["source"] == "refused" and e["author"] == "cy" for e in mine["events"]) and
        not any(e["source"] == "observed" for e in mine["events"]) and mine["withheld"] == sources["observed"],
        [mine.get("withheld"), mine.get("view")])
other, status_x = civic_api.get(civic, ["events"], {"as": ["ana"]}, Caller(local=False, person="cy"))
assert_("a key reads for its person alone", status_x == 403 and "cy" in other.get("error", ""), [status_x, other])

admitted_at = next(e["index"] for e in events if e["group"] == "agora" and e["kind"] == "answer" and e["source"] == "act" and
                   any(a["who"] == "the bakery" and a["role"] == "formed" for a in e["attendants"]))
st, status = civic_api.get(civic, ["spacetime"], {"after": [str(admitted_at)]}, HERE)
names = [p["name"] for p in st["participants"]]
meetings = sum(len(list(combinations(sorted({a["who"] for a in e["attendants"]}), 2))) for e in events)
assert_("the spacetime the keeper reads: a vertex for each event and the moment, a face for each meeting of a pair at an event, χ = V − E + F",
        status == 200 and len(st["vertices"]) == len(events) + 1 and len(st["faces"]) == meetings and
        st["euler"] == len(st["vertices"]) - len(st["segments"]) + len(st["faces"]),
        [len(st.get("vertices", [])), len(st.get("faces", [])), meetings])
decoded = all(f"kind={events[f['from']]['kind']}" in [st["atoms"][a] for a in f["spin"]] and
              f"in={events[f['from']]['group']}" in [st["atoms"][a] for a in f["spin"]] for f in st["faces"])
assert_("every face's spin names the event that opened it, its kind and its group", decoded)
net = st.get("network") or {}
ag, bk = names.index("agora"), names.index("the bakery")
link = [l for l in net.get("links", []) if {l["a"], l["b"]} == {ag, bk}]
assert_("the network just after the bakery's admission links the root and the bakery by the bakery's being formed within it (←within)",
        net.get("after") == admitted_at and len(link) == 1 and "←within" in [st["atoms"][a] for a in link[0]["spin"]],
        [net.get("after"), link and [st["atoms"][a] for a in link[0]["spin"]]])

outside, _ = civic_api.get(civic, ["spacetime"], {}, Caller(local=False))
member, _ = civic_api.get(civic, ["spacetime"], {}, Caller(local=False, person="ana"))


def held_to(d: dict, group: str) -> int:
    ix = [p["name"] for p in d["participants"]].index(group)
    return sum(1 for f in d["faces"] if ix in f["pair"] and any("holds=" in d["atoms"][a] for a in f["spin"]))


assert_("an outsider sees no position on any face to the quiet kitchen, which shows its holders to its members alone; ana, a member, sees them",
        held_to(outside, "the quiet kitchen") == 0 and held_to(member, "the quiet kitchen") > 0 and held_to(outside, "the bakery") > 0,
        [held_to(outside, "the quiet kitchen"), held_to(member, "the quiet kitchen"), outside.get("view")])

again, _ = civic_api.get(civic, ["events"], {}, HERE)
assert_("reading changes no record, and a reading is kept while the node's records stand",
        {n: (len(node.hosted(n).record), len(node.hosted(n).journal)) for n in node.communities} == sizes and again is everything)
clock.advance(5)
civic.act("the bakery", "ana", "say", {"text": "the ovens are lit"})
after_act, _ = civic_api.get(civic, ["events"], {}, HERE)
assert_("one more act at the node is read at once: the record is one event longer and its head another",
        after_act["size"] == everything["size"] + 1 and after_act["head"] != everything["head"], [after_act.get("size"), everything.get("size")])
