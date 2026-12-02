"""Read earlier contacts and members' own dispositions before an optional charter invitation."""

import re

from energy_charter_consultation import DECLINE as DECLINE_NOMINATION, KEEP, WITHHOLD
from energy_roster import MATTER


DECLINE = "decline charter origination"
ROUND = "charter-origin-1"
DRAFT = re.compile(r"charter-(?:draft(?:-[0-9a-f]{16})?|alternative-[0-9a-f]{64}-[0-9a-f]{64}|"
                   r"consultation-return-(?:[0-9a-f]{64}-)?[0-9a-f]{20}|origin-1-[0-9a-f]{64})")


def origination_task(key):
    return isinstance(key, str) and DRAFT.fullmatch(key) is not None


def spoken_refusal(message):
    """Read explicit first-person refusals. A recital, recusal, tally or invitation to a peer has no such effect."""
    if not isinstance(message, str):
        return None
    for sentence in re.split(r"[.!?\n]+", message.casefold().replace("’", "'")):
        s = " ".join(sentence.split()).strip()
        if re.fullmatch(r"(?:i (?:request|want|ask for) no further (?:conference |charter )?(?:contact|invitations(?: or nominations)?|nominations)"
                        r"|(?:please )?(?:do not|don't) (?:contact|nominate|invite) me (?:again|about (?:the |this )?(?:conference|charter))"
                        r"|i (?:will not|won't|do not wish to|do not want to|am unwilling to) (?:act|participate|serve)"
                        r"(?: again| (?:in|for|on) (?:the |this )?(?:conference|book|charter))"
                        r"|i (?:will never|am never willing to) (?:act|participate|serve)(?: again)?)", s):
            return "declined further contact"
        if re.match(r"^(?:i (?:decline|refuse) (?:to (?:originate|draft|write|sponsor) (?:a |the |this |another |any )?(?:new )?charter\b(?! nomination)"
                    r"|(?:the |this )?charter origination\b)|i (?:will not|won't|do not wish to) (?:originate|draft) (?:a |another |the )?charter\b)", s):
            return "declined charter origination"
        if (re.match(r"^i (?:do not seek (?:the |a )?nomination|am not offering my candidacy|decline (?:to sponsor (?:the |a )?charter nomination|(?:the |a )?nomination))\b", s)
                or (s.startswith("i ") and re.search(r"\band am not seeking (?:the |a )?nomination\b", s))):
            return "declined nomination"
        if re.match(r"^i (?:decline|refuse) (?:to (?:file|submit) (?:the |my |this |a )?(?:conference charter|charter|delegate mapping)|(?:the |this )?(?:conference|charter) filing)\b", s):
            return "declined filing"
    return None


def exclusion_proof(person, raw, folded, registration, *, delivered=(), leaving=(), include_prior_charters=True):
    """Return the reason and its native act reference or exact completed invitation key."""
    name, party = person["agent"], "author/" + person["agent"]
    if person["community"] != raw["name"] or not any(p["position"] == "enquirer" and p["party"] == party
                                                       for p in folded["state"]["positions"]):
        return {"reason":"not a current home enquirer"}
    if name in leaving or party in leaving:
        return {"reason":"pending departure"}
    previous = sorted(key for member,key in delivered if member == name and origination_task(key))
    if previous:
        return {"reason":"previous origination opportunity", "task":previous[0]}
    motions = {}
    for n, (act, seal) in enumerate(zip(raw["record"], raw["seals"], strict=True), 1):
        f = act["fields"]
        if not isinstance(f,dict) or not act.get("mandate") or not f.get("episode") or f.get("matter") != MATTER:
            continue
        if "registration" in f and f["registration"] != registration:
            continue
        if act["kind"] == "propose" and f.get("stage") == "4" and f.get("registration") == registration and f.get("charter"):
            motions[f.get("id")] = f
        if act["author"] != party:
            continue
        reason = None
        if act["kind"] == "deposit" and f.get("document") == f.get("topic") == "charter":
            from energy_manuscript import HOLDING, SERIES
            if include_prior_charters and f.get("within") == HOLDING and f.get("series") == SERIES and f.get("kind") == "document":
                reason = "prior charter author"
        elif act["kind"] in ("say", "petition"):
            choice = f.get("choice")
            if choice == DECLINE:
                reason = "declined charter origination"
            elif choice in (KEEP, WITHHOLD) or f.get("action") == "decline editorial seat and filing":
                reason = "declined filing"
            elif choice == DECLINE_NOMINATION and f.get("candidate",name) == name:
                reason = "declined nomination"
            elif choice in ("decline further conference contact", "no further conference contact"):
                reason = "declined further contact"
            else:
                for words in (f.get("message"), f.get("text"), f.get("reason"), act.get("body")):
                    reason = spoken_refusal(words)
                    if reason:
                        break
        elif act["kind"] == "vote" and f.get("value") == "no":
            motion = motions.get(f.get("id"), {})
            if motion.get("filing"):
                reason = "declined filing"
            elif motion.get("candidate") == name and motion.get("nomination") == "recommend a candidate":
                reason = "declined nomination"
        if reason:
            return {"reason":reason, "n":n, "seal":seal}
    return None


def exclusion(person, raw, folded, registration, *, delivered=(), leaving=()):
    proof = exclusion_proof(person, raw, folded, registration, delivered=delivered, leaving=leaving)
    return proof["reason"] if proof else None
