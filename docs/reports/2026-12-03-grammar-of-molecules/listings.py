"""Writes the paper's tables that list a grammar or a derivation, from the experiment's results, into generated/.

    python3 listings.py

  generated/derivation-benzene.tex   the canonical derivation of benzene, event by event (Table: complete derivation)
  generated/excerpt-moses.tex        the productions of four nonterminals of the grammar learned from MOSES
  generated/listing-moses.tex        the productions of that grammar (Appendix): every production at a nonterminal of arity
                                     0 or 1, and those of relative frequency at least 0.01 at nonterminals of arity 2 and 3
                                     served at least 1,000 times; the complete grammar is results/grammar-moses.tsv

Every row is read from the results; nothing is typed by hand.
"""

import csv
import json
from collections import defaultdict
from pathlib import Path

HERE = Path(__file__).resolve().parent
RESULTS = HERE.parents[2] / "research" / "experiments" / "2026-12-03-grammar-of-molecules" / "results"
OUT = HERE / "generated"


def tex(s):
    """A face type, letter or label as it is printed: in the face of fixed width, the virtual mark as a tilde."""
    s = s.replace("~", r"\textasciitilde{}").replace("|", r"\textbar{}").replace("#", r"\#")
    return r"\code{" + s + "}"


def short(s):
    """Benzene's atoms are all C:4; the derivation table writes C for C:4."""
    return s.replace("C:4", "C")


def derivation():
    D = json.load(open(RESULTS / "derivations.json"))
    benzene = next(d for d in D if d["smiles"] == "c1ccccc1")
    lines = []
    for i, e in enumerate(benzene["events"]):
        if e["arity"] == 0:
            served = r"$S$"
        else:
            served = r"$F^{%d}$\,%s" % (e["count"], tex(short(e["face"])))
        rule = r"$\dashv$" if e["outcome"] == "." else tex(short(e["outcome"]))
        opened = "; ".join(tex(short(f)) for f in e["makes"]) if e["makes"] else ""
        span = tex(e["span"]) if e["span"] else ""
        room = tex(e["room"]) if e["room"] else ""
        lines.append(f"{i} & {served} & {span} & {room} & {e['size']} & {rule} & {opened} \\\\")
    (OUT / "derivation-benzene.tex").write_text("\n".join(lines) + "\n")
    return len(benzene["events"])


def rows(name):
    out = []
    for r in csv.reader(open(RESULTS / f"grammar-{name}.tsv"), delimiter="\t"):
        if r[0].startswith("#"):
            continue
        arity, face, count, outcome, n, total, freq, makes = r
        out.append(dict(arity=int(arity), face=face, count=int(count), outcome=outcome, n=int(n), total=int(total),
                        freq=float(freq), makes=makes.split() if makes else []))
    return out


def frequency(f):
    """A relative frequency to four decimals, or below 0.001 as m x 10^e with two significant digits, so that no rule
    seen in training is printed as nought."""
    if f >= 0.001:
        return f"{f:.4f}"
    m, e = f"{f:.1e}".split("e")
    return f"${m}\\times 10^{{{int(e)}}}$"


def outcome_cell(o):
    return r"$\dashv$" if o == "." else tex(o)


def excerpt():
    R = rows("moses")
    by = defaultdict(list)
    for r in R:
        by[(r["face"], r["count"])].append(r)
    chosen = [("C:4", 0), ("C:4", 1), ("C:4,C:4|~", 0), ("C:4,C:4|2", 0)]
    lines = []
    for face, count in chosen:
        rs = sorted(by[(face, count)], key=lambda r: -r["n"])
        shown = rs[:6]
        rest = sum(r["freq"] for r in rs[6:])
        lines.append(r"\addlinespace")
        lines.append(r"\multicolumn{3}{@{}l}{$F^{%d}$\,%s, served %s times, %d outcomes} \\" % (
            count, tex(face), f"{rs[0]['total']:,}", len(rs)))
        for r in shown:
            lines.append(f"\\quad {outcome_cell(r['outcome'])} & {frequency(r['freq'])} & {'; '.join(tex(m) for m in r['makes'])} \\\\")
        if rest > 0:
            lines.append(f"\\quad the other {len(rs) - 6} & {frequency(rest)} & \\\\")
    (OUT / "excerpt-moses.tex").write_text("\n".join(lines) + "\n")


def selection(R):
    """The rows the appendix lists, nonterminal by nonterminal, and the number left to the TSV: every rule at the root and
    at a nonterminal of arity 1; at arity 2 and 3 those of relative frequency at least 0.01 at nonterminals served at
    least 1,000 times."""
    by = defaultdict(list)
    for r in R:
        by[(r["arity"], r["face"], r["count"])].append(r)
    shown, left = [], 0
    for key in sorted(by, key=lambda k: (k[0], -by[k][0]["total"], k[1], k[2])):
        rs = sorted(by[key], key=lambda r: -r["n"])
        if key[0] >= 2 and rs[0]["total"] < 1000:
            left += len(rs)
            continue
        show = rs if key[0] <= 1 else [r for r in rs if r["freq"] >= 0.01]
        left += len(rs) - len(show)
        shown.append((key, rs[0]["total"], show))
    return shown, left


def listing_counts():
    """(rules listed, rules left to the TSV, all rules) of the MOSES grammar."""
    R = rows("moses")
    shown, left = selection(R)
    return sum(len(s) for _, _, s in shown), left, len(R)


def listing():
    shown, left = selection(rows("moses"))
    lines, kept = [], 0
    for (arity, face, count), total, show in shown:
        head = r"$S$" if arity == 0 else r"$F^{%d}$\,%s" % (count, tex(face))
        for j, r in enumerate(show):
            lhs = f"{head} ({total:,})" if j == 0 else ""
            lines.append(f"{lhs} & {outcome_cell(r['outcome'])} & {frequency(r['freq'])} \\\\")
            kept += 1
        lines.append(r"\addlinespace[2pt]")
    (OUT / "listing-moses.tex").write_text("\n".join(lines) + "\n")
    return kept, left


def main():
    OUT.mkdir(exist_ok=True)
    n = derivation()
    excerpt()
    kept, left = listing()
    print(f"derivation of benzene: {n} events; listing: {kept} rules shown, {left} left to results/grammar-moses.tsv")


if __name__ == "__main__":
    main()
