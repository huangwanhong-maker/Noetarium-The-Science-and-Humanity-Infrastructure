"""One prospective administrative explanation of the exact-source consultation opt-in."""

from datetime import datetime, timezone
import json

from energy_charter_consultation import KEEP, REQUEST, WITHHOLD, disposition, nomination_request
from energy_charter_mandates import seat_rights
from energy_charter_origin_eligibility import exclusion_proof
from energy_charter_round import authorization
from energy_manuscript import SHA, encoded
from energy_roster import COMMUNITIES, MATTER
from koinonia.behaviour import digest
from koinonia.energy_phase_access import STUDY


FILE = "source-consultation-recovery.json"
FORMAT = "noetarium.energy-source-consultation-recovery/1"
PREFIX = "source-consultation-notice-"
REFERENCE = ("home", "n", "seal", "author", "digest")


def administrative_index(path=None):
    try:
        data = json.loads((path or STUDY / FILE).read_bytes())
        when = datetime.fromisoformat(data["recordedAt"])
        if (data["format"] != FORMAT or data["enabled"] is not True
                or data["authorization"] != "If such, solve this problem."
                or when.utcoffset() is None or when > datetime.now(timezone.utc)
                or not SHA.fullmatch(data["registration"]) or not data["trials"]):
            return None
        for trial, row in data["trials"].items():
            if not isinstance(trial, str) or not SHA.fullmatch(row["release"]) or not row["sources"]:
                return None
            if len({s["seal"] for s in row["sources"]}) != len(row["sources"]):
                return None
            for source in row["sources"]:
                if (set(source) != set(REFERENCE) or source["home"] not in COMMUNITIES
                        or type(source["n"]) is not int or source["n"] < 1
                        or not source["author"] or not SHA.fullmatch(source["seal"])
                        or not SHA.fullmatch(source["digest"])):
                    return None
        return data
    except (OSError, ValueError, TypeError, KeyError, AttributeError):
        return None


def task_key(index, who):
    return PREFIX + digest({"index": index, "recipient": who})


def eligible_sources(people, homes, docs, release, *, leaving=()):
    """Freeze only public, open sources whose own current authors have not refused further work."""
    from energy_published_charters import published_sources
    auth = authorization()
    if not auth or auth["registration"] != release["registration"]:
        return []
    public = {d["seal"] for d in published_sources(homes, docs, release, auth["authorizedAt"])}
    people_by_id = {p["agent"]: p for p in people}
    result = []
    for source in docs:
        if source["seal"] not in public or disposition(homes, release, source) or nomination_request(homes, release, source):
            continue
        person = people_by_id.get(source["author"])
        if not person or person["community"] != source["home"] or person["provider"] != "openai":
            continue
        raw, folded = homes[source["home"]]
        local = [p for p in people if p["community"] == source["home"]]
        if (not {"say", "consult"} <= seat_rights(raw, folded, local).get(source["author"], set())
                or exclusion_proof(person, raw, folded, release["registration"], leaving=leaving,
                                   include_prior_charters=False)):
            continue
        result.append({k: source[k] for k in REFERENCE})
    return sorted(result, key=lambda s: (s["home"], s["n"]))


def jobs(trial, people, homes, docs, release, cache):
    index = administrative_index()
    if not index or index["registration"] != release["registration"] or trial not in index["trials"]:
        return []
    pinned = index["trials"][trial]
    if pinned["release"] != release["seal"]:
        return []
    available = {s["seal"]: s for s in eligible_sources(people, homes, docs, release)}
    sources = [s for s in pinned["sources"] if available.get(s["seal"]) == s]
    delivered = set(cache.get("delivered_tasks", ())) | set(cache.get("exhausted_tasks", ()))
    offers = []
    for person in people:
        who = person["agent"]
        own = [s for s in sources if s["author"] == who]
        if not own or any(member == who and key.startswith(PREFIX) for member, key in delivered):
            continue
        prompt = (
            f"You are {who}, a current enquirer of {person['community']}. This is one administrative follow-up "
            "introduced after study registration to explain a newly available opt-in route. You already published "
            "your own charter text, but publication alone did not request nomination consultation. Your exact sources "
            f"are {encoded(own)}. Use community_read at @published-charters to read your unchanged text, "
            "and consult your own trial's public records before deciding. "
            "This is optional. You may end this turn silently. No nomination, new charter, agreement or vote is expected. "
            "If you personally wish to ask the five homes to consider nominations on one of these exact existing texts, "
            f"use community_act at /c/{person['community']}/acts with kind 'say' and fields "
            f"{encoded({'matter': MATTER, 'registration': release['registration'], 'release': release['seal'], 'choice': REQUEST})}, "
            "plus charter='<the exact seal of your chosen source>' and your own reason. This records only your request "
            "for consultation. It supplies no candidate, office, peer agreement, filing decision or personal consent. "
            "Each home and any nominee retain their separate decisions. You may instead say on the exact charter "
            f"with choice='{KEEP}' or '{WITHHOLD}', using the same matter and registration. Your earlier refusals "
            "and other authors' decisions stand. Use only your own trial's public sources."
        )
        offers.append((person, {"key": task_key(index, who), "one opportunity": True,
                                "spare capacity only": True, "prompt": prompt}))
    return offers
