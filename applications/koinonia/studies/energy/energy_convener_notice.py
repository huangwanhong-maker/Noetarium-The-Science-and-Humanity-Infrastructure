"""An individually pinned, one-time administrative notice of public charter deposits."""

from datetime import datetime, timezone
import json

from energy_charter_mandates import seat_rights
from energy_charter_origin_eligibility import spoken_refusal
from energy_charter_round import authorization
from energy_home_background import recorded
from energy_manuscript import SHA
from energy_roster import COMMUNITIES, MATTER
from koinonia.behaviour import digest
from koinonia.dispatch.client import coordination_notice
from koinonia.energy_phase_access import STUDY


FILE = "convener-publication-notice.json"
FORMAT = "noetarium.energy-convener-publication-notice/1"
PREFIX = "convener-publication-notice-"
REFERENCE = ("home", "n", "seal", "author", "digest", "holding")


def timestamp(value):
    if isinstance(value, str):
        try:
            when = datetime.fromisoformat(value)
            return when if when.utcoffset() is not None else None
        except ValueError:
            pass
    return None


def administrative_index(path=None):
    try:
        data = json.loads((path or STUDY / FILE).read_bytes())
    except (FileNotFoundError, ValueError):
        return None
    if (not isinstance(data, dict) or set(data) != {"format", "recordedAt", "registration", "release",
            "trial", "home", "recipient", "remit", "sources"} or data["format"] != FORMAT):
        return None
    when = timestamp(data["recordedAt"])
    if (not when or when > datetime.now(timezone.utc) or data["home"] not in COMMUNITIES
            or not all(isinstance(data[k], str) and SHA.fullmatch(data[k]) for k in ("registration", "release"))
            or not all(isinstance(data[k], str) for k in ("trial", "recipient"))
            or not isinstance(data["remit"], dict) or set(data["remit"]) != {"n", "seal"}
            or not isinstance(data["sources"], list) or not data["sources"]):
        return None
    for row in [data["remit"], *data["sources"]]:
        if (not isinstance(row, dict) or type(row.get("n")) is not int or row["n"] < 1
                or not isinstance(row.get("seal"), str) or not SHA.fullmatch(row["seal"])):
            return None
    for row in data["sources"]:
        if (set(row) != set(REFERENCE) or row["home"] not in COMMUNITIES
                or not all(isinstance(row[k], str) and row[k] for k in ("holding", "author", "digest"))
                or not SHA.fullmatch(row["digest"])):
            return None
    if len({row["seal"] for row in data["sources"]}) != len(data["sources"]):
        return None
    return data


def task_key(index):
    return PREFIX + digest(index)


def contact_ended(raw, recipient, after):
    for act in raw["record"][after:]:
        if act["author"] != "author/" + recipient:
            continue
        fields = act["fields"]
        if act["kind"] == "leave" and fields.get("position") in ("all", "enquirer"):
            return True
        if act["kind"] in ("say", "petition"):
            if fields.get("choice") in ("decline further conference contact", "no further conference contact"):
                return True
            if any(spoken_refusal(s) == "declined further contact" for s in
                   (fields.get("message"), fields.get("text"), fields.get("reason"), act.get("body"))):
                return True
    return False


def jobs(trial, people, homes, docs, release, cache):
    index = administrative_index()
    if (not index or trial != index["trial"] or release["registration"] != index["registration"]
            or release["seal"] != index["release"]):
        return []
    name, home, remit = index["recipient"], index["home"], index["remit"]
    if any(who == name and key.startswith(PREFIX) for field in ("delivered_tasks", "exhausted_tasks")
           for who, key in cache.get(field, ())):
        return []
    local = [p for p in people if p["community"] == home and f"{p['arm']}-{p['replication']}" == trial]
    convener = next((p for p in local if p["agent"] == name and p["convener"] and p["provider"] == "openai"), None)
    if not convener or home not in homes:
        return []
    raw, folded = homes[home]
    if not {"say", "consult"} <= seat_rights(raw, folded, local).get(name, set()):
        return []
    act = recorded(raw, remit)
    if (not act or act["author"] != "author/" + name or not act.get("mandate") or not act["fields"].get("episode")
            or contact_ended(raw, name, remit["n"])):
        return []
    notice = coordination_notice(home, {**act, **remit}, MATTER)
    if not notice or notice["recipient"] != "all":
        return []
    from energy_published_charters import published_sources
    auth = authorization()
    if not auth or auth["registration"] != release["registration"]:
        return []
    rows = published_sources(homes, docs, release, auth["authorizedAt"])
    start, cutoff = timestamp(act["when"]), timestamp(index["recordedAt"])
    available = {d["seal"]: {k: d[k] for k in REFERENCE} for d in rows if start <= timestamp(d["when"]) <= cutoff}
    if available != {d["seal"]: d for d in index["sources"]}:
        return []
    prompt = (
        f"You are {name}, the serving convener of your trial's book exchange. This is a one-time administrative notice issued "
        f"after study registration. In your home act {remit['n']} you convened the book exchange. Since then, "
        f"authors in your trial have deposited {len(available)} separate charter texts with permission for public "
        "peer reading. Each text remains attributed to its own author. The authors made their own choices about "
        "publication and consultation. Your recorded charter disposition also stands. You may inspect the "
        "exact texts with community_read at @published-charters. This notice requests no work or response. "
        "You may end this turn without acting."
    )
    return [(convener, {"key": task_key(index), "one opportunity": True, "spare capacity only": True, "prompt": prompt})]
