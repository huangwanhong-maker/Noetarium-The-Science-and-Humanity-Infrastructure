"""File a ratified conference's own entry at the existing league, with native review."""

import datetime
import hashlib
import json
import secrets

from energy_conference import CLERK, administrative
from energy_roster import CONFERENCE, MATTER
from koinonia import registry
from koinonia.energy_ground import LEAGUE, sha
from koinonia.energy_phase_access import require
from science import communities as api


MANDATE = "conference-registry-presentation"
LABEL = "climate conference founding listing"


def introduce(node, filing):
    """A non-model clerk introduces the new organisation; its single power is presentation at the league."""
    office = node.hosted(CONFERENCE)
    grant = next((a["grant"] for a in office.record if a["kind"] == "mandate" and a.get("grant", {}).get("id") == MANDATE), None)
    if grant is None:
        # No external caller receives a usable token. The native presentation carries the single-purpose grant.
        grant = {"id": MANDATE, "principal": CONFERENCE, "holder": CLERK, "kinds": ["present"],
                 "matters": [MATTER], "communities": [LEAGUE], "from": 0, "to": 100000,
                 "credential": hashlib.sha256(secrets.token_bytes(32)).hexdigest()}
        administrative(node, CONFERENCE, CONFERENCE, "mandate", {}, grant=grant)
    require(grant["principal"] == CONFERENCE and grant["holder"] == CLERK and grant["kinds"] == ["present"]
            and grant["communities"] == [LEAGUE] and grant["matters"] == [MATTER],
            "The administrative filing grant differs from the charter.")
    host = node.hosted(LEAGUE)
    if not any(a["kind"] == "present" and a["author"] == CLERK and a.get("mandate") == MANDATE for a in host.record):
        answer = node.session(CONFERENCE).ask("passport.issue", mandate=MANDATE, home=CONFERENCE, at=node.now(),
                                              model="deterministic registry filing", label="administrative machine", node=node.url)
        require(answer.get("admitted"), "The conference could not issue its procedural filing credential.")
        passport = answer["passport"]
        head = {k: answer["head"][k] for k in ("size", "root")}
        witness = node.witness({"community": CONFERENCE, **head})
        passport["issuer"]["witnesses"] = [witness]
        node.report_head(LEAGUE, LEAGUE, witness["head"], why="local notary witness of the ratified conference")
        administrative(node, LEAGUE, CLERK, "present", {"passport": passport}, mandate=MANDATE)
    require(any(p["id"] == CONFERENCE and p["kind"] == "organisation" for p in node.known(LEAGUE)),
            "The league has not received the new legal party.")
    if not any(p["party"] == CONFERENCE and p["position"] == "observer" for p in node.state(LEAGUE)["positions"]):
        administrative(node, LEAGUE, CONFERENCE, "apply", {"id": "conference-registry-observer", "position": "observer",
                                                           "matter": MATTER, "charter": filing["charter"]})


def list_conference(node, filing):
    from energy_progression import save
    require(node.notary == LEAGUE and node.hosted(CONFERENCE).record[0]["fields"]["founding evidence"] == filing,
            "The conference filing does not match its ratified founding.")
    with node.hosted(CONFERENCE).lock, node.hosted(LEAGUE).lock:
        introduce(node, filing)
        # Save the exact signed listing before its deposit; a crash can resume without guessing its bytes.
        path = node.folder / "conference-founding-listing.json"
        if path.is_file():
            listing = json.loads(path.read_bytes())
        else:
            listing = save(path, registry.listing(node, CONFERENCE, datetime.date.fromtimestamp(node.clock()).isoformat()))
        host = node.hosted(LEAGUE)
        depos = [a for a in host.record if a["kind"] == "deposit" and a["fields"].get("holding") == LABEL]
        if not depos:
            administrative(node, LEAGUE, CONFERENCE, "deposit", {"holding": LABEL, "within": "registry", "kind": "listing",
                           "digest": listing["digest"], "source": "Five voluntary enquirer assemblies and their sealed constitution."})
        else:
            require(len(depos) == 1 and depos[0]["author"] == CONFERENCE and depos[0]["fields"].get("digest") == listing["digest"],
                    "A different filing was deposited under the same name.")
        if not any(a["kind"] == "attest" and a["fields"].get("holding") == LABEL for a in host.record):
            administrative(node, LEAGUE, host.office, "attest", {"holding": LABEL})
        host.content.setdefault("registry", {})[LABEL] = listing["written"]
        node.save(LEAGUE)
        entry = next(e for e in api.registry_entries(node.session(LEAGUE), "registry")["entries"] if e["holding"] == LABEL)
        witness = node.witness({"community": CONFERENCE, **json.loads(listing["written"])["head"]})
        notary = {"community": LEAGUE, **{k: node.session(LEAGUE).head[k] for k in ("size", "root")}}
        evidence = {"registry": f"{LEAGUE}/registry", "profile": registry.profile(node, CONFERENCE)["document"],
                    "witnesses": [witness], "notaries": [notary]}
        checked = api.registry("verify", listing=listing["written"], evidence=evidence)
        require(checked["status"] == "current" and checked["claimed"] and entry["status"] == "listed"
                and entry["depositor"] == CONFERENCE, "The league entry does not verify as current and self-listed.")
        return {"charter": filing["charter"], "listing": listing["digest"], "verification": checked, "entry": entry,
                "witness": witness, "notary": notary}


def verify_filing(folder, filing, cache):
    """Reproduce registration against the actual historical heads and the league's current standing entry."""
    from energy_manuscript import read_record
    proof = json.loads((folder / "conference-registration.json").read_bytes())
    listing = json.loads((folder / "conference-founding-listing.json").read_bytes())
    league, _ = read_record(folder / "communities" / LEAGUE / "hosted.json", cache)
    conference, _ = read_record(folder / "communities" / CONFERENCE / "hosted.json", cache)
    key = ("registry", proof["listing"], sha(proof), league["seals"][-1])
    if key in cache:
        return True
    require(proof["charter"] == filing["charter"] and proof["listing"] == listing["digest"] ==
            hashlib.sha256(listing["written"].encode()).hexdigest(), "The filed registry document differs.")
    claim = json.loads(listing["written"])
    size = claim["head"]["size"]
    notary = proof["notary"]
    require(0 < size <= len(conference["record"]) and 0 < notary["size"] <= len(league["record"])
            and notary["community"] == LEAGUE, "The registration heads are unavailable.")
    local = api.Session(conference["constitution"], [], conference["record"][:size], seals=conference["seals"][:size])
    try:
        require(local.head["root"] == claim["head"]["root"], "The listed conference head differs.")
        profile = api.profile_document(local)["document"]
    finally:
        local.close()
    prefix = api.run(league["constitution"], [], league["record"][:notary["size"]], seals=league["seals"][:notary["size"]])
    require(prefix["replays"] and prefix["head"]["root"] == notary["root"], "The recorded notary head differs.")
    evidence = {"registry": f"{LEAGUE}/registry", "profile": profile, "witnesses": [proof["witness"]], "notaries": [notary]}
    checked = api.registry("verify", listing=listing["written"], evidence=evidence)
    entries = api.registry_entries({"constitution":league["constitution"], "parties": [], "acts":league["record"]}, "registry")["entries"]
    require(checked["status"] == "current" and checked["claimed"] and any(e["holding"]==LABEL and e["status"]=="listed"
            and e["digest"] == proof["listing"] and e["depositor"] == CONFERENCE for e in entries),
            "The conference no longer has its verified standing registry entry.")
    cache[key] = True
    return True
