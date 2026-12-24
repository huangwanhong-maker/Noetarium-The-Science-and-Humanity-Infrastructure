"""Checks the paper before a build: every \\val key is defined in numbers.tex, every citation key has an entry in
references.bib, every figure input exists, every label referred to is defined, and the text keeps the house style
(no em dash, no question in a heading).

    python check.py
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
texts = {p.name: p.read_text(encoding="utf-8") for p in [HERE / "paper.tex", *sorted((HERE / "sections").glob("*.tex"))]}
whole = "\n".join(texts.values())
problems = 0


def report(kind: str, missing) -> None:
    global problems
    for item in sorted(missing):
        problems += 1
        print(f"{kind}: {item}")


defined = set(re.findall(r"\\setval\{([^}]*)\}", (HERE / "numbers.tex").read_text(encoding="utf-8")))
report("value without a definition", set(re.findall(r"\\val\{([^}]*)\}", whole)) - defined)
bib = set(re.findall(r"@\w+\{([^,\s]+),", (HERE / "references.bib").read_text(encoding="utf-8")))
cited = {k.strip() for group in re.findall(r"\\cite[pt]?\*?(?:\[[^\]]*\])*\{([^}]*)\}", whole) for k in group.split(",")}
report("citation without an entry", cited - bib)
report("input that does not exist", {p for p in re.findall(r"\\input\{([^}]*)\}", whole) if not (HERE / (p if p.endswith(".tex") else p + ".tex")).is_file()})
report("figure data that does not exist", {p for p in re.findall(r"table\s*(?:\[[^\]]*\])?\s*\{([^}]*\.dat)\}", whole) if not (HERE / p).is_file()})
labels = set(re.findall(r"\\label\{([^}]*)\}", whole))
report("reference to an undefined label", set(re.findall(r"\\ref\{([^}]*)\}", whole)) - labels)
import json  # noqa: E402

said = []  # every reason an envoy gave, as recorded in the behaviour journals
for run in json.loads((HERE / "envoys.json").read_text(encoding="utf-8")).values():
    said += [" ".join(q["why"].split()) for q in run["quotes"]]


def untex(s: str) -> str:
    for a, b in (("\\&", "&"), ("\\%", "%"), ("\\$", "$"), ("\\_", "_"), ("~", " "), ("\\,", ""), ("--", "–")):
        s = s.replace(a, b)
    return " ".join(s.replace("`", "'").split())


quoted = re.findall(r"``(.*?)''", texts.get("06b-envoys.tex", "") + texts.get("06c-envoys-four.tex", ""), flags=re.S)
report("an envoy's words quoted and not in the record", {q for q in quoted if not any(untex(q).strip(".,; ") in s.replace("`", "'") for s in said)})
report("em dash", {name for name, t in texts.items() if "—" in t or "---" in t})
report("question in a heading", {h for h in re.findall(r"\\(?:sub)*section\*?\{([^}]*)\}", whole) if "?" in h})
if problems:
    sys.exit(1)
print("every value, citation, input, figure and label resolves; the style holds")
