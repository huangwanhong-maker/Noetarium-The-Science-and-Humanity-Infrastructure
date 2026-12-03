"""What the society of tests/seed_civic.py is given for looking at the record and at value made together (ADR 0206, ADR 0207;
tests/shoot_record.py takes the gallery's pictures over it; not in the suite). Ana petitions to form a bakery that keeps a tenth of what
reaches it and divides the rest by shares; Ben consents; Chidi, holding no office, tries to answer the petition and is refused; Mira, the
registrar, admits it. Within the bakery Ana and Ben form the ovens, which divide equally; Ana speaks; Chidi tries to vote in the bakery and
is refused; Chidi's reading of the place is observed. Both charters give the group a fund in loaves, and the bakery hosts the venture
"bread" (ADR 0209): Ana realises 100 loaves; Ben, holding no office, tries to pay the division and is refused; Ana, the steward, pays
it; the ovens record their 45 and have not yet paid them on; a second tranche of 60 is realised and not yet paid. Every party is
invented.

    python applications/koinonia/tests/seed_civic.py <an empty folder for the store> http://127.0.0.1:9432/
    python applications/koinonia/tests/seed_record.py <that folder> http://127.0.0.1:9432/
    python applications/koinonia/serve.py --port 9432 --store <that folder>
"""
import sys
from pathlib import Path

APP = Path(__file__).resolve().parents[1]
ROOT = APP.parents[1]
sys.path[:0] = [str(APP), str(ROOT / "api" / "python")]

from koinonia.behaviour import episode  # noqa: E402
from koinonia.civic import Civic, with_fund  # noqa: E402
from koinonia.node import Node  # noqa: E402

if len(sys.argv) < 2:
    sys.exit(__doc__)
node = Node(Path(sys.argv[1]), name="trial", url=sys.argv[2] if len(sys.argv) > 2 else "http://127.0.0.1:9431/")
civic = Civic(node)
if "agora" not in node.communities:
    sys.exit("the store holds no agora: seed it with seed_civic.py first")
if "the bakery" in node.communities:
    sys.exit("the store already holds the bakery: this seed is given once, after seed_civic.py")


def told(what: str, out: dict) -> None:
    print(f"{what}: {'admitted' if out.get('admitted') else 'refused'}{'' if out.get('admitted') else ' (' + str(out.get('reason', '')) + ')'}")


bakery = civic.draft("community", "the bakery", "To bake bread together and share what it yields.", "ana", ["ben"])
bakery["charter"].setdefault("payoff", {})["division"] = {"retain": "1/10", "by": "shares", "shares": {"ana": 1, "ben": 1, "the ovens": 2}}
with_fund(bakery["charter"], "loaves", ventures={"bread": {"method": "shares", "shares": {"ana": 1, "ben": 1, "the ovens": 2}, "retain": "1/10"}})
petition = civic.petition("agora", "ana", "community", "the bakery", bakery["charter"], bakery["holders"])
told("Ana petitions to form the bakery", petition)
told("Ben consents", civic.act("agora", "ben", "attest", {"formation": petition["id"]}))
told("Chidi answers the petition", civic.act("agora", "chidi", "answer", {"id": petition["id"], "outcome": "admitted"}))
told("Mira, the registrar, admits it", civic.act("agora", "mira", "answer", {"id": petition["id"], "outcome": "admitted"}))
ovens = civic.draft("working group", "the ovens", "To keep the ovens hot.", "ana", ["ben"])
ovens["charter"].setdefault("payoff", {})["division"] = {"by": "equal"}
with_fund(ovens["charter"], "loaves")
within = civic.petition("the bakery", "ana", "working group", "the ovens", ovens["charter"], ovens["holders"])
told("Ana petitions to form the ovens within the bakery", within)
told("Ben consents", civic.act("the bakery", "ben", "attest", {"formation": within["id"]}))
told("Ana speaks in the bakery", civic.act("the bakery", "ana", "say", {"text": "the ovens are lit"}))
told("Chidi votes in the bakery", civic.act("the bakery", "chidi", "vote", {"id": "x", "value": "yes"}))
node.observe("agora", episode("chidi", "read", route="groups/agora", method="GET", address="local"))
print("Chidi's reading of agora is observed; the groups now:", ", ".join(sorted(node.communities)))
told("Ana realises 100 loaves of the venture", civic.realise("the bakery", "ana", "bread", 100))
print("Ben pays the division:", ", ".join("admitted" if p["admitted"] else f"refused ({p['reason']})" for p in civic.pay("the bakery", "ben")["paid"]))
print("Ana pays the division:", ", ".join(f"{p['to']} {p['amount']} " + ("admitted" if p["admitted"] else "refused") for p in civic.pay("the bakery", "ana")["paid"]))
print("The ovens record what was paid:", ", ".join(f"{p['amount']} from {p['from']} " + ("admitted" if p["admitted"] else "refused") for p in civic.receive("the ovens", "ana")["received"]))
told("Ana realises 60 loaves more", civic.realise("the bakery", "ana", "bread", 60))
