"""Exercise evidence for an optional charter contact using signed-act and completed-task projections."""

from hashlib import sha256
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
from energy_charter_origin_eligibility import DECLINE, exclusion_proof, origination_task
from energy_manuscript import HOLDING, SERIES
from energy_roster import MATTER


def run(check):
    who, home, reg = "energy-gpt-104", "energy-coal-cooperative", "b"*64
    person = {"agent":who,"community":home}
    party = "author/"+who
    fold = {"state":{"positions":[{"party":party,"position":"enquirer"}]}}
    def act(kind, fields, author=party):
        return {"kind":kind,"author":author,"mandate":"member", "fields":{"matter":MATTER,"episode":"episode","registration":reg,**fields}}
    def proof(*acts, delivered=(), leaving=(), folded=fold):
        seals = [sha256(json.dumps(a,sort_keys=True).encode()).hexdigest() for a in acts]
        raw = {"name":home,"record":acts,"seals":seals}
        return exclusion_proof(person, raw, folded, reg, delivered=delivered, leaving=leaving)
    def reason(*acts, **kwargs):
        row = proof(*acts, **kwargs)
        return row["reason"] if row else None

    new = "charter-origin-1-"+"e"*64
    check("only attributable completed origination contacts, including silent ones, consume their member's invitation",
          all(reason(delivered={(who,k)})=="previous origination opportunity" for k in
              ("charter-draft","charter-draft-"+"a"*16,"charter-consultation-return-"+"a"*20,
               "charter-alternative-"+"a"*64+"-"+"e"*64,new)) and
          not reason(delivered={("energy-gpt-105",new),(who,"charter-motion-1"),(who,"nominee-consideration-"+"a"*64)})
          and not origination_task("charter-origin-1-other"))
    check("a pending exit, lost seat or prior signed registered charter deposit precludes new origination contact",
          reason(leaving={who})=="pending departure" and reason(folded={"state":{"positions":[]}})=="not a current home enquirer"
          and reason(act("deposit",{"within":HOLDING,"series":SERIES,"kind":"document","document":"charter","topic":"charter"}))=="prior charter author"
          and not reason(act("deposit",{"within":HOLDING,"series":"another series","kind":"document","document":"charter","topic":"charter"})))
    words=("I do not seek the nomination. I support considering you instead.",
           "I support recommending you and am not seeking nomination.","I decline to sponsor charter nomination item local-2.")
    check("signed, personal prior nomination refusals are evidenced by exact home ordinals and seals",
          all((row:=proof(act("say",{"message":msg}))) and row["reason"]=="declined nomination" and row["n"]==1 and
              len(row["seal"])==64 for msg in words))
    check("a request for no further conference contact or a new signed origination refusal is respected",
          all(reason(act("say",{"message":msg}))=="declined further contact" for msg in
              ("I request no further invitations or nominations.","Please do not contact me again.","I will not participate in this conference.","I am never willing to act."))
          and reason(act("say",{"choice":DECLINE,"round":"charter-origin-1","release":"e"*64}))=="declined charter origination")
    charter = {"id":"home-motion","decision":"coordinate enquiry","stage":"4","charter":"e"*64}
    vote = act("vote",{"id":"home-motion","value":"no"})
    check("a binding filing refusal or rejection of one's own recommendation differs from a ballot on another matter or nominee",
          reason(act("propose",{**charter,"filing":"incorporate the voluntary enquirer organisation and list its verified profile"}),vote)=="declined filing"
          and reason(act("propose",{**charter,"nomination":"recommend a candidate","candidate":who}),vote)=="declined nomination"
          and not reason(act("propose",{**charter,"nomination":"recommend a candidate","candidate":"energy-gpt-105"}),vote)
          and not reason(act("propose",{"id":"home-motion","stage":"2"}),vote))
    check("other speakers, unrelated matters, technical refusals and a recusal supply no personal refusal",
          all(not reason(a) for a in (act("say",{"choice":"decline consideration","candidate":"energy-gpt-105"}),
              act("say",{"choice":DECLINE},author="author/energy-gpt-105"),act("say",{"choice":DECLINE,"registration":"e"*64}),
              act("say",{"choice":DECLINE,"matter":"another matter"}),{**act("say",{"choice":DECLINE}),"mandate":""},
              act("say",{"message":"The gateway refused my request. I abstain because I am the named candidate."}),
              act("say",{"message":"Please record your willingness or decline. No response establishes consent."}))))


if __name__=="__main__":
    def standalone(name, condition):
        print(json.dumps({"kind":"assert","name":name,"ok":bool(condition)}))
        assert condition, name
    run(standalone)
