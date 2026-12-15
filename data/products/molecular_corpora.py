"""Corpora of molecules for the molecular-science domain's grammar (ADR 0208): QM9, ZINC250k and MOSES, each as one table of
SMILES with what its source gives beside them.

QM9 (Ramakrishnan, Dral, Rupp and von Lilienfeld 2014, Sci. Data 1, 140022, doi:10.1038/sdata.2014.22; the figshare collection
doi:10.6084/m9.figshare.c.978904, CC0): 133,885 molecules of at most nine atoms of C, N, O and F from GDB-17, each with its
geometry and fifteen properties at B3LYP/6-31G(2df,p). Read from the archive of XYZ files: the atoms as listed (so a formula that
no reading of SMILES made), the properties, the two SMILES (GDB-9's, and the one Open Babel read from the relaxed geometry). The
atomisation energy at 0 K is U0 less the atoms' reference energies (atomref.txt, the same collection), in kJ/mol
(1 Eh = 2625.4996394799 kJ/mol, CODATA 2018). The 3,054 molecules that failed the collection's consistency check
(uncharacterized.txt) are kept and marked.

ZINC250k (Gómez-Bombarelli et al. 2018, ACS Cent. Sci. 4, 268–276, doi:10.1021/acscentsci.7b00572): 249,455 drug-like molecules
drawn from ZINC (Irwin et al. 2012, J. Chem. Inf. Model. 52, 1757–1768), with logP, QED and a synthetic accessibility score, as the
authors' repository keeps them (github.com/aspuru-guzik-group/chemical_vae, Apache-2.0).

MOSES (Polykovskiy et al. 2020, Front. Pharmacol. 11, 565644, doi:10.3389/fphar.2020.565644): 1,936,962 molecules filtered from
ZINC's clean leads, without stereochemistry, in the benchmark's own three parts (train, test, and a test of scaffolds the
training part does not hold), from the benchmark's repository (github.com/molecularsets/moses, MIT).

All three are fetched into the cache and never committed.

    python data/products/molecular_corpora.py

writes data/cache/products/molecular-corpora/qm9.tsv
    index  smiles  smiles_relaxed  formula  characterised  atoms  u0_hartree  atomisation_kj_mol  zpve_hartree  mu_debye
    alpha_bohr3  homo_hartree  lumo_hartree  gap_hartree  cv_cal_mol_k
and zinc250k.tsv
    index  smiles  logp  qed  sas
and moses.tsv
    index  smiles  split
and corpora.json, with each source's digest and the date retrieved.
"""

from __future__ import annotations

import csv
import datetime as dt
import hashlib
import json
import sys
import tarfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "acquisition"))
sys.path.insert(0, str(HERE))
from fetch import download  # noqa: E402
from product_index import OUT as PRODUCTS, register  # noqa: E402

CACHE = HERE.parent / "cache"
HARTREE_KJ_MOL = 2625.4996394799
QM9 = {
    "dsgdb9nsd.xyz.tar.bz2": "https://ndownloader.figshare.com/files/3195389",
    "atomref.txt": "https://ndownloader.figshare.com/files/3195395",
    "uncharacterized.txt": "https://ndownloader.figshare.com/files/3195404",
}
ZINC = {
    "250k_rndm_zinc_drugs_clean_3.csv":
        "https://raw.githubusercontent.com/aspuru-guzik-group/chemical_vae/master/models/zinc_properties/250k_rndm_zinc_drugs_clean_3.csv",
}
MOSES = {
    "dataset_v1.csv": "https://media.githubusercontent.com/media/molecularsets/moses/master/data/dataset_v1.csv",
}
MOSES_CREDIT = ("Polykovskiy et al. (2020), Molecular Sets (MOSES): a benchmarking platform for molecular generation models, "
                "Front. Pharmacol. 11, 565644 (github.com/molecularsets/moses, MIT); molecules from ZINC")
QM9_CREDIT = ("Ramakrishnan, Dral, Rupp and von Lilienfeld (2014), Quantum chemistry structures and properties of 134 kilo molecules, "
              "Sci. Data 1, 140022; figshare doi:10.6084/m9.figshare.c.978904 (CC0)")
ZINC_CREDIT = ("Gómez-Bombarelli et al. (2018), ACS Cent. Sci. 4, 268–276 (github.com/aspuru-guzik-group/chemical_vae, Apache-2.0); "
               "molecules from ZINC, Irwin et al. (2012), J. Chem. Inf. Model. 52, 1757–1768")


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def fetch(folder: Path, files: dict) -> dict:
    folder.mkdir(parents=True, exist_ok=True)
    digests = {}
    for name, url in files.items():
        path = folder / name
        if not path.exists() or path.stat().st_size == 0:
            download(url, path, timeout=600, attempts=3)
        digests[name] = {"url": url, "sha256": sha256(path), "bytes": path.stat().st_size}
    return digests


def number(text: str) -> float:
    """QM9 writes some numbers as 1.2*^-5."""
    return float(text.replace("*^", "e"))


def hill(counts: dict) -> str:
    order = (["C", "H"] if "C" in counts else []) + sorted(k for k in counts if k not in ("C", "H") or "C" not in counts)
    return "".join(k + (str(counts[k]) if counts[k] > 1 else "") for k in order if k in counts)


def qm9(folder: Path, out: Path) -> dict:
    reference = {}
    for line in (folder / "atomref.txt").read_text(encoding="utf-8").splitlines():
        parts = line.split()
        if len(parts) == 7 and parts[0] in ("H", "C", "N", "O", "F"):
            reference[parts[0]] = float(parts[2])  # U at 0 K, hartree
    failed = set()
    for line in (folder / "uncharacterized.txt").read_text(encoding="utf-8").splitlines():
        parts = line.split()
        if len(parts) >= 5 and parts[0].isdigit():
            failed.add(int(parts[0]))
    rows = []
    with tarfile.open(folder / "dsgdb9nsd.xyz.tar.bz2", "r:bz2") as archive:
        for member in archive:
            if not member.isfile():
                continue
            lines = archive.extractfile(member).read().decode("utf-8").splitlines()
            n = int(lines[0])
            p = lines[1].split()
            index = int(p[1])
            values = [number(x) for x in p[2:]]  # A B C mu alpha homo lumo gap r2 zpve U0 U H G Cv
            counts = {}
            for line in lines[2:2 + n]:
                element = line.split()[0]
                counts[element] = counts.get(element, 0) + 1
            smiles = lines[3 + n].split()
            u0 = values[10]
            atomisation = (u0 - sum(reference[e] * k for e, k in counts.items())) * HARTREE_KJ_MOL
            rows.append((index, smiles[0], smiles[1], hill(counts), 0 if index in failed else 1, n, u0, atomisation, values[9], values[3],
                         values[4], values[5], values[6], values[7], values[14]))
    rows.sort()
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("index\tsmiles\tsmiles_relaxed\tformula\tcharacterised\tatoms\tu0_hartree\tatomisation_kj_mol\tzpve_hartree\tmu_debye\t"
                "alpha_bohr3\thomo_hartree\tlumo_hartree\tgap_hartree\tcv_cal_mol_k\n")
        for r in rows:
            f.write("\t".join(str(x) if not isinstance(x, float) else repr(x) for x in r) + "\n")
    return {"molecules": len(rows), "characterised": sum(r[4] for r in rows)}


def zinc(folder: Path, out: Path) -> dict:
    count = 0
    with open(folder / "250k_rndm_zinc_drugs_clean_3.csv", encoding="utf-8", newline="") as source, \
            open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("index\tsmiles\tlogp\tqed\tsas\n")
        for row in csv.DictReader(source):
            count += 1
            f.write(f"{count}\t{row['smiles'].strip()}\t{row['logP']}\t{row['qed']}\t{row['SAS']}\n")
    return {"molecules": count}


def moses(folder: Path, out: Path) -> dict:
    counts = {}
    with open(folder / "dataset_v1.csv", encoding="utf-8", newline="") as source, open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("index\tsmiles\tsplit\n")
        for k, row in enumerate(csv.DictReader(source), 1):
            counts[row["SPLIT"]] = counts.get(row["SPLIT"], 0) + 1
            f.write(f"{k}\t{row['SMILES'].strip()}\t{row['SPLIT']}\n")
    return {"molecules": sum(counts.values()), "parts": counts}


def main() -> int:
    out = PRODUCTS / "molecular-corpora"
    out.mkdir(parents=True, exist_ok=True)
    record = {"schema": "noetarium.molecular-corpora/1", "retrieved": dt.date.today().isoformat(), "corpora": {}}
    sources = fetch(CACHE / "qm9", QM9)
    record["corpora"]["qm9"] = {"file": "qm9.tsv", "credit": QM9_CREDIT, "licence": "CC0", "sources": sources, **qm9(CACHE / "qm9", out / "qm9.tsv")}
    sources = fetch(CACHE / "zinc250k", ZINC)
    record["corpora"]["zinc250k"] = {"file": "zinc250k.tsv", "credit": ZINC_CREDIT, "licence": "Apache-2.0 (the repository's)", "sources": sources,
                                     **zinc(CACHE / "zinc250k", out / "zinc250k.tsv")}
    sources = fetch(CACHE / "moses", MOSES)
    record["corpora"]["moses"] = {"file": "moses.tsv", "credit": MOSES_CREDIT, "licence": "MIT (the repository's)", "sources": sources,
                                  **moses(CACHE / "moses", out / "moses.tsv")}
    (out / "corpora.json").write_text(json.dumps(record, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    register("molecular-corpora", {"name": "qm9", "title": "QM9: 134 thousand small organic molecules with computed properties",
                                   "file": "molecular-corpora/qm9.tsv", "credit": QM9_CREDIT})
    register("molecular-corpora", {"name": "zinc250k", "title": "ZINC250k: 250 thousand drug-like molecules",
                                   "file": "molecular-corpora/zinc250k.tsv", "credit": ZINC_CREDIT})
    register("molecular-corpora", {"name": "moses", "title": "MOSES: 1.9 million lead-like molecules in the benchmark's three parts",
                                   "file": "molecular-corpora/moses.tsv", "credit": MOSES_CREDIT})
    for name, c in record["corpora"].items():
        print(f"{c['file']}: {c['molecules']} molecules" + (f", {c['characterised']} characterised" if "characterised" in c else ""))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
