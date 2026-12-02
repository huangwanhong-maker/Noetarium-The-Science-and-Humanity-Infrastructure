"""Two generations of participant manuscripts and each home's public assessment."""

from energy_manuscript import (COMMUNITIES, PLAN, TOPICS, deposit_prompt, encoded, hashed, invitation,
                               manuscript_tasks, section_reading, text)


def standing_round(people, release, docs, candidates, generation):
    sources = {key: doc["seal"] for key, doc in candidates.items()}
    pins = hashed(encoded(sources).encode())
    readings, tasks = {}, []
    for home in COMMUNITIES:
        locals_ = [p for p in people if p["community"] == home]
        eligible = [d for d in docs if d["home"] == home and d["kind"] == "standing" and d["topic"] == generation
                    and d["value"].get("sources") == sources and isinstance(d["value"].get("positions"), dict)
                    and set(d["value"]["positions"]) == set(sources)]
        notes = [d for d in eligible if all(isinstance(x, dict) and x.get("standing") in
                 ("clear", "contested", "untenable", "unassessed") and text(x.get("reasons"))
                 for x in d["value"]["positions"].values())]
        readings[home] = notes
        if notes or not locals_:
            continue
        reader = next((p for p in locals_ if p["role"] == "auditor"), locals_[0])
        prompt = (f"The {generation} candidates need your home's reading of their political standing. You may "
                  "consult the other active members. Attribute who spoke and preserve dissents. Speaking personally is "
                  "permitted; describe that status explicitly. Unknown standing is 'unassessed'. No one person can "
                  "announce the whole home's endorsement. For each exact topic, return 'positions' mapping its id to "
                  "{'standing':'clear' or 'contested' or 'untenable' or 'unassessed','reasons':'your reasons, basis and "
                  "dissent'}. Include 'sources' exactly as follows: " + encoded(sources) + ". Candidate texts: " +
                  encoded({k: d["value"] for k, d in candidates.items()}))
        tasks.append(invitation(reader, generation + "-standing-" + pins[:16],
                                deposit_prompt(reader, release, "standing", generation, prompt)))
    return readings, tasks


def work(people, release, docs, leaves, cache):
    initials = [d for d in docs if d["kind"] == "draft" and not d["value"].get("parent")]
    rows = {k: section_reading(initials, k, cache, leaves[TOPICS[k]]) for k in PLAN}
    open_ = {k: r for k, r in rows.items() if not r["draft"]}
    if open_:
        return rows, {}, manuscript_tasks(people, release, open_)
    first = {k: r["draft"] for k, r in rows.items()}
    opinions, tasks = standing_round(people, release, docs, first, "generation-one")
    participation = {"generation-one": opinions}
    if tasks:
        return rows, participation, tasks
    cycle = {"originals": first, "sources": {k: d["seal"] for k, d in first.items()},
             "readings": {h: votes[0]["seal"] if votes else None for h, votes in opinions.items()}}
    completed_variants = {}
    for topic, start in first.items():
        home = TOPICS[topic]
        row = section_reading(docs, topic, cache, leaves[home], cycle=cycle)
        rows[topic] = row
        if row["draft"]["seal"] != start["seal"]:
            completed_variants[topic] = row
            continue
        row["status"] = "awaiting second generation"
        locals_ = [p for p in people if p["community"] == home]
        author = next((p for p in locals_ if p["agent"] == start["author"]), next(iter(locals_), None))
        if not author:
            continue
        brief = (f"For the second generation of {topic}, your community can retain the original, vary it, or "
                 "recombine it with another public candidate. Read the other proposals and each participating "
                 "home's reasons. Choose on political standing and evidentiary fit independently. In your JSON use "
                 "all of the original provision fields. With 'decision':'retain', copy those fields unchanged. With "
                 "'decision':'vary', write a substantively revised version. Give 'reason', 'informed by' (a list of "
                 f"the initial draft seals you actually used), 'parent':'{start['seal']}' and exact 'readings':" +
                 encoded(cycle["readings"]) + ". If a home has no participant available, its position is unknown. "
                 "Candidate seal map: " + encoded(cycle["sources"]) + ". Candidate texts: " +
                 encoded({k: d["value"] for k, d in first.items()}) + ". Local readings: " +
                 encoded({h: [d["value"]["positions"] for d in ds] for h, ds in opinions.items()}))
        if author["agent"] != start["author"]:
            brief += f" Credit the originator with 'supersedes author':'{start['author']}'."
        stamp = hashed(encoded([start["seal"], cycle["readings"]]).encode())
        tasks.append(invitation(author, topic + "-selection-" + stamp[:16], deposit_prompt(author, release, "variation", topic, brief)))
    tasks.extend(manuscript_tasks(people, release, completed_variants))
    if all(row["status"] in ("publish", "decline") for row in rows.values()):
        opinions, more = standing_round(people, release, docs, {k: r["draft"] for k, r in rows.items()}, "final")
        participation["final"] = opinions
        tasks.extend(more)
    return rows, participation, tasks
