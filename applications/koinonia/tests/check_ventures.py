"""Checks of value made together at a node (ADR 0206; the communities domain's ventures), run by applications/koinonia/tests/run-tests.mjs.
No model is asked. One JSON object a line.

A node is opened with its root; persons take seats. Two of them petition to form a bakery whose draft charter declares how it divides what
reaches it (a share kept in its fund, shares for its two members and for the ovens, a working group it will form); the registrar admits
it; within the bakery the two form the ovens as of right, whose charter divides equally. A value made with the bakery and a third person
is read through the civic API: divided at the venture, then by the bakery's charter, then by the ovens', exactly and conserved, each
group's division shown in its hall. A reader who is no member of a group that shows its holders to no outsider sees what that group
passes as passed to its members, unnamed. The reading changes no record.

Then the value is made real (ADR 0209). Both charters are given a fund in loaves, the bakery's hosting the venture "bread". Ana realises
100 loaves; the ledger apportions them in whole loaves. A member who holds no office tries to pay the division and is refused by the
norms of access; the steward pays it. The ovens record what reached them and their convener pays it on. The tranche is then settled,
every act told in words in the hall's record and standing in the society's record of events.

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
from koinonia.civic import Civic, with_fund  # noqa: E402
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
with_fund(charter, "loaves", ventures={"bread": {"method": "shares", "shares": {"ana": 1, "ben": 1, "the ovens": 2}, "retain": "1/10"}})
petition = civic.petition("agora", "ana", "community", "the bakery", charter, draft["holders"])
consent = civic.act("agora", "ben", "attest", {"formation": petition["id"]})
decided = civic.act("agora", "keeper", "answer", {"id": petition["id"], "outcome": "admitted"})
inner = civic.draft("working group", "the ovens", "To keep the ovens hot.", "ana", ["ben"])
inner["charter"].setdefault("payoff", {})["division"] = {"by": "equal"}
with_fund(inner["charter"], "loaves")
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

# ---- Value made real: realised, apportioned in whole loaves, paid and received as acts (ADR 0209) ----
fund, status = civic_api.get(civic, ["groups", "the bakery", "ledger"], {"as": ["ana"]})
assert_("the bakery's ledger shows the fund its charter declares, in loaves and empty, and the venture it hosts",
        status == 200 and fund["fund"]["fund"] == "fund" and fund["fund"]["unit"] == "loaves" and fund["fund"]["quantity"] == 0 and
        [v["id"] for v in fund["fund"]["ventures"]] == ["bread"] and fund["standing"] == [], fund.get("fund"))
made, status = civic_api.post(civic, ["ventures", "realise"], {"group": "the bakery", "as": "ana", "venture": "bread", "amount": "100"})
bad, status_bad = civic_api.post(civic, ["ventures", "realise"], {"group": "the bakery", "as": "ana", "venture": "bread", "amount": "ten"})
led = civic.ledger("the bakery", "ana")
arr = led["arrivals"][0] if led["arrivals"] else {}
assert_("ana realises 100 loaves by a deposit naming the venture, admitted by the bakery's norms; the ledger apportions them by Hamilton: 10 kept, ana 23, ben 22, "
        "the ovens 45, 90 owed; an amount that is no whole number is refused before any act",
        status == 201 and made["admitted"] and arr.get("parts") == {"ana": 23, "ben": 22, "the ovens": 45} and arr.get("kept") == 10 and
        led["standing"][0]["owed"] == 90 and len(led["owed"]) == 3 and status_bad == 400, [made, arr, bad])
by_member, _ = civic_api.post(civic, ["ventures", "pay"], {"group": "the bakery", "as": "ben"})
by_steward, status = civic_api.post(civic, ["ventures", "pay"], {"group": "the bakery", "as": "ana"})
assert_("ben, a member holding no office, is refused each payment by the norms of access; the steward's three withdrawals are admitted",
        len(by_member["paid"]) == 3 and not any(p["admitted"] for p in by_member["paid"]) and status == 201 and len(by_steward["paid"]) == 3 and
        all(p["admitted"] for p in by_steward["paid"]), [by_member, by_steward])
waiting = civic.ledger("the ovens", "ana")
got, status = civic_api.post(civic, ["ventures", "receive"], {"group": "the ovens", "as": "ana"})
ovens_led = civic.ledger("the ovens", "ana")
convener = next((p["party"] for p in civic.reading("the ovens").state().get("positions", []) if p["position"] == "convener"), "")
on, _ = civic_api.post(civic, ["ventures", "pay"], {"group": "the ovens", "as": convener})
settled = civic.ledger("the bakery", "ana")
w = settled["standing"][0] if settled["standing"] else {}
assert_("the ovens see the 45 loaves paid to them and not yet recorded, record them, divide them equally by their own charter and their convener pays them on: the "
        "tranche is settled, 10 kept, ana 23 + 23 and ben 22 + 22, the ledger clean",
        len(waiting["to receive"]) == 1 and status == 201 and got["received"][0]["admitted"] and ovens_led["arrivals"][0]["parts"] == {"ana": 23, "ben": 22} and
        all(p["admitted"] for p in on["paid"]) and w.get("settled") and w.get("parties") == {"ana": 46, "ben": 44} and w.get("kept") == 10 and not settled["faults"],
        [waiting.get("to receive"), got, ovens_led.get("arrivals"), on, w, settled.get("faults")])
hall = civic.hall("the bakery", "ana")
told = [a["text"] for a in hall["record"]]
events = civic_api.get(civic, ["events"], {"as": ["keeper"]})[0]
kinds = [(e["group"], e["kind"]) for e in events.get("events", []) if e["source"] == "act"]
refusals = [(e["group"], e["kind"], e["author"]) for e in events.get("events", []) if e["source"] == "refused"]
assert_("the hall's record tells each act in words, and the society's record of events holds every deposit and withdrawal admitted, and ben's three refused "
        "requests to pay",
        any("realised 100 of the venture bread" in t for t in told) and any("paid ben 22" in t for t in told) and
        kinds.count(("the bakery", "withdraw")) == 3 and kinds.count(("the ovens", "deposit")) == 1 and kinds.count(("the ovens", "withdraw")) == 2 and
        refusals.count(("the bakery", "withdraw", "ben")) == 3, [told[-6:], kinds[-8:], refusals])
