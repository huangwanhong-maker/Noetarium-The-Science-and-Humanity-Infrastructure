"""Provider-meter coverage and public report denominators without a provider call."""

import asyncio
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import AsyncMock,patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_report as report
from dispatch_energy import Cohort,EnergyHost
from energy_roster import roster,target_for


def check(name,outcome):
    print(json.dumps({"kind":"assert","name":"Climate public report: "+name,"ok":bool(outcome)}))
    assert outcome,name


async def usage():
    host=object.__new__(EnergyHost)
    host.name="fixture"
    host.ids={"own-thread":host.name}
    host.state={host.name:{}}
    host.usage_by_turn={}
    host.finished=asyncio.Event()
    async def notify(tid,turn,n):
        await host.handle({"method":"thread/tokenUsage/updated","params":{"threadId":tid,"turnId":turn,"tokenUsage":{
            "last":{"totalTokens":1},"total":{"inputTokens":n,"outputTokens":5,"totalTokens":n+5,
                                                "cachedInputTokens":2,"reasoningOutputTokens":1}}}})
    with patch.object(Cohort,"handle",new_callable=AsyncMock):
        await notify("own-thread","turn",10)
        await notify("own-thread","turn",20)
        await notify("other","turn",999)
        await notify("own-thread","unrelated",888)
        await host.handle({"method":"turn/completed","params":{"threadId":"own-thread","turn":{"id":"turn"}}})
    return host.state[host.name]["usage"]


def main():
    from check_energy_charter_round_report import run as check_round
    check_round(check)
    counts=asyncio.run(usage())
    check("only the last measured cumulative reading on the matching turn and thread counts",
          counts["input_tokens"]==20 and counts["total_tokens"]==25)
    person=roster()[0]
    who=person["agent"]
    raw={"journal":[{"what":"outcome","who":"author/"+who,"about":"episode:fixture\x1erefused:sensitive statement"},
                    {"what":"outcome","who":"public","about":"episode:other\x1eno act"}],
         "record":[{"author":"author/"+who},{"author":"author"}]}
    outcomes,refused,acts=report.native_counts(raw,[person])
    check("native refusals are counted against their scope and no private refusal prose escapes",
          outcomes=={"roster":1,"other or unattributed":1} and refused=={"roster":1} and acts=={who:1}
          and "sensitive" not in str((outcomes,refused,acts)))
    with TemporaryDirectory() as tmp:
        run=Path(tmp)
        for n in (1,2,3):
            folder=run/str(n)/who
            folder.mkdir(parents=True)
            rec={"agent":who,"provider":"openai","node":target_for(person).origin,"community":person["community"],"submitted":"time",
                 "state":"completed" if n<3 else "needs reconciliation","ended":"later",
                 "session":{"thread":"test","model":"fixture",**({"usage":counts} if n==1 else {})}}
            (folder/"turn.json").write_text(json.dumps(rec))
            if n==3:
                (folder/"recovery-status.json").write_text(json.dumps({"agents":{who:{"state":"completed","thread_id":"three",
                                                                          "ended":"time","resolved_model":"fixture"}}}))
            if n==1:
                (folder/"io-log").mkdir()
                log=[{"method":"POST","status":429,"admitted":False,"secret":"never export this"},
                     {"method":"GET","status":200},{"method":"POST","status":None}]
                cache_read={"event":"shared-public-response","source":"cached-public","publicStatus":200,
                            "directContact":False,"authenticated":False,"retrievedAt":"2026-11-29T00:00:00Z",
                            "canonicalPath":"/c/home/profile"}
                log.extend([cache_read,{**cache_read,"source":"coalesced-public"},{**cache_read,"directContact":True}])
                (folder/"io-log"/(who+".jsonl")).write_text("\n".join(map(json.dumps,log)))
        s=report.turn_reading([person],run)
        p=s["providers"]["openai"]
        check("cached and coalesced public reads have their own denominator and conflicting receipts are flagged",
              s["transport"]["shared public reads"]=={"cached-public":1,"coalesced-public":1}
              and s["transport"]["rows"]==3 and s["coverage issues"]["malformed request log rows"]==1)
        check("model completion and transport uncertainty coexist in their distinct denominators",
              p["terminal_model_turns"]==3 and p["terminal_agents"]==1 and p["receipt_states"]["needs reconciliation"]==1)
        check("token counts are restricted to metered receipts and subscription charges remain unknown",
              p["token_receipts"]["total_tokens"]==1 and p["tokens"]["total_tokens"]==25 and p["incremental_charge_usd"] is None)
        check("source fingerprints and request status counts exclude sensitive request bodies",
              s["source"]["request logs"]==1 and s["transport"]["rows"]==3 and s["transport"]["POST without response"]==1
              and s["transport"]["explicitly refused POST by status"]=={"429":1} and "never export" not in json.dumps(s))
        from energy_home_background import task_key
        volunteer = next(p for p in roster() if p["agent"]=="energy-gpt-175")
        initial = report.turn_reading([volunteer],run)["post-registration background offers"]
        offer = initial["offers"][0]
        task = task_key(offer)
        digest = report.hashlib.sha256(("\0".join(("manuscript",task,volunteer["agent"]))).encode()).hexdigest()[:32]
        folder = run/"tasks"/digest/"1"/volunteer["agent"]
        folder.mkdir(parents=True)
        rec = {"provider":"openai","agent":volunteer["agent"],"node":target_for(volunteer).origin,
               "community":volunteer["community"],"task":task,"state":"completed","ended":"later","submitted":"time","session":{"thread":"test"}}
        (folder/"turn.json").write_text(json.dumps(rec))
        measured = report.turn_reading([volunteer],run)["post-registration background offers"]
        check("the final report distinguishes the selective administrative index from an actually delivered optional invitation",
              initial["index sha256"]==measured["index sha256"] and not offer["receipt states"] and
              measured["offers"][0]["receipt states"]=={"completed":1} and "delivery only" in measured["scope"])
    check("every planned trial section receives a disposition even before the first manuscript",
          len(report.section_view({"status":"awaiting phase four"}))==6 and
          all(r["state"]=="trial withheld" for r in report.section_view({"withheld":True}).values()))


if __name__=="__main__":
    main()
