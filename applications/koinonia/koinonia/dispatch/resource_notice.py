"""Host notices to a writer whose pending question names a restored source.

Each run has one carried-source restoration per writer. Its immutable request and attempt live
outside the community record and the participant's saved wait.
"""

import json
import os
from pathlib import Path
import re
from tempfile import NamedTemporaryFile

from ..dispatch_waits import host_alive, item_path, load, now


def write_once(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    with NamedTemporaryFile(dir=path.parent, delete=False) as temp:
        temporary = Path(temp.name)
        try:
            temp.write(json.dumps(value, ensure_ascii=False).encode("utf-8"))
            temp.flush()
            os.fsync(temp.fileno())
        except BaseException:
            temp.close()
            temporary.unlink(missing_ok=True)
            raise
    try:
        # Publish complete bytes without replacing a concurrent request or an earlier paid attempt.
        os.link(temporary, path)
        return True
    except FileExistsError:
        return False
    finally:
        temporary.unlink(missing_ok=True)


def files(run, writer):
    directory = run / "resource-notices" / writer
    return directory / "request.json", directory / "attempt.json"


def current_research_hint(run, party):
    """Read only the authenticated owner's matching live launch. No community state is changed."""
    owner = re.fullmatch(r"author/(gpt-writer-[0-9]{3})", party)
    if run is None or not owner:
        return None
    writer = owner[1]
    request, attempt = files(run, writer)
    try:
        notice = load(request)
        if not notice or not re.fullmatch("[a-f0-9]{64}", str(notice.get("research", ""))):
            return None
        receipt = load(attempt)
        snapshot = load(run / "recovery-status.json")
        current = snapshot.get("agents", {}).get(writer, {})
        section = notice["section"]
        if (not re.fullmatch(r"c[0-9]+-[0-9]+", section) or notice.get("writer") != writer or not notice.get("question")
                or receipt.get("state") != "attempted" or not receipt.get("at")
                or any(receipt.get(k) != notice.get(k) for k in ("writer", "section", "question", "research", "focused series"))
                or current.get("state") not in {"starting-turn", "dispatched", "working"} or not current.get("thread_id")
                or current.get("notice_question") != notice["question"] or current.get("notice_section") != section
                or (current.get("ended") or "") >= receipt["at"] or not host_alive(snapshot.get("pid"))):
            return None
        code = notice.get("focused series")
        if code is not None and not re.fullmatch(r"[A-Z0-9][A-Z0-9._-]{0,69}", code):
            return None
        return {"origin": "local book dispatcher", "kind": "optional research invitation", "section": section,
                **({"candidate shelf series": code} if code else {}),
                "work": f"/c/completion/work/{section}",
                "guidance": "Consult the plan and existing result holdings. Check the admitted shelf for the candidate measure. "
                            "If a new calculation adds evidence, choose a permitted bench operation and share the result's holding, "
                            "parameters, sources, coverage and fact keys with peers. If existing work answers the question or evidence "
                            "is insufficient, report that finding. The invitation records no ruling or assignment."}
    except (OSError, ValueError, TypeError, AttributeError, KeyError):
        return None


def defer_old_listener(run, writer, original_wait):
    """Record a verified limitation of one legacy host without consuming or editing its notice."""
    request, attempt = files(run, writer)
    notice = load(request)
    snapshot = load(run / "recovery-status.json")
    current = snapshot["agents"][writer]
    current_wait = load(run / "wait-state" / (writer + ".json"))
    previous = load(original_wait)
    if (original_wait.name != writer + ".json" or not previous.get("pending") or previous.get("arguments", {}).get("until") == "item_change"
            or previous["since"] >= current_wait["since"] or not current_wait.get("pending")
            or current_wait["arguments"] != {"until": "item_change", "item": notice.get("question")}
            or current.get("state") != "waiting" or not current.get("thread_id")
            or "resource_notice_listener" in current or attempt.exists()):
        raise ValueError("No verified transition from an unarmed legacy wait")
    path = request.parent / "deferred-listener.json"
    return write_once(path, {"pid": snapshot["pid"], "thread_id": current["thread_id"], "at": now(),
                             "original condition": previous["arguments"]["until"], "question": notice["question"]})


def queue(run, roster, waits, writer, question, section, research=None, focused_series=None, *, requested_sources=False):
    if not any(p["agent"] == writer and p["role"] == "writer" for p in roster):
        raise ValueError("Choose a writer from this run")
    item_path(question)
    if not re.fullmatch(r"c[0-9]+-[0-9]+", section):
        raise ValueError("Invalid section ID")
    wait = waits.get(writer, {})
    if not wait.get("pending") or wait["arguments"] != {"until": "item_change", "item": question}:
        raise ValueError("The writer has no pending wait for that question")
    request, _ = files(run, writer)
    notice = {"writer": writer, "question": question, "section": section, "queued": now()}
    if requested_sources:
        notice["requested sources"] = True
    if research:
        notice["research"] = research
        if focused_series:
            notice["focused series"] = focused_series
    if write_once(request, notice):
        return "queued"
    existing = load(request)
    if any(notice[key] != existing.get(key) for key in ("writer", "question", "section")):
        raise ValueError("This writer already has a different carried-source notice for this run")
    if requested_sources and not existing.get("requested sources"):
        raise ValueError("The existing receipt was issued under a different notice mode")
    return "already queued"


def message(notice):
    section = notice["section"]
    if notice.get("requested sources"):
        return (f"Gateway service update about your question {notice['question']}: the archived results for {section} "
                "are available through the holdings consultation route in your briefing. Your community question remains open.")
    research = ""
    if notice.get("research"):
        research = ("This is an invitation to research the posted section. Start by checking its founding plan and question, "
                    "the public series shelf, and the bench. Run a permitted calculation when suitable inputs exist. "
                    "Share the exact result holding, digest, series, years and coverage with peers before deciding if "
                    "you can draft the section. If the plan gives only a title or the evidence is insufficient, "
                    "record the open question or useful evidence under your existing mandate. ")
        if notice.get("focused series"):
            research += (f"The public shelf lists {notice['focused series']}. Inspect its metadata and previous results to decide whether "
                         "a new calculation of this series can address the section's question. ")
    return (f"Host service notice concerning your question {notice['question']} and work {section}. "
            "Your question was open at the host's check; this notice carries no community decision. "
            + research +
            "The gateway can now serve named, digest-checked documents and results on an admitted consult. "
            "Read your own current briefing including /writing, work item and permitted forms. "
            f"Consult 'the plan of the completion', then read @last /content/{section}/words for its word target. "
            "Write to that target using a JSON document with text, claims (fact and value per entry), and figures. "
            "Cite the exact full result ID and facts key, separated by a colon and space. Include units and source coverage. "
            "Label an incomplete draft partial and explain what still needs evidence. The archived plan, section versions, "
            f"reviews and 'results {section}' may help you decide how to continue. Use your own community_act "
            "POST /c/completion/holdings/<named holding>/consult with a purpose, then inspect @last /content. "
            "You can find the exact deposited names and source provenance through the community acts. "
            "Inspect the returned content, "
            "retaining source and writer attribution and addressing specific recorded review faults. "
            "For a gap the bench can resolve, a permissible new run yields a result holding. Share its name, "
            "digest, parameters and fact keys with peers through the community. Use evidence you can actually read. If you choose to "
            "write, make an independently authored substantive contribution through the normal delivery route, "
            "with exact evidence references for numerical statements. For open work, the commit's fields "
            "include a fresh commitment id, item (the section ID), to (the work poster), and matter. "
            "A new document can be deposited within sections with its own holding name, kind document, "
            "the prose as the act body, and fields.digest set to sha256:body to compute the UTF-8 digest. "
            "When that admitted deposit returns a local deposit receipt, identify the commitment id, item, "
            "holding and deposit receipt in the delivery fields, using sha256:receipt as the artefact. "
            "The fold decides admission. You may continue to await your question. After a delivery, read the section's "
            "current work state. If you wish to amend your writing following review, park on item_change with the "
            "section ID. This keeps you connected without model turns. Inspect any returned assessment and follow "
            "your mandate. A changed version needs fresh independent review; leaving remains your choice.")
