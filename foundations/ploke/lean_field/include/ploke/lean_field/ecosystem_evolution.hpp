// Papers 5 & 6 Engine: Legal/Social Fact Evolution Fiber and Biological/Digital
// Ecosystem Bow-Tie Dynamics (ploke::lean_field, ADR 0219).
//
// Pure header-only ISO C++20; zero file, network, or stdout I/O; 100% deterministic.
//
// Provides:
//   - Bitemporal legal/social relational 2-complex L_t = (H_t, R_t, J_t)
//   - Exact S_3 (D_3) non-Abelian groupoid holonomy for statutory amendment and
//     precedent path dependence ([g_A, g_B] != e vs flat Abelian loops)
//   - Non-monotonic defeasible override vs raw monotonic kernel contradiction witness
//     and Versioned-Lens Dependent Indexing compiled into a sound LeanEnv + Lean 4 source
//   - Three-Register (O / R / M) epistemic boundary verifier
//   - Coupled Bow-Tie evolution S_t = (G_t, X_t) comparing:
//       (a) Lean Conservative Binary-Kernel Regime (Sem(S_t) <= Sem(K_0), eps = 0)
//       (b) Biological Niche-Construction Regime (deep invariant I_0 conserved,
//           neutral slack eps > 0, exaptation unlocking novel semantic attractors)
//       (c) Digital / Open-Source Protocol Ecosystem (fork/merge speciation, SemVer
//           compatibility sheaf cohomology H^1, maintainer attention thermodynamic floor)

#pragma once

#include <ploke/lean_field/cic_kernel.hpp>
#include <ploke/lean_field/field_diagnostics.hpp>
#include <ploke/lean_field/gft_fock_compiler.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numbers>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ploke::lean_field {

// ============================================================================
// 1. Exact Non-Abelian S_3 (D_3) Groupoid Algebra for Legal Holonomy
// ============================================================================

struct S3Elem {
  std::array<std::uint8_t, 3> p = {0U, 1U, 2U};

  static constexpr S3Elem identity() { return {{0U, 1U, 2U}}; }
  static constexpr S3Elem swap01() { return {{1U, 0U, 2U}}; }
  static constexpr S3Elem swap12() { return {{0U, 2U, 1U}}; }
  static constexpr S3Elem swap02() { return {{2U, 1U, 0U}}; }
  static constexpr S3Elem rot1() { return {{1U, 2U, 0U}}; }
  static constexpr S3Elem rot2() { return {{2U, 0U, 1U}}; }

  constexpr bool operator==(const S3Elem& o) const { return p == o.p; }
  constexpr bool operator!=(const S3Elem& o) const { return p != o.p; }
  constexpr bool is_identity() const { return p[0] == 0U && p[1] == 1U && p[2] == 2U; }

  // Composition (a * b)(i) = a(b(i)).
  static constexpr S3Elem compose(const S3Elem& a, const S3Elem& b) {
    return {{a.p[b.p[0]], a.p[b.p[1]], a.p[b.p[2]]}};
  }

  constexpr S3Elem inverse() const {
    S3Elem inv;
    for (std::uint8_t i = 0U; i < 3U; ++i) inv.p[p[i]] = i;
    return inv;
  }

  static constexpr S3Elem commutator(const S3Elem& a, const S3Elem& b) {
    return compose(compose(a, b), compose(a.inverse(), b.inverse()));
  }

  constexpr std::uint32_t order() const {
    S3Elem cur = *this;
    for (std::uint32_t k = 1U; k <= 6U; ++k) {
      if (cur.is_identity()) return k;
      cur = compose(cur, *this);
    }
    return 6U;
  }
};

struct LegalHolonomyReport {
  S3Elem holonomy_AB;
  S3Elem holonomy_BA;
  S3Elem commutator_AB;
  S3Elem loop_holonomy;
  std::uint32_t loop_order = 1U;
  bool non_abelian_path_dependent = false;
  bool loop_is_flat = true;
};

inline LegalHolonomyReport analyze_legal_s3_holonomy(const S3Elem& amend_A,
                                                     const S3Elem& precedent_B,
                                                     const std::vector<S3Elem>& cycle_steps) {
  LegalHolonomyReport rep;
  rep.holonomy_AB = S3Elem::compose(precedent_B, amend_A);
  rep.holonomy_BA = S3Elem::compose(amend_A, precedent_B);
  rep.commutator_AB = S3Elem::commutator(amend_A, precedent_B);
  rep.non_abelian_path_dependent = (rep.holonomy_AB != rep.holonomy_BA) &&
                                   (!rep.commutator_AB.is_identity());

  S3Elem loop = S3Elem::identity();
  for (const auto& step : cycle_steps) {
    loop = S3Elem::compose(step, loop);
  }
  rep.loop_holonomy = loop;
  rep.loop_order = loop.order();
  rep.loop_is_flat = loop.is_identity();
  return rep;
}

// ============================================================================
// 2. Bitemporal Relational 2-Complex L_t = (H_t, R_t, J_t)
// ============================================================================

enum class EpistemicRegister : std::uint8_t {
  Ontic_O = 0,       // empirical / material facts
  Relational_R = 1,  // legal statutes, social norms, duties, precedents
  MetaFormal_M = 2,  // formal proof kernel derivations
};

struct LegalFactNode {
  std::size_t id = 0U;
  std::string label;
  EpistemicRegister reg = EpistemicRegister::Relational_R;
  std::uint64_t valid_from = 0U;
  std::uint64_t valid_to = 1000000U;
  std::uint64_t tx_time = 0U;
};

struct LegalRelationEdge {
  std::size_t id = 0U;
  std::size_t src = 0U;
  std::size_t dst = 0U;
  std::string label;
  std::uint64_t valid_from = 0U;
  std::uint64_t valid_to = 1000000U;
  std::uint64_t tx_time = 0U;
  std::uint32_t priority = 1U;
  S3Elem transport = S3Elem::identity();
};

struct LegalPrecedentCell {
  std::size_t id = 0U;
  std::string label;
  std::vector<std::pair<std::size_t, std::int64_t>> boundary_chain;
  std::uint64_t valid_from = 0U;
  std::uint64_t valid_to = 1000000U;
  std::uint64_t tx_time = 0U;
};

struct BitemporalLegalComplex {
  std::vector<LegalFactNode> H;
  std::vector<LegalRelationEdge> R;
  std::vector<LegalPrecedentCell> J;

  // Extract active 2-complex slice at (valid_t, tx_t).
  ProofTwoComplex slice_at(std::uint64_t valid_t, std::uint64_t tx_t) const {
    ProofTwoComplex K;
    K.name = "LegalSlice_v" + std::to_string(valid_t) + "_tx" + std::to_string(tx_t);
    std::map<std::size_t, std::size_t> vmap;
    for (const auto& h : H) {
      if (h.valid_from <= valid_t && valid_t < h.valid_to && h.tx_time <= tx_t) {
        vmap[h.id] = K.add_vertex(h.label, 1.0, h.tx_time);
      }
    }
    std::map<std::size_t, std::size_t> emap;
    for (const auto& r : R) {
      if (r.valid_from <= valid_t && valid_t < r.valid_to && r.tx_time <= tx_t &&
          vmap.count(r.src) != 0U && vmap.count(r.dst) != 0U) {
        emap[r.id] = K.add_edge(vmap.at(r.src), vmap.at(r.dst), r.label,
                                static_cast<double>(r.priority), r.tx_time);
      }
    }
    for (const auto& j : J) {
      if (j.valid_from <= valid_t && valid_t < j.valid_to && j.tx_time <= tx_t) {
        bool all_present = true;
        std::vector<std::pair<std::size_t, std::int64_t>> mapped;
        for (const auto& [eid, coeff] : j.boundary_chain) {
          if (emap.count(eid) == 0U) {
            all_present = false;
            break;
          }
          mapped.push_back({emap.at(eid), coeff});
        }
        if (all_present && !mapped.empty()) {
          K.add_face(j.label, std::move(mapped), 1.0, j.tx_time);
        }
      }
    }
    return K;
  }
};

// ============================================================================
// 3. Non-Monotonic Defeasible Override vs Monotonic Kernel Contradiction
// ============================================================================

struct DefeasibleRule {
  std::string name;
  std::string antecedent;
  std::string predicate;
  bool holds = true;  // true => predicate(x), false => Not(predicate(x))
  std::uint32_t priority = 1U;
  std::uint64_t valid_from = 0U;
  std::uint64_t valid_to = 1000000U;
};

struct DefeasibleEncodingReport {
  bool raw_monotonic_contradiction = false;
  bool versioned_lens_t0_consistent = false;
  bool versioned_lens_t1_consistent = false;
  bool verdict_at_t0 = false;  // before statutory exception
  bool verdict_at_t1 = false;  // after higher-priority statutory exception override
  bool lean_versioned_kernel_checked = false;
  std::string emitted_lean4;
};

inline DefeasibleEncodingReport verify_defeasible_override_vs_monotonic() {
  DefeasibleEncodingReport rep;

  // Canonical statutory defeasible rules on entity `e`:
  //   Rule 1 (priority 1, t >= 0): Taxpayer(e) -> OwesStandardTax(e) == true
  //   Rule 2 (priority 2, t >= 1): CharityExempt(e) -> OwesStandardTax(e) == false
  // Facts: Taxpayer(e) holds at t=0,1; CharityExempt(e) enacted at t=1.
  const std::vector<DefeasibleRule> rules = {
      {"statute_general_tax", "Taxpayer", "OwesTax", true, 1U, 0U, 100U},
      {"amendment_charity_exempt", "CharityExempt", "OwesTax", false, 2U, 1U, 100U},
  };
  const std::set<std::string> facts_t0 = {"Taxpayer"};
  const std::set<std::string> facts_t1 = {"Taxpayer", "CharityExempt"};

  // (A) Raw monotonic encoding ignores priorities/time-versions and collects all fired conclusions.
  {
    bool derives_true = false;
    bool derives_false = false;
    for (const auto& r : rules) {
      if (facts_t1.count(r.antecedent) != 0U) {
        if (r.holds) derives_true = true;
        else derives_false = true;
      }
    }
    rep.raw_monotonic_contradiction = (derives_true && derives_false);
  }

  // (B) Versioned-lens dependent indexing resolves by (valid_time, max priority).
  auto eval_versioned = [&](std::uint64_t t, const std::set<std::string>& facts,
                            bool& consistent, bool& outcome) {
    std::uint32_t max_prio = 0U;
    std::set<bool> winners;
    for (const auto& r : rules) {
      if (r.valid_from <= t && t < r.valid_to && facts.count(r.antecedent) != 0U) {
        if (r.priority > max_prio) {
          max_prio = r.priority;
          winners.clear();
          winners.insert(r.holds);
        } else if (r.priority == max_prio) {
          winners.insert(r.holds);
        }
      }
    }
    consistent = (winners.size() == 1U);
    outcome = (!winners.empty()) ? *winners.begin() : false;
  };
  eval_versioned(0U, facts_t0, rep.versioned_lens_t0_consistent, rep.verdict_at_t0);
  eval_versioned(1U, facts_t1, rep.versioned_lens_t1_consistent, rep.verdict_at_t1);

  // (C) Compile the versioned-lens indexed rule directly into our CIC kernel:
  //     def LegalLens.owesTax : Nat -> Bool := fun t => Nat.rec (fun _ => Bool) true (fun _ _ => false) t
  //     Checks: LegalLens.owesTax 0 == true AND LegalLens.owesTax 1 == false without contradiction!
  LeanEnv env = make_standard_prelude_env();
  ExprPtr N = mk_ind("Nat");
  ExprPtr B = mk_ind("Bool");
  ExprPtr b_true = mk_ctor("Bool", "true", 1U);
  ExprPtr b_false = mk_ctor("Bool", "false", 0U);
  ConstDecl lens_fn;
  lens_fn.name = "LegalLens.owesTax";
  lens_fn.type = mk_arrow(N, B);
  lens_fn.value = mk_lam(
      "t", N,
      mk_apps(mk_rec("Nat", 1U),
              {mk_lam("_", N, B), b_true, mk_lam("_", N, mk_lam("_", B, b_false)), mk_var(0U)}));
  const TypeCheckResult adm = admit_decl(env, std::move(lens_fn));

  // Verify exact equational witnesses at t = 0 and t = 1 inside the CIC kernel!
  ExprPtr EqInd = mk_ind("Eq");
  ExprPtr refl = mk_ctor("Eq", "refl", 0U);
  ExprPtr app_t0 = mk_app(mk_const("LegalLens.owesTax"), mk_nat_literal(0U));
  ExprPtr app_t1 = mk_app(mk_const("LegalLens.owesTax"), mk_nat_literal(1U));

  ConstDecl thm_t0;
  thm_t0.name = "LegalLens.verdict_t0";
  thm_t0.is_theorem = true;
  thm_t0.type = mk_apps(EqInd, {B, app_t0, b_true});
  thm_t0.value = mk_apps(refl, {B, b_true});
  const TypeCheckResult r0 = admit_decl(env, std::move(thm_t0));

  ConstDecl thm_t1;
  thm_t1.name = "LegalLens.verdict_t1";
  thm_t1.is_theorem = true;
  thm_t1.type = mk_apps(EqInd, {B, app_t1, b_false});
  thm_t1.value = mk_apps(refl, {B, b_false});
  const TypeCheckResult r1 = admit_decl(env, std::move(thm_t1));

  rep.lean_versioned_kernel_checked = adm.ok && r0.ok && r1.ok;
  rep.emitted_lean4 = emit_lean4_env(env, "LegalVersionedLens");
  return rep;
}

// ============================================================================
// 4. Three-Register (O / R / M) Epistemic Boundary Verifier
// ============================================================================

struct RegisterMorphism {
  std::string label;
  EpistemicRegister src = EpistemicRegister::Ontic_O;
  EpistemicRegister dst = EpistemicRegister::Relational_R;
  bool has_explicit_bridge = false;
};

struct ThreeRegisterReport {
  std::size_t total_morphisms = 0U;
  std::size_t intra_register_count = 0U;
  std::size_t valid_bridged_cross_count = 0U;
  std::size_t category_conflation_violations = 0U;
  std::vector<std::string> violation_labels;
  bool boundaries_clean = true;
};

inline ThreeRegisterReport verify_three_register_boundaries(
    const std::vector<RegisterMorphism>& morphisms) {
  ThreeRegisterReport rep;
  rep.total_morphisms = morphisms.size();
  for (const auto& m : morphisms) {
    if (m.src == m.dst) {
      ++rep.intra_register_count;
      continue;
    }
    const int diff = static_cast<int>(m.dst) - static_cast<int>(m.src);
    // Permitted cross-register steps: adjacent registers (O <-> R or R <-> M) WITH explicit bridge witness.
    // Direct unbridged jumps (O <-> M skipping R) or unlabelled cross-register conflations are violations!
    const bool adjacent = (diff == 1 || diff == -1);
    if (adjacent && m.has_explicit_bridge) {
      ++rep.valid_bridged_cross_count;
    } else {
      ++rep.category_conflation_violations;
      rep.violation_labels.push_back(m.label);
    }
  }
  rep.boundaries_clean = (rep.category_conflation_violations == 0U);
  return rep;
}

// ============================================================================
// 5. Biological & Digital Ecosystem Bow-Tie Dynamics S_t = (G_t, X_t)
// ============================================================================

enum class EvolutionRegime : std::uint8_t {
  LeanConservativeKernel = 0,
  BiologicalNicheConstruction = 1,
  DigitalProtocolEcosystem = 2,
};

struct BowTieConfig {
  EvolutionRegime regime = EvolutionRegime::LeanConservativeKernel;
  std::size_t n_base_attractors = 4U;   // Sem(K_0)
  std::size_t n_novel_attractors = 4U;  // external viable space beyond K_0
  std::size_t n_steps = 40U;
  double deep_invariant_I0 = 1.0;       // conserved waist invariant
  double neutral_slack_eps = 0.0;       // 0 for Lean binary kernel, > 0 for bio/digital
  double constraint_drift_eta = 0.0;    // 0 for Lean kernel, > 0 for niche construction
  double exaptation_threshold = 0.15;
};

struct BowTieEvolutionReport {
  EvolutionRegime regime = EvolutionRegime::LeanConservativeKernel;
  double initial_invariant = 0.0;
  double final_invariant = 0.0;
  double max_invariant_drift = 0.0;
  double final_base_mass = 0.0;
  double final_novel_mass = 0.0;  // semantic mass outside Sem(K_0)
  std::size_t novel_attractors_unlocked = 0U;
  double initial_shannon_diversity = 0.0;
  double final_shannon_diversity = 0.0;
  double final_constraint_shift_norm = 0.0;
  bool conservative_within_K0 = true;
};

inline BowTieEvolutionReport simulate_bowtie_evolution(const BowTieConfig& cfg) {
  BowTieEvolutionReport rep;
  rep.regime = cfg.regime;
  const std::size_t nb = std::max<std::size_t>(1U, cfg.n_base_attractors);
  const std::size_t nn = cfg.n_novel_attractors;
  const std::size_t n = nb + nn;

  // Initial population X_0 supported strictly inside Sem(K_0) with sum(X_0) == I_0.
  std::vector<double> X(n, 0.0);
  for (std::size_t i = 0U; i < nb; ++i) {
    X[i] = cfg.deep_invariant_I0 / static_cast<double>(nb);
  }

  // Mid-level constraint architecture G_t: fitness/viability barrier vector (starts blocking novel attractors).
  std::vector<double> G(n, 0.0);
  for (std::size_t i = 0U; i < nb; ++i) G[i] = 1.0;
  for (std::size_t i = nb; i < n; ++i) G[i] = 0.0;  // locked initially
  const std::vector<double> G0 = G;

  auto shannon = [&](const std::vector<double>& v) -> double {
    double total = 0.0;
    for (double x : v) total += x;
    if (total <= 0.0) return 0.0;
    double h = 0.0;
    for (double x : v) {
      const double p = x / total;
      if (p > 1e-15) h -= p * std::log(p);
    }
    return h;
  };

  rep.initial_invariant = cfg.deep_invariant_I0;
  rep.initial_shannon_diversity = shannon(X);

  const double eps = (cfg.regime == EvolutionRegime::LeanConservativeKernel)
                         ? 0.0
                         : std::max(0.0, cfg.neutral_slack_eps);
  const double eta = (cfg.regime == EvolutionRegime::LeanConservativeKernel)
                         ? 0.0
                         : std::max(0.0, cfg.constraint_drift_eta);

  double max_drift = 0.0;
  for (std::size_t t = 0U; t < cfg.n_steps; ++t) {
    // 1. Mid-level constraint coevolution G_t -> G_{t+1} (niche construction / protocol evolution).
    //    Active population at boundary of K_0 lowers barrier to adjacent novel attractors when eta > 0.
    if (eta > 0.0 && nn > 0U) {
      double boundary_activity = X[nb - 1U];
      for (std::size_t j = 0U; j < nn; ++j) {
        const double neighbor_act = (j == 0U) ? boundary_activity : X[nb + j - 1U];
        G[nb + j] = std::min(1.0, G[nb + j] + eta * (0.25 + neighbor_act));
      }
    }

    // 2. Neutral-network diffusion & selection on X_t -> X_{t+1}, conserving deep waist invariant I_0.
    std::vector<double> X_next = X;
    if (eps > 0.0) {
      for (std::size_t i = 0U; i + 1U < n; ++i) {
        // Flow across boundary i <-> i+1 permitted when destination constraint G[i+1] exceeds threshold
        // or inside neutral network slack.
        const double gate_fwd = (i + 1U < nb) ? 1.0
                                              : ((G[i + 1U] >= cfg.exaptation_threshold) ? G[i + 1U] : 0.0);
        const double gate_bwd = (i < nb) ? 1.0 : G[i];
        const double flux = eps * (gate_fwd * X[i] - 0.5 * gate_bwd * X[i + 1U]);
        X_next[i] -= flux;
        X_next[i + 1U] += flux;
      }
    }

    // In Lean conservative binary-kernel regime, exact projection kills any mass outside Sem(K_0).
    if (cfg.regime == EvolutionRegime::LeanConservativeKernel) {
      for (std::size_t i = nb; i < n; ++i) X_next[i] = 0.0;
    }

    // Enforce non-negativity and exact conservation of deep bow-tie waist invariant sum(X) == I_0.
    double sum_x = 0.0;
    for (double& x : X_next) {
      x = std::max(0.0, x);
      sum_x += x;
    }
    if (sum_x > 0.0) {
      const double scale = cfg.deep_invariant_I0 / sum_x;
      for (double& x : X_next) x *= scale;
    }
    double check_sum = 0.0;
    for (double x : X_next) check_sum += x;
    max_drift = std::max(max_drift, std::fabs(check_sum - cfg.deep_invariant_I0));
    X = std::move(X_next);
  }

  double base_m = 0.0;
  double novel_m = 0.0;
  std::size_t unlocked = 0U;
  for (std::size_t i = 0U; i < nb; ++i) base_m += X[i];
  for (std::size_t i = nb; i < n; ++i) {
    novel_m += X[i];
    if (X[i] > 1e-3 * cfg.deep_invariant_I0) ++unlocked;
  }

  double g_shift_sq = 0.0;
  for (std::size_t i = 0U; i < n; ++i) {
    const double d = G[i] - G0[i];
    g_shift_sq += d * d;
  }

  rep.final_invariant = base_m + novel_m;
  rep.max_invariant_drift = max_drift;
  rep.final_base_mass = base_m;
  rep.final_novel_mass = novel_m;
  rep.novel_attractors_unlocked = unlocked;
  rep.final_shannon_diversity = shannon(X);
  rep.final_constraint_shift_norm = std::sqrt(g_shift_sq);
  rep.conservative_within_K0 = (novel_m <= 1e-12 && unlocked == 0U);
  return rep;
}

// ============================================================================
// 6. Digital / Open-Source Protocol Ecosystem: SemVer Cohomology & Maintainers
// ============================================================================

struct SemVer {
  std::uint32_t major = 1U;
  std::uint32_t minor = 0U;
  std::uint32_t patch = 0U;
};

struct DigitalEcosystemReport {
  SheafCohomologyReport semver_cohomology;
  double diamond_twist_theta = 0.0;
  bool semver_conflict_detected = false;
  double attention_load_rho = 0.0;     // lambda_PR / mu_maint
  bool maintainer_overloaded = false;
  std::size_t active_forks = 1U;
  std::size_t merged_prs = 0U;
  double backlog_size = 0.0;
  double thermodynamic_review_floor_joules = 0.0;
};

// Analyze a 4-package dependency diamond (App -> LibA -> Core_A, App -> LibB -> Core_B)
// together with maintainer review capacity and fork speciation dynamics.
inline DigitalEcosystemReport analyze_digital_protocol_ecosystem(
    SemVer core_req_by_A, SemVer core_req_by_B, double pr_arrival_rate,
    double maintainer_capacity, std::size_t horizon_steps = 20U,
    double bits_per_review = 64.0, double temperature_kelvin = 300.0) {
  DigitalEcosystemReport rep;

  // Map SemVer major-version mismatch across the 4-cycle diamond to a cellular sheaf twist angle:
  // Compatible major versions (major_A == major_B) => flat twist theta = 0.
  // Incompatible major versions => non-trivial twist theta = pi * min(1, |major_A - major_B| / 2).
  const std::uint32_t maj_diff =
      (core_req_by_A.major >= core_req_by_B.major) ? (core_req_by_A.major - core_req_by_B.major)
                                                   : (core_req_by_B.major - core_req_by_A.major);
  rep.diamond_twist_theta =
      (maj_diff == 0U) ? 0.0 : (std::numbers::pi * std::min(1.0, 0.5 * static_cast<double>(maj_diff)));

  const CellularSheaf diamond = make_coercion_cycle_sheaf(4U, rep.diamond_twist_theta);
  rep.semver_cohomology = analyze_cellular_sheaf(diamond);
  rep.semver_conflict_detected = rep.semver_cohomology.frustrated;

  // Maintainer attention / queueing floor and fork speciation when rho >= 1.
  const double mu = std::max(1e-9, maintainer_capacity);
  rep.attention_load_rho = pr_arrival_rate / mu;
  rep.maintainer_overloaded = (rep.attention_load_rho >= 1.0);

  double backlog = 0.0;
  std::size_t forks = 1U;
  std::size_t merges = 0U;
  for (std::size_t t = 0U; t < horizon_steps; ++t) {
    backlog += pr_arrival_rate;
    const double served = std::min(backlog, mu);
    backlog -= served;
    merges += static_cast<std::size_t>(std::floor(served + 1e-12));
    // Sustained backlog overflow triggers community fork speciation.
    if (backlog > 3.0 * mu) {
      ++forks;
      backlog *= 0.5;  // half the unmerged PR queue migrates to the new community fork
    }
  }
  rep.active_forks = forks;
  rep.merged_prs = merges;
  rep.backlog_size = backlog;

  constexpr double kB = 1.380649e-23;
  rep.thermodynamic_review_floor_joules =
      static_cast<double>(merges) * bits_per_review * kB * std::max(1e-6, temperature_kelvin) *
      std::numbers::ln2;
  return rep;
}

}  // namespace ploke::lean_field
