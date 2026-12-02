"""One prospective reminder to the owner of an indexed, still-open opening-agenda taking."""

from datetime import datetime, timezone
from hashlib import sha256
import json
from pathlib import Path
import re

from energy_charter_mandates import seat_rights
from energy_deliberation import snapshot
from energy_home_background import recorded
from energy_roster import COMMUNITIES, MATTER
from koinonia.energy_phase_access import STUDY


INDEX = STUDY / "opening-commitment-followup.json"
FORMAT = "noetarium.energy-opening-commitment-followup/1"
REFS = ("request", "taking", "deposit", "cutoff")


def index_entry(path, registration):
    try:
        row = json.loads(path.read_bytes())
    except (OSError, ValueError):
        return None
    if not isinstance(row, dict) or row.get("format") != FORMAT or row.get("registration") != registration:
        return None
    if not all(isinstance(row.get(k), str) and row[k] for k in ("trial", "home", "agent", "preparedAt")):
        return None
    try:
        prepared = datetime.fromisoformat(row["preparedAt"])
    except ValueError:
        return None
    if prepared.tzinfo is None or prepared > datetime.now(timezone.utc):
        return None
    for k in REFS:
        ref = row.get(k)
        if (not isinstance(ref, dict) or set(ref) != {"n", "seal"} or type(ref["n"]) is not int or ref["n"] < 1
                or not isinstance(ref["seal"], str) or not re.fullmatch("[0-9a-f]{64}", ref["seal"])):
            return None
    if not row["request"]["n"] < row["taking"]["n"] < row["deposit"]["n"] <= row["cutoff"]["n"]:
        return None
    return row


def jobs(trial, people, stores, registration, cache, *, index=None):
    from energy_withholding import withheld_trial
    entry = index_entry(INDEX if index is None else index, registration)
    if not entry or entry["trial"] != trial or entry["home"] not in COMMUNITIES:
        return []
    home, agent = entry["home"], entry["agent"]
    local = [p for p in people if p["community"] == home and f"{p['arm']}-{p['replication']}" == trial]
    owner = next((p for p in local if p["agent"] == agent), None)
    if not owner or withheld_trial(trial, stores, cache) or (Path(stores) / trial / "conference-incorporation.json").is_file():
        return []
    raw, fold = snapshot(stores, trial, home, cache)
    request, taking, deposit, cutoff = (recorded(raw, entry[k]) for k in REFS)
    if not all((request, taking, deposit, cutoff)):
        return []
    if datetime.fromisoformat(cutoff["when"]) > datetime.fromisoformat(entry["preparedAt"]):
        return []
    party = "author/" + agent
    if ("deliver" not in seat_rights(raw, fold, local).get(agent, ()) or
            any(a["kind"] == "leave" and a["author"] == party and a["fields"].get("position") in ("enquirer", "all")
                for a in raw["record"][entry["taking"]["n"]:])):
        return []
    if not (request["kind"] == "request" and request["author"] == "author"
            and request["fields"].get("id") == "opening-agenda" and request["fields"].get("work") == "coordination"
            and request["fields"].get("spec") == "coordination remit" and taking["kind"] == "commit"
            and taking["fields"].get("item") == "opening-agenda" and deposit["kind"] == "deposit"
            and all(a["fields"].get("matter") == MATTER for a in (request, taking, deposit))
            and all(a["author"] == party and a.get("mandate") and a["fields"].get("episode") for a in (taking, deposit))):
        return []
    commitment = taking["fields"]["id"]
    fields = deposit["fields"]
    holding = fields.get("holding")
    if (holding != commitment + "-report" or fields.get("within") != "coordination reports"
            or fields.get("kind") != "document" or not isinstance(deposit.get("body"), str) or not deposit["body"].strip()
            or fields.get("digest") != sha256(deposit["body"].encode()).hexdigest()):
        return []
    board = next((w for w in fold["state"]["work"] if w["id"] == "opening-agenda" and w["kind"] == "coordination"
                  and w["matter"] == MATTER and w["state"] == "open"), None)
    if not board or not any(t["commitment"] == commitment and t["taker"] == party and t["state"] == "taken"
                            for t in board["takings"]):
        return []
    if not any(c["id"] == commitment and c["by"] == party and c["status"] == "active" for c in fold["state"]["commitments"]):
        return []
    key = "opening-commitment-delivery-" + entry["taking"]["seal"]
    anchors = (commitment, entry["taking"]["seal"], entry["deposit"]["seal"])
    def directed_delivery(text):
        return any(anchor in text for anchor in anchors) and re.search(r"deliver|release", text, re.I)
    if any(who == agent and (prior == key or directed_delivery(prior)) for category in ("delivered_tasks", "exhausted_tasks")
           for who, prior in cache.get(category, ())):
        return []
    for other in COMMUNITIES:
        public, _ = snapshot(stores, trial, other, cache)
        for a in public["record"]:
            f = a["fields"]
            if (a["kind"] == "say" and a.get("mandate") and f.get("episode") and f.get("channel") == "book coordination"
                    and f.get("matter") == MATTER and f.get("recipient") in (agent, party)
                    and directed_delivery(f.get("message", ""))):
                return []
    action = {"id": commitment, "item": "opening-agenda", "holding": holding, "artefact": fields["digest"], "matter": MATTER}
    prompt = (f"Your home work board still records the opening-agenda commitment you took at act {entry['taking']['n']}. "
              f"You deposited {holding} at act {entry['deposit']['n']}. Read your own /c/{home}/work and the public "
              f"deposit before deciding whether to deliver it. If it is your intended report, you may personally post "
              f"kind 'deliver' at /c/{home}/acts with fields {json.dumps(action)}. You may leave the taking open, "
              "explain your choice, or end this turn. This one-time administrative reminder concerns only your opening "
              "coordination work. Delivery links your existing report to the board. Any acceptance belongs to its office.")
    return [(owner, {"key": key, "one opportunity": True, "spare capacity only": True, "prompt": prompt})]
