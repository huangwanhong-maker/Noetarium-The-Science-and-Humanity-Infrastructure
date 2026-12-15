"""Reference values for the molecular-science domain's graphs, from RDKit.

    python make_fixtures.py <data/cache/products/molecular-corpora> > rdkit.tsv

For a hand list of molecules and 600 drawn from each of QM9 and ZINC250k (seed 20261203), writes one line a molecule:

    smiles  formula  heavy_atoms  bonds  hydrogens  class  variant  variant  variant

formula is RDKit's (Hill's order, the charge after it); heavy_atoms, bonds and hydrogens count the atoms that are not hydrogen, the
bonds between them and the hydrogens they carry; class numbers RDKit's canonical SMILES without stereochemistry, so that two lines
share a class exactly when RDKit holds them to be one constitution; the variants are the same molecule written otherwise (atoms in
a random order, the second and third in a Kekulé form). RDKit rewrites a nitrogen of valence five (CN(=O)=O) as its
charge-separated form, which the domain does not, so the hand list writes such groups charge-separated. Made with RDKit 2026.09.3.
"""

import csv
import random
import sys
from pathlib import Path

from rdkit import Chem, RDLogger
from rdkit.Chem.rdMolDescriptors import CalcMolFormula

RDLogger.DisableLog("rdApp.*")

HAND = """C CC C=C C#C CO C=O O N [NH4+] [OH-] C#N [C-]#[O+] CC(=O)O CC(=O)[O-] C[N+](=O)[O-] c1ccccc1 C1=CC=CC=C1
Cc1ccccc1C CC1=C(C)C=CC=C1 CC1=CC=CC=C1C Cc1cccc(C)c1 Cc1ccc(C)cc1 c1ccncc1 c1cc[nH]c1 c1ccoc1 c1ccsc1 c1cnc[nH]1 c1ncc[nH]1
c1ccc2ccccc2c1 c1ccc2cc3ccccc3cc2c1 c1ccc2c(c1)ccc1ccccc12 c1cc2cccc3ccc4cccc1c4c32 c1ccc2cccc-2cc1 c1ccc2[nH]ccc2c1 Cn1cnc2c1c(=O)n(C)c(=O)n2C
O=c1cc[nH]cc1 O=C1C=CC(=O)C=C1 c1ccc(cc1)-c1ccccc1 c1ccccc1c1ccccc1 c1ccc2c(c1)-c1ccccc1-2 c1ccc2c(c1)Cc1ccccc1-2 C1=CC=CC=CC=C1 C1=CC=C1
C1CC1 C1CCC1 C1CCCCC1 C1CC2CCC1C2 C1C2CC3CC1CC(C2)C3 C12C3C4C1C5C2C3C45 C1CC2CCC1CC2 C1=CCCC=C1 C1=CCC=CC1 C1=CCCCC1 c1cc[n+](C)cc1 c1cc[nH+]cc1
[O-][n+]1ccccc1 CS(=O)(=O)C CS(C)=O OP(=O)(O)O OS(=O)(=O)O FC(F)(F)c1ccccc1 Clc1ccccc1Br Ic1ccccc1 [13CH4] [2H]O[2H] [H]C([H])([H])[H]
[H][H] [Na+].[Cl-] CCO.O C[C@H](N)C(=O)O C[C@@H](N)C(=O)O F/C=C/F F/C=C\\F N[C@@H](Cc1c[nH]c2ccccc12)C(=O)O CC(C)Cc1ccc(cc1)C(C)C(=O)O
CC(=O)Oc1ccccc1C(=O)O CN1C=NC2=C1C(=O)N(C(=O)N2C)C c1ccc2c(c1)[nH]c1ccccc12 c1ccc2c(c1)oc1ccccc12 c1ccc2ncccc2c1 c1ccc2cnccc2c1 c1cnc2ncccc2c1
c1cc2ccc3cccc4ccc(c1)c2c34 C1=CC2=CC=CC2=C1 c1ccc2occc2c1 c1ccc2sccc2c1 c1nc2ccccc2s1 c1cn2ccccc2n1 c1ccn2cccc2c1 [cH-]1cccc1 c1ccc[cH+]cc1
c1ccc2cc3cc4ccccc4cc3cc2c1 c1cc2cc3ccc(cc4ccc(cc5ccc(cc1n2)[nH]5)n4)[nH]3 Oc1ccccc1 O=C1CCCCC1 OC1=CCCCC1 N#Cc1ccccc1 [N-]=[N+]=Nc1ccccc1
C1CCC2(CC1)CCCCC2 C1CC12CC2 C1C2CC1C2 C(C1)C2CC1CC2 CC12CCC(CC1)C2(C)C CC1(C)C2CCC1(C)C(=O)C2 c1ccc2c(c1)C1c3ccccc3C2c2ccccc12""".split()


def record(mol, classes, rng):
    plain = Chem.Mol(mol)
    Chem.RemoveStereochemistry(plain)
    for a in plain.GetAtoms():
        a.SetIsotope(a.GetIsotope())
    canonical = Chem.MolToSmiles(plain, isomericSmiles=True)  # isotopes kept, stereo removed
    heavy = [a for a in mol.GetAtoms() if a.GetAtomicNum() != 1 or all(n.GetAtomicNum() == 1 for n in a.GetNeighbors()) or a.GetIsotope() or a.GetFormalCharge()]
    ids = {a.GetIdx() for a in heavy}
    bonds = sum(1 for b in mol.GetBonds() if b.GetBeginAtomIdx() in ids and b.GetEndAtomIdx() in ids)
    hydrogens = sum(a.GetTotalNumHs(includeNeighbors=True) for a in heavy)
    variants = []
    for k in range(3):
        order = list(range(plain.GetNumAtoms()))
        rng.shuffle(order)
        shuffled = Chem.RenumberAtoms(plain, order)
        if k:
            Chem.Kekulize(shuffled, clearAromaticFlags=True)
        variants.append(Chem.MolToSmiles(shuffled, canonical=False, kekuleSmiles=bool(k), isomericSmiles=True))
    return [CalcMolFormula(mol), len(heavy), bonds, hydrogens, classes.setdefault(canonical, len(classes)), *variants]


def main():
    corpora = Path(sys.argv[1])
    rng = random.Random(20261203)
    smiles = list(HAND)
    for name in ("qm9.tsv", "zinc250k.tsv"):
        with open(corpora / name, encoding="utf-8") as f:
            rows = [r["smiles"] for r in csv.DictReader(f, delimiter="\t")]
        smiles += rng.sample(rows, 600)
    classes = {}
    print("smiles\tformula\theavy_atoms\tbonds\thydrogens\tclass\tvariant\tvariant\tvariant")
    for s in smiles:
        mol = Chem.MolFromSmiles(s)
        if mol is None:
            continue
        print("\t".join([s] + [str(x) for x in record(mol, classes, rng)]))


if __name__ == "__main__":
    main()
