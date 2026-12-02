"""Synthetic manuscripts through the real gateway, fold, grammar, journal and typesetter."""

from copy import deepcopy
from pathlib import Path
import sys
import tempfile
from unittest.mock import patch
import json

APP = Path(__file__).resolve().parents[3]  # applications/koinonia
sys.path.insert(0, str(APP))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_manuscript as book
from energy_manuscript_export import publish, render
from energy_manuscript_search import work
from koinonia import energy_ground as ground, passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from science import communities as api


def check(name, good):
    print(json.dumps({"kind": "assert", "name": "Climate manuscripts: " + name, "ok": bool(good)}))
    assert good, name


def test():
    api.ENGINE.keep(1)
    home = book.TOPICS["thermal-service"]
    topic = "thermal-service"
    people = [dict(agent=f"energy-gpt-{i}", provider="openai", community=home, role=role, convener=False)
              for i, role in ((771, "writer"), (772, "reviewer"))]
    neighbor = next(h for h in book.COMMUNITIES if h != home)
    people.append(dict(agent="energy-gpt-773", provider="openai", community=neighbor, role="reviewer", convener=False))
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        n = Node(folder / "synthetic-node", url="http://127.0.0.1:19375/")
        g = Gateway(n)
        ground.found_trial(n, {"indicators": []})
        issuer = passports.found_household(n, "author", [{"id": "author/" + p["agent"], "provider": "openai"}
                                            for p in people], name="fixture-household")
        principal = passports.principal_credential(n, issuer, "author")

        def post(community, route, payload, credential):
            status, data, _, _ = g.handle("POST", f"/c/{community}/{route}", {},
                                          {"Authorization": "Bearer " + credential}, payload, "127.0.0.1")
            assert status == 201, (status, data.get("refused") or data.get("reason"))
            return data

        credentials = []
        for p in people:
            own = p["community"]
            grant = {"operative": "author/" + p["agent"], "model": "fixture", "kinds": ["present", "apply", "deposit"],
                     "matters": [book.MATTER], "communities": [own, book.CONFERENCE]}
            info = post(issuer, "passports", grant, principal)
            credentials.append(info["credential"])
            post(own, "present", {"passport": info["passport"]}, info["credential"])
            post(own, "acts", {"kind": "apply", "fields": {"position": "enquirer", "id": "entry-" + p["agent"]}},
                 info["credential"])
        release = {"seal": "a"*64, "heads": {h: dict(n.session(h).head) for h in (home, neighbor)}}
        seq = 0

        def put(index, kind, payload, **extras):
            nonlocal seq
            seq += 1
            body = book.encoded(payload)
            fields = {"holding": f"fixture {seq}", "within": book.HOLDING, "kind": "document", "matter": book.MATTER,
                      "series": book.SERIES, "release": release["seal"], "topic": topic, "document": kind,
                      "digest": book.hashed(body.encode()), **extras}
            return post(people[index]["community"], "acts", {"kind": "deposit", "fields": fields, "body": body}, credentials[index])["seal"]

        statement = "steward must answer claim after a claim within 2 rounds or else the claim stands unanswered."
        v = {k: "Synthetic fixture " + k for k in book.PROVISION}
        v.update(publish=True, statement=statement, standing={c: "Unknown at this stage." for c in book.COMMUNITIES})
        put(0, "draft", {**v, "publish": False})
        put(0, "draft", v, release="b"*64)
        path = n.folder / "communities" / home / "hosted.json"
        def read():
            hosted, replay = book.read_record(path, {})
            docs, err = book.documents(hosted, replay, people, release)
            return book.section_reading(docs, topic, {}), err

        row, issues = read()
        check("unreleased and unlicensed text cannot become a draft", row["status"] == "open" and len(issues) == 1)
        malformed = put(0, "draft", {**v, "statement": "engineer should build a battery."})
        original = put(0, "draft", v)
        row, _ = read()
        check("native grammar and the admitted public deposit select an exact version",
              row["draft"]["seal"] == original and row["draft"]["seal"] != malformed and len(row["issues"]) == 1)
        rev = {"publish": True, "target": original, "verdict": "revise", "evidence check": "A year is missing.",
               "standing check": "Residents have not reported a position.", "reasons": "State the baseline year and population."}
        put(0, "review", rev)
        review = put(1, "review", rev)
        row, _ = read()
        check("the same writer cannot review its contribution", row["review"]["seal"] == review and len(row["issues"]) == 2)
        unchanged = {**v, "parent": original, "review": review, "changes": "Changed the cover."}
        put(0, "draft", unchanged)
        row, _ = read()
        check("a metadata-only reissue does not meet a return", row["status"] == "revise" and row["draft"]["seal"] == original)
        fixed = put(0, "draft", {**unchanged, "commentary": "Synthetic context with baseline year and denominator."})
        put(1, "review", {**rev, "verdict": "publish"})
        row, _ = read()
        check("an earlier review cannot bless a corrected version", row["draft"]["seal"] == fixed and row["status"] == "needs review")
        final = put(1, "review", {**rev, "target": fixed, "verdict": "publish"})
        row, _ = read()
        check("a fresh same-provider reading of the exact amendment completes its editorial review",
              row["status"] == "publish" and row["review"]["seal"] == final and len(row["history"]) == 4)
        remote=people[2]
        candidate={**row,"status":"needs review", "review":None}
        tasks=book.manuscript_tasks([people[0],remote],release,{topic:candidate})
        check("a lone remaining author can obtain a fresh reading from another trial home",
              len(tasks)==1 and tasks[0][0]==remote and f"/c/{neighbor}/acts" in tasks[0][1]["prompt"])
        remote_seal=put(2, "review", {**rev,"target":fixed,"verdict":"publish"})
        other_path=n.folder/"communities"/neighbor/"hosted.json"
        other_docs,_=book.documents(*book.read_record(other_path,{}),people,release)
        material=[d for d in row["history"] if d["seal"] != final]+other_docs
        remote_row=book.section_reading(material,topic,{})
        check("cross-home publication traces the authenticated peer act despite a smaller local ordinal",
              remote_row["status"]=="publish" and remote_row["review"]["seal"]==remote_seal and
              remote_row["review"]["n"] < remote_row["draft"]["n"] and remote_row["review"]["home"]==neighbor)
        # Independent, public editorial fixtures. A consensus cannot be inferred from one writer's description of five homes.
        cohort = [dict(agent=f"model-{index}-{role}", community=home_, role=role, convener=False)
                  for index, home_ in enumerate(book.COMMUNITIES) for role in ("writer", "reviewer")]
        initials = [{**row["history"][0], "home": home_, "author": next(p["agent"] for p in cohort if p["community"] == home_),
                     "n": 1, "seal": book.hashed(key.encode()), "topic": key} for key, home_ in book.TOPICS.items()]
        leaving = {home_: {} for home_ in book.COMMUNITIES}
        cache = {}
        rows, views, actions = work(cohort, release, initials, leaving, cache)
        check("each active home is invited to assess the exact common generation",
              len(actions) == 5 and len(views["generation-one"]) == 5 and {p["community"] for p, _ in actions} == set(book.COMMUNITIES))
        origin_seals = {d["topic"]: d["seal"] for d in initials}
        notes = [{**d, "kind": "standing", "topic": "generation-one", "seal": book.hashed((d["home"] + "note").encode()),
                  "value": {"sources": origin_seals, "positions": {key: {"standing": "contested", "reasons": "Synthetic dissent."}
                                                                  for key in book.PLAN}}}
                 for d in initials[:5]]
        rows, views, actions = work(cohort, release, initials + notes, leaving, cache)
        check("the original authors consider all five home readings and six candidate lineages",
              len(actions) == 6 and all("second generation" in t["prompt"] and notes[0]["seal"] in t["prompt"] for _,t in actions))
        variation = {**initials[0], "kind": "variation", "n": 2, "seal": "4"*64, "value": {**v,
                     "parent": initials[0]["seal"], "reason": "Retained with the remaining uncertainty.",
                     "decision": "retain", "informed by": [initials[0]["seal"]],
                     "readings": {d["home"]: d["seal"] for d in notes}}}
        rows, _, actions = work(cohort, release, initials + notes + [variation], leaving, cache)
        check("explicit retention is a new signed version with its own fresh review",
              rows[topic]["draft"]["seal"] == variation["seal"] and len(actions) == 6
              and any(variation["seal"] in t["prompt"] and p["agent"] != variation["author"] for p,t in actions))
        stale = {**variation, "value": {**variation["value"], "readings": {}}}
        rows, _, _ = work(cohort, release, initials + notes + [stale], leaving, cache)
        check("a second-generation document cannot cite substituted standing readings", rows[topic]["draft"]["seal"] == initials[0]["seal"])
        changed = json.loads(path.read_bytes())
        changed["record"][-1]["body"] += " altered"
        target = folder / "tamper" / home / "hosted.json"
        target.parent.mkdir(parents=True)
        target.write_text(json.dumps(changed), encoding="utf-8")
        try:
            book.read_record(target,{})
        except (ValueError, RuntimeError):
            check("post hoc record edits fail replay", True)
        else:
            check("post hoc record edits fail replay", False)
        with patch.object(book, "phase_four", return_value=None), patch.object(book, "read_record", side_effect=AssertionError):
            result = book.edition()
            check("a sealed phase prevents any manuscript-invitation or restricted-record reads",
                  len(result["trials"]) == len(book.TRIALS) and not result["complete"] and not book.pending())
            try:
                book.export(None, folder / "forbidden")
            except ValueError:
                check("an incomplete book cannot create a final edition directory", not (folder / "forbidden").exists())
        fake = {"publish": True, "summary": "Synthetic trial executive summary for the typesetter."}
        summary = {"draft": {**row["draft"], "value": fake}, "review": row["review"]}
        result = {"title": book.TITLE, "faults": [], "complete": True, "trials": {"fixture-trial": {
                  "summary": summary, "sections": {topic: row}, "closure": {"seal": "f"*64, "provisions": {topic: None}}}}}
        tex = render(result)
        check("the typesetter prints honest authorship, provider, licence and council disposition",
              all(x in tex for x in ("distinct OpenAI", "3.0 IGO", "Executive Summary", "did not adopt", original, final, fixed)))
        result["published_trials"] = ["fixture-trial"]
        result["withheld_trials"] = ["withdrawn-trial"]
        result["trials"]["withdrawn-trial"] = {"withheld":True, "withdrawal":{"seal":"9"*64, "communities":
            {home_:{"n":i+1, "seal":book.hashed(home_.encode())} for i,home_ in enumerate(book.COMMUNITIES)}}}
        check("a mixed edition publishes a coverage statement and the five withholding references",
              all(x in render(result) for x in ("Coverage Of The Published Record", "Trial Withdrawal", "9"*64, "missing")))
        originals = [{"agent":who,"community":home,"role":role} for who,role in (("a","writer"),("b","reviewer"),("c","auditor"))]
        key = "thermal-service-review-" + fixed[:16]
        invitation = book.invitation(originals[1],key,"peer review")
        rotated = book.rotate_unclaimed([invitation], originals, [{"seal":fixed,"author":"a"}], {"exhausted_tasks":{("b",key)}})
        check("a declined peer invitation rotates to a different eligible reader while excluding the writer",
              len(rotated)==1 and rotated[0][0]["agent"]=="c")
        rotated=book.rotate_unclaimed([invitation], originals[:2]+[remote], [{"seal":fixed,"author":"a"}],
                                      {"exhausted_tasks":{("b",key)}})
        check("an exhausted home reviewer passes the invitation to an eligible reader in another home",
              len(rotated)==1 and rotated[0][0]==remote)
        if "--pdf" in sys.argv:
            first = publish(result, folder / "proof")
            check("the PDF contains the indexed acts and notice, with a repeatable immutable release",
                  first["pages"] >= 5 and publish(result, folder / "proof") == first)


if __name__ == "__main__":
    test()
