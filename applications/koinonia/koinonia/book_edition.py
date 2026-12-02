"""The accepted continuation of the book, read from a replay of one local node snapshot."""

from __future__ import annotations

import hashlib
import json
import re
from dataclasses import dataclass
from pathlib import Path
from types import SimpleNamespace

from science import communities

from . import completion, tools
from .behaviour import Payloads, fields_of


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


@dataclass
class Edition:
    sections: dict
    plan: dict
    head: dict

    @property
    def remaining(self):
        return sorted(self.plan.keys() - self.sections.keys())


def read(store: Path, society_sha: str) -> Edition:
    """Open only the community's snapshot and carried files. No credential, consult or live act is needed."""
    path = store / "communities" / completion.COMMUNITY / "hosted.json"
    hosted = json.loads(path.read_bytes())
    if hosted.get("name") != completion.COMMUNITY or len(hosted["seals"]) != len(hosted["record"]):
        raise ValueError("the store does not contain a sealed completion record")
    session = communities.Session(hosted["constitution"], [], hosted["record"], seals=hosted["seals"], journal=hosted["journal"])
    try:
        if session.opened["refused"] or session.opened.get("replays") is not True or not communities.join(session).get("holds"):
            raise ValueError("the completion's chronicle and constitutive episodes do not verify")
        return accepted(store, hosted, session.work()["work"], session.state()["proposals"], dict(session.head), society_sha)
    finally:
        session.close()


def accepted(store, hosted, work, proposals, head, society_sha):
    record, seals = hosted["record"], hosted["seals"]
    deposits = {a["fields"]["holding"]: a["fields"] for a in record
                if a["kind"] == "deposit" and a["author"] == completion.STEWARD["id"] and "holding" in a["fields"]}

    def carried(fields):
        value = completion.carried_content(store, fields)
        if value.get("content") is None:
            raise ValueError(f"{fields['holding']}: {value.get('content status', 'no verified carried content')}")
        return value["content"]

    if deposits.get("the society's sealed record", {}).get("digest") != society_sha:
        raise ValueError("the original society differs from the completion's founding deposit")
    plan = carried(deposits["the plan of the completion"])
    decision = "accept carried work"
    passed = next((p for p in proposals if p["id"] == decision and p.get("passes") is True), None)
    decision_act = next((a for a in record if a["kind"] == "propose" and a["fields"].get("id") == decision), None)
    if not passed or not decision_act:
        raise ValueError("the founding decision on carried sections is unavailable")
    terms = decision_act["fields"]
    if sha(terms["accepted"].encode()) != terms["digest"]:
        raise ValueError("the founding decision's list of accepted versions differs from its digest")
    done = {}
    for item in json.loads(terms["accepted"]):
        sid = item["section"]
        fields = deposits[f"{sid} {item['version']}"]
        if (sid not in plan or sid in done or fields.get("decision") != decision or fields.get("standing") != "accepted"
                or fields.get("within") != "adopted" or fields["digest"] != item["sha256"]):
            raise ValueError(f"{sid}: the adoption and the deposited version disagree")
        body = carried(fields)
        review_fields = deposits[fields["review"]]
        review = carried(review_fields)
        if (review_fields.get("section") != sid or review_fields.get("of version") != fields["version digest"]
                or review.get("of version") != fields["version digest"] or review.get("verdict") != review_fields.get("verdict")):
            raise ValueError(f"{sid}: the standing review refers to a different version")
        done[sid] = {"body": body, "plan": plan[sid], "review": review,
                     "evidence": {"kind": "carried", "version": item["version"], "sha256": item["sha256"],
                                  "review sha256": review_fields["digest"], "decision": decision}}

    episodes = {e["seal"]: e for e in hosted["journal"] if e["what"] == "episode"}

    def credited(act):
        entry = episodes.get(act["fields"].get("episode"))
        ep = fields_of(entry["about"]) if entry else {}
        if ep.get("party") != act["author"]:
            raise ValueError("the author's constitutive episode cannot be resolved")
        return {"agent": act["author"], "model": ep.get("model") or "unrecorded",
                "provider": ep.get("provider") or "unrecorded"}

    for w in work:
        if w["kind"] not in ("section", "overview") or w["state"] != "accepted":
            continue
        sid = w["id"]
        if sid not in plan or sid in done:
            raise ValueError(f"{sid}: the accepted posting conflicts with the plan or an existing adoption")
        taking, = [t for t in w["takings"] if t["state"] == "accepted"]
        commitment = taking["commitment"]
        number = max(i for i, d in enumerate(w["deliveries"], 1) if d["commitment"] == commitment)
        resolved = completion.delivery_act(record, w, number)
        if not resolved:
            raise ValueError(f"{sid}: the accepted delivery cannot be resolved")
        index, delivery = resolved
        artefact = w["deliveries"][number - 1]["artefact"]
        # Bind the document at delivery time. A later modification may have changed the named holding.
        selected = delivered_document(record, index, w, artefact)
        document = selected[1] if selected else None
        submitted_by = credited(delivery)
        if document:
            f = document["fields"]
            if f.get("section") == sid and deposits.get(artefact) == f:
                body = carried(f)
            else:
                raw = document.get("body", "")
                if not raw or sha(raw.encode()) != f.get("digest"):
                    raise ValueError(f"{sid}: the delivered holding's version is unavailable or differs from its digest")
                body = document_body(raw, credited(document))
            digest = f["digest"]
        else:
            raw = delivery.get("body", "")
            if not raw.strip():
                raise ValueError(f"{sid}: the accepted delivery has no resolvable text")
            digest, body = sha(raw.encode()), document_body(raw, submitted_by)
        if re.fullmatch(r"[0-9a-f]{64}", artefact) and artefact != digest:
            raise ValueError(f"{sid}: the selected bytes differ from the delivered SHA-256")

        # A writer may forward the original writer's text with another holding name.
        carried_version = next((f for f in deposits.values() if f.get("section") == sid and f.get("version digest")), None)
        if carried_version:
            original = carried(carried_version)
            if body["text"] == original["text"]:
                body = {**body, "by": original["by"]}
        accept_index = next((i for i in range(index + 1, len(record)) if record[i]["kind"] == "accept"
                             and record[i]["fields"].get("id") == commitment), None)
        if accept_index is None:
            raise ValueError(f"{sid}: the accepted taking has no acceptance act")
        verdict, = [r for r in w["reviews"] if r["delivery"] == number - 1]
        assessment = next((a for a in record[index + 1:accept_index] if a["kind"] == "assess" and a["author"] == verdict["by"]
                           and a["fields"].get("object") == sid and a["fields"].get("value") == verdict["verdict"]), None)
        if not assessment:
            raise ValueError(f"{sid}: the review of the accepted delivery cannot be resolved")
        review_by = credited(assessment)
        done[sid] = {"body": body, "plan": plan[sid], "review": {"by": review_by, "verdict": verdict["verdict"],
                                                                "text": assessment.get("body", "")},
                     "evidence": {"kind": "node", "version": artefact, "sha256": digest, "submitted by": submitted_by,
                                  **({"holding": document["fields"]["holding"], "document act": seals[selected[0]]} if selected else {}),
                                  "delivery": seals[index], "acceptance": seals[accept_index], "review episode": assessment["fields"]["episode"]}}

    results_host = SimpleNamespace(journal=hosted["journal"], payloads=Payloads(store / "communities" / completion.COMMUNITY / "payloads"))
    for sid, section in done.items():
        result_holding = deposits.get(f"results {sid}")
        section["results"] = carried(result_holding) if result_holding else {}
        for reference in section["body"].get("figures", []):
            if reference in section["results"]:
                continue
            source = next((a for a in record if a["kind"] == "deposit" and a["fields"].get("kind") == "result"
                           and reference in (a["fields"].get("holding"), a["fields"].get("digest"))), None)
            if source:
                kept = tools.result_content(results_host, source).get("content")
                if not kept:
                    raise ValueError(f"{sid}: the kept result differs from its deposit")
                section["results"][reference] = kept["result"]
    return Edition(done, plan, head)


def delivered_document(record, index, work, artefact):
    """Resolve a literal holding name or full digest against the holdings at the instant of delivery."""
    current = {}
    for i, act in enumerate(record[:index]):
        f = act.get("fields", {})
        if act["kind"] == "deposit" and f.get("holding"):
            current[f["holding"]] = (f, i, act)
        elif act["kind"] == "modify" and f.get("holding") in current:
            initial, _, _ = current[f["holding"]]
            current[f["holding"]] = (initial, i, act)
    by_digest = re.fullmatch(r"[0-9a-f]{64}", artefact) is not None
    matches = []
    for name, (initial, place, act) in current.items():
        if not (name == artefact or (by_digest and act["fields"].get("digest") == artefact)):
            continue
        named_section = re.match(r"^(c\d+-\d+)(?:$|[^\w])", name)
        owner_item = initial.get("section") or initial.get("item") or (named_section.group(1) if named_section else None)
        if owner_item and owner_item != work["id"]:
            continue
        carried = (initial.get("section") == work["id"] and initial.get("version digest")
                   and initial.get("within") in ("first attempt", "adopted"))
        if initial.get("kind") == "document" and (carried or initial.get("within") == work["deliver within"]):
            matches.append((place, act))
    if len(matches) > 1:
        raise ValueError(f"{work['id']}: the delivered reference identifies multiple document holdings")
    return matches[0] if matches else None


def document_body(text, by):
    """A deposited/inline manuscript may be Markdown or the original structured document format."""
    try:
        doc = json.loads(text)
    except ValueError:
        doc = None
    if isinstance(doc, dict) and isinstance(doc.get("text"), str):
        body = {k: doc[k] for k in ("text", "series", "claims", "figures", "proposals", "gaps") if k in doc}
    else:
        body = {"text": text}
    if not body["text"].strip():
        raise ValueError("the accepted manuscript contains no prose")
    return {**body, "by": by}
