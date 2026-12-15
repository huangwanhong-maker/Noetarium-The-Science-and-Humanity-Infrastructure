# Part B. Grammar Induction, Compression and the Discovery of Process Models

Status: draft. Survey part B for the proposal paper on grammars as genomes (`development/ideas/2026-11-23-grammars-as-genomes/`). Compiled 2026-11-23. Every entry was checked on that date against Crossref (DOIs) or the arXiv API (arXiv identifiers), the title in the registry compared with the title cited; BibTeX for every entry is in `part-b-induction.bib`, fetched by DOI content negotiation (arXiv records through their DataCite DOIs), with the two records whose registry metadata lacked author and title completed by hand (Habel 1992; Ehrig et al. 2006). Claims about content rest on the published abstracts, which were read for the entries where the summary below goes beyond the title, and on the standard literature.

## 1. Scope

This part surveys the methods by which a compact generative material could be induced from a project's record: the smallest grammar problem and grammar-based compression of strings, trees and graphs; minimum description length and Bayesian induction of probabilistic grammars, including model merging and nonparametric fragment grammars; the learnability and hardness results that bound grammatical inference; hyperedge replacement and double-pushout graph transformation as the formal home of typed graph grammars, and the methods that induce such grammars from graphs, static and temporal; process discovery from event logs, with object-centric logs and event knowledge graphs, which are the nearest existing formalisation of a heterogeneous temporal record of acts; provenance records and software repository histories as corpora; and, across all of these, the question on which the thesis stands, namely when an induced grammar generalises beyond its sample and how that is measured. Methods for evolving grammars once induced, and the biology of genomes and development, belong to other parts of the survey.

## 2. Smallest Grammars and Grammar-Based Compression of Strings

- [V] Charikar, M., Lehman, E., Liu, D., Panigrahy, R., Prabhakaran, M., Sahai, A., shelat, a. (2005). The smallest grammar problem. IEEE Transactions on Information Theory. doi:10.1109/TIT.2005.850116
  Finding the smallest context-free grammar that generates exactly one given string is NP-hard and cannot be approximated within some small constant factor unless P = NP; an algorithm built on the LZ77 factorisation achieves a logarithmic approximation ratio, and the common heuristics (LZ78, Sequitur, Re-Pair, greedy methods) are given worst-case bounds. For the thesis, "the genome is the smallest grammar of the record" names a problem without an exact efficient solution, and a grammar that generates exactly the record is the memorising extreme from which induction starts.

- [V] Nevill-Manning, C. G., Witten, I. H. (1997). Identifying hierarchical structure in sequences: a linear-time algorithm. Journal of Artificial Intelligence Research. doi:10.1613/jair.374
  Sequitur builds a hierarchical grammar online in linear time by keeping two invariants, that no pair of adjacent symbols occurs twice and that every rule is used more than once. Its incremental form suits a record that grows act by act; its rules are tied to exact repetition, so the grammar it yields replays the sequence and generates nothing else.

- [V] Larsson, N. J., Moffat, A. (2000). Off-line dictionary-based compression. Proceedings of the IEEE. doi:10.1109/5.892708
  Re-Pair repeatedly replaces the most frequent pair of adjacent symbols by a new nonterminal, in linear time and space, and compresses well in practice. Its digram replacement is the template carried over to trees (TreeRePair) and to hypergraphs (gRePair), and so is the most direct route to compressing a typed record of acts.

- [V] Kieffer, J. C., Yang, E.-H. (2000). Grammar-based codes: a new class of universal lossless source codes. IEEE Transactions on Information Theory. doi:10.1109/18.841160
  Data transformed into an irreducible context-free grammar and then encoded give a lossless code that is universal for the class of finite-state sources. This grounds the use of grammar code length as a statistical criterion: a grammar's size, properly encoded, tracks the entropy of what generated the data.

- [V] Lohrey, M. (2012). Algorithmics on SLP-compressed strings: a survey. Groups Complexity Cryptology. doi:10.1515/gcc-2012-0016
  For strings given as straight-line programs (grammars generating one string), many problems, such as equality, pattern matching and membership in a regular language, are solvable in time polynomial in the size of the grammar. A genome kept in compressed form can therefore be queried and checked without expanding it, which matters when variation and selection act on the grammar itself.

- [V] Carrascosa, R., Coste, F., Gallé, M., Infante-Lopez, G. (2011). The smallest grammar problem as constituents choice and minimal grammar parsing. Algorithms. doi:10.3390/a4040262
  The smallest grammar problem splits into choosing the constituents of the grammar and finding the smallest grammar for a fixed set of constituents, the second solvable in polynomial time; the formulation yields smaller grammars on a standard benchmark and bounds on the number of small grammars, whose structures it compares. Many grammars of near-minimal size exist with different structure, so size alone does not select the generative structure the thesis needs.

## 3. Grammar Compression of Trees and Graphs

- [V] Lohrey, M., Maneth, S., Mennicke, R. (2013). XML tree structure compression using RePair. Information Systems. doi:10.1016/j.is.2013.06.006
  TreeRePair generalises Re-Pair to ranked trees, replacing the most frequent parent-child digrams by nonterminals of a linear straight-line context-free tree grammar, and compresses XML document trees better than earlier grammar-based tree compressors. Syntax trees of code, nested documents and commit trees in a project's record can be compressed this way; the result still generates exactly one tree.

- [V] Lohrey, M. (2015). Grammar-based tree compression. Developments in Language Theory (DLT 2015), Lecture Notes in Computer Science. doi:10.1007/978-3-319-21500-6_3
  A survey of straight-line tree grammars, their relation to DAG compression, bounds on their size and algorithms that operate on compressed trees. It fixes the state of the art for compressing tree-shaped parts of a record and the operations available on the compressed form.

- [V] Maneth, S., Peternek, F. (2018). Grammar-based graph compression. Information Systems. doi:10.1016/j.is.2018.03.002
  gRePair compresses graphs into straight-line hyperedge replacement grammars by repeatedly replacing frequent digrams of hyperedges, and supports queries on the compressed grammar. It is the closest existing compressor for a typed hypergraph of acts; being straight-line, it encodes the record alone, and the step from it to a genome that generates new members is a generalisation the method does not make.

## 4. Description Length and the Inductive Bias of Compression

- [V] Rissanen, J. (1978). Modeling by shortest data description. Automatica. doi:10.1016/0005-1098(78)90005-5
  The founding statement of minimum description length: choose the model that minimises the code length of the model together with the data encoded with its help. In the thesis's terms, the fitness of a candidate genome is the length of the grammar plus the length of the record given the grammar, and the two terms pull towards generalisation and towards replay respectively.

- [V] Wolff, J. G. (1982). Language acquisition, data compression and generalization. Language & Communication. doi:10.1016/0271-5309(82)90035-0
  Models acquisition as compression by chunking and the formation of classes, and argues that the pressure that compresses also produces generalisation beyond the sample, with overgeneralisation the error to be controlled. It is an early, explicit statement of the thesis's wager that compactness and generativity come together.

- [V] Grünwald, P. (1996). A minimum description length approach to grammar inference. In Connectionist, Statistical and Symbolic Approaches to Learning for Natural Language Processing, Lecture Notes in Computer Science. doi:10.1007/3-540-60925-3_48
  Frames grammar inference as two-part MDL, in which a generalising step is kept while it shortens the joint code of grammar and corpus, so that the criterion itself decides how far to generalise. It supplies the stopping rule that a pure compressor lacks.

- [V] Grünwald, P. D. (2007). The Minimum Description Length Principle. MIT Press. doi:10.7551/mitpress/4643.001.0001
  The standard reference: crude two-part codes, refined MDL with universal and normalised maximum likelihood codes, and the relation to Bayesian inference. It gives the principled code lengths needed for weighted grammars, in which the parametric complexity of the rule weights must be paid for.

- [V] Vereshchagin, N. K., Vitányi, P. M. B. (2004). Kolmogorov's structure functions and model selection. IEEE Transactions on Information Theory. doi:10.1109/TIT.2004.838346
  The structure function gives, for each bound on model complexity, the best fit a model of that complexity achieves, separating the meaningful information in data from the accidental; MDL selection approximately attains it. It offers a formal reading of "compact yet generative": the genome is the model at which further complexity buys only accidental detail of the record.

- [V] de Marcken, C. (1996). Unsupervised Language Acquisition. PhD thesis, Massachusetts Institute of Technology. arXiv:cmp-lg/9611002
  Learns lexicons and grammars from unsegmented text and continuous speech by fitting a stochastic generative model under a description-length criterion, with a common representation for evidence and grammar in which each entry is composed from smaller ones; much of the thesis states the conditions under which this strategy reaches linguistically desirable grammars. It shows hierarchical compression recovering meaningful units, and is candid that compression alone does not guarantee them.

## 5. Probabilistic Grammars, Model Merging and Nonparametric Induction

- [V] Lari, K., Young, S. J. (1990). The estimation of stochastic context-free grammars using the Inside-Outside algorithm. Computer Speech & Language. doi:10.1016/0885-2308(90)90022-X
  Expectation maximisation for the rule probabilities of a stochastic context-free grammar through inside and outside probabilities, at cubic cost per string and with local optima. Once the rules of a string or tree genome are fixed, its weights can be fitted this way; structure learned by EM alone is known to be weak.

- [V] Stolcke, A., Omohundro, S. (1994). Inducing probabilistic grammars by Bayesian model merging. Grammatical Inference and Applications (ICGI 1994), Lecture Notes in Computer Science. doi:10.1007/3-540-58473-0_141
  Induction begins with a grammar that generates exactly the samples and proceeds by merging nonterminals and chunking, each step accepted by the posterior under a prior that favours small grammars. It is the most direct template for the paper: start from the grammar that replays the record and generalise by scored merges, the scoring playing the part of selection.

- [V] Solan, Z., Horn, D., Ruppin, E., Edelman, S. (2005). Unsupervised learning of natural languages. Proceedings of the National Academy of Sciences. doi:10.1073/pnas.0409746102
  ADIOS extracts significant patterns and equivalence classes recursively from a graph of sentences, and evaluates the grammar by the acceptability of new sentences it generates (precision) and by its coverage of withheld sentences (recall). This is the evaluation the thesis needs: generativity measured as the precision of new members together with recall of members held back.

- [V] Johnson, M., Griffiths, T. L., Goldwater, S. (2007). Adaptor grammars: a framework for specifying compositional nonparametric Bayesian models. Advances in Neural Information Processing Systems 19. doi:10.7551/mitpress/7503.003.0085
  A probabilistic context-free grammar whose nonterminals may be adapted by Pitman-Yor processes, so that whole subtrees are cached and reused with probability growing with their use, inferred by Markov chain Monte Carlo. The choice between expanding by rule and reusing a stored fragment is the dial between generation and replay; adapted fragments of act graphs would be natural candidates for the genome's units.

- [V] Goldwater, S., Griffiths, T. L., Johnson, M. (2009). A Bayesian framework for word segmentation: exploring the effects of context. Cognition. doi:10.1016/j.cognition.2009.03.008
  A unigram model of words undersegments, storing frequent collocations as single words, and a model with dependencies between words corrects it. For act records with strong sequential dependence, a compressing learner will store co-occurring acts as units unless the model can express the dependence between them.

- [V] Cohn, T., Goldwater, S., Blunsom, P. (2009). Inducing compact but accurate tree-substitution grammars. Proceedings of NAACL-HLT 2009. doi:10.3115/1620754.1620834
  A Pitman-Yor prior over elementary trees yields tree-substitution grammars far smaller than all-fragment models with competitive parsing accuracy. A nonparametric prior selects a compact inventory of fragments that still serves unseen data.

- [V] O'Donnell, T. J. (2015). Productivity and Reuse in Language: A Theory of Linguistic Computation and Storage. MIT Press. doi:10.7551/mitpress/9780262028844.001.0001
  Fragment grammars formalise the trade-off between computing a form by rule and storing it, and predict which processes are productive from the distribution of their use, tested on English morphology. It is the most developed account of when an induced system generalises and when it reuses what it stored, which is exactly the question of a genome that generates beyond replay.

## 6. Learnability, Hardness and the Evaluation of Grammatical Inference

- [V] de la Higuera, C. (2010). Grammatical Inference: Learning Automata and Grammars. Cambridge University Press. doi:10.1017/CBO9781139194655
  The standard textbook: identification in the limit, state merging, learning with queries, probabilistic automata and context-free grammars, and the results that bound each. It is the reference against which the paper's induction step should be placed.

- [V] Gold, E. M. (1967). Language identification in the limit. Information and Control. doi:10.1016/S0019-9958(67)91165-5
  No class containing all finite languages and one infinite language, hence neither the regular nor the context-free languages, is identifiable in the limit from positive examples alone, while presentations with negative examples suffice. A project's record is positive data; generalisation must come from a prior or from negative evidence, such as failed checks, rejected changes and reverted commits.

- [V] Angluin, D. (1980). Inductive inference of formal languages from positive data. Information and Control. doi:10.1016/S0019-9958(80)90285-5
  Characterises the classes identifiable from positive data by finite tell-tale subsets, with pattern languages as the example. Restricting the genome to a class with tell-tales is one way to make induction from positive records well posed.

- [V] Pitt, L., Warmuth, M. K. (1993). The minimum consistent DFA problem cannot be approximated within any polynomial. Journal of the ACM. doi:10.1145/138027.138042
  Even for finite automata, the smallest model consistent with labelled data cannot be approximated within any polynomial factor unless P = NP. Exact smallest genomes are out of reach for every grammar class considered here, and heuristics with empirical evaluation are unavoidable.

- [V] Verwer, S., Eyraud, R., de la Higuera, C. (2014). PAutomaC: a probabilistic automata and hidden Markov models learning competition. Machine Learning. doi:10.1007/s10994-013-5409-9
  A competition in which learners of probabilistic automata and hidden Markov models were scored on held-out strings against known target distributions. Rigorous evaluation of an induced stochastic grammar needs a known generator or withheld data; synthetic projects generated from a known grammar would let the paper follow this protocol.

## 7. Hyperedge Replacement and Algebraic Graph Transformation

- [V] Habel, A. (1992). Hyperedge Replacement: Grammars and Languages. Lecture Notes in Computer Science 643. doi:10.1007/BFb0013875
  The monograph on hyperedge replacement grammars: the context-freeness lemma, structural and decidability results, and the characterisation of their languages. It is the formal base of a context-free graph genome.

- [V] Drewes, F., Kreowski, H.-J., Habel, A. (1997). Hyperedge replacement graph grammars. In Handbook of Graph Grammars and Computing by Graph Transformation, Vol. 1. doi:10.1142/9789812384720_0002
  The handbook chapter: derivation trees, the context-freeness lemma, the bounded treewidth of hyperedge replacement languages, and decision problems. A hyperedge replacement genome generates graphs of bounded treewidth, a limit on which act graphs it can express exactly.

- [V] Lautemann, C. (1990). The complexity of graph languages generated by hyperedge replacement. Acta Informatica. doi:10.1007/BF00289017
  Membership in a hyperedge replacement language can be NP-complete; the paper identifies conditions on the grammar or on the input graphs under which parsing is polynomial. Deciding whether a record, or a generated member, belongs to a genome's language may be intractable unless the class is restricted.

- [V] Ehrig, H., Ehrig, K., Prange, U., Taentzer, G. (2006). Fundamentals of Algebraic Graph Transformation. Springer. doi:10.1007/3-540-31188-2
  The double-pushout approach for typed attributed graphs in adhesive high-level replacement categories, with the concurrency and parallelism theorems, critical pairs and confluence. Typed attributed rules are the natural form of acts that alter a workspace, and the independence theorems give the commutation needed to compress acts whose order does not matter.

- [V] Corradini, A., Montanari, U., Rossi, F. (1996). Graph processes. Fundamenta Informaticae. doi:10.3233/FI-1996-263402
  Introduces typed double-pushout grammars over a graph of types and graph processes, a truly concurrent semantics in which a derivation is taken up to shift equivalence. A project's record can be read as a graph process; the genome is then a typed grammar whose processes include the record, with the order of independent acts quotiented away.

- [V] Oates, T., Doshi, S., Huang, F. (2003). Estimating maximum likelihood parameters for stochastic context-free graph grammars. Inductive Logic Programming (ILP 2003), Lecture Notes in Computer Science. doi:10.1007/978-3-540-39917-9_19
  PEGG estimates the parameters of a stochastic context-free graph grammar from a sample of graphs, maximising the likelihood in polynomial time. It is the graph analogue of inside-outside, so the weights of a graph genome can be fitted once its productions are chosen.

## 8. Graph Grammar Induction and Graph Generation

- [V] Cook, D. J., Holder, L. B. (1994). Substructure discovery using minimum description length and background knowledge. Journal of Artificial Intelligence Research. doi:10.1613/jair.43
  Subdue finds substructures that most compress a graph by beam search with inexact matching, and compresses hierarchically by replacing instances. It is a working, heuristic route to repeated patterns of acts as candidate productions.

- [V] Jonyer, I., Holder, L. B., Cook, D. J. (2004). MDL-based context-free graph grammar induction and applications. International Journal on Artificial Intelligence Tools. doi:10.1142/S0218213004001429
  Builds on Subdue to infer context-free graph grammars with recursion, variables and relationships, biased towards grammars of minimum description length, and learns in the presence of noise. It is the closest classical method to inducing a recursive, hence generative, graph genome; it gives no guarantee and was shown on small graphs.

- [V] You, C. H., Holder, L. B., Cook, D. J. (2009). Learning patterns in the dynamics of biological networks. Proceedings of KDD 2009. doi:10.1145/1557019.1557125
  From a sequence of graphs, learns the rewrite rules that carry each graph to the next and then general transformation rules over them, evaluated by coverage and prediction. It is the classical precedent for inducing rewriting rules from a growing graph, the form a record of a workspace takes.

- [V] Aguiñaga, S., Chiang, D., Weninger, T. (2019). Learning hyperedge replacement grammars for graph generation. IEEE Transactions on Pattern Analysis and Machine Intelligence. doi:10.1109/TPAMI.2018.2810877
  Extracts a hyperedge replacement grammar from a graph's clique tree and generates graphs of a specified size whose global properties and local substructures resemble the original. Extraction scales to large graphs; the rules depend on the decomposition chosen, which need not reflect how the graph came to be.

- [V] Pennycuff, C., Sikdar, S., Vajiac, C., Chiang, D., Weninger, T. (2018). Synchronous hyperedge replacement graph grammars. Graph Transformation (ICGT 2018), Lecture Notes in Computer Science. doi:10.1007/978-3-319-92991-0_2
  Observing that rules extracted from a tree decomposition reflect the decomposition and not the dynamics, learns probabilistic synchronous production rules from temporal graphs and predicts their growth on small synthetic networks; its prediction algorithm does not scale to practical sizes. It is the direct precedent for a grammar of growth, and its failure to scale is a limit the paper must meet.

- [V] Sikdar, S., Hibshman, J., Weninger, T. (2019). Modeling graphs with vertex replacement grammars. 2019 IEEE International Conference on Data Mining (ICDM). doi:10.1109/ICDM.2019.00066
  Extracts clustering-based node replacement grammars from hierarchical clusterings, succinct models that generate graphs with properties like the original's and that lift the restriction of hyperedge replacement extraction to small tree-like graphs. Vertex replacement is the better candidate for denser act graphs.

- [V] Kajino, H. (2019). Molecular hypergraph grammar with its application to molecular optimization. arXiv:1809.02745. Also in ICML 2019 (PMLR 97).
  A hyperedge replacement grammar over molecular hypergraphs, constructed from a set of molecules, encodes the valence constraints so that every generated molecule is valid, and guides a single variational autoencoder used for optimisation. Typing the grammar so that validity holds by construction is a model for making generated project members hold by design.

- [V] Guo, M., Thost, V., Li, B., Das, P., Chen, J., Matusik, W. (2022). Data-efficient graph grammar learning for molecular generation. arXiv:2203.08031. Also in ICLR 2022.
  Learns a graph grammar from datasets of a few dozen molecules, the production rules constructed automatically from the training data and the grammar further optimised against chemical criteria of what it generates. Grammar induction steered by the quality of the generated members is the closest existing analogue of selecting a genome for generativity.

- [V] Bloem, P., de Rooij, S. (2020). Large-scale network motif analysis using compression. Data Mining and Knowledge Discovery. doi:10.1007/s10618-020-00691-y
  Tests a motif by comparing the probability of the graph under a null model with its probability under a code that uses the motif, an MDL test that needs no samples from the null and scales to networks with billions of links. It supplies a significance test for admitting a candidate production into a genome.

- [V] O'Bray, L., Horn, M., Rieck, B., Borgwardt, K. (2022). Evaluation metrics for graph generative models: problems, pitfalls, and practical solutions. arXiv:2106.01098. Also in ICLR 2022.
  Shows that the prevailing comparison of graph generative models by maximum mean discrepancy over graph descriptors depends on choices of kernel and descriptor that can change conclusions, and gives recommendations. Generated act graphs cannot be judged by distributional statistics alone; validity checks and held-out data are needed beside them.

## 9. Description Length for Event Sequences

- [V] Tatti, N., Vreeken, J. (2012). The long and the short of it: summarising event sequences with serial episodes. Proceedings of KDD 2012. doi:10.1145/2339530.2339606
  Summarises an event sequence by a non-redundant set of serial episodes allowing gaps, selected by MDL. It is the sequential counterpart of graph MDL for interleaved streams of acts.

## 10. Process Discovery from Event Logs

- [V] Cook, J. E., Wolf, A. L. (1998). Discovering models of software processes from event-based data. ACM Transactions on Software Engineering and Methodology. doi:10.1145/287000.287001
  Compares a neural network, an algorithmic k-tail method and a Markov method for inferring finite-state models of software processes from event streams. It is the earliest grammatical inference on records of software work, and it is limited to finite-state control flow.

- [V] Herbst, J. (2000). A machine learning approach to workflow management. Machine Learning: ECML 2000, Lecture Notes in Computer Science. doi:10.1007/3-540-45164-1_19
  Extends a machine-learning induction of sequential workflow models from instances to workflows with concurrency and with activities that recur in several places. It is an early bridge between machine-learning grammatical inference and what became process mining.

- [V] van der Aalst, W. M. P. (1998). The application of Petri nets to workflow management. Journal of Circuits, Systems and Computers. doi:10.1142/S0218126698000043
  Defines workflow nets (Petri nets with one source and one sink) and their soundness. The language of a workflow net is the set of complete histories of a case, a grammar of histories with concurrency.

- [V] van der Aalst, W. (2016). Process Mining: Data Science in Action. 2nd ed. Springer. doi:10.1007/978-3-662-49851-4
  The standard book: event logs, discovery (alpha, heuristic, inductive and region-based methods), conformance checking, enhancement and the quality dimensions of models. It is the reference for treating a project's record as an event log.

- [V] Leemans, S. J. J., Fahland, D., van der Aalst, W. M. P. (2013). Discovering block-structured process models from event logs: a constructive approach. Application and Theory of Petri Nets and Concurrency (Petri Nets 2013), Lecture Notes in Computer Science. doi:10.1007/978-3-642-38697-8_17
  The inductive miner recursively finds cuts in the directly-follows graph and builds a process tree of sequence, exclusive choice, concurrency and loop operators, always sound and rediscovering the generating model under stated conditions. A process tree is a term over operators whose language is that of a regular expression with shuffle, so this is the most usable existing discovery of a grammar of control flow for each object type.

- [V] Augusto, A., Conforti, R., Dumas, M., La Rosa, M., Maggi, F. M., Marrella, A., Mecella, M., Soo, A. (2019). Automated discovery of process models from event logs: review and benchmark. IEEE Transactions on Knowledge and Data Engineering. doi:10.1109/TKDE.2018.2841877
  A systematic review and benchmark of discovery methods on public and proprietary logs, measured by fitness, precision, generalisation and complexity, in which no method dominates on every dimension. It gives the baselines and the benchmarking protocol a genome-induction method for act records should meet.

## 11. Generalisation, Precision and Stochastic Quality of Discovered Models

- [V] van der Aalst, W. M. P., Rubin, V., Verbeek, H. M. W., van Dongen, B. F., Kindler, E., Günther, C. W. (2010). Process mining: a two-step approach to balance between underfitting and overfitting. Software & Systems Modeling. doi:10.1007/s10270-008-0106-z
  First abstracts the log into a transition system by a chosen view of the past (a horizon, sets or sequences of prior events), then synthesises a Petri net by regions; the abstraction controls the balance between underfitting and overfitting. The part of the past that defines a state is the explicit knob between replay and generalisation, and the same knob governs a context-sensitive genome.

- [V] Buijs, J. C. A. M., van Dongen, B. F., van der Aalst, W. M. P. (2014). Quality dimensions in process discovery: the importance of fitness, precision, generalization and simplicity. International Journal of Cooperative Information Systems. doi:10.1142/S0218843014400012
  Shows that existing discovery algorithms address at most two of four quality dimensions and presents the ETM algorithm, an evolutionary search over process trees steered by user weights on all four; precision, generalisation and simplicity matter only once replay fitness is acceptable. It is a precedent for evolving a grammar of histories under several criteria, with fitness to the record as a threshold.

- [V] Polyvyanyy, A., Moffat, A., García-Bañuelos, L. (2022). Bootstrapping generalization of process models discovered from event data. Advanced Information Systems Engineering (CAiSE 2022), Lecture Notes in Computer Science. doi:10.1007/978-3-031-07472-1_3
  Calls generalisation the least understood quality criterion, since it concerns the system's whole future behaviour while only the log is available, and defines a bootstrap estimator of it from the log, consistent under standard process-mining assumptions. It makes "generates beyond replay" an estimable quantity when only a sample of histories exists.

- [V] Burke, A., Leemans, S. J. J., Wynn, M. T. (2021). Stochastic process discovery by weight estimation. Process Mining Workshops (ICPM 2020), Lecture Notes in Business Information Processing. doi:10.1007/978-3-030-72693-5_20
  Discovers stochastic process models by estimating weights for a given control-flow model from the log, with conformance comparable to other approaches and lower cost. Structure and weights can be learned apart, as with grammars whose rules are fixed before their probabilities are fitted.

- [V] Alkhammash, H., Polyvyanyy, A., Moffat, A., García-Bañuelos, L. (2022). Entropic relevance: a mechanism for measuring stochastic process models discovered from event data. Information Systems. doi:10.1016/j.is.2021.101922
  A conformance measure for stochastic models, information-theoretic in form, that blends precision and recall, penalising both behaviour the model allows but the log lacks and behaviour the log shows but the model does not describe, computed in time linear in its input. A code-length measure of the record under a weighted genome of this kind joins the MDL criterion of section 4 to process-mining evaluation.

## 12. Object-Centric Event Data and Temporal Graphs of Acts

- [V] Ghahfarokhi, A. F., Park, G., Berti, A., van der Aalst, W. M. P. (2021). OCEL: a standard for object-centric event logs. New Trends in Database and Information Systems (ADBIS 2021), Communications in Computer and Information Science. doi:10.1007/978-3-030-85082-1_16
  A standard in which each event relates to any number of objects of several types. It is a ready format for the record of a project, in which a prompt, an agent, a person, a file and a commit are objects of different types touched by one act.

- [V] van der Aalst, W. M. P., Berti, A. (2020). Discovering object-centric Petri nets. Fundamenta Informaticae. doi:10.3233/FI-2020-1946
  Discovers Petri nets whose places are typed by object types and whose arcs may carry variable numbers of objects, by discovering a model for each type and merging them. It is the nearest existing process-mining method to a typed grammar over heterogeneous acts, though it describes control flow and leaves the structure of what the acts produce aside.

- [V] Esser, S., Fahland, D. (2021). Multi-dimensional event data in graph databases. Journal on Data Semantics. doi:10.1007/s13740-021-00122-1
  Stores event data as event knowledge graphs, with events, entities, correlation relations and directly-follows relations per entity, queried along several behavioural dimensions at once. The heterogeneous temporal graph of acts already has a standard construction that a graph grammar inducer could take as its corpus.

- [V] Paranjape, A., Benson, A. R., Leskovec, J. (2017). Motifs in temporal networks. Proceedings of WSDM 2017. doi:10.1145/3018661.3018731
  Defines motifs of timed edges within a window, gives counting algorithms, and shows that different networks have different temporal motif profiles. Temporal motifs are the smallest candidate productions of a temporal act graph, and their counts are a baseline a genome must exceed.

## 13. Provenance Records and Generation from Templates

- [V] Moreau, L., Groth, P. (2013). Provenance: An Introduction to PROV. Synthesis Lectures on Data, Semantics, and Knowledge. doi:10.1007/978-3-031-79450-6
  An introduction to the W3C PROV data model, its notations and ontology. Entities, activities and agents, with generation, use, attribution, association and delegation, are a ready vocabulary for which agent gave which agent which prompt and what came of it.

- [V] Moreau, L. (2015). Aggregation by provenance types: a technique for summarising provenance graphs. Electronic Proceedings in Theoretical Computer Science. doi:10.4204/EPTCS.181.9
  Turns provenance paths up to a length k into attributes, groups nodes with the same provenance type, and keeps the frequencies of nodes and edges, producing summaries used for conformance checking and the detection of outliers. A provenance summary is a quotient of the record, analogous to the merging of nonterminals, without productions that would generate.

- [V] Moreau, L., Batlajery, B. V., Huynh, T. D., Michaelides, D., Packer, H. (2018). A templating system to generate provenance. IEEE Transactions on Software Engineering. doi:10.1109/TSE.2017.2659745
  Provenance templates are PROV documents with variables, expanded with bindings into provenance, separating the shape of what an application records from its instance data. A template is a hand-written generative rule for provenance, and recovering such templates from records is an induction problem the paper can name.

- [V] Huynh, T. D., Ebden, M., Fischer, J., Roberts, S., Moreau, L. (2018). Provenance network analytics: an approach to data analytics using data provenance. Data Mining and Knowledge Discovery. doi:10.1007/s10618-017-0549-3
  Network metrics of PROV graphs, used as features for standard classifiers, predict properties of data such as their owner and quality. The structure of a record carries information about whether its members hold, which supports using learned structure as evidence of quality.

- [V] Firth, H., Missier, P. (2015). ProvGen: generating synthetic PROV graphs with predictable structure. Provenance and Annotation of Data and Processes (IPAW 2014), Lecture Notes in Computer Science. doi:10.1007/978-3-319-16462-5_2
  Generates large synthetic PROV graphs from a seed provenance pattern and constraints written in a domain-specific language, and evaluates how realistically they simulate real patterns. Generation of provenance by rule from a seed exists, with the rules written by hand; inducing them from records is the open step.

## 14. Software Repositories, Code Idioms and Grammars Learned from Examples

- [V] Poncin, W., Serebrenik, A., van den Brand, M. (2011). Process mining software repositories. 2011 15th European Conference on Software Maintenance and Reengineering. doi:10.1109/CSMR.2011.5
  Combines version control, bug trackers and mail archives into event logs for process mining (FRASR with ProM), matching related events across repositories, and studies developers' roles and the handling of bug reports. A repository's history becomes an event log; what is mined is control flow, not a grammar that generates artefacts.

- [V] Allamanis, M., Sutton, C. (2014). Mining idioms from source code. Proceedings of FSE 2014. doi:10.1145/2635868.2635901
  Mines code idioms as fragments of a probabilistic tree-substitution grammar with a Pitman-Yor prior over syntax trees, inferred by MCMC, and finds idioms that recur across projects. Bayesian fragment-grammar induction already works on software artefacts.

- [V] Nguyen, H. A., Nguyen, T. N., Dig, D., Nguyen, S., Tran, H., Hilton, M. (2019). Graph-based mining of in-the-wild, fine-grained, semantic code change patterns. 2019 IEEE/ACM 41st International Conference on Software Engineering (ICSE). doi:10.1109/ICSE.2019.00089
  Mines repeated semantic change patterns from fine-grained change graphs across more than 5,000 projects; most surveyed developers recognised the patterns as their own frequent changes. Changes, the acts of a repository, can be represented as graphs and mined for repeated patterns, which are candidate productions though not yet a grammar.

- [V] Ellis, K., Wong, C., Nye, M., Sablé-Meyer, M., Morales, L., Hewitt, L., Cary, L., Solar-Lezama, A., Tenenbaum, J. B. (2021). DreamCoder: bootstrapping inductive program synthesis with wake-sleep library learning. Proceedings of PLDI 2021. doi:10.1145/3453483.3454080
  Alternates solving tasks, compressing the solutions into new library abstractions by refactoring, and training a neural recogniser, so that a growing library makes later tasks easier. It is the closest existing loop in which a compact generative material is induced from a growing record of solutions and judged by what it helps produce next.

- [V] Bastani, O., Sharma, R., Aiken, A., Liang, P. (2017). Synthesizing program input grammars. Proceedings of PLDI 2017. doi:10.1145/3062341.3062349
  GLADE synthesises a context-free grammar of valid program inputs from examples and black-box access to the program, each generalising step checked by the program as oracle, and addresses the overgeneralisation and slowness of earlier inference. Generalisation guarded by an oracle that tests generated members is the mechanism that makes "new members that hold" checkable.

- [V] Kulkarni, N., Lemieux, C., Sen, K. (2021). Learning highly recursive input grammars. 2021 36th IEEE/ACM International Conference on Automated Software Engineering (ASE). doi:10.1109/ASE51524.2021.9678879
  Arvada learns context-free grammars from positive examples and a Boolean oracle by bubbling sequences of sibling nodes into new nodes and merging, and reports on average about five times GLADE's recall and three times its F1 on its benchmarks, most of all for highly recursive grammars. Oracle-checked recursive generalisation is feasible at practical cost, with precision and recall as the measures.

## 15. Works Left Out for Want of a Verifiable Identifier

The following were considered and omitted because neither a DOI nor an arXiv identifier could be confirmed under the survey's rule: Johnson, Griffiths and Goldwater (2007), Bayesian inference for PCFGs via Markov chain Monte Carlo (NAACL-HLT, ACL Anthology N07-1018); Liang, Petrov, Jordan and Klein (2007), the infinite PCFG (EMNLP-CoNLL, D07-1072); Chiang, Andreas, Bauer, Hermann, Jones and Knight (2013), parsing graphs with hyperedge replacement grammars (ACL, P13-1091); Clark and Eyraud (2007), polynomial identification of substitutable context-free languages (JMLR); and the W3C PROV-DM Recommendation (2013), which Moreau and Groth (2013) stands in for. Each can be added with its anthology or W3C address if the paper's bibliography admits them.

## 16. Synthesis

### 16.1 Induction Methods Usable for Typed Temporal Graphs of Acts

The record the thesis has in mind already has a standard shape: an object-centric event log (Ghahfarokhi et al. 2021) or an event knowledge graph (Esser and Fahland 2021), with PROV's vocabulary of entities, activities, agents, generation and delegation (Moreau and Groth 2013) for who asked whom and what came of it. Read through Corradini, Montanari and Rossi (1996), such a record is a graph process of some typed double-pushout grammar, determined up to shift equivalence, so that the order of independent acts is not part of what must be explained. Against that shape, five families of method are usable now, each with a stated limit.

1. **Process trees per object type.** The inductive miner (Leemans et al. 2013), applied to each object type of an object-centric log and merged as in object-centric Petri nets (van der Aalst and Berti 2020), yields block-structured terms that are grammars of control flow with concurrency; weights can be estimated afterwards (Burke et al. 2021), and the whole apparatus of fitness, precision, generalisation, simplicity (Buijs et al. 2014), entropic relevance (Alkhammash et al. 2022) and bootstrapped generalisation (Polyvyanyy et al. 2022) is ready to evaluate them. The limit: they describe the order of acts and are silent about the structure of what acts produce.
2. **MDL graph grammar induction.** Subdue and SubdueGL (Cook and Holder 1994; Jonyer et al. 2004) find repeated, possibly recursive, labelled substructures in the act graph and turn them into productions by description length; Bloem and de Rooij (2020) supply a test for admitting a production. The limit: beam-search heuristics, context-free productions and demonstrations on small graphs.
3. **Hyperedge and vertex replacement grammars extracted from decompositions.** Aguiñaga et al. (2019), Sikdar et al. (2019) and gRePair (Maneth and Peternek 2018) scale to large graphs; Kajino (2019) shows that typing the grammar enforces validity of every generated member, and Guo et al. (2022) that the rule extraction can be steered by the quality of what is generated, from a few dozen examples. The limit, stated by Pennycuff et al. (2018): rules from a decomposition reflect the decomposition, not the process that grew the graph; and membership can be NP-complete (Lautemann 1990).
4. **Rules of growth from successive snapshots.** You et al. (2009) and the synchronous grammars of Pennycuff et al. (2018) induce rewriting rules from a graph's history, which is the record's native form; in the double-pushout setting of Ehrig et al. (2006) these are typed attributed rules with independence theorems. The limit: these methods are demonstrated on small networks, and synchronous prediction does not scale.
5. **Bayesian fragment grammars and oracle-guarded generalisation.** Model merging from the replaying grammar (Stolcke and Omohundro 1994), adaptor and fragment grammars (Johnson et al. 2007; O'Donnell 2015), Pitman-Yor tree-substitution grammars on code (Cohn et al. 2009; Allamanis and Sutton 2014), library learning by compression (Ellis et al. 2021), and grammar synthesis in which every generalising step is checked by an oracle on generated members (Bastani et al. 2017; Kulkarni et al. 2021). These give the most explicit control over the trade between storing (replay) and computing (generation), and the oracle-guarded methods are the only ones in this survey that test generated members for validity during induction. The limit: they are formulated for strings and trees.

A defensible pipeline for the paper, therefore, takes the object-centric record, quotients it by shift equivalence, proposes candidate productions by MDL graph mining and temporal motifs, merges them in Stolcke and Omohundro's manner under a nonparametric prior over fragments, fits weights by the graph analogue of inside-outside (Oates et al. 2003), and admits generalising steps only when the members they generate pass the project's own checks. Each stage exists in some setting; their composition on typed temporal graphs of acts does not.

### 16.2 Hard Open Problems

- **Positive data only.** Gold (1967) rules out identifying any superfinite class from positive examples alone, and a project's record is positive data. Generalisation must therefore come from a prior (MDL, Bayesian) or from negative evidence: failed tests, rejected proposals, reverted commits, refusals by a checker. Which of these a project's record supplies, and how it enters the induction, is the first question the paper must answer explicitly.
- **Intractability at every level.** The smallest grammar problem is NP-hard and hard to approximate (Charikar et al. 2005); the smallest consistent automaton cannot be approximated within any polynomial (Pitt and Warmuth 1993); membership in hyperedge replacement languages can be NP-complete (Lautemann 1990). Any method will be heuristic, and the grammar class will have to be restricted (bounded treewidth, bounded connectivity, block structure) for parsing the record and checking generated members to be feasible.
- **Compactness does not fix structure.** Near-minimal grammars are many and structurally different (Carrascosa et al. 2011); compression recovers meaningful units only under conditions (de Marcken 1996); a learner without the right dependencies stores collocations as units (Goldwater et al. 2009). The genome cannot be chosen by size alone; the structure function (Vereshchagin and Vitányi 2004) and fragment grammars (O'Donnell 2015) state what else must be weighed, but neither gives an algorithm for typed temporal graphs.
- **Grammars of growth do not yet scale.** The methods that induce rules from a graph's history (You et al. 2009; Pennycuff et al. 2018) are demonstrated on small networks; the methods that scale extract rules from static decompositions that do not reflect the process.
- **Generalisation is weakly measured.** Process mining calls generalisation its least understood criterion (Polyvyanyy et al. 2022); distributional metrics for generated graphs are unstable (O'Bray et al. 2022); rigorous evaluation of induced stochastic grammars needs a known generator or held-out data (Verwer et al. 2014). For a project, "members that hold" needs executable validity checks, held-out future acts, and synthetic projects generated from known grammars on which recovery can be measured.
- **Provenance and repository histories have not been used as grammar corpora.** Provenance has templates written by hand (Moreau et al. 2018), summaries by type (Moreau 2015) and generators from seeds and hand-written constraints (Firth and Missier 2015); repository histories have been turned into event logs (Poncin et al. 2011) and mined for change patterns (Nguyen et al. 2019) and code idioms (Allamanis and Sutton 2014). This survey found no work that induces a generative grammar whose productions are the acts of people and agents in such a record.

### 16.3 What the Paper Can Honestly Claim as New

Nothing in the induction machinery is new: compression-driven grammar induction, MDL and Bayesian merging, graph grammars extracted from graphs, rewriting rules learned from graph sequences, process discovery from object-centric logs and oracle-guarded grammar synthesis all exist, and the paper should cite them as the parts it composes. What can be claimed, as a proposal and with the evidence the paper itself produces, is narrower:

1. **The corpus.** Treating a project's heterogeneous temporal record of acts (object-centric event data with PROV's agents, delegations and derivations) as the corpus of a typed graph grammar whose derivations are graph processes, so that grammar induction and process mining meet on one object. This survey found no prior work that does this for records of software or research projects made by people and language-model agents.
2. **The criterion.** A criterion of generativity that holds: the joint code length of genome and record (MDL), process-mining fitness and precision, a bootstrap estimate of generalisation, and, decisively, the rate at which generated members pass the project's own executable checks and anticipate held-out future acts. Each component exists separately; their combination as the selection criterion of a grammar of a project is the paper's to state and to test.
3. **The dial.** The storage-computation trade-off of fragment grammars, applied to fragments of act graphs, as the explicit parameter between a genome that replays the record and one that generates beyond it.

The paper cannot claim that a compact grammar of a record is generative in general: no result surveyed here implies it, Gold's theorem forbids it from positive data without a prior, and every relevant optimisation is intractable. Its claims must be framed as a design with a measurable criterion, evaluated on synthetic projects drawn from known grammars and on held-out portions of real records.
