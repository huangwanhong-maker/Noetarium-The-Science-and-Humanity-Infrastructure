# Molecules as Words of Simplices

*Status: draft (2026-12-03). Activity: research. [ADR 0208](../../../development/decisions/0208-a-grammar-of-molecules-whose-letters-are-simplices.md).*

This note states what the modules `graphs` and `syntax` mean by a molecule and by its word, and summarises the grammar and its variants. The full statements, with proofs and the measurements, are in the paper *Simplicial Stochastic Grammars of Molecules and the Compositional Semantics of Their Derivations* (`docs/reports/2026-12-03-grammar-of-molecules/`, Sections 3, 4 and 10). The general part, words of simplices glued along faces of any labelled graph, is syntaxis's module `stacked` (its decision 0008). The chemistry is this domain's.

## 1. Molecule and Constitution

A molecule is a connected labelled graph. Its vertices are atoms, and an atom's label is `E:v`: the element (with its formal charge, and its isotope when one is stated) and its valence, the sum of its bond orders and its hydrogens. Its edges are bonds of order 1, 2 or 3 in the canonical Kekulé form (`graphs::standard`), so that the way an aromatic ring was written does not change the molecule. Hydrogens are not vertices; they are what the valence leaves. Two descriptions are one *constitution* when their graphs are isomorphic. Stereochemistry is not held by `graphs`.

## 2. Stacked Words

A *stacked word of width $k$* writes the atoms in an order $v_0, v_1, \dots$. Each $v_i$ with $i \ge 1$ is the apex of a cone over a *base* $B_i$, a set of at most $k$ earlier atoms that is a face: a clique of the edges written so far. Each edge from the apex to its base is a bond, labelled by its order, or *virtual* (`~`): the two atoms are not bonded, and the edge records a ring still to close. At width 3 a chain grows by cones over vertices, a ring opens as a fan of triangles about one of its atoms, and a cage needs tetrahedra.

- **Treewidth.** A graph has a stacked word of width $k$ exactly when it is a subgraph of a $k$-tree. The study's reading also asks that the graph stay connected as it is written, and a few cages of treewidth 3 are refused for that reason, each refusal with its reason.
- **Canonical reading.** Atoms are ranked by morphe's canonical labelling, and the word is built greedily from the ranks. Two molecules have the same canonical word exactly when their constitutions are isomorphic.
- **Validity.** A word spells a molecule exactly when no atom carries more than its valence, the bond orders counted as weights.

## 3. Grammar

Written as a grammar of hyperedge replacement (paper, Section 4):

- **Signature.** $\Lambda = (\Lambda_V, \Lambda_E, \mathrm{cap}, \mathrm{wt})$: atom labels, bond labels, capacity by valence, weight by order, and the virtual mark of weight 0.
- **Letters.** $\lambda(\varepsilon_1, \dots, \varepsilon_m)$: an apex label and one edge label per vertex of the face, at least one of them a bond, their weights within the apex's capacity.
- **Nonterminals.** $F^{c}_{\varphi}$: a face of type $\varphi$ (the labels of its vertices and of the edges among them) that already carries $c$ cones, with $c$ cut at $\kappa = 2$; and the start symbol $S$.
- **Productions.** Three schemata. *Root*: $S \to \lambda$. *Glue*: $F^c_\varphi \to a$ adds the apex, keeps the face open as $F^{c\oplus 1}_\varphi$, and opens a face $F^0$ for the apex with every subset of the base of at most $k - 1$ vertices. *Close*: $F^c_\varphi \to \dashv$.
- **Order of growth.** Open faces are kept in a queue, and the continuing hyperedge stays at the front. Derivations in this order correspond one to one to attached words numbered in the order of growth, so a molecule's canonical word is one derivation. Every face is opened by its youngest vertex.
- **Levels of context.** A stochastic grammar reads each step given a context $\gamma_l$:
  - $\gamma_0$, the face (context-free);
  - $\gamma_1$, the production that opened it (parent);
  - $\gamma_2$, the length of the ring a closure would make (span);
  - $\gamma_3$, the valence left at the face's atoms (room);
  - $\gamma_4$, the atoms so far (size).

  Span, room and size are application conditions. By Courcelle's theorem none of them enlarges the language when valences and ring lengths are bounded; they change the law.
- **Valence in the nonterminals.** A budgeted grammar carries each atom's remaining valence in its nonterminals, splitting it exactly among the faces that contain the atom. Its derivations are in bijection with those of the grammar conditioned on room.

## 4. Variants

The paper's Section 10 states three variants, each a change to one part of the grammar:

| Variant | Part changed | What a derivation then carries | Status |
|---|---|---|---|
| oriented, $G^{\pm}$ | letters | a sign at every specified stereogenic element, written by the glue that completes it | reading built and measured |
| orbit, $G^{\mathrm{Aut}}$ | nonterminals | orbits of open faces under the automorphisms of the oriented form so far, with the representative recorded | stated |
| transformation-labelled, $G^{\tau}$ | labels | $(d, \theta, \omega)$ placing each apex against its face's reference atoms, as in a Z-matrix, with ring closure as an application condition | stated |

- **Sign of a centre.** $\operatorname{sgn}\det(p(n_2) - p(n_1),\, p(n_3) - p(n_1),\, p(n_4) - p(n_1))$ for its neighbours in the order of growth, an implicit hydrogen or a lone pair last. That is $+1$ when, seen from $n_1$, the other three turn clockwise.
- **Oriented reading.** The canonical word, together with the least sorted list of (positions, sign) over the numberings that give the word, which is a minimum over the word's automorphisms. Two configurations have equal oriented readings exactly when they are isomorphic, and a reflection reverses every sign before the least list is taken again.
- **On ZINC250k.** The 249,453 oriented words are exactly RDKit's 249,453 configurations. All 1,658 pairs of stereoisomers that shared a constitution word now have two words, and every mirror word found in the collection is held by the enantiomer. A held-out sign costs 0.995 bits given its local labels.

The oriented reading is built in the study (`oriented.py`, on RDKit's reading of the stereochemistry), not yet in `syntax`, since `graphs` does not yet read stereo descriptors.

## 5. References

- Habel, A. (1992), *Hyperedge Replacement: Grammars and Languages*, Lecture Notes in Computer Science 643, Springer.
- Courcelle, B. and Engelfriet, J. (2012), *Graph Structure and Monadic Second-Order Logic*, Cambridge University Press.
- Arnborg, S., Corneil, D. G. and Proskurowski, A. (1987), Complexity of finding embeddings in a k-tree, *SIAM Journal on Algebraic and Discrete Methods* 8, 277–284.
- Mislow, K. and Raban, M. (1967), Stereoisomeric relationships of groups in molecules, *Topics in Stereochemistry* 1, 1–38.
- Knuth, D. E. (1968), Semantics of context-free languages, *Mathematical Systems Theory* 2, 127–145.
