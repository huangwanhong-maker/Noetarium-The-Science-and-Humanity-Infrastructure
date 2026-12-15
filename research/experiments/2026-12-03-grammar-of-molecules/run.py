"""Runs the whole study of the grammar of molecules, from the corpora to the results kept in results/.

    python run.py [--build <dir>] [--python <python with RDKit>] [--skip-read] [--fcd]

Steps (each writes into results/ or the data cache; see README.md for what each result is):
  0. the corpora (QM9, ZINC250k, MOSES), by data/products/molecular_corpora.py, if they are not in the cache;
  1. `study read`: every molecule read as its canonical stacked word, into data/cache/products/molecular-grammar/<corpus>.words;
  2. `study census`: what the readings hold (treewidths, letters, simplices, the residue);
  3. `study ladder`: the grammars of every rung learned from each corpus's training part and priced on every corpus's held-out part,
     and MOSES's learning curve;
  4. `study sample`: 30,000 words drawn from each grammar; `judge_samples.py`: the molecules they spell, judged by RDKit;
  5. `study semantics`: properties of QM9 read additively, rung by rung, with the molecules made of the same parts compared;
     `study semantics --only classes`: the classes of molecules with equal parts at each rung, with no model;
     `identical_words.py`: the molecules of QM9 and of ZINC250k whose canonical words are equal, and how RDKit tells them apart;
  6. `study grammar`: the context-free grammar learned from each corpus's training part, as its productions with their relative
     frequencies (grammar-<corpus>.tsv); `study derive`: the canonical derivations of a few molecules, event by event;
  7. `study map` and `oriented_words.py`: ZINC250k's words with a sign at every stereogenic element (oriented words), held to
     RDKit's configurations, to reflection, to rewritten SMILES and to embedded geometry;
  8. `figures.py`: the figures.

The study is deterministic: the split is by each molecule's key, the draws by a seed. It needs CMake, Ninja and a C++20 compiler;
steps 0, 4, 5 and 7 need Python with RDKit (and, for --fcd, fcd_torch). About 40 minutes on eight cores, most of it MOSES.
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
CACHE = ROOT / "data" / "cache" / "products"
CORPORA = CACHE / "molecular-corpora"
WORDS = CACHE / "molecular-grammar"
RESULTS = HERE / "results"
SEED = "20261203"


def run(command, stdout=None, stderr=None):
    print("$", " ".join(str(c) for c in command), flush=True)
    out = open(stdout, "w") if stdout else None
    err = open(stderr, "w") if stderr else None
    try:
        subprocess.run([str(c) for c in command], check=True, stdout=out, stderr=err, cwd=ROOT)
    finally:
        for f in (out, err):
            if f:
                f.close()


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--build", default=os.path.expanduser("~/.cache/science-build/grammar-of-molecules"))
    p.add_argument("--python", default=sys.executable)
    p.add_argument("--skip-read", action="store_true", help="keep the readings already in the cache")
    p.add_argument("--fcd", action="store_true", help="also the Fréchet ChemNet distance (needs fcd_torch)")
    a = p.parse_args()
    RESULTS.mkdir(exist_ok=True), WORDS.mkdir(parents=True, exist_ok=True)

    if not all((CORPORA / f"{c}.tsv").is_file() for c in ("qm9", "zinc250k", "moses")):
        run([a.python, ROOT / "data" / "products" / "molecular_corpora.py"])
    run(["cmake", "-S", HERE, "-B", a.build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release"])
    run(["ninja", "-C", a.build, "study"])
    study = Path(a.build) / "study"
    words = {c: WORDS / f"{c}.words" for c in ("qm9", "zinc250k", "moses")}

    if not a.skip_read or not all(w.is_file() for w in words.values()):
        # QM9 and ZINC250k are split here by key (a tenth held out); MOSES keeps its own split.
        run([study, "read", CORPORA / "qm9.tsv", "smiles", "-", words["qm9"]], stderr=RESULTS / "read-qm9.log")
        run([study, "read", CORPORA / "zinc250k.tsv", "smiles", "-", words["zinc250k"]], stderr=RESULTS / "read-zinc250k.log")
        run([study, "read", CORPORA / "moses.tsv", "smiles", "split", words["moses"]], stderr=RESULTS / "read-moses.log")
    run([study, "census", *words.values()], stdout=RESULTS / "census.json")

    tests = []
    for name, source in (("qm9", f"{words['qm9']}:test"), ("zinc250k", f"{words['zinc250k']}:test"), ("moses", f"{words['moses']}:test"),
                         ("moses-scaffolds", f"{words['moses']}:test_scaffolds")):
        tests += ["--test", f"{name}={source}"]
    for c in words:
        run([study, "ladder", "--train", f"{words[c]}:train", *tests], stdout=RESULTS / f"ladder-{c}.json", stderr=RESULTS / f"ladder-{c}.log")
    for n in ("1000", "10000", "100000"):
        run([study, "ladder", "--train", f"{words['moses']}:train", "--limit", n, "--test", f"moses={words['moses']}:test"],
            stdout=RESULTS / f"ladder-moses-{n}.json", stderr=RESULTS / f"ladder-moses-{n}.log")

    for c in words:
        run([study, "sample", "--train", f"{words[c]}:train", "--n", "30000", "--seed", SEED, "--out", RESULTS / f"samples-{c}"],
            stdout=RESULTS / f"samples-{c}.json", stderr=RESULTS / f"samples-{c}.log")
    run([a.python, HERE / "judge_samples.py", RESULTS, CORPORA, WORDS, *(["--fcd"] if a.fcd else [])], stdout=RESULTS / "judged.log")

    run([study, "semantics", "--words", words["qm9"], "--table", CORPORA / "qm9.tsv", "--foreign", f"{words['zinc250k']}:train", "--export",
         RESULTS / "semantics"], stdout=RESULTS / "semantics.json", stderr=RESULTS / "semantics.log")
    run([study, "semantics", "--words", words["qm9"], "--table", CORPORA / "qm9.tsv", "--only", "classes"],
        stdout=RESULTS / "classes.json", stderr=RESULTS / "classes.log")
    run([a.python, HERE / "identical_words.py", words["qm9"], CORPORA / "qm9.tsv", RESULTS / "identical-words.json"])
    run([a.python, HERE / "identical_words.py", words["zinc250k"], CORPORA / "zinc250k.tsv", RESULTS / "identical-words-zinc.json", "smiles"])
    for c in ("qm9", "zinc250k", "moses"):
        run([study, "grammar", "--train", f"{words[c]}:train", "--out", RESULTS / f"grammar-{c}.tsv"], stdout=RESULTS / f"grammar-{c}.json")
    run([study, "derive", "CCO", "c1ccccc1", "c1ccc2ccccc2c1", "OCC(O)CO", "OCC(O)COP(=O)(O)O", "C1C2CC3CC1CC(C2)C3",
         "N[C@@H](C)C(=O)O", "N[C@H](C)C(=O)O"], stdout=RESULTS / "derivations.json")
    zinc_map = WORDS / "zinc250k.map.tsv"
    run([study, "map", CORPORA / "zinc250k.tsv", "smiles", zinc_map], stderr=RESULTS / "map-zinc250k.log")
    run([a.python, HERE / "oriented_words.py", zinc_map, words["zinc250k"], study, RESULTS / "oriented-words-zinc.json"],
        stdout=RESULTS / "oriented-words-zinc.log")
    run([a.python, HERE / "figures.py"])


if __name__ == "__main__":
    main()
