"""The nuclides and the reaction rates that nucleosynthesis and stars need, taken from published evaluations.

    python -I make_nuclear_data.py <mass_1.mas20.txt> <nubase_4.mas20.txt> <reaclib_default2_20250330>

- Atomic mass excesses: the atomic mass evaluation AME2020 (Wang et al. 2021, Chinese Physics C 45, 030003),
  https://www-nds.iaea.org/amdc/ame2020/mass_1.mas20.txt
- Spins of the ground states: NUBASE2020 (Kondev et al. 2021, Chinese Physics C 45, 030001),
  https://www-nds.iaea.org/amdc/ame2020/nubase_4.mas20.txt
- Rates: JINA REACLIB, the default library (Cyburt et al. 2010, ApJS 189, 240, https://reaclib.jinaweb.org), as the
  snapshot of 2025-03-30 that pynucastro distributes (pynucastro/data/reaclib_default2_20250330, sha256 24e1f37c…).
All retrieved 2026-12-17. Writes include/astronomy/nuclear/data/{nuclides,reactions}.inc.
"""

import pathlib
import re
import sys

masses, nubase, reaclib = map(pathlib.Path, sys.argv[1:4])
out = pathlib.Path(__file__).resolve().parent.parent / "include" / "astronomy" / "nuclear" / "data"

NUCLIDES = ("n p d t he3 he4 li6 li7 li8 be7 be9 b8 c12 c13 n13 n14 n15 o15 o16 o17 o18 f17 f18 f19 ne20 ne22 na23 mg24 mg25 mg26 si28").split()
SYMBOL = {"n": ("n", 1), "p": ("H", 1), "d": ("H", 2), "t": ("H", 3)}

# reactants > products, the label of the set in REACLIB, the neutrinos' mean energy in MeV (Vinyoles et al. 2017, ApJ 835,
# 202, after Bahcall: pp, pep, 7Be, 8B, hep, 13N, 15O, 17F; 18F by three tenths of its Q)
REACTIONS = """
n p > d | an06
n d > t | nk06
p d > he3 | de04
d d > n he3 | gi17
d d > p t | go17
d d > he4 | nacr
n he3 > p t | de04
n he3 > he4 | ka02
p t > he4 | cf88
t d > n he4 | de04
d he3 > p he4 | de04
t t > n n he4 | cf88
t he3 > n p he4 | cf88
t he3 > d he4 | cf88
he3 he3 > p p he4 | nacr
he4 d > li6 | tu19
he4 t > li7 | de04
he4 he3 > be7 | cd08
n li6 > he4 t | cf88
n li6 > li7 | jz10
p li6 > he4 he3 | pt05
p li6 > be7 | nacr
n li7 > li8 | ks03
p li7 > he4 he4 | de04
d li7 > n he4 he4 | cf88
n be7 > p li7 | db18
n be7 > he4 he4 | wag
p be7 > b8 | nacr
d be7 > p he4 he4 | cf88
t > he3 | wc12 | 0.0129
li8 > he4 he4 | wc12 | 6.72
p p > d | bet+ | 0.2668
p p > d | ec | 1.445
p he3 > he4 | bet+ | 9.628
be7 > li7 | ec | 0.8138
b8 > he4 he4 | wc12 | 6.735
p c12 > n13 | ls09
n13 > c13 | wc12 | 0.7063
p c13 > n14 | nacr
p n14 > o15 | im05
o15 > n15 | wc12 | 0.9964
p n15 > he4 c12 | nacr
p n15 > o16 | li10
p o16 > f17 | ia08
f17 > o17 | wc12 | 0.9977
p o17 > he4 n14 | il10
p o17 > f18 | il10
f18 > o18 | wc12 | 0.50
p o18 > he4 n15 | il10
p o18 > f19 | il10
p f19 > he4 o16 | nacr
he4 he4 he4 > c12 | fy05
he4 c12 > o16 | nac2
he4 c13 > n o16 | gl12
he4 n14 > f18 | il10
he4 n15 > f19 | il10
he4 o16 > ne20 | co10
he4 o18 > ne22 | il10
he4 ne20 > mg24 | il10
he4 ne22 > n mg25 | li12
he4 ne22 > mg26 | li12
he4 mg24 > si28 | st08
""".strip().splitlines()

excess = {}
for line in masses.read_text(encoding="latin-1").splitlines():
    m = re.match(r"^.\s*-?\d+\s+(\d+)\s+(\d+)\s+(\d+)\s+([A-Za-z]{1,2})\s+(?:[-A-Za-z0-9+]{1,4}\s+)?(-?\d+\.\d+)(#?)\s", line)
    if m and not m.group(6):
        excess[(m.group(4).lower(), int(m.group(3)))] = (int(m.group(2)), float(m.group(5)))
spin = {}
for line in nubase.read_text(encoding="latin-1").splitlines():
    if line.startswith("#") or len(line) < 100 or line[7] != "0":
        continue
    j = re.match(r"\(?(\d+)(/2)?", line[88:102].strip())
    if j:
        spin[(int(line[4:7]), int(line[0:3]))] = int(j.group(1)) / (2 if j.group(2) else 1)

rows = []
for name in NUCLIDES:
    s, a = SYMBOL.get(name, (re.match(r"[a-z]+", name).group(), int(re.search(r"\d+", name).group()) if re.search(r"\d+", name) else 1))
    z, d = excess[(s.lower(), a)]
    rows.append((name, z, a, d, 0.5 if name == "n" else spin[(z, a)]))
with open(out / "nuclides.inc", "w", encoding="utf-8", newline="\n") as f:
    f.write("// name, Z, A, atomic mass excess (keV, AME2020), spin of the ground state (NUBASE2020); made by tools/make_nuclear_data.py\n")
    for r in rows:
        f.write(f'Nuclide{{"{r[0]}", {r[1]}, {r[2]}, {r[3]!r}, {r[4]!r}}},\n')

lines = reaclib.read_text().splitlines()
sets, i = {}, 0
while i < len(lines):
    if lines[i].strip().isdigit() and len(lines[i].strip()) <= 2:
        ch, h = int(lines[i]), lines[i + 1]
        n = [h[5 + 5 * j:10 + 5 * j].strip() for j in range(6)]
        left = {1: 1, 2: 1, 3: 1, 4: 2, 5: 2, 6: 2, 7: 2, 8: 3, 9: 3, 10: 4, 11: 1}[ch]
        a = [float(lines[i + 2][13 * j:13 * j + 13]) for j in range(4)] + [float(lines[i + 3][13 * j:13 * j + 13]) for j in range(3)]
        key = (tuple(sorted(x for x in n[:left] if x)), tuple(sorted(x for x in n[left:] if x)), h[43:47].strip())
        sets.setdefault(key, []).append((a, h[48], float(h[52:64])))
        i += 4
    else:
        i += 1

with open(out / "reactions.inc", "w", encoding="utf-8", newline="\n") as f:
    f.write("// reactants, products, source in REACLIB, kind, neutrinos' mean energy (MeV), sets a0…a6; made by tools/make_nuclear_data.py\n")
    for line in REACTIONS:
        part = [x.strip() for x in line.split("|")]
        a, b = (x.split() for x in part[0].split(">"))
        label, nu = part[1], float(part[2]) if len(part) > 2 else 0.0
        found = sets.get((tuple(sorted(a)), tuple(sorted(b)), label))
        if not found or found[0][1] == "v":
            have = [k[2] + v[0][1] for k, v in sets.items() if k[0] == tuple(sorted(a)) and k[1] == tuple(sorted(b))]
            raise SystemExit(f"{line}: no such set; there are {have}")
        kind = "electron_capture" if label == "ec" else "weak" if nu else "strong"
        q = (sum(excess[(SYMBOL.get(x, (re.match('[a-z]+', x).group(),))[0].lower(), r[2])][1] for x in a for r in rows if r[0] == x)
             - sum(excess[(SYMBOL.get(x, (re.match('[a-z]+', x).group(),))[0].lower(), r[2])][1] for x in b for r in rows if r[0] == x)) / 1e3
        if abs(q - found[0][2]) > 0.03:
            print(f"{line}: Q {found[0][2]} in REACLIB, {q:.4f} from the masses")
        cxx = lambda v: "{" + ", ".join(f'"{x}"' for x in v) + "}"
        f.write(f"{{{cxx(a)}, {cxx(b)}, \"{label}\", Kind::{kind}, {nu!r}, {{" + ", ".join("{" + ", ".join(f"{v:g}" if v == 0 else f"{v:.7g}" for v in s[0]) + "}" for s in found) + "}},\n")
print(len(rows), "nuclides,", len(REACTIONS), "reactions")
