"""Writes numbers.tex for the paper on humanist evolutionary evidence-based decision making: every number and every quotation
the paper takes from a record, read from the record itself, so that a change of a record or of its reading stops the build.

Three records are read.

1. The decision log of the infrastructure (development/decisions/NNNN-*.md) and its guide (CLAUDE.md), read as the history of a
   subject. Each count is a reading under a criterion declared here and printed in the paper (Table 4): a pattern of words
   searched in a declared part of each record. The counts are manifestations of the history, of the grade B (a named text with
   its passage), and the paper says that they are readings, never measurements of value.
2. The case of a book written by communities (research/experiments/2026-11-26-koinonia-book): its summary, its society's
   record, and its behaviour journal, whose seals are verified and whose BagIt manifest is checked against the files.
3. The answer of kybernesis's own checks to the proposed architecture (checks/humanist-check.txt, written by checks/run.sh).

    python values.py
"""

from __future__ import annotations

import hashlib
import json
import re
import sys
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
DECISIONS = ROOT / "development" / "decisions"
BOOK = ROOT / "research" / "experiments" / "2026-11-26-koinonia-book"
sys.path[:0] = [str(ROOT / "applications" / "koinonia"), str(ROOT / "api" / "python")]

V: dict[str, str] = {}


def setv(key: str, value) -> None:
    V[key] = f"{value:,}" if isinstance(value, int) and not isinstance(value, bool) and value >= 1000 else str(value)


def tex(s: str) -> str:
    """Text from a record made safe for LaTeX, its words kept."""
    rep = {"\\": r"\textbackslash{}", "&": r"\&", "%": r"\%", "$": r"\$", "#": r"\#", "_": r"\_", "{": r"\{", "}": r"\}",
           "~": r"\textasciitilde{}", "^": r"\textasciicircum{}"}
    out = "".join(rep.get(c, c) for c in s)
    out = out.replace("—", ", ").replace("–", "--")  # the house style has no em dash
    return out


# ---- 1. the decision log, read as a history -------------------------------------------------------------------------------------
records = sorted(p for p in DECISIONS.glob("[0-9][0-9][0-9][0-9]-*.md"))
numbers = [int(p.name[:4]) for p in records]
assert numbers == list(range(1, len(records) + 1)), "the decision log is numbered without a gap"
setv("log-records", len(records))
setv("log-last", f"{numbers[-1]:04d}")


def field(text: str, name: str) -> str:
    m = re.search(r"^- \*\*" + re.escape(name) + r":\*\*\s*(.*)$", text, flags=re.M)
    return m.group(1).strip() if m else ""


texts = {p.name[:4]: p.read_text(encoding="utf-8") for p in records}
dates = sorted(field(t, "Date")[:10] for t in texts.values() if re.match(r"\d{4}-\d{2}-\d{2}", field(t, "Date")))
setv("log-first-date", dates[0])
setv("log-last-date", dates[-1])
setv("log-dated", len(dates))
decided = {n: field(t, "Decided by") for n, t in texts.items()}
setv("log-decided-by", sum(1 for d in decided.values() if d))
setv("log-decided-user", sum(1 for d in decided.values() if re.search(r"\bthe user\b", d, flags=re.I)))
setv("log-decided-quoted", sum(1 for d in decided.values() if re.search(r"[\"“]", d)))
setv("log-decided-claude", sum(1 for d in decided.values() if re.search(r"\bClaude\b", d)))
status = {n: field(t, "Status") for n, t in texts.items()}
setv("log-provisional", sum(1 for s in status.values() if re.search(r"provisional", s, flags=re.I)))
setv("log-amended", sum(1 for s in status.values() if re.search(r"amended|superseded", s, flags=re.I)))
assert int(V["log-decided-by"]) == len(records), "every record names who decided it"

# Principles read under declared criteria: a pattern searched in the whole text of each record. The first record that matches
# and the number that match are reported, never more.
PRINCIPLES = {
    "reuse": r"general method|names no object|foundations first|written in the foundation",
    "general": r"\bany (?:street|city|place|lot)\b|a case of data|until a scheme|declared scheme|scheme states it",
    "proposes": r"model propos|grade C|never read as the record|counts for nothing until|proposes and never",
    # the same principle under a narrower criterion, which leaves out "any place": the paper shows how the first record moves
    "narrow": r"\bany (?:street|city|lot)\b|a case of data|until a scheme|declared scheme|scheme states it",
}
for key, pattern in PRINCIPLES.items():
    hits = [n for n, t in texts.items() if re.search(pattern, t, flags=re.I)]
    assert hits, f"the reading {key} finds the principle in the log"
    setv(f"log-{key}-count", len(hits))
    setv(f"log-{key}-first", hits[0])
    line = next(l for l in texts[hits[0]].splitlines() if re.search(pattern, l, flags=re.I))
    m = re.search(pattern, line, flags=re.I)
    words = re.sub(r"\*\*|`", "", line[max(0, m.start() - 70):m.end() + 50]).strip()
    words = words[words.find(" ") + 1:] if m.start() > 70 else words  # begin at a word
    words = words[:words.rfind(" ")] if m.end() + 50 < len(line) else words  # end at a word
    setv(f"log-{key}-first-words", tex(words.lstrip("- ").rstrip(";,.")))
    setv(f"log-{key}-pattern", tex(pattern.replace("(?:", "(").replace("\\b", "")).replace("|", "|\\allowbreak{}"))

guide = (ROOT / "CLAUDE.md").read_text(encoding="utf-8")
cited = sorted(set(re.findall(r"ADR (\d{4})", guide)))
setv("guide-adrs", len(cited))
rule = "This file can be revised: when a decision recorded here changes, update this file in the same change."
assert rule in guide, "the guide states its own rule of amendment"
setv("guide-amendment", tex(rule))
assert "propose the change and wait for the user's agreement" in guide, "the guide states the change discipline"
assert "**modular, extensible, revisable**" in guide, "the guide states its governing principle"

# ---- 2. the book written by communities ---------------------------------------------------------------------------------------
run = BOOK / "book-run"
manifest = dict(reversed(line.split(None, 1)) for line in (run / "manifest-sha256.txt").read_text(encoding="utf-8").splitlines() if line.strip())
for name in ("data/society.json", "data/summary.json", "data/behaviour.jsonl"):
    if name in manifest:
        h = hashlib.sha256((run / name).read_bytes()).hexdigest()
        assert h == manifest[name], f"the bag's manifest holds for {name}"
setv("book-manifest-files", len(manifest))
from koinonia import behaviour  # noqa: E402

soc = json.loads((run / "data" / "society.json").read_text(encoding="utf-8"))
entries = behaviour.entries_of(run / "data" / "behaviour.jsonl")
check = behaviour.verify(entries, soc["journal"]["head"], soc["journal"]["entries"])
assert check["holds"], "the book's behaviour journal holds seal by seal"
setv("book-journal", len(entries))

bk = json.loads((BOOK / "summary.json").read_text(encoding="utf-8"))
setv("book-rounds", bk["rounds"])
setv("book-agents", bk["agents"])
conf = bk["conference"]
setv("book-charters", len(conf["charters proposed"]))
setv("book-founded", conf["founded at"])
adopted = conf["adopted"]
assert adopted == "charter-1-commons", "the text says the commons' charter was adopted"
assert all(v == "ratified" for v in conf["ratifications"].values()), "the text says every community ratified the charter"
for ch in conf["charters proposed"]:
    who = ch["by"].split("/")[0]
    for k, v in ch["charter"].items():
        setv(f"charter-{who}-{k}", v)
ch = conf["charter"]
setv("book-coordination", ch["coordination"])
setv("book-infrastructure", ch["infrastructure"])
setv("book-evaluation", ch["evaluation"])
setv("book-book-rule", ch["book"])

# each community's mission, as founded, and the sentence of its envoy's reasons for its charter that concerns review
missions = {c["name"]: c["mission"] for c in soc["communities"]}
presets = {c["name"]: c["preset"] for c in soc["communities"]}
reasons = soc["book"]["call"]["reasons"]
for who in ("commons", "guild", "cooperative", "forum"):
    setv(f"mission-{who}", tex(missions[who]))
    setv(f"preset-{who}", presets[who])
    text = reasons[f"charter-1-{who}"]
    sentences = re.split(r"(?<=\.)\s+", text)
    review = [s for s in sentences if re.search(r"review|panel", s, flags=re.I) and s.endswith(".")]
    assert review, f"the {who}'s reasons speak of review"
    setv(f"reason-{who}", tex(review[0]))

# the envoys' proposals for the chapter of proposals: their headings, as written
props = soc["book"]["proposals"]
for who in ("commons", "guild", "cooperative", "forum"):
    head = props[who]["text"].splitlines()[0].lstrip("# ").strip()
    setv(f"proposals-{who}", tex(head))
    setv(f"proposals-{who}-count", len(props[who].get("proposals", [])))
setv("proposals-turn", min(p["turn"] for p in props.values()))

# the changes of who reviews, and the reasons read from the record
changes = bk["changes of rules"]
panel = [c for c in changes if (c["compact"] or "").startswith("evaluation: panel") and c["enacted"]]
assert panel and panel[0]["by"] == "guild/envoy", "the text says the guild's envoy proposed the panel"
setv("panel-proposed", panel[0]["turn"])
setv("panel-enacted", panel[0]["enacted"])
forum = [c for c in changes if (c["compact"] or "").startswith("evaluation: forum")]
assert forum and forum[0]["enacted"] is None, "the text says the forum's own review was never enacted"
setv("forum-review-proposed", forum[0]["turn"])
raw = (run / "data" / "behaviour.jsonl").read_text(encoding="utf-8")
m = re.search(r"Under the peer compact, a section judged by one origin only has no check from another origin, and a majority by origin "
              r"of a single origin is a count of one\. The guild therefore proposes that one reviewer of each member community review each "
              r"section, so that every adopted finding is checked across origins before it stands\.", raw)
assert m, "the guild envoy's reason is in the journal as quoted"
setv("guild-reason", tex(m.group(0)))
m = re.search(r"it now proposes a change of compact: the forum's reviewers would review each section and judge whether it serves those "
              r"the goals concern\.", raw)
assert m, "the forum envoy's reason is in the journal as quoted"
setv("forum-reason", tex(m.group(0)))
m = re.search(r"The forum asks the council to decide those on food prices, child malnutrition by wealth quintile and women's legal "
              r"rights, or else to have drafts state plainly whom the data leave uncounted\.", raw)
assert m, "the forum envoy's request is in the journal as quoted"
setv("forum-uncounted", tex(m.group(0)))

m = re.search(r"All 4 reviews on record come from the guild alone\.", raw)
assert m, "the guild envoy's round-60 statement of the record is in the journal as quoted"
setv("guild-observed", tex(m.group(0)))
charters = {c["by"].split("/")[0]: c["charter"] for c in conf["charters proposed"]}
assert sum(1 for c in charters.values() if c["coordination"] == "rotating chair") == 3, "the text says three of four charters chose a rotating chair"
assert all(c["infrastructure"] == "two thirds" for c in charters.values()), "the text says every charter chose two thirds for tools"

# the instructions the envoys were given, quoted from the code of the case
code = (ROOT / "applications" / "koinonia" / "koinonia" / "partnership.py").read_text(encoding="utf-8")
joined = re.sub(r"\"\s*\n\s*\"", "", code)  # the instructions' string literals joined as Python joins them
for key, words in (("instr-conference", "Your community's mission and order are given."),
                   ("instr-proposals", "Your community's mission and order shape what it proposes."),
                   ("instr-council", "Propose a change only when the record gives a reason;"),
                   ("instr-voice", "in the light of your community's mission and order.")):
    assert words in joined, f"the instruction quoted as {key} is in the case's code"
    setv(key, tex(words[0].lower() + words[1:].rstrip(".;")))

st = bk["sections"]["by stage"]
unwritten = len(soc["book"]["call"]["unwritten"])
setv("book-sections", bk["outline"]["sections"])
setv("book-adopted", st.get("adopted", 0))
setv("book-withdrawn", st.get("withdrawn", 0) - unwritten)
setv("book-unwritten", unwritten)
setv("book-reviews", bk["reviews"]["count"])
setv("book-reviews-revise", sum(v for k, v in bk["reviews"]["by model and recommendation"].items() if k.endswith(" revise")))
setv("book-audited", bk["audits"]["numbers checked"])
setv("book-audit-wrong", bk["audits"]["wrong"])
setv("book-amendments", len(bk["outline"]["amendments"]))
setv("book-amendments-passed", sum(1 for a in bk["outline"]["amendments"].values() if a["status"].startswith("passed")))
forum_chapter = [a for k, a in bk["outline"]["amendments"].items() if a["by"] == "forum" and a["change"] == "add chapter"]
assert forum_chapter and forum_chapter[0]["status"] == "passed", "the text says the forum's added chapter passed"
setv("book-usd", f"{bk['usd']:.2f}")
setv("book-ended", soc["book"]["call"]["ended"]["first refused"])
setv("book-interventions", len(bk["interventions"]))
assert not bk["book adopted"], "the text says the book was not adopted as a whole"

# who the agents were: policies, models and providers as the record stood at its end
agents = soc["agents"].values()
model_agents = [a for a in agents if a["policy"] == "model"]
setv("agents-model", len(model_agents))
setv("agents-rule", sum(1 for a in agents if a["policy"] == "rule"))
providers = {soc["parties"][a["id"]].get("provider") for a in model_agents}
assert providers == {"anthropic"}, "the text says every model agent came from one provider"
setv("agents-providers", len(providers))
setv("agents-models", len({a["model"] for a in model_agents}))
setv("agents-origins", len({a["origin"] for a in agents}))

# ---- 3. the proposed architecture, answered by kybernesis's checks ------------------------------------------------------------
answer = (HERE / "checks" / "humanist-check.txt").read_text(encoding="utf-8")
assert answer.rstrip().endswith("admitted: yes"), "kybernesis admits the proposed architecture"
for key, label in (("arch-constraints", "constraints"), ("arch-categorical", "categorical"), ("arch-blocks-added", "blocks added"),
                   ("arch-wires-added", "wires added"), ("arch-wires-removed", "wires removed")):
    m = re.search(r"^" + re.escape(label) + r": (\d+)$", answer, flags=re.M)
    assert m, f"the check reports {label}"
    setv(key, m.group(1))
assert V["arch-wires-removed"] == "0", "the text says the revision keeps every wire of the standard"
assert "blocks changed: Interpretation, Evaluation, PolicyMaking;" in answer, "the text says three blocks are changed"
m = re.search(r"^held: (\d+) of (\d+)$", answer, flags=re.M)
assert m and m.group(1) == m.group(2), "every check of the proposal holds"
setv("arch-checks", m.group(2))
m = re.search(r"^declaration: humanist version (\d+); (\d+) kinds, (\d+) types, (\d+) blocks \((\d+) boundaries\), (\d+) wires \((\d+) to the next turn\)$",
              answer, flags=re.M)
assert m, "the check reports the declaration"
for key, g in zip(("arch-version", "arch-kinds", "arch-types", "arch-blocks", "arch-boundaries", "arch-wires", "arch-next"), m.groups()):
    setv(key, g)

lines = ["% Written by values.py from the records; do not edit."]
lines += [f"\\setval{{{k}}}{{{v}}}" for k, v in sorted(V.items())]
(HERE / "numbers.tex").write_text("\n".join(lines) + "\n", encoding="utf-8")
print(f"{len(V)} values written.")
