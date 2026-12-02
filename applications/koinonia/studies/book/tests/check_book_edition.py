"""An accepted, revised section and a pending submission in an isolated completion."""

import hashlib
import json
import tempfile
from pathlib import Path

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
sys.path.insert(0, str(studypath.APP / "tests"))  # the node case the framework's checks share
from nodecase import Case
from koinonia import book_edition, completion, typeset


def check(name, yes):
    print(json.dumps({"kind": "assert", "name": "koinonia edition: " + name, "ok": bool(yes)}), flush=True)
    assert yes, name


sha = lambda text: hashlib.sha256(text.encode()).hexdigest()
steward = completion.STEWARD["id"]
writers = {i: {"provider": "source-provider", "model": i + "-model"} for i in ("writer", "corrector", "reviewer")}
legacy = {"agents": writers, "book": {"sections": {"old": {"adopted": "v2", "corrected": True}},
          "versions": {"v1": {"by": "writer"}, "v2": {"by": "corrector", "parent": "v1"}},
          "reviews": {"r1": {"by": "reviewer", "version": "v1"}}}}
credit = typeset.original_credit(legacy, "old")
check("the original writer, correcting agent and reviewers are credited against their own versions",
      credit["writer"]["agent"] == "writer" and credit["corrections"]["agent"] == "corrector"
      and credit["reviewed version"] == "v1" and credit["printed version"] == "v2" and credit["reviewers"][0]["agent"] == "reviewer")
with tempfile.TemporaryDirectory(prefix="koinonia-typeset-") as tmp:
    store = Path(tmp)
    case = Case(store, constitution=completion.constitution(), steward=steward)
    plan = {sid: {"communities": {}} for sid in ("s-1", "s-2")}
    bag = store / "communities/completion/first-attempt/data"
    bag.mkdir(parents=True)
    raw_plan = json.dumps(plan)
    (bag / "plan.json").write_bytes(raw_plan.encode())

    def local(who, action, **fields):
        outcome = case.local("completion", who, action, fields)
        assert outcome["admitted"], outcome.get("reason")

    local(steward, "deposit", holding="the plan of the completion", within="plan", kind="document", digest=sha(raw_plan))
    local(steward, "deposit", holding="the society's sealed record", within="record of the run", kind="record", digest=sha("original"))
    decision = "accept carried work"
    local("author", "propose", id=decision, decision=decision, accepted="[]", digest=sha("[]"))
    local("author", "vote", id=decision, value="yes")

    def send(who, path, body):
        status, result, _, _ = case.call("POST", "/c/completion/" + path, body, who)
        assert status == 201, result.get("refused", status)

    def credential(home, principal, operative, model):
        _, issued, _, _ = case.issue(principal, home, operative, model)
        send(issued["credential"], "present", {"passport": issued["passport"]})
        return issued["credential"]

    writer = credential(case.home_a, case.principal_a, "author/codex", "writer-model")
    depositor = credential(case.home_a, case.principal_a, "author/far", "manuscript-model")
    reviewer = credential(case.home_b, case.principal_b, "bea/claude", "review-model")

    def act(who, kind, fields, body=""):
        send(who, "acts", {"kind": kind, "fields": fields, "body": body})

    act(writer, "apply", {"id": "writer", "position": "writer"})
    act(depositor, "apply", {"id": "manuscript-writer", "position": "writer"})
    for sid in plan:
        act(writer, "commit", {"id": sid + "~writer", "to": steward, "item": sid})
        act(writer, "deliver", {"id": sid + "~writer", "artefact": "old-" + sid}, "Earlier text " + sid)
    local(steward, "attest", item="s-1", result="pass")
    act(reviewer, "apply", {"id": "reviewer", "position": "reviewer"})
    def review(verdict, text):
        act(reviewer, "assess", {"object": "s-1", "criterion": "review", "value": verdict}, text)
    review("revise", "A superseded review.")
    body = "The revised and accepted manuscript."
    act(depositor, "deposit", {"holding": "revised edition", "within": "sections", "kind": "document", "digest": sha(body)}, body)
    act(writer, "deliver", {"id": "s-1~writer", "artefact": sha(body)})
    local(steward, "attest", item="s-1", result="pass")
    review("adopt", "A review of the exact revised text.")
    local(steward, "accept", id="s-1~writer")
    read = book_edition.read(store, sha("original"))
    c = read.sections["s-1"]
    check("only the accepted version enters the edition and the other delivery remains pending",
          set(read.sections) == {"s-1"} and read.remaining == ["s-2"] and c["body"]["text"] == body
          and c["evidence"]["sha256"] == sha(body))
    check("a digest-only delivery credits the manuscript depositor, forwarder and reviewer at their respective acts",
          c["body"]["by"] == {"agent": "author/far", "model": "manuscript-model", "provider": "openai"}
          and c["evidence"]["submitted by"]["agent"] == "author/codex" and c["evidence"]["holding"] == "revised edition"
          and c["review"]["by"] == {"agent": "bea/claude", "model": "review-model", "provider": "anthropic"}
          and c["review"]["verdict"] == "adopt")
    shape = {"sections": {sid: {"title": sid, "question": "Fixture question"} for sid in plan}, "versions": {}, "reviews": {},
             "outline": {"chapters": [{"title": "Chapter", "sections": list(plan)}]}}
    section = typeset.completion_tex(shape, "s-1", c)
    notice = typeset.edition_notice({"book": shape, "agents": {}}, read)
    check("the rendered text, standing review and separate proof notice preserve the accepted version",
          body in section and "exact revised text" in section and "Transmission note" not in section
          and "superseded" not in section and "Partial Proof" in notice and "review-model" in notice and "s-2" not in notice)
    record = case.node.hosted("completion").record
    work = next(w for w in case.node.session("completion").work()["work"] if w["id"] == "s-1")
    at, _ = completion.delivery_act(record, work, 2)
    bad = ("0" if sha(body)[0] != "0" else "1") + sha(body)[1:]
    check("digest lookup is exact and restricted to the delivery's container",
          book_edition.delivered_document(record, at, work, bad) is None
          and book_edition.delivered_document(record, at, {**work, "deliver within": "reviews"}, sha(body)) is None)
    local(steward, "attest", item="s-2", result="pass")
    act(reviewer, "assess", {"object": "s-2", "criterion": "review", "value": "adopt"})
    local(steward, "accept", id="s-2~writer")
    complete = book_edition.read(store, sha("original"))
    check("an accepted inline submission is bound to its sealed bytes and completes the fixture plan",
          not complete.remaining and complete.sections["s-2"]["body"]["text"] == "Earlier text s-2"
          and complete.sections["s-2"]["evidence"]["sha256"] == sha("Earlier text s-2")
          and "Completed Edition" in typeset.edition_notice({"book": shape, "agents": {}}, complete))
    # Local archive damage must never change what the typesetter prints.
    (bag / "plan.json").write_bytes(b"{}")
    try:
        book_edition.read(store, sha("original"))
    except ValueError as error:
        check("altered archived input stops the build", "differs" in str(error))
    else:
        check("altered archived input stops the build", False)
