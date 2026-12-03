"""Checks of value made together at a node (ADR 0206; the communities domain's ventures), run by applications/koinonia/tests/run-tests.mjs.
No model is asked. One JSON object a line.

A node is opened with its root; persons take seats. Two of them petition to form a bakery whose draft charter declares how it divides what
reaches it (a share kept in its fund, shares for its two members and for the ovens, a working group it will form); the registrar admits
it; within the bakery the two form the ovens as of right, whose charter divides equally. A value made with the bakery and a third person
is read through the civic API: divided at the venture, then by the bakery's charter, then by the ovens', exactly and conserved, each
group's division shown in its hall. A reader who is no member of a group that shows its holders to no outsider sees what that group
passes as passed to its members, unnamed. The reading changes no record.

    python applications/koinonia/tests/check_ventures.py
"""

from __future__ import annotations

import json
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from nodecase import Clock  # noqa: E402

from koinonia import civic_api  # noqa: E402
from koinonia.civic import Civic  # noqa: E402
from koinonia.node import Node  # noqa: E402


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "ventures: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


folder = Path(tempfile.mkdtemp(prefix="koinonia-ventures-"))
node = Node(folder, name="test-node", url="http://127.0.0.1:9231/", clock=Clock(), operator="keeper")
civic = Civic(node)
civic.open("agora", "keeper", "A place where groups are formed.")
for who in ("ana", "ben", "cy"):
    civic.person(who)

draft = civic.draft("community", "the bakery", "To bake bread together and share what it yields.", "ana", ["ben"])
charter = draft["charter"]
charter.setdefault("payoff", {})["division"] = {"retain": "1/10", "by": "shares", "shares": {"ana": 1, "ben": 1, "the ovens": 2}}
petition = civic.petition("agora", "ana", "community", "the bakery", charter, draft["holders"])
consent = civic.act("agora", "ben", "attest", {"formation": petition["id"]})
decided = civic.act("agora", "keeper", "answer", {"id": petition["id"], "outcome": "admitted"})
inner = civic.draft("working group", "the ovens", "To keep the ovens hot.", "ana", ["ben"])
inner["charter"].setdefault("payoff", {})["division"] = {"by": "equal"}
asked = civic.petition("the bakery", "ana", "working group", "the ovens", inner["charter"], inner["holders"])
agreed = civic.act("the bakery", "ben", "attest", {"formation": asked["id"]})
assert_("a bakery whose draft charter declares its division is petitioned for, consented to and admitted, and the ovens are formed within it as of right",
        petition["admitted"] and consent["admitted"] and decided["admitted"] and "the bakery" in node.communities and agreed["admitted"] and
        "the ovens" in node.communities, [petition, decided, asked, agreed])

hall = civic.hall("the bakery", "ana")
assert_("the bakery's hall shows the division its charter declares", hall["division"]["declared"] == {"retain": "1/10", "by": "shares", "shares": {"ana": 1, "ben": 1, "the ovens": 2}}
        and not hall["division"]["withheld"], hall.get("division"))

sizes = {n: len(node.hosted(n).record) for n in node.communities}
read, status = civic_api.get(civic, ["groups", "the bakery", "ventures"], {"value": ["100"], "unit": ["loaves"], "with": ["the bakery:3,cy:1"]})
r = {k: v["exact"] for k, v in read.get("received", {}).items()}
assert_("a value of 100 made by the bakery (3) with cy (1) is read through the civic API: cy 25; the bakery keeps 15/2 and passes 135/8 to ana and to ben and 135/4 "
        "to the ovens it formed, which divides it equally: ana and ben each 135/4; conserved exactly, and no record changes",
        status == 200 and read["ok"] and r.get("cy") == "25" and r.get("ana") == "135/4" and r.get("ben") == "135/4" and
        read["retained"]["the bakery"]["exact"] == "15/2" and read["reaching"]["the ovens"]["exact"] == "135/4" and read["conserved"] and
        {n: len(node.hosted(n).record) for n in node.communities} == sizes, read)

refused, status2 = civic_api.get(civic, ["groups", "the bakery", "ventures"], {"value": ["100"], "with": ["the bakery:1"], "method": ["lottery"]})
assert_("a method the domain does not know is refused with the reason, not divided", status2 == 200 and not refused["ok"] and "lottery" in (refused.get("refused") or ""), refused)

# A group that shows its holders to no outsider: its members are named to its members and to no one else.
closed_draft = civic.draft("community", "the quiet kitchen", "To cook without being seen.", "ben", ["ana"])
closed = closed_draft["charter"]
closed.setdefault("payoff", {})["division"] = {"by": "equal"}
closed.setdefault("records", {}).setdefault("visibility", {})["holders"] = "members"
p2 = civic.petition("agora", "ben", "community", "the quiet kitchen", closed, closed_draft["holders"])
civic.act("agora", "ana", "attest", {"formation": p2["id"]})
civic.act("agora", "keeper", "answer", {"id": p2["id"], "outcome": "admitted"})
withheld = "holders" in set(civic.reading("the quiet kitchen").profile().get("withheld", [])) if "the quiet kitchen" in node.communities else None
as_cy = civic.ventures("the quiet kitchen", "10", "equal", contributions=[{"party": "the quiet kitchen"}], reader="cy")
as_ana = civic.ventures("the quiet kitchen", "10", "equal", contributions=[{"party": "the quiet kitchen"}], reader="ana")
assert_("a group that shows its holders to its members alone: an outsider sees what it passes as passed to its members, unnamed, the total the same; a member "
        "sees what each member receives",
        withheld is True and "members of the quiet kitchen" in as_cy["received"] and "ana" not in as_cy["received"] and as_cy["shown as members"] == ["the quiet kitchen"]
        and abs(as_cy["received"]["members of the quiet kitchen"]["value"] - 10) < 1e-12 and as_ana["received"]["ana"]["exact"] == "5" and
        as_ana["shown as members"] == [], [withheld, as_cy.get("received"), as_ana.get("received")])
