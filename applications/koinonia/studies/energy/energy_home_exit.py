"""A participant may revisit their own refused departure after the home opens another round."""
from datetime import timedelta
from hashlib import sha256
import re

from energy_reconciliation import lines, provider, time
from energy_roster import MATTER, target_for
from koinonia.behaviour import fields_of
from koinonia.dispatch.client import gateway_path

EXIT = re.compile(r"home-exit-([0-9a-f]{64})")
ENQUIRY = re.compile(r"home-enquiry-(?:vote-([0-9a-f]{64})|([0-9a-f]{64})-(?:personal|post|take-.+|report-.+|deliver-[0-9a-f]{64}))")


def refusal(raw, party, model, row, anchor, start, end):
    """The gateway's journal names the actor and refusal. The paired transport names leave."""
    hits=[]
    entries=raw["journal"]
    after=False
    for event,outcome in zip(entries,entries[1:]):
        if event["what"]=="outcome" and event["about"].endswith("\x1eseal:"+anchor):
            after=True
        if not after or event["who"]!=party or event["what"]!="episode":
            continue
        when=time(event["when"])
        if not start-timedelta(seconds=1) <= when <= end:
            continue
        f=fields_of(event["about"])
        if f.get("feature.method")!="POST" or f.get("feature.status")!="429":
            continue
        expected={"party":party,"bearer":"author","model":model,"provider":"openai","community":raw["name"],
                  "feature.route":"acts","feature.address":"local","feature.limit":"receiving","feature.grade":"A"}
        delta=(time(row["at"])-when).total_seconds()
        if (not all(f.get(k)==v for k,v in expected.items()) or not 0 <= delta < 2 or outcome["who"]!=party
                or outcome["what"]!="outcome" or outcome["about"]!="episode:"+event["seal"]+"\x1eno act"):
            return None
        hits.append(event["seal"])
    return hits[0] if len(hits)==1 else None


def related(raw, mine, motion, source, stage):
    m=motion["fields"]
    def linked(f):
        return all(f.get(k)==v for k,v in {"proposal":m["id"],"registration":m["registration"],"source":source,
                                            "release":m["release"],"matter":MATTER}.items())
    for row in mine:
        n=row["n"]
        act=raw["record"][n-1]
        f=act["fields"]
        if stage=="vote" and ((act["kind"]=="vote" and f.get("id")==m["id"]) or
                (act["kind"]=="say" and f.get("ballot")==source and f.get("choice")=="abstain")):
            return True
        if act["kind"]=="deposit" and linked(f) and f.get("within")=="coordination reports" and f.get("kind")=="document":
            body=act.get("body")
            if not isinstance(body,str) or not body.strip() or sha256(body.encode()).hexdigest()!=f.get("digest"):
                continue
            if stage=="personal" and not f.get("item") and f.get("document")=="personal home enquiry evidence":
                return True
            if stage.startswith("report-") and f.get("document")=="commissioned home enquiry evidence" and any(
                    a["kind"]=="commit" and a["author"]==act["author"] and a["fields"].get("id")==stage[7:]
                    and a["fields"].get("item")==f.get("item") for a in raw["record"][:n-1]):
                return True
        if stage=="post" and act["kind"]=="request" and f.get("work")=="coordination" and linked(f):
            return True
        if stage.startswith("take-") and act["kind"]=="commit" and f.get("item")==stage[5:] and any(
                a["kind"]=="request" and a["fields"].get("id")==f["item"] and linked(a["fields"]) for a in raw["record"][:n-1]):
            return True
        if stage.startswith("deliver-") and act["kind"]=="deliver" and any(
                s==stage[8:] and a["kind"]=="deposit" and a["author"]==act["author"] and linked(a["fields"])
                and a["fields"].get("digest")==f.get("artefact") and a["fields"].get("item")==f.get("item")
                for a,s in zip(raw["record"][:n-1],raw["seals"][:n-1])):
            return True
    return False


def evidence(path, turn, person, raw, folded, root, release):
    """Read only completed, attributable home enquiry work and its last refused write."""
    from energy_run import read
    name=person["agent"]
    party="author/"+name
    target=target_for(person)
    match=ENQUIRY.fullmatch(turn.get("task",""))
    if not match or turn.get("state")!="completed" or not turn.get("acts"):
        return None
    task=turn["task"]
    folder=sha256(("deliberation\0"+task+"\0"+name).encode()).hexdigest()[:32]
    if (path.parent.parent.parent!=root/"tasks"/folder or path.parent.name!=name or path.name!="turn.json"
            or re.fullmatch(r"[1-9]\d*",path.parent.parent.name) is None
            or (turn["node"],turn["community"],turn["agent"],turn["provider"])!=(target.origin,raw["name"],name,"openai")
            or raw["name"]!=person["community"] or turn.get("protectedMutations") or turn.get("unattributedActs")
            or any((path.parent/"request-state").rglob("*.inflight"))):
        return None
    schedule=read(path.parent/"scheduler.json")
    before=turn["before"]
    if (schedule.get("lane")!="deliberation" or type(before) is not int or not 0<before<len(raw["record"])
            or type(schedule.get("homeRound")) is not int
            or not any(s["position"]=="enquirer" and s["party"]==party for s in folded["state"]["positions"])):
        return None
    source=match[1] or match[2]
    boundary=release["heads"][raw["name"]]["size"]
    proposal=next((a for a,s in zip(raw["record"][boundary:before],raw["seals"][boundary:before]) if s==source),None)
    if (not proposal or proposal["kind"]!="propose" or not proposal.get("mandate")
            or not proposal["fields"].get("episode") or not proposal["fields"].get("motion") or
            {"charter","nomination","filing","instrument","envoy","candidate","disposition"}.intersection(proposal["fields"])
            or not all(proposal["fields"].get(k)==v for k,v in {"stage":"4","matter":MATTER,"decision":"coordinate enquiry",
                                       "registration":release["registration"],"release":release["seal"]}.items())):
        return None
    in_home=[{"n":n,"kind":a["kind"],"seal":raw["seals"][n-1]} for n,a in enumerate(raw["record"][before:],before+1)
             if a["author"]==party]
    stage="vote" if match[1] else task.split(source+"-",1)[1]
    if in_home!=turn["acts"] or not related(raw,in_home,proposal,source,stage):
        return None
    actor,pid,_=provider(path,turn,person,states=("completed",))
    if (pid!=turn["hostPid"] or turn["session"]["thread"]!=actor["thread_id"] or turn["session"].get("turn")!=actor["turn_id"]
            or turn["session"]["model"]!=person["model"] or time(actor["ended"])>time(turn["ended"])):
        return None
    start,end=time(turn["submitted"]),time(turn["ended"])
    rows=lines(path.parent/"io-log"/(name+".jsonl"))
    writes=[r for r in rows if r.get("method")=="POST"]
    if (not writes or any(not start<=time(r["at"])<=end for r in rows)
            or any(r["path"]!=target.base+"/acts" or r.get("directContact") is not True
                   or r.get("authenticated") is not True for r in writes)
            or not all(time(a["at"])<=time(b["at"]) for a,b in zip(rows,rows[1:]))):
        return None
    last=writes[-1]
    if (last.get("kind")!="leave" or last.get("status")!=429 or last.get("admitted") is not False
            or len(writes)!=len(in_home)+1 or
            any(r.get("status")!=201 or r.get("admitted") is not True or (r.get("seal"),r.get("kind"))!=(a["seal"],a["kind"])
                for r,a in zip(writes[:-1],in_home))):
        return None
    latest=raw["record"][in_home[-1]["n"]-1]
    if latest["turn"]<schedule["homeRound"] or latest["turn"]>raw["turn"]:
        return None
    return refusal(raw,party,person["model"],last,in_home[-1]["seal"],start,end)


def opportunity(person, paths, stores, root, cache, *, advance=False, pending=None):
    from energy_deliberation import snapshot
    from energy_progression import phase_four_release, save
    from energy_run import read, now
    if any(r.get("state") in ("needs reconciliation","submitted") or r.get("protectedMutations") for r in paths.values()):
        return None
    trial=f"{person['arm']}-{person['replication']}"
    for path,r in paths.items():
        if not ENQUIRY.fullmatch(r.get("task","")) or r.get("state")!="completed" or not r.get("acts"):
            continue
        raw,folded=snapshot(stores,trial,person["community"],cache)
        release=phase_four_release(trial,stores)
        seal=evidence(path,r,person,raw,folded,root,release) if release else None
        if seal:
            if any(v.get("task")=="home-exit-"+seal and v["state"]=="completed" for v in paths.values()):
                continue
            if pending is not None:
                pending.add(person["agent"])
            # Older gateways did not persist the receiving round in pre-fold refusals.
            # Establish a conservative upper bound *after* observing the completed turn.
            marker=root/"exit-refusals"/(seal+".json")
            origin={"party":person["agent"],"trial":trial,"home":person["community"],"refusal":seal,"sourceTask":r["task"]}
            if not marker.exists():
                if advance:
                    save(marker,{**origin,"homeRound":raw["turn"],"head":folded["head"],"observed":now()})
                continue
            observation=read(marker)
            prior=observation["homeRound"]
            tip=observation["head"]
            if (not all(observation.get(k)==v for k,v in origin.items()) or type(prior) is not int or
                    not r["acts"][-1]["n"]<=tip["size"]<=len(raw["record"]) or prior<raw["record"][r["acts"][-1]["n"]-1]["turn"]
                    or time(observation["observed"])<time(r["ended"]) or raw["turn"]<=prior):
                continue
            from science import communities as api
            prefix=api.run(raw["constitution"],[],raw["record"][:tip["size"]],raw["seals"][:tip["size"]])
            if not prefix["replays"] or prefix["head"]!=tip:
                continue
            return {"key":"home-exit-"+seal,"one opportunity":True,"prompt":(
                f"Your authenticated leave request to {person['community']} was refused at the home's receiving limit. "
                f"Your earlier work was recorded. The home has now advanced beyond the observed round {prior}. "
                f"This invitation offers only the choice of departure. You may choose to leave your enquirer position "
                f"by sending kind leave to /c/{person['community']}/acts with fields position='enquirer', matter='{MATTER}', "
                "or choose to do nothing and end this turn. No other task is assigned. You may read your own record or briefing.")}
    return None


def scoped_tools(io,person,target):
    original=io.call
    attempted=False
    async def call(identity, tool, args):
        nonlocal attempted
        if identity!=person["agent"] or target.community!=person["community"]:
            raise ValueError("This departure opportunity belongs to its original home member.")
        if tool=="community_act":
            path,route=gateway_path("POST",args.get("path"),target)
            if (attempted or path!=target.base+"/acts" or route!=target.base+"/acts" or args.get("body")!=
                    {"kind":"leave","fields":{"position":"enquirer","matter":MATTER}}):
                raise ValueError("This opportunity permits one optional departure from your home enquirer position.")
            attempted=True
        elif tool=="community_read":
            if args.get("path") not in ("@last",target.base+"/briefing",target.base+"/record/mine",target.base+"/head"):
                raise ValueError("Read your home briefing or personal record during this departure opportunity.")
        elif tool!="await_community_request":
            raise ValueError("Only the personal departure opportunity is open.")
        return await original(identity,tool,args)
    return call
