"""Participant-initiated reading of public charter drafts in the reader's own trial."""

from datetime import datetime
from pathlib import Path

from energy_charter_mandates import seat_rights
from energy_charter_round import ROUND, authorization
from energy_manuscript import CHARTER, STORES, home_reading, read_record, text
from energy_progression import current_phase, phase_four_release
from energy_roster import roster, target_for
from energy_withholding import withheld_trial


DENIED = "Published charters are unavailable for this reader."


def published_sources(homes, docs, release, authorized_at):
    """Return verbatim terms; the digest authenticates the author's entire deposited JSON document."""
    start = datetime.fromisoformat(authorized_at)
    holdings = {home: {h["id"]: h for h in folded["state"]["holdings"]} for home, (_, folded) in homes.items()}
    sources = []
    for doc in docs:
        if doc.get("origin round") != ROUND or doc["kind"] != "charter" or doc["topic"] != "charter":
            continue
        value = doc["value"]
        if (value.get("publish") is not True or value.get("supersedes") is not None
                or value.get("consulted draft") is not None or not all(text(value.get(k)) for k in CHARTER)):
            continue
        home, n = doc["home"], doc["n"]
        raw, _ = homes[home]
        fields = raw["record"][n-1]["fields"]
        holding = holdings[home].get(fields["holding"], {})
        if (fields.get("registration") != release["registration"] or fields.get("release") != release["seal"]
                or datetime.fromisoformat(doc["when"]) < start or holding.get("visibility") != "public"
                or holding.get("withdrawn") is not False or holding.get("pending") is not False
                or holding.get("digest") != doc["digest"]):
            continue
        sources.append({**{k: doc[k] for k in ("home", "n", "seal", "author", "digest", "when")},
                        "holding":fields["holding"], "value":{k: value[k] for k in CHARTER}})
    return sorted(sources, key=lambda source: (source["home"], source["n"]))


def participant_shelf(identity, target, *, stores=None, cache=None):
    people = roster()
    person = next((p for p in people if p["agent"] == identity and p["provider"] == "openai"), None)
    if person is None or target != target_for(person):
        raise ValueError(DENIED)
    stores = Path(stores or STORES)
    cache = {} if cache is None else cache
    trial = f"{person['arm']}-{person['replication']}"
    group = [p for p in people if p["arm"] == person["arm"] and p["replication"] == person["replication"]]
    try:
        authorized = authorization()
        release = phase_four_release(trial, stores)
        if (not authorized or not release or authorized["registration"] != release["registration"]
                or current_phase(trial, stores, release["registration"]) != 4 or withheld_trial(trial, stores, cache)):
            raise ValueError(DENIED)
        homes, docs, _ = home_reading(trial, group, stores, release, cache)
        sources = published_sources(homes, docs, release, authorized["authorizedAt"])
        # Recheck the reader's seat and the active phase after replaying the other four homes.
        raw, folded = read_record(stores/trial/"communities"/person["community"]/"hosted.json", cache)
        local = [p for p in group if p["community"] == person["community"]]
        if ("consult" not in seat_rights(raw, folded, local).get(identity, ())
                or current_phase(trial, stores, release["registration"]) != 4 or withheld_trial(trial, stores, cache)):
            raise ValueError(DENIED)
        return [{k: row[k] for k in ("home", "n", "seal", "author", "digest", "value")} for row in sources]
    except (OSError, ValueError, KeyError, TypeError, IndexError, RuntimeError):
        raise ValueError(DENIED) from None
