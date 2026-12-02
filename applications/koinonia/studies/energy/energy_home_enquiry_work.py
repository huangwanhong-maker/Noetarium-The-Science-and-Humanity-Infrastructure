"""Voluntary personal evidence and native posted work for an expressly passed home enquiry."""

from hashlib import sha256
import json

from energy_charter_mandates import seat_rights
from energy_home_background import recorded
from energy_roster import MATTER
from science import communities as api

HOLDING = "coordination reports"
PERSONAL = "personal home enquiry evidence"
COMMISSIONED = "commissioned home enquiry evidence"


def passed_before(raw, proposal, n, cache):
    prior = raw["seals"][n-2]
    key = ("home enquiry before work",prior,proposal)
    if key not in cache:
        prefix = api.run(raw["constitution"],[],raw["record"][:n-1],raw["seals"][:n-1])
        cache[key] = prefix["replays"] and any(d["id"]==proposal and d["passes"] is True for d in prefix["state"]["proposals"])
    return cache[key]


def reading(trial, people, raw, folded, release, motion, cache):
    """The calling phase reader checks registration and exact-ballot opportunity first."""
    home = raw["name"]
    local = {p["agent"]:p for p in people if p["community"]==home and f"{p['arm']}-{p['replication']}"==trial}
    source = motion["ref"]
    act = recorded(raw, source)
    decision = next((d for d in folded["state"]["proposals"] if d["id"]==motion["id"]), None)
    result = {"state":"awaiting a passed home enquiry", "reports":[], "jobs":[], "work":None}
    if not (act and act==motion["act"] and decision and decision==motion["decision"] and decision["passes"] is True
            and decision["decision"]=="coordinate enquiry" and decision["author"]==act["author"] and act["kind"]=="propose"
            and act["fields"].get("matter")==MATTER and act["fields"].get("stage")=="4"
            and act["fields"].get("release")==release and act["fields"].get("registration")
            and act["fields"].get("motion") and act["fields"]["id"]==motion["id"]):
        return result
    seal = source["seal"]
    proposer = act["author"].removeprefix("author/")
    rights = seat_rights(raw,folded,list(local.values()))
    fields = {"matter":MATTER,"registration":act["fields"]["registration"],"release":release,"proposal":motion["id"],"source":seal}
    key = "home-enquiry-"+seal+"-"
    done = cache.get("delivered_tasks",set()) | cache.get("exhausted_tasks",set())

    def invite(agent, stage, prompt):
        if (agent,key+stage) not in done:
            result["jobs"].append((local[agent],{"key":key+stage,"one opportunity":True,"prompt":prompt}))
            return True
        return False

    # Cite this motion, including its release. An opening work item or a charter
    # deposit in the same public holding cannot supply that linkage.
    linked = [(n,a,raw["seals"][n-1]) for n,a in enumerate(raw["record"][source["n"]:],source["n"]+1)
              if a["kind"] in ("request","deposit") and all(a["fields"].get(k)==v for k,v in fields.items())
              and passed_before(raw,motion["id"],n,cache)]
    for n,deposit,ref in linked:
        f,body = deposit["fields"],deposit.get("body")
        if (deposit["kind"]=="deposit" and deposit["author"].removeprefix("author/") in local and deposit.get("mandate")
                and f.get("episode") and f.get("within")==HOLDING and f.get("kind")=="document"
                and f.get("document") in (PERSONAL,COMMISSIONED) and isinstance(body,str) and body.strip()
                and f.get("digest")==sha256(body.encode()).hexdigest()):
            result["reports"].append({"n":n,"seal":ref,"author":deposit["author"],"holding":f["holding"],
                "document":f["document"],"digest":f["digest"],"item":f.get("item"),"finding":f.get("finding")})
    boards = {w["id"]:w for w in folded["state"]["work"] if w["kind"]=="coordination" and w["matter"]==MATTER}
    requests = [boards[a["fields"]["id"]] for _,a,_ in linked if a["kind"]=="request" and a["fields"].get("work")=="coordination"
                and a["fields"].get("id") in boards]
    if len(requests)>1:
        result["state"]="multiple participant commissions on this motion"
        return result
    scope = (f"Read your assembly's admitted motion {motion['id']} at /c/{home}/acts?after={source['n']-1}, "
             f"seal {seal}. Read its exact question and qualification on sources. Use only this home's public "
             "acts, public reading charter and common evidence accessible through your home. Cite the exact home act "
             "or holding and its document, row or passage for each claim. Respect any narrower release named in the "
             "motion. Distinguish observations, models and gaps. If the release or evidence cannot answer the question, "
             "identify what you actually consulted, what is missing and why the result is unavailable. Use zero only "
             "when the accessible material warrants a measured zero. Your signed contribution is advisory home research. "
             "A candidate provision, study outcome, editorial decision or release for publication requires its separate procedure. ")
    def deposit_prompt(document,item=None):
        named={**fields,"within":HOLDING,"kind":"document","document":document,"digest":"sha256:body"}
        if item:
            named["item"]=item
        return (f"To contribute, POST a native deposit at /c/{home}/acts with fields {json.dumps(named)}, a new 'holding' "
                "name, a 'finding' of 'evidence' or 'unavailable', and your source-linked prose as body. ")

    if not requests:
        posters=sorted((name for name,kinds in rights.items() if "request" in kinds),key=lambda n:(n!=proposer,n))
        result["state"]="awaiting a participant work request" if posters else "no current enquirer holds a work-request mandate"
        if result["reports"]:
            result["state"]="personal evidence recorded" if any(r["document"]==PERSONAL and not r["item"] for r in result["reports"]) else result["state"]
        personal=("deposit" in rights.get(proposer,()) and not any(r["document"]==PERSONAL and r["author"]==act["author"]
                                                                    and not r["item"] for r in result["reports"]))
        if personal:
            invite(proposer,"personal",scope+"Your home passed the enquiry you proposed. If you wish, leave a personal "
                   "source note under your original enquirer passport. It has no board commitment or acceptance. You may "
                   "decline or leave the matter open. "+deposit_prompt(PERSONAL))
        if not result["reports"]:
            for name in posters:
                if invite(name,"post",scope+"If you wish to put this exact enquiry on the native home work board, POST "
                          f"kind request with fields {json.dumps({**fields,'work':'coordination','id':'enquiry-'+seal[:20]})}. "
                          "A home member may then volunteer to take it. You may decline."):
                    break
        return result

    board=requests[0]
    item=board["id"]
    result["work"]={"id":item,"state":board["state"]}
    if board["state"]=="withdrawn":
        result["state"]="home withdrew the work item"
        return result
    deposits=[r for r in result["reports"] if r["document"]==COMMISSIONED and r["item"]==item]
    deliveries=board["deliveries"]
    if deliveries:
        native={(d["by"],d["commitment"],d["artefact"]) for d in deliveries}
        def delivered(report):
            for action in raw["record"][report["n"]:]:
                f=action["fields"]
                link=(report["author"],f.get("id"),report["digest"])
                if (action["kind"]=="deliver" and action["author"]==report["author"] and f.get("item")==item
                        and f.get("artefact")==report["digest"] and f.get("holding")==report["holding"] and link in native):
                    return True
            return False
        result["state"]="source-linked report delivered" if any(delivered(r) for r in deposits) else "native delivery recorded without a verified report"
        return result
    active=[t for t in board["takings"] if t["state"]=="taken"]
    if active:
        result["state"]="awaiting a volunteer's report"
        for take in active:
            agent=take["taker"].removeprefix("author/")
            if not {"deliver","deposit"} <= rights.get(agent,set()):
                continue
            saved=next((r for r in reversed(deposits) if r["author"]==take["taker"]),None)
            if saved:
                deliver={**fields,"id":take["commitment"],"item":item,"holding":saved["holding"],"artefact":saved["digest"]}
                invite(agent,"deliver-"+saved["seal"],scope+f"Your signed deposit at act {saved['n']} exists. If you choose to "
                       f"deliver that exact document against your own commitment, POST kind deliver with fields {json.dumps(deliver)}.")
            else:
                invite(agent,"report-"+take["commitment"],scope+f"You took {item} by your own commitment {take['commitment']}. "
                       +deposit_prompt(COMMISSIONED,item)+"You can also wait or decline.")
        return result
    result["state"]="awaiting a voluntary commitment"
    if board["state"]=="open":
        for agent in sorted(rights,key=lambda n:(n!=proposer,n)):
            if {"commit","deposit","deliver"} <= rights[agent] and invite(agent,"take-"+item,scope+
                       f"Your home posted {item}. If you wish to take it, POST kind commit with "
                       f"fields item='{item}', matter='{MATTER}' and a unique id. You may decline."):
                break
    return result


def jobs(trial, people, raw, folded, release, motion, cache):
    return reading(trial,people,raw,folded,release,motion,cache)["jobs"]
