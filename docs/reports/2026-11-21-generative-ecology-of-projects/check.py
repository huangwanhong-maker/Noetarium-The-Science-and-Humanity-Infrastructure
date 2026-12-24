"""Checks the paper before a build: every \\val key is defined in numbers.tex, every citation key has an entry in
references.bib, every figure exists, and every label referred to is defined.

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
used = set(re.findall(r"\\val\{([^}#]*)\}", whole))
report("value used and not defined", used - defined)
print(f"values: {len(used)} used, {len(defined)} defined, {len(defined - used)} defined and not used")

bib = (HERE / "references.bib").read_text(encoding="utf-8") if (HERE / "references.bib").exists() else ""
entries = set(re.findall(r"^@\w+\{([^,\s]+),", bib, flags=re.M))
cited = {key.strip() for group in re.findall(r"\\cite[pt]?\*?(?:\[[^\]]*\])*\{([^}]*)\}", whole) for key in group.split(",")}
report("citation without an entry", cited - entries)
print(f"citations: {len(cited)} keys cited, {len(entries)} entries, {len(entries - cited)} entries not cited")

for figure in set(re.findall(r"\\includegraphics(?:\[[^\]]*\])?\{([^}]*)\}", whole)):
    if not (HERE / figure).exists():
        report("figure missing", [figure])
labels = set(re.findall(r"\\label\{([^}]*)\}", whole))
referred = set(re.findall(r"\\(?:eq)?ref\{([^}]*)\}", whole))
report("reference to an undefined label", referred - labels)
print(f"labels: {len(labels)} defined, {len(referred)} referred to")
sys.exit(1 if problems else 0)
