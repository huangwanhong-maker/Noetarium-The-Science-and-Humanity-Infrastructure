# Algebraic diagnostics on quartet summaries

Use `evolution::phylogeny` and `<evolution/phylogeny/quartet_algebra.hpp>`. The observation is a 16-bin aggregate distribution for four binary variables. Bit 3 is taxon 0. The three splits are 01|23, 02|13 and 03|12.

```cpp
using namespace evolution::phylogeny::quartet;
auto p = cfn(0, {Q(2,3), Q(3,5), Q(4,5), Q(4,7), Q(1,3)});
auto diagnostic = score(0,p);
auto square_fidelities = recover_positive(0,p);
auto minimum = best_split(p);
```

* **Model.** The symmetric two-state Cavender–Farris–Neyman model has a uniform root and independent edge flips with probability (1 − θ)/2. The fifth parameter is internal. The Walsh coordinate for an odd subset is zero. For an even subset multiply pendant fidelities for selected leaves and the internal fidelity if one side has odd intersection. The inverse transform divides by 16. The tests enumerate both latent binary states independently.
* **Flattening.** Condition on the state at one endpoint of a displayed edge. Each of its two possible values gives an outer product on the two sides, hence rank at most two. `score` uses morphe’s exact tensor flattening to compute the rank and sum of squares of every 3 × 3 minor. This is a polynomial residual. It need not have a likelihood or a universal statistical calibration. See [Snyman, Fox and Bryant on flattening ranks](https://arxiv.org/abs/2111.14961).
* **Fourier test.** For split ab|cd the two even relations are qₐᵦ꜀ᵈ = qₐᵦ q꜀ᵈ and qₐ꜀ qᵦᵈ = qₐᵈ qᵦ꜀. The residual includes odd coordinates. A relabeled single leaf can satisfy the equations yet violate the nonnegative parameter model. Following the distinction in [Matsen’s edge inequalities](https://arxiv.org/abs/0711.3492), `recover_positive` reconstructs all **squared** fidelities, tests their range and sign constraints and rechecks all 16 moments. Zero pair correlations are outside its invertible regime. Failure is inconclusive about boundary models.
* **Sampling.** `frequencies` normalizes counts exactly. `best_split` leaves exact ties unresolved. `bootstrap` uses conditional binomial draws for multinomial resampling with replacement and a caller-owned random generator. It reports three vote counts and ties. Bootstrap totals are limited to 2³¹ − 1 to keep rare categories distinguishable in the floating-point binomial sampler. Exact frequency and invariant calculations accept larger counts. This assumes independent observations. Linkage, mixtures, ascertainment and incomplete lineage sorting require other models. For population networks compare [2026 semialgebraic identifiability work](https://arxiv.org/abs/2606.26673) and [quintet concordance factors](https://arxiv.org/abs/2608.03544).

A single-tree equation, even if satisfied, cannot establish a unique evolutionary history. Star trees, short internal edges and misspecification can yield ambiguous results. For distance and likelihood analyses see the adjacent `distance_trees.hpp` and `likelihood.hpp`. Run `check_evolution_phylogeny_quartet_algebra` for positive, ambiguous and infeasible cases.
