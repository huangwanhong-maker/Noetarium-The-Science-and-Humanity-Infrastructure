"""A small invented society for looking at the civic page (tests/drive_civic.mjs walks the page over it; not in the suite): a place,
four persons, a community with a working group, a guild, a cooperative, an agent with a passport that formed a group of its own, a
petition that awaits a consent and then the registrar, a petition returned with what is to be mended, a bill adopted and a bill that
awaits a vote. Every party is invented.

    python applications/koinonia/tests/seed_civic.py <an empty folder for the store> [the node's address]
    python applications/koinonia/serve.py --port 9431 --store <that folder>
    node applications/koinonia/tests/drive_civic.mjs http://127.0.0.1:9431/ <a folder for pictures>
"""
import json
import sys
from pathlib import Path

APP = Path(__file__).resolve().parents[1]
ROOT = APP.parents[1]
sys.path[:0] = [str(APP), str(ROOT / "api" / "python")]

from koinonia import civic_api  # noqa: E402
from koinonia.civic import Civic  # noqa: E402
from koinonia.gateway import Gateway  # noqa: E402
from koinonia.node import Node  # noqa: E402

if len(sys.argv) < 2:
    sys.exit(__doc__)
folder = Path(sys.argv[1])
if folder.exists() and any(folder.iterdir()):
    sys.exit("the folder is not empty: the seed begins from an empty store and removes nothing")
node = Node(folder, name="trial", url=sys.argv[2] if len(sys.argv) > 2 else "http://127.0.0.1:9431/")
civic = Civic(node)
gw = Gateway(node); gw.civic = civic
civic.open("agora", "mira", "A place where persons and agents form groups, and each group makes its own law.", "Mira")
for who, label in (("ana", "Ana"), ("ben", "Ben"), ("chidi", "Chidi")):
    civic.person(who, label)

def form(within, who, kind, name, purpose, others=(), decide=None):
    d = civic.draft(kind, name, purpose, who, list(others))
    p = civic.petition(within, who, kind, name, d["charter"], d["holders"])
    assert p["admitted"], p
    for o in others:
        r = civic.act(within, o, "attest", {"formation": p["id"]}); assert r["admitted"], r
    if decide:
        r = civic.act(within, decide, "answer", {"id": p["id"], "outcome": "admitted"}); assert r["admitted"], r
    return p["id"]

form("agora", "ana", "community", "readers circle", "To read one book a month and say what it changed.", ["ben"], "mira")
form("readers circle", "ana", "working group", "the indexers", "To index the library by the end of the term.", ["ben"])
form("agora", "chidi", "guild", "the binders", "To bind and mend books by a tried method.", [], "mira")
form("agora", "ben", "cooperative", "paper pool", "To buy paper together and share it by need.", ["chidi"], "mira")
# an agent of Ana's household forms a group of its own
civic_api.household(civic, "ana", [{"name": "scribe", "provider": "provider-a"}])
issued = civic_api.passport(civic, "ana", {"operative": "ana/scribe", "bundles": ["take part", "form groups", "hold office"], "model": "model-x"})
H = {"Authorization": "Bearer " + issued["credential"]}
def call(method, path, body=None):
    return gw.handle(method, path, {}, H, body, "127.0.0.1")[:2]
assert call("POST", "/c/agora/present", {"passport": issued["passport"]})[0] == 201
assert call("POST", "/c/agora/acts", {"kind": "join", "fields": {"position": "resident"}})[0] == 201
charter = civic.draft("community", "scribes circle", "To keep fair copies of what the place decides.")["charter"]
assert call("POST", "/c/agora/acts", {"kind": "request", "fields": {"type": "formation", "id": civic.next_id("agora", "f"), "kind": "community", "name": "scribes circle", "charter": charter}, "holders": [["ana/scribe", "steward"]]})[0] == 201
r = civic.act("agora", "mira", "answer", {"id": [p["id"] for p in node.session("agora").formation()["petitions"]][0], "outcome": "admitted"}); assert r["admitted"], r
assert call("POST", "/c/scribes circle/present", {"passport": issued["passport"]})[0] == 201
# a bill adopted in the readers circle, and one that awaits Ben's vote
doc = civic.hall("readers circle", "ana")["charter"]["charter"]
e = json.loads(json.dumps(doc)); e["receiving"]["per round"] = 7
b = civic.bill("readers circle", charter=e)
civic.act("readers circle", "ana", "propose", {"id": "b-1", "level": b["level"], "title": "A smaller receiving capacity", "change.patch": b["patch"]})
for w in ("ana", "ben"): civic.act("readers circle", w, "vote", {"id": "b-1", "value": "yes"})
civic.act("readers circle", "ana", "amend", {"id": "b-1"})
doc = civic.hall("readers circle", "ana")["charter"]["charter"]
e = json.loads(json.dumps(doc)); e["formation"]["term"] = 4
b = civic.bill("readers circle", charter=e)
civic.act("readers circle", "ana", "propose", {"id": "b-2", "level": b["level"], "title": "A longer term for petitions", "change.patch": b["patch"]})
civic.act("readers circle", "ana", "vote", {"id": "b-2", "value": "yes"})
# a petition that awaits the registrar, and one that awaits a consent
d = civic.draft("society", "the lettered", "Readers, binders and scribes under a common law.", "chidi", ["ana"])
civic.petition("agora", "chidi", "society", "the lettered", d["charter"], d["holders"])
# a petition the registrar returned with what is to be mended, which its petitioner revises from the page
d = civic.draft("commons", "seed library", "To keep seeds and lend them.", "ben", [])
p = civic.petition("agora", "ben", "commons", "seed library", d["charter"], d["holders"]); assert p["admitted"], p
r = civic.act("agora", "mira", "answer", {"id": p["id"], "outcome": "returned", "finding": "Say in the purpose who may borrow seeds, and what they bring back."}); assert r["admitted"], r
civic.act("readers circle", "ben", "say", {}, body="The index is under way.")
civic_api.post(civic, ["works"], {"group": "readers circle", "title": "The reading list", "href": "observatory.html", "note": "an example of a work attached to its group"})
print("seeded", sorted(node.communities))
