"""The molecules drawn from the grammars, judged by RDKit and against the molecules held out.

For each corpus and each grammar of `study sample` (the grammars and their files are read from samples-<corpus>.json; run from the
root of the repository, since the files are named from there):
  - validity as RDKit judges it (every line the study wrote as a molecule is parsed and sanitised again);
  - uniqueness and novelty by RDKit's canonical SMILES (the study's own are by its key);
  - how far the drawn molecules lie from the held-out ones: Wasserstein-1 distances of the heavy atoms, the rings, log P (Crippen),
    QED and the molecular weight; the total variation between the laws of ring sizes and of elements; the cosine between the counts
    of BRICS fragments and of Bemis-Murcko scaffolds (the measures Frag and Scaf of MOSES, Polykovskiy et al. 2020, computed here and
    not by the MOSES package); and, where fcd_torch is installed, the Fréchet ChemNet distance (Preuer et al. 2018).

    python judge_samples.py <results dir> <corpora dir> <words dir> [--fcd]

Writes <results dir>/judged.json and <results dir>/judged-distributions.json (the histograms the figures draw).
"""
import collections
import json
import math
import random
import sys
from multiprocessing import Pool

import numpy as np
from rdkit import Chem, RDLogger
from rdkit.Chem import BRICS, Crippen, Descriptors, QED
from rdkit.Chem.Scaffolds import MurckoScaffold

RDLogger.DisableLog("rdApp.*")
REFERENCE = 10000  # held-out molecules compared with
SEED = 20261203


def describe(smiles):
    """What is measured of one molecule; None when RDKit does not accept it."""
    m = Chem.MolFromSmiles(smiles)
    if m is None:
        return None
    try:
        rings = m.GetRingInfo().AtomRings()
        scaffold = MurckoScaffold.MurckoScaffoldSmiles(mol=m)
        fragments = sorted(BRICS.BRICSDecompose(m)) if m.GetNumAtoms() <= 80 else []
        return {
            "smiles": Chem.MolToSmiles(m, isomericSmiles=False),
            "atoms": m.GetNumAtoms(),
            "rings": len(rings),
            "ring_sizes": [len(r) for r in rings],
            "elements": [a.GetSymbol() for a in m.GetAtoms()],
            "logp": Crippen.MolLogP(m),
            "qed": QED.qed(m) if m.GetNumAtoms() > 1 else 0.0,
            "weight": Descriptors.MolWt(m),
            "scaffold": scaffold,
            "fragments": fragments,
        }
    except Exception:  # a molecule RDKit parses and cannot describe
        return None


def wasserstein(a, b):
    a, b = np.sort(np.asarray(a, float)), np.sort(np.asarray(b, float))
    q = (np.arange(2000) + 0.5) / 2000
    return float(np.mean(np.abs(np.quantile(a, q) - np.quantile(b, q))))


def variation(a, b):
    ca, cb = collections.Counter(a), collections.Counter(b)
    na, nb = max(1, sum(ca.values())), max(1, sum(cb.values()))
    return 0.5 * sum(abs(ca[k] / na - cb[k] / nb) for k in set(ca) | set(cb))


def cosine(a, b):
    ca, cb = collections.Counter(a), collections.Counter(b)
    dot = sum(ca[k] * cb[k] for k in ca if k in cb)
    na, nb = math.sqrt(sum(v * v for v in ca.values())), math.sqrt(sum(v * v for v in cb.values()))
    return dot / (na * nb) if na and nb else 0.0


def histogram(values, top):
    c = collections.Counter(min(int(v), top) for v in values)
    n = max(1, sum(c.values()))
    return [c[i] / n for i in range(top + 1)]


def compare(drawn, reference):
    flat = lambda rows, k: [x for r in rows for x in r[k]]
    return {
        "w1_atoms": wasserstein([r["atoms"] for r in drawn], [r["atoms"] for r in reference]),
        "w1_rings": wasserstein([r["rings"] for r in drawn], [r["rings"] for r in reference]),
        "w1_logp": wasserstein([r["logp"] for r in drawn], [r["logp"] for r in reference]),
        "w1_qed": wasserstein([r["qed"] for r in drawn], [r["qed"] for r in reference]),
        "w1_weight": wasserstein([r["weight"] for r in drawn], [r["weight"] for r in reference]),
        "tv_ring_sizes": variation(flat(drawn, "ring_sizes"), flat(reference, "ring_sizes")),
        "tv_elements": variation(flat(drawn, "elements"), flat(reference, "elements")),
        "frag": cosine(flat(drawn, "fragments"), flat(reference, "fragments")),
        "scaf": cosine([r["scaffold"] for r in drawn if r["scaffold"]], [r["scaffold"] for r in reference if r["scaffold"]]),
        "mean_atoms": float(np.mean([r["atoms"] for r in drawn])),
        "mean_rings": float(np.mean([r["rings"] for r in drawn])),
    }


def frechet(model, generated, reference_statistics):
    """The Fréchet ChemNet distance (Preuer et al. 2018) of a list of SMILES from the reference: the ChemNet activations' means
    and covariances come from fcd_torch, the distance |mu1 - mu2|^2 + tr(S1 + S2 - 2 (S1 S2)^(1/2)) is computed here, as
    fcd_torch computes it, because its call of scipy.linalg.sqrtm passes an argument SciPy 1.18 no longer takes."""
    from scipy import linalg

    g = model.precalc(generated)
    mu1, s1, mu2, s2 = reference_statistics["mu"], reference_statistics["sigma"], g["mu"], g["sigma"]
    root = linalg.sqrtm(s1.dot(s2))
    if not np.isfinite(root).all():
        offset = np.eye(s1.shape[0]) * 1e-6
        root = linalg.sqrtm((s1 + offset).dot(s2 + offset))
    root = np.real(root)
    diff = mu1 - mu2
    return float(diff.dot(diff) + np.trace(s1) + np.trace(s2) - 2 * np.trace(root))


def column(path, name, where=None):
    out = []
    with open(path) as f:
        header = f.readline().rstrip("\n").split("\t")
        at = header.index(name)
        for line in f:
            c = line.rstrip("\n").split("\t")
            if where is None or where(dict(zip(header, c))):
                out.append(c[at])
    return out


def parts(words_path):
    """The identities of a corpus's words by part (the study's split), and their part by identity."""
    by = {}
    with open(words_path) as f:
        for line in f:
            c = line.split("\t", 3)
            if len(c) > 2:
                by[c[0]] = c[1]
    return by


def main():
    results, corpora, words = sys.argv[1], sys.argv[2], sys.argv[3]
    with_fcd = "--fcd" in sys.argv
    fcd = None
    if with_fcd:
        if not hasattr(np, "row_stack"):  # fcd_torch 1.0.7 calls np.row_stack, an alias of np.vstack that NumPy 2 removed
            np.row_stack = np.vstack
        from fcd_torch import FCD

        fcd = FCD(device="cpu", n_jobs=8, batch_size=512)
    pool = Pool(8)
    rng = random.Random(SEED)
    judged, distributions = {}, {}
    for corpus in ["qm9", "zinc250k", "moses"]:
        try:
            summary = json.load(open(f"{results}/samples-{corpus}.json"))
        except (OSError, ValueError):
            continue
        part = parts(f"{words}/{corpus}.words")
        ids = column(f"{corpora}/{corpus}.tsv", "index")
        smiles = column(f"{corpora}/{corpus}.tsv", "smiles")
        train = [s for i, s in zip(ids, smiles) if part.get(i) == "train"]
        test = [s for i, s in zip(ids, smiles) if part.get(i) == "test"]
        rng.shuffle(test)
        reference = [r for r in pool.map(describe, test[: 2 * REFERENCE], chunksize=200) if r]
        again, reference = reference[REFERENCE : 2 * REFERENCE], reference[:REFERENCE]
        known = set(pool.map(canonical, train, chunksize=2000))
        out = {"held_out_compared_with": len(reference), "learned_from": len(train), "grammars": {}}
        # The held-out molecules against other held-out molecules, and molecules learned from against them: what "no distance" reads as.
        out["held_out_against_held_out"] = compare(again, reference) if again else None
        some = [r for r in pool.map(describe, rng.sample(train, min(len(train), REFERENCE)), chunksize=200) if r]
        out["learned_from_against_held_out"] = compare(some, reference)
        if fcd:
            base = fcd.precalc([r["smiles"] for r in reference])
            out["learned_from_against_held_out"]["fcd"] = frechet(fcd, [r["smiles"] for r in some], base)
            if again:
                out["held_out_against_held_out"]["fcd"] = frechet(fcd, [r["smiles"] for r in again], base)
        distributions[corpus] = {
            "held out": {
                "atoms": histogram([r["atoms"] for r in reference], 60),
                "rings": histogram([r["rings"] for r in reference], 10),
                "ring_sizes": histogram([x for r in reference for x in r["ring_sizes"]], 12),
                "logp": [r["logp"] for r in reference[:5000]],
                "qed": [r["qed"] for r in reference[:5000]],
            }
        }
        for name, drawn_by in summary["grammars"].items():  # the grammars the study drew from, each with the file it wrote
            lines = [l.rstrip("\n") for l in open(drawn_by["file"])][1:]
            written = [l for l in lines if l not in ("!", "?")]
            rows = pool.map(describe, written, chunksize=200)
            ok = [r for r in rows if r]
            unique = {r["smiles"] for r in ok}
            first = [r["smiles"] for r in ok[:10000]]
            novel = [s for s in unique if s not in known]
            row = {
                "drawn": len(lines),
                "unfinished": lines.count("?"),
                "no_molecule": lines.count("!"),
                "written": len(written),
                "valid_by_rdkit": len(ok),
                "validity": len(ok) / len(lines),
                "unique": len(unique),
                "uniqueness": len(unique) / max(1, len(ok)),
                "unique_at_10000": len(set(first)) / max(1, len(first)),
                "novel_among_unique": len(novel) / max(1, len(unique)),
                "study": summary["grammars"][name],
            }
            if ok:
                row.update(compare(ok, reference))
                if fcd and len(ok) >= 1000:
                    row["fcd"] = frechet(fcd, [r["smiles"] for r in ok[:10000]], base)
                distributions[corpus][name] = {
                    "atoms": histogram([r["atoms"] for r in ok], 60),
                    "rings": histogram([r["rings"] for r in ok], 10),
                    "ring_sizes": histogram([x for r in ok for x in r["ring_sizes"]], 12),
                    "logp": [r["logp"] for r in ok[:5000]],
                    "qed": [r["qed"] for r in ok[:5000]],
                }
            out["grammars"][name] = row
            print(corpus, name, {k: (round(v, 4) if isinstance(v, float) else v) for k, v in row.items() if k != "study"}, flush=True)
        judged[corpus] = out
        json.dump(judged, open(f"{results}/judged.json", "w"), indent=1)
        json.dump(distributions, open(f"{results}/judged-distributions.json", "w"))


def canonical(smiles):
    m = Chem.MolFromSmiles(smiles)
    return Chem.MolToSmiles(m, isomericSmiles=False) if m else None


if __name__ == "__main__":
    main()
