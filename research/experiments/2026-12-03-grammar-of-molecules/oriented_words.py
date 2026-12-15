"""Oriented words on ZINC250k: the grammar's words given a sign at every stereogenic element (oriented.py), held to RDKit.

    python oriented_words.py <corpus map from `study map`> <words file from `study read`> <study program> <out.json>

What it asks:
  1. completeness and invariance: molecules with one oriented word are one configuration, and one configuration has one
     oriented word (RDKit's canonical isomeric SMILES taken as the configuration);
  2. the duplicate words of the constitution grammar (the 1,644 groups of identical-words-zinc.json): do their members now
     receive different oriented words?
  3. reflection: the oriented word of a molecule's mirror image is its own with every centre's sign reversed, taken least
     again, and equals the oriented word of its enantiomer where the collection holds it;
  4. random SMILES: the oriented word of a molecule does not depend on how its SMILES was written (each of a sample written
     three more times at random and read again by the study program);
  5. cost: how many bits a sign costs on molecules held out, given the letters about it, against the one bit it can cost;
  6. geometry: on embedded conformers of a sample, +1 is sgn det(p2 - p1, p3 - p1, p4 - p1) > 0 for the positions of a centre's
     neighbours in the order of growth (a hydrogen or a lone pair last, a lone pair placed opposite the three bonds).
"""

import json
import math

import numpy as np
import random
import subprocess
import sys
import tempfile
from collections import Counter, defaultdict
from multiprocessing import Pool
from pathlib import Path

from rdkit import Chem, RDLogger
from rdkit.Chem import AllChem

sys.path.insert(0, str(Path(__file__).resolve().parent))
import oriented as O  # noqa: E402

RDLogger.DisableLog("rdApp.*")


def one(row):
    """(id, smiles, word, signs as text, isomorphisms, centres, double bonds, configuration key, mirror signs, contexts)."""
    ident, smiles, status, word, atoms = row
    m = Chem.MolFromSmiles(smiles)
    if m is None or status != "ok":
        return None
    vertex = list(map(int, atoms.split()))
    if len(vertex) != m.GetNumAtoms():
        return (ident, smiles, word, None, 0, 0, 0, None, None, [])
    signs, isos = O.oriented(m, vertex)
    mirror, _ = O.oriented(O.reflected(m), vertex)
    centres, bonds = O.elements(m)
    # The context of each sign under the numbering the reading gave: the element's labels and those of its neighbours in
    # the order of growth, with bond orders read from the word's letters (sufficient for a local model of signs).
    order = {a: i for i, a in enumerate(vertex)}
    labels = word.split("|")[0].split()
    contexts = []
    for c in centres:
        s = O.tetrahedral_sign(m.GetAtomWithIdx(c), order)
        if s is None:
            continue
        nb = sorted((n.GetIdx() for n in m.GetAtomWithIdx(c).GetNeighbors()), key=lambda n: order[n])
        contexts.append(("@", labels[order[c]], tuple(labels[order[n]] for n in nb), s))
    for k in bonds:
        b = m.GetBondWithIdx(k)
        s = O.double_bond_sign(b, order)
        if s is None:
            continue
        ends = sorted((b.GetBeginAtomIdx(), b.GetEndAtomIdx()), key=lambda n: order[n])
        contexts.append(("=", labels[order[ends[0]]], tuple(labels[order[n]] for n in ends[1:]), s))
    key = Chem.MolToSmiles(m, isomericSmiles=True)
    return (ident, smiles, word, O.written(signs), isos, len(centres), len(bonds), key, O.written(mirror), contexts)


def geometry(row):
    """(agreeing, disagreeing) centres of one molecule against an embedded conformer."""
    ident, smiles, status, word, atoms = row
    heavy = Chem.MolFromSmiles(smiles)
    m = Chem.AddHs(heavy)
    if AllChem.EmbedMolecule(m, randomSeed=1) != 0:
        return 0, 0
    pos = m.GetConformer().GetPositions()
    order = {a: i for i, a in enumerate(map(int, atoms.split()))}
    agree = disagree = 0
    for a in heavy.GetAtoms():
        s = O.tetrahedral_sign(a, order)
        if s is None:
            continue
        i = a.GetIdx()
        nb = sorted((n.GetIdx() for n in a.GetNeighbors()), key=lambda n: order[n])
        pts = [pos[n] for n in nb]
        hs = [n.GetIdx() for n in m.GetAtomWithIdx(i).GetNeighbors() if n.GetAtomicNum() == 1]
        if hs:
            pts.append(pos[hs[0]])
        elif len(pts) == 3:  # a lone pair, opposite the three bonds
            pts.append(pos[i] - sum((q - pos[i]) / np.linalg.norm(q - pos[i]) for q in pts))
        if len(pts) != 4:
            continue
        det = np.linalg.det(np.array([pts[1] - pts[0], pts[2] - pts[0], pts[3] - pts[0]]))
        agree += (1 if det > 0 else -1) == s
        disagree += (1 if det > 0 else -1) != s
    return agree, disagree


def main():
    map_path, words_path, study, out_path = sys.argv[1:5]
    rows = [l.rstrip("\n").split("\t") for l in open(map_path) if not l.startswith("#")]
    rows = [r + [""] * (5 - len(r)) for r in rows]
    part = {}
    for line in open(words_path):
        if line.startswith("#"):
            continue
        cell = line.rstrip("\n").split("\t")
        part[cell[0]] = cell[1]
    with Pool() as pool:
        done = [d for d in pool.map(one, rows, chunksize=256) if d is not None]
    unmatched = sum(1 for d in done if d[3] is None)
    done = [d for d in done if d[3] is not None]
    by_word, by_key = defaultdict(set), defaultdict(set)
    for d in done:
        by_word[(d[2], d[3])].add(d[7])
        by_key[d[7]].add((d[2], d[3]))
    word_with_two_configurations = sum(1 for v in by_word.values() if len(v) > 1)
    configuration_with_two_words = sum(1 for v in by_key.values() if len(v) > 1)
    examples = [sorted(v) for v in by_key.values() if len(v) > 1][:5]

    # 2. The duplicate words of the constitution grammar.
    groups = defaultdict(list)
    for d in done:
        groups[d[2]].append(d)
    dup = [g for g in groups.values() if len(g) > 1]
    separated = sum(1 for g in dup if len({x[3] for x in g}) == len(g))
    pairs = sum(len(g) * (len(g) - 1) // 2 for g in dup)
    pairs_separated = sum(1 for g in dup for i in range(len(g)) for j in range(i + 1, len(g)) if g[i][3] != g[j][3])

    # 3. Reflection.
    signed = {(d[2], d[3]): d for d in done}
    enantiomer_pairs = mirror_found = mirror_agrees = achiral_by_reflection = 0
    not_enantiomer = []
    for d in done:
        if not d[3]:
            continue
        if d[8] == d[3]:
            achiral_by_reflection += 1
        partner = signed.get((d[2], d[8]))
        if partner is not None and partner is not d:
            mirror_found += 1
            same = Chem.MolToSmiles(O.reflected(Chem.MolFromSmiles(d[1])), isomericSmiles=True) == partner[7]
            mirror_agrees += same
            if not same:
                not_enantiomer.append([d[1], partner[1]])
    # 4. Random SMILES.
    random.seed(20261203)
    stereo = [d for d in done if d[3]]
    sample = random.sample(stereo, min(3000, len(stereo)))
    with tempfile.TemporaryDirectory() as tmp:
        tsv = Path(tmp) / "random.tsv"
        with open(tsv, "w") as f:
            f.write("id\tsmiles\n")
            for d in sample:
                m = Chem.MolFromSmiles(d[1])
                for k in range(3):
                    f.write(f"{d[0]}#{k}\t{Chem.MolToSmiles(m, doRandom=True, canonical=False, isomericSmiles=True)}\n")
        mapped = Path(tmp) / "random.map.tsv"
        subprocess.run([study, "map", str(tsv), "smiles", str(mapped)], check=True, capture_output=True)
        again = [l.rstrip("\n").split("\t") for l in open(mapped) if not l.startswith("#")]
    with Pool() as pool:
        redone = [x for x in pool.map(one, [r + [""] * (5 - len(r)) for r in again], chunksize=64) if x is not None]
    first = {d[0]: (d[2], d[3]) for d in sample}
    random_same = sum(1 for x in redone if first[x[0].split("#")[0]] == (x[2], x[3]))

    # 5. The cost of a sign: a model of signs given (kind, label, neighbours' labels), learned on the training part with
    # Krichevsky-Trofimov estimates and a backoff to (kind, label) and to the kind, priced on the held-out part.
    train, test = Counter(), []
    for d in done:
        for kind, lab, nb, s in d[9]:
            if part.get(d[0]) == "train":
                for ctx in ((kind, lab, nb), (kind, lab), (kind,)):
                    train[(ctx, s)] += 1
            elif part.get(d[0]) == "test":
                test.append(((kind, lab, nb), s))
    bits = 0.0
    for (kind, lab, nb), s in test:
        p = 0.5
        for ctx in ((kind,), (kind, lab), (kind, lab, nb)):
            n_plus, n_minus = train[(ctx, 1)], train[(ctx, -1)]
            n = n_plus + n_minus
            p = ((n_plus if s > 0 else n_minus) + 2 * p) / (n + 2)  # each level backs off to the one below, weight 2
        bits += -math.log2(p)
    centres = sum(d[5] for d in done)
    bonds = sum(d[6] for d in done)
    with_stereo = sum(1 for d in done if d[3])
    out = {
        "molecules": len(done),
        "molecules_whose_atoms_did_not_match": unmatched,
        "with_a_specified_stereogenic_element": with_stereo,
        "specified_centres": centres,
        "specified_double_bonds": bonds,
        "isomorphisms_considered": {"max": max(d[4] for d in done), "mean_over_molecules_with_stereo":
                                    sum(d[4] for d in done if d[3]) / max(1, with_stereo)},
        "oriented_words": len(by_word),
        "configurations_by_rdkit": len(by_key),
        "oriented_words_with_two_configurations": word_with_two_configurations,
        "configurations_with_two_oriented_words": configuration_with_two_words,
        "examples_of_configurations_with_two_words": examples,
        "duplicate_groups": len(dup),
        "duplicate_groups_separated": separated,
        "duplicate_pairs": pairs,
        "duplicate_pairs_separated": pairs_separated,
        "reflection": {"molecules_with_signs": with_stereo, "fixed_by_reflection": achiral_by_reflection,
                       "mirror_word_held_by_another_molecule": mirror_found, "and_that_molecule_is_the_enantiomer": mirror_agrees},
        "random_smiles": {"molecules": len(sample), "rewritings": len(again), "read_again": len(redone), "same_oriented_word": random_same},
        "sign_cost": {"signs_held_out": len(test), "bits": bits, "bits_per_sign": bits / max(1, len(test))},
    }
    # 6. Geometry, on 600 molecules with a specified centre, sulfoxides among them.
    stereo_rows = [r for r in rows if r[2] == "ok" and "@" in r[1]]
    random.seed(11)
    sample_rows = random.sample(stereo_rows, 500) + random.sample([r for r in stereo_rows if "[S@" in r[1]], 100)
    with Pool() as pool:
        g = pool.map(geometry, sample_rows, chunksize=8)
    out["geometry"] = {"molecules": len(sample_rows), "centres_agreeing": sum(x[0] for x in g), "centres_disagreeing": sum(x[1] for x in g)}
    out["reflection"]["mirror_word_held_by_a_molecule_not_the_enantiomer"] = not_enantiomer
    json.dump(out, open(out_path, "w"), indent=1)
    print(json.dumps(out, indent=1))


if __name__ == "__main__":
    main()
