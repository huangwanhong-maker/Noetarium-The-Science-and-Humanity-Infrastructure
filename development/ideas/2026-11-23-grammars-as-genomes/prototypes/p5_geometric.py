"""P5. The geometric version: records drawn in the plane of time and lanes, compressed by a geometric graph grammar
whose patterns are the same up to positive affine maps of time and permutations of lanes.

A record of the planted grammar of P4 is drawn with each event at (t, lane): the person's lane 0 (ask, accept), the
agent's lane 1 (draft, check, merge, commit, note), the surveyor's lane 2 (survey, parallel to a draft), the reviewer's
lane 3 (review). Durations depend on the kind and on the cycle's tempo (fast 0.5, normal 1, slow 2, proportional: the
whole cycle scaled) and on its rhythm (normal, or a review three times as long: not proportional). Times carry a small
jitter, and cycles are separated by random pauses.

Compression after Fiser et al. (2016), restricted to the chain of a record: a pattern is a window of 2 to KMAX
consecutive nodes (events, or applications standing for the window they replaced, with the time and lane of their
first event); its geometric key is (kinds, lanes relabelled in order of first appearance, times mapped to [0, 1] by
the window's affine normalisation and rounded at tau); its order key forgets the times. Occurrences are contracted
greedily, without overlap, while the gain m(k - 1) - k is positive; each application keeps its placement (start,
span, lane map), so that the grammar replays its input. Checked:
  a. replay: kinds taken from the rules and lanes from the placements' maps equal the input's, in order, and every
     time lies within span * tau / 2 of the input;
  b. invariance: under random positive affine maps of time and permutations of the agents' lanes, the same rule keys
     are learned, in the same order, with the same numbers of uses;
  c. whole cycles: equal geometric keys have equal order keys (by construction, the geometric key extends the order
     key); tempo (a uniform scaling) splits a geometric key only by jitter, rhythm splits it;
  d. what makes the extra rules: the same records drawn without the slow review, without jitter, and both;
  e. whether the induced grammar tells rhythm: for each cycle with a review, the smallest application containing the
     review and the acceptance after it, compared between slow and normal cycles; with windows of up to 6 events and
     of up to 8, the longest cycle.

    python p5_geometric.py          writes results/p5.json
Standard library only.
"""
from __future__ import annotations

import json
import random
import re
from collections import Counter, defaultdict
from pathlib import Path

import p4_act_grammar as p4

OUT = Path(__file__).resolve().parent / "results"
OUT.mkdir(exist_ok=True)
LANE = {"A": 0, "C": 0, "D": 1, "K": 1, "M": 1, "T": 1, "N": 1, "S": 2, "R": 3}
BASE = {"A": 1.0, "D": 3.0, "S": 3.0, "K": 1.5, "M": 1.0, "R": 2.0, "C": 0.5, "T": 0.5, "N": 1.0}
TAU = 0.05
KMAX = 6


def draw(record: str, rng: random.Random, jitter: float = 0.02, slow: float = 0.3):
    """Events (kind, lane, t, cycle, tempo, rhythm) in causal order; a parallel block P gives a draft and a survey at
    one time. The draws are the same whatever jitter and slow are, so that variants of a drawing share their tempi."""
    cycles = re.findall(r"A(?:DK|PM|D)R?CTN?", record)
    events, t = [], 0.0
    for c_id, cyc in enumerate(cycles):
        tempo = rng.choice([0.5, 1.0, 2.0])
        u = rng.random() if "R" in cyc else 1.0
        rhythm = "slow review" if ("R" in cyc and u < slow) else "normal"
        for tok in cyc:
            kinds = ["D", "S"] if tok == "P" else [tok]
            for k in kinds:
                events.append({"kind": k, "lane": LANE[k], "t": t, "cycle": c_id, "tempo": tempo, "rhythm": rhythm})
            dur = BASE["D" if tok == "P" else tok] * tempo * (3.0 if (tok == "R" and rhythm == "slow review") else 1.0)
            t += dur * (1 + rng.uniform(-jitter, jitter))
        t += rng.uniform(1.0, 4.0)                                     # a pause between cycles
    return events


def transform(events, a: float, b: float, perm: dict):
    return [dict(e, t=a * e["t"] + b, lane=perm.get(e["lane"], e["lane"])) for e in events]


def keys(window, tau=TAU):
    t0, t1 = window[0]["t"], window[-1]["t"]
    span = t1 - t0
    lanes, relab = {}, []
    for e in window:
        lanes.setdefault(e["lane"], len(lanes))
        relab.append(lanes[e["lane"]])
    order_key = (tuple(e["kind"] for e in window), tuple(relab))
    if span <= 0:
        times = tuple(0 for _ in window)
    else:
        times = tuple(round((e["t"] - t0) / span / tau) for e in window)
    return order_key + (times,), order_key, span


def compress(records_events, use_times=True, tau=TAU, kmax=KMAX, kmin=2):
    seqs = [list(ev) for ev in records_events]
    rules = {}
    while True:
        counts, occurrences = Counter(), defaultdict(list)
        for s_id, s in enumerate(seqs):
            for k in range(kmin, kmax + 1):
                taken_until = {}
                for i in range(len(s) - k + 1):
                    g, o, _ = keys(s[i:i + k], tau)
                    key = g if use_times else o
                    if i > taken_until.get(key, -1):                    # occurrences of one key without overlap
                        counts[key] += 1
                        occurrences[key].append((s_id, i))
                        taken_until[key] = i + k - 1
        best, best_gain = None, 0
        for key, m in counts.items():
            k = len(key[0])
            gain = m * (k - 1) - k
            if gain > best_gain or (gain == best_gain and best is not None and key < best):
                best, best_gain = key, gain
        if best is None:
            break
        name = f"X{len(rules) + 1}"
        k = len(best[0])
        rules[name] = best
        for s_id in range(len(seqs)):
            s, out, i = seqs[s_id], [], 0
            while i < len(s):
                if i + k <= len(s):
                    g, o, span = keys(s[i:i + k], tau)
                    if (g if use_times else o) == best:
                        w = s[i:i + k]
                        first_lanes = []
                        for e in w:
                            if e["lane"] not in first_lanes:
                                first_lanes.append(e["lane"])
                        out.append({"kind": name, "lane": w[0]["lane"], "t": w[0]["t"], "span": span,
                                    "lanes": first_lanes, "children": w, "cycle": w[0]["cycle"],
                                    "tempo": w[0]["tempo"], "rhythm": w[0]["rhythm"]})
                        i += k
                        continue
                out.append(s[i])
                i += 1
            seqs[s_id] = out
    return seqs, rules


def replay_from_rules(seqs, rules, originals, tau=TAU):
    """Rebuild every record from the rules and the placements alone: an application's i-th position takes its kind
    from the rule, its lane from the placement's map of the rule's relabelled lane, and its time from the placement's
    start and span and the rule's rounded normalised time; a nonterminal position is expanded recursively."""
    def expand(node, rebuilt, errors):
        kinds, relab, times = rules[node["kind"]]
        for kind, r, q, child in zip(kinds, relab, times, node["children"]):
            lane = node["lanes"][r]
            if kind in rules:                                          # a nonterminal position: its own placement
                if child.get("kind") != kind or child["lane"] != lane:
                    errors.append("nonterminal mismatch")
                expand(child, rebuilt, errors)
            else:
                rebuilt.append((kind, lane, node["t"] + node["span"] * q * tau, child))

    exact, worst = True, 0.0
    for s, orig in zip(seqs, originals):
        rebuilt, errors = [], []
        for n in s:
            if n["kind"] in rules:
                expand(n, rebuilt, errors)
            else:
                rebuilt.append((n["kind"], n["lane"], n["t"], n))
        if errors or [(k, l) for k, l, _, _ in rebuilt] != [(e["kind"], e["lane"]) for e in orig]:
            exact = False
        for (k, l, t, _), e in zip(rebuilt, orig):
            worst = max(worst, abs(t - e["t"]))
    return exact, worst


def paths(seqs, rules):
    """For each event (by identity), the list of applications containing it, outermost first."""
    out = {}

    def walk(node, stack):
        if node["kind"] in rules:
            for c in node["children"]:
                walk(c, stack + [node])
        else:
            out[id(node)] = stack
    for s in seqs:
        for n in s:
            walk(n, [])
    return out


def rhythm_capture(seqs, rules, drawn):
    """For each cycle with a review: the smallest application containing the review and the acceptance after it."""
    where = paths(seqs, rules)
    captured = {"normal": [], "slow review": []}
    missed = {"normal": 0, "slow review": 0}
    for d in drawn:
        for i, e in enumerate(d):
            if e["kind"] == "R" and i + 1 < len(d) and d[i + 1]["kind"] == "C":
                pr, pc = where[id(e)], where[id(d[i + 1])]
                common = None
                for a, b in zip(pr, pc):
                    if a is b:
                        common = a
                    else:
                        break
                if common is None:
                    missed[e["rhythm"]] += 1
                else:
                    captured[e["rhythm"]].append(rules[common["kind"]])
    slow_keys, normal_keys = set(captured["slow review"]), set(captured["normal"])
    return {"normal_captured": len(captured["normal"]), "normal_missed": missed["normal"],
            "slow_captured": len(captured["slow review"]), "slow_missed": missed["slow review"],
            "slow_keys": len(slow_keys), "normal_keys": len(normal_keys), "shared_keys": len(slow_keys & normal_keys),
            "slow_cycles_in_shared_keys": sum(1 for k in captured["slow review"] if k in normal_keys)}


def refinement_of(drawn):
    """On whole cycles: whether equal geometric keys have equal order keys (they do by construction); how often cycles
    of one order key and one rhythm but different tempi get different geometric keys; and how often the two rhythms
    do."""
    by_order_tempo = defaultdict(lambda: defaultdict(set))
    by_order = defaultdict(set)
    refine_ok, seen = True, {}
    for d in drawn:
        for c in sorted({e["cycle"] for e in d}):
            w = [e for e in d if e["cycle"] == c]
            g, o, _ = keys(w)
            by_order[o].add(g)
            by_order_tempo[o][(w[0]["tempo"], w[0]["rhythm"])].add(g)
            if g in seen and seen[g] != o:
                refine_ok = False
            seen[g] = o
    compared = split = pairs = pairs_split = 0
    for o, groups in by_order_tempo.items():
        for rhythm in ("normal", "slow review"):
            keysets = [g for (tempo, r), g in groups.items() if r == rhythm]
            if len(keysets) >= 2:
                compared += 1
                split += len(set().union(*keysets)) > 1
        normal = set().union(*[g for (tempo, r), g in groups.items() if r == "normal"] or [set()])
        slow = set().union(*[g for (tempo, r), g in groups.items() if r == "slow review"] or [set()])
        if normal and slow:
            pairs += 1
            pairs_split += normal.isdisjoint(slow)
    return {"holds": refine_ok, "order_keys_of_whole_cycles": len(by_order),
            "geometric_keys_of_whole_cycles": sum(len(v) for v in by_order.values()),
            "tempo_groups_compared": compared, "tempo_groups_split": split,
            "rhythm_pairs": pairs, "rhythm_pairs_split": pairs_split}


def size(seqs):
    return sum(len(s) for s in seqs)


def rule_symbols(rules):
    return sum(len(r[0]) for r in rules.values())


def summary(seqs, rules):
    uses = Counter(n["kind"] for s in seqs for n in s if n["kind"] in rules)
    return sorted((len(rules[r][0]), uses.get(r, 0)) for r in rules)


def drawn_variant(jitter, slow):
    rng = random.Random(2027)
    records = [p4.planted_sample(rng) for _ in range(40)]
    return records, [draw(r, rng, jitter=jitter, slow=slow) for r in records], rng


def grammar_facts(drawn, use_times, kmax=KMAX, kmin=2):
    seqs, rules = compress(drawn, use_times=use_times, kmax=kmax, kmin=kmin)
    return seqs, rules, {"rules": len(rules), "size_after": size(seqs), "rule_symbols": rule_symbols(rules),
                         "total_size": size(seqs) + rule_symbols(rules)}


if __name__ == "__main__":
    records, drawn, rng = drawn_variant(0.02, 0.3)
    n_events = sum(len(d) for d in drawn)

    geo, geo_rules, geo_f = grammar_facts(drawn, True)
    order, order_rules, order_f = grammar_facts(drawn, False)
    exact, worst = replay_from_rules(geo, geo_rules, drawn)
    max_span = max(n["span"] for s in geo for n in s if n["kind"] in geo_rules)
    applications = sum(1 for s in geo for n in s if n["kind"] in geo_rules)

    # b. invariance under positive affine maps of time and permutations of the agents' lanes
    base_keys, base_uses = list(geo_rules.values()), summary(geo, geo_rules)
    trials, same = 50, 0
    for _ in range(trials):
        a, b = rng.uniform(0.2, 5.0), rng.uniform(-100, 100)
        lanes = [1, 2, 3]
        rng.shuffle(lanes)
        perm = {1: lanes[0], 2: lanes[1], 3: lanes[2]}
        moved = [transform(d, a, b, perm) for d in drawn]
        g2, r2 = compress(moved, use_times=True)
        same += (list(r2.values()) == base_keys and summary(g2, r2) == base_uses)

    refinement = refinement_of(drawn)

    # d. variants of the same drawing: without jitter, without the slow review, without both
    variants = {}
    for name, jitter, slow in (("without_jitter", 0.0, 0.3), ("without_slow_review", 0.02, 0.0),
                               ("without_both", 0.0, 0.0)):
        _, dv, _ = drawn_variant(jitter, slow)
        _, _, gf = grammar_facts(dv, True)
        _, _, of = grammar_facts(dv, False)
        variants[name] = {"geometric": gf, "order_only": of, "refinement": refinement_of(dv)}

    # e. whether the induced grammar tells rhythm, with windows of up to 6 events and of up to 8
    capture = {"kmax6": rhythm_capture(geo, geo_rules, drawn)}
    g8, r8, f8 = grammar_facts(drawn, True, kmax=8)
    o8, ro8, fo8 = grammar_facts(drawn, False, kmax=8)
    capture["kmax8"] = rhythm_capture(g8, r8, drawn)
    capture["kmax8"].update({"geometric": f8, "order_only": fo8})
    _, d0, _ = drawn_variant(0.0, 0.3)
    g80, r80, f80 = grammar_facts(d0, True, kmax=8)
    capture["kmax8_without_jitter"] = rhythm_capture(g80, r80, d0)
    capture["kmax8_without_jitter"].update({"geometric": f80})
    # windows of three positions or more: a pair has no shape under the affine group
    for name, dv in (("kmin3_kmax8", drawn), ("kmin3_kmax8_without_jitter", d0)):
        s3, r3, f3 = grammar_facts(dv, True, kmax=8, kmin=3)
        ex3, w3 = replay_from_rules(s3, r3, dv)
        capture[name] = rhythm_capture(s3, r3, dv)
        capture[name].update({"geometric": f3, "replay_exact_from_rules": ex3, "replay_max_time_error": w3})
    # the acceptance in a window from the ask to the commit of a cycle of draft and check with a review, exactly
    normal = (BASE["A"] + BASE["D"] + BASE["K"] + BASE["R"]) / (BASE["A"] + BASE["D"] + BASE["K"] + BASE["R"] + BASE["C"])
    slow = (BASE["A"] + BASE["D"] + BASE["K"] + 3 * BASE["R"]) / (BASE["A"] + BASE["D"] + BASE["K"] + 3 * BASE["R"] + BASE["C"])
    capture["acceptance_in_window"] = {"normal": normal, "slow": slow, "cell_normal": round(normal / TAU),
                                       "cell_slow": round(slow / TAU)}

    out = {
        "records": len(records), "events": n_events, "tau": TAU, "kmax": KMAX,
        "geometric": dict(geo_f, ratio=round(n_events / geo_f["size_after"], 3), replay_exact_from_rules=exact,
                          replay_max_time_error=worst, bound_span_tau_half=max_span * TAU / 2,
                          applications=applications, rules_by_length_and_uses=summary(geo, geo_rules)),
        "order_only": dict(order_f, ratio=round(n_events / order_f["size_after"], 3)),
        "invariance": {"trials": trials, "identical_rule_keys_and_uses": same},
        "refinement": refinement,
        "variants": variants,
        "rhythm_in_the_grammar": capture,
    }
    (OUT / "p5.json").write_text(json.dumps(out, indent=1), encoding="utf-8")
    print(json.dumps({k: v for k, v in out.items() if k != "geometric"}, indent=1))
    print({k: v for k, v in out["geometric"].items() if k != "rules_by_length_and_uses"})
