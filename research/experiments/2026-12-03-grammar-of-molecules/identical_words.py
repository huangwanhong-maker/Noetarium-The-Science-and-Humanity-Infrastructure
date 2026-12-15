"""Molecules of QM9 whose canonical words are identical, and what tells them apart.

    python identical_words.py <words file> <corpus table> <out.json> [<SMILES column>]

A canonical word is the whole derivation, every letter and its place; two molecules have the same word exactly when they
have the same constitution (Proposition 3.4 of the paper). If a property were a function of the derivation, molecules with
one word would agree on it. This script groups a collection's molecules by their word, then asks RDKit (an independent
toolkit) how the members differ, on a column of SMILES that carries stereochemistry (for QM9 the SMILES of each relaxed
geometry, the default; for ZINC250k its own):

  enantiomers      mirror images of each other: every stereo mark inverted gives the other;
  diastereomers    stereoisomers that are not mirror images, told apart by where they differ: at centres, at double bonds
                   (cis/trans), at both, or in which marks the two SMILES specify at all;
  same             the same molecule, stereochemistry included (the same species computed twice);
  constitution     RDKit gives different constitutions (a disagreement with the word, to be explained).

For each kind it reports the spread within the groups of whichever of QM9's eight properties, or of ZINC250k's logP, QED and
synthetic accessibility, the table holds.
"""
import json
import sys
from collections import Counter, defaultdict
from itertools import combinations

from rdkit import Chem, RDLogger

RDLogger.DisableLog("rdApp.*")

HARTREE_EV, HARTREE_KJ, CAL = 27.211386245988, 2625.499639, 4.184
PROPS = {  # column, factor, unit
    "atomisation energy": ("atomisation_kj_mol", 1.0, "kJ/mol"),
    "zero-point energy": ("zpve_hartree", HARTREE_KJ, "kJ/mol"),
    "heat capacity": ("cv_cal_mol_k", CAL, "J/(mol K)"),
    "polarisability": ("alpha_bohr3", 1.0, "bohr^3"),
    "dipole moment": ("mu_debye", 1.0, "D"),
    "HOMO": ("homo_hartree", HARTREE_EV, "eV"),
    "LUMO": ("lumo_hartree", HARTREE_EV, "eV"),
    "gap": ("gap_hartree", HARTREE_EV, "eV"),
    "logP": ("logp", 1.0, ""),
    "QED": ("qed", 1.0, ""),
    "synthetic accessibility": ("sas", 1.0, ""),
}


def table(path):
    rows = {}
    with open(path) as f:
        head = f.readline().rstrip("\n").split("\t")
        for line in f:
            r = dict(zip(head, line.rstrip("\n").split("\t")))
            rows[r["index"]] = r
    return rows


def words(path):
    out = []
    with open(path) as f:
        for line in f:
            if line.startswith("#"):
                continue
            c = line.rstrip("\n").split("\t")
            if c[8] in ("ok", "duplicate"):
                out.append((c[0], c[9]))
    return out


def mirror(m):
    m = Chem.Mol(m)
    for a in m.GetAtoms():
        t = a.GetChiralTag()
        if t == Chem.ChiralType.CHI_TETRAHEDRAL_CW:
            a.SetChiralTag(Chem.ChiralType.CHI_TETRAHEDRAL_CCW)
        elif t == Chem.ChiralType.CHI_TETRAHEDRAL_CCW:
            a.SetChiralTag(Chem.ChiralType.CHI_TETRAHEDRAL_CW)
    return Chem.MolToSmiles(m)


def marks(m):
    """How many stereocentres and stereo double bonds a molecule's SMILES specifies."""
    centres = sum(1 for x in m.GetAtoms() if x.GetChiralTag() != Chem.ChiralType.CHI_UNSPECIFIED)
    bonds = sum(1 for x in m.GetBonds() if x.GetStereo() != Chem.BondStereo.STEREONONE)
    return centres, bonds


def detail(sa, sb):
    """For stereoisomers that are not mirror images: where they differ."""
    ma, mb = marks(Chem.MolFromSmiles(sa)), marks(Chem.MolFromSmiles(sb))
    if ma != mb:
        return "different marks specified"
    if ma[0] == 0:
        return "at double bonds"
    return "at centres" if ma[1] == 0 else "at centres and double bonds"


def relation(sa, sb):
    a, b = Chem.MolFromSmiles(sa), Chem.MolFromSmiles(sb)
    if a is None or b is None:
        return "unread"
    flat = lambda m: Chem.MolToSmiles(m, isomericSmiles=False)
    if flat(a) != flat(b):
        return "constitution"
    ia, ib = Chem.MolToSmiles(a), Chem.MolToSmiles(b)
    if ia == ib:
        return "same"
    if mirror(a) == ib:
        return "enantiomers"
    return "diastereomers"


def main(words_path, table_path, out_path, column="smiles_relaxed"):
    rows = table(table_path)
    present = {p: v for p, v in PROPS.items() if v[0] in next(iter(rows.values()))}
    groups = defaultdict(list)
    for i, w in words(words_path):
        groups[w].append(i)
    several = {w: ids for w, ids in groups.items() if len(ids) > 1}
    pairs, kinds = [], defaultdict(list)
    for w, ids in several.items():
        for a, b in combinations(ids, 2):
            ra, rb = rows[a], rows[b]
            kind = relation(ra[column], rb[column])
            both = ra.get("characterised", "1") == "1" and rb.get("characterised", "1") == "1"
            diff = {p: abs(float(ra[c]) - float(rb[c])) * k for p, (c, k, _) in present.items()}
            pair = {"ids": [int(a), int(b)], "smiles": [ra[column], rb[column]], "smiles_given": [ra["smiles"], rb["smiles"]],
                    "kind": kind, "both_characterised": both, "differences": diff, "word": w}
            if kind == "diastereomers":
                pair["detail"] = detail(ra[column], rb[column])
            pairs.append(pair)
            kinds[kind].append(pair)
    summary = {}
    for kind, ps in sorted(kinds.items()):
        ch = [p for p in ps if p["both_characterised"]]
        summary[kind] = {
            "pairs": len(ps), "pairs_both_characterised": len(ch),
            "details": dict(Counter(p["detail"] for p in ps if "detail" in p)),
            "largest_difference": {p: max((q["differences"][p] for q in ch), default=None) for p in present},
            "median_difference": {p: (sorted(q["differences"][p] for q in ch)[len(ch) // 2] if ch else None) for p in present},
        }
    out = {"groups_of_several": len(several), "molecules_in_them": sum(len(v) for v in several.values()),
           "largest_group": max((len(v) for v in several.values()), default=0), "column": column,
           "units": {p: u for p, (_, _, u) in present.items()},
           "by_kind": summary, "pairs": pairs}
    json.dump(out, open(out_path, "w"), indent=1)
    print(json.dumps({k: v for k, v in out.items() if k != "pairs"}, indent=1))


if __name__ == "__main__":
    main(*sys.argv[1:5])
