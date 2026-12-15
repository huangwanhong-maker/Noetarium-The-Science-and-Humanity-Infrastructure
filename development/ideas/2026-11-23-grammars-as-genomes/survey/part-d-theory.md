# Part D. Theory Relevant to the Formal Model

Status: `draft`. Activity: research. Compiled 2026-11-23. BibTeX: [part-d-theory.bib](part-d-theory.bib).

Every entry was checked against its registry on 2026-11-23: DOIs against the Crossref REST API (`api.crossref.org/works/<DOI>`), arXiv identifiers against the DataCite record of their arXiv DOI (`10.48550/arXiv.<id>`) and, for one entry, the arXiv export API; the two entries without a DOI (Chi and Geman 1998; Chi 1999) against the ACL Anthology's own records. A title was accepted when at least 60% of its words matched the registry's title. Sixty-six DOI and arXiv entries matched in full; Hutter (2005) matched in part because the registry misspells "Intelligence", and Boden (2004) fell below the threshold because the registry omits the subtitle of the second edition, and both were then confirmed by hand on authors, publisher and year; the two ACL Anthology records matched in full. All 70 are marked [V]. No identifier here was written from memory without a registry check.

## 1. Scope

This part gathers the theory on which the formal model of "grammars as genomes" can stand. The model evolves a compact generative material (a weighted grammar) that a costly development expresses as a project; it defines the generativity of a grammar as the expectation, under the grammar's own distribution, of the product new × holds × own; it argues that compactness is necessary and insufficient for generativity; it bounds the debt of generativity visible in outputs by a divergence between histories; and it treats the expected cost of re-deriving a phenotype after a rule mutation. The survey covers six bodies of theory, each matched to one of these claims: algorithmic information and the simplicity bias of genotype-phenotype maps (for compactness and the shape of a grammar's distribution); description length, compression and grammar-based codes (for compactness as a code length and its relation to generalisation); evolvability, novelty, quality-diversity and open-endedness (for "new" and for the limits of evolving generative material); the consistency of stochastic grammars and the computability of divergences between them, with the data processing inequality (for the definition of generativity and the debt bound); staged and cost-aware evaluation, incremental computation and seeding by address (for the cost proposition); and the evaluation of novelty and value in computational creativity (for "new", "holds" and "own"). Each entry says what the work establishes and where it bears on the model. Section 16 separates what the model can cite from what it must prove, and lists the results that complicate the thesis.

## 2. Kolmogorov Complexity Relative to a Machine

- [V] Solomonoff, R. J. (1964). A formal theory of inductive inference. Part I. Information and Control 7(1):1-22. doi:10.1016/S0019-9958(64)90223-2
  Defines a universal a priori probability of a sequence through the programs of a universal machine that produce it, and shows that predictions change with the choice of machine only by a bounded factor. It is the earliest form of the idea the model rests on: probability concentrated on what short descriptions generate.

- [V] Kolmogorov, A. N. (1968). Three approaches to the quantitative definition of information. International Journal of Computer Mathematics 2(1-4):157-168. doi:10.1080/00207166808803030
  The English reprint of the 1965 paper: it defines the complexity of an object relative to a description method and proves that asymptotically optimal methods exist, unique up to an additive constant (the invariance theorem). The model's compactness |G| is a complexity relative to a fixed machine (the grammar formalism with its development); this entry fixes what "relative to a machine" means and why the constant is harmless only asymptotically.

- [V] Zvonkin, A. K. and Levin, L. A. (1970). The complexity of finite objects and the development of the concepts of information and randomness by means of the theory of algorithms. Russian Mathematical Surveys 25(6):83-124. doi:10.1070/RM1970v025n06ABEH001269
  Introduces the universal enumerable semimeasure (the a priori probability) and relates its negative logarithm to complexity, the origin of the coding theorem later made exact for prefix complexity. The simplicity-bias bounds of Section 4 are computable, bounded versions of this relation.

- [V] Li, M. and Vitányi, P. (2019). An Introduction to Kolmogorov Complexity and Its Applications, 4th edn. Springer, Texts in Computer Science. doi:10.1007/978-3-030-11298-1
  The standard reference for the invariance theorem, prefix complexity, the coding theorem, incompressibility by counting, the uncomputability of K, two-part codes, resource-bounded complexity and logical depth. The model can cite from it the counting argument (fewer than 2^n descriptions are shorter than n bits), the basis of any proof that compactness is necessary for outputs that are both many and new.

- [V] Levin, L. A. (1984). Randomness conservation inequalities; information and independence in mathematical theories. Information and Control 61(1):15-37. doi:10.1016/S0019-9958(84)80060-1
  Proves that algorithmic mutual information grows under deterministic or randomised processing by at most a term for the complexity of the processing. It is the algorithmic counterpart of the data processing inequality and offers an individual-history version of the model's debt bound, at the price of uncomputability.

- [V] Lempel, A. and Ziv, J. (1976). On the complexity of finite sequences. IEEE Transactions on Information Theory 22(1):75-81. doi:10.1109/TIT.1976.1055501
  Defines a computable complexity of a finite sequence as the number of new phrases in an exhaustive parsing. It is the estimator used by Dingle et al. (2018) and a candidate computable stand-in for the model's compactness and novelty measures.

## 3. Depth, Effective Complexity and Algorithmic Statistics

- [V] Bennett, C. H. (1990; first published 1988). Logical depth and physical complexity. In R. Herken (ed.), The Universal Turing Machine: A Half-Century Survey, Oxford University Press, 227-258. doi:10.1093/oso/9780198537748.003.0008
  Defines the logical depth of an object as the running time of its near-shortest programs and proves a slow-growth law: depth arises quickly only with small probability. A phenotype expressed by a costly development from a compact grammar is a deep object in this sense, so the model's premise has a precise name, and the slow-growth law limits how far any cheap evaluation can stand in for development.

- [V] Gell-Mann, M. and Lloyd, S. (1996). Information measures, effective complexity, and total information. Complexity 2(1):44-52. doi:10.1002/(SICI)1099-0526(199609/10)2:1<44::AID-CPLX10>3.0.CO;2-X
  Splits the information in an entity into its effective complexity (the algorithmic information of its regularities, the ensemble in which it is typical) and the entropy of that ensemble. Effective complexity is low for very regular and for random entities alike, which gives the model a ready argument for insufficiency: a compact grammar of noise maximises entropy and yields nothing that holds.

- [V] Vereshchagin, N. K. and Vitányi, P. M. B. (2004). Kolmogorov's structure functions and model selection. IEEE Transactions on Information Theory 50(12):3265-3290. doi:10.1109/TIT.2004.838346
  Shows that for individual data the best-fitting model under a complexity budget, the two-part MDL model and the model of least randomness deficiency coincide in a precise sense, that the structure function can take almost any shape, and that it is uncomputable. It is the algorithmic form of the model's trade-off between the size of a grammar and the fit of what it generates, with the warning that the trade-off curve cannot be computed in general.

## 4. Simplicity Bias and the Structure of Genotype-Phenotype Maps

- [V] Dingle, K., Camargo, C. Q. and Louis, A. A. (2018). Input-output maps are strongly biased towards simple outputs. Nature Communications 9:761. doi:10.1038/s41467-018-03101-6
  Derives and tests an upper bound P(x) ≤ 2^(−a K̃(x) − b) on the probability that a random input yields output x, for computable maps of limited complexity with many inputs, K̃ being a Lempel-Ziv estimate; the examples range from RNA secondary structure to systems of differential equations. For the model, an expectation under a compact generator's distribution is dominated by low-complexity outputs.

- [V] Johnston, I. G., Dingle, K., Greenbury, S. F. et al. (2022). Symmetry and simplicity spontaneously emerge from the algorithmic nature of evolution. Proceedings of the National Academy of Sciences 119(11):e2113883119. doi:10.1073/pnas.2113883119
  Applies the coding theorem to developmental maps (protein complexes as self-assembling polyominoes, RNA secondary structures and further maps) and shows that random mutation proposes phenotypes with short descriptions, symmetric ones among them, exponentially more often, before selection acts. It supports the thesis that evolving a compact generative material biases variation towards structured outputs, and warns that the bias operates whatever those outputs are worth.

- [V] Schaper, S. and Louis, A. A. (2014). The arrival of the frequent: how bias in genotype-phenotype maps can steer populations to local optima. PLoS ONE 9(2):e86635. doi:10.1371/journal.pone.0086635
  Shows that phenotypes with large neutral sets arrive so much sooner that populations fix them even when rarer phenotypes are fitter. A grammar's own distribution can likewise steer search to frequent, simple outputs; the model's "new" factor has to be weighted so as to counter this bias.

- [V] Schuster, P., Fontana, W., Stadler, P. F. and Hofacker, I. L. (1994). From sequences to shapes and back: a case study in RNA secondary structures. Proceedings of the Royal Society B 255(1344):279-284. doi:10.1098/rspb.1994.0040
  Establishes for RNA that few shapes are common, that the sequences folding into a common shape form neutral networks that percolate sequence space, and that every common shape lies within a small radius of any sequence (shape space covering). It is the prototype of a many-to-one map whose redundancy makes most mutations neutral and keeps innovations near; rule mutations of a grammar have the same structure.

- [V] Wagner, A. (2008). Robustness and evolvability: a paradox resolved. Proceedings of the Royal Society B 275(1630):91-100. doi:10.1098/rspb.2007.1137
  Shows on RNA that robustness lowers evolvability per genotype, while robust phenotypes, having large neutral networks, reach more distinct phenotypes in their neighbourhoods. It suggests that "holds" (robustness under mutation) and "new" can both be served when they are measured per phenotype across the neutral set of grammars expressing it.

- [V] Wagner, A. (2011). The Origins of Evolutionary Innovations: A Theory of Transformative Change in Living Systems. Oxford University Press. doi:10.1093/acprof:oso/9780199692590.001.0001
  Synthesises genotype networks across metabolic networks, regulatory circuits and macromolecules: large connected sets of genotypes with one phenotype whose neighbourhoods differ, so that innovation arises by neutral drift followed by a step. The set of grammars expressing the same project is a genotype network in this sense, and the book supplies the vocabulary and the regularities to test for.

- [V] Ahnert, S. E. (2017). Structural properties of genotype-phenotype maps. Journal of the Royal Society Interface 14(132):20170275. doi:10.1098/rsif.2017.0275
  Reviews properties shared by RNA, protein-assembly and regulatory maps: redundancy, bias in phenotype frequencies, robustness growing with the logarithm of frequency, genetic correlations and shape space covering. It is a checklist of what the grammar-to-project map must be measured for before biological results are borrowed.

## 5. Generative Encodings and Grammars as Genomes

- [V] Hornby, G. S. and Pollack, J. B. (2002). Creating high-level components with a generative representation for body-brain evolution. Artificial Life 8(3):223-246. doi:10.1162/106454602320991837
  Evolves L-systems that develop into robot bodies and their controllers, and finds that the generative representation yields fitter designs, with reused modules, sooner than a direct encoding. It is the closest empirical precedent of the thesis: evolve a grammar expressed by development, in place of the artefact.

- [V] Clune, J., Stanley, K. O., Pennock, R. T. and Ofria, C. (2011). On the performance of indirect encoding across the continuum of regularity. IEEE Transactions on Evolutionary Computation 15(3):346-367. doi:10.1109/TEVC.2010.2104157
  Shows that an indirect encoding (HyperNEAT) outperforms direct encodings on regular problems, loses its advantage as regularity falls, and that a hybrid refining indirectly found solutions by direct edits does best on irregular problems. A direct qualification of the thesis: compact generative material pays where the project is regular, and its irregular residue may need direct editing.

- [V] O'Neill, M. and Ryan, C. (2001). Grammatical evolution. IEEE Transactions on Evolutionary Computation 5(4):349-358. doi:10.1109/4235.942529
  Maps variable-length integer genomes to programs by choosing a grammar's productions codon by codon, keeping the search space apart from the solution space. It is the converse arrangement to the thesis (a fixed grammar and an evolving sequence of choices), and the origin of the locality results below.

- [V] Rothlauf, F. and Oetzel, M. (2006). On the locality of grammatical evolution. In Genetic Programming (EuroGP 2006), LNCS 3905, Springer, 320-330. doi:10.1007/11729976_29
  Measures how far a one-codon mutation moves the phenotype in grammatical evolution and finds low locality: many mutations are neutral and many others change the phenotype greatly. For the model's cost proposition, variation acting high in a derivation turns small changes of genotype into large redevelopments.

- [V] Hu, T., Payne, J. L., Banzhaf, W. and Moore, J. H. (2012). Evolutionary dynamics on multiple scales: a quantitative analysis of the interplay between genotype, phenotype, and fitness in linear genetic programming. Genetic Programming and Evolvable Machines 13(3):305-337. doi:10.1007/s10710-012-9159-4
  Enumerates the genotype-phenotype-fitness map of a small linear genetic programming system and measures neutral networks, robustness and evolvability at each level, recovering Wagner's relation between robustness and evolvability in a computational setting. A template for measuring the grammar-to-project map exhaustively on small cases.

## 6. Description Length, Compression and Generalisation

- [V] Rissanen, J. (1978). Modeling by shortest data description. Automatica 14(5):465-471. doi:10.1016/0005-1098(78)90005-5
  Introduces the choice of the model that minimises the total code length of model and data. The model's compactness is the first part of such a code; MDL is the established principle by which compact models generalise when they also fit.

- [V] Barron, A., Rissanen, J. and Yu, B. (1998). The minimum description length principle in coding and modeling. IEEE Transactions on Information Theory 44(6):2743-2760. doi:10.1109/18.720554
  Reviews two-part, mixture and normalised maximum likelihood codes, their (k/2) log n asymptotics, and their links with Bayesian inference and prediction. It gives the model citable code lengths for weighted grammars with continuous parameters.

- [V] Grünwald, P. D. (2007). The Minimum Description Length Principle. MIT Press. doi:10.7551/mitpress/4643.001.0001
  A comprehensive treatment of crude and refined MDL, with consistency results and the hazards of arbitrary codes for a model class. It bears on defining |G| so that comparisons between grammars are independent of an arbitrary encoding.

- [V] Hutter, M. (2005). Universal Artificial Intelligence: Sequential Decisions Based on Algorithmic Probability. Springer. doi:10.1007/b138233
  Builds a universal agent (AIXI) on Solomonoff's prior and proves optimality results that are incomputable. It shows how far the compression view of generalisation reaches in principle, and so which computable approximation the model has to accept.

- [V] Schmidhuber, J. (1997). Discovering neural nets with low Kolmogorov complexity and high generalization capability. Neural Networks 10(5):857-873. doi:10.1016/S0893-6080(96)00127-X
  Uses a variant of Levin's universal search, which charges program length and running time together, to find networks of low complexity that generalise on tasks where conventional training fails. The time-charged complexity (Levin's Kt) is a natural objective for the model, which charges both the size of a grammar and the cost of its development.

- [V] Blumer, A., Ehrenfeucht, A., Haussler, D. and Warmuth, M. K. (1987). Occam's razor. Information Processing Letters 24(6):377-380. doi:10.1016/0020-0190(87)90114-1
  Proves that a learner producing consistent hypotheses sufficiently shorter than its sample learns in the PAC sense: compression implies generalisation. It is the cleanest citable form of the claim that compact generative material extends to unseen cases, which the model's "holds" factor needs.

- [V] Tishby, N., Pereira, F. C. and Bialek, W. (2000). The information bottleneck method. arXiv:physics/0004057. doi:10.48550/arXiv.physics/0004057
  Formulates compression of a variable subject to keeping information about a relevant variable, a Lagrangian trade-off between I(X;T) and I(T;Y). It is an information-theoretic analogue of the model's insufficiency claim: compression counts only as measured against what is relevant, here what holds.

## 7. Grammar-Based Compression and Grammar Induction

- [V] Kieffer, J. C. and Yang, E.-H. (2000). Grammar-based codes: a new class of universal lossless source codes. IEEE Transactions on Information Theory 46(3):737-754. doi:10.1109/18.841160
  Shows that encoding a string through an irreducible context-free grammar that generates it gives universal lossless codes. It establishes grammars as compact generative material in the coding sense, which the model inherits when it treats a project as derived from a grammar.

- [V] Charikar, M., Lehman, E., Liu, D. et al. (2005). The smallest grammar problem. IEEE Transactions on Information Theory 51(7):2554-2576. doi:10.1109/TIT.2005.850116
  Proves that finding the smallest grammar generating a given string is NP-hard and hard to approximate within a small constant factor unless P = NP, analyses the approximation ratios of LZ78, Sequitur and other methods, and gives an O(log(n/m*)) approximation. The model's compactness can therefore be measured for grammars found, never for the optimum.

- [V] Stolcke, A. and Omohundro, S. (1994). Inducing probabilistic grammars by Bayesian model merging. In Grammatical Inference and Applications (ICGI 1994), LNCS 862, Springer, 106-118. doi:10.1007/3-540-58473-0_141
  Induces probabilistic grammars by starting from a grammar that lists the data and merging nonterminals while the posterior, under a description-length prior, improves. It is a concrete route from a project as written (its listing) to a compact weighted grammar, the first genome of the thesis.

## 8. Evolvability and Its Limits

- [V] Wagner, G. P. and Altenberg, L. (1996). Perspective: complex adaptations and the evolution of evolvability. Evolution 50(3):967-976. doi:10.1111/j.1558-5646.1996.tb02339.x
  States the representation problem: evolvability depends on how genetic variation maps to phenotypic variation, modularity above all, and the map itself evolves. The thesis is a proposal about the representation problem for projects.

- [V] Pigliucci, M. (2008). Is evolvability evolvable? Nature Reviews Genetics 9(1):75-82. doi:10.1038/nrg2278
  Separates the meanings of evolvability (standing variation, robustness, capacity for innovation) and finds the evidence that it can itself be selected uneven. It bears on the claim that selecting grammars for generativity raises generativity: second-order selection is weak in biology, and the model must argue for it.

- [V] Valiant, L. G. (2009). Evolvability. Journal of the ACM 56(1):3. doi:10.1145/1462153.1462156
  Defines evolvability as a restricted form of learning in which only aggregate performance is observed, places it within statistical-query learning (so parity functions are unevolvable), and shows monotone conjunctions evolvable under the uniform distribution. It gives the model a complexity-theoretic warning: some targets stay out of reach of variation and selection on aggregate scores, whatever the encoding.

- [V] Wolpert, D. H. and Macready, W. G. (1997). No free lunch theorems for optimization. IEEE Transactions on Evolutionary Computation 1(1):67-82. doi:10.1109/4235.585893
  Averaged over all objective functions, all search algorithms perform alike. Any advantage of evolving grammars must come from structure in the class of projects, which the model has to state as an assumption.

## 9. Novelty, Quality-Diversity and Open-Endedness

- [V] Lehman, J. and Stanley, K. O. (2011). Abandoning objectives: evolution through the search for novelty alone. Evolutionary Computation 19(2):189-223. doi:10.1162/EVCO_a_00025
  Replaces the objective by a novelty score, the mean distance in a behaviour space to the nearest neighbours among the population and an archive, and finds that it outperforms objective search on deceptive tasks. It is a ready operational "new": the distance to the k nearest earlier outputs in a declared behaviour space.

- [V] Mouret, J.-B. and Clune, J. (2015). Illuminating search spaces by mapping elites. arXiv:1504.04909. doi:10.48550/arXiv.1504.04909
  MAP-Elites keeps the best solution in each cell of a grid over chosen features, returning a map of quality across the space. It supplies the quality-diversity form of new × holds: cells give novelty, elites give quality, and their sum is the archive's score.

- [V] Adams, A., Zenil, H., Davies, P. C. W. and Walker, S. I. (2017). Formal definitions of unbounded evolution and innovation reveal universal mechanisms for open-ended evolution in dynamical systems. Scientific Reports 7:997. doi:10.1038/s41598-017-00810-8
  Defines unbounded evolution as non-repetition within the recurrence time of an isolated system and innovation as trajectories an isolated system cannot reach, and finds both in cellular-automaton models only when the rules depend on the state. It suggests that open-endedness needs rules that read the history they produce, a demand on the model's grammar.

- [V] Hernández-Orozco, S., Hernández-Quiroz, F. and Zenil, H. (2018). Undecidability and irreducibility conditions for open-ended evolution and emergence. Artificial Life 24(1):56-70. doi:10.1162/ARTL_a_00254
  Proves, with measures of algorithmic complexity including sophistication and logical depth, that decidable computable dynamical systems have absolute limits on the stable growth of complexity, and that strongly open-ended systems must be undecidable. It implies that a total computable evaluator decides "new" only in a weak sense, so the model's "new" is relative to a bounded observer.

- [V] Hughes, E., Dennis, M., Parker-Holder, J. et al. (2024). Open-endedness is essential for artificial superhuman intelligence. arXiv:2406.04268 (position paper, ICML 2024). doi:10.48550/arXiv.2406.04268
  Defines a system as open-ended with respect to an observer when its artefacts are novel (less predictable by the observer's model as time goes on) and learnable (more predictable given a longer history). It gives the model an observer-relative, information-theoretic reading of "new" that comes paired with learnability, close to new × holds.

- [V] Lehman, J., Gordon, J., Jain, S. et al. (2022). Evolution through large models. arXiv:2206.08896. doi:10.48550/arXiv.2206.08896
  Uses a language model trained on code as the mutation operator inside MAP-Elites and generates hundreds of thousands of working programs (walking robots in Sodarace). It is the nearest precedent for language-model agents as the variation operators of the thesis, and shows the operator's own prior shaping what is generated, a matter for "own".

## 10. Consistency and Normalisation of Stochastic Grammars

- [V] Booth, T. L. and Thompson, R. A. (1973). Applying probability measures to abstract languages. IEEE Transactions on Computers C-22(5):442-450. doi:10.1109/T-C.1973.223746
  Gives the condition for a stochastic context-free grammar to define a probability measure on finite derivations: consistency holds when the spectral radius of the first-moment matrix M is below one and fails above one. The model's expectation over a weighted grammar requires it, and the same matrix, through (I − M)^(−1), gives the expected usage of each rule, hence the expected cost of re-deriving after a rule mutation.

- [V] Chi, Z. and Geman, S. (1998). Estimation of probabilistic context-free grammars. Computational Linguistics 24(2):299-305. ACL Anthology J98-2005 (no DOI).
  Proves that probabilities estimated by maximum likelihood, from parsed corpora or by EM from strings, always give consistent grammars. If the model re-estimates a grammar's weights from the project's own derivations, consistency is guaranteed.

- [V] Chi, Z. (1999). Statistical properties of probabilistic context-free grammars. Computational Linguistics 25(1):131-160. ACL Anthology J99-1004 (no DOI).
  Shows that grammars weighted by relative weighted frequencies give distributions with finite entropy and derivation sizes with finite moments of every order, that they are subcritical branching processes, and that improper grammars can be renormalised. It supplies the finiteness of the expected development cost that the model's cost proposition needs.

- [V] Smith, N. A. and Johnson, M. (2007). Weighted and probabilistic context-free grammars are equally expressive. Computational Linguistics 33(4):477-491. doi:10.1162/coli.2007.33.4.477
  Shows that weighted and probabilistic context-free grammars define the same conditional distributions over trees, and that a weighted grammar with a finite partition function defines the same distribution as some probabilistic one. It justifies working with weighted grammars and normalising them.

- [V] Etessami, K. and Yannakakis, M. (2009). Recursive Markov chains, stochastic grammars, and monotone systems of nonlinear equations. Journal of the ACM 56(1):1. doi:10.1145/1462153.1462154
  Shows that the termination probabilities of stochastic context-free grammars are least fixed points of monotone polynomial systems, possibly irrational, decides qualitative termination for them in polynomial time, and gives a decomposed Newton's method. It gives the model algorithms to check the consistency, and compute the partition function, of a mutated grammar.

## 11. Divergences Between Stochastic Grammars and the Data Processing Inequality

- [V] Cover, T. M. and Thomas, J. A. (2006). Elements of Information Theory, 2nd edn. Wiley. doi:10.1002/047174882X
  The standard source for relative entropy, its chain rule, the data processing inequality and Pinsker's inequality. The model's debt bound, D(P_out ‖ Q_out) ≤ D(P_hist ‖ Q_hist) for outputs produced from histories by one and the same kernel, is an instance it can cite.

- [V] Polyanskiy, Y. and Wu, Y. (2017). Strong data-processing inequalities for channels and Bayesian networks. In Convexity and Concentration, IMA Volumes in Mathematics and its Applications 161, Springer, 211-249. doi:10.1007/978-1-4939-7005-6_7
  Surveys the contraction coefficients η(K) < 1 for which D(PK ‖ QK) ≤ η(K) D(P ‖ Q), and their behaviour on Bayesian networks. It tightens the debt bound when development is noisy, and measures how much of a divergence between histories can stay invisible in outputs.

- [V] Cortes, C., Mohri, M., Rastogi, A. and Riley, M. (2008). On the computation of the relative entropy of probabilistic automata. International Journal of Foundations of Computer Science 19(1):219-242. doi:10.1142/S0129054108005644
  Computes the relative entropy of unambiguous probabilistic automata as a shortest-distance problem over an entropy semiring, proves the general case PSPACE-complete, and shows the symmetrised relative entropy is not a positive definite kernel. It gives an exact method when histories come from unambiguous finite-state models, and a hardness result otherwise.

- [V] Nederhof, M.-J. and Satta, G. (2008). Computation of distances for regular and context-free probabilistic languages. Theoretical Computer Science 395(2-3):235-254. doi:10.1016/j.tcs.2008.01.010
  Extends the computation of distances between probabilistic languages, relative entropy among them under conditions on the automaton, from pairs of probabilistic finite automata to a probabilistic context-free grammar paired with a probabilistic finite automaton. The model's bound is computable exactly when one of the two history distributions is finite-state.

- [V] de la Higuera, C., Scicluna, J. and Nederhof, M.-J. (2014). On the computation of distances for probabilistic context-free grammars. arXiv:1407.1513. doi:10.48550/arXiv.1407.1513
  Proves that computing the L1 and L2 distances, the variation distance and the Kullback-Leibler divergence between two probabilistic context-free grammars amounts to solving undecidable problems, while the Chebyshev distance is interreducible with language equivalence and the most probable string is computable. A hard limit on the debt bound: between two context-free history distributions the divergence can be bounded or estimated, and in general never computed.

- [V] Li, Z. and Eisner, J. (2009). First- and second-order expectation semirings with applications to minimum-risk training on translation forests. In Proceedings of EMNLP 2009, Association for Computational Linguistics. doi:10.3115/1699510.1699517
  Computes expectations of additively decomposable quantities (entropy, risk), with their gradients and covariances, over a packed forest in the time of the inside-outside algorithm. Generativity's product new × holds × own decomposes over rules only in special cases; where a factor does decompose, this gives its exact expectation under the grammar.

## 12. Cost-Aware and Staged Evaluation

- [V] Jin, Y. (2011). Surrogate-assisted evolutionary computation: recent advances and future challenges. Swarm and Evolutionary Computation 1(2):61-70. doi:10.1016/j.swevo.2011.05.001
  Reviews surrogate models in evolutionary search, their management (which individuals to evaluate exactly, and when) and open problems, continuing Jin's 2005 survey of fitness approximation. It lays out the design space for screening mutated grammars before their costly development.

- [V] Peherstorfer, B., Willcox, K. and Gunzburger, M. (2018). Survey of multifidelity methods in uncertainty propagation, inference, and optimization. SIAM Review 60(3):550-591. doi:10.1137/16M1082469
  Organises the methods that combine cheap low-fidelity models with occasional high-fidelity evaluations so that estimates keep the accuracy of the expensive model (adaptation, fusion, filtering). It fits the model's staged evaluation: partial development as low fidelity, full development as high fidelity, combined without bias.

- [V] Maron, O. and Moore, A. W. (1997). The racing algorithm: model selection for lazy learners. Artificial Intelligence Review 11(1-5):193-225. doi:10.1023/A:1006556606079
  Evaluates candidates on test points one at a time and discards each one whose Hoeffding bounds show it cannot be best. It supplies a stopping rule, with stated error, for evaluating grammars on samples of their outputs.

- [V] López-Ibáñez, M., Dubois-Lacoste, J., Pérez Cáceres, L., Birattari, M. and Stützle, T. (2016). The irace package: iterated racing for automatic algorithm configuration. Operations Research Perspectives 3:43-58. doi:10.1016/j.orp.2016.09.002
  Iterates races with statistical tests, updating a sampling distribution towards the survivors. A mature implementation of racing over configurations, adaptable to racing mutated grammars over sampled derivations.

- [V] Hutter, F., Hoos, H. H., Leyton-Brown, K. and Stützle, T. (2009). ParamILS: an automatic algorithm configuration framework. Journal of Artificial Intelligence Research 36:267-306. doi:10.1613/jair.2861
  Searches configuration space by iterated local search and introduces adaptive capping, which stops a run as soon as it can no longer beat the incumbent. Adaptive capping is the exact form of early termination when the cost is a running time, applicable to developments that exceed the best known cost.

- [V] Li, L., Jamieson, K., DeSalvo, G., Rostamizadeh, A. and Talwalkar, A. (2016). Hyperband: a novel bandit-based approach to hyperparameter optimization. arXiv:1603.06560 (published in Journal of Machine Learning Research 18(185), 2018). doi:10.48550/arXiv.1603.06560
  Allocates resources by successive halving over several brackets that trade the number of candidates against the budget each receives. A principled schedule for partial developments when development can be cut at intermediate stages.

## 13. Incremental Computation and Content-Keyed Build Systems

- [V] Pugh, W. and Teitelbaum, T. (1989). Incremental computation via function caching. In Proceedings of POPL '89, ACM, 315-328. doi:10.1145/75277.75305
  Obtains incremental computation by caching function results keyed by their arguments, with shared structure so that unchanged sub-results are found again. It is the memoisation half of the cost proposition: an unchanged subderivation with unchanged inputs is looked up, and its development is skipped.

- [V] Ramalingam, G. and Reps, T. (1996). On the computational complexity of dynamic graph problems. Theoretical Computer Science 158(1-2):233-277. doi:10.1016/0304-3975(95)00079-8
  Measures an incremental algorithm by the size of the change in its input and output, calls it bounded when its cost depends on that change alone, and proves some dynamic problems unbounded. It is the right yardstick for the expected re-derivation cost, and a warning that some developments admit no update in time proportional to what changes.

- [V] Acar, U. A., Blelloch, G. E. and Harper, R. (2006). Adaptive functional programming. ACM Transactions on Programming Languages and Systems 28(6):990-1034. doi:10.1145/1186632.1186634
  Records the dynamic dependences of a run and, after a change of input, re-executes exactly the parts whose inputs changed (change propagation), with correctness proved. It is the mechanism by which a rule mutation's effect is carried through a development in place of a full rerun.

- [V] Mokhov, A., Mitchell, N. and Peyton Jones, S. (2018). Build systems à la carte. Proceedings of the ACM on Programming Languages 2(ICFP):79. doi:10.1145/3236774
  Decomposes build systems into a scheduler and a rebuilder, with verifying and constructive traces keyed by content hashes, minimality, and early cutoff (dependants keep their results when a rebuilt result comes out unchanged). It gives the model a precise vocabulary for a development cache keyed by the content of subderivations; early cutoff is the property that confines the cost of a neutral rule mutation.

## 14. Deterministic Seeding by Address

- [V] Salmon, J. K., Moraes, M. A., Dror, R. O. and Shaw, D. E. (2011). Parallel random numbers: as easy as 1, 2, 3. In Proceedings of SC '11, ACM, 1-12. doi:10.1145/2063384.2063405
  Introduces counter-based generators (Philox, Threefry), whose output is a keyed bijection of a counter, which pass BigCrush and give stateless random access. Seeding each node's draws with the key as the run's seed and the counter as the derivation address makes every subderivation's randomness a pure function of its address.

- [V] Leiserson, C. E., Schardl, T. B. and Sukha, J. (2012). Deterministic parallel random-number generation for dynamic-multithreading platforms. In Proceedings of PPoPP '12, ACM, 193-204. doi:10.1145/2145816.2145841
  Proposes pedigrees (a strand's position in the computation tree) kept by the runtime, and a generator (DotMix) that hashes the pedigree, so that results repeat whatever the schedule. It is the closest precedent for seeding by derivation address.

- [V] Claessen, K. and Pałka, M. H. (2013). Splittable pseudorandom number generators using cryptographic hashing. In Proceedings of the 2013 ACM SIGPLAN Symposium on Haskell, ACM, 47-58. doi:10.1145/2503778.2503784
  Builds a splittable generator whose state is the path of splits, hashed by a cryptographic function, and reduces its quality to the security of the hash. It supports the model's assumption that draws keyed by distinct addresses behave as independent.

## 15. Novelty and Value in Computational Creativity

- [V] Boden, M. A. (2004). The Creative Mind: Myths and Mechanisms, 2nd edn. Routledge. doi:10.4324/9780203508527
  Distinguishes psychological creativity (new to the producer) from historical creativity (new to anyone), and combinational, exploratory and transformational creativity within conceptual spaces. It gives the model two readings of "new", and a reading of a grammar as a conceptual space that rule mutations transform.

- [V] Ritchie, G. (2007). Some empirical criteria for attributing creativity to a computer program. Minds and Machines 17(1):67-99. doi:10.1007/s11023-007-9066-2
  Proposes criteria computed over a program's outputs from ratings of typicality and value, relative to an inspiring set of examples that informed the program. The inspiring set makes "own" operational (outputs that reproduce it are excluded), and typicality and value are candidates for "holds".

- [V] Jordanous, A. (2012). A standardised procedure for evaluating creative systems: computational creativity evaluation based on what it is to be creative. Cognitive Computation 4(3):246-279. doi:10.1007/s12559-012-9156-1
  Proposes SPECS: state what creativity means in the domain, derive standards from that statement, and test systems against them, drawing on fourteen components found by a corpus analysis of definitions. It advises that the model's three factors be declared per project, each with its standard.

- [V] Schmidhuber, J. (2010). Formal theory of creativity, fun, and intrinsic motivation (1990-2010). IEEE Transactions on Autonomous Mental Development 2(3):230-247. doi:10.1109/TAMD.2010.2056368
  Defines intrinsic reward as compression progress, the improvement of an observer's compressor on its own history. A computable candidate for "new", relative to an observer, that vanishes both for noise and for what the observer already knows.

- [V] Itti, L. and Baldi, P. (2009). Bayesian surprise attracts human attention. Vision Research 49(10):1295-1306. doi:10.1016/j.visres.2008.09.007
  Defines surprise as the relative entropy between an observer's posterior and prior beliefs and shows that it predicts where people look. A divergence-based "new" that connects directly with the model's divergence bounds.

## 16. Synthesis for the Formal Model

### 16.1 Results the Model Can Cite

- **Generativity well defined.** A weighted grammar defines a probability measure on finite derivations when its first-moment matrix has spectral radius below one (Booth and Thompson 1973); maximum-likelihood weights are always consistent (Chi and Geman 1998) and give derivation sizes with finite moments of every order (Chi 1999); weighted grammars with finite partition functions normalise to probabilistic ones with the same distribution (Smith and Johnson 2007); consistency and partition functions of a mutated grammar are computable by Etessami and Yannakakis (2009). With factors valued in [0, 1], generativity is then a well-defined number in [0, 1].
- **Expected rule usage.** The expected number of times each nonterminal is expanded is a row of (I − M)^(−1) (Booth and Thompson 1973; Chi 1999), the quantity that weights the expected re-derivation cost.
- **The debt bound as an instance.** The data processing inequality for relative entropy, and for every f-divergence (Cover and Thomas 2006), its strong form with contraction coefficients (Polyanskiy and Wu 2017), and its algorithmic counterpart (Levin 1984). Combined with Pinsker's inequality it bounds the difference of any bounded score's expectation: |E_P f − E_Q f| ≤ (sup f − inf f) · sqrt(D(P_hist ‖ Q_hist)/2), with D in nats, for f evaluated on outputs.
- **Compactness as a code length.** The invariance theorem and incompressibility counting (Kolmogorov 1968; Li and Vitányi 2019), two-part and refined MDL codes (Rissanen 1978; Barron, Rissanen and Yu 1998; Grünwald 2007), grammars as universal codes (Kieffer and Yang 2000), compression implying generalisation (Blumer et al. 1987).
- **The shape of a compact generator's distribution.** Simplicity bias (Dingle, Camargo and Louis 2018; Johnston et al. 2022), neutral networks and shape space covering (Schuster et al. 1994; Wagner 2008, 2011; Ahnert 2017).
- **Computability of the bound in restricted cases.** Exact relative entropy for unambiguous finite-state histories (Cortes et al. 2008) and for a context-free history paired with a finite-state one (Nederhof and Satta 2008); exact expectations of rule-decomposable factors (Li and Eisner 2009).
- **Exact reproduction and confined recomputation.** Counter-based and address-keyed generators (Salmon et al. 2011; Leiserson, Schardl and Sukha 2012; Claessen and Pałka 2013), memoisation keyed by arguments (Pugh and Teitelbaum 1989), change propagation (Acar, Blelloch and Harper 2006), content-keyed traces with early cutoff (Mokhov, Mitchell and Peyton Jones 2018), and boundedness as the measure of incremental cost (Ramalingam and Reps 1996).
- **Staged evaluation with stated error.** Racing (Maron and Moore 1997; López-Ibáñez et al. 2016), adaptive capping (Hutter et al. 2009), successive halving (Li et al. 2016), surrogate management (Jin 2011) and unbiased multi-fidelity estimation (Peherstorfer, Willcox and Gunzburger 2018).
- **Operational candidates for the three factors.** "New": novelty as distance to nearest earlier outputs (Lehman and Stanley 2011), compression progress (Schmidhuber 2010), Bayesian surprise (Itti and Baldi 2009), observer-relative novelty with learnability (Hughes et al. 2024). "Holds": value and typicality ratings (Ritchie 2007), elite quality per cell (Mouret and Clune 2015). "Own": exclusion of the inspiring set (Ritchie 2007), with Boden's psychological and historical readings of novelty (Boden 2004). Jordanous (2012) argues for declaring each per domain.

### 16.2 Results the Model Must Prove

1. **The definition's properties.** That generativity is measurable and bounded under the conditions above, how it behaves under refinement of a grammar that leaves its language unchanged, and whether it is monotone in each factor. These are short, and the literature does not state them for this product.
2. **Compactness necessary.** The literature supplies the ingredients (incompressibility counting; Ritchie's inspiring set as the definition of reproduction) and no theorem. The model must state the reference machine and prove that a grammar whose length matches the description length of the outputs carrying its mass places, at most, a vanishing share of that mass on outputs that are new and its own. The statement holds up to the invariance constant, which at the size of practical grammars may dominate; the proof should give the constant's role explicitly.
3. **Compactness insufficient.** Two constructions suffice and should be in the paper: a compact grammar of noise (new close to one, holds close to zero; compare effective complexity, Gell-Mann and Lloyd 1996, and the information bottleneck, Tishby et al. 2000) and a compact grammar concentrated on one output (holds close to one, new decaying to zero after the first draw).
4. **The Markov structure behind the debt bound.** The data processing inequality applies when outputs depend on the grammar only through histories and both histories pass through one and the same development kernel. In a project worked by people and agents the kernel may itself differ between the two histories. Then the chain rule gives D(P_HO ‖ Q_HO) = D(P_H ‖ Q_H) + E_P[D(K_P(·|H) ‖ K_Q(·|H))], and the model must either assume a shared kernel or carry the second term. The model must also say which divergence it uses: relative entropy is infinite whenever one history contains what the other cannot (a file present in one and absent from the other), which makes the bound vacuous; total variation, Hellinger or a smoothed relative entropy keep it finite and obey the same inequality.
5. **The expected re-derivation cost.** The model must prove a formula of the form E[cost] = Σ_a P(the subderivation at address a changes) · c(a), with the change probability expressed through expected usage (I − M)^(−1) and the change in the mutated rule's distribution. Two conditions are the model's own to establish. First, addresses must be stable under mutation: a node is named by its path of nonterminals and child positions, independent of rule indices, so that inserting or deleting a rule leaves other addresses unchanged. Second, the sampler at each address must couple the old and new rule distributions well. Seeding by address alone does not suffice: with inversion sampling on a fixed order of rules, p = (1/2, 1/2, 0) and p' = (0, 1/2, 1/2) have total variation 1/2 and yet every draw changes. A maximal coupling attains the total variation; a sampler keyed by (address, rule), such as an exponential race, changes a draw only when the reweighted rule enters or leaves the winning position. The proof should state which coupling it assumes.
6. **Error control of staged evaluation.** Racing, capping and surrogates have their own guarantees; the model must state the criterion it needs (for instance, the best grammar kept with probability at least 1 − δ) and show that its schedule of partial developments meets it. Adaptive capping is safe only for costs that are running times.

### 16.3 Results That Complicate the Thesis

- **Uncomputability at every level.** Kolmogorov complexity is uncomputable and the structure function with it (Li and Vitányi 2019; Vereshchagin and Vitányi 2004); the smallest grammar is NP-hard to find and to approximate closely (Charikar et al. 2005); the relative entropy between general probabilistic automata is PSPACE-complete (Cortes et al. 2008); and between two probabilistic context-free grammars the variation distance and the relative entropy are undecidable (de la Higuera, Scicluna and Nederhof 2014). Compactness and the debt bound are therefore definable and, in general, incomputable. The model must work with computable surrogates (the code length of the grammar found, in a fixed encoding; divergences between finite-state abstractions of histories; Monte Carlo estimates with stated variance) and say that the bound it computes is a bound on a surrogate.
- **Simplicity bias cuts both ways.** A compact generator places most of its mass on simple outputs (Dingle, Camargo and Louis 2018; Johnston et al. 2022), and frequent phenotypes arrive first and can be fixed over fitter rare ones (Schaper and Louis 2014). Because generativity is an expectation under the grammar's own distribution, it rewards mass on frequent, simple outputs and is nearly blind to rare complex innovations, the outputs a project most often values. If "new" is measured against the history, frequent outputs soon stop being new, so the generativity of a fixed grammar decays over time; the model should define generativity at a time, relative to an observer's state (Hughes et al. 2024), and consider an importance-weighted or tail-sensitive variant.
- **Regularity is an assumption.** No free lunch (Wolpert and Macready 1997) and the results on indirect encodings (Clune et al. 2011) say that compact generative material helps on regular project classes and hurts on irregular ones. A project's one-off facts, data and exceptions cost as much in the grammar as in a listing. The thesis should be stated for projects with exploitable regularity, and the best documented remedy is a hybrid: grammar plus direct patches.
- **Some targets are unevolvable.** Valiant (2009) shows that variation and selection on aggregate scores reach only statistical-query-learnable targets. If generativity is selected from a few sampled outputs per grammar, this is aggregate feedback of exactly that kind.
- **Development cost is irreducible for deep phenotypes.** Bennett's slow-growth law (Bennett 1990) supports the premise of a costly development, and for the same reason limits cost reduction: a surrogate or partial development can approximate a deep phenotype and can reproduce it exactly only by running the development. Staged evaluation saves cost where partial developments predict full ones, and that predictiveness is an empirical property of each project.
- **Open-endedness needs more than a fixed grammar.** Strong open-endedness requires undecidability (Hernández-Orozco, Hernández-Quiroz and Zenil 2018), so any total computable evaluator of "new" bounds the open-endedness it can certify; and in cellular-automaton models unbounded evolution and innovation appeared only with state-dependent rules (Adams et al. 2017). A fixed context-free grammar sampled from its own distribution is a stationary source whose novelty, by Hughes et al.'s learnability, is eventually exhausted. The thesis needs a grammar that reads its history (context-sensitive rules, or rules that rewrite rules) and evolution of the grammar itself, and should say which of the two carries open-endedness.
- **Grammar genomes have low locality.** One-codon mutations in grammatical evolution are either neutral or disruptive (Rothlauf and Oetzel 2006); in a weighted grammar, a mutation to a rule used near the start symbol touches nearly every derivation. The expected re-derivation cost is then dominated by high-usage rules, and grows without bound as a mutated grammar approaches criticality (spectral radius of M near one), where derivation sizes become heavy-tailed. The variation operator should be conservative on high-usage rules, and the model should bound the spectral radius or cap derivations.
- **Evolving evolvability is weakly supported.** Selecting grammars for the generativity of their outputs is selection on a property of a distribution, estimated from few samples; in biology the evidence that evolvability is itself selected is uneven (Pigliucci 2008). The model should treat the improvement of generativity under selection as a claim to be shown in its case studies, and keep it apart from its definitions.
- **"Own" is fragile with language-model agents.** When a language model is the variation operator, its prior shapes what is generated (Lehman et al. 2022), and outputs may reproduce material outside the project's inspiring set without saying so. Ritchie's criterion needs the inspiring set to be known; for agents trained on unknown corpora it is only partly known, and "own" can be measured only against what is recorded.
- **What supports the thesis.** Against these, the generative representation of Hornby and Pollack (2002), simplicity bias as a source of structured variation (Johnston et al. 2022), neutral networks that keep innovations near (Schuster et al. 1994; Wagner 2008, 2011), and the Occam and MDL results (Blumer et al. 1987; Barron, Rissanen and Yu 1998) all support evolving a compact generative material; none of them shows that compactness yields outputs that are new, hold and are the project's own, which remains the model's to prove.
