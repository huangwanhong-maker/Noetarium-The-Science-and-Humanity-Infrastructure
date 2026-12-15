"""Oriented words: the canonical stacked word of a constitution with a sign at every stereogenic element (paper, Section 9.1).

The canonical word fixes an order of growth on the atoms. A tetrahedral stereocentre gets the sign of the tuple of its
neighbours in that order (an implicit hydrogen last) against the configuration: +1 if the tuple has the configuration's
orientation, -1 otherwise. A stereogenic double bond a=b gets +1 if the first neighbour of a and the first neighbour of b
in the order of growth (b and a left out) are cis, -1 if trans. Since a constitution with automorphisms has several
numberings that give its canonical word, the oriented word takes, of the signs under every one of them, the least list:

    oriented word = (canonical word, min over isomorphisms word -> molecule of the sorted list of (positions, sign)).

Equal oriented words are then equal configurations (two configurations whose least lists agree have numberings, one each,
under which every specified element has the same sign, and the composite of the two is an isomorphism that keeps every
orientation), and reflection acts by reversing every sign before the least list is taken again.

This module computes it from RDKit's reading of the configuration and the map from the word's vertices to the input's atoms
that `study map` writes. RDKit is used for the stereochemistry alone; the constitution is the word's.
"""

from itertools import permutations

from rdkit import Chem


def _parity(seq, ref):
    """+1 if seq is an even permutation of ref, -1 if odd (both lists of the same distinct items)."""
    perm = [ref.index(x) for x in seq]
    sign, seen = 1, [False] * len(perm)
    for i in range(len(perm)):
        if seen[i]:
            continue
        j, length = i, 0
        while not seen[j]:
            seen[j] = True
            j = perm[j]
            length += 1
        if length % 2 == 0:
            sign = -sign
    return sign


HYDROGEN = -1  # stands for an implicit hydrogen in a list of neighbours


def tag_order(atom):
    """The neighbours in the order RDKit's chiral tag refers to: the order of the atom's bonds, an implicit hydrogen
    or a lone pair, last. Both placements are invariant under rewriting the SMILES (they differ by one global sign); the one
    taken here is the one under which +1 means sgn det(p2 - p1, p3 - p1, p4 - p1) > 0 for the neighbours' positions in the
    order of growth, as checked against embedded geometries (results/oriented-words-zinc.json, "geometry")."""
    nbrs = [b.GetOtherAtomIdx(atom.GetIdx()) for b in atom.GetBonds()]
    if len(nbrs) == 3 and atom.GetTotalNumHs() <= 1:  # an implicit hydrogen, or a lone pair (a sulfoxide's sulfur)
        nbrs = nbrs + [HYDROGEN] if IMPLICIT_H_LAST else [HYDROGEN] + nbrs
    return nbrs


IMPLICIT_H_LAST = True


def tetrahedral_sign(atom, order):
    """The sign of a tetrahedral centre against the tuple of its neighbours in the order of growth `order` (atom ->
    position), an implicit hydrogen last. CW and CCW are RDKit's: looking from the first neighbour of tag_order, the rest
    turn clockwise or anticlockwise."""
    ref = tag_order(atom)
    if len(ref) != 4:
        return None
    grown = sorted([n for n in ref if n != HYDROGEN], key=lambda n: order[n]) + ([HYDROGEN] if HYDROGEN in ref else [])
    p = _parity(grown, ref)
    tag = atom.GetChiralTag()
    if tag == Chem.ChiralType.CHI_TETRAHEDRAL_CW:
        return p
    if tag == Chem.ChiralType.CHI_TETRAHEDRAL_CCW:
        return -p
    return None


def double_bond_sign(bond, order):
    """+1 if the first neighbours of the two ends in the order of growth are cis, -1 if trans; None if not stereogenic."""
    st = bond.GetStereo()
    if st not in (Chem.BondStereo.STEREOE, Chem.BondStereo.STEREOZ, Chem.BondStereo.STEREOCIS, Chem.BondStereo.STEREOTRANS):
        return None
    a, b = bond.GetBeginAtom(), bond.GetEndAtom()
    sa, sb = list(bond.GetStereoAtoms())
    cis = st in (Chem.BondStereo.STEREOZ, Chem.BondStereo.STEREOCIS)
    na = [n.GetIdx() for n in a.GetNeighbors() if n.GetIdx() != b.GetIdx()]
    nb = [n.GetIdx() for n in b.GetNeighbors() if n.GetIdx() != a.GetIdx()]
    ra, rb = min(na, key=lambda n: order[n]), min(nb, key=lambda n: order[n])
    if ra != sa:
        cis = not cis
    if rb != sb:
        cis = not cis
    return 1 if cis else -1


def elements(mol):
    """The stereogenic elements RDKit finds specified: tetrahedral centres and double bonds."""
    centres = [a.GetIdx() for a in mol.GetAtoms()
               if a.GetChiralTag() in (Chem.ChiralType.CHI_TETRAHEDRAL_CW, Chem.ChiralType.CHI_TETRAHEDRAL_CCW)]
    bonds = [b.GetIdx() for b in mol.GetBonds()
             if b.GetBondType() == Chem.BondType.DOUBLE and b.GetStereo() in
             (Chem.BondStereo.STEREOE, Chem.BondStereo.STEREOZ, Chem.BondStereo.STEREOCIS, Chem.BondStereo.STEREOTRANS)]
    return centres, bonds


def automorphisms(mol, limit=20000):
    """The automorphisms of the constitution: self-matches that keep element, charge, isotope and hydrogens, with bond
    types as RDKit reads them (aromatic bonds as aromatic, so that a Kekule form does not break a ring's symmetry)."""
    plain = Chem.Mol(mol)
    for a in plain.GetAtoms():
        a.SetChiralTag(Chem.ChiralType.CHI_UNSPECIFIED)
    for b in plain.GetBonds():
        b.SetStereo(Chem.BondStereo.STEREONONE)
    out = []
    for m in plain.GetSubstructMatches(plain, uniquify=False, useChirality=False, maxMatches=limit):
        ok = all(plain.GetAtomWithIdx(i).GetFormalCharge() == plain.GetAtomWithIdx(j).GetFormalCharge()
                 and plain.GetAtomWithIdx(i).GetTotalNumHs() == plain.GetAtomWithIdx(j).GetTotalNumHs()
                 and plain.GetAtomWithIdx(i).GetIsotope() == plain.GetAtomWithIdx(j).GetIsotope()
                 for i, j in enumerate(m))
        if ok:
            out.append(m)
    return out


def signs_under(mol, iso, centres, bonds):
    """The sorted list of (positions, sign) of the specified elements under one isomorphism, given as position -> atom."""
    order = {atom: pos for pos, atom in enumerate(iso)}
    out = []
    for c in centres:
        s = tetrahedral_sign(mol.GetAtomWithIdx(c), order)
        if s is not None:
            out.append(((order[c],), s))
    for k in bonds:
        b = mol.GetBondWithIdx(k)
        s = double_bond_sign(b, order)
        if s is not None:
            out.append((tuple(sorted((order[b.GetBeginAtomIdx()], order[b.GetEndAtomIdx()]))), s))
    return tuple(sorted(out))


def oriented(mol, atom_of_vertex):
    """The least list of signs over every isomorphism from the word to the molecule, and the number of isomorphisms."""
    centres, bonds = elements(mol)
    if not centres and not bonds:
        return (), 1
    base = list(atom_of_vertex)  # position -> atom
    best, count = None, 0
    for auto in automorphisms(mol):
        iso = [auto[a] for a in base]
        s = signs_under(mol, iso, centres, bonds)
        count += 1
        if best is None or s < best:
            best = s
    return best, count


def written(signs):
    """An oriented word's signs as text: centres as i+ / i-, double bonds as i=j+ / i=j-."""
    return " ".join(("=".join(str(p) for p in pos)) + ("+" if s > 0 else "-") for pos, s in signs)


def reflected(mol):
    """The mirror image: every tetrahedral tag reversed (double bonds are unchanged by reflection)."""
    m = Chem.Mol(mol)
    for a in m.GetAtoms():
        t = a.GetChiralTag()
        if t == Chem.ChiralType.CHI_TETRAHEDRAL_CW:
            a.SetChiralTag(Chem.ChiralType.CHI_TETRAHEDRAL_CCW)
        elif t == Chem.ChiralType.CHI_TETRAHEDRAL_CCW:
            a.SetChiralTag(Chem.ChiralType.CHI_TETRAHEDRAL_CW)
    return m
