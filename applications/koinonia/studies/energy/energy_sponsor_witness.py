"""Receiving authority for climate-book sponsorship passports and their follow-up invitations."""
import json

from energy_sponsorship import ended_request
from koinonia.energy_phase_access import require
from science import communities as api


def known_head(state, notary, head):
    return any(row["size"] == head["size"] and row["root"] == head["root"]
               for row in state.get("heads",{}).get(notary,[]))


def can_report(raw, state, notary, head, cache):
    """Try the office's exact report against a detached native record at its current round."""
    role = raw["constitution"]["passports"]["status by"]
    signer = raw["office"]
    if not any(p["party"] == signer and p["position"] == role for p in state["positions"]):
        return False
    key = ("sponsor witness office",raw["name"],raw["seals"][-1],raw["turn"],notary,head["root"])
    if key not in cache:
        act = {"author":signer,"kind":"report","turn":raw["turn"],"when":raw["record"][-1]["when"],
               "fields":{"head of":notary,"size":head["size"],"root":head["root"]}}
        demo = api.run(raw["constitution"],[],[*raw["record"],act])
        cache[key] = (len(demo["seals"]) == len(raw["seals"])+1 and demo["seals"][:-1] == raw["seals"]
                      and known_head(demo["state"],notary,head)
                      and any(p["party"]==signer and p["position"]==role for p in demo["state"]["positions"]))
    return cache[key]


def before_issuance(node, home):
    hosted = node.hosted(home)
    # The next household grant will need a fresh notary head. The existing one is enough to test the receiving office.
    head = node.session(node.notary).head
    require(can_report(hosted.to_json(),node.state(home),node.notary,head,{}),
            f"The receiving status office ({hosted.constitution['passports']['status by']}) cannot report a fresh notary head in {home}.")


def deferred_office(stores, trial, home, existing, cache):
    """Read-only operator preflight before any local principal credential or private holder file is created."""
    from energy_deliberation import snapshot
    from koinonia.energy_ground import LEAGUE
    raw,folded = snapshot(stores,trial,home,cache)
    if existing.is_file():
        certificate = json.loads(existing.read_bytes())["passport"]["issuer"]["witnesses"][0]
        notary,head = certificate["notary"],certificate["head"]
        if known_head(folded["state"],notary,head):
            return None
    else:
        notary,head = LEAGUE,snapshot(stores,trial,LEAGUE,cache)[1]["head"]
    return None if can_report(raw,folded["state"],notary,head,cache) else raw["constitution"]["passports"]["status by"]


def witness_receipt(node, home, passport):
    """Record a real local witness through the existing office, without presenting for the participant."""
    issuer = passport["issuer"]
    witnesses = issuer.get("witnesses",[])
    require(len(witnesses)==1 and witnesses[0].get("notary")==node.notary, "Missing local sponsorship witness.")
    head = witnesses[0]["head"]
    require(any(w["of"]==issuer["community"] and w["size"]==head["size"] and w["root"]==head["root"]
                for w in node.hosted(node.notary).witnessed), "The node has no matching institutional witness.")
    require(api.verify_passport(passport,notaries=[{"community":node.notary,**head}],host=home).get("holds"),
            "The passport does not verify against its local notary.")
    if not known_head(node.state(home),node.notary,head):
        require(can_report(node.hosted(home).to_json(),node.state(home),node.notary,head,{}),
                "The receiving status office cannot register this notary head at its current round.")
        outcome = node.report_head(home,node.notary,head,why="the household issued a witnessed home proposal mandate")
        require(outcome.get("admitted") and known_head(node.state(home),node.notary,head),
                f"The receiving status office has not registered this witness: {outcome.get('reason','no authoritative report')}.")


def invitation_key(raw, folded, person, petition, passport, cache):
    """Only an exact accepted head or the recorded return of the configured office reopens an exhausted invitation."""
    if (passport["holder"]["id"] != "author/"+person["agent"] or person["community"] != raw["name"]
            or any(ended_request(a,petition) for a in raw["record"][petition["source"]["n"]:])):
        return None
    witnesses = passport["issuer"].get("witnesses",[])
    if len(witnesses)!=1:
        return None
    witness = witnesses[0]
    head, notary = witness["head"], witness["notary"]
    state = folded["state"]
    base = "energy-p3-present-"+petition["source"]["seal"]
    role = raw["constitution"]["passports"]["status by"]
    known = known_head(state,notary,head)
    if not known and not can_report(raw,state,notary,head,cache):
        return None
    origin = petition["source"]["n"]
    def officer_key(current, size):
        tenure = next((p["since"] for p in current["positions"] if p["party"]==raw["office"] and p["position"]==role),None)
        for i in range(size-1,origin-1,-1):
            act = raw["record"][i]
            if (act["kind"]=="admit" and act["fields"].get("whom")==raw["office"] and act["fields"].get("position")==role
                    and act["turn"]==tenure):
                return base+"-office-"+raw["seals"][i]
        return None
    for i in range(petition["source"]["n"],len(raw["record"])):
        act = raw["record"][i]
        fields = act["fields"]
        if (known and act["kind"]=="report" and fields.get("head of")==notary
                and fields.get("root")==head["root"]):
            # A non-office report can be admitted merely as evidence. Confirm that this act actually added this head.
            key = ("sponsorship registered head",base,raw["seals"][i],notary,head["root"])
            if key not in cache:
                prior = api.run(raw["constitution"],[],raw["record"][:i],seals=raw["seals"][:i])
                here = api.run(raw["constitution"],[],raw["record"][:i+1],seals=raw["seals"][:i+1])
                cache[key] = (officer_key(here["state"],i+1) or base+"-witness-"+raw["seals"][i]) if (
                    prior["replays"] and here["replays"] and not known_head(prior["state"],notary,head)
                    and known_head(here["state"],notary,head)) else None
            if cache[key]:
                return cache[key]
    return officer_key(state,len(raw["record"])) or base
