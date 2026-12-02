"""All-trial household observations and custody faults in fabricated trial stores."""

from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_household_status as observer
from energy_roster import roster, household_for, MATTER
from energy_sponsor_passport import mandate_id, terms
from energy_sponsorship import NARROW


def run(check):
    people = roster()
    trials = observer.trial_groups(people)
    one, two = list(trials)[:2]
    local = trials[one]
    persons = [next(p for p in local if p["community"]==home) for home in observer.COMMUNITIES]
    petitions = {}
    native = []
    for n,p in enumerate(persons,1):
        request = {"trial":one,"home":p["community"],"agent":p["agent"],"turn":3,"scope":NARROW,
                   "source":{"n":n,"seal":str(n)*64}}
        petitions[p["agent"]] = request
        if n in (2,3,4,5):
            native.append({"kind":"mandate","grant":{"id":mandate_id(p,request),"principal":"author","holder":"author/"+p["agent"],
                "kinds":["present","propose"],"communities":[p["community"]],"matters":[MATTER],
                "turns":terms(request),"credential":"b"*64}})
    def records(stores,trial,home,cache):
        if home in observer.COMMUNITIES:
            return {"name":home,"record":[]},{}
        return {"record":native},{"state":{"mandates":[{"id":a["grant"]["id"],"holder":a["grant"]["holder"],
                                                       "revoked":False} for a in native]}}
    def selection(group, **_):
        if group[0] in trials[two]:
            raise PermissionError("private source path")
        return petitions if group[0] in local else {}
    def holder(person, req):
        if person in (persons[1],persons[3]):
            raise PermissionError("private bearer sentinel")
        return False
    with TemporaryDirectory() as tmp:
        stores=Path(tmp)/"nodes"
        for trial in trials:
            (stores/trial).mkdir(parents=True)
            (stores/trial/"book-two-founding.json").write_text("{}")
        # The public fixture receipt names a witnessed grant. Its format verifier
        # has a separate native regression with seeded identities and a real node.
        for p in (persons[1],persons[3]):
            r=petitions[p["agent"]]
            path=observer.public_path(stores/one,mandate_id(p,r))
            path.parent.mkdir(exist_ok=True)
            import json
            path.write_text(json.dumps({"issuer":household_for(p),"mandate":mandate_id(p,r),"petition":r,"passport":{}}))
        with (patch.object(observer,"snapshot",side_effect=records),patch.object(observer,"petitions",side_effect=selection),
              patch.object(observer,"matches_passport",return_value=True),patch.object(observer,"handoff_verified",side_effect=holder),
              patch.object(observer,"deferred_office",side_effect=lambda stores,trial,home,*a: "board" if home==persons[1]["community"] else None),
              patch.object(observer,"has_presentation",side_effect=lambda raw,folded,p,request:p==persons[4])):
            x=observer.overview(people,stores,{})
            states=x["states"]
            check("the household observer distinguishes unissued work, a blocked receiver, undelivered custody and presentations",
                  states["awaitingIssuance"]==states["receivingOfficeBlocked"]==states["awaitingHandoff"]==states["presented"]==1
                  and x["issued"]==4 and x["unissued"]==1 and x["verifiedOutstanding"]==3)
            check("a private custody denial and a separate trial failure retain attribution and known totals",
                  states["unverified"]==1 and x["unverifiedHandoffs"]==2 and x["outstanding"] is None
                  and x["trials"][two]["coverage"]=="unavailable" and x["trials"][one]["coverage"]=="partial"
                  and "private bearer sentinel" not in str(x) and "private source path" not in str(x))
        p=persons[0]
        path=Path(tmp)/"holder"/"home-proposal-passports"/"grant"
        with patch.object(observer,"private_folder",return_value=path):
            try:
                observer.handoff_verified(p,petitions[p["agent"]])
                denied=False
            except FileNotFoundError:
                denied=True
            path.parents[1].mkdir()
            check("a missing enrolled custody root is unknown while an absent supplement under an accessible holder is missing",
                  denied and not observer.handoff_verified(p,petitions[p["agent"]]))
