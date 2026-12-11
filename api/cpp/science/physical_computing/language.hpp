// The language family's experiments (substrates/language/; ADR 0218, ADR 0223). The family is provisional: it holds
// Tier IV of *Emerging Computing for Climate Changes* (ch. 62–67, suite EC12), and none of its substrates is a material.
// Each experiment runs a model of language or of an institution and audits a chapter's claims against it; none is a
// computer, so none books an energy of its own (the semantic-energy audit excepted, whose figures are the chapter's).
//
//   language.discourse-chain    the hard-core Fock sector and the four-state discourse chain (fock.hpp; ch. 62, EC12 A)
//   language.grammar            word order lost by symmetrisation, headed Merge trees bound as tensors, pregroups (ch. 62)
//   language.concept-complexes  the knowledge boom counted, gauge closure, melonic growth, silence and triggers (ch. 63)
//   language.belief-diffusion   belief across a translation ridge, and the ridge's lock-in (ch. 64, EC12 B)
//   language.framing-holonomy   framing as an SO(3) connection: drift, alignment, sheaves, anchoring descent (ch. 65, EC12 C)
//   language.social-tipping     adoption coupled to carbon, rate-induced tipping, the naming game (ch. 66, EC12 D)
//   language.semantic-energy    joules per semantic bit of four architectures in wall-plug accounts (ch. 67)
//
// The adapter computes nothing of its own: every number is the domain's, physis's or calx's.
#pragma once

#include "experiment.hpp"

// fock.hpp first: it calls transpose() unqualified, which calx/linalg/rectangular.hpp (included by belief_diffusion.hpp
// through physis's Hodge Laplacian) would make ambiguous by argument-dependent lookup if it came first.
#include <physical_computing/language/fock.hpp>
#include <physical_computing/language/belief_diffusion.hpp>
#include <physical_computing/language/concept_complexes.hpp>
#include <physical_computing/language/framing_holonomy.hpp>
#include <physical_computing/language/grammar.hpp>
#include <physical_computing/language/semantic_energy.hpp>
#include <physical_computing/language/social_tipping.hpp>

#include <calx/linalg/eigenvalues.hpp>
#include <calx/random/stream.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <numbers>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace science::physical_computing {

namespace language_detail {

inline std::string fig(double x, int digits = 4) {
  char b[64];
  std::snprintf(b, sizeof b, "%.*g", digits, x);
  return b;
}
inline double fin(double x) { return std::isfinite(x) ? x : -1; }

inline const std::string provisional =
    " The family is provisional (ADR 0218): it holds the monograph's Tier IV (ch. 62–67), and whether models of language and "
    "institutions belong in physical computing, linguistics or sociology is undecided.";
inline const std::string not_a_computer =
    " The substrate is a model of people and their language, not a computer: there is no material, and no encoding or readout "
    "fixed in advance, so no square commutes and no energy is computed.";

inline std::vector<std::string> limits_of_model(std::vector<std::string> own) {
  std::vector<std::string> l = {"provisional family: the monograph's Tier IV (ch. 62–67, ADR 0218), whose place in the domains is undecided",
                                "a model of people and language, not a computer: no material substrate and no encoding or readout fixed in advance, "
                                "so the energy account is empty and its comparison unknown"};
  for (auto& s : own) l.push_back(std::move(s));
  return l;
}

// The workload every model of the family shares: no task, so no digital program does the same.
inline void model_workload(oh::Workload& w) {
  w.core_energy = -1;
  w.digital_operations = -1;   // Tier IV defines no task with an encoding and a readout (README §3): no digital program does the same
  w.digital_memory_bits = -1;
}

}  // namespace language_detail

inline void add_language(Catalogue& c) {
  namespace lg = ::physical_computing::language;
  using language_detail::fig;
  using language_detail::fin;
  using language_detail::not_a_computer;
  using language_detail::provisional;
  const double pi = std::numbers::pi;

  // ---- the hard-core Fock sector and the discourse chain -----------------------------------------------------------
  {
    Experiment e;
    e.id = "language.discourse-chain";
    e.family = "language", e.substrate = "hard-core semantic Fock sector and its discourse chain (a model; no material substrate)";
    e.title = "Concepts as modes, and a four-state discourse chain";
    e.header = "substrates/language/include/physical_computing/language/fock.hpp";
    e.model = "K two-level occupations with creation, silence and merge operators; the four-state Markov chain Q_lang of engine EC12 by physis's GTH algorithm and calx's expm";
    e.about = "Ch. 62 reads concepts as modes that discourse creates and merges, and a conversation as a four-state Markov chain. The run evolves the chain "
              "from a chosen state, gives its stationary law, currents and spectrum, and tests the chapter's claims: its exact stationary law, its "
              "polynomial, its fermions and the cost of its broken detailed balance, the last with a declared reverse rate." +
              not_a_computer + provisional;
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 62 and suite EC12, Part A", "Schnakenberg 1976, Rev. Mod. Phys. 48, 571"};
    e.task = "none: a phenomenon (Tier IV fixes no encoding and readout)";
    e.profile = "language.discourse-chain";
    e.rule = "none";
    e.params = {
        {"reverse", "reverse rate on the edge 3 → 0", "1/unit", 0.0, 0.0, 0.2, false, false, "the chapter's chain has none (its edge 3 → 0 is one-way)"},
        {"horizon", "time evolved", "unit", 30, 1, 200, false, false, "in the chain's unit of time, which the engine does not state"},
        {"start", "starting state", "", 0, 0, 3, true, false, "0 silence, 1 concept 1, 2 concept 2, 3 both"},
        {"concepts", "concepts K in the sector", "", 3, 2, 6, true, false, "for the algebra: 2^K states"},
        {"points", "times sampled", "", 200, 20, 1000, true, false, ""},
        {"unit", "the chain's unit of time", "s", 1, 1e-3, 1e7, false, true, "declared: the engine states none"},
    };
    e.run = [](const Args& a) {
      const double eps = a("reverse"), T = a("horizon");
      lg::Matrix Q = lg::discourse_generator();
      Q(3, 0) = eps, Q(0, 0) -= eps;  // column convention: Q(i, j) the rate from j to i
      const lg::DiscourseChain chain(Q), chapter;
      const auto p = chain.stationary();
      const auto J = chain.currents();
      const double ep = chain.entropy_production();
      auto real_spectrum = [](const lg::Matrix& M) {
        std::vector<double> re;
        for (auto z : calx::linalg::eigenvalues(M)) re.push_back(z.real());
        std::sort(re.begin(), re.end());
        return re;  // ascending; the last is the zero
      };
      const auto ev = real_spectrum(Q), ev0 = real_spectrum(chapter.generator());
      const double gap = -ev[2];
      // evolution from the chosen state
      std::vector<double> p0(4, 0.0), t;
      p0[a.count("start")] = 1;
      std::vector<std::vector<double>> traj(4);
      const std::size_t np = a.count("points");
      for (std::size_t k = 0; k <= np; k++) {
        const double tk = T * static_cast<double>(k) / static_cast<double>(np);
        const auto pk = chain.evolve(p0, tk);
        t.push_back(tk);
        for (int s = 0; s < 4; s++) traj[s].push_back(pk[s]);
      }
      // the chapter's stationary law and polynomial
      const auto pc = chapter.stationary();
      const double want[4] = {69.0 / 675, 115.0 / 675, 171.0 / 675, 320.0 / 675};
      double law = 0;
      for (int s = 0; s < 4; s++) law = std::max(law, std::fabs(pc[s] - want[s]));
      std::vector<long long> A(16);
      for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) A[i * 4 + j] = std::llround(100 * chapter.generator()(i, j));
      const auto poly = lg::characteristic_polynomial(A, 4);
      const double coef = static_cast<double>(poly[2]) / 1e4;
      // the sector's algebra
      const lg::HardCoreSector h(a.count("concepts"));
      double comm = 0, anti = 1e300;
      for (std::size_t i = 1; i <= h.concepts(); i++)
        for (std::size_t j = i + 1; j <= h.concepts(); j++) {
          const auto Ci = h.creation(i), Cj = h.creation(j);
          comm = std::max(comm, lg::frobenius(Ci * Cj - Cj * Ci));
          anti = std::min(anti, lg::frobenius(Ci * Cj + Cj * Ci));
        }

      Result r;
      r.summary = "From state " + std::to_string(a.count("start")) + " the chain relaxes at the spectral gap " + fig(gap, 6) + " to its stationary law (" + fig(p[0], 4) + ", " +
                  fig(p[1], 4) + ", " + fig(p[2], 4) + ", " + fig(p[3], 4) + ")" + (std::isfinite(ep) ? ", dissipating " + fig(ep, 4) + " per unit." : ", its entropy production infinite.");
      r.values = {value("p0", "stationary probability of silence", p[0]), value("p1", "of concept 1", p[1]), value("p2", "of concept 2", p[2]),
                  value("p3", "of both", p[3]), value("gap", "spectral gap", gap, "1/unit"),
                  value("entropy", "entropy production", fin(ep), "1/unit", std::isfinite(ep) ? "Schnakenberg's" : "infinite: an edge carries flow one way only"),
                  value("a012", "cycle affinity 0 → 1 → 2", lg::cycle_affinity(Q, {0, 1, 2}), "", "ln 3/2 in the chapter's chain"),
                  value("a123", "cycle affinity 1 → 2 → 3", lg::cycle_affinity(Q, {1, 2, 3}), "", "ln 4/3 in the chapter's chain")};
      r.series.push_back(series("evolution", "occupation probabilities from the starting state", "time", "unit", t, "probability", "", {"silence", "concept 1", "concept 2", "both"},
                                {traj[0], traj[1], traj[2], traj[3]}));
      Series bars;
      bars.id = "currents", bars.title = "stationary currents round the cycle 0 → 1 → 2 → 3 → 0", bars.kind = "bars";
      bars.x = {0, 1, 2, 3}, bars.names = {"J"}, bars.ys = {{J(1, 0), J(2, 1), J(3, 2), J(0, 3)}};
      bars.x_label = "edge (0→1, 1→2, 2→3, 3→0)", bars.y_label = "net current", bars.y_unit = "1/unit";
      r.series.push_back(bars);

      r.claims.push_back(claim("ch62.stationary", "The discourse chain's stationary law is exactly (69, 115, 171, 320)/675", "Huang 2026, ch. 62; EC12 Part A", law < 1e-15,
                               "by physis's GTH algorithm, largest difference " + fig(law, 2)));
      r.claims.push_back(claim("ch62.polynomial", "The characteristic polynomial's linear coefficient (scaled) is 0.4889", "Huang 2026, ch. 62", std::fabs(coef - 0.4889) < 1e-4,
                               "det(λI − 100Q) = λ⁴ + " + std::to_string(poly[3]) + "λ³ + " + std::to_string(poly[2]) + "λ² + " + std::to_string(poly[1]) +
                                   "λ by Faddeev and LeVerrier's integer recursion: the coefficient is " + fig(coef, 5)));
      r.claims.push_back(claim("ch62.spectrum", "The relaxation rates are −0.258208, −0.457273, −0.514519", "Huang 2026, ch. 62; EC12 Part A",
                               std::max({std::fabs(ev0[2] + 0.258208), std::fabs(ev0[1] + 0.457273), std::fabs(ev0[0] + 0.514519)}) < 5e-7,
                               "calx's eigenvalues: " + fig(ev0[2], 7) + ", " + fig(ev0[1], 7) + ", " + fig(ev0[0], 7)));
      r.claims.push_back(claim("ch62.fermions", "The sector's concept modes are fermions (they anticommute)", "Huang 2026, ch. 62", comm > 0 && anti < 1e-12,
                               "for K = " + std::to_string(h.concepts()) + ": max ‖C_iC_j − C_jC_i‖_F = " + fig(comm, 3) + ", min ‖C_iC_j + C_jC_i‖_F = " + fig(anti, 3) +
                                   ": the modes commute, hard-core bosons"));
      r.claims.push_back(claim("ch62.cost", "The chain's broken detailed balance carries a finite thermodynamic cost (Schnakenberg's entropy production)", "Huang 2026, ch. 62",
                               std::isfinite(ep),
                               std::isfinite(ep) ? "with a reverse rate " + fig(eps, 3) + " on the edge 3 → 0 the production is " + fig(ep, 5) + " per unit"
                                                 : std::string("the edge 3 → 0 has no reverse, so the production is infinite; the chapter's chain is this case (declare a reverse rate to make it finite)")));

      oh::Workload& w = r.workload;
      language_detail::model_workload(w);
      w.duration = T * a("unit");
      w.samples_in = 1, w.bits_in = 2;          // the starting state, one of four
      w.samples_out = 4, w.bits_out = 4 * 64;   // the four probabilities, as the simulator carries them
      w.source = "language.discourse-chain, deterministic";
      r.limits = language_detail::limits_of_model({"rates are the engine's declarations, in no stated unit of time; the unit is declared",
                                                   "two concepts in the chain; exclusive occupation (no repetition of a concept)"});
      return r;
    };
    c.add(std::move(e));
  }

  // ---- syntax: symmetrisation, Merge trees, pregroups -----------------------------------------------------------------
  {
    Experiment e;
    e.id = "language.grammar";
    e.family = "language", e.substrate = "symmetrised words, headed Merge trees bound as tensors, and a pregroup grammar (a model; no material substrate)";
    e.title = "Word order, Merge and typing";
    e.header = "substrates/language/include/physical_computing/language/grammar.hpp";
    e.model = "the symmetriser and its surviving fraction ρ(d, n); headed Merge trees encoded as role–filler tensors and as Smolensky's superposition; "
              "a free pregroup reduced by interval dynamic programming, meanings contracted along the reduction (Coecke, Sadrzadeh and Clark 2010)";
    e.about = "Ch. 62 claims that a bag of words collapses super-exponentially, that tensor binding of Merge trees is faithful, and that typing carries the "
              "polarity of a sentence. The run counts the surviving fraction of word orders, encodes every headed tree of a size, and types and composes "
              "'warming accelerates release' both ways round." +
              not_a_computer + provisional;
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 62 (Minimalist Lexical Merge Algebra; Bag-of-Words Compositional Collapse)",
                 "Smolensky 1990, Artificial Intelligence 46, 159", "Coecke, Sadrzadeh and Clark 2010, Linguistic Analysis 36, 345"};
    e.task = "none: a phenomenon (Tier IV fixes no encoding and readout)";
    e.profile = "language.grammar";
    e.rule = "none";
    e.params = {
        {"d", "vocabulary d", "", 1000, 2, 1e6, true, true, "for ρ(d, n), the surviving fraction of ordered words"},
        {"n", "sentence length n", "", 10, 1, 40, true, false, ""},
        {"d0", "vocabulary for the decay", "", 5, 2, 100, true, false, "ρ(d₀, n) followed over n to 100"},
        {"leaves", "tree leaves", "", 4, 2, 5, true, false, "every headed tree of this size, superposed at depth leaves − 1"},
        {"fillers", "fillers V", "", 2, 1, 3, true, false, ""},
        {"dim", "dimension of the noun space", "", 2, 2, 4, true, false, "the sentence space has the same dimension"},
        {"seed", "seed", "", 2026, 0, 1000000, true, false, "the verb tensor's keyed normal draws"},
        {"unit", "time per sentence", "s", 1, 0.01, 100, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      const std::size_t d = a.count("d"), n = a.count("n"), d0 = a.count("d0"), leaves = a.count("leaves"), dim = a.count("dim");
      const int V = static_cast<int>(a.count("fillers"));
      const std::uint64_t seed = a.count("seed");
      const double rho = lg::survival_ratio(d, n);
      // the decay at fixed d₀
      std::vector<double> ks, rhos, bounds, steps;
      for (std::size_t k = 1; k <= 100; k++) {
        ks.push_back(static_cast<double>(k)), rhos.push_back(lg::survival_ratio(d0, k)), bounds.push_back(lg::survival_bound(d0, k));
        steps.push_back(lg::survival_ratio(d0, k + 1) / lg::survival_ratio(d0, k) * static_cast<double>(d0));
      }
      // trees, their superposed images and the lost head
      const std::size_t D = leaves - 1;
      std::vector<double> counts, images, sizes;
      double overlap = 0;
      for (std::size_t m = 1; m <= leaves; m++) {
        const auto trees = lg::all_trees(m, V);
        std::set<std::vector<double>> distinct;
        for (const auto& t : trees) distinct.insert(lg::superposed(lg::encode(t), V, D));
        sizes.push_back(static_cast<double>(m)), counts.push_back(static_cast<double>(trees.size())), images.push_back(static_cast<double>(distinct.size()));
        if (m == leaves) {
          const std::vector<std::vector<double>> v(distinct.begin(), distinct.end());
          for (std::size_t i = 0; i < v.size(); i++)
            for (std::size_t j = i + 1; j < v.size(); j++) {
              double ab = 0, aa = 0, bb = 0;
              for (std::size_t k = 0; k < v[i].size(); k++) ab += v[i][k] * v[j][k], aa += v[i][k] * v[i][k], bb += v[j][k] * v[j][k];
              overlap = std::max(overlap, ab / std::sqrt(aa * bb));
            }
        }
      }
      bool head_lost = true;
      for (std::size_t n1 = 1; n1 < leaves; n1++)
        for (std::size_t n2 = 1; n1 + n2 <= leaves; n2++)
          for (const auto& x : lg::all_trees(n1, V))
            for (const auto& y : lg::all_trees(n2, V))
              head_lost = head_lost && lg::superposed(lg::encode(lg::merge_left(x, y)), V, D) == lg::superposed(lg::encode(lg::merge_right(x, y)), V, D);
      // the Definition's one object, Merge_L(α, β) = Merge_R(β, α), under the dense encoding (trees of up to three leaves, depth 2)
      double same_object = 0;
      std::size_t pairs = 0;
      for (std::size_t n1 = 1; n1 <= 2; n1++)
        for (std::size_t n2 = 1; n1 + n2 <= 3; n2++)
          for (const auto& x : lg::all_trees(n1, V))
            for (const auto& y : lg::all_trees(n2, V)) {
              const auto L = lg::dense(lg::encode(lg::merge_left(x, y)), V, 2), R = lg::dense(lg::encode(lg::merge_right(y, x)), V, 2);
              double ab = 0;
              for (std::size_t k = 0; k < L.size(); k++) ab += L[k] * R[k];
              same_object = std::max(same_object, std::fabs(ab)), pairs++;
            }
      // pregroup typing and meanings
      const lg::SimpleType nt{0, 0}, nr{0, 1}, nl{0, -1}, st{1, 0};
      const bool john = lg::reduce({nt, nr, st, nl, nt}, st).has_value(), loves_first = lg::reduce({nr, st, nl, nt, nt}, st).has_value();
      calx::random::Stream rng(seed, 12, 10, 623);
      const lg::CompositionalModel model({dim, dim});
      std::vector<double> Vt(dim * dim * dim);
      for (auto& x : Vt) x = rng.normal();
      std::vector<double> va(dim), vb(dim);
      if (dim == 2) va = {0.8, 0.2}, vb = {0.1, 0.9};  // the check's nouns
      else
        for (std::size_t i = 0; i < dim; i++) va[i] = rng.uniform(), vb[i] = rng.uniform();
      const lg::Word warming{{nt}, va}, release{{nt}, vb}, verb{{nr, st, nl}, Vt};
      const auto m1 = model.meaning({warming, verb, release}, st), m2 = model.meaning({release, verb, warming}, st);
      double polarity = -1;
      if (m1 && m2) {
        polarity = 0;
        for (std::size_t k = 0; k < dim; k++) polarity += ((*m1)[k] - (*m2)[k]) * ((*m1)[k] - (*m2)[k]);
        polarity = std::sqrt(polarity);
      }

      Result r;
      r.summary = "Of " + fig(std::pow(static_cast<double>(d), static_cast<double>(n)), 3) + " ordered sentences of length " + std::to_string(n) + " over " + std::to_string(d) +
                  " words, a fraction " + fig(rho, 4) + " survive symmetrisation; superposition keeps " + fig(images.back(), 6) + " images of " + fig(counts.back(), 6) +
                  " headed trees, and both orders of 'warming accelerates release' are typed sentences.";
      r.values = {value("rho", "surviving fraction ρ(d, n)", rho), value("step", "ρ(d₀, 101)/ρ(d₀, 100) × d₀", steps.back(), "", "1 is a geometric decay at the rate 1/d₀"),
                  value("trees", "headed trees of the size", counts.back()), value("images", "their distinct superposed images", images.back()),
                  value("overlap", "largest cosine between distinct images", overlap), value("same", "|⟨Merge_L(α, β), Merge_R(β, α)⟩| under the dense encoding", same_object),
                  value("polarity", "‖meaning(warming, release) − meaning(release, warming)‖", polarity), value("john", "'John loves Mary' reduces to s", john ? 1 : 0, "", loves_first ? "and so does 'loves John Mary'" : "and 'loves John Mary' does not")};
      auto s1 = series("decay", "the surviving fraction ρ(d₀, n) and the chapter's bound", "sentence length n", "", ks, "fraction", "", {"ρ(d₀, n)", "bound"}, {rhos, bounds});
      s1.log_y = true;
      r.series.push_back(s1);
      r.series.push_back(series("step", "the decay's step ratio ρ(d₀, n+1)/ρ(d₀, n) × d₀", "sentence length n", "", ks, "step × d₀", "", {"step × d₀"}, {steps}));
      Series bars;
      bars.id = "trees", bars.title = "headed trees and their distinct images under superposition, by number of leaves", bars.kind = "bars";
      bars.x = sizes, bars.names = {"trees", "distinct superposed images"}, bars.ys = {counts, images}, bars.log_y = true;
      bars.x_label = "leaves", bars.y_label = "count";
      r.series.push_back(bars);

      r.claims.push_back(claim("ch62.rho", "ρ(1000, 10) = 2.88e−7", "Huang 2026, ch. 62", std::fabs(lg::survival_ratio(1000, 10) / 2.88e-7 - 1) < 2e-3,
                               "computed " + fig(lg::survival_ratio(1000, 10), 5)));
      r.claims.push_back(claim("ch62.collapse", "At fixed vocabulary the bag-of-words collapse is super-exponential in the sentence length", "Huang 2026, ch. 62, Theorem 'Bag-of-Words Compositional Collapse', Claim 1",
                               steps.back() < 0.5,
                               "at d₀ = " + std::to_string(d0) + " the step ratio times d₀ is " + fig(steps.front(), 4) + " at n = 1 and " + fig(steps.back(), 5) +
                                   " at n = 100, tending to 1: the decay is geometric at the rate 1/d₀"));
      r.claims.push_back(claim("ch62.faithful", "Tensor binding is faithful to the Definition's objects: Merge_L(α, β) and Merge_R(β, α), one object, have one image",
                               "Huang 2026, ch. 62, Definition 'Minimalist Lexical Merge Algebra' and Lemma 'Resource-Sensitive Tensor Binding Faithfulness'", same_object > 1 - 1e-12,
                               "over " + std::to_string(pairs) + " pairs of trees the largest |inner product| of their unit images is " + fig(same_object, 3) + ": orthogonal"));
      r.claims.push_back(claim("ch62.head", "Smolensky's superposed binding keeps the head of a Merge", "Huang 2026, ch. 62", !head_lost,
                               std::string(head_lost ? "Merge_L(T₁, T₂) and Merge_R(T₁, T₂) have one image for every pair up to " : "some pairs differ up to ") +
                                   std::to_string(leaves) + " leaves; " + fig(images.back(), 6) + " images for " + fig(counts.back(), 6) + " trees"));
      r.claims.push_back(claim("ch62.polarity", "Pregroup typing carries the polarity of 'warming accelerates release'", "Huang 2026, ch. 62", m1.has_value() != m2.has_value(),
                               std::string("both orders reduce to s: ") + (m1 && m2 ? "yes" : "no") + "; their meanings differ by " + fig(polarity, 4) +
                                   ", so the verb's tensor carries the polarity, not the typing"));

      oh::Workload& w = r.workload;
      language_detail::model_workload(w);
      w.duration = a("unit");
      w.samples_in = 3, w.bits_in = 3 * 64.0 * static_cast<double>(dim);   // three words, their vectors as the simulator carries them
      w.samples_out = static_cast<double>(dim), w.bits_out = 64.0 * static_cast<double>(dim);
      w.source = "language.grammar, seed " + std::to_string(seed);
      r.limits = language_detail::limits_of_model({"the pregroup reducer is provisional, to move to morphe's formal grammars",
                                                   "depth and fillers are kept small: the dense encoding grows as (V(2^{D+1} − 1))ⁿ"});
      return r;
    };
    c.add(std::move(e));
  }

  // ---- concept complexes --------------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "language.concept-complexes";
    e.family = "language", e.substrate = "concept complexes, their gauge closure, melonic growth and silence (a model; no material substrate)";
    e.title = "The knowledge boom, gauge closure and silence";
    e.header = "substrates/language/include/physical_computing/language/concept_complexes.hpp";
    e.model = "the boom's closed forms against enumeration; flat labellings by gauge closure; the Fuss–Catalan melonic series and its critical point; "
              "silence projectors and guarded triggers on truncated canonical and Doi–Peliti modes";
    e.about = "Ch. 63 counts the triads M disciplines of k concepts can form, prunes them by gauge closure, grows them as melonic graphs, and guards their "
              "triggers by silence. The run counts the boom at the chosen size, enumerates flat labellings, follows the melonic branch, and builds the "
              "silence algebra and its trigger on a truncated space." +
              not_a_computer + provisional;
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 63 and suite EC12's boom table", "Gurau 2011, Ann. Henri Poincaré 12, 829",
                 "Doi 1976, J. Phys. A 9, 1465; Peliti 1985, J. Physique 46, 1469"};
    e.task = "none: a phenomenon (Tier IV fixes no encoding and readout)";
    e.profile = "language.concept-complexes";
    e.rule = "none";
    e.params = {
        {"M", "disciplines M", "", 8, 1, 100, true, false, ""},
        {"k", "concepts per discipline k", "", 20, 3, 100, true, false, ""},
        {"group", "gauge group order |G| (cyclic)", "", 3, 2, 5, true, false, "flat labellings are enumerated: |G|^{C(v, 2)} labellings"},
        {"v", "vertices of the complete graph", "", 4, 3, 5, true, false, ""},
        {"d", "melonic degree d", "", 3, 2, 7, true, false, ""},
        {"g", "coupling g/g_c", "", 0.5, 0.0, 1.0, false, false, ""},
        {"cutoff", "occupation cutoff", "", 4, 1, 8, true, false, "two modes, (cutoff + 1)² states"},
        {"rate", "trigger rate λ₀", "1/unit", 0.7, 0.01, 10, false, true, ""},
        {"unit", "time per reading", "s", 1, 1e-3, 1e7, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      const std::size_t M = a.count("M"), k = a.count("k"), G = a.count("group"), v = a.count("v"), cut = a.count("cutoff");
      const int d = static_cast<int>(a.count("d"));
      const double lam = a("rate");
      const auto b = lg::knowledge_boom(M, k);
      bool enumerated = true;
      if (M * k <= 60) {
        const auto be = lg::knowledge_boom_by_enumeration(M, k);
        enumerated = be.total == b.total && be.intra == b.intra && be.cross == b.cross && be.tri_disciplinary == b.tri_disciplinary;
      }
      // the boom's growth with K = 2M concepts chosen from kM
      const double kd = static_cast<double>(k), q = 2 / kd, limit = -kd * (q * std::log(q) + (1 - q) * std::log(1 - q));
      std::vector<double> Ms, lns, lim;
      for (double m = 1; m <= 1000; m *= 1.2) Ms.push_back(m), lns.push_back(lg::log_choose(kd * m, 2 * m) / m), lim.push_back(limit);
      // EC12's table
      const std::uint64_t want[5] = {1330, 10660, 85320, 287980, 682640};
      const std::uint64_t Mt[5] = {1, 2, 4, 6, 8};
      bool table = true;
      for (int i = 0; i < 5; i++) table = table && lg::knowledge_boom(Mt[i], 20).total == want[i];
      const auto b8 = lg::knowledge_boom(8, 20);
      table = table && b8.intra == 10640 && b8.cross == 672000 && b8.tri_disciplinary == 448000;
      // gauge closure
      const auto flat = lg::flat_connections(lg::cyclic_group(G), v);
      std::uint64_t expected = 1, all = 1;
      for (std::size_t i = 0; i + 1 < v; i++) expected *= G;
      for (std::size_t i = 0; i < v * (v - 1) / 2; i++) all *= G;
      // melonic growth
      const double gc = lg::critical_coupling(d), uc = lg::critical_amplitude(d), u = lg::melonic_branch(a("g") * gc, d), ugc = lg::melonic_branch(gc, d);
      std::vector<double> gs, us;
      for (int i = 0; i <= 100; i++) gs.push_back(i / 100.0), us.push_back(lg::melonic_branch(gc * i / 100.0, d));
      // silence and triggers
      const lg::SilenceAlgebra one(1, cut, lg::Normalisation::canonical);
      const auto diff = one.silence_series(0, cut) - one.silence({0});
      double poly = 0;
      for (std::size_t i = 0; i < diff.n; i++)
        for (std::size_t j = 0; j < diff.n; j++) poly = std::max(poly, std::fabs(diff(i, j)));
      const lg::SilenceAlgebra can(2, cut, lg::Normalisation::canonical), dp(2, cut, lg::Normalisation::doi_peliti);
      const auto cc = lg::column_sums(can.trigger({0}, 1, lam)), cd = lg::column_sums(dp.trigger({0}, 1, lam));
      double leak = 0, leak_dp = 0;
      for (std::size_t j = 0; j < can.dimension(); j++)
        if (can.occupation(j, 1) < can.cutoff()) leak = std::max(leak, std::fabs(cc[j])), leak_dp = std::max(leak_dp, std::fabs(cd[j]));
      const double leak1 = cc[can.stride(1)];  // the state n = (0, 1): λ₀(√2 − 1) when the cutoff admits n_β = 2

      Result r;
      r.summary = std::to_string(M) + " disciplines of " + std::to_string(k) + " concepts form " + fig(static_cast<double>(b.total), 6) + " pairs and triads, " +
                  fig(100 * b.cross_share(), 4) + "% of them across disciplines; gauge closure keeps " + fig(static_cast<double>(flat), 6) + " of " +
                  fig(static_cast<double>(all), 6) + " labellings.";
      r.values = {value("total", "pairs and triads", static_cast<double>(b.total)), value("ratio", "per concept", b.ratio()), value("cross", "share across disciplines", b.cross_share()),
                  value("flat", "flat labellings", static_cast<double>(flat)), value("pruning", "kept by gauge closure", static_cast<double>(flat) / static_cast<double>(all)),
                  value("u", "melonic amplitude u(g)", u), value("ugc", "u at g_c", ugc, "", "(d + 1)/d = " + fig(uc, 6)),
                  value("leak", "largest column sum of the canonical trigger", leak, "1/unit", "0 conserves probability")};
      auto s1 = series("growth", "ln C(kM, 2M)/M against M, and its limit k H(2/k)", "disciplines M", "", Ms, "ln C / M", "", {"ln C(kM, 2M)/M", "k H(2/k)"}, {lns, lim});
      s1.log_x = true;
      r.series.push_back(s1);
      r.series.push_back(series("melonic", "the melonic branch u(g) up to the critical coupling", "g/g_c", "", gs, "u", "", {"u(g)"}, {us}));
      Series bars;
      bars.id = "boom", bars.title = "pairs and triads by kind at the run's size", bars.kind = "bars";
      bars.x = {0, 1, 2}, bars.names = {"count"};
      bars.ys = {{static_cast<double>(b.intra), static_cast<double>(b.cross - b.tri_disciplinary), static_cast<double>(b.tri_disciplinary)}};
      bars.x_label = "within one discipline · across two · across three", bars.y_label = "count", bars.log_y = true;
      r.series.push_back(bars);

      r.claims.push_back(claim("ec12.boom", "EC12's boom table at k = 20 (1330, 10660, 85320, 287980, 682640; at M = 8, 98.44% across disciplines)", "Huang 2026, ch. 63; EC12",
                               table && enumerated,
                               "closed forms reproduce the table; at M = 8 the share is " + fig(100 * b8.cross_share(), 4) + "%" +
                                   (M * k <= 60 ? std::string("; at the run's size the closed forms equal enumeration: ") + (enumerated ? "yes" : "no") : std::string())));
      r.claims.push_back(claim("ch63.superexponential", "Choosing 2M concepts from kM lifts the boom super-exponentially in M", "Huang 2026, ch. 63, Claim 3",
                               lns.back() > limit,
                               "ln C(kM, 2M)/M rises to " + fig(lns.back(), 5) + " at M = " + fig(Ms.back(), 4) + " against the limit k H(2/k) = " + fig(limit, 5) + ": exponential"));
      r.claims.push_back(claim("ch63.gauge", "Gauge closure prunes labellings by |G|^{−C(v−1, 2)}", "Huang 2026, ch. 63", flat == expected,
                               "flat labellings of K_" + std::to_string(v) + " over ℤ_" + std::to_string(G) + ": " + std::to_string(flat) + " by enumeration, |G|^{v−1} = " +
                                   std::to_string(expected)));
      r.claims.push_back(claim("ch63.melonic", "The melonic series reaches u(g_c) = (d + 1)/d at its critical coupling", "Huang 2026, ch. 63", std::fabs(ugc - uc) < 1e-7,
                               "u(g_c) = " + fig(ugc, 9) + " at g_c = " + fig(gc, 6) + " (d = " + std::to_string(d) + ")"));
      r.claims.push_back(claim("ch63.silence", "Silence is not a polynomial in a and a† (Claim 1)", "Huang 2026, ch. 63", poly > 1e-12,
                               "on a mode truncated at " + std::to_string(cut) + ", the normal-ordered series to that order equals the projector to " + fig(poly, 2)));
      r.claims.push_back(claim("ch63.trigger", "The trigger λ₀(a†_β − 1)P_{0,S}, as the Definition writes it, conserves probability", "Huang 2026, ch. 63", leak < 1e-12,
                               "canonical normalisation: the column at n_β = 1 sums to " + fig(leak1, 4) + (cut >= 2 ? " (λ₀(√2 − 1))" : "") + " and the largest below the cutoff to " + fig(leak, 4) +
                                   " (λ₀(√(n + 1) − 1) grows with the occupation); Doi–Peliti: " + fig(leak_dp, 2)));

      oh::Workload& w = r.workload;
      language_detail::model_workload(w);
      w.duration = a("unit");
      w.samples_in = 2, w.bits_in = 2 * 64;   // M and k
      w.samples_out = 1, w.bits_out = 64;     // the count
      w.source = "language.concept-complexes, deterministic";
      r.limits = language_detail::limits_of_model({"only the combinatorics of the coloured group field theory is built, not its physics",
                                                   "the Hodge and sheaf readings of ch. 63 are in the checks, not run here"});
      return r;
    };
    c.add(std::move(e));
  }

  // ---- belief across a translation ridge --------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "language.belief-diffusion";
    e.family = "language", e.substrate = "belief diffusing across a translation ridge, and the ridge's lock-in (a model; no material substrate)";
    e.title = "Belief across a translation ridge";
    e.header = "substrates/language/include/physical_computing/language/belief_diffusion.hpp";
    e.model = "Laplace–Beltrami diffusion on [−1, 1] with g = 1 + κ exp(−(x/σ)²), solved exactly in arc length by a cosine series; the ridge's lock-in "
              "dθ/dτ = (s − θ) − rθe^{−θ} − uθ, its fold and bottleneck passage";
    e.about = "Ch. 64 reads translation between communities as diffusion across a ridge in a metric, and the ridge's persistence as a bistable lock-in. "
              "The run diffuses a belief from one side, reports how much crosses as a coordinate and as an invariant fraction, reproduces EC12 Part B's "
              "scheme, and follows the lock-in's passage near its fold." +
              not_a_computer + provisional;
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 64 and suite EC12, Part B", "Strogatz, Nonlinear Dynamics and Chaos, §4.3 (bottlenecks)"};
    e.task = "none: a phenomenon (Tier IV fixes no encoding and readout)";
    e.profile = "language.belief-diffusion";
    e.rule = "none";
    e.params = {
        {"kappa", "ridge height κ", "", 14, 0, 200, false, false, "EC12 uses 14"},
        {"sigma", "ridge width σ", "", 0.25, 0.1, 0.5, false, false, ""},
        {"x0", "belief's start x₀", "", -0.65, -0.95, -0.05, false, false, ""},
        {"w", "belief's width", "", 0.12, 0.05, 0.3, false, false, ""},
        {"T", "time diffused", "unit", 0.3, 0.01, 2, false, false, ""},
        {"s", "ridge steepness s", "", 6, 4.5, 12, false, false, "the lock-in law's"},
        {"r", "ridge coupling r", "", 20, 1, 100, false, true, "bistable at s = 6 for r in about (13.3, 30.4)"},
        {"delta", "investment above the fold δ", "", 0.05, 1e-3, 1, false, true, "u = ũ_c + δ"},
        {"cells", "cells of the grid", "", 2000, 400, 8000, true, false, "rounded to a multiple of 4; the series has 600 modes"},
        {"unit", "the model's unit of time", "s", 1, 1e-3, 1e9, false, true, "declared"},
    };
    e.run = [](const Args& a) {
      const double kappa = a("kappa"), sigma = a("sigma"), x0 = a("x0"), w0 = a("w"), T = a("T");
      const std::size_t cells = 4 * std::max<std::size_t>(1, static_cast<std::size_t>(std::lround(a("cells") / 4)));
      const lg::Ridge rk{kappa, sigma}, r0{0, sigma};
      const lg::RectifiedDiffusion dk(rk, x0, w0, cells), d0(r0, x0, w0, cells);
      std::vector<double> ts, fr, fc, ff;
      for (int i = 1; i <= 40; i++) {
        const double t = T * i / 40.0;
        ts.push_back(t), fr.push_back(dk.riemannian_fraction_beyond(0, t)), fc.push_back(dk.coordinate_fraction_beyond(0, t)), ff.push_back(d0.coordinate_fraction_beyond(0, t));
      }
      const double riem = fr.back(), coord = fc.back(), flat = ff.back();
      const double att_r = flat / riem, att_c = flat / coord;
      const double dist = lg::arc_length(rk, x0, 0), sigk = std::sqrt(w0 * w0 * rk.g(x0) / 2 + 2 * T);
      const double free_est = 0.5 * std::erfc(dist / (std::sqrt(2.0) * sigk));
      const double L = dk.span(), lo = lg::span_lower_bound(kappa, sigma), hi = lg::span_upper_bound(kappa, sigma);
      const double mix = d0.eigenvalue(1) / dk.eigenvalue(1);
      const auto e0 = lg::ec12_scheme(0), e14 = lg::ec12_scheme(14);
      const double partB = std::max({std::fabs(e0.geodesic - 2.0), std::fabs(e14.geodesic - 3.5187981176553675), std::fabs(e0.crossed - 0.23168060790321934),
                                     std::fabs(e14.crossed - 0.0132373883534846), std::fabs(e0.crossed / e14.crossed - 17.501987669) / 17.5});
      // the field b(x, t)
      Field f;
      const std::size_t stride = std::max<std::size_t>(1, cells / 200);
      f.id = "belief", f.title = "belief density b(x, t) across the ridge (columns x from −1 to 1, rows t from 0 to T)", f.unit = "";
      f.cols = cells / stride + 1, f.rows = 41;
      for (std::size_t i = 0; i < f.rows; i++)
        for (std::size_t j = 0; j < f.cols; j++) f.values.push_back(dk.node(j * stride, T * static_cast<double>(i) / 40.0));
      f.note = "the exact cosine series in arc length, 600 modes";
      // the lock-in
      const lg::JargonRidge J(a("s"), a("r"));
      const auto eq = J.equilibria();
      const bool bistable = eq.size() == 3;
      double uc = -1, thf = -1, rk4 = -1, quad = -1, Cb = -1, rich = -1;
      std::vector<double> ds, pas, asym;
      if (bistable) {
        const auto fu = J.fold();
        uc = fu[0], thf = fu[1];
        const double u = uc + a("delta");
        rk4 = J.passage_rk4(u, 1e-4), quad = J.passage_quadrature(u);
        Cb = J.bottleneck_constant();
        const double p1 = J.passage_quadrature(uc + 1e-4) * 1e-2, p2 = J.passage_quadrature(uc + 1e-6) * 1e-3;
        rich = (10 * p2 - p1) / 9;
        for (int i = 0; i <= 24; i++) {
          const double dl = std::pow(10.0, -6 + i * 0.25);
          ds.push_back(dl), pas.push_back(J.passage_quadrature(uc + dl)), asym.push_back(Cb / std::sqrt(dl));
        }
      }

      Result r;
      r.summary = "After a time of " + fig(T, 3) + ", a fraction " + fig(riem, 4) + " of the belief has crossed a ridge of height " + fig(kappa, 3) + " (invariantly; " + fig(coord, 4) +
                  " as a coordinate fraction), against " + fig(flat, 4) + " with no ridge.";
      r.values = {value("span", "geodesic span L", L), value("riem", "fraction crossed (Riemannian)", riem), value("coord", "fraction crossed (coordinate)", coord),
                  value("flat", "fraction crossed with no ridge", flat), value("att_r", "invariant attenuation", att_r), value("att_c", "coordinate attenuation", att_c),
                  value("uc", "lock-in's fold ũ_c", uc, "", bistable ? "" : "the ridge is not bistable"), value("passage", "passage time at ũ_c + δ", quad, "unit")};
      r.series.push_back(series("crossed", "fraction of the belief beyond the ridge's crest", "time", "unit", ts, "fraction", "", {"Riemannian", "coordinate", "no ridge"}, {fr, fc, ff}));
      if (bistable) {
        auto s2 = series("bottleneck", "passage time past the fold against δ, and the bottleneck law C/√δ", "δ", "", ds, "passage time", "unit", {"passage", "C/√δ"}, {pas, asym});
        s2.log_x = true, s2.log_y = true;
        r.series.push_back(s2);
      }
      r.fields.push_back(f);

      r.claims.push_back(claim("ec12.partB", "EC12 Part B: spans 2 and 3.5187981, crossed fractions 0.2316806 and 0.0132374, attenuation 17.50", "Huang 2026, ch. 64; EC12 Part B",
                               partB < 1e-9, "the engine's scheme transcribed reproduces them to " + fig(partB, 2) + "; it measures a coordinate fraction from x = 0.025"));
      r.claims.push_back(claim("ch64.invariant", "The attenuation the engine reports is the ridge's invariant attenuation", "Huang 2026, ch. 64", std::fabs(att_c / att_r - 1) < 0.05,
                               "at κ = " + fig(kappa, 3) + ": coordinate " + fig(att_c, 4) + " against Riemannian " + fig(att_r, 4)));
      r.claims.push_back(claim("ch64.erfc", "The erfc estimate ½erfc(d/√(2σ²)) gives the fraction crossed", "Huang 2026, ch. 64", std::fabs(free_est / riem - 1) < 0.03,
                               "the free-space term " + fig(free_est, 4) + " against the exact Riemannian " + fig(riem, 4) + ": the reflection from the near end is missing"));
      r.claims.push_back(claim("ch64.span", "The geodesic span lies within the theorem's bounds", "Huang 2026, ch. 64", L >= lo * (1 - 1e-12) && L <= hi * (1 + 1e-12),
                               "L = " + fig(L, 7) + " within [" + fig(lo, 7) + ", " + fig(hi, 7) + "]"));
      r.claims.push_back(claim("ch64.mixing", "Mixing slows by (L/2)²", "Huang 2026, ch. 64", std::fabs(mix / (L * L / 4) - 1) < 1e-9,
                               "μ₁(0)/μ₁(κ) = " + fig(mix, 8) + " against (L/2)² = " + fig(L * L / 4, 8)));
      if (bistable)
        r.claims.push_back(claim("ch64.bottleneck", "The passage past the fold obeys the bottleneck law passage·√δ → π/√(θ_f |G''(θ_f)|/2)", "Huang 2026, ch. 64",
                                 std::fabs(rich / Cb - 1) < 1e-3 && std::fabs(rk4 / quad - 1) < 1e-6,
                                 "Richardson from δ = 1e−4 and 1e−6: " + fig(rich, 7) + " against " + fig(Cb, 7) + "; at ũ_c + δ RK4 gives " + fig(rk4, 7) +
                                     ", the quadrature " + fig(quad, 7) + " (θ_f = " + fig(thf, 5) + ")"));
      else
        r.claims.push_back(undecided("ch64.bottleneck", "The passage past the fold obeys the bottleneck law", "Huang 2026, ch. 64",
                                     "with s = " + fig(a("s"), 3) + " and r = " + fig(a("r"), 3) + " the ridge has " + std::to_string(eq.size()) + " equilibria, not three: no fold"));

      oh::Workload& w = r.workload;
      language_detail::model_workload(w);
      w.duration = T * a("unit");
      w.samples_in = 1, w.bits_in = 64, w.samples_out = 1, w.bits_out = 64;
      w.source = "language.belief-diffusion, deterministic";
      r.limits = language_detail::limits_of_model({"a line with a bump metric: one ridge, one dimension, a declared metric",
                                                   "the series is truncated at 600 modes; the grid's cells only sample it"});
      return r;
    };
    c.add(std::move(e));
  }

  // ---- framing as an SO(3) connection -----------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "language.framing-holonomy";
    e.family = "language", e.substrate = "framing as an SO(3) connection on a graph of communities (a model; no material substrate)";
    e.title = "Framing holonomy, alignment and anchoring";
    e.header = "substrates/language/include/physical_computing/language/framing_holonomy.hpp";
    e.model = "plaquette holonomies on physis's rotations, drift and alignment; link fields, their sheaves and fixed spaces; an anchoring descent with a lock term";
    e.about = "Ch. 65 reads a frame carried round a cycle of communities as the holonomy of a connection: its drift misaligns a message, and a protocol "
              "anchors it. The run builds the plaquette of two framings, follows the alignment of a message over many cycles, reads which holonomies "
              "obstruct a shared frame, and runs the protocol's anchoring descent." +
              not_a_computer + provisional;
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 65 and suite EC12, Part C", "Hansen and Ghrist 2019, J. Appl. Comput. Topology 3, 315"};
    e.task = "none: a phenomenon (Tier IV fixes no encoding and readout)";
    e.profile = "language.framing-holonomy";
    e.rule = "none";
    e.params = {
        {"eps", "framing strength ε", "", 0.55, 0.05, 1.2, false, false, "EC12 uses 0.55"},
        {"alpha", "tilt α of the second framing (0, 1, α)", "", 0.4, 0.0, 2.0, false, false, "EC12 uses 0.4"},
        {"horizon", "cycles followed", "", 40, 10, 200, true, false, ""},
        {"tol", "the protocol's drift ceiling δ_tol", "", 0.05, 0.005, 0.3, false, true, "the chapter's 0.05"},
        {"eta", "descent rate η", "", 0.1, 0.01, 0.5, false, true, ""},
        {"lock", "lock rate η_lock", "", 0.1, 0.0, 0.5, false, false, "0 is plain descent on the Wilson action"},
        {"steps", "most descent steps", "", 2000, 100, 5000, true, false, ""},
        {"unit", "time per cycle", "s", 1, 1e-3, 1e8, false, true, "declared"},
    };
    e.run = [pi](const Args& a) {
      using namespace ::physis::geometry::operators;
      using lg::Rotation;
      using lg::Vec3;
      const double eps = a("eps"), alpha = a("alpha");
      const std::size_t horizon = a.count("horizon");
      const Vec3 a1{1, 0, 0}, a2{0, 1, alpha}, e1{1, 0, 0};
      const Rotation W = lg::plaquette(a1, a2, eps);
      const double theta = W.angle(), period = theta > 0 ? 2 * pi / theta : -1;
      std::vector<double> ms, al, alc;
      double least = 1;
      std::size_t at_least = 0;
      for (std::size_t m = 0; m <= horizon; m++) {
        const double x = lg::alignment(W, e1, static_cast<int>(m));
        ms.push_back(static_cast<double>(m)), al.push_back(x), alc.push_back(lg::alignment_closed(W, e1, static_cast<int>(m)));
        if (x < least) least = x, at_least = m;
      }
      bool returns = false;
      for (std::size_t m = at_least + 1; m <= horizon; m++) returns = returns || al[m] >= al[1] - 1e-12;
      // EC12's case and the reversal
      const Vec3 b1{1, 0, 0}, b2{0, 1, 0.4};
      const double e0 = 0.55;
      const Rotation W0 = lg::plaquette(b1, b2, e0);
      const double ec12 = std::max({std::fabs(lg::drift(W0) - 0.446935), std::fabs(W0.angle() - 0.317361), std::fabs(lg::trace(W0) - 2.900124)});
      const auto m0 = W0.matrix();
      double gap = 0;
      for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) gap += (m0[i][j] - m0[j][i]) * (m0[i][j] - m0[j][i]);
      gap = std::sqrt(gap);
      // the protocol's ceiling
      const double f5 = lg::worst_alignment(a("tol"), 5), need = lg::drift_for_alignment(0.99, 5);
      // obstructions: commuting holonomies without a shared axis
      auto chord = [](Rotation u, Rotation v) { return lg::LinkField(4, {{0, 1, u}, {1, 2, Rotation()}, {2, 3, v}, {3, 0, Rotation()}, {0, 2, Rotation()}}); };
      const Rotation pix = Rotation::about(Vec3{1, 0, 0}, pi), piy = Rotation::about(Vec3{0, 1, 0}, pi);
      const std::size_t klein = chord(pix, piy).sheaf().h0(), axis_one = chord(Rotation::about(Vec3{1, 0, 0}, 0.7), Rotation::about(Vec3{1, 0, 0}, -1.3)).sheaf().h0();
      // the anchoring descent on the run's plaquette
      lg::LinkField F(4, {{0, 1, Rotation::exp(eps * a1)}, {1, 2, Rotation::exp(eps * a2)}, {2, 3, Rotation::exp(-eps * a1)}, {3, 0, Rotation::exp(-eps * a2)}});
      lg::AnchoringDescent Dsc(F, {{{0, 1}, {1, 1}, {2, 1}, {3, 1}}}, Vec3{1, 0, 0}, a("eta"), a("lock"));
      bool monotone = true;
      double rise = 0, prev = Dsc.action();
      std::vector<double> st, act, drf, lk;
      std::size_t steps = 0;
      const std::size_t most = a.count("steps");
      st.push_back(0), act.push_back(prev), drf.push_back(Dsc.max_drift()), lk.push_back(Dsc.leakage());
      for (; steps < most && (Dsc.max_drift() > need || Dsc.leakage() > 0.05); steps++) {
        Dsc.step();
        const double x = Dsc.action();
        monotone = monotone && x <= prev + 1e-15;
        rise = std::max(rise, x - prev);
        prev = x;
        st.push_back(static_cast<double>(steps + 1)), act.push_back(std::max(x, 1e-300)), drf.push_back(Dsc.max_drift()), lk.push_back(Dsc.leakage());
      }
      const bool converged = Dsc.max_drift() <= need && Dsc.leakage() <= 0.05;

      Result r;
      r.summary = "Two framings of strength " + fig(eps, 3) + " carried round a cycle turn a frame by " + fig(theta, 4) + " rad (drift " + fig(lg::drift(W), 4) +
                  "); a message's alignment falls to " + fig(least, 3) + " after " + std::to_string(at_least) + " cycles" + (returns ? " and returns." : ".");
      r.values = {value("drift", "plaquette drift", lg::drift(W)), value("theta", "holonomy angle θ", theta, "rad"), value("trace", "tr W", lg::trace(W)),
                  value("period", "alignment's period 2π/θ", period, "cycles"), value("least", "least alignment within the horizon", least),
                  value("f5", "worst alignment after 5 cycles at δ_tol", f5), value("need", "drift that keeps f₅ ≥ 0.99", need),
                  value("steps", "anchoring descent steps", static_cast<double>(steps))};
      r.series.push_back(series("alignment", "a message's alignment ⟨e₁, W^m e₁⟩ over cycles", "cycles m", "", ms, "alignment", "", {"applied", "closed form"}, {al, alc}));
      r.series.push_back(series("descent", "the anchoring descent: drift and leakage", "step", "", st, "", "", {"max drift", "leakage"}, {drf, lk}));
      auto s3 = series("action", "the anchoring descent: Wilson action", "step", "", st, "action", "", {"action"}, {act});
      s3.log_y = true;
      r.series.push_back(s3);

      r.claims.push_back(claim("ec12.partC", "EC12 Part C: drift 0.446935, θ_W = 0.317361, tr W = 2.900124", "Huang 2026, ch. 65; EC12 Part C", ec12 < 6e-7,
                               "recomputed on physis's quaternions to " + fig(ec12, 2)));
      r.claims.push_back(claim("ch65.reversal", "The reversed loop gives ‖W − Wᵀ‖_F = 0.882555", "Huang 2026, ch. 65", std::fabs(gap - 0.882555) < 5e-6,
                               "‖W − Wᵀ‖_F = 2√2 sin θ_W = " + fig(gap, 7)));
      if (period > 0 && static_cast<double>(horizon) >= period)
        r.claims.push_back(claim("ch65.secular", "A message's misalignment grows secularly with the number of cycles", "Huang 2026, ch. 65, Corollary", !returns,
                                 "the alignment falls to " + fig(least, 4) + " at m = " + std::to_string(at_least) + " and returns to " + fig(al[1], 4) +
                                     " within the horizon: periodic, with period " + fig(period, 4) + " cycles"));
      else
        r.claims.push_back(undecided("ch65.secular", "A message's misalignment grows secularly with the number of cycles", "Huang 2026, ch. 65, Corollary",
                                     "the horizon of " + std::to_string(horizon) + " cycles is shorter than one period (" + fig(period, 4) + " cycles)"));
      r.claims.push_back(claim("ch65.ceiling", "The protocol's drift ceiling δ_tol keeps the alignment after five cycles at least 0.99", "Huang 2026, ch. 65, Protocol",
                               f5 >= 0.99, "the worst axis gives f₅ = " + fig(f5, 5) + " at δ_tol = " + fig(a("tol"), 4) + "; 0.99 needs a drift of at most " + fig(need, 5)));
      r.claims.push_back(claim("ch65.commuting", "Commuting holonomies remove the obstruction to a shared frame", "Huang 2026, ch. 65", klein > 0,
                               "the Klein four-group of π rotations commutes yet dim H⁰ = " + std::to_string(klein) + "; two holonomies about one axis give dim H⁰ = " +
                                   std::to_string(axis_one) + ": a shared axis is what removes it"));
      r.claims.push_back(claim("ch65.descent", "The protocol's anchoring descent lowers the Wilson action at every step and reaches its tolerances", "Huang 2026, ch. 65, Protocol, Step 5",
                               monotone && converged,
                               std::string(converged ? "it reached drift ≤ " : "it did not reach drift ≤ ") + fig(need, 4) + " and leakage ≤ 0.05 in " + std::to_string(steps) +
                                   " steps; the action " + (monotone ? "never rose" : "rose by up to " + fig(rise, 3) + " once the lock acted")));

      oh::Workload& w = r.workload;
      language_detail::model_workload(w);
      w.duration = static_cast<double>(horizon) * a("unit");
      w.samples_in = 2, w.bits_in = 2 * 3 * 64.0;                         // the two framings
      w.samples_out = static_cast<double>(horizon), w.bits_out = 64.0 * static_cast<double>(horizon);   // an alignment per cycle
      w.source = "language.framing-holonomy, deterministic";
      r.limits = language_detail::limits_of_model({"framings declared as rotations of a three-dimensional space of frames; nothing measures them",
                                                   "the Landauer holonomy floor, the TUR and the four-sector theorem of ch. 65 are not built (README §6)"});
      return r;
    };
    c.add(std::move(e));
  }

  // ---- adoption coupled to carbon ---------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "language.social-tipping";
    e.family = "language", e.substrate = "adoption of a norm coupled to atmospheric carbon (a model; no material substrate)";
    e.title = "Social tipping coupled to carbon";
    e.header = "substrates/language/include/physical_computing/language/social_tipping.hpp";
    e.model = "dx/dt = κx(1 − x)[(x − x_c) + γ(C/C₀ − η₀)], dC/dt = E₀(1 − βx) − λC by RK4 and by the engine's Euler with clipping; "
              "the naming game with a committed minority (Xie et al. 2011)";
    e.about = "Ch. 66 couples a society's adoption of a climate norm to the carbon it emits, and reads tipping, traps and committed minorities from it. The run "
              "integrates the coupled law from a chosen start, ramps the critical mass, classifies the regime, and plays the naming game with agents." +
              not_a_computer + provisional;
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 66 and suite EC12, Part D", "Xie et al. 2011, Phys. Rev. E 84, 011130",
                 "Centola et al. 2018, Science 360, 1116"};
    e.task = "none: a phenomenon (Tier IV fixes no encoding and readout)";
    e.profile = "language.social-tipping";
    e.rule = "none";
    e.params = {
        {"xc", "critical mass x_c", "", 0.32, 0.0, 1.0, false, false, "polarised 0.32, coherent 0.14"},
        {"gamma", "salience γ", "", 0.18, 0.0, 1.5, false, false, "polarised 0.18, coherent 0.45"},
        {"x0", "initial adoption", "", 0.18, 0.02, 0.9, false, false, ""},
        {"C", "initial carbon anomaly", "ppm", 145, 100, 300, false, false, ""},
        {"T", "horizon", "yr", 30, 5, 200, false, false, ""},
        {"d", "ramp of x_c", "", 0.10, 0.0, 0.3, false, false, "added to x_c over τ"},
        {"tau", "ramp duration τ", "yr", 3, 0.0, 20, false, false, "0 is a jump"},
        {"p", "committed minority p", "", 0.06, 0.0, 0.3, false, false, "the naming game's"},
        {"N", "agents", "", 1000, 100, 5000, true, false, "200 N meetings"},
        {"seed", "seed", "", 66, 0, 100000, true, false, ""},
    };
    e.run = [](const Args& a) {
      const lg::SocialClimate m(a("xc"), a("gamma")), polar, coherent(0.14, 0.45);
      const double x0 = a("x0"), Cs = a("C"), T = a("T"), d = a("d"), tau = a("tau");
      const double h = 0.01;
      const int every = std::max(1, static_cast<int>(std::lround(T / h / 300)));
      std::vector<std::array<double, 3>> path, ramp;
      const auto end = m.rk4(x0, Cs, T, h, 0, 0, &path, every);
      const auto end_ramp = m.rk4(x0, Cs, T, h, d, tau, &ramp, every);
      const auto eng = m.ec12(x0, Cs, static_cast<int>(std::lround(T / 0.05)), 0.05);
      std::vector<double> t, x, C, xr, Cr;
      for (std::size_t i = 0; i < path.size() && i < ramp.size(); i++)
        t.push_back(path[i][0]), x.push_back(path[i][1]), C.push_back(path[i][2]), xr.push_back(ramp[i][1]), Cr.push_back(ramp[i][2]);
      const auto regime = m.regime();
      const char* names[4] = {"cascade", "bistable", "trap", "neither"};
      const std::string rname = names[static_cast<int>(regime)];
      double sep = -1, tc = -1;
      std::string sep_note, tc_note;
      try {
        sep = m.separatrix_x(Cs);
      } catch (const std::exception& ex) {
        sep_note = ex.what();
      }
      if (d > 0) try {
          tc = m.critical_ramp_duration(d, x0, Cs);
        } catch (const std::exception& ex) {
          tc_note = ex.what();
        }
      // the naming game
      const double pc = lg::naming_game_tipping_point();
      const std::size_t N = a.count("N");
      calx::random::Stream rng(a.count("seed"), 1, 0, 0);
      const auto ng = lg::naming_game_agents(N, a("p"), 200 * N, rng);
      // the chapter's cases
      const auto pa = polar.ec12(), pb = coherent.ec12();
      const double avoided = pa[1] - pb[1];
      const lg::SocialClimate third(0.95, 0.10);
      const bool trap_third = third.regime() == lg::SocialClimate::Regime::trap && third.interior()[0] > 1;
      const bool ramp_aborts = coherent.rk4(0.18, 145, 400, 0.005, 0.10, 3)[0] < 0.01;
      const double tc_ch = coherent.critical_ramp_duration(0.10), d3 = coherent.critical_amplitude(3);
      const double psep = polar.separatrix_x(145), pnull = polar.x_eff(145), mid = 0.5 * (psep + pnull);
      const bool criterion_fails = psep < pnull && polar.forcing(mid, 145) < 0 && polar.rk4(mid, 145, 600, 0.02)[0] > 0.99;
      // the field of dx/dt over (x, C)
      Field f;
      f.id = "adoption-rate", f.title = "dx/dt over adoption x (columns, 0 to 1) and carbon C (rows, 100 to 220 ppm)", f.unit = "1/yr", f.palette = "diverging";
      f.rows = 61, f.cols = 81;
      for (std::size_t i = 0; i < f.rows; i++)
        for (std::size_t j = 0; j < f.cols; j++) f.values.push_back(m.rate(static_cast<double>(j) / 80.0, 100 + 2.0 * static_cast<double>(i))[0]);
      f.note = "the run's (x_c, γ); its sign marks where adoption rises";

      Result r;
      r.summary = "With x_c = " + fig(a("xc"), 3) + " and γ = " + fig(a("gamma"), 3) + " the regime is " + rname + ": from " + fig(x0, 3) + " adoption ends at " + fig(end[0], 4) +
                  " after " + fig(T, 3) + " years with carbon at " + fig(end[1], 5) + " ppm" + (d > 0 ? "; the ramp of x_c leaves it at " + fig(end_ramp[0], 4) + "." : ".");
      r.values = {value("x", "adoption at the horizon (RK4)", end[0]), value("Cend", "carbon at the horizon (RK4)", end[1], "ppm"),
                  value("x_engine", "adoption at the horizon (the engine's Euler with clipping)", eng[0]), value("x_ramp", "adoption at the horizon with the ramp", end_ramp[0]),
                  value("separatrix", "separatrix at the initial carbon", sep, "", sep_note), value("tc", "longest ramp of d that traps", tc, "yr", d > 0 ? tc_note : "no ramp"),
                  value("pc", "naming game's tipping minority p_c", pc), value("A", "agents holding only A", ng.only_A)};
      r.series.push_back(series("adoption", "adoption over time: as declared, and with x_c ramped", "time", "yr", t, "adoption x", "", {"no ramp", "ramp"}, {x, xr}));
      r.series.push_back(series("carbon", "carbon anomaly over time", "time", "yr", t, "C", "ppm", {"no ramp", "ramp"}, {C, Cr}));
      r.fields.push_back(f);

      r.claims.push_back(claim("ec12.avoided", "The engine's ledger avoids 40.2033 ppm by year 30 (polarised against coherent)", "Huang 2026, ch. 66; EC12 Part D",
                               std::fabs(avoided - 40.2033) < 5e-5, "the engine's Euler with clipping: " + fig(pa[1], 7) + " − " + fig(pb[1], 7) + " = " + fig(avoided, 7) + " ppm"));
      r.claims.push_back(claim("ch66.dichotomy", "Within the Theorem's hypotheses a society is either bistable or cascades", "Huang 2026, ch. 66, Theorem", !trap_third,
                               "x_c = 0.95, γ = 0.10 is a global trap with interior root x* = " + fig(third.interior()[0], 4) + " > 1; the run's case is " + rname));
      r.claims.push_back(claim("ch66.ramp", "Raising x_c by 0.10 over three years aborts the coherent cascade", "Huang 2026, ch. 66", ramp_aborts,
                               "the cascade survives the three-year ramp; only ramps shorter than " + fig(tc_ch, 4) + " yr trap it, and over three years trapping needs +" +
                                   fig(d3, 4)));
      r.claims.push_back(claim("ch66.centola", "The tipping minority is 25% (Centola)", "Huang 2026, ch. 66", std::fabs(pc - 0.25) < 0.01,
                               "this model's naming game tips at p_c = " + fig(pc, 6) + " (Xie et al.'s 0.0979); 25% is Centola's experiment, not the model's threshold"));
      r.claims.push_back(claim("ch66.basin", "f₀ < 0 decides that a start lies in the trap's basin", "Huang 2026, ch. 66", !criterion_fails,
                               "at C = 145 the separatrix is " + fig(psep, 7) + ", below the nullcline " + fig(pnull, 6) + ": from " + fig(mid, 6) +
                                   " the forcing is negative yet adoption rises to 1"));

      oh::Workload& w = r.workload;
      language_detail::model_workload(w);
      w.duration = T * 3.15576e7;  // the horizon in seconds (a Julian year)
      w.samples_in = 2, w.bits_in = 2 * 64, w.samples_out = 2, w.bits_out = 2 * 64;
      w.source = "language.social-tipping, seed " + std::to_string(a.count("seed"));
      r.limits = language_detail::limits_of_model({"one well-mixed society and one carbon box; the rates are the engine's declarations",
                                                   "the engine clips adoption to [0.01, 0.99]; RK4 does not, and its 30-year values differ"});
      return r;
    };
    c.add(std::move(e));
  }

  // ---- joules per semantic bit --------------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "language.semantic-energy";
    e.family = "language", e.substrate = "energy per declared semantic bit of four architectures (an audit; no material substrate)";
    e.title = "Joules per semantic bit";
    e.header = "substrates/language/include/physical_computing/language/semantic_energy.hpp";
    e.model = "e = P / I_sem for a symbolic grammar, a person, a language model and its pipeline, as wall-plug accounts at the seven boundaries (ch. 5); "
              "the weight-streaming step as an affine cost in the batch";
    e.about = "Ch. 67 compares the energy a person and a language-model pipeline spend per semantic bit. The run builds the four architectures' wall-plug accounts "
              "from the chapter's declarations, puts the person on matched boundaries, and tests the chapter's ratios, bounds and proposition. Every throughput "
              "is a declaration: nothing here measures a semantic bit. The person is booked as the substrate, so this account is not empty." + provisional;
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 67 and suites EC12, EC14", "Landauer 1961, IBM J. Res. Dev. 5, 183"};
    e.task = "none: a phenomenon (Tier IV fixes no encoding and readout)";
    e.profile = "language.semantic-energy";
    e.rule = "none";
    e.params = {
        {"brain", "brain power", "W", 20, 5, 40, false, false, "the chapter's 20 W"},
        {"rate", "deliberation rate", "bit/s", 40, 1, 1000, false, true, "the chapter's 40 semantic bits a second"},
        {"intake", "food intake", "kcal/day", 2000, 0, 4000, false, false, "0 books the brain alone"},
        {"rag", "retrieval multiplier r_rag", "", 2.5, 0, 10, false, false, ""},
        {"retry", "retry multiplier r_retry", "", 2.0, 0, 10, false, false, ""},
        {"fwt", "weight-streaming share f_wt", "", 0.7, 0, 0.99, false, false, ""},
        {"batch", "decode batch", "tokens", 1, 1, 1024, true, true, ""},
        {"params", "model parameters N", "", 1e11, 1e8, 1e13, false, true, ""},
        {"pue", "data-centre PUE", "", 1.3, 1, 2, false, false, "the chapter's 1.3"},
    };
    e.run = [](const Args& a) {
      namespace pcc = ::physical_computing::computer;
      lg::SemanticAudit A;
      A.brain_watts = a("brain"), A.human_rate = a("rate"), A.r_rag = a("rag"), A.r_retry = a("retry"), A.f_wt = a("fwt"), A.parameters = a("params"), A.pue = a("pue");
      const double intake = a("intake"), B = a("batch");
      const auto sym = A.symbolic(), hum = A.human(), inf = A.inference(), pipe = A.pipeline();
      const auto body = A.human(intake);
      const double body_W = intake * 4184.0 / 86400.0;
      const bool matched = intake > 0;
      const double ratio = pcc::advantage(body, pipe, 1 / A.human_rate, 1).ratio;
      const auto cross = pcc::crossover(A.step(), pcc::Affine{0, A.bits_per_token * A.e_human()});
      pcc::WallPlugAccount s13;
      s13.add(lg::SemanticAudit::term("brain", pcc::Boundary::core, A.e_human(), "ch. 67"));
      s13.add(lg::SemanticAudit::term("symbolic audit", pcc::Boundary::control, A.e_sym(), "ch. 67"));
      const auto vs_cmos = pcc::advantage(s13, sym, 1 / A.human_rate, 1);
      const double floor = lg::SemanticAudit::sensitivity(9.52, 0.70, 0.0, 2.0, 0.25, 1, 1.25, 12.0);
      const double most = pipe.total() / A.pipeline_with_memory(1e300);
      const double kT = lg::SemanticAudit::landauer(310);
      std::vector<double> bs, sp, hu;
      for (double b = 1; b <= 1024; b *= 1.25) bs.push_back(b), sp.push_back(A.streaming_per_bit(b)), hu.push_back(A.e_human());

      Result r;
      r.summary = "A person deliberates at " + fig(body.total(), 4) + " J per semantic bit" + (matched ? " with the whole body" : " (the brain alone)") + ", the language-model pipeline at " +
                  fig(pipe.total(), 4) + ": a ratio of " + fig(ratio, 4) + ", every throughput a declaration.";
      r.values = {value("sym", "symbolic grammar", sym.total(), "J/bit"), value("brain", "a person's brain", hum.total(), "J/bit"),
                  value("person", "a person with the body", matched ? body.total() : -1, "J/bit", matched ? "" : "no intake declared"),
                  value("inference", "language-model inference", inf.total(), "J/bit"), value("pipeline", "the pipeline", pipe.total(), "J/bit"),
                  value("ratio", "pipeline over the person", ratio), value("crossover", "batch above which streaming falls below deliberation", fin(cross.threshold), "tokens"),
                  value("landauer", "Landauer's floor at 310 K", kT, "J/bit")};
      Series bars;
      bars.id = "architectures", bars.title = "energy per semantic bit of each architecture", bars.kind = "bars", bars.log_y = true;
      bars.x = {0, 1, 2, 3, 4}, bars.names = {"J/bit"}, bars.ys = {{sym.total(), hum.total(), matched ? body.total() : hum.total(), inf.total(), pipe.total()}};
      bars.x_label = "symbolic · brain · person · inference · pipeline", bars.y_label = "energy", bars.y_unit = "J/bit";
      r.series.push_back(bars);
      auto s2 = series("streaming", "the weight-streaming step per bit against the batch, and deliberation", "batch", "tokens", bs, "energy", "J/bit", {"streaming", "deliberation"}, {sp, hu});
      s2.log_x = true, s2.log_y = true;
      r.series.push_back(s2);

      if (matched)
        r.claims.push_back(claim("ch67.ratio", "Human deliberation is 360 times as efficient as the language-model pipeline", "Huang 2026, ch. 67, Theorem", std::fabs(ratio / 360 - 1) < 0.01,
                                 "on matched boundaries (the body at " + fig(intake, 4) + " kcal/day, " + fig(body_W, 4) + " W): " + fig(ratio, 4) +
                                     "; 360 compares the brain alone, one boundary of seven, with the pipeline's three"));
      else
        r.claims.push_back(undecided("ch67.ratio", "Human deliberation is 360 times as efficient as the language-model pipeline", "Huang 2026, ch. 67, Theorem",
                                     "the brain alone is one boundary of seven: declare an intake to compare on matched boundaries"));
      r.claims.push_back(claim("ch67.streaming", "Weight streaming is a strict lower bound that keeps the pipeline above human deliberation per bit", "Huang 2026, ch. 67",
                               !cross.wins_at(1024),
                               "per decode step: " + fig(A.streaming_per_bit(1), 4) + " J/bit at batch 1, " + fig(A.streaming_per_bit(B), 4) + " at the run's batch; it falls below " +
                                   fig(A.e_human(), 4) + " J/bit beyond a batch of " + fig(cross.threshold, 4)));
      r.claims.push_back(claim("ch67.proposition", "The proposition's part 3 (memristors at 180/28 J/bit) is consistent with its part 1 floor", "Huang 2026, ch. 67, Proposition",
                               180.0 / 28 >= floor, "part 3 gives " + fig(180.0 / 28, 4) + " J/bit, below part 1's floor " + fig(floor, 5)));
      r.claims.push_back(claim("ch67.memory", "In-memory weights save a factor 28", "Huang 2026, ch. 67, Proposition", most >= 28,
                               "removing all weight transport from the run's pipeline saves " + fig(most, 4) + "×"));
      r.claims.push_back(claim("ch67.landauer", "Landauer's floor plays no part in the ratios", "Huang 2026, ch. 67, Lemma", sym.total() / kT > 1e10,
                               "k_B T ln 2 at 310 K = " + fig(kT, 4) + " J, " + fig(sym.total() / kT, 3) + " times below the cheapest architecture"));
      r.claims.push_back(claim("ec14.s13", "Deliberation with a symbolic audit (S13) is superior to CMOS on the semantic workload", "Huang 2026, suite EC14", vs_cmos.superior(),
                               "against the cheapest CMOS program (the symbolic grammar) R = " + fig(vs_cmos.ratio, 4) + "; EC14's 360× is against the pipeline"));

      oh::Workload& w = r.workload;
      w.duration = 1 / A.human_rate;           // one semantic bit of deliberation
      w.core_energy = A.e_human();             // the brain's share of that second, the chapter's declaration
      w.delivered_power = matched ? body_W - A.brain_watts : -1;  // the rest of the body, booked at the drive
      w.operations = 1;
      w.samples_out = 1, w.bits_out = 1;       // one semantic bit
      w.digital_operations = -1;               // the chapter declares CMOS in watts and bits a second, not operations: no digital count
      w.digital_memory_bits = -1;
      w.source = "language.semantic-energy, deterministic";
      r.limits = {"provisional family: the monograph's Tier IV (ch. 62–67, ADR 0218), whose place in the domains is undecided",
                  "an audit of declarations: every semantic throughput (3e4, 40, 1.2 bit/token) is declared; nothing measures a semantic bit",
                  "the person is booked as the substrate (brain at the core, the body at the drive); food's own production is not booked",
                  "the KV-cache term is omitted: the chapter gives no context length or cache width"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
