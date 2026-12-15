# Part A. Generative, Developmental and Indirect Encodings, and the Evolution of Large Existing Artefacts

Status: `draft`. Part A of the literature survey for the proposal *grammars as genomes*. Compiled 2026-11-23. 71 entries: 70 verified [V], 1 unverified [U]. BibTeX for every [V] entry is in `part-a-encodings.bib` beside this file; each entry below gives its key.

## 1. Scope Statement

This part surveys how evolutionary computation has searched a compact generative material and expressed it through a mapping or a developmental process (grammars read by a genotype, probabilistic grammars learnt from a population, L-systems, cellular encodings, compositional pattern producing networks, graph grammars and graph rewriting), and how it has evolved changes relative to large existing artefacts (genetic improvement and automated repair of programs, evolution driven by language models over programs, prompts, agentic workflows and whole agent repositories). It also gathers the literature on what a candidate costs before it can be judged: fitness approximation and inheritance, evaluation on subsets of cases, surrogates defined on behaviour, incremental evaluation of a child against its parent, cascades and rejection before evaluation, and the termination of development. The purpose is to place the proposal's thesis (evolve a weighted grammar, possibly induced from a project's record of acts, and pay for its development, re-derivation and screening explicitly) against what is already done, so that the paper claims only what is new. Grammar induction in general, provenance of acts and the formal theory of weighted grammars belong to other parts and appear here only where evolutionary computation uses them.

## 2. Grammars as Genotypes in Grammatical Evolution and Grammar-Guided Genetic Programming

- [V] Whigham, P.A. (1995). Inductive bias and genetic programming. First International Conference on Genetic Algorithms in Engineering Systems: Innovations and Applications (GALESIA 1995), IEE, 461-466. doi:10.1049/cp:19951092 [key whigham1995]
  Introduces context-free-grammar-guided genetic programming (CFG-GP): individuals are derivation trees of a user-supplied grammar, and variation exchanges subtrees rooted at the same non-terminal, so that the grammar acts as a declared inductive bias on the search. This is the origin of the grammar as an explicit, inspectable constraint on what evolution may produce, which the proposal turns into the object of evolution itself.

- [V] Ryan, C., Collins, J.J. and O'Neill, M. (1998). Grammatical evolution: evolving programs for an arbitrary language. Genetic Programming, EuroGP 1998, Lecture Notes in Computer Science, Springer, 83-96. doi:10.1007/BFb0055930 [key ryan1998]
  Founds grammatical evolution (GE): a variable-length string of integer codons selects, modulo the number of alternatives, which production of a BNF grammar rewrites the leftmost non-terminal, so that the genotype and the language of phenotypes are kept apart. It marks the standard arrangement the proposal inverts: in GE the grammar is fixed by the designer and the genome indexes it; in the proposal the grammar is the genome.

- [V] O'Neill, M. and Ryan, C. (2001). Grammatical evolution. IEEE Transactions on Evolutionary Computation 5(4):349-358. doi:10.1109/4235.942529 [key oneill2001]
  The journal statement of GE, with the genotype-to-phenotype mapping, codon wrapping and degenerate (many-to-one) codons as a source of neutrality. It is the canonical reference for a genotype that is expressed through a grammar by a deterministic, cheap mapping; the proposal's development is neither deterministic nor cheap, which is where the two theories part.

- [V] O'Neill, M. and Ryan, C. (2004). Grammatical evolution by grammatical evolution: the evolution of grammar and genetic code. Genetic Programming, EuroGP 2004, Lecture Notes in Computer Science, Springer. doi:10.1007/978-3-540-24650-3_13 [key oneill2004]
  A meta-grammar generates, from one chromosome, the solution grammar, which then maps a second chromosome into the phenotype, so that the grammar and the code that reads it evolve together. This is the earliest explicit precedent for evolving the grammar as heritable material, and the paper must cite it as prior art for "evolve the grammar": its grammars are evolved from a meta-grammar, never induced from a record, and carry no weights or cost model.

- [V] Mégane, J., Lourenço, N. and Machado, P. (2021). Probabilistic grammatical evolution. arXiv preprint. arXiv:2103.08389 [key megane2021]
  Replaces GE's integer codons by a probabilistic context-free grammar whose production probabilities are adapted during the run towards the productions used by the fittest individual. A weighted grammar here serves as an adaptive search distribution over a fixed rule set, which is one half of the proposal (weights that learn) without the other (rules that change).

- [V] Mégane, J., Lourenço, N. and Machado, P. (2022). Co-evolutionary probabilistic structured grammatical evolution. Proceedings of the Genetic and Evolutionary Computation Conference (GECCO 2022), ACM. doi:10.1145/3512290.3528833 [key megane2022]
  Each individual carries its own probabilistic grammar and a genotype of probabilities that selects derivations from it; both the grammar and the genotype are varied, and the method outperforms GE, probabilistic GE and structured GE, with significant differences on most of its four benchmarks. At the level of representation this is the closest relative in grammar-based GP to a per-individual weighted grammar as genome; its scale is small benchmark programs, its grammars are not induced from data, and development is free.

- [V] Schweim, D., Hemberg, E., Sobania, D., O'Reilly, U.-M. and Rothlauf, F. (2021). Using knowledge of human-generated code to bias the search in program synthesis with grammatical evolution. GECCO 2021 Companion, ACM. doi:10.1145/3449726.3459548 [key schweim2021]
  Mines software metrics from a large corpus of human code on GitHub and adds a selection scheme favouring programs structurally similar to that corpus, after observing that GE's programs differ in structure from human code; it reports evidence that such metrics help. It is a precedent for steering evolution with statistics of what people have actually written, here as a selection pressure; the proposal places that knowledge in the generative material itself.

- [V] Rothlauf, F. and Oetzel, M. (2006). On the locality of grammatical evolution. Genetic Programming, EuroGP 2006, Lecture Notes in Computer Science, Springer, 320-330. doi:10.1007/11729976_29 [key rothlauf2006]
  Shows that GE's mapping has low locality: neighbouring genotypes often map to distant phenotypes, which degrades guided search towards random search. This is a direct warning for the proposal: an edit to a grammar can change every derivation that uses the edited rule, so the paper needs a measure of how far a material edit moves the expressed project and should favour operators with high locality.

- [V] McKay, R.I., Hoai, N.X., Whigham, P.A., Shan, Y. and O'Neill, M. (2010). Grammar-based genetic programming: a survey. Genetic Programming and Evolvable Machines 11(3-4):365-396. doi:10.1007/s10710-010-9109-y [key mckay2010]
  The standard survey of grammar-based GP: context-free, logic and tree-adjoining grammars, GE, and grammar-based estimation of distribution, with their known problems (grammar design, locality, bias). It supplies the taxonomy into which the proposal fits as a grammar-based method in which the grammar is learnt and inherited.

- [V] Ryan, C., O'Neill, M. and Collins, J.J., eds. (2018). Handbook of Grammatical Evolution. Springer. doi:10.1007/978-3-319-78717-6 [key ryan2018]
  Twenty years of GE: structured and position-independent variants, applications in design, architecture and engineering, and analyses of the mapping. It documents that grammar-encoded design of large structured artefacts is mature practice, which the proposal must acknowledge before claiming novelty at the level of the encoding.

## 3. Grammars as Evolving Search Distributions in Probabilistic Model-Building Genetic Programming

- [V] Salustowicz, R. and Schmidhuber, J. (1997). Probabilistic incremental program evolution. Evolutionary Computation 5(2):123-141. doi:10.1162/evco.1997.5.2.123 [key salustowicz1997]
  PIPE keeps a probabilistic prototype tree, samples programs from it and moves its probabilities towards the best program found. It establishes the idea of evolving a distribution over programs in place of a population of programs, the conceptual ancestor of evolving a weighted grammar that generates a project.

- [V] Shan, Y., McKay, R.I., Abbass, H.A. and Essam, D. (2003). Program evolution with explicit learning. The 2003 Congress on Evolutionary Computation (CEC 2003), IEEE, vol. 3, 1639-1646. doi:10.1109/cec.2003.1299869 [key shan2003]
  PEEL represents the search distribution by a stochastic, parametric grammar in the manner of an L-system, learns its production probabilities from good programs and refines its productions during the run. It is an early case of a grammar whose weights and rules are both learnt from the record of a search.

- [V] Shan, Y., McKay, R.I., Baxter, R., Abbass, H., Essam, D. and Nguyen, H.X. (2004). Grammar model-based program evolution. Proceedings of the 2004 Congress on Evolutionary Computation (CEC 2004), IEEE, 478-485. doi:10.1109/cec.2004.1330895 [key shan2004]
  GMPE learns, at each generation, the structure and the probabilities of a stochastic context-free grammar from the selected programs and samples the next generation from it. This is the nearest technical precedent for "a weighted grammar induced from a record, then used to generate": the record is the population's selected individuals, where the proposal's record is the history of acts of people and agents.

- [V] Bosman, P.A.N. and de Jong, E.D. (2004). Learning probabilistic tree grammars for genetic programming. Parallel Problem Solving from Nature, PPSN VIII, Lecture Notes in Computer Science, Springer, 192-201. doi:10.1007/978-3-540-30217-9_20 [key bosman2004]
  An estimation-of-distribution GP that learns a probabilistic tree grammar from selected programs, growing productions as the data warrant. It belongs with GMPE as prior art for grammar learning inside an evolutionary loop.

- [V] Kim, K., Shan, Y., Nguyen, X.H. and McKay, R.I. (2014). Probabilistic model building in genetic programming: a critical review. Genetic Programming and Evolvable Machines 15(2):115-167. doi:10.1007/s10710-013-9205-x [key kim2014]
  Reviews prototype-tree and grammar-based model-building GP and is frank about their limits: the cost of learning the model, scalability, and the absence of shared benchmarks showing a clear advantage over ordinary GP. The proposal inherits these costs (inducing and updating a grammar is itself expensive) and should report them as part of its cost theory.

## 4. Developmental and Generative Representations

- [V] Lindenmayer, A. (1968). Mathematical models for cellular interactions in development I. Filaments with one-sided inputs. Journal of Theoretical Biology 18(3):280-299. doi:10.1016/0022-5193(68)90079-9 [key lindenmayer1968]
  Introduces parallel rewriting systems (L-systems) as models of the development of filamentous organisms. It is the formal root of grammars as developmental programs, in which a short rule set unfolds into a large structure step by step.

- [V] Jacob, C. (1994). Genetic L-system programming. Parallel Problem Solving from Nature, PPSN III, Lecture Notes in Computer Science, Springer, 333-343. doi:10.1007/3-540-58484-6_277 [key jacob1994]
  Evolves the productions of L-systems with genetic programming so that the rules, and so the developmental program, are the genome. It is the first standard case of evolving a grammar whose derivation is the phenotype's growth.

- [U] Kitano, H. (1990). Designing neural networks using genetic algorithms with graph generation system. Complex Systems 4(4):461-476. No DOI is registered with Crossref or DataCite; existence, authorship, volume and issue confirmed on the publisher's page (complex-systems.com/abstracts/v04_i04_a06), 2026-11-23. Not in the BibTeX file.
  Encodes on the chromosome a matrix-rewriting graph generation grammar that grows a network's connectivity, and reports shorter chromosomes, more regular connectivity and better scaling than direct encoding. It is the classic early claim that a grammar genome scales where a direct genome does not, the same claim the proposal makes for projects.

- [V] Gruau, F. (1992). Genetic synthesis of Boolean neural networks with a cell rewriting developmental process. COGANN-92: International Workshop on Combinations of Genetic Algorithms and Neural Networks, IEEE Computer Society Press, 55-74. doi:10.1109/cogann.1992.273948 [key gruau1992]
  Cellular encoding: a tree of cell-division and connection-editing instructions develops a single cell into a neural network, with recursion and modular reuse. It is a developmental genome read by a rewriting process on a graph, an ancestor of the typed graph grammars the proposal considers.

- [V] Sims, K. (1994). Evolving virtual creatures. Proceedings of SIGGRAPH '94, ACM, 15-22. doi:10.1145/192161.192167 [key sims1994]
  A directed graph genotype, with recursive and repeated nodes, is expressed into creatures with repeated limbs and nested controllers, evolved in physical simulation. It shows a compact graph-structured genome expressing a much larger phenotype through a costly expression and evaluation (physics simulation), a pattern the proposal generalises.

- [V] Hornby, G.S. and Pollack, J.B. (2002). Creating high-level components with a generative representation for body-brain evolution. Artificial Life 8(3):223-246. doi:10.1162/106454602320991837 [key hornby2002]
  An L-system-based generative representation for robot bodies and brains evolves reusable high-level components and outperforms a non-generative representation on the same design problems. It is direct evidence that reuse in a generative material helps on large, modular designs, the central empirical bet of the proposal.

- [V] Stanley, K.O. and Miikkulainen, R. (2003). A taxonomy for artificial embryogeny. Artificial Life 9(2):93-130. doi:10.1162/106454603322221487 [key stanley2003]
  Organises artificial development along cell fate, targeting, heterochrony, canalisation and complexification, contrasting grammatical and cell-chemistry approaches. It supplies vocabulary the proposal can reuse: heterochrony (when a rule fires), canalisation (robustness of expression) and complexification (growth of the material over time) all have project-level counterparts.

- [V] Stanley, K.O. (2007). Compositional pattern producing networks: a novel abstraction of development. Genetic Programming and Evolvable Machines 8(2):131-162. doi:10.1007/s10710-007-9028-8 [key stanley2007]
  Abstracts development as a composition of functions queried at each point of a phenotype's coordinate space, dispensing with the simulation of growth over time while keeping symmetry, repetition and variation. It gives the proposal a contrasting cost model: expression as a set of independent queries, each cheap and parallel, against expression as a sequential derivation.

- [V] Stanley, K.O., D'Ambrosio, D.B. and Gauci, J. (2009). A hypercube-based encoding for evolving large-scale neural networks. Artificial Life 15(2):185-212. doi:10.1162/artl.2009.15.2.15202 [key stanley2009]
  HyperNEAT evolves a CPPN that is queried for every pair of substrate coordinates to produce the connectivity of networks far larger than the genome. It is the best-known demonstration of a small evolved material generating a large phenotype by a geometry-aware mapping, and its development cost (one query per candidate connection) is an explicit, quadratic term of the kind the proposal wants to account for.

- [V] Clune, J., Stanley, K.O., Pennock, R.T. and Ofria, C. (2011). On the performance of indirect encoding across the continuum of regularity. IEEE Transactions on Evolutionary Computation 15(3):346-367. doi:10.1109/TEVC.2010.2104157 [key clune2011]
  Shows that an indirect encoding (HyperNEAT) beats a direct one on regular problems and loses its advantage as regularity falls, and that a hybrid which switches to direct refinement (HybrID) does best. This is the most important caution for the proposal: a project's irregular parts will be poorly served by a grammar alone, so the material should be paired with residual direct edits, and the gain should be predicted from measured regularity of the project.

- [V] Koutník, J., Cuccu, G., Schmidhuber, J. and Gomez, F. (2013). Evolving large-scale neural networks for vision-based reinforcement learning. Proceedings of GECCO 2013, ACM, 1061-1068. doi:10.1145/2463372.2463509 [key koutnik2013]
  Compressed network search evolves a few coefficients in a frequency (DCT) basis that decode into networks of over a million weights, driving a simulated car from pixels. It is the clearest evidence that searching a compressed description of a large artefact is tractable where searching the artefact is not; the proposal's grammar is a compressed description with structure in place of a frequency basis.

- [V] Toussaint, M. (2003). Demonstrating the evolution of complex genetic representations: an evolution of artificial plants. Genetic and Evolutionary Computation, GECCO 2003, Lecture Notes in Computer Science, Springer, 86-97. doi:10.1007/3-540-45105-6_8 [key toussaint2003]
  Shows, with a grammar-like encoding of artificial plants, that neutral variation lets the genotype-phenotype map itself evolve, so that the encoding comes to favour structured, useful phenotypic variation. It supports the proposal's premise that the generative material can and should itself be the target of selection, and offers a theoretical frame (evolution of the representation through neutrality).

- [V] Wagner, G.P. and Altenberg, L. (1996). Perspective: complex adaptations and the evolution of evolvability. Evolution 50(3):967-976. doi:10.1111/j.1558-5646.1996.tb02339.x [key wagner1996]
  Argues that evolvability depends on the genotype-phenotype map, in particular on its modularity, and that the map itself evolves. It is the biological argument behind the proposal: what is inherited matters as much for its capacity to produce good variation as for what it currently expresses.

- [V] Mordvintsev, A., Randazzo, E., Niklasson, E. and Levin, M. (2020). Growing neural cellular automata. Distill 5(2). doi:10.23915/distill.00023 [key mordvintsev2020]
  A learnt local update rule grows a target pattern from a single cell over many steps and regenerates it after damage. It makes development's cost and stability concrete: expression takes many sequential steps, and keeping the grown pattern stable over time is a separate problem from reaching it, both of which the proposal's theory of development must address.

## 5. Graph Grammars, Graph Rewriting and Induced Grammars

- [V] Luerssen, M.H. and Powers, D.M.W. (2007). Graph design by graph grammar evolution. 2007 IEEE Congress on Evolutionary Computation, IEEE, 386-393. doi:10.1109/cec.2007.4424497 [key luerssen2007]
  Evolves a hypergraph grammar directly, from which a population of graphs is derived, in a multi-objective system tested on symbolic regression, circuit design and neural control; extensive reuse of subgraphs yields compact representations, and constraints restrict the graph space from trees to pseudographs. This is close prior art for evolving a typed graph grammar as the material: the grammar is the evolving object and graphs are its expressions. Its grammars start from random and are scored on small benchmarks, with no induction from a record and no account of expression cost.

- [V] Atkinson, T., Plump, D. and Stepney, S. (2018). Evolving graphs by graph programming. Genetic Programming, EuroGP 2018, Lecture Notes in Computer Science, Springer, 35-51. doi:10.1007/978-3-319-77553-1_3 [key atkinson2018]
  EGGP implements its mutation operators as programs in the rule-based graph programming language GP 2, so that variation is graph rewriting, and compares favourably with Cartesian GP on digital circuit benchmarks. It shows that variation operators themselves can be written as graph-rewriting rules, which is how edits to a typed graph grammar (and to the graphs it derives) can be made formal and checkable.

- [V] Atkinson, T., Plump, D. and Stepney, S. (2020). Horizontal gene transfer for recombining graphs. Genetic Programming and Evolvable Machines 21(3):321-347. doi:10.1007/s10710-020-09378-1 [key atkinson2020]
  Recombines graph genotypes by transferring active material from a donor into the inactive (neutral) region of a recipient. It is a model for recombination between generative materials that respects structure, relevant when two lines of a project's grammar are merged.

- [V] Miller, J.F. and Thomson, P. (2000). Cartesian genetic programming. Genetic Programming, EuroGP 2000, Lecture Notes in Computer Science, Springer, 121-132. doi:10.1007/978-3-540-46239-2_9 [key miller2000]
  Represents programs as indexed directed acyclic graphs on a grid, with inactive genes that give neutrality. It is the reference graph genotype in EC and the usual baseline for graph-grammar methods.

- [V] Jonyer, I., Holder, L.B. and Cook, D.J. (2004). MDL-based context-free graph grammar induction and applications. International Journal on Artificial Intelligence Tools 13(1):65-79. doi:10.1142/s0218213004001429 [key jonyer2004]
  SubdueGL induces context-free graph grammars, including recursive productions, by repeatedly compressing a graph under the minimum description length principle. It is a candidate method for inducing the initial material from a project's graph of acts and artefacts, and it frames induction as compression, which connects grammar size to the proposal's notion of a compact material.

- [V] Guo, M., Thost, V., Li, B., Das, P., Chen, J. and Matusik, W. (2022). Data-efficient graph grammar learning for molecular generation. arXiv preprint. arXiv:2203.08031 [key guo2022]
  Learns a graph grammar of production rules from datasets of a few dozen molecules, without human assistance, and generates from it molecules that are synthesisable. It shows that a usable generative graph grammar can be induced from a small record, the regime of a single project's history.

- [V] Ellis, K., Wong, C., Nye, M., Sablé-Meyer, M., Morales, L., Hewitt, L., et al. (2021). DreamCoder: bootstrapping inductive program synthesis with wake-sleep library learning. Proceedings of the 42nd ACM SIGPLAN Conference on Programming Language Design and Implementation (PLDI 2021), ACM, 835-850. doi:10.1145/3453483.3454080 [key ellis2021]
  Alternates between solving tasks with programs drawn from a probabilistic grammar over a library, compressing the solutions into new library abstractions, and training a recognition model on replayed and imagined tasks. Outside EC, this is the closest precedent for a compact generative material re-induced from a growing record of accepted solutions; it is not evolutionary, works on small domain-specific tasks, and its record is of solutions, not of acts.

## 6. Genetic Improvement and Repair of Large Existing Programs

- [V] Arcuri, A. and Yao, X. (2008). A novel co-evolutionary approach to automatic software bug fixing. 2008 IEEE Congress on Evolutionary Computation, IEEE, 162-168. doi:10.1109/CEC.2008.4630793 [key arcuri2008]
  Co-evolves candidate programs and test cases to fix bugs against a specification. It is an early statement that variation relative to an existing faulty program, judged by co-evolving evaluators, can repair software.

- [V] Weimer, W., Nguyen, T., Le Goues, C. and Forrest, S. (2009). Automatically finding patches using genetic programming. 2009 IEEE 31st International Conference on Software Engineering (ICSE 2009), IEEE, 364-374. doi:10.1109/ICSE.2009.5070536 [key weimer2009]
  Evolves repairs of real C programs by mutating statements on the faulty execution path and drawing new code from elsewhere in the same program, judged by the test suite. It establishes two ideas the proposal reuses: variation focused where evidence localises a fault, and variation sourced from the artefact itself.

- [V] Le Goues, C., Nguyen, T., Forrest, S. and Weimer, W. (2012). GenProg: a generic method for automatic software repair. IEEE Transactions on Software Engineering 38(1):54-72. doi:10.1109/TSE.2011.104 [key legoues2012]
  Represents an individual as a patch, a short list of statement-level edits (delete, insert, replace) relative to the original program, in place of a whole syntax tree, which lets the method scale to large programs. This is a key piece of prior art: evolving a compact edit list relative to a large fixed artefact is exactly the move of "evolving something small relative to something large"; the proposal differs in what the small thing is (a generative grammar for the whole, against a list of local edits).

- [V] White, D.R., Arcuri, A. and Clark, J.A. (2011). Evolutionary improvement of programs. IEEE Transactions on Evolutionary Computation 15(4):515-538. doi:10.1109/TEVC.2010.2083669 [key white2011]
  Uses multi-objective GP to improve non-functional properties of existing programs, such as execution time, traded against functional correctness, with costs estimated by simulation. It opens improvement of existing software beyond repair and treats the cost of a candidate as a measured, modelled quantity.

- [V] Langdon, W.B. and Harman, M. (2015). Optimizing existing software with genetic programming. IEEE Transactions on Evolutionary Computation 19(1):118-135. doi:10.1109/TEVC.2013.2281544 [key langdon2015]
  Converts the source of a large C++ program (the Bowtie2 sequence aligner) into a BNF grammar of its lines and evolves lists of grammar-respecting changes, obtaining a version many times faster on its target data. This is the closest prior art to the proposal: a large existing artefact read as a grammar, with evolution acting on a compact edit list relative to it, screened by tests. The difference to state plainly: Langdon and Harman's grammar is a transcription of one program (one rule per line), used to constrain edits, and is never compressed, weighted, induced from a history or itself evolved.

- [V] Schulte, E., Fry, Z.P., Fast, E., Weimer, W. and Forrest, S. (2014). Software mutational robustness. Genetic Programming and Evolvable Machines 15(3):281-312. doi:10.1007/s10710-013-9195-8 [key schulte2014]
  Finds that roughly a third of random mutations to real programs leave their test-suite behaviour unchanged, so large neutral networks surround existing software. This supports search relative to large artefacts (there is room to move) and warns that a test suite as fitness sees little of what an edit does.

- [V] Barr, E.T., Harman, M., Jia, Y., Marginean, A. and Petke, J. (2015). Automated software transplantation. Proceedings of the 2015 International Symposium on Software Testing and Analysis (ISSTA 2015), ACM, 257-269. doi:10.1145/2771783.2771796 [key barr2015]
  Extracts a feature ("organ") from a donor program and uses GP to adapt and implant it into a host, demonstrated by moving video encoding from one real system into another. It shows evolution carrying functionality between large artefacts, an analogue of moving rules between the materials of two projects.

- [V] Petke, J., Haraldsson, S.O., Harman, M., Langdon, W.B., White, D.R. and Woodward, J.R. (2018). Genetic improvement of software: a comprehensive survey. IEEE Transactions on Evolutionary Computation 22(3):415-432. doi:10.1109/TEVC.2017.2693219 [key petke2018]
  The standard survey of genetic improvement: representations (trees, linear code, edit lists relative to the original), fitness from tests and measured non-functional properties, and applications. It confirms that the field's central representational choice is a patch relative to existing code, which is the baseline the proposal must beat or subsume.

- [V] Petke, J., Alexander, B., Barr, E.T., Brownlee, A.E.I., Wagner, M. and White, D.R. (2019). A survey of genetic improvement search spaces. GECCO 2019 Companion, ACM, 1715-1721. doi:10.1145/3319619.3326870 [key petke2019]
  Surveys the edit types and granularities that define GI search spaces and argues that the choice of space determines what improvement is reachable. It frames the proposal's choice of a grammar as a choice of search space, whose reach and locality should be compared with statement- and line-level edit spaces.

- [V] Qi, Y., Mao, X., Lei, Y., Dai, Z. and Wang, C. (2014). The strength of random search on automated program repair. Proceedings of the 36th International Conference on Software Engineering (ICSE 2014), ACM, 254-265. doi:10.1145/2568225.2568254 [key qi2014]
  Random search over GenProg's patch space finds repairs as well as GenProg's genetic programming, with fewer patch evaluations in most cases. This is a sobering result the proposal must design around: gains may come from the representation and the screening, so random search over the same grammar edits must be a baseline.

- [V] Smith, E.K., Barr, E.T., Le Goues, C. and Brun, Y. (2015). Is the cure worse than the disease? Overfitting in automated program repair. Proceedings of the 2015 10th Joint Meeting on Foundations of Software Engineering (ESEC/FSE 2015), ACM, 532-543. doi:10.1145/2786805.2786825 [key smith2015]
  Patches that pass the repair tests often fail held-out tests: evolution overfits its evaluator. The proposal's staged screening needs a final stage held out from the search, and its record of acceptance by people is itself an evaluator that can be overfitted.

- [V] Marginean, A., Bader, J., Chandra, S., Harman, M., Jia, Y., Mao, K., et al. (2019). SapFix: automated end-to-end repair at scale. 2019 IEEE/ACM 41st International Conference on Software Engineering: Software Engineering in Practice (ICSE-SEIP 2019), IEEE, 269-278. doi:10.1109/icse-seip.2019.00039 [key marginean2019]
  Deploys automated repair of crashes on a very large industrial codebase, generating candidate fixes from templates and mutations, screening them by automated tests, and sending survivors to engineers for review. It is evidence that edits relative to a huge artefact can be generated and screened in stages ending with human acceptance, the pipeline shape the proposal formalises.

- [V] Brownlee, A.E.I., Callan, J., Even-Mendoza, K., Geiger, A., Hanna, C., Petke, J., et al. (2023). Enhancing genetic improvement mutations using large language models. Search-Based Software Engineering (SSBSE 2023), Lecture Notes in Computer Science, Springer, 153-159. doi:10.1007/978-3-031-48796-5_13 [key brownlee2023]
  Uses a language model as a mutation operator in the Gin toolkit: up to 75% more patches pass the unit tests than with standard insert edits, but the patches are less diverse, and the best improvement was still found by standard GI. It bridges GI and language-model variation and warns that model-proposed edits trade diversity for validity, a trade-off the proposal's variation operators must measure.

## 7. Language-Model-Driven Evolution of Programs and Prompts

- [V] Lehman, J., Gordon, J., Jain, S., Ndousse, K., Yeh, C. and Stanley, K.O. (2023). Evolution through large models. In Handbook of Evolutionary Machine Learning, Springer, 331-366. doi:10.1007/978-981-99-3814-8_11 [key lehman2023]; preprint (2022) arXiv:2206.08896 [key lehman2022]
  A code model trained on sequential changes serves as the mutation operator in MAP-Elites, generating hundreds of thousands of working Sodarace walkers, which then train a new conditional model that outputs a walker for a given terrain. Two things bear on the proposal: model-proposed edits make program evolution practical, and the record produced by evolution is distilled back into a generator, a loop close to re-inducing a material from a record.

- [V] Bradley, H., Fan, H., Galanos, T., Zhou, R., Scott, D. and Lehman, J. (2024). The OpenELM library: leveraging progress in language models for novel evolutionary algorithms. In Genetic Programming Theory and Practice XX, Springer, 177-201. doi:10.1007/978-981-99-8413-8_10 [key bradley2024]
  An open library of evolution through large models: MAP-Elites and other quality-diversity loops with language-model variation over code and text. It is the reference implementation the proposal could build its prototypes on.

- [V] Chen, A., Dohan, D.M. and So, D.R. (2023). EvoPrompting: language models for code-level neural architecture search. arXiv preprint. arXiv:2302.14838 [key chen2023]
  Uses a language model as mutation and crossover over architecture code and tunes a soft prompt on the fittest candidates, so that the generator adapts to the record of evaluations. This is an estimation-of-distribution loop whose model is a prompted language model, a relative of the proposal's weighted grammar re-fitted to the record.

- [V] Guo, Q., Wang, R., Guo, J., Li, B., Song, K., Tan, X., et al. (2023). EvoPrompt: connecting LLMs with evolutionary algorithms yields powerful prompt optimizers. arXiv preprint. arXiv:2309.08532 [key guo2023]
  Implements genetic-algorithm and differential-evolution operators by prompting a language model over a population of prompts, tested on 31 datasets. It shows that natural-language artefacts can be evolved with classical operators executed by a model.

- [V] Fernando, C., Banarse, D., Michalewski, H., Osindero, S. and Rocktäschel, T. (2023). Promptbreeder: self-referential self-improvement via prompt evolution. arXiv preprint. arXiv:2309.16797 [key fernando2023]
  Evolves task prompts together with the mutation prompts that vary them, so that the variation operator is itself under selection. It is a precedent for evolving the generator of variation alongside its products, which the proposal does with the grammar.

- [V] Liu, F., Tong, X., Yuan, M., Lin, X., Luo, F., Wang, Z., et al. (2024). Evolution of heuristics: towards efficient automatic algorithm design using large language model. arXiv preprint. arXiv:2401.02051 [key liu2024]
  EoH evolves natural-language descriptions of heuristics ("thoughts") together with the code a language model writes from them, and outperforms FunSearch at a lower query budget. Read through the proposal's lens, the thought is a genotype, the code its phenotype and the model's translation its development; so "development by a language model" is already practised at the scale of one function.

- [V] Romera-Paredes, B., Barekatain, M., Novikov, A., Balog, M., Kumar, M.P., Dupont, E., et al. (2024). Mathematical discoveries from program search with large language models. Nature 625(7995):468-475. doi:10.1038/s41586-023-06924-6 [key romeraparedes2024]
  FunSearch evolves one function inside a fixed program skeleton, with a language model proposing variants, an island model and an automatic evaluator, and finds new cap-set constructions and bin-packing heuristics. Its split between a fixed scaffold and a small evolving part is a design the proposal generalises: the scaffold is the developed project, the evolving part the material.

- [V] Novikov, A., Vũ, N., Eisenberger, M., Dupont, E., Huang, P.-S., Wagner, A.Z., et al. (2025). AlphaEvolve: a coding agent for scientific and algorithmic discovery. arXiv preprint. arXiv:2506.13131 [key novikov2025]
  An ensemble of language models proposes diffs to whole code files, judged by evaluators arranged as a cascade of increasing cost, with a program database in the manner of MAP-Elites and islands; it improved data-centre scheduling, hardware circuit design and its own training. This is the strongest current practice of evolving large artefacts, and its evaluation cascade is staged screening; it still evolves the artefact through patches, with no compact generative material and no account of re-derivation.

- [V] Lange, R.T., Imajuku, Y. and Cetin, E. (2025). ShinkaEvolve: towards open-ended and sample-efficient program evolution. arXiv preprint. arXiv:2509.19349 [key lange2025]
  Improves the sample efficiency of language-model program evolution by parent sampling, rejection of candidates too similar in code before evaluation, and a bandit over models. Rejection before evaluation is a screening stage priced against evaluation cost, which the proposal's theory should include explicitly.

- [V] Wu, X., Wu, S.-H., Wu, J., Feng, L. and Tan, K.C. (2025). Evolutionary computation in the era of large language model: survey and roadmap. IEEE Transactions on Evolutionary Computation 29(2):534-554. doi:10.1109/tevc.2024.3506731 [key wu2025]
  Surveys the two directions of exchange between language models and evolutionary computation, including models as operators and evolution for prompts, architectures and code. It is the map against which the proposal's place in language-model evolution can be shown.

## 8. Evolution of Agentic Systems and Self-Modifying Repositories

- [V] Hu, S., Lu, C. and Clune, J. (2024). Automated design of agentic systems. arXiv preprint. arXiv:2408.08435 [key hu2024]
  A meta agent writes new agentic systems in code and keeps an archive of those found (Meta Agent Search), on the argument that code can express any prompt, tool use or workflow. It evolves agent designs as programs; the proposal would place such designs in a grammar of agent roles and acts.

- [V] Zhuge, M., Wang, W., Kirsch, L., Faccio, F., Khizbullin, D. and Schmidhuber, J. (2024). Language agents as optimizable graphs. arXiv preprint. arXiv:2402.16823 [key zhuge2024]
  GPTSwarm describes agents as computational graphs, composable into larger graphs, and optimises both node prompts and edge connectivity. It is the closest precedent for a multi-agent workflow as a typed graph under optimisation, which a typed graph grammar would generate.

- [V] Zhang, J., Xiang, J., Yu, Z., Teng, F., Chen, X., Chen, J., et al. (2024). AFlow: automating agentic workflow generation. arXiv preprint. arXiv:2410.10762 [key zhang2024]
  Searches code-represented workflows of model-calling nodes by Monte Carlo tree search with execution feedback, reporting a 5.7% average gain over prior methods. It is a search over workflow graphs relative to operators, relevant as a non-evolutionary competitor for the agent part of a project's material.

- [V] Zhang, J., Hu, S., Lu, C., Lange, R. and Clune, J. (2025). Darwin Gödel Machine: open-ended evolution of self-improving agents. arXiv preprint. arXiv:2505.22954 [key zhang2025]
  A coding agent modifies its own codebase, keeps an archive of agents, and validates each change on coding benchmarks, improving its own ability to modify itself. This is the closest existing case of evolving a whole repository with a language model; each candidate is a full repository evaluated at high cost, with no generative material and no re-use of development across candidates, which is the opening for the proposal.

- [V] Wang, W., Piękos, P., Li, N., Laakom, F., Chen, Y., Ostaszewski, M., et al. (2025). Huxley-Gödel Machine: human-level coding agent development by an approximation of the optimal self-improving machine. arXiv preprint. arXiv:2510.21614 [key wang2025]
  Identifies a mismatch between an agent's benchmark score and its potential for self-improvement, and scores each agent by the aggregated performance of its descendants (clade metaproductivity) to guide the search over self-modifications. It supports a central claim of the proposal: a generative material should be judged by what it can generate across its lineage, beyond what it expresses now.

## 9. Evaluation Cost, Staged Screening and Incremental Re-Derivation

- [V] Smith, R.E., Dike, B.A. and Stegmann, S.A. (1995). Fitness inheritance in genetic algorithms. Proceedings of the 1995 ACM Symposium on Applied Computing (SAC '95), ACM, 345-350. doi:10.1145/315891.316014 [key smith1995]
  Estimates an offspring's fitness from its parents' and evaluates only some offspring exactly. It is the simplest precedent for pricing evaluation: inheritance is cheap where parent and child differ little, the situation of a small edit to a grammar.

- [V] Jin, Y. (2005). A comprehensive survey of fitness approximation in evolutionary computation. Soft Computing 9(1):3-12. doi:10.1007/s00500-003-0328-5 [key jin2005]
  Surveys surrogate models, problem approximation, fitness inheritance and evolution control (how many candidates receive the true evaluation). It supplies the standard vocabulary for the proposal's screening stages and the known risk that a surrogate misleads the search.

- [V] Schmidt, M.D. and Lipson, H. (2008). Coevolution of fitness predictors. IEEE Transactions on Evolutionary Computation 12(6):736-749. doi:10.1109/TEVC.2008.919006 [key schmidt2008]
  Co-evolves small subsets of training cases that predict the full fitness, cutting the cost of symbolic regression. It shows the evaluator can itself be evolved to be cheap and informative, an option for the proposal's early screening stages.

- [V] Hildebrandt, T. and Branke, J. (2015). On using surrogates with genetic programming. Evolutionary Computation 23(3):343-367. doi:10.1162/evco_a_00133 [key hildebrandt2015]
  Builds surrogates for tree genotypes from a phenotypic characterisation (behaviour on a few cheap cases), which defines approximate equivalence and similarity, and speeds up simulation-based GP. It is the right model for the proposal, where many different grammars express similar projects: a surrogate should read the expressed behaviour, not the grammar's syntax.

- [V] Fast, E., Le Goues, C., Forrest, S. and Weimer, W. (2010). Designing better fitness functions for automated program repair. Proceedings of GECCO 2010, ACM, 965-972. doi:10.1145/1830483.1830654 [key fast2010]
  Studies alternative fitness functions for repair, including evaluating candidates on samples of the test suite to cut the cost of each evaluation. It is a precedent for cheap, partial evaluation of edits to a large program before a full test, the first stage of a cascade.

- [V] Langdon, W.B. (2021). Incremental evaluation in genetic programming. Genetic Programming, EuroGP 2021, Lecture Notes in Computer Science, Springer, 229-246. doi:10.1007/978-3-030-72812-0_15 [key langdon2021]
  Evaluates a child by recomputing only the part that differs from its parent and reusing the parent's stored intermediate values, reporting substantial speedups. It is the direct precedent in EC for incremental re-derivation: the proposal extends the idea from evaluating an expression tree to re-developing a project from an edited grammar, re-deriving only what the edited rules reach.

- [V] Devert, A., Bredeche, N. and Schoenauer, M. (2011). Robustness and the halting problem for multicellular artificial ontogeny. IEEE Transactions on Evolutionary Computation 15(3):387-404. doi:10.1109/TEVC.2011.2125969 [key devert2011]
  Addresses when a developmental process should stop: evolved ontogenies are asked to reach and keep a stable phenotype, so that the result does not hinge on an arbitrary number of developmental steps, and the robustness this brings is studied. It names a problem the proposal shares: development has to terminate, and its cost and the stability of what it produces are properties of the material under selection.

## 10. Synthesis: Established Results, Closest Prior Art and the Remaining Gap

### 10.1 Established Results

1. **A compact material expressed into a large phenotype is old and works on regular targets.** Grammars read by a genotype (Ryan et al. 1998; O'Neill and Ryan 2001), L-systems and cellular encodings (Jacob 1994; Gruau 1992; Hornby and Pollack 2002), graph generation grammars (Kitano 1990), CPPNs and HyperNEAT (Stanley 2007; Stanley et al. 2009) and compressed coefficients (Koutník et al. 2013) all evolve something small that expresses something large. The advantage is conditional: it holds on regular problems and fades as regularity falls, where hybrids with direct refinement win (Clune et al. 2011). Grammar mappings also suffer low locality (Rothlauf and Oetzel 2006).
2. **Evolving the grammar itself is established.** Grammars evolve from a meta-grammar (O'Neill and Ryan 2004), per individual with weights (Mégane et al. 2022), as hypergraph grammars that generate populations (Luerssen and Powers 2007), and as learnt stochastic grammars in model-building GP (Shan et al. 2003, 2004; Bosman and de Jong 2004). The representation and the genotype-phenotype map are themselves objects of selection (Toussaint 2003; Wagner and Altenberg 1996).
3. **Grammars can be induced from small records.** Compression induces graph grammars (Jonyer et al. 2004), few-shot data induce usable molecular grammars (Guo et al. 2022), and library learning re-induces a probabilistic grammar from accepted solutions (Ellis et al. 2021).
4. **Evolving edits relative to a large existing artefact works in practice.** Patches relative to programs (Weimer et al. 2009; Le Goues et al. 2012), a large program read as a grammar of its lines with edit lists evolved on it (Langdon and Harman 2015), transplantation between systems (Barr et al. 2015), and industrial deployment with human review as the last stage (Marginean et al. 2019) are all documented. With language models, edits reach whole files (Novikov et al. 2025) and whole agent repositories (Zhang et al. 2025; Wang et al. 2025), and the development of a description into code by a model is practised at the scale of one function (Liu et al. 2024).
5. **The cost of a candidate is studied, piece by piece.** Fitness inheritance (Smith et al. 1995), surrogates and evolution control (Jin 2005), evolved cheap predictors (Schmidt and Lipson 2008), behaviour-based surrogates for programs (Hildebrandt and Branke 2015), sampled tests (Fast et al. 2010), incremental evaluation of a child against its parent (Langdon 2021), evaluation cascades (Novikov et al. 2025), rejection before evaluation (Lange et al. 2025) and the termination of development (Devert et al. 2011).
6. **The evaluators are fragile.** Random search matches GP in repair (Qi et al. 2014); repairs overfit their tests (Smith et al. 2015); a third of mutations are invisible to tests (Schulte et al. 2014); model-proposed edits are valid more often and diverse less often (Brownlee et al. 2023); benchmark score and potential for improvement diverge (Wang et al. 2025).

### 10.2 Closest Prior Art

Three works, or groups of works, come closest, and the paper must distinguish itself from each in its introduction.

- **Langdon and Harman (2015), with GenProg (Le Goues et al. 2012) and the GI survey (Petke et al. 2018).** A large existing program is read as a grammar and evolution acts on a compact list of edits relative to it, screened by tests. This is the nearest match to "evolve something small relative to a large project". The grammar there is a one-rule-per-line transcription used to keep edits well formed; the heritable object is the edit list; the grammar is never compressed, weighted, induced from a history or evolved.
- **Evolved and learnt grammars: O'Neill and Ryan (2004), Mégane et al. (2022), Luerssen and Powers (2007), and grammar-model GP (Shan et al. 2004).** The grammar is the evolving or learnt object, weighted in two of them, generating a population in one, and induced from the selected population in GMPE. This is the nearest match to "a weighted grammar as genome" and "a grammar induced from a record". All of it is demonstrated on small benchmarks, with grammars evolved from scratch or from the population, and with free, deterministic expression.
- **Language-model evolution of large artefacts: AlphaEvolve (Novikov et al. 2025), the Darwin Gödel Machine (Zhang et al. 2025) and the Huxley-Gödel Machine (Wang et al. 2025), with EoH (Liu et al. 2024).** Whole files and agent repositories evolve under model-proposed variation with staged evaluation, a lineage-based value of candidates, and, in EoH, a description developed into code by a model. This is the nearest match in scale and in the role of language-model agents. Each candidate is the artefact itself (or a patch to it), evaluated afresh, with no generative material shared across candidates and no re-derivation.

### 10.3 The Gap This Paper Can Honestly Claim

The idea of evolving a compact generative material in place of its phenotype cannot be claimed: it is the definition of indirect encoding and is decades old. Evolving a grammar, evolving a weighted grammar, inducing a grammar inside an evolutionary loop, evolving edits relative to a large program and using language models as variation and as development are each already done. What the surveyed literature does not contain, as far as this search found, is their conjunction at the scale and in the setting the proposal names:

1. **The unit of heredity for a whole project.** No work found treats a weighted grammar as the heritable material of a whole, multi-artefact project (code, writing, research acts) developed by people and language-model agents together; the evolved grammars above generate one program, graph or network.
2. **Induction from a record of acts.** Grammars in EC are evolved from scratch, from a meta-grammar, or learnt from selected individuals; corpora of human code enter as selection pressure (Schweim et al. 2021). No work found induces the material from a provenance record of who prompted whom, what was generated, committed and accepted, so that the grammar encodes the process that made the project as well as its products.
3. **Development as a costly, agent-performed, partly stochastic process inside the theory.** The cost literature treats evaluation; the developmental literature treats expression as free (GE, CPPNs) or as a fixed simulation (NCA, ontogeny). No work found brings development cost, incremental re-derivation (Langdon 2021 is the nearest, for expression trees) and staged screening with a held-out human stage (Marginean et al. 2019; Novikov et al. 2025, in practice only) into one account of what an evolutionary step costs and how that cost shapes selection.

Three cautions follow from the same literature, and the paper should adopt them as design commitments. First, Clune et al. (2011) predict that a grammar alone will serve a project's irregular parts badly, so the material should be paired with residual direct edits, and the expected gain should be tied to a measured regularity of the project. Second, Qi et al. (2014) and Smith et al. (2015) require random search over the same material edits and direct patch evolution as baselines, and a final evaluation stage held out from the search. Third, Rothlauf and Oetzel (2006) and Kim et al. (2014) require that the locality of material edits and the cost of inducing and updating the grammar be measured and reported, since both can erase the advantage the proposal expects.

## 11. Verification Record

- **Method.** Every DOI was checked with `GET https://api.crossref.org/works/<DOI>` (DataCite as fallback) and every arXiv identifier with `http://export.arxiv.org/api/query?id_list=<id>`, using only the header `User-Agent: reference-checker/1.0`; a title had to match the registry's record after normalisation. Abstracts used to check the commentary were read from arXiv, Crossref and, for DOIs whose Crossref record carries no abstract, from the Semantic Scholar API by DOI where it had one (Luerssen and Powers 2007; Schweim et al. 2021; Brownlee et al. 2023). Commentary on the remaining entries without an available abstract rests on the surveyor's reading of those papers and is worded conservatively. Unknown identifiers were found by Crossref bibliographic queries and accepted only when the returned record matched title and authors. Date: 2026-11-23.
- **BibTeX.** Obtained by content negotiation (`GET https://doi.org/<DOI>`, `Accept: application/x-bibtex`), arXiv entries through their DataCite DOIs `10.48550/arXiv.<id>`. Keys rewritten as lowercase first-author surname and year. Years corrected by hand in seven entries where the registry dates the online-first version or the digitisation: Gruau (1992, COGANN-92), Shan et al. (2003, CEC 2003), Shan et al. (2004), Jin (2005, Soft Computing 9(1)), Kim et al. (2014, GPEM 15(2)), Schulte et al. (2014, GPEM 15(3)), Romera-Paredes et al. (2024, Nature 625). Two all-capitals titles were set in title case.
- **Matching note.** EvoPrompt's arXiv record now carries the title "EvoPrompt: Connecting LLMs with Evolutionary Algorithms Yields Powerful Prompt Optimizers"; the identifier and the paper are the same as under its earlier title, and the entry uses the current one.
- **Unverified.** Kitano (1990) has no registered DOI; it is kept as [U] because the brief names it and the publisher's page confirms its existence and bibliographic details.
- **Venues of arXiv entries.** Several arXiv entries were later published at conferences; those venues were not verified here, so the entries cite the preprints only.
