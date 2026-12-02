"""The current enquirers and the actual public mandates they presented for this book."""

from energy_deliberation import electorate
from energy_roster import CONFERENCE, MATTER


def seat_rights(raw, folded, local):
    seats = electorate(raw, folded, local) or set()
    mandates = {m["id"]:m for m in folded["state"]["mandates"]}
    presented = [(a["author"],a["fields"]["passport"]) for a in raw["record"]
                 if a["kind"] == "present" and a["author"] in seats]
    turn = raw.get("turn", raw["record"][-1]["turn"])
    rights = {}
    for who, passport in presented:
        grant = passport["mandate"]
        current = mandates.get(grant["id"], {})
        bounds = grant.get("turns", {})
        if (passport["holder"].get("id") == who and passport["holder"].get("provider") == "openai"
                and current.get("holder") == who and current.get("revoked") is False
                and grant.get("principal") == "author" and grant.get("holder") == who
                and bounds.get("from",0) <= turn <= bounds.get("to",turn)
                and MATTER in grant.get("matters", ()) and {raw["name"],CONFERENCE} <= set(grant.get("communities", ()))):
            rights.setdefault(who.removeprefix("author/"),set()).update(grant.get("kinds", ()))
    return rights
