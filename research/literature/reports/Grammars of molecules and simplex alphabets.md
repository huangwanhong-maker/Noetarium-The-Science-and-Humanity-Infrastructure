# Grammars of Molecules and Simplex Alphabets: A Survey of Prior Work and an Assessment of Novelty

*A survey of the literature that bears on one idea: a molecule read as a stacked simplicial complex of width at most three (a word of labelled simplices glued along faces, with virtual edges for pending ring closures), a probabilistic context-free grammar on such words, a context-sensitive refinement that reads remaining valence, ring length and the parent simplex, a remark from Courcelle's theorem on what the refinement can and cannot add, an evaluation in held-out bits per molecule, and a semantics by additive homomorphisms and Fisher scores. The survey covers grammars for molecules, tree decompositions and junction trees of molecules, simplicial and cell-complex views, probabilistic graph grammars with their induction by compression and evaluation in bits, Courcelle's theorem in chemistry, and additive and geometric semantics. It states what is known, what is partly known and what appears new, names the closest prior works, lists the numbers a paper would have to be compared with, and records what was looked for and not found.*

Status: `draft` (a survey for design, 2026-12-03). Activity: research.

## 0. Scope, Method and Markers

### 0.1 The Idea Assessed

The idea has six parts, numbered here as they are numbered in the claim table of §8.

1. **The representation.** A molecule is a labelled graph (atoms with element, charge and valence state; bonds of order 1, 2 or 3; implicit hydrogens). It is read as a stacked simplicial complex: atoms are added one at a time, each new atom the apex of a cone over a face (a clique of one, two or three atoms) of the complex built so far. A cone over a vertex is a 1-simplex (a bond), over an edge a 2-simplex, over a triangle a 3-simplex. Edges are real bonds, with their order, or virtual (fill edges, which stand for ring closures still pending). The object is a tree decomposition of width at most 3 written as a word of simplices glued along faces, that is, a partial 3-tree with its chordal completion. It is made canonical by a canonical labelling and a minimum-degree elimination order in which every eliminated atom keeps a real bond to an atom that remains.
2. **The context-free model.** A probabilistic context-free grammar on these words: a nonterminal is the labelled face that is coned over, a production is the labelled simplex glued on it. It is a multitype branching process, and a hyperedge replacement grammar of bounded rank.
3. **The context-sensitive model.** Rule probabilities and application conditions read state beyond the face: the remaining valence of the face's atoms (so that every derivation is valence-valid), the length of the ring that a closure would make, and the parent simplex.
4. **The formal remark.** By Courcelle's theorem, the intersection of a hyperedge replacement language with a set definable in monadic second-order logic is again a hyperedge replacement language. Valence validity and bounded ring size are therefore context-free at bounded treewidth, though not for SMILES strings. The gain of the context-sensitive model lies in the probability law on canonical derivations (bits per molecule, validity), not in weak generative capacity.
5. **The evaluation.** Held-out code length in bits per molecule along a ladder (the grammar alone, with the parent, with ring length, with valence); the coverage of held-out molecules by the learned rules; validity, uniqueness and novelty; the criticality of the branching process (its Perron root); on QM9 and possibly sets like ZINC.
6. **The planned semantics.** A homomorphism from derivations to (ℝ, +), group additivity after Benson, with the residual as a measure of how context-sensitive a property is; and an embedding of molecules by the Fisher score of the grammar, compared with hyperbolic embeddings of derivation trees.

### 0.2 Method

The search was made on 2026-12-02 and 2026-12-03 with web search, page fetches, the arXiv listing interface and Crossref's bibliographic interface. Every reference listed below was confirmed at one of three levels, and the level is stated with the marker:

- **[V, text]**: the full text (PDF or HTML) was opened and the statements attributed to it were read there;
- **[V, page]**: the abstract page or proceedings page (arXiv, PMLR, the ACL Anthology, J-STAGE, a conference's own site) was opened and confirms title, authors, year and venue;
- **[V, record]**: the Crossref record of the DOI was retrieved and confirms title, authors, year, venue and pages; the full text was not read, and the one-line description rests on the title, the abstract where one was shown, and general knowledge of the work;
- **[U]**: found in a search result but not confirmed on any page that could be opened.

Where a number comes from a search snippet and not from a page that was opened, the text says so. Statements of textbook mathematics that are given from memory are marked "(from memory)". Arguments that are this report's own, and not taken from a source, are marked "(this report's analysis)".

**Pages that could not be opened.** OpenReview's pages (a browser check), Springer's full texts (a redirect to its identity provider) and preprints.org (blocked). Their content was reached, where possible, through arXiv, the conference sites and Crossref.

## 1. Synthesis

### 1.1 What Exists

Every ingredient of the idea has a precedent, and several ingredients have been combined before.

- **The mathematics is classical.** Graphs built by coning new vertices over cliques of bounded size are the partial k-trees; the stacking order is a perfect elimination order of a chordal completion read backwards, and the virtual edges are its fill edges (Rose 1970; Arnborg and Proskurowski 1986, 1992). The correspondence between tree decompositions and hyperedge replacement grammars is in the handbook literature (Lautemann 1990; Drewes, Kreowski and Habel 1997).
- **A grammar read off a tree decomposition and made probabilistic by counting rules exists for graphs in general** (Aguiñaga, Palacios, Chiang and Weninger 2016; Aguinaga, Chiang and Weninger 2019), and it has been refined by latent states and judged by the likelihood of held-out graphs (Wang, Aguinaga, Weninger and Chiang 2018).
- **The same construction has been applied to molecules.** Kajino's molecular hypergraph grammar (2019) infers a hyperedge replacement grammar from tree decompositions of molecular hypergraphs and guarantees valence by construction. Kraev and Harley (2019) made such a grammar probabilistic, with rule probabilities conditional on the parent rule. Sun et al. (2025) again build a clique tree of a triangulated molecule and convert it to a hyperedge replacement grammar. Huang et al. (October 2026) present a "higher-order" grammar of molecules on combinatorial complexes whose cells are motifs.
- **Molecules are known to have small treewidth** (Yamaguchi, Aoki and Mamitsuka 2003; Horváth, Otaki and Ramon 2013; Conrado et al. 2023), and Courcelle's theorem has been invoked for chemical descriptors on that ground.
- **Bits per molecule are reported for chemical language models** (Balaji et al. 2025), and a negative log-likelihood bound for graph diffusion models (Vignac et al. 2023).
- **Group additivity is the oldest semantics of molecular fragments** (Benson and Buss 1958), and its ring-strain and non-neighbour corrections are the classical measure of how far a property departs from additivity.

### 1.2 What Is New

The idea is not, as a whole, already published. No work was found that does any of the following.

- **It fixes the alphabet in advance as labelled simplices of dimension at most three, one atom to a rule.** Every molecular grammar found learns an open-ended set of rules whose right-hand sides are fragments: a whole ring skeleton in Kajino's grammar, cycles of five or more atoms in Kraev and Harley's, motifs in those of Guo et al., Sun et al. and Huang et al. A ring is never factored into triangles on virtual edges in any of them.
- **It bounds the width and says which molecules are left out.** The molecular grammars found are unbounded in width (a ring is one bag).
- **It defines a canonical derivation and uses it as a code.** No molecular graph grammar was found with a held-out code length in bits per molecule, nor any that compares a ladder of conditioning contexts in bits.
- **It conditions a rule's probability on the length of the ring a closure would make.** Parent conditioning and valence by construction are known; ring-length context in a grammar was not found.
- **It states the Courcelle remark about molecules:** that valence validity and bounded ring size are preserved in hyperedge replacement languages, so that context can only change the probability law. The remark is an immediate corollary of a known theorem, and no source was found that states it for molecules.
- **It reads a property as a homomorphism from derivations, with the residual as context-sensitivity, and embeds molecules by the Fisher score of a graph grammar.** Each component has a close relative (§7); the combination was not found.

A referee who knows the literature will describe the contribution as the grammar of Aguinaga et al. applied to molecules as Kajino did, made probabilistic as Kraev and Harley did, with a normal form (width three, one atom to a rule, virtual edges), a canonical derivation and an evaluation by code length. That description is fair, and the paper should be written to meet it: the normal form, the code and the measured ladder are the contribution, not the correspondence between grammars and tree decompositions.

### 1.3 The Closest Prior Works

1. **Kajino, *Molecular Hypergraph Grammar* (ICML 2019)** [A4]. A hyperedge replacement grammar inferred from tree decompositions of molecules, valence guaranteed by encoding atoms as hyperedges and bonds as nodes. *The idea differs* in that its bags are simplices of at most four atoms where Kajino's contain whole rings, its alphabet is finite and given in advance where Kajino's has 2,031 learned rules (1,424 of them starting rules) on ZINC, and its grammar carries a probability law where Kajino's is a hard grammar under a variational autoencoder.
2. **Kraev and Harley, *Probabilistic hypergraph grammars for efficient molecular optimization* (arXiv 2019)** [A5]. A probabilistic version of Kajino's grammar on ChEMBL, its rule probabilities conditional on the parent rule and the position of the nonterminal. *The idea differs* in the bounded simplex alphabet, in conditioning on valence and ring length, and in evaluating the law by likelihood: Kraev and Harley use the probabilities as priors for a neural policy and report no likelihood.
3. **Aguiñaga et al. (CIKM 2016; TPAMI 2019) and Wang et al. (2018)** [B10, B11, B12]. Probabilistic hyperedge replacement grammars read off clique trees, then split by latent variables and compared by the likelihood of held-out graphs. *The idea differs* in its subject (labelled molecules, not unlabelled networks), in its labelled nonterminals (theirs carry only the size of the separator), and in its canonical derivation; the method of evaluation is theirs.
4. **Huang et al., *Higher-Order Molecular Grammars* (arXiv, October 2026)** [A11], with **Sun et al., *Foundation Molecular Grammar* (ICML 2025)** [A10]. The first is a context-free grammar of molecules lifted to combinatorial complexes, benchmarked at scale against Kajino's grammar among others; the second builds a clique tree of a triangulated molecule and converts it to a hyperedge replacement grammar. *The idea differs* in using simplices where they use motif cells, in bounding the width, and in having an explicit probability law measured in bits. The first already occupies the framing "a topological, higher-order grammar of molecules", and appeared two months before this survey.
5. **Jin, Barzilay and Jaakkola, *Junction Tree VAE* (ICML 2018)** [B1], with **Ahn et al., *Spanning Tree-based Graph Generation* (ICLR 2022)** [B17]. A tree of fragments, or a spanning tree with residual ring-closing edges under valence masks, generated by a neural model. *The idea differs* in being a grammar with a closed-form law and a bounded alphabet; these are the baselines for validity and for distributional metrics.

### 1.4 The Verdict

The representation in part 1 is a new normal form of known mathematics. The context-free model in part 2 is known in substance. The context-sensitive model in part 3 is partly known. The remark in part 4 is new as a statement about molecules and elementary as mathematics, and its clause on SMILES needs care (§6.2). The evaluation in part 5 applies known measures to a class of models to which they have not been applied. The semantics in part 6 combines known components. The work is publishable as a careful, measured study if it is differentiated from the five works above and if the design takes account of the facts in §11.

## 2. Grammars for Molecules

### 2.1 String Grammars and Their Repairs

The modern line begins with grammars of SMILES strings. The Grammar VAE [A1] decodes sequences of productions of a context-free grammar of SMILES, which guarantees syntax and not chemistry: ring-bond digits may be unmatched and valences exceeded. The Syntax-Directed VAE [A2] adds an attribute grammar whose attributes enforce ring-bond matching and valence during generation. SELFIES [A3] takes the other way: a string language designed so that every string decodes to a valid graph, its derivation rules carrying a state that is the remaining valence. DeepSMILES [A17] and Group SELFIES [A16] are relatives. In each, validity is obtained by state carried along a string derivation, which is the string counterpart of the valence context of part 3.

The measured consequence is in the table that Kajino reproduces (§9.3): on ZINC the share of valid samples from the prior rises from 0.7% (a character VAE) through 7.2% (the Grammar VAE) and 43.5% (the Syntax-Directed VAE) to 100% for models that build graphs from valid pieces.

### 2.2 Graph Grammars Inferred from Molecules

**Kajino's molecular hypergraph grammar** [A4] is the nearest predecessor. Its text was read in full for this survey. Its points, as they bear on the idea:

- A molecule is a hypergraph whose hyperedges are atoms and whose nodes are bonds. An atom's valence is the rank of its hyperedge, and every node lies in exactly two hyperedges. Valence is thereby a property of each rule's right-hand side, and the language is valence-valid without any context.
- The grammar is inferred from tree decompositions, following Aguiñaga et al. [B10]. Kajino introduces an *irredundant* tree decomposition so that the regularity of nodes is kept.
- A ring's bag contains the ring's whole skeleton. The width is therefore not bounded, and each ring system met in the data gives rules of its own.
- On ZINC the grammar has 2,031 production rules, of which 1,424 are starting rules; a molecule uses 25 rules on average; 16 of 5,000 test molecules cannot be parsed (coverage 99.68%).
- The grammar is not probabilistic: a variational autoencoder is trained on sequences of productions.
- The paper states that the grammar of SMILES is context-sensitive, names minimum description length (Jonyer et al. [D17]) as future work, and does not mention Courcelle's theorem or monadic second-order logic.

**Kraev and Harley** [A5] (text read) infer a grammar after Kajino from 1,273,104 ChEMBL molecules, with an "optimised" variant that stops the decomposition early, leaving cycles of five or more atoms whole and extracting cliques of three or more. Rule probabilities are counts conditional on the parent rule, the position of the nonterminal in it and the child rule, and serve as priors for a neural policy (an unseen combination is given a log prior of −3 and an impossible one −1000). A dynamic programme over distances to termination ensures that derivations end. The paper reports GuacaMol's distribution metrics (§9.5) and no likelihood. It is a preprint and is seldom cited, which makes it easy to miss and necessary to cite.

**The data-efficient grammars** form a second family. DEG [A7] (text read) learns a grammar from tens of molecules by contracting hyperedges bottom-up, the contractions chosen by a learned function optimised for the metrics of the samples; it names Kajino's grammar as its closest relative. Its successors read property prediction off a geometry induced by the grammar [A8], represent molecules as random walks over a context-sensitive grammar of motifs [A9] (text read; the context is the attachment within the molecular graph, and no likelihood of a derivation is defined), and have a multimodal foundation model choose the motifs while the induction is cast as the construction of a clique tree (triangulation with fill-in, merging of cliques, a spanning tree, a root), which is then converted to a hyperedge replacement grammar [A10] (text read). In [A10] rules are sampled in proportion to their counts and the width is unbounded.

**Huang et al.** [A11] (text read; arXiv, 1 October 2026, with workshop versions at ICLR 2026) lift a molecule to a combinatorial complex by merging motifs chosen from data, read the nesting of cells as a contraction tree, and define a context-free "higher-order grammar" whose rule strings are given to sequence models (a VAE, a latent diffusion model). The cells are motifs, not simplices; there is no bound on width and no probabilistic grammar with a likelihood. The paper benchmarks on QM9, ZINC250k, MOSES and a new set, and notes that QM9 and MOSES are near saturation (§9.2).

Other molecular grammars: neighbourhood-controlled embedding grammars under reinforcement learning [A12]; Kajino's grammar as the decoder of a graph neural network [A13]; grammatical evolution over a SMILES grammar [A14]; a grammar of polymers [A15]; an earlier SMILES grammar with masking [A6].

### 2.3 Chemical Grammars before Machine Learning

The question whether valid structure diagrams form a formal language is fifty years old. Rankin and Tauber [A19] and Tauber and Rankin [A20] treated structure diagrams linguistically, the second under the title *Valid Structure Diagrams and Chemical Gibberish*; Whitlock [A21] gave an organic chemist's view of formal languages. The Sheffield project on generic (Markush) structures in patents defined the language GENSAL [A22] and "chemical grammars" for manipulating structures [A23]. Dugundji and Ugi's algebraic model [A24] is the origin of the formal treatment of constitution and reactions. Later, Cadeddu et al. [A25] argued from fragment statistics that organic chemistry has the statistics of a language, and Sidorova and Anisimova [A26] induced grammars of chemical structures for recognition. None of these is probabilistic in the sense of part 2, and none uses tree decompositions.

### 2.4 Reaction Grammars

Graph rewriting by double pushouts is the standard formal model of reactions: the toy chemistry of Benkö, Flamm and Stadler [A27], chemical graph transformation [A28, A29], the Graph Grammar Library [A30], and MØD with its rule composition and strategies [A31, A32, A33]. Reaction templates as rules drive synthesis planning [A34]. Stochastic graph transformation systems [A35] attach rates to rules. These grammars rewrite molecules into molecules; they do not generate a molecule from a start symbol, and they bear on the idea only as the neighbouring use of graph grammars in chemistry.

### 2.5 References for Section 2

- **[A1]** M. J. Kusner, B. Paige, J. M. Hernández-Lobato. Grammar Variational Autoencoder. ICML 2017, PMLR 70:1945–1954. arXiv:1703.01925. [V, page] A VAE over productions of a context-free grammar of SMILES; the baseline for syntax without chemistry.
- **[A2]** H. Dai, Y. Tian, B. Dai, S. Skiena, L. Song. Syntax-Directed Variational Autoencoder for Structured Data. ICLR 2018. arXiv:1802.08786. [V, page] An attribute grammar enforces ring-bond matching and valence; the string precedent for valence as carried state.
- **[A3]** M. Krenn, F. Häse, A. Nigam, P. Friederich, A. Aspuru-Guzik. Self-referencing embedded strings (SELFIES): a 100% robust molecular string representation. Mach. Learn.: Sci. Technol. 1:045024 (2020). DOI 10.1088/2632-2153/aba947. arXiv:1905.13741. [V, page; V, record] Every string is valid, by derivation rules whose state is the remaining valence.
- **[A4]** H. Kajino. Molecular Hypergraph Grammar with Its Application to Molecular Optimization. ICML 2019, PMLR 97:3183–3191. arXiv:1809.02745. [V, text] The nearest predecessor: a hyperedge replacement grammar from tree decompositions of molecular hypergraphs; valence by construction; rings whole; not probabilistic.
- **[A5]** E. Kraev, M. Harley. Probabilistic hypergraph grammars for efficient molecular optimization. arXiv:1906.01845 (2019). [V, text] Kajino's grammar with rule probabilities conditional on the parent rule; the precedent for parts 2 and 3; no likelihood reported.
- **[A6]** E. Kraev. Grammars and reinforcement learning for molecule optimization. arXiv:1811.11222 (2018). [V, page] A SMILES grammar with masking under reinforcement learning.
- **[A7]** M. Guo, V. Thost, B. Li, P. Das, J. Chen, W. Matusik. Data-Efficient Graph Grammar Learning for Molecular Generation. ICLR 2022. arXiv:2203.08031. [V, text] A grammar learned from tens of molecules by hyperedge contraction; the small-data benchmark of §9.6.
- **[A8]** M. Guo, V. Thost, S. W. Song, A. Balachandran, P. Das, J. Chen, W. Matusik. Hierarchical Grammar-Induced Geometry for Data-Efficient Molecular Property Prediction. ICML 2023, PMLR 202:12055–12076. arXiv:2309.01788. [V, page] Property prediction by diffusion over a geometry that the grammar induces on molecules; the nearest precedent for part 6's embedding by a grammar.
- **[A9]** M. Sun, M. Guo, W. Yuan, V. Thost, C. E. Owens, A. F. Grosz, S. Selvan, K. Zhou, H. Mohiuddin, B. J. Pedretti, Z. P. Smith, J. Chen, W. Matusik. Representing Molecules as Random Walks Over Interpretable Grammars. ICML 2024. arXiv:2403.08147. [V, text] A context-sensitive grammar over motifs whose derivations are random walks; no derivation likelihood.
- **[A10]** M. Sun, W. Yuan, G. Liu, W. Matusik, J. Chen. Foundation Molecular Grammar: Multi-Modal Foundation Models Induce Interpretable Molecular Graph Languages. ICML 2025. arXiv:2505.22948. [V, text] Grammar induction as clique tree construction on a triangulated molecule, the merging chosen by a foundation model; the precedent for triangulation with fill-in in a molecular grammar.
- **[A11]** Y. Huang, Y. Zeng, V. P. Dwivedi, S. Foti, J. Wang, J. Leskovec, T. Birdal. Higher-Order Molecular Grammars for Generative and Foundation Models in Chemistry. arXiv:2610.02186 (1 October 2026). [V, text] A context-free grammar on combinatorial-complex lifts of molecules; the competing "higher-order grammar" and the source of the most recent benchmark tables.
- **[A12]** C. Xu, Q. Liu, M. Huang, T. Jiang. Reinforced Molecular Optimization with Neighborhood-Controlled Grammars. NeurIPS 2020. arXiv:2011.07225. [V, page] A node replacement grammar of molecules under reinforcement learning.
- **[A13]** A. Kishimoto, H. Kajino, M. Hirose, J. Fuchiwaki, I. Priyadarsini, L. Hamada, H. Shinohara, D. Nakano, S. Takeda. MHG-GNN: Combination of Molecular Hypergraph Grammar with Graph Neural Network. arXiv:2309.16374 (2023). [V, page] Kajino's grammar as a decoder.
- **[A14]** N. Yoshikawa, K. Terayama, M. Sumita, T. Homma, K. Oono, K. Tsuda. Population-based De Novo Molecule Generation, Using Grammatical Evolution. Chem. Lett. 47:1431–1434 (2018). DOI 10.1246/cl.180665. [V, record] Grammatical evolution over a SMILES grammar.
- **[A15]** M. Guo, W. Shou, L. Makatura, T. Erps, M. Foshey, W. Matusik. Polygrammar: Grammar for Digital Polymer Representation and Generation. Adv. Sci. 9 (2022). DOI 10.1002/advs.202101864. [V, record] A hand-built hypergraph grammar of polymers.
- **[A16]** A. H. Cheng, A. Cai, S. Miret, G. Malkomes, M. Phielipp, A. Aspuru-Guzik. Group SELFIES: a robust fragment-based molecular string representation. Digital Discovery 2:748–758 (2023). DOI 10.1039/d3dd00012e. [V, record] SELFIES with fragments as tokens.
- **[A17]** N. O'Boyle, A. Dalke. DeepSMILES: An Adaptation of SMILES for Use in Machine-Learning of Chemical Structures. ChemRxiv (2018). DOI 10.26434/chemrxiv.7097960.v1. [V, record] A SMILES variant that removes paired ring digits and parentheses.
- **[A18]** D. Weininger. SMILES, a chemical language and information system. 1. Introduction to methodology and encoding rules. J. Chem. Inf. Comput. Sci. 28:31–36 (1988). DOI 10.1021/ci00057a005. [V, record] The string language whose grammar is at issue in part 4.
- **[A19]** K. Rankin, S. J. Tauber. Linguistics as a Basis for Analyzing Chemical Structure Diagrams. J. Chem. Doc. 11:139–141 (1971). DOI 10.1021/c160042a005. [V, record] An early linguistic treatment of structure diagrams.
- **[A20]** S. J. Tauber, K. Rankin. Valid Structure Diagrams and Chemical Gibberish. J. Chem. Doc. 12:30–34 (1972). DOI 10.1021/c160044a010. [V, record] Validity of structure diagrams as a question of grammar.
- **[A21]** H. W. Whitlock. An Organic Chemist's View of Formal Languages. ACS Symp. Ser. 61:60–80 (1977). DOI 10.1021/bk-1977-0061.ch003. [V, record] Formal languages for synthesis and structure.
- **[A22]** J. M. Barnard, M. F. Lynch, S. M. Welford. Computer storage and retrieval of generic chemical structures in patents. 2. GENSAL, a formal language for the description of generic chemical structures. J. Chem. Inf. Comput. Sci. 21:151–161 (1981). DOI 10.1021/ci00031a010. [V, record] A formal language for Markush structures.
- **[A23]** S. M. Welford, M. F. Lynch, J. M. Barnard. Computer storage and retrieval of generic chemical structures in patents. 3. Chemical grammars and their role in the manipulation of chemical structures. J. Chem. Inf. Comput. Sci. 21:161–168 (1981). DOI 10.1021/ci00031a011. [V, record] "Chemical grammars" generating classes of structures.
- **[A24]** J. Dugundji, I. Ugi. An algebraic model of constitutional chemistry as a basis for chemical computer programs. Fortschr. Chem. Forsch. (Topics in Current Chemistry 39), pp. 19–64 (1973). DOI 10.1007/bfb0051317. [V, record] Constitution and reactions as matrices; the origin of formal constitutional chemistry.
- **[A25]** A. Cadeddu, E. K. Wylie, J. Jurczak, M. Wampler-Doty, B. A. Grzybowski. Organic Chemistry as a Language and the Implications of Chemical Linguistics for Structural and Retrosynthetic Analyses. Angew. Chem. Int. Ed. 53:8108–8112 (2014). DOI 10.1002/anie.201403708. [V, record] Fragment statistics of molecules compared with those of words.
- **[A26]** J. Sidorova, M. Anisimova. NLP-inspired structural pattern recognition in chemical application. Pattern Recognit. Lett. 45:11–16 (2014). DOI 10.1016/j.patrec.2014.02.012. [V, record] Grammar induction on chemical structures for recognition.
- **[A27]** G. Benkö, C. Flamm, P. F. Stadler. A Graph-Based Toy Model of Chemistry. J. Chem. Inf. Comput. Sci. 43:1085–1093 (2003). DOI 10.1021/ci0200570. [V, record] Reactions as graph rewriting.
- **[A28]** F. Rosselló, G. Valiente. Chemical Graphs, Chemical Reaction Graphs, and Chemical Graph Transformation. Electron. Notes Theor. Comput. Sci. 127:157–166 (2005). DOI 10.1016/j.entcs.2004.12.033. [V, record] Reactions as double-pushout rules.
- **[A29]** M. K. Yadav, B. P. Kelley, S. M. Silverman. The Potential of a Chemical Graph Transformation System. ICGT 2004, LNCS, pp. 83–95. DOI 10.1007/978-3-540-30203-2_8. [V, record] Graph transformation for reaction mechanisms.
- **[A30]** M. Mann, H. Ekker, C. Flamm. The Graph Grammar Library - A Generic Framework for Chemical Graph Rewrite Systems. LNCS (2013), pp. 52–53. DOI 10.1007/978-3-642-38883-5_5. [V, record] Software for chemical graph rewriting.
- **[A31]** J. L. Andersen, C. Flamm, D. Merkle, P. F. Stadler. Inferring chemical reaction patterns using rule composition in graph grammars. J. Syst. Chem. 4:4 (2013). DOI 10.1186/1759-2208-4-4. [V, record] Composition of reaction rules.
- **[A32]** J. L. Andersen, C. Flamm, D. Merkle, P. F. Stadler. Generic strategies for chemical space exploration. Int. J. Comput. Biol. Drug Des. 7:225 (2014). DOI 10.1504/ijcbdd.2014.061649. [V, record] Strategies over reaction grammars.
- **[A33]** J. L. Andersen, C. Flamm, D. Merkle, P. F. Stadler. A Software Package for Chemically Inspired Graph Transformation. ICGT 2016, LNCS, pp. 73–88. DOI 10.1007/978-3-319-40530-8_5. arXiv:1603.02481. [V, page; V, record] MØD.
- **[A34]** M. H. S. Segler, M. Preuss, M. P. Waller. Planning chemical syntheses with deep neural networks and symbolic AI. Nature 555:604–610 (2018). DOI 10.1038/nature25978. [V, record] Reaction templates as rules under tree search.
- **[A35]** R. Heckel, G. Lajios, S. Menge. Stochastic Graph Transformation Systems. ICGT 2004, LNCS, pp. 210–225. DOI 10.1007/978-3-540-30203-2_16. [V, record] Rates on graph transformation rules.

## 3. Tree Decompositions and Junction Trees of Molecules

### 3.1 Junction Trees in Molecular Generation

The Junction Tree VAE [B1] decomposes a molecule into rings and bonds, arranges them in a tree, generates the tree and then assembles the graph; the hierarchical successor [B2] uses larger motifs. The "junction tree" of these models is a tree of chemical clusters, not a tree decomposition of bounded width: a ring is one node whatever its size, and the vocabulary of clusters is read from the data. Feature trees [B19] are the cheminformatics ancestor. TD-GEN [B16] generates general graphs along a tree decomposition and argues for comparing models by likelihood. STGG [B17] generates a spanning tree with residual edges that close rings, under masks that keep valence; TopoCompile [B18] compiles exact count constraints into masks over a component tree by dynamic programming. These are the nearest neural relatives of "a tree plus pending ring closures".

### 3.2 The Treewidth of Molecules

- **KEGG LIGAND.** Yamaguchi, Aoki and Mamitsuka [B3] computed the treewidth of 9,712 compounds; as Bodlaender's survey [B4] reports it (the sentence was read in a search snippet of the survey, not on its page), all but one have treewidth at most 3, and the exception has 4.
- **ZINC.** Horváth, Otaki and Ramon [B6] report, according to a search snippet (the full text could not be opened), that of about 16.5 million molecular graphs 99.99% have treewidth at most 3. Horváth and Ramon [B5] is the mining algorithm that the observation motivates, and [B28] the earlier observation that most molecular graphs are outerplanar.
- **PubChem.** Conrado et al. [B7] (text read) computed decompositions of more than 113 million molecules with a heuristic (FlowCutter): the minimum width is 1, the mean 1.97 and the maximum 28, and more than 99.9% have width at most 5 (the paper's wording varies between "at most 5" and "less than 5"). Because the decompositions are heuristic, these are upper bounds on treewidth.

No source was found for the exact share of PubChem or ChEMBL with treewidth at most 3. The idea's bound of 3 therefore covers nearly all drug-like molecules and leaves a residue (polycyclic cages, fullerenes, some natural products) whose size on each dataset must be measured and reported.

### 3.3 Partial k-Trees and Their Canonical Forms

The stacking of part 1 is the definition of a partial 3-tree with its embedding in a chordal graph: Rose [B20] for elimination and fill; Tarjan and Yannakakis [B21] for maximum cardinality search; Arnborg, Corneil and Proskurowski [B23] for the hardness of finding the least width in general. For width 3 the theory is complete: Arnborg and Proskurowski [B22] recognise partial 3-trees by a complete set of safe reduction rules; Arnborg, Proskurowski and Corneil [B24] give the forbidden minors (four graphs; from memory, K₅, the octahedron, the Wagner graph and the pentagonal prism); and Arnborg and Proskurowski [B25] give canonical representations of partial 2- and 3-trees, which is the question of part 1's canonical form. Bodlaender [B27] surveys the area and Arnborg and Proskurowski [B26] the dynamic programming.

Two consequences follow for part 1. First, a minimum-degree heuristic is not guaranteed to reach width 3 on every graph of treewidth 3; the reduction rules of [B22] are. Second, the requirement that every eliminated atom keep a real bond to a remaining atom makes every prefix of the build order connected, and connectivity constraints on decompositions can cost width in general graphs: connected graph searching can need more searchers than unrestricted searching (Fraigniaud and Nisse [B29]; the result is cited from memory of the abstract), and the "connected tree-width" of Diestel and Müller [B30], in which every bag is connected, is large exactly when a graph has a long geodesic cycle. The second notion is not the idea's (its bags are joined by virtual edges), but it explains why virtual edges are needed: without them a long ring cannot be covered at small width. Whether the constrained order always exists at width 3 for molecules is an empirical matter that the paper should report (this report's analysis).

### 3.4 Grammars from Tree Decompositions

Aguiñaga et al. [B10] (text read) compute a clique tree by maximum cardinality search, read one hyperedge replacement rule from each bag, label nonterminals only by the size of the separator, count the rules, and sample in proportion to the counts; [B11] is the journal version. Wang et al. [B12] split the nonterminals by latent variables fitted by expectation–maximisation and compare models by the likelihood of held-out graphs. Vertex replacement [B13, B14] and edge replacement [B15] grammars are the same programme on other grammar formalisms. None treats molecules; Kajino [A4] and Kraev and Harley [A5] do, on this foundation. Akutsu and Nagamochi [B9] survey the comparison and enumeration of chemical graphs, including methods that exploit bounded treewidth.

### 3.5 References for Section 3

- **[B1]** W. Jin, R. Barzilay, T. Jaakkola. Junction Tree Variational Autoencoder for Molecular Graph Generation. ICML 2018, PMLR 80:2323–2332. arXiv:1802.04364. [V, page] A tree of rings and bonds generated and assembled; clusters unbounded in size.
- **[B2]** W. Jin, R. Barzilay, T. Jaakkola. Hierarchical Generation of Molecular Graphs using Structural Motifs. ICML 2020, PMLR 119:4839–4848. arXiv:2002.03230. [V, page] Motifs as the units of a hierarchical decoder.
- **[B3]** A. Yamaguchi, K. F. Aoki, H. Mamitsuka. Graph Complexity of Chemical Compounds in Biological Pathways. Genome Informatics 14:376–377 (2003). DOI 10.11234/gi1990.14.376. [V, page] The treewidth of KEGG LIGAND compounds; the first statistics.
- **[B4]** H. L. Bodlaender. Discovering Treewidth. SOFSEM 2005, LNCS, pp. 1–16. DOI 10.1007/978-3-540-30577-4_1. [V, record] A survey that reports [B3]'s result.
- **[B5]** T. Horváth, J. Ramon. Efficient frequent connected subgraph mining in graphs of bounded tree-width. Theor. Comput. Sci. 411:2784–2797 (2010). DOI 10.1016/j.tcs.2010.03.030. [V, record] Mining made tractable by the small treewidth of molecules.
- **[B6]** T. Horváth, K. Otaki, J. Ramon. Efficient Frequent Connected Induced Subgraph Mining in Graphs of Bounded Tree-Width. ECML PKDD 2013, LNCS, pp. 622–637. DOI 10.1007/978-3-642-40988-2_40. [V, record] The source of the ZINC statistic (read in a snippet only).
- **[B7]** G. K. Conrado, A. K. Goharshady, H. J. Motwani, S. Novozhilov. Combinatorial Parameterized Algorithms for Chemical Descriptors based on Molecular Graph Sparsity. arXiv:2303.13279 (2023). [V, text] Treewidth statistics of PubChem; Courcelle's theorem invoked for descriptors.
- **[B8]** G. K. Conrado, A. K. Goharshady, P. Hudec, P. Li, H. J. Motwani. Faster Treewidth-Based Approximations for Wiener Index. SEA 2024, LIPIcs 301. DOI 10.4230/LIPIcs.SEA.2024.6. [V, page] A descriptor computed over tree decompositions of molecules.
- **[B9]** T. Akutsu, H. Nagamochi. Comparison and enumeration of chemical graphs. Comput. Struct. Biotechnol. J. 5 (2013). DOI 10.5936/csbj.201302004. [V, record] A survey of algorithms on chemical graphs.
- **[B10]** S. Aguiñaga, R. Palacios, D. Chiang, T. Weninger. Growing Graphs from Hyperedge Replacement Graph Grammars. CIKM 2016, pp. 469–478. DOI 10.1145/2983323.2983826. arXiv:1608.03192. [V, text] A probabilistic hyperedge replacement grammar read off a clique tree; the direct source of part 2's construction.
- **[B11]** S. Aguinaga, D. Chiang, T. Weninger. Learning Hyperedge Replacement Grammars for Graph Generation. IEEE Trans. Pattern Anal. Mach. Intell. 41:625–638 (2019). DOI 10.1109/tpami.2018.2810877. arXiv:1802.08068. [V, page; V, record] The journal version.
- **[B12]** X. Wang, S. Aguinaga, T. Weninger, D. Chiang. Growing Better Graphs With Latent-Variable Probabilistic Graph Grammars. arXiv:1806.07955 (2018). [V, page] Latent states on nonterminals and evaluation by held-out likelihood; the precedent for part 5's method.
- **[B13]** S. Sikdar, J. Hibshman, T. Weninger. Modeling Graphs with Vertex Replacement Grammars. ICDM 2019, pp. 558–567. DOI 10.1109/icdm.2019.00066. [V, record] Grammars from hierarchical clusterings.
- **[B14]** J. Hibshman, S. Sikdar, T. Weninger. Towards Interpretable Graph Modeling with Vertex Replacement Grammars. IEEE BigData 2019, pp. 770–779. DOI 10.1109/bigdata47090.2019.9006204. [V, record] The same, for interpretability.
- **[B15]** R. Reddy, S. Chandar, B. Ravindran. Edge Replacement Grammars: A Formal Language Approach for Generating Graphs. SDM 2019. arXiv:1902.07159. [V, page] Edge replacement grammars learned from graphs.
- **[B16]** H. Shirzad, H. Hajimirsadeghi, A. H. Abdi, G. Mori. TD-GEN: Graph Generation With Tree Decomposition. arXiv:2106.10656 (2021). [V, page] Neural generation along a tree decomposition; argues for likelihood as the measure.
- **[B17]** S. Ahn, B. Chen, T. Wang, L. Song. Spanning Tree-based Graph Generation for Molecules. ICLR 2022 (spotlight). [V, page] A spanning tree with residual edges under valence masks; the neural form of "pending ring closures".
- **[B18]** X. Wu, R.-H. Li, Q. Xu, K. Zhao, G. Wang. TopoCompile: Molecular Generation with Exact Global Count Constraints. arXiv:2610.24511 (October 2026). [V, page] Exact constraints compiled into masks by dynamic programming over a component tree.
- **[B19]** M. Rarey, J. S. Dixon. Feature trees: A new molecular similarity measure based on tree matching. J. Comput.-Aided Mol. Des. 12:471–490 (1998). DOI 10.1023/a:1008068904628. [V, record] Molecules reduced to trees of fragments.
- **[B20]** D. J. Rose. Triangulated graphs and the elimination process. J. Math. Anal. Appl. 32:597–609 (1970). DOI 10.1016/0022-247x(70)90282-9. [V, record] Elimination orders, fill edges and chordal graphs.
- **[B21]** R. E. Tarjan, M. Yannakakis. Simple Linear-Time Algorithms to Test Chordality of Graphs, Test Acyclicity of Hypergraphs, and Selectively Reduce Acyclic Hypergraphs. SIAM J. Comput. 13:566–579 (1984). DOI 10.1137/0213035. [V, record] Maximum cardinality search, used by [B10].
- **[B22]** S. Arnborg, A. Proskurowski. Characterization and Recognition of Partial 3-Trees. SIAM J. Algebraic Discrete Methods 7:305–314 (1986). DOI 10.1137/0607033. [V, record] Exact recognition by reduction rules; what part 1 should use in place of a heuristic.
- **[B23]** S. Arnborg, D. G. Corneil, A. Proskurowski. Complexity of Finding Embeddings in a k-Tree. SIAM J. Algebraic Discrete Methods 8:277–284 (1987). DOI 10.1137/0608024. [V, record] Hardness for unbounded k; polynomial for fixed k.
- **[B24]** S. Arnborg, A. Proskurowski, D. G. Corneil. Forbidden minors characterization of partial 3-trees. Discrete Math. 80:1–19 (1990). DOI 10.1016/0012-365x(90)90292-p. [V, record] The obstruction set of width 3.
- **[B25]** S. Arnborg, A. Proskurowski. Canonical representations of partial 2- and 3-trees. BIT 32:197–214 (1992). DOI 10.1007/bf01994877. [V, record] Canonical forms; the prior art for part 1's canonical word.
- **[B26]** S. Arnborg, A. Proskurowski. Linear time algorithms for NP-hard problems restricted to partial k-trees. Discrete Appl. Math. 23:11–24 (1989). DOI 10.1016/0166-218x(89)90031-0. [V, record] Dynamic programming on partial k-trees.
- **[B27]** H. L. Bodlaender. A partial k-arboretum of graphs with bounded treewidth. Theor. Comput. Sci. 209:1–45 (1998). DOI 10.1016/s0304-3975(97)00228-4. [V, record] The standard survey.
- **[B28]** T. Horváth, J. Ramon, S. Wrobel. Frequent subgraph mining in outerplanar graphs. KDD 2006, pp. 197–206; Data Min. Knowl. Discov. 21:472–508 (2010). [V, record] Most molecular graphs are outerplanar.
- **[B29]** P. Fraigniaud, N. Nisse. Monotony properties of connected visible graph searching. Inf. Comput. 206:1383–1393 (2008). DOI 10.1016/j.ic.2008.09.002. [V, record] Connectivity as a constraint on search strategies of the treewidth game.
- **[B30]** R. Diestel, M. Müller. Connected Tree-Width. Combinatorica 38:381–398 (2018; online 2017). DOI 10.1007/s00493-016-3516-5. arXiv:1211.7353. [V, page; V, record] Connected bags are possible at small width only without long geodesic cycles.

## 4. Simplicial and Cell Complex Views

### 4.1 Complexes of Molecules in Learning

Message passing on simplicial complexes [C1] and on cell complexes [C2] lifts a graph to a higher-dimensional complex. For molecules the lift that matters is cellular: molecular graphs have few triangles, so the clique complex adds little, and CW Networks attach rings as 2-cells. Persistent homology of molecular and biomolecular structure [C4, C5] uses simplicial complexes built from atomic coordinates. HOG-Diff [C3] guides graph diffusion by higher-order skeletons, and the higher-order grammar of Huang et al. [A11] writes a molecule as a combinatorial complex of motif cells. In all of these the complex expresses the chemistry: a cell is a ring or a motif.

The complex of part 1 is of another kind. Its 2- and 3-simplices mostly stand on virtual edges; they are the cliques of a chordal completion, a device of triangulation, and not rings or cliques of the molecule. A reader coming from topological deep learning will expect the first kind, and the paper should say at once that it means the second (this report's analysis).

### 4.2 Stacked Complexes in Combinatorics and Network Science

The unlabelled form of the gluing process is well studied. Harary and Palmer [C6] and Beineke and Pippert [C7] counted k-trees ("acyclic simplicial complexes", "k-dimensional trees"). Random k-trees [C8], high-dimensional Apollonian networks [C9] and "network geometry with flavor" [C10] grow a complex by gluing a new simplex on a face chosen at random, and study the resulting degree laws. These are the one-letter, one-rule case of part 2's branching process, without labels, virtual edges or data.

### 4.3 Grammars on Cell Complexes in Other Fields

Rule-based rewriting of cell complexes exists in geometric modelling (Jerboa [C11], on generalised maps) and in the modelling of plant development (cell complexes with L-systems [C12]). No grammar was found, in any field, whose alphabet is declared to be simplices of dimension at most k with gluing along faces as the only operation, other than as the standard presentation of k-trees and of hyperedge replacement at bounded rank.

### 4.4 References for Section 4

- **[C1]** C. Bodnar, F. Frasca, Y. G. Wang, N. Otter, G. Montúfar, P. Liò, M. Bronstein. Weisfeiler and Lehman Go Topological: Message Passing Simplicial Networks. ICML 2021. arXiv:2103.03212. [V, page] Message passing on simplicial lifts of graphs.
- **[C2]** C. Bodnar, F. Frasca, N. Otter, Y. G. Wang, P. Liò, G. Montúfar, M. Bronstein. Weisfeiler and Lehman Go Cellular: CW Networks. NeurIPS 2021. arXiv:2106.12575. [V, page] Rings as 2-cells; the standard complex of a molecule.
- **[C3]** Y. Huang, T. Birdal. HOG-Diff: Higher-Order Guided Diffusion for Graph Generation. ICLR 2026. arXiv:2502.04308. [V, page] Diffusion guided by higher-order skeletons; a baseline in [A11]'s tables.
- **[C4]** K. Xia, G.-W. Wei. Persistent homology analysis of protein structure, flexibility, and folding. Int. J. Numer. Methods Biomed. Eng. 30:814–844 (2014). DOI 10.1002/cnm.2655. [V, record] Simplicial complexes from coordinates.
- **[C5]** Z. Cang, G.-W. Wei. TopologyNet: Topology based deep convolutional and multi-task neural networks for biomolecular property predictions. PLoS Comput. Biol. 13:e1005690 (2017). DOI 10.1371/journal.pcbi.1005690. [V, record] Topological features for property prediction.
- **[C6]** F. Harary, E. M. Palmer. On acyclic simplicial complexes. Mathematika 15:115–122 (1968). DOI 10.1112/s002557930000245x. [V, record] k-trees as acyclic simplicial complexes.
- **[C7]** L. W. Beineke, R. E. Pippert. The number of labeled k-dimensional trees. J. Combin. Theory 6:200–205 (1969). DOI 10.1016/s0021-9800(69)80120-1. [V, record] The count of labelled k-trees.
- **[C8]** C. Cooper, R. Uehara. Scale Free Properties of Random k-Trees. Math. Comput. Sci. 3:489–496 (2010). DOI 10.1007/s11786-010-0041-6. [V, record] Random growth by coning over k-cliques.
- **[C9]** Z. Zhang, F. Comellas, G. Fertin, L. Rong. High-dimensional Apollonian networks. J. Phys. A 39:1811–1818 (2006). DOI 10.1088/0305-4470/39/8/003. [V, record] Deterministic and random stacking of simplices.
- **[C10]** G. Bianconi, C. Rahmede. Network geometry with flavor: From complexity to quantum geometry. Phys. Rev. E 93:032315 (2016). DOI 10.1103/physreve.93.032315. [V, record] Simplicial complexes grown by gluing simplices on faces.
- **[C11]** H. Belhaouari, A. Arnould, P. Le Gall, T. Bellet. Jerboa: A Graph Transformation Library for Topology-Based Geometric Modeling. ICGT 2014, LNCS, pp. 269–284. DOI 10.1007/978-3-319-09108-2_18. [V, record] Rewriting of cell complexes in modelling.
- **[C12]** P. Prusinkiewicz, B. Lane. Modeling Morphogenesis in Multicellular Structures with Cell Complexes and L-systems. Springer Proc. Math. (2012), pp. 137–151. DOI 10.1007/978-3-642-20164-6_12. [V, record] Grammars over cell complexes in development.

## 5. Probabilistic Graph Grammars, Compression and Likelihood

### 5.1 Hyperedge Replacement and Its Probabilistic Forms

Hyperedge replacement is the context-free graph grammar formalism whose languages have bounded treewidth (Bauderon and Courcelle [D4]; Habel [D2]; Drewes, Kreowski and Habel [D1]; Lautemann [D5, D6]); node replacement [D3] is the other. Probabilities on context-free graph grammars were defined by Mosbah [D11], and their maximum-likelihood estimation by an inside–outside procedure by Oates, Doshi and Huang [D12]. Computational linguistics uses hyperedge replacement for semantic graphs, with parsing [D7, D8]. Factor graph grammars [D9] are hyperedge replacement grammars that generate factor graphs, with inference by sum–product over the grammar; they are the natural tool for a law in which contexts act as factors. Vastarini and Plump [D10] sample from context-free graph languages at a given size.

Context beyond context-freeness has standard forms: negative application conditions [D13] and contextual hyperedge replacement [D14, D15], in which a rule may refer to nodes outside its left-hand side. Part 3's conditions on state beyond the face are of this kind.

### 5.2 The Statistics of Probabilistic Grammars

A probabilistic context-free grammar is a multitype branching process (Booth and Thompson [D20]). Two results bear directly on part 5.

- **An estimated grammar is always proper.** Chi and Geman [D21] show that production probabilities estimated from parsed or unparsed data always give total mass one to finite trees.
- **An estimated grammar is always subcritical.** Chi [D22] proves that grammars with probabilities assigned by relative weighted frequency have branching rate less than one, finite entropy and finite moments of size of every order.

The Perron root of the mean matrix of a grammar estimated by relative frequency is therefore below one by theorem. It remains a meaningful descriptive number (how near the law is to criticality, and hence how heavy the tail of molecular size), but it is not a test the model can fail. It becomes informative under smoothing, under the context-sensitive variants (which are not branching processes unless the context is carried in the nonterminal), and when a grammar fitted on small molecules is asked about larger ones.

Conditioning a rule on its parent is the "parent annotation" of treebank parsing (Johnson [D23]); it is a refinement of nonterminals, and the refined grammar is still context-free. Wang et al. [B12] learn such refinements as latent states. Nakaishi and Hukushima [D24] study the statistical properties of probabilistic context-sensitive grammars as random-language models, the nearest formal study of a context-sensitive law.

### 5.3 Induction by Compression

Grammar induction by minimum description length has its own line: SUBDUE [D16], context-free graph grammar induction [D17], node replacement grammars [D18], and grammar-based graph compression by a graph form of Re-Pair [D19]. SUBDUE was demonstrated on chemical data early. None of these has been evaluated as a generative model of molecules on current benchmarks, and Kajino names the direction as future work. Related measures of molecular complexity by information or compression are Bertz's index [D37], Böttcher's additive complexity [D38], information-theoretic network measures on chemical structures [D42], algorithmic complexity of chemical structure networks [D43], the molecular assembly index [D39, D40], and classification with a general-purpose compressor on SMILES [D41]; SMILES pair encoding [D44] is compression used as tokenisation. These measure single molecules; part 5's code length measures a molecule against a model of a population, which is a different quantity.

### 5.4 Likelihood and Bits in Molecular Generation

Three kinds of likelihood are reported for molecules, and they are not directly comparable.

- **Chemical language models** report cross-entropy on SMILES or SELFIES strings. Balaji et al. [D25] (text read) give it as bits per molecule across datasets and model sizes (§9.1). A molecule has many strings; the figure is the code length of the string given, an upper bound on the code length of the molecule.
- **Graph diffusion models** report a variational bound on the negative log-likelihood of labelled graphs with a node order (DiGress [D26]; §9.1). The bound includes the cost of an arbitrary ordering and its unit is not stated in the paper.
- **Tractable models** (probabilistic graph circuits [D27]; autoregressive models with a learned order [D28]) compute exact likelihoods, again on ordered graphs.

A code on canonical derivations sits with the first kind: it is the code length of one canonical description. The benchmark suites GuacaMol [D30] and MOSES [D31] report validity, uniqueness, novelty and distributional distances, not likelihood. Flam-Shepherd et al. [D32] and Arús-Pous et al. [D33] show that string models learn hard distributions and can be judged by how much of an enumerated space (GDB-13) they cover, which is the nearest existing evaluation to "coverage of a universe" in part 5.

### 5.5 References for Section 5

- **[D1]** F. Drewes, H.-J. Kreowski, A. Habel. Hyperedge Replacement Graph Grammars. In Handbook of Graph Grammars and Computing by Graph Transformation, vol. 1 (1997), pp. 95–162. DOI 10.1142/9789812384720_0002. [V, record] The standard account.
- **[D2]** A. Habel. Hyperedge Replacement: Grammars and Languages. LNCS 643 (1992). DOI 10.1007/bfb0013875. [V, record] The monograph.
- **[D3]** J. Engelfriet, G. Rozenberg. Node Replacement Graph Grammars. Same Handbook, pp. 1–94. DOI 10.1142/9789812384720_0001. [V, record] The other context-free formalism.
- **[D4]** M. Bauderon, B. Courcelle. Graph expressions and graph rewritings. Math. Syst. Theory 20:83–127 (1987). DOI 10.1007/bf01692060. [V, record] The algebraic foundation of hyperedge replacement.
- **[D5]** C. Lautemann. The complexity of graph languages generated by hyperedge replacement. Acta Inform. 27:399–421 (1990). DOI 10.1007/bf00289017. [V, record] Parsing and its relation to decompositions.
- **[D6]** C. Lautemann. Tree automata, tree decomposition and hyperedge replacement. LNCS, pp. 520–537 (the record carries no year). DOI 10.1007/bfb0017410. [V, record] Tree decompositions and hyperedge replacement tied together.
- **[D7]** B. Jones, J. Andreas, D. Bauer, K. M. Hermann, K. Knight. Semantics-Based Machine Translation with Hyperedge Replacement Grammars. COLING 2012, pp. 1359–1376. [V, page] Synchronous hyperedge replacement for semantic graphs.
- **[D8]** D. Chiang, J. Andreas, D. Bauer, K. M. Hermann, B. Jones, K. Knight. Parsing Graphs with Hyperedge Replacement Grammars. ACL 2013, pp. 924–932. [V, page] A parsing algorithm polynomial at bounded treewidth.
- **[D9]** D. Chiang, D. Riley. Factor Graph Grammars. NeurIPS 2020. arXiv:2010.12048. [V, page] Hyperedge replacement grammars over factor graphs with exact inference.
- **[D10]** F. Vastarini, D. Plump. Random Graph Generation in Context-Free Graph Languages. EPTCS 408:107–120 (2024). arXiv:2410.00541. [V, page] Sampling hypergraphs of a given size from a hyperedge replacement language.
- **[D11]** M. Mosbah. Probabilistic graph grammars. Fundam. Inform. 26:341–362 (1996). DOI 10.3233/fi-1996-263406. [V, record] Probabilities on context-free graph grammars.
- **[D12]** T. Oates, S. Doshi, F. Huang. Estimating Maximum Likelihood Parameters for Stochastic Context-Free Graph Grammars. ILP 2003, LNCS, pp. 281–298. DOI 10.1007/978-3-540-39917-9_19. [V, record] Inside–outside for hyperedge replacement.
- **[D13]** A. Habel, R. Heckel, G. Taentzer. Graph grammars with negative application conditions. Fundam. Inform. 26:287–313 (1996). DOI 10.3233/fi-1996-263404. [V, record] Application conditions on rules.
- **[D14]** F. Drewes, B. Hoffmann, M. Minas. Contextual Hyperedge Replacement. LNCS (2012), pp. 182–197. DOI 10.1007/978-3-642-34176-2_16. [V, record] Rules that refer to context nodes.
- **[D15]** F. Drewes, B. Hoffmann. Contextual hyperedge replacement. Acta Inform. 52:497–524 (2015). DOI 10.1007/s00236-015-0223-4. [V, record] The journal treatment.
- **[D16]** D. J. Cook, L. B. Holder. Substructure Discovery Using Minimum Description Length and Background Knowledge. J. Artif. Intell. Res. 1:231–255 (1994). DOI 10.1613/jair.43. [V, record] SUBDUE.
- **[D17]** I. Jonyer, L. B. Holder, D. J. Cook. MDL-based context-free graph grammar induction and applications. Int. J. Artif. Intell. Tools 13:65–79 (2004). DOI 10.1142/s0218213004001429. [V, record] Grammar induction by compression; cited by Kajino as future work.
- **[D18]** J. P. Kukluk, L. B. Holder, D. J. Cook. Inference of node replacement graph grammars. Intell. Data Anal. 11:377–400 (2007). DOI 10.3233/ida-2007-11405. [V, record] Recursive node replacement rules from data.
- **[D19]** S. Maneth, F. Peternek. Grammar-based graph compression. Inf. Syst. 76:19–45 (2018). DOI 10.1016/j.is.2018.03.002. [V, record] Re-Pair on graphs, giving a straight-line hyperedge replacement grammar.
- **[D20]** T. L. Booth, R. A. Thompson. Applying Probability Measures to Abstract Languages. IEEE Trans. Comput. C-22:442–450 (1973). DOI 10.1109/t-c.1973.223746. [V, record] Consistency of probabilistic grammars by the mean matrix.
- **[D21]** Z. Chi, S. Geman. Estimation of Probabilistic Context-Free Grammars. Comput. Linguist. 24(2):299–305 (1998). [V, text (abstract)] Estimated production probabilities always give proper distributions.
- **[D22]** Z. Chi. Statistical Properties of Probabilistic Context-Free Grammars. Comput. Linguist. 25(1):131–160 (1999). [V, text (abstract)] Estimated grammars are subcritical, with finite entropy and moments.
- **[D23]** M. Johnson. PCFG Models of Linguistic Tree Representations. Comput. Linguist. 24(4):613–632 (1998). [V, page] Parent annotation as a refinement of a probabilistic context-free grammar.
- **[D24]** K. Nakaishi, K. Hukushima. Statistical properties of probabilistic context-sensitive grammars. Phys. Rev. Research 6:033216 (2024). DOI 10.1103/physrevresearch.6.033216. arXiv:2402.07113. [V, page; V, record] A statistical study of a context-sensitive law.
- **[D25]** R. Balaji, K. Chitsaz, Q. Fournier, N. P. Bhatt, S. Chandar. A Large Scale Investigation of Scaling Limits in Chemical Language Models. arXiv:2508.13408 (2025; v3). [V, text] Bits per molecule for chemical language models; the numbers of §9.1.
- **[D26]** C. Vignac, I. Krawczuk, A. Siraudin, B. Wang, V. Cevher, P. Frossard. DiGress: Discrete Denoising diffusion for graph generation. ICLR 2023. arXiv:2209.14734. [V, text] Negative log-likelihood bounds and the standard tables for QM9, MOSES and GuacaMol.
- **[D27]** M. Papež, M. Rektoris, V. Šmídl, T. Pevný. Probabilistic Graph Circuits: Deep Generative Models for Tractable Probabilistic Inference over Graphs. UAI 2025, PMLR 286:3416–3450. [V, page] Exact likelihood on molecular graphs.
- **[D28]** Z. Wang, J. Shi, N. Heess, A. Gretton, M. K. Titsias. Learning-Order Autoregressive Models with Application to Molecular Graph Generation. arXiv:2503.05979 (2025). [V, page] An autoregressive law with a learned order.
- **[D29]** N. De Cao, T. Kipf. MolGAN: An implicit generative model for small molecular graphs. arXiv:1805.11973 (2018). [V, text] The early QM9 table of §9.2.
- **[D30]** N. Brown, M. Fiscato, M. H. S. Segler, A. C. Vaucher. GuacaMol: Benchmarking Models for de Novo Molecular Design. J. Chem. Inf. Model. 59:1096–1108 (2019). DOI 10.1021/acs.jcim.8b00839. [V, record] The distribution-learning benchmark on ChEMBL.
- **[D31]** D. Polykovskiy, A. Zhebrak, B. Sanchez-Lengeling, S. Golovanov, O. Tatanov, S. Belyaev, R. Kurbanov, A. Artamonov, et al. Molecular Sets (MOSES): A Benchmarking Platform for Molecular Generation Models. Front. Pharmacol. 11 (2020). DOI 10.3389/fphar.2020.565644. [V, record] The benchmark on a filtered subset of ZINC.
- **[D32]** D. Flam-Shepherd, K. Zhu, A. Aspuru-Guzik. Language models can learn complex molecular distributions. Nat. Commun. 13 (2022). DOI 10.1038/s41467-022-30839-x. [V, record] String models against graph models on hard distributions.
- **[D33]** J. Arús-Pous, T. Blaschke, S. Ulander, J.-L. Reymond, H. Chen, O. Engkvist. Exploring the GDB-13 chemical space using deep generative models. J. Cheminform. 11 (2019). DOI 10.1186/s13321-019-0341-z. [V, record] A model judged by the share of an enumerated universe it reaches.
- **[D34]** R. Ramakrishnan, P. O. Dral, M. Rupp, O. A. von Lilienfeld. Quantum chemistry structures and properties of 134 kilo molecules. Sci. Data 1 (2014). DOI 10.1038/sdata.2014.22. [V, record] QM9.
- **[D35]** L. Ruddigkeit, R. van Deursen, L. C. Blum, J.-L. Reymond. Enumeration of 166 Billion Organic Small Molecules in the Chemical Universe Database GDB-17. J. Chem. Inf. Model. 52:2864–2875 (2012). DOI 10.1021/ci300415d. [V, record] The enumeration of which QM9 is a subset.
- **[D36]** R. Gómez-Bombarelli, J. N. Wei, D. Duvenaud, J. M. Hernández-Lobato, B. Sánchez-Lengeling, D. Sheberla, J. Aguilera-Iparraguirre, T. D. Hirzel, et al. Automatic Chemical Design Using a Data-Driven Continuous Representation of Molecules. ACS Cent. Sci. 4:268–276 (2018). DOI 10.1021/acscentsci.7b00572. [V, record] The character VAE and the ZINC250k set.
- **[D37]** S. H. Bertz. The first general index of molecular complexity. J. Am. Chem. Soc. 103:3599–3601 (1981). DOI 10.1021/ja00402a071. [V, record] An information-theoretic complexity of one molecule.
- **[D38]** T. Böttcher. An Additive Definition of Molecular Complexity. J. Chem. Inf. Model. 56:462–470 (2016). DOI 10.1021/acs.jcim.5b00723. [V, record] Complexity in bits, additive over atoms.
- **[D39]** S. M. Marshall, C. Mathis, E. Carrick, G. Keenan, G. J. T. Cooper, H. Graham, M. Craven, P. S. Gromski, et al. Identifying molecules as biosignatures with assembly theory and mass spectrometry. Nat. Commun. 12 (2021). DOI 10.1038/s41467-021-23258-x. [V, record] The molecular assembly index.
- **[D40]** A. Sharma, D. Czégel, M. Lachmann, C. P. Kempes, S. I. Walker, L. Cronin. Assembly theory explains and quantifies selection and evolution. Nature 622:321–328 (2023). DOI 10.1038/s41586-023-06600-9. [V, record] Assembly theory stated generally.
- **[D41]** J. Weinreich, D. Probst. Parameter-Free Molecular Classification and Regression with Gzip. ChemRxiv (2023). DOI 10.26434/chemrxiv-2023-v1s2s-v2. [V, record] Compression distance on SMILES.
- **[D42]** M. Dehmer, N. Barbarini, K. Varmuza, A. Graber. A Large Scale Analysis of Information-Theoretic Network Complexity Measures Using Chemical Structures. PLoS ONE 4:e8057 (2009). DOI 10.1371/journal.pone.0008057. [V, record] Entropy measures over chemical graphs.
- **[D43]** H. Zenil, N. A. Kiani, M.-M. Shang, J. Tegnér. Algorithmic Complexity and Reprogrammability of Chemical Structure Networks. Parallel Process. Lett. 28:1850005 (2018). DOI 10.1142/s0129626418500056. [V, record] Algorithmic complexity of chemical graphs.
- **[D44]** X. Li, D. Fourches. SMILES Pair Encoding: A Data-Driven Substructure Tokenization Algorithm for Deep Learning. J. Chem. Inf. Model. 61:1560–1569 (2021). DOI 10.1021/acs.jcim.0c01127. [V, record] Byte-pair compression of SMILES.

## 6. Courcelle's Theorem and Chemistry

### 6.1 What the Theorem Gives

Courcelle's theorem [E1; E2] says that a property definable in monadic second-order logic is recognisable on graphs of bounded treewidth, and its companion (from memory of [E2]) that the intersection of a hyperedge replacement language with a set definable in monadic second-order logic is a hyperedge replacement language. Arnborg, Lagergren and Seese [E5] extend the algorithmic side to counting and optimisation. Iosif and Zuleger [E3] characterise the context-free sets of graphs that are themselves definable in counting monadic second-order logic.

The constraints of part 4 are definable. That every atom's bonds, weighted by order, sum to at most its valence is a first-order statement when valences are bounded. That no cycle is longer than a constant, or that every ring of the chosen kind has a permitted size, is a statement of monadic second-order logic with quantification over sets of edges. The remark of part 4 therefore holds as mathematics (this report's analysis; the argument is routine).

### 6.2 Its Use in Chemistry So Far

Two uses were found. Conrado et al. [B7] invoke Courcelle's theorem to argue that descriptors such as counts of matchings and independent sets are computable in linear time on molecules, and then note that algorithms obtained from the theorem are impractical and give direct dynamic programmes. Böcker, Bui and Truss [E4] assign bond orders under valence constraints by dynamic programming over a tree decomposition, fixed-parameter tractable in the treewidth and the largest valence; this is the algorithmic content of "valence validity is recognisable at bounded treewidth" in a concrete case. Kajino [A4] obtains valence validity in a context-free graph grammar by encoding, without the theorem.

No source was found that states the closure remark for languages of molecules, or that separates the capacity of a molecular grammar from its probability law on that ground.

**The clause on SMILES needs care.** No formal proof was found that the set of valid SMILES strings is not context-free. Kajino asserts that the grammar of SMILES is context-sensitive; a 2026 paper on a "TokenSMILES" grammar was seen to say the same in a search snippet only [U]. The argument for non-context-freeness is that ring-closure labels may cross (ring 1 opens, ring 2 opens, ring 1 closes, ring 2 closes), a cross-serial dependency. But a SMILES string has finitely many ring-closure labels (one hundred in the OpenSMILES specification, from memory), so the set of labels open at a point, with the bond order and the valence bookkeeping each carries, is a finite state, and matched ring bonds are then a regular constraint intersected with the context-free nesting of branches. Bounded valence is likewise finite bookkeeping at each atom. Under the specification as it stands, valid SMILES is therefore plausibly context-free, with a very large grammar; the claim "not context-free" holds for the idealisation with unboundedly many rings open at once, and it holds of Kusner's grammar [A1] in the plain sense that this particular grammar does not enforce the constraints (this report's analysis, not a published result). The paper should state the contrast in one of these two exact forms.

### 6.3 References for Section 6

- **[E1]** B. Courcelle. The monadic second-order logic of graphs. I. Recognizable sets of finite graphs. Inf. Comput. 85:12–75 (1990). DOI 10.1016/0890-5401(90)90043-h. [V, record] The theorem.
- **[E2]** B. Courcelle, J. Engelfriet. Graph Structure and Monadic Second-Order Logic. Cambridge University Press (2012). DOI 10.1017/cbo9780511977619. [V, record] The monograph, with the closure of context-free sets under intersection with definable sets.
- **[E3]** R. Iosif, F. Zuleger. Characterizations of Monadic Second Order Definable Context-Free Sets of Graphs. Log. Methods Comput. Sci. 22(1:22) (2026). arXiv:2310.04764. [V, page] Which context-free sets of graphs are definable.
- **[E4]** S. Böcker, Q. B. A. Bui, A. Truss. Computing bond orders in molecule graphs. Theor. Comput. Sci. 412:1184–1195 (2011). DOI 10.1016/j.tcs.2010.12.063. [V, record] Valence-constrained bond orders by dynamic programming on a tree decomposition.
- **[E5]** S. Arnborg, J. Lagergren, D. Seese. Easy problems for tree-decomposable graphs. J. Algorithms 12:308–340 (1991). DOI 10.1016/0196-6774(91)90006-k. [V, record] The extension to counting and optimisation.

## 7. Semantics: Additivity, Fisher Scores and Hyperbolic Embeddings

### 7.1 Group Additivity

Benson and Buss [F1] ordered additivity rules by the size of the unit summed over (atoms, bonds, groups); Benson et al. [F2] and Cohen and Benson [F3] built the group scheme for thermochemistry, a group being a polyvalent atom with its ligands, and added corrections for ring strain and for interactions between non-neighbours. Joback and Reid [F4] is the engineering form. In the terms of part 6, a group-additive estimate is a linear functional on the vector of counts of local units, that is, a homomorphism from a commutative monoid of fragments to (ℝ, +); and Benson's corrections are, historically, the measured residual of that homomorphism, tabulated by ring and by interaction. The idea of "the residual as a measure of context-sensitivity" thus has a sixty-year-old precedent in the tables of corrections, though not under that name and not for a grammar.

Machine-learning relatives: the bag of bonds [F5], whose paper compares against sums over atoms and bonds (a search snippet of its text gives, on GDB-7 atomisation energies, mean absolute errors of 15.1 kcal/mol for dressed atoms, 9.9 for a sum over bonds and 1.5 for the bag of bonds with a Laplacian kernel; the page was not opened); fragment-based descriptors with error cancellation [F6]; a self-improving thermochemistry model built on group additivity [F7]; and group contributions combined with graph neural networks [F8]. No head-to-head evaluation of Benson's scheme on QM9 was found.

### 7.2 Fisher Scores of Grammars

The Fisher kernel (Jaakkola and Haussler [F9]) maps an object to the gradient of its log-likelihood under a generative model. For a probabilistic context-free grammar with a unique derivation, the gradient with respect to a rule's probability is the rule's count divided by its probability, so the Fisher score is a reweighted vector of rule counts (from memory; the computation is elementary). The Fisher kernel of the grammar is then a weighted bag-of-rules kernel, in the same family as the tree kernels of Collins and Duffy [F13] restricted to fragments of depth one, and group additivity is a linear functional on the same vector. With latent derivations the score is a vector of expected counts, and the marginalised kernels of Tsuda, Kin and Asai [F10] and the graph kernels of Kashima, Tsuda and Inokuchi [F11] are the general form. Nicotra, Micheli and Starita [F12] define a Fisher kernel for trees from a hidden tree Markov model. No Fisher kernel of a graph grammar on molecules was found.

The consequence for part 6 is that the Fisher embedding and the additive semantics are two readings of one count vector, and neither adds information that a bag of labelled simplices lacks, unless the model is context-sensitive (then the score has coordinates for contexts) or latent (then it has expected counts). The information geometry is of interest chiefly for the weighting it supplies.

### 7.3 Hyperbolic Embeddings

Poincaré embeddings [F14] and Sarkar's construction [F15] embed trees in hyperbolic space with low distortion. For molecules, Yu, Visweswaran and Batmanghelich [F16] embed drugs in hyperbolic space with a hierarchy of drug classes, and Qu and Zou [F17] build a hyperbolic generative model that includes a junction-tree model of molecules. Guo et al. [A8] induce a geometry on molecules from a grammar and predict properties by diffusion over it; this is the closest work to "a geometry of molecules from a grammar". No hyperbolic embedding of derivation trees of a molecular grammar was found, and none compared with a Fisher embedding.

### 7.4 References for Section 7

- **[F1]** S. W. Benson, J. H. Buss. Additivity Rules for the Estimation of Molecular Properties. Thermodynamic Properties. J. Chem. Phys. 29:546–572 (1958). DOI 10.1063/1.1744539. [V, record] The hierarchy of additivity rules.
- **[F2]** S. W. Benson, F. R. Cruickshank, D. M. Golden, G. R. Haugen, H. E. O'Neal, A. S. Rodgers, R. Shaw, R. Walsh. Additivity rules for the estimation of thermochemical properties. Chem. Rev. 69:279–324 (1969). DOI 10.1021/cr60259a002. [V, record] The group scheme and its corrections.
- **[F3]** N. Cohen, S. W. Benson. Estimation of heats of formation of organic compounds by additivity methods. Chem. Rev. 93:2419–2438 (1993). DOI 10.1021/cr00023a005. [V, record] The mature scheme.
- **[F4]** K. G. Joback, R. C. Reid. Estimation of pure-component properties from group-contributions. Chem. Eng. Commun. 57:233–243 (1987). DOI 10.1080/00986448708960487. [V, record] Group contributions for engineering properties.
- **[F5]** K. Hansen, F. Biegler, R. Ramakrishnan, W. Pronobis, O. A. von Lilienfeld, K.-R. Müller, A. Tkatchenko. Machine Learning Predictions of Molecular Properties: Accurate Many-Body Potentials and Nonlocality in Chemical Space. J. Phys. Chem. Lett. 6:2326–2331 (2015). DOI 10.1021/acs.jpclett.5b00831. [V, record] The bag of bonds, with additive baselines.
- **[F6]** E. M. Collins, K. Raghavachari. Effective Molecular Descriptors for Chemical Accuracy at DFT Cost: Fragmentation, Error-Cancellation, and Machine Learning. J. Chem. Theory Comput. 16:4938–4950 (2020). DOI 10.1021/acs.jctc.0c00236. [V, record] Fragment counts as descriptors.
- **[F7]** Y.-P. Li, K. Han, C. A. Grambow, W. H. Green. Self-Evolving Machine: A Continuously Improving Model for Molecular Thermochemistry. J. Phys. Chem. A 123:2142–2152 (2019). DOI 10.1021/acs.jpca.8b10789. [V, record] Thermochemistry beyond group additivity.
- **[F8]** A. R. N. Aouichaoui, F. Fan, S. S. Mansouri, J. Abildskov, G. Sin. Combining Group-Contribution Concept and Graph Neural Networks Toward Interpretable Molecular Property Models. J. Chem. Inf. Model. 63:725–744 (2023). DOI 10.1021/acs.jcim.2c01091. [V, record] Group contributions inside a neural model.
- **[F9]** T. S. Jaakkola, D. Haussler. Exploiting Generative Models in Discriminative Classifiers. Advances in Neural Information Processing Systems 11 (1998). [V, page] The Fisher kernel.
- **[F10]** K. Tsuda, T. Kin, K. Asai. Marginalized kernels for biological sequences. Bioinformatics 18:S268–S275 (2002). DOI 10.1093/bioinformatics/18.suppl_1.s268. [V, record] Kernels from expected counts under a latent model; the Fisher kernel as a case.
- **[F11]** H. Kashima, K. Tsuda, A. Inokuchi. Kernels for Graphs. In Kernel Methods in Computational Biology, MIT Press (2004), pp. 155–170. DOI 10.7551/mitpress/4057.003.0010. [V, record] Marginalised kernels on labelled graphs, applied to molecules.
- **[F12]** L. Nicotra, A. Micheli, A. Starita. Fisher kernel for tree structured data. IJCNN 2004, pp. 1917–1922. DOI 10.1109/ijcnn.2004.1380905. [V, record] A Fisher kernel from a generative model of trees.
- **[F13]** M. Collins, N. Duffy. Convolution Kernels for Natural Language. Advances in Neural Information Processing Systems 14 (2002), pp. 625–632. [V, record] Tree kernels counting shared fragments of parses.
- **[F14]** M. Nickel, D. Kiela. Poincaré Embeddings for Learning Hierarchical Representations. NeurIPS 2017. arXiv:1705.08039. [V, page] Hyperbolic embeddings of hierarchies.
- **[F15]** R. Sarkar. Low Distortion Delaunay Embedding of Trees in Hyperbolic Plane. Graph Drawing 2011, LNCS, pp. 355–366. DOI 10.1007/978-3-642-25878-7_34. [V, record] Trees embed in the hyperbolic plane with small distortion.
- **[F16]** K. Yu, S. Visweswaran, K. Batmanghelich. Semi-supervised Hierarchical Drug Embedding in Hyperbolic Space. J. Chem. Inf. Model. 60:5647–5657 (2020). DOI 10.1021/acs.jcim.0c00681. arXiv:2006.00986. [V, page; V, record] Molecules in hyperbolic space under a drug hierarchy.
- **[F17]** E. Qu, D. Zou. Autoencoding Hyperbolic Representation for Adversarial Generation. arXiv:2201.12825 (2022). [V, page] A hyperbolic generative model with a junction-tree model of molecules.

## 8. Claim by Claim

| # | Claim | Closest prior work | Verdict | Evidence |
|---|---|---|---|---|
| 1 | A molecule as a stacked simplicial complex of width at most 3: one atom to a simplex, real and virtual edges, a canonical word by canonical labelling and a constrained minimum-degree elimination order | Partial 3-trees and their canonical representations [B20, B22, B25]; grammars from tree decompositions of molecules [A4, A5]; clique trees of triangulated molecules [A10]; a spanning tree with ring-closing edges [B17] | **Partly known.** The mathematics is classical; the normal form for molecules (bounded width, one atom to a rule, rings factored into triangles on virtual edges, a canonical word) was not found | In [A4] a ring's bag is the whole ring; in [A5] cycles of five or more are kept whole; [A10] merges cliques into motifs; none bounds the width. Treewidth at most 3 covers all but one of 9,712 LIGAND compounds [B3, B4] and, by a snippet, 99.99% of ZINC [B6] |
| 2 | A probabilistic context-free grammar: nonterminal a labelled face, production a labelled simplex; a multitype branching process; a hyperedge replacement grammar of bounded rank | Aguiñaga et al. [B10, B11]; Kraev and Harley [A5]; Mosbah [D11]; Oates et al. [D12] | **Known in substance.** New only in the alphabet and in the labelling of nonterminals | [B10] reads rules off a clique tree and samples by count; [A5] does it for molecules. The branching-process reading is Booth and Thompson's [D20] |
| 3 | A context-sensitive model reading remaining valence, the length of the ring a closure would make, and the parent simplex | Parent conditioning in [A5] and [D23]; latent refinements [B12]; valence as carried state in [A2, A3, B17] and by encoding in [A4]; contextual hyperedge replacement [D14, D15]; a context-sensitive motif grammar [A9] | **Partly known.** Parent and valence are known; ring-length context in a grammar's rule probabilities appears new | [A5] conditions on parent rule and position; [A4] has valence without context; no grammar found conditions on ring length |
| 4 | By Courcelle's theorem, valence validity and bounded ring size are context-free at bounded treewidth though not for SMILES; context changes the law, not the capacity | Courcelle [E1, E2]; Iosif and Zuleger [E3]; Böcker et al. [E4]; Conrado et al. [B7]; Kajino's encoding [A4] | **Apparently new as a statement about molecules; elementary as mathematics.** The clause on SMILES is not established | No source states the closure remark for molecular languages. No proof was found that valid SMILES is not context-free, and with finitely many ring labels it plausibly is (§6.2) |
| 5 | Evaluation by held-out bits per molecule along a ladder; coverage; validity, uniqueness, novelty; the Perron root; on QM9 and sets like ZINC | Held-out likelihood of latent-variable grammars [B12]; bits per molecule for language models [D25]; coverage in [A4]; validity, uniqueness and novelty everywhere; subcriticality by theorem [D21, D22] | **Methods known one by one; their application to a molecular grammar, and the ladder in bits, appear new** | No molecular graph grammar found reports a code length. The Perron root of a grammar estimated by relative frequency is below one by [D22] |
| 6 | Semantics as a homomorphism from derivations to (ℝ, +) after Benson, the residual as context-sensitivity; Fisher-score embedding against hyperbolic embeddings of derivation trees | Group additivity and its corrections [F1, F2, F3]; additive baselines in [F5]; the Fisher kernel and its relatives [F9, F10, F12, F13]; grammar-induced geometry [A8]; hyperbolic molecular embeddings [F16, F17] | **Components known; the combination appears new and is incremental** | The Fisher score of a grammar with unique derivations is a reweighted count vector, on which additivity is a linear functional (§7.2). No Fisher kernel of a molecular grammar and no hyperbolic embedding of its derivations was found |

## 9. Benchmarks and Numbers for Comparison

### 9.1 Code Length

- **The uniform code on an enumerated set** (this report's arithmetic). QM9 is a subset of the enumeration GDB-17 [D34, D35] with about 134 thousand molecules; with the count usually quoted, 133,885, a code that knows the set spends log₂ 133,885 ≈ 17.03 bits per molecule. For ZINC250k (about 250 thousand molecules) the figure is about 17.9 bits, and for MOSES (about 1.9 million) about 20.9 bits. A model that generalises will spend more than this on a held-out molecule of the same set; the excess is the price of the mass it places outside the set. On QM9 this floor is the natural reference, since the set is exhaustive under its constraints.
- **Chemical language models** (Balaji et al. [D25], text read): bits per molecule at 32 million parameters are 25.6 on MOSES, 33.2 on ChEMBL, 48.1 on PubChem and 51.5 on ZINC-22. On PubChem SMILES the figure falls from 71.5 (0.5 million parameters) through 48.1 (32 million) to 45.0 (1 billion). SELFIES has the lowest bits per token and a higher code length per molecule than SMILES.
- **Graph diffusion** (DiGress [D26], text read): a variational bound on the negative log-likelihood of 69.6 ± 1.5 on QM9 with implicit hydrogens, 129.7 on QM9 with explicit hydrogens, 205.2 on MOSES and 308.1 on GuacaMol. The unit is not stated, and the bound is over ordered labelled graphs; these figures are not comparable with a code on canonical descriptions and should be quoted only with that caveat.

A grammar of labelled simplices fitted to MOSES would be judged against 25.6 bits per molecule. To compare, stereochemistry must be removed from both sides, since the grammar codes constitution only.

### 9.2 QM9: Validity, Uniqueness, Novelty

Novelty on QM9 is not a merit: the set is an exhaustive enumeration, so a novel molecule lies outside the constraints that define it. DiGress's authors make the point and report 33.4% novelty outside their main table; Huang et al. note that QM9 and MOSES are near saturation.

| Source | Model | Valid % | Unique % | Novel % | Other |
|---|---|---|---|---|---|
| [D29] | CharacterVAE | 10.3 | 67.5 | 90.0 | |
| [D29] | GrammarVAE | 60.2 | 9.3 | 80.9 | |
| [D29] | GraphVAE | 55.7 | 76.0 | 61.6 | |
| [D29] | MolGAN | 98.1 | 10.4 | 94.2 | |
| [D26] | Set2GraphVAE | 59.9 | 93.8 | | |
| [D26] | SPECTRE | 87.3 | 35.7 | | |
| [D26] | GraphNVP | 83.1 | 99.2 | | |
| [D26] | GDSS | 95.7 | 98.5 | | |
| [D26] | DiGress | 99.0 | 96.2 | 33.4 | NLL 69.6 |
| [A11] | MiCaM | 99.93 | 93.89 | 83.25 | FCD 1.045 |
| [A11] | MoFlow | 91.36 | 98.65 | 94.72 | FCD 4.467 |
| [A11] | GDSS | 95.72 | 98.46 | 86.27 | FCD 2.900 |
| [A11] | DiGress | 99.19 | 96.87 | 71.69 | FCD 0.279 |
| [A11] | DeFoG | 100 | 96.61 | 72.57 | FCD 0.268 |
| [A11] | HOG-Diff | 98.74 | 97.14 | 75.12 | FCD 0.172 |
| [A11] | MHG-VAE (Kajino's grammar) | 99.96 | 94.41 | 86.81 | FCD 1.534 |
| [A11] | HGR-VAE (RSG lifting) | 100 | 96.59 | 73.15 | FCD 0.110 |
| [A11] | training set (reference) | | | | FCD 0.074 |

The rows from [A11] are its Supplementary Table 9; the protocols of the three sources differ, and their rows should not be mixed in one comparison.

### 9.3 ZINC and ZINC250k

- **Kajino's Table 1** [A4] (reconstruction % / valid samples from the prior %): CVAE 44.6 / 0.7; GVAE 53.7 / 7.2; SD-VAE 76.2 / 43.5; JT-VAE 76.7 / 100; MHG-VAE 94.8 / 100.
- **Grammar size and coverage** [A4]: 2,031 production rules (1,424 starting rules), 25 rules per molecule on average, 99.68% of 5,000 test molecules parseable. These are the figures for part 5's "coverage by the learned rule set"; a bounded simplex alphabet should give far fewer rules, and the paper should report the count.
- **ZINC250k in [A11]** (Supplementary Table 10; valid / unique / novel %, FCD): MHG-VAE 100 / 99.19 / 100, 5.219; DiGress 94.99 / 99.97 / 99.99, 3.482; DeFoG 99.22 valid, 99.99 on a second metric as extracted, 1.425; HGR-VAE (RSG) 100 / 100 / 99.99, 0.726; HGR with latent diffusion (RSG), FCD 0.595; training-set reference FCD 0.201.

### 9.4 MOSES

DiGress's Table 3 [D26] (valid / unique / novel %, FCD): VAE 97.7 / 99.8 / 69.5, 0.57; JT-VAE 100 / 100 / 99.9 (filters 97.8), 1.00; GraphINVENT 96.4 / 99.8, 1.22; DiGress 85.7 / 100 / 95.0, 1.19.

### 9.5 GuacaMol

- **DiGress's Table 4** [D26] (valid / unique / novel %, KL score, FCD score): LSTM on SMILES 95.9 / 100 / 91.2, 99.1, 91.3; NAGVAE 92.9 / 95.5 / 100, 38.4, 0.9; MCTS 100 / 100 / 95.4, 82.2, 1.5; DiGress 85.2 / 100 / 99.9, 92.9, 68.0.
- **Kraev and Harley's Table 1** [A5], the only distributional numbers for a probabilistic molecular hypergraph grammar (no priors / unconditional priors / conditional priors / with a discriminator): validity 1 / 1 / 1 / 1; uniqueness 0.96 / 0.71 / 0.85 / 0.9987; novelty 0.96 / 0.70 / 0.81 / 0.9946; KL score 0.20 / 0.59 / 0.71 / 0.79; FCD score 2 × 10⁻⁵ / 0.01 / 0.0531 / 0.118. The grammar's own law (the second and third columns) is far from the data by the FCD score; this is the figure a probabilistic simplex grammar must beat to claim a better law.

### 9.6 Small Data

DEG's Table 1 [A7], isocyanates (valid / unique %, diversity, Chamfer, retrosynthesis score %, membership %): JT-VAE 100 / 5.8, 0.72, 0.85, 5.50, 66.5; HierVAE 100 / 99.6, 0.83, 0.76, 1.85, 0.05; MHG 100 / 75.9, 0.88, 0.83, 2.97, 12.1; STONED 100 / 100, 0.85, 0.86, 5.63, 79.8; DEG 100 / 100, 0.86, 0.87, 27.2, 96.3. GraphNVP is 0.16% valid. For acrylates and chain extenders DEG's retrosynthesis scores are 43.9% and 67.5% and its membership 69.6% and 93.5%. The later papers of the family [A9, A10] use the same sets with HOPV and PTC; the figures of [A10] were extracted poorly from its PDF and are not quoted here.

### 9.7 Treewidth Coverage

All but one of 9,712 LIGAND compounds have treewidth at most 3 ([B3], as reported in [B4], snippet); 99.99% of about 16.5 million ZINC graphs have treewidth at most 3 ([B6], snippet); of more than 113 million PubChem molecules more than 99.9% have heuristic width at most 5, with mean 1.97 and maximum 28 ([B7], text read). The paper should report its own exact figures at width 3 for each set it uses, with and without the constraint that every eliminated atom keep a real bond.

### 9.8 Additive Baselines for Properties

On GDB-7 atomisation energies, mean absolute errors of 15.1 kcal/mol (dressed atoms), 9.9 (sum over bonds) and 1.5 (bag of bonds, Laplacian kernel) are attributed to [F5] by a search snippet; the page should be opened before the numbers are quoted. They are the scale against which a homomorphism on simplex counts would be read: the grammar's units are richer than bonds and poorer than Benson's groups in some cases, richer in others.

## 10. Searches without Result

The following were looked for and not found. Absence in a search of two days is evidence, not proof.

1. A generative model of molecules built explicitly on partial k-trees, k-tree elimination, or the gluing of simplices along faces.
2. A grammar whose alphabet is simplices, for molecules or as an object of formal language theory, beyond the theory of k-trees and of hyperedge replacement at bounded rank.
3. A statement that valence or ring-size constraints are definable in monadic second-order logic and therefore preserved in hyperedge replacement languages of molecules.
4. A formal proof that the set of valid SMILES strings is not context-free.
5. Rule probabilities in a molecular grammar conditioned on the length of the ring a closure would make.
6. A held-out code length, in bits per molecule or any other unit, for a molecular graph grammar.
7. The exact share of PubChem or of ChEMBL with treewidth at most 3 (PubChem only at width 5; ChEMBL not at all).
8. Benson's group additivity evaluated head to head on QM9.
9. A Fisher kernel or Fisher score of a probabilistic context-free grammar or graph grammar applied to molecules.
10. A hyperbolic embedding of the derivation trees of a molecular grammar.
11. Group additivity formulated as a homomorphism from the derivations of a grammar.
12. Induction of a graph grammar by minimum description length (SUBDUE, graph Re-Pair) evaluated on molecular generation benchmarks.

Leads that could not be confirmed: a November 2026 manuscript on preprints.org on the Fisher–Rao geometry of probabilistic grammars appeared in a search and its page was blocked [U]; a system named TOPOGRAM was not confirmed to exist; the OpenReview page of [A11] and the full texts of [B4] and [B6] could not be opened.

## 11. Consequences for the Design

These are the facts from the survey that should change the design or the writing. Items marked as analysis are this report's own.

1. **QM9 is an enumeration.** Report code length against the floor of 17.03 bits per molecule, do not present novelty there as a merit, and treat QM9 as the place where the ladder is cheap to run, not as the benchmark. Use MOSES (reference 25.6 bits per molecule for a language model [D25]), ZINC250k and ChEMBL for comparison with others.
2. **Compare like with like in bits.** A code on canonical derivations is comparable with a language model's code on a given string, not with a diffusion model's bound. Strip stereochemistry on both sides. Fix one Kekulé form canonically, or code aromatic bonds as such; otherwise two Kekulé forms of one molecule are two words and the code pays for the choice (analysis).
3. **Say what the probability is a probability of.** If the model can generate non-canonical derivations, the probability of the canonical derivation is a lower bound on the molecule's probability, and mass leaks to duplicates. Either restrict generation to canonical derivations and renormalise, or report the code as an upper bound and estimate the leak (analysis).
4. **Valence is free in Kajino's encoding and is not free here.** With atoms as hyperedges, an atom is made by one rule that carries all its bonds. With atoms as vertices, an atom may lie on several pending faces, and its remaining valence is shared among them. Two designs follow: split the budget among the faces when they are created (the nonterminal carries its share; the model stays a branching process with exact normalisation, and Courcelle's theorem says this is always possible), or read the global state (simpler, but the law then depends on the order of derivation and is no longer a branching process). The same fork exists for ring length. The paper should say which it takes; the first gives the cleaner theory (analysis).
5. **The whole ladder is context-free in capacity, by the paper's own remark.** Parent, capped ring length and remaining valence are all finite-valued, so each rung is a refinement of nonterminals in the sense of parent annotation [D23] and of latent-variable grammars [B12]. Call the rungs refinements or history-based models where that is what they are, and reserve "context-sensitive" for conditions that read state not carried in the nonterminal.
6. **The Perron root is below one by theorem** for a grammar estimated by relative frequency [D22]. Report it as a description of the size law, and look for near-criticality under smoothing, under extrapolation to larger molecules, and in the variants that are not branching processes.
7. **Width 3 leaves a residue, and a heuristic can enlarge it.** Use Arnborg and Proskurowski's reduction rules [B22] or an exact search in place of plain minimum degree, cite their canonical representations [B25], and report the share of each dataset covered, with and without the real-bond constraint, which may itself cost width (§3.3).
8. **Cite and compare with the two overlooked precedents.** Kraev and Harley [A5] for parent-conditioned probabilities on a molecular hypergraph grammar (their FCD scores in §9.5 are the mark to beat), and Wang et al. [B12] for refinement by latent states and evaluation by held-out likelihood.
9. **Differentiate from the higher-order grammar of October 2026** [A11] in the first page: simplices of a chordal completion against motif cells; a bounded width with a stated residue; an explicit probability law measured in bits. Use its tables (§9.2, §9.3) as the current baselines, including its figures for Kajino's grammar.
10. **State the SMILES contrast exactly.** Either "the grammar of [A1] does not enforce these constraints" or "in the idealisation with unboundedly many open rings, valid SMILES is not context-free"; not the unqualified claim (§6.2).
11. **Name the advantage that is real.** A finite alphabet given in advance, in which every ring of any size is a sequence of triangles on virtual edges, where Kajino's grammar needs a rule for each ring skeleton and loses 0.32% of test molecules to unseen rules. The number of labelled simplices actually used, and the coverage of held-out molecules, are the two figures that show it.
12. **Position the semantics modestly.** The additive reading and the Fisher score are two readings of one count vector (§7.2); Benson's corrections are the classical residual. The new content is the measured residual by rung of the ladder, property by property, and it should be presented as that.
