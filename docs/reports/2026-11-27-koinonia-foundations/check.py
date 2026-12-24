"""Checks the paper before a build: the house style and the references.

Refused, each with its file and line: a list environment or an item (the paper is written in prose and captioned tables); an em dash;
a title that is not in Title Case (sections and subsections at every level, paragraph heads, the bracketed names of definitions,
propositions, corollaries, remarks and caveats, and the header rows of tables), every word starting with a capital letter, short
words and words after a hyphen included; a question mark in a title or a caption; and the defensive turns the house style avoids
("rather than", "instead of", "not ... but"). Also refused: a \\val key without a definition in numbers.tex, a citation without an
entry in references.bib, an input that does not exist, and a reference to an undefined label. Entries never cited are listed as a
warning.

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


def report(kind: str, items) -> None:
    global problems
    for item in sorted(items):
        problems += 1
        print(f"{kind}: {item}")


def strip_comments(text: str) -> str:
    return "\n".join(re.sub(r"(?<!\\)%.*$", "", line) for line in text.splitlines())


# ---- references, values, inputs, labels --------------------------------------------------------------------------------------------
defined = set(re.findall(r"\\setval\{([^}]*)\}", (HERE / "numbers.tex").read_text(encoding="utf-8")))
report("value without a definition", set(re.findall(r"\\val\{([^}]*)\}", whole)) - defined)
bib = set(re.findall(r"@\w+\{([^,\s]+),", (HERE / "references.bib").read_text(encoding="utf-8")))
cited = {k.strip() for group in re.findall(r"\\cite[pt]?\*?(?:\[[^\]]*\])*\{([^}]*)\}", whole) for k in group.split(",")}
report("citation without an entry", cited - bib)
unused = bib - cited
report("input that does not exist", {p for p in re.findall(r"\\input\{([^}]*)\}", whole) if not (HERE / (p if p.endswith(".tex") else p + ".tex")).is_file()})
labels = set(re.findall(r"\\label\{([^}]*)\}", whole))
report("reference to an undefined label", set(re.findall(r"\\(?:ref|autoref|pageref|eqref)\{([^}]*)\}", whole)) - labels)

# ---- lists, em dashes, defensive turns, question marks in captions ------------------------------------------------------------------
for name, text in texts.items():
    for n, line in enumerate(strip_comments(text).splitlines(), 1):
        where = {f"{name}:{n}"}
        if re.search(r"\\begin\{(itemize|enumerate|description)\}", line) or re.search(r"\\item\b", line):
            report("a list (the paper is written in prose and captioned tables)", where)
        if "\u2014" in line or re.search(r"(?<!-)---(?!-)", line):
            report("em dash", where)
        low = line.lower()
        for turn in ("rather than", "instead of"):
            if turn in low:
                report(f"defensive turn '{turn}'", where)
        if re.search(r"\bnot\b[^.;:]{0,60}\bbut\b", low):
            report("defensive turn 'not ... but'", where)


def braced(text: str, start: int, close: str) -> tuple[str, int]:
    """The text from start up to the matching close, skipping nested braces."""
    depth, k = 0, start
    while k < len(text):
        ch = text[k]
        if ch == "{":
            depth += 1
        elif ch == "}" and depth > 0:
            depth -= 1
        elif ch == close and depth == 0:
            return text[start:k], k
        k += 1
    return text[start:], k


def titles(text: str) -> list[str]:
    out = []
    for m in re.finditer(r"\\(?:sub)*section\*?\{|\\paragraph\{|\\title\{|\\caption\{|"
                         r"\\begin\{(?:definition|proposition|corollary|remark|caveat)\}\[", text):
        close = "]" if m.group(0).endswith("[") else "}"
        body, _ = braced(text, m.end(), close)
        out.append(("caption" if m.group(0).startswith("\\caption") else "title", body))
    # header rows of tables: the lines after \toprule up to \midrule
    for m in re.finditer(r"\\toprule(.*?)\\midrule", text, flags=re.S):
        for row in m.group(1).split("\\\\"):
            row = re.sub(r"\\cmidrule\([^)]*\)\{[^}]*\}", " ", row)
            for cell in row.split("&"):
                cell = re.sub(r"\\multicolumn\{\d+\}\{[^}]*\}\{([^}]*)\}", r"\1", cell)
                if cell.strip():
                    out.append(("title", cell))
    return out


def words_of(title: str) -> list[str]:
    bare = re.sub(r"\\(?:texttt|code|file|val|arr|cite[pt]?|ref|label|emph|textsf)\{[^}]*\}|\$[^$]*\$|\\\\(\[[^\]]*\])?", " ", title)
    bare = re.sub(r"\{\\(?:Large|large|small|scriptsize|footnotesize)\s*", " ", bare)
    bare = re.sub(r"\\[A-Za-z]+", " ", bare)
    out = []
    for word in re.split(r"[\s/]+", bare):
        for part in word.split("-"):
            part = part.strip("()[]{}:,.;'\u2019\"")
            if part:
                out.append(part)
    return out


for name, text in texts.items():
    clean = strip_comments(text)
    for kind, title in titles(clean):
        if "?" in title:
            report(f"question mark in a {kind}", {f"{name}: '{title.strip()[:60]}'"})
        if kind != "title":
            continue
        for word in words_of(title):
            if word[0].isalpha() and word[0].islower():
                report("title word not capitalised", {f"{name}: '{word}' in '{title.strip()[:70]}'"})

if unused:
    print(f"warning: {len(unused)} entries never cited: {', '.join(sorted(unused))}")
if problems:
    print(f"{problems} problems")
    sys.exit(1)
print("every value, citation, input and label resolves; no list, no em dash, every title in Title Case")
