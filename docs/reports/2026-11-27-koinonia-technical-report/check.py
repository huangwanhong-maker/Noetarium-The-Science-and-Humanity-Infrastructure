"""Checks the report before a build: every \\val key is defined in numbers.tex, every citation key has an entry in references.bib,
every input and figure datum exists, every label referred to is defined, and the text keeps the house style (no em dash, no question
mark in a heading or caption, none of the defensive turns the house style asks to avoid).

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
report("entry never cited", bib - cited)
report("input that does not exist", {p for p in re.findall(r"\\input\{([^}]*)\}", whole) if not (HERE / (p if p.endswith(".tex") else p + ".tex")).is_file()})
report("figure data that does not exist", {p for p in re.findall(r"table\s*(?:\[[^\]]*\])?\s*\{([^}]*\.dat)\}", whole) if not (HERE / p).is_file()})
labels = set(re.findall(r"\\label\{([^}]*)\}", whole))
report("reference to an undefined label", set(re.findall(r"\\(?:ref|autoref|pageref)\{([^}]*)\}", whole)) - labels)

for name, text in texts.items():
    for n, line in enumerate(text.splitlines(), 1):
        if line.lstrip().startswith("%"):
            continue
        if "\u2014" in line or "---" in line.replace("----", ""):
            report("em dash", {f"{name}:{n}"})
        if re.search(r"\\(?:sub)*section\*?\{[^}]*\?|\\caption\{[^}]*\?|\\paragraph\{[^}]*\?", line):
            report("question in a heading or caption", {f"{name}:{n}"})
        if re.search(r"\\begin\{(itemize|enumerate|description)\}|\\item\b", line):
            report("a list (the report is written in prose and tables)", {f"{name}:{n}"})
        low = line.lower()
        for turn in ("rather than", "instead of", "not only", "but rather"):
            if turn in low:
                report(f"defensive turn '{turn}'", {f"{name}:{n}"})
        if re.search(r"\bnot\b[^.;:]{0,60}\bbut\b", low):
            report("defensive turn 'not ... but'", {f"{name}:{n}"})

def heads(text: str) -> list[str]:
    """Every title of the text: sections at every level, paragraph heads, and the bracketed names of definitions, propositions,
    remarks and caveats."""
    out = []
    for m in re.finditer(r"\\(?:sub)*section\*?\{|\\paragraph\{|\\title\{|\\begin\{(?:definition|proposition|remark|caveat)\}\[", text):
        close = "]" if m.group(0).endswith("[") else "}"
        depth, k = 0, m.end()
        while k < len(text):
            ch = text[k]
            if ch == "{":
                depth += 1
            elif ch == "}" and depth > 0:
                depth -= 1
            elif ch == close and depth == 0:
                break
            k += 1
        out.append(text[m.end():k])
    return out


for name, text in texts.items():
    for head in heads(text):
        bare = re.sub(r"\\(?:texttt|code|file|val|arr|cite[pt]?)\{[^}]*\}|\$[^$]*\$|\\\\", " ", head)
        bare = re.sub(r"\\[A-Za-z]+", " ", bare)
        for word in re.split(r"[\s\-/]+", bare):
            word = word.strip("()[]{}:,.;'\u2019\"")
            if word and word[0].isalpha() and word[0].islower():
                report("title word not capitalised", {f"{name}: '{word}' in '{head.strip()}'"})

if problems:
    print(f"{problems} problems")
    sys.exit(1)
print("every value, citation, input, figure datum and label resolves; the house style holds")
