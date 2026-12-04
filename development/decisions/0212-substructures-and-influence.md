# 0212. Substructures and Influence: Which Coarse Description of One System Tells about Another, Searched by Any Algorithm

- **Status:** Proposed, built and awaiting the user's review; nothing in it is committed.
- **Date:** 2026-12-04
- **Decided by:** the user's word of 2026-12-04, while the systems of nature were being discussed as reconstructed trajectories (`development/ideas/2026-12-04-nature-from-reconstructed-trajectories.md`):

  > "We may even also develop a dynamics substructure/subtopological, you can do this. I think this is mainly for investigate issue like, how some dynamics on time t of a system A, affect to time t''s system B's dynamics structure, etc., we even can utilize information theory to investigate this. But combinatorial investigation is nessary. This is not good... I don't think we really have accurate algorithms for this. So basically optimization algorithms (like GA) are needed. We can write such meta framework, not fix optimization algorithm."

  The module's name and its place are Claude's choice, open to revision.

## 1. Context

The idea record argues that the coupling of natural systems is a question about substructures: which coarse description of one system's dynamics at t tells about which of another's at t′. The descriptions include a region of a reconstructed state space, the shape of recent motion, and a transition.

The pairs of such descriptions grow as a product of Bell numbers, and no exact algorithm reaches the best. kinesis holds what a record identifies of a system's dynamics, but it may not depend on heuresis. heuresis holds search over spaces too large to enumerate, but nothing about dynamics. A separate session is working on ecosystem models. This work is a general method, not a model of nature.

## 2. Decision

- **kinesis's module `substructure`** ([its decision 0010](https://github.com/huangwanhong-maker/kinesis/blob/main/development/decisions/0010-substructures-and-influence.md)) states the problem and depends on no search library:
  - structure maps and their coarsenings;
  - hypotheses of influence;
  - the held-out assessment, with its feasibility;
  - the space's operators;
  - the agglomerative path;
  - the exhaustive search of what can be enumerated;
  - the confirmation part read once.
- **The API composes it with heuresis** (`api/cpp/science/substructure.hpp`, its engine `api/cpp/engines/substructure`, and `science.substructure`).
  - A request names the algorithm: exhaustive, random, genetic, NSGA-II, MAP-Elites or annealing.
  - The result has one form whichever ran.
  - The budget is counted in distinct assessments.
  - A new algorithm is one case in the composition.
- **Checks.**
  - kinesis's `check_substructure` has 52 checks: two propositions proved and checked, a drive found, a common driver removed by its condition, the three verdicts, "not detected" only where the test was powered, and p no finer than the allowed shifts.
  - The API's `check_substructure.py` has 26: five algorithms each finding a drive's lag in eight seeds within 150 assessments, the best confirmed as influence and an independent source not detected.

## 3. Alternatives Considered

- **A genetic algorithm inside kinesis.** Rejected: kinesis's invariant 1, and the user's "not fix optimization algorithm".
- **A new foundation for coupling.** Not proposed. The question is what a record identifies, which is kinesis's. The search is heuresis's.
- **Building it into the ecology domain or klimax.** Rejected: the method names no object in nature, and another session holds the ecosystem work.

## 4. Consequences

- Any two records can be asked what one's structure says about the other's, over a declared space, by any of heuresis's algorithms, with a verdict only from the part of the record no search read.
- **A finding.** Refitted circular shifts keep a shared periodic forcing in the null, so they do not read it as influence; beside such a season neither null has the power to show that nothing more passes, so the verdict is undecidable. A common driver that is not periodic must be named as the condition.
- **Corrected after the survey's Part 6**, the same day: the seasonal null's p-value had been finer than its distinct shifts allowed, and "not detected" had been given without power.
- **Open for the user:**
  - the name;
  - whether reconstruction should have one owner, since klimax's `psr` and the regions here both embed;
  - whether the climate, ecology and urban works should read their couplings through it.
- **Not built:** topological families, joint sources, conditions found by search, estimators for continuous states, nulls for non-stationary records, a comparison with PCMCI and convergent cross mapping, a view in a work.
