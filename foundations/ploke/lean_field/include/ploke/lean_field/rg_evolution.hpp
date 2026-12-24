// Paper 3 Engine: Evolutionary Theorems in QFT/GFT (RG Flow, Non-Perturbative
// Sector Jumps, Maas-Wasserstein Flow, & Physical Evolution) (ploke::lean_field, ADR 0219).
//
// Pure header-only ISO C++20; zero file, network, or stdout I/O; 100% deterministic.
//
// Provides:
//   - Connes-Kreimer rooted-forest Hopf algebra H_CK (exact B_+ 1-cocycle coproduct
//     Delta_CK, coassociativity, exact antipode S_CK), truncated Laurent Rota-Baxter
//     algebra (R_MS), and exact algebraic Birkhoff factorization Phi = Phi_-^{-1} * Phi_+
//     (rb_birkhoff_err <= 1e-14) with Zimmermann forest conservation
//   - Wilsonian multi-scale RG proof compression: operator relevance scaling dimension
//     y_O ranking reusable lemmas/macros, multi-scale compression ratio, and
//     Ward-Takahashi invariance verification at every RG step
//   - Non-perturbative topological sector jumps (S_0 -> S_0 + Delta S): zero reach at
//     all finite perturbative orders vs instanton jump merging disconnected H_0 sectors
//   - Discrete Maas-Wasserstein / free-energy Onsager gradient flow
//     drho/dt = -grad_{W_M} F(rho) = Q_M rho (grad_err <= 1e-14, de Bruijn-Fisher <= 1e-14)
//   - Physical-formalism bottleneck analyzer: KMS thermal noise vs binary kernel soundness,
//     Landauer dissipation floor k_B T ln(1/eps), 3D geometric locality O(N^{1/3}) penalty,
//     and encoding/readout thermodynamic tax

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/expm.hpp>
#include <ploke/lean_field/field_diagnostics.hpp>
#include <ploke/lean_field/gft_fock_compiler.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <numbers>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

namespace ploke::lean_field {

// ============================================================================
// 1. Connes-Kreimer Rooted-Forest Hopf Algebra & Rota-Baxter Birkhoff
// ============================================================================

struct RootedTree {
  std::string label;
  std::vector<RootedTree> children;

  void canonicalize() {
    for (auto& c : children) c.canonicalize();
    std::sort(children.begin(), children.end());
  }

  std::size_t num_vertices() const {
    std::size_t cnt = 1U;
    for (const auto& c : children) cnt += c.num_vertices();
    return cnt;
  }

  bool operator==(const RootedTree& o) const {
    return label == o.label && children == o.children;
  }
  bool operator<(const RootedTree& o) const {
    if (label != o.label) return label < o.label;
    return children < o.children;
  }
};

struct Forest {
  std::vector<RootedTree> trees;  // sorted canonical multiset; empty == unit 1

  void canonicalize() {
    for (auto& t : trees) t.canonicalize();
    std::sort(trees.begin(), trees.end());
  }

  bool is_unit() const { return trees.empty(); }

  static Forest unit() { return Forest{}; }
  static Forest single(RootedTree t) {
    t.canonicalize();
    return Forest{{std::move(t)}};
  }

  static Forest multiply(const Forest& a, const Forest& b) {
    Forest out;
    out.trees.reserve(a.trees.size() + b.trees.size());
    out.trees.insert(out.trees.end(), a.trees.begin(), a.trees.end());
    out.trees.insert(out.trees.end(), b.trees.begin(), b.trees.end());
    std::sort(out.trees.begin(), out.trees.end());
    return out;
  }

  bool operator==(const Forest& o) const { return trees == o.trees; }
  bool operator<(const Forest& o) const { return trees < o.trees; }
};

inline RootedTree mk_tree(std::string label, std::vector<RootedTree> kids = {}) {
  RootedTree t{std::move(label), std::move(kids)};
  t.canonicalize();
  return t;
}

using ForestLinear = std::map<Forest, double>;
using TensorForest = std::map<std::pair<Forest, Forest>, double>;
using TripleTensorForest = std::map<std::tuple<Forest, Forest, Forest>, double>;

inline void add_forest_term(ForestLinear& lin, const Forest& f, double c) {
  if (std::fabs(c) <= 1e-15) return;
  double& ref = lin[f];
  ref += c;
  if (std::fabs(ref) <= 1e-15) lin.erase(f);
}

inline ForestLinear multiply_forest_linear(const ForestLinear& a, const ForestLinear& b) {
  ForestLinear out;
  for (const auto& [fa, ca] : a) {
    for (const auto& [fb, cb] : b) {
      add_forest_term(out, Forest::multiply(fa, fb), ca * cb);
    }
  }
  return out;
}

inline void add_tensor_term(TensorForest& tf, const Forest& l, const Forest& r, double c) {
  if (std::fabs(c) <= 1e-15) return;
  auto key = std::make_pair(l, r);
  double& ref = tf[key];
  ref += c;
  if (std::fabs(ref) <= 1e-15) tf.erase(key);
}

inline TensorForest multiply_tensor_forest(const TensorForest& a, const TensorForest& b) {
  TensorForest out;
  for (const auto& [ka, ca] : a) {
    for (const auto& [kb, cb] : b) {
      add_tensor_term(out, Forest::multiply(ka.first, kb.first),
                      Forest::multiply(ka.second, kb.second), ca * cb);
    }
  }
  return out;
}

// Forward declaration for mutual recursion on trees and forests.
inline TensorForest ck_coproduct_forest(const Forest& f);

// Exact Connes-Kreimer B_+ 1-cocycle coproduct:
// Delta(B_+^l(f)) = B_+^l(f) x 1 + (id x B_+^l)(Delta(f)).
inline TensorForest ck_coproduct_tree(const RootedTree& t) {
  RootedTree tc = t;
  tc.canonicalize();
  TensorForest out;
  add_tensor_term(out, Forest::single(tc), Forest::unit(), 1.0);

  Forest children_forest{tc.children};
  children_forest.canonicalize();
  const TensorForest child_delta = ck_coproduct_forest(children_forest);
  for (const auto& [pair_lr, coeff] : child_delta) {
    RootedTree grafted = mk_tree(tc.label, pair_lr.second.trees);
    add_tensor_term(out, pair_lr.first, Forest::single(std::move(grafted)), coeff);
  }
  return out;
}

inline TensorForest ck_coproduct_forest(const Forest& f) {
  TensorForest acc;
  add_tensor_term(acc, Forest::unit(), Forest::unit(), 1.0);
  for (const auto& t : f.trees) {
    acc = multiply_tensor_forest(acc, ck_coproduct_tree(t));
  }
  return acc;
}

inline double ck_coassociativity_err(const RootedTree& t) {
  const TensorForest d1 = ck_coproduct_tree(t);
  TripleTensorForest lhs, rhs;
  for (const auto& [lr, c] : d1) {
    const TensorForest dl = ck_coproduct_forest(lr.first);
    for (const auto& [ab, cl] : dl) {
      lhs[{ab.first, ab.second, lr.second}] += c * cl;
    }
    const TensorForest dr = ck_coproduct_forest(lr.second);
    for (const auto& [bc, cr] : dr) {
      rhs[{lr.first, bc.first, bc.second}] += c * cr;
    }
  }
  double err = 0.0;
  for (const auto& [k, v] : lhs) {
    auto it = rhs.find(k);
    err += std::fabs(v - (it != rhs.end() ? it->second : 0.0));
  }
  for (const auto& [k, v] : rhs) {
    if (lhs.find(k) == lhs.end()) err += std::fabs(v);
  }
  return err;
}

inline ForestLinear ck_antipode_forest(const Forest& f);

// Exact recursive Bogoliubov antipode: S(t) = -t - sum_{(t)'} S(t_(1)') * t_(2)'.
inline ForestLinear ck_antipode_tree(const RootedTree& t) {
  RootedTree tc = t;
  tc.canonicalize();
  const Forest self = Forest::single(tc);
  ForestLinear out;
  add_forest_term(out, self, -1.0);

  const TensorForest d = ck_coproduct_tree(tc);
  for (const auto& [lr, coeff] : d) {
    if (lr.first.is_unit() || lr.second.is_unit()) continue;
    const ForestLinear s_left = ck_antipode_forest(lr.first);
    ForestLinear right_lin;
    add_forest_term(right_lin, lr.second, coeff);
    const ForestLinear prod = multiply_forest_linear(s_left, right_lin);
    for (const auto& [pf, pc] : prod) {
      add_forest_term(out, pf, -pc);
    }
  }
  return out;
}

inline ForestLinear ck_antipode_forest(const Forest& f) {
  ForestLinear acc;
  add_forest_term(acc, Forest::unit(), 1.0);
  for (const auto& t : f.trees) {
    acc = multiply_forest_linear(acc, ck_antipode_tree(t));
  }
  return acc;
}

// Verify Hopf antipode axiom: m o (S x id) o Delta(t) == eps(t) * 1 == 0 for nonempty t.
inline double ck_antipode_axiom_err(const RootedTree& t) {
  const TensorForest d = ck_coproduct_tree(t);
  ForestLinear acc;
  for (const auto& [lr, coeff] : d) {
    const ForestLinear s_left = ck_antipode_forest(lr.first);
    ForestLinear right_lin;
    add_forest_term(right_lin, lr.second, coeff);
    const ForestLinear prod = multiply_forest_linear(s_left, right_lin);
    for (const auto& [pf, pc] : prod) add_forest_term(acc, pf, pc);
  }
  double l1 = 0.0;
  for (const auto& [f, c] : acc) {
    (void)f;
    l1 += std::fabs(c);
  }
  return l1;
}

// Truncated Laurent series in dimensional regularization parameter eps: sum_k c_k eps^k.
struct LaurentSeries {
  std::map<int, double> terms;

  static LaurentSeries constant(double c) {
    LaurentSeries s;
    if (std::fabs(c) > 1e-15) s.terms[0] = c;
    return s;
  }

  static LaurentSeries monomial(int power, double c) {
    LaurentSeries s;
    if (std::fabs(c) > 1e-15) s.terms[power] = c;
    return s;
  }

  void add_term(int power, double c) {
    if (std::fabs(c) <= 1e-15) return;
    double& ref = terms[power];
    ref += c;
    if (std::fabs(ref) <= 1e-15) terms.erase(power);
  }

  LaurentSeries operator+(const LaurentSeries& o) const {
    LaurentSeries out = *this;
    for (const auto& [p, c] : o.terms) out.add_term(p, c);
    return out;
  }

  LaurentSeries operator-(const LaurentSeries& o) const {
    LaurentSeries out = *this;
    for (const auto& [p, c] : o.terms) out.add_term(p, -c);
    return out;
  }

  LaurentSeries operator-() const {
    LaurentSeries out;
    for (const auto& [p, c] : terms) out.terms[p] = -c;
    return out;
  }

  LaurentSeries operator*(const LaurentSeries& o) const {
    LaurentSeries out;
    for (const auto& [pa, ca] : terms) {
      for (const auto& [pb, cb] : o.terms) {
        out.add_term(pa + pb, ca * cb);
      }
    }
    return out;
  }

  LaurentSeries operator*(double s) const {
    LaurentSeries out;
    for (const auto& [p, c] : terms) out.add_term(p, c * s);
    return out;
  }

  // Minimal Subtraction (MS) Rota-Baxter projector of weight +1: projects onto strictly negative powers.
  LaurentSeries ms_pole_part() const {
    LaurentSeries out;
    for (const auto& [p, c] : terms) {
      if (p < 0) out.terms[p] = c;
    }
    return out;
  }

  LaurentSeries ms_finite_part() const {
    LaurentSeries out;
    for (const auto& [p, c] : terms) {
      if (p >= 0) out.terms[p] = c;
    }
    return out;
  }

  double l1_norm() const {
    double s = 0.0;
    for (const auto& [p, c] : terms) {
      (void)p;
      s += std::fabs(c);
    }
    return s;
  }

  double finite_limit_at_zero() const {
    auto it = terms.find(0);
    return (it != terms.end()) ? it->second : 0.0;
  }
};

inline double verify_rota_baxter_identity(const LaurentSeries& a, const LaurentSeries& b) {
  // Weight-1 Rota-Baxter identity: R(a) R(b) = R(R(a) b + a R(b) - a b).
  const LaurentSeries ra = a.ms_pole_part();
  const LaurentSeries rb = b.ms_pole_part();
  const LaurentSeries lhs = ra * rb;
  const LaurentSeries rhs = (ra * b + a * rb - a * b).ms_pole_part();
  return (lhs - rhs).l1_norm();
}

struct BirkhoffFactorizationReport {
  LaurentSeries phi_raw;
  LaurentSeries phi_minus;       // pure counterterm (only negative powers of eps)
  LaurentSeries phi_plus;        // renormalized finite value (only non-negative powers of eps)
  double rb_birkhoff_err = 0.0;  // ||Phi(t) - (Phi_-^{-1} * Phi_+)(t)||_1
  double zimmermann_err = 0.0;   // ||Phi_+(t) - (Phi_- * Phi)(t)||_1
  double pole_leakage_in_plus = 0.0;
  double finite_leakage_in_minus = 0.0;
  double coassoc_err = 0.0;
  double antipode_err = 0.0;
};

using TreeFeynmanRule = std::function<LaurentSeries(const RootedTree&)>;

inline BirkhoffFactorizationReport compute_ck_birkhoff_factorization(
    const RootedTree& target, const TreeFeynmanRule& feynman_rule) {
  RootedTree tc = target;
  tc.canonicalize();

  std::map<RootedTree, LaurentSeries> cache_raw;
  std::map<RootedTree, LaurentSeries> cache_minus;
  std::map<RootedTree, LaurentSeries> cache_plus;

  std::function<LaurentSeries(const RootedTree&)> eval_raw_tree;
  std::function<LaurentSeries(const Forest&)> eval_raw_forest;
  std::function<LaurentSeries(const RootedTree&)> eval_minus_tree;
  std::function<LaurentSeries(const Forest&)> eval_minus_forest;
  std::function<LaurentSeries(const RootedTree&)> eval_plus_tree;
  std::function<LaurentSeries(const Forest&)> eval_plus_forest;

  eval_raw_tree = [&](const RootedTree& t) -> LaurentSeries {
    auto it = cache_raw.find(t);
    if (it != cache_raw.end()) return it->second;
    LaurentSeries val = feynman_rule(t);
    cache_raw[t] = val;
    return val;
  };
  eval_raw_forest = [&](const Forest& f) -> LaurentSeries {
    LaurentSeries acc = LaurentSeries::constant(1.0);
    for (const auto& t : f.trees) acc = acc * eval_raw_tree(t);
    return acc;
  };

  eval_minus_tree = [&](const RootedTree& t) -> LaurentSeries {
    auto it = cache_minus.find(t);
    if (it != cache_minus.end()) return it->second;
    // Bogoliubov preparation: Phi_bar(t) = Phi(t) + sum_{(t)'} Phi_-(t_(1)') Phi(t_(2)')
    LaurentSeries phi_bar = eval_raw_tree(t);
    const TensorForest d = ck_coproduct_tree(t);
    for (const auto& [lr, coeff] : d) {
      if (lr.first.is_unit() || lr.second.is_unit()) continue;
      phi_bar = phi_bar + (eval_minus_forest(lr.first) * eval_raw_forest(lr.second)) * coeff;
    }
    LaurentSeries pm = -(phi_bar.ms_pole_part());
    LaurentSeries pp = phi_bar.ms_finite_part();
    cache_minus[t] = pm;
    cache_plus[t] = pp;
    return pm;
  };
  eval_minus_forest = [&](const Forest& f) -> LaurentSeries {
    LaurentSeries acc = LaurentSeries::constant(1.0);
    for (const auto& t : f.trees) acc = acc * eval_minus_tree(t);
    return acc;
  };

  eval_plus_tree = [&](const RootedTree& t) -> LaurentSeries {
    auto it = cache_plus.find(t);
    if (it != cache_plus.end()) return it->second;
    (void)eval_minus_tree(t);
    return cache_plus.at(t);
  };
  eval_plus_forest = [&](const Forest& f) -> LaurentSeries {
    LaurentSeries acc = LaurentSeries::constant(1.0);
    for (const auto& t : f.trees) acc = acc * eval_plus_tree(t);
    return acc;
  };

  BirkhoffFactorizationReport rep;
  rep.coassoc_err = ck_coassociativity_err(tc);
  rep.antipode_err = ck_antipode_axiom_err(tc);
  rep.phi_raw = eval_raw_tree(tc);
  rep.phi_minus = eval_minus_tree(tc);
  rep.phi_plus = eval_plus_tree(tc);

  // Verify Phi_+ == Phi_- * Phi (Zimmermann forest conservation).
  const TensorForest d = ck_coproduct_tree(tc);
  LaurentSeries zimm_rhs;
  for (const auto& [lr, coeff] : d) {
    zimm_rhs = zimm_rhs + (eval_minus_forest(lr.first) * eval_raw_forest(lr.second)) * coeff;
  }
  rep.zimmermann_err = (rep.phi_plus - zimm_rhs).l1_norm();

  // Verify exact Birkhoff reconstruction: Phi(t) == (Phi_-^{*(-1)} * Phi_+)(t)
  // where Phi_-^{*(-1)}(f) = Phi_-(S_CK(f)) because Phi_- is a true Hopf character.
  auto eval_minus_inv_forest = [&](const Forest& f) -> LaurentSeries {
    const ForestLinear sf = ck_antipode_forest(f);
    LaurentSeries acc;
    for (const auto& [ft, c] : sf) {
      acc = acc + eval_minus_forest(ft) * c;
    }
    return acc;
  };
  LaurentSeries recon;
  for (const auto& [lr, coeff] : d) {
    recon = recon + (eval_minus_inv_forest(lr.first) * eval_plus_forest(lr.second)) * coeff;
  }
  rep.rb_birkhoff_err = (rep.phi_raw - recon).l1_norm();
  rep.pole_leakage_in_plus = rep.phi_plus.ms_pole_part().l1_norm();
  rep.finite_leakage_in_minus = rep.phi_minus.ms_finite_part().l1_norm();
  return rep;
}

// Canonical Feynman character on rooted trees (1-loop nested UV subdivergence model):
// Each vertex contributes a pole 1/eps + finite constant c_label + O(eps),
// scaled cleanly by tree vertex count to model dimensional regularization.
inline LaurentSeries canonical_uv_feynman_rule(const RootedTree& t) {
  const std::size_t n = t.num_vertices();
  const double c0 = 0.5 + 0.1 * static_cast<double>(t.label.size() % 5U);
  LaurentSeries s;
  // Leading pole proportional to 1 / (n * eps^n) + subleading finite + O(eps) parts.
  s.add_term(-static_cast<int>(n), 1.0 / static_cast<double>(n));
  if (n >= 2U) s.add_term(-1, 0.25 * c0);
  s.add_term(0, c0);
  s.add_term(1, 0.125 * c0 * static_cast<double>(n));
  return s;
}

// ============================================================================
// 2. Wilsonian Multi-Scale RG Proof Compression & Ward Invariance Across Scales
// ============================================================================

struct LemmaRgOperator {
  std::string name;
  double pattern_size = 1.0;        // s_O: primitive steps replaced per occurrence
  double occurrences = 1.0;         // c_O: frequency across proof corpus
  double abstraction_overhead = 1.0;  // h_O: definition/signature cost
  int charge_imbalance = 0;         // 0 for kernel-sound type-preserving lemmas
};

struct RgStepRecord {
  std::size_t scale_index = 0U;
  std::string integrated_lemma;
  double scaling_dimension_y = 0.0;
  double effective_proof_length = 0.0;
  double compression_ratio = 1.0;
  double ward_residual = 0.0;
};

struct WilsonianRgReport {
  double initial_proof_length = 0.0;
  double final_proof_length = 0.0;
  double overall_compression_ratio = 1.0;
  double max_ward_residual = 0.0;
  std::vector<std::pair<std::string, double>> ranked_scaling_dimensions;
  std::vector<RgStepRecord> flow_steps;
};

inline WilsonianRgReport run_wilsonian_rg_proof_flow(
    double initial_proof_length, const std::vector<LemmaRgOperator>& candidates,
    const ColoredGftAction& base_action, double block_scale_b = 2.0) {
  WilsonianRgReport rep;
  rep.initial_proof_length = initial_proof_length;
  rep.final_proof_length = initial_proof_length;
  if (initial_proof_length <= 0.0 || block_scale_b <= 1.0) return rep;

  // Compute exact RG relevance scaling dimension y_O = ln(kappa_O) / ln(b).
  struct Scored {
    LemmaRgOperator op;
    double y = 0.0;
    double delta_L = 0.0;
  };
  std::vector<Scored> scored;
  scored.reserve(candidates.size());
  const double inv_ln_b = 1.0 / std::log(block_scale_b);
  for (const auto& op : candidates) {
    const double raw_cost = op.occurrences * op.pattern_size;
    const double eff_cost = op.occurrences + op.pattern_size + op.abstraction_overhead;
    const double kappa = (eff_cost > 0.0) ? (raw_cost / eff_cost) : 1.0;
    const double y = std::log(std::max(1e-12, kappa)) * inv_ln_b;
    const double delta_L = raw_cost - eff_cost;
    scored.push_back({op, y, delta_L});
  }

  std::sort(scored.begin(), scored.end(), [](const Scored& a, const Scored& b) {
    if (std::fabs(a.y - b.y) > 1e-12) return a.y > b.y;
    return a.op.name < b.op.name;
  });

  for (const auto& sc : scored) {
    rep.ranked_scaling_dimensions.push_back({sc.op.name, sc.y});
  }

  // Deterministic probe field configuration for verifying Ward-Takahashi invariance at every scale.
  const std::size_t nc = base_action.n_colors;
  std::vector<double> probe_x(nc, 0.0), probe_y(nc, 0.0);
  for (std::size_t c = 0U; c < nc; ++c) {
    probe_x[c] = 0.4 + 0.13 * static_cast<double>(c);
    probe_y[c] = -0.3 + 0.17 * static_cast<double>(c);
  }

  ColoredGftAction eff_action = base_action;
  double cur_L = initial_proof_length;
  std::size_t step_idx = 0U;
  for (const auto& sc : scored) {
    if (sc.y <= 0.0 || sc.delta_L <= 0.0) continue;  // Only integrate relevant operators (y_O > 0)
    cur_L = std::max(1.0, cur_L - sc.delta_L);

    // Update effective IR GFT action with a renormalized effective lemma vertex.
    if (nc >= 2U) {
      GftVertex eff_v;
      eff_v.rule_name = "rg_eff:" + sc.op.name;
      eff_v.coupling = 0.1 * std::pow(block_scale_b, sc.y);
      eff_v.colors = {0U, 0U, 1U, 1U};
      eff_v.signs = (sc.op.charge_imbalance == 0) ? std::vector<int>{+1, -1, +1, -1}
                                                  : std::vector<int>{+1, +1, +1, -1};
      eff_v.symmetry_factor = 4.0;
      eff_action.vertices.push_back(std::move(eff_v));
    }

    const GftEvalResult ev = evaluate_gft_action(eff_action, probe_x, probe_y);
    rep.max_ward_residual = std::max(rep.max_ward_residual, ev.ward_residual);
    ++step_idx;
    rep.flow_steps.push_back({step_idx, sc.op.name, sc.y, cur_L, cur_L / initial_proof_length,
                              ev.ward_residual});
  }

  rep.final_proof_length = cur_L;
  rep.overall_compression_ratio = cur_L / initial_proof_length;
  return rep;
}

// ============================================================================
// 3. Non-Perturbative Topological Sector Jumps (S_0 -> S_0 + Delta S)
// ============================================================================

struct SectorJumpReport {
  std::size_t beta0_before = 0U;
  std::size_t beta1_before = 0U;
  std::size_t beta0_after = 0U;
  std::size_t beta1_after = 0U;
  std::int64_t delta_beta0 = 0;
  std::int64_t delta_beta1 = 0;
  double max_perturbative_reach = 0.0;  // max_{1 <= k <= max_order} (A_0^k)_{u, v}
  double instanton_amplitude = 0.0;     // exp(-S_inst / g^2)
  bool connected_after_jump = false;
};

inline SectorJumpReport analyze_nonperturbative_sector_jump(const ProofTwoComplex& K0,
                                                            std::size_t u_base,
                                                            std::size_t v_indep,
                                                            double instanton_action,
                                                            double coupling_g,
                                                            std::size_t max_pert_order = 8U,
                                                            bool add_second_route = true) {
  SectorJumpReport rep;
  const IntegralHomologyReport h0 = compute_integral_homology(K0);
  rep.beta0_before = h0.beta_0;
  rep.beta1_before = h0.beta_1;

  // Build undirected adjacency matrix A0 and verify (A0^k)_{u, v} == 0 for all k <= max_pert_order.
  const std::size_t nv = K0.vertices.size();
  calx::linalg::Matrix A0(nv);
  for (const auto& e : K0.edges) {
    if (e.src < nv && e.dst < nv) {
      A0(e.src, e.dst) += 1.0;
      A0(e.dst, e.src) += 1.0;
    }
  }
  calx::linalg::Matrix Ak = calx::linalg::Matrix::identity(nv);
  double max_reach = 0.0;
  for (std::size_t ord = 1U; ord <= max_pert_order; ++ord) {
    Ak = Ak * A0;
    if (u_base < nv && v_indep < nv) {
      max_reach = std::max(max_reach, std::fabs(Ak(u_base, v_indep)));
    }
  }
  rep.max_perturbative_reach = max_reach;

  // Apply non-perturbative axiom/sector-jump Delta S: connect disconnected sectors.
  ProofTwoComplex K1 = K0;
  K1.add_edge(u_base, v_indep, "axiom_sector_jump_1", instanton_action);
  if (add_second_route) {
    K1.add_edge(u_base, v_indep, "axiom_sector_jump_2", instanton_action);
  }
  const IntegralHomologyReport h1 = compute_integral_homology(K1);
  rep.beta0_after = h1.beta_0;
  rep.beta1_after = h1.beta_1;
  rep.delta_beta0 = static_cast<std::int64_t>(h1.beta_0) - static_cast<std::int64_t>(h0.beta_0);
  rep.delta_beta1 = static_cast<std::int64_t>(h1.beta_1) - static_cast<std::int64_t>(h0.beta_1);
  rep.connected_after_jump = (h1.beta_0 < h0.beta_0);
  rep.instanton_amplitude =
      (coupling_g > 0.0) ? std::exp(-instanton_action / (coupling_g * coupling_g)) : 0.0;
  return rep;
}

// ============================================================================
// 4. Discrete Maas-Wasserstein / Free-Energy Onsager Gradient Flow
// ============================================================================

inline double logarithmic_mean(double a, double b) {
  if (a <= 0.0 || b <= 0.0) return 0.0;
  const double rel = (b - a) / a;
  if (std::fabs(rel) < 1e-4) {
    // Exact Taylor series: (b-a)/ln(b/a) = a * (1 + u/2 - u^2/12 + u^3/24 - 19 u^4/720)
    const double u = rel;
    const double u2 = u * u;
    return a * (1.0 + 0.5 * u - u2 / 12.0 + (u2 * u) / 24.0 - (19.0 * u2 * u2) / 720.0);
  }
  return (a - b) / (std::log(a) - std::log(b));
}

struct MaasFlowReport {
  double detailed_balance_err = 0.0;
  double grad_err = 0.0;            // ||(-M(rho) grad F(rho)) - Q_M rho||_2
  double debruijn_fisher_err = 0.0; // |<grad F, Q_M rho> + I_M(rho)|
  double initial_free_energy = 0.0;
  double final_free_energy = 0.0;
  double initial_fisher_dissipation = 0.0;
  bool free_energy_monotone = true;
  double final_l1_to_equilibrium = 0.0;
  std::vector<double> free_energy_trajectory;
  std::vector<double> final_rho;
  std::vector<double> projected_fiber_rho;  // projected onto kernel-invariant sub-theory fiber
};

// Reversible finite Markov chain (K_rates, pi) with detailed balance pi[x] * K[x][y] == pi[y] * K[y][x].
// Forward master equation on probability vector rho: drho/dt = Q_M * rho, where
// (Q_M)_{x, y} = K[y][x] (x != y), (Q_M)_{x, x} = -sum_{z != x} K[x][z].
inline MaasFlowReport run_maas_wasserstein_flow(const RectMatrix& K_rates,
                                                const std::vector<double>& pi,
                                                const std::vector<double>& rho_init,
                                                const std::vector<bool>& kernel_fiber_mask,
                                                double t_end = 5.0,
                                                std::size_t n_steps = 20U) {
  MaasFlowReport rep;
  const std::size_t n = pi.size();
  if (n == 0U || K_rates.size() != n || rho_init.size() != n) return rep;

  // Check detailed balance.
  double db_err = 0.0;
  for (std::size_t x = 0U; x < n; ++x) {
    for (std::size_t y = 0U; y < n; ++y) {
      db_err = std::max(db_err, std::fabs(pi[x] * K_rates[x][y] - pi[y] * K_rates[y][x]));
    }
  }
  rep.detailed_balance_err = db_err;

  // Build forward master generator Q_M acting on column vectors rho.
  calx::linalg::Matrix Q_M(n);
  for (std::size_t x = 0U; x < n; ++x) {
    double out_rate = 0.0;
    for (std::size_t y = 0U; y < n; ++y) {
      if (x == y) continue;
      out_rate += K_rates[x][y];
      Q_M(y, x) = K_rates[x][y];
    }
    Q_M(x, x) = -out_rate;
  }

  auto free_energy = [&](const std::vector<double>& rho) -> double {
    double f = 0.0;
    for (std::size_t x = 0U; x < n; ++x) {
      if (rho[x] > 0.0 && pi[x] > 0.0) f += rho[x] * std::log(rho[x] / pi[x]);
    }
    return f;
  };

  // Exact Maas Onsager gradient & Fisher dissipation at rho_init.
  std::vector<double> grad_F(n, 0.0);
  for (std::size_t x = 0U; x < n; ++x) {
    grad_F[x] = std::log(rho_init[x] / pi[x]) + 1.0;
  }

  std::vector<double> v_kolm(n, 0.0);
  for (std::size_t x = 0U; x < n; ++x) {
    for (std::size_t y = 0U; y < n; ++y) v_kolm[x] += Q_M(x, y) * rho_init[y];
  }

  std::vector<double> v_maas(n, 0.0);
  double fisher_I = 0.0;
  for (std::size_t x = 0U; x < n; ++x) {
    double m_grad = 0.0;
    for (std::size_t y = 0U; y < n; ++y) {
      if (x == y || K_rates[x][y] <= 0.0) continue;
      const double rx = rho_init[x] / pi[x];
      const double ry = rho_init[y] / pi[y];
      const double weight = K_rates[x][y] * pi[x] * logarithmic_mean(rx, ry);
      const double dgrad = grad_F[x] - grad_F[y];
      m_grad += weight * dgrad;
      fisher_I += 0.5 * weight * dgrad * dgrad;
    }
    v_maas[x] = -m_grad;
  }

  double g_sq = 0.0;
  double dF_dt = 0.0;
  for (std::size_t x = 0U; x < n; ++x) {
    const double diff = v_maas[x] - v_kolm[x];
    g_sq += diff * diff;
    dF_dt += grad_F[x] * v_kolm[x];
  }
  rep.grad_err = std::sqrt(g_sq);
  rep.initial_fisher_dissipation = fisher_I;
  rep.debruijn_fisher_err = std::fabs(dF_dt + fisher_I);
  rep.initial_free_energy = free_energy(rho_init);

  // Exact matrix-exponential time evolution rho(t) = exp(t Q_M) rho(0).
  rep.free_energy_trajectory.reserve(n_steps + 1U);
  double prev_F = rep.initial_free_energy;
  std::vector<double> cur_rho = rho_init;
  for (std::size_t s = 0U; s <= n_steps; ++s) {
    const double t = (n_steps > 0U) ? (t_end * static_cast<double>(s) / static_cast<double>(n_steps))
                                    : 0.0;
    const calx::linalg::Matrix Et = calx::linalg::expm(t * Q_M);
    std::vector<double> rt(n, 0.0);
    for (std::size_t i = 0U; i < n; ++i) {
      for (std::size_t j = 0U; j < n; ++j) rt[i] += Et(i, j) * rho_init[j];
      rt[i] = std::max(0.0, rt[i]);
    }
    const double Ft = free_energy(rt);
    if (s > 0U && Ft > prev_F + 1e-12) rep.free_energy_monotone = false;
    prev_F = Ft;
    rep.free_energy_trajectory.push_back(Ft);
    cur_rho = std::move(rt);
  }
  rep.final_rho = cur_rho;
  rep.final_free_energy = prev_F;

  double l1 = 0.0;
  for (std::size_t i = 0U; i < n; ++i) l1 += std::fabs(cur_rho[i] - pi[i]);
  rep.final_l1_to_equilibrium = l1;

  // Project onto the gauge-invariant kernel fiber (renormalized conditional distribution).
  rep.projected_fiber_rho.assign(n, 0.0);
  double fiber_mass = 0.0;
  for (std::size_t i = 0U; i < n; ++i) {
    if (i < kernel_fiber_mask.size() && kernel_fiber_mask[i]) {
      fiber_mass += cur_rho[i];
    }
  }
  if (fiber_mass > 0.0) {
    for (std::size_t i = 0U; i < n; ++i) {
      if (i < kernel_fiber_mask.size() && kernel_fiber_mask[i]) {
        rep.projected_fiber_rho[i] = cur_rho[i] / fiber_mass;
      }
    }
  }
  return rep;
}

// ============================================================================
// 5. Conservative-vs-Open Evolution & Physical-Formalism Bottleneck Analyzer
// ============================================================================

inline constexpr double kBoltzmannSI = 1.380649e-23;  // exact CODATA 2018 (J / K)

struct PhysicalBottleneckReport {
  // (i) KMS thermal noise vs binary kernel soundness & Landauer floor
  double kms_error_prob = 0.0;
  double kernel_soundness_error = 0.0;
  double landauer_bit_joules = 0.0;
  double landauer_error_floor_joules = 0.0;  // k_B T ln(1 / eps)
  // (ii) 3D geometric locality penalty vs O(1) symbolic pointer access
  double cubic_lattice_side_L = 0.0;
  double mean_3d_hop_distance = 0.0;  // exact d(L^2 - 1)/(3L) for d=3 cubic lattice
  double symbolic_pointer_hops = 1.0;
  double locality_penalty_ratio = 1.0;
  // (iii) Encoding/readout thermodynamic tax & conservative vs open entropy rate
  double encoding_readout_tax_joules = 0.0;
  double closed_system_entropy_production = 0.0;
  double open_system_entropy_production = 0.0;
};

inline PhysicalBottleneckReport analyze_physical_formalism_bottlenecks(
    double temperature_kelvin, double energy_gap_joules, std::size_t n_proof_nodes,
    std::size_t n_inference_steps, double bits_encode, double bits_readout,
    double open_flux_dissipation_watts = 1e-18) {
  PhysicalBottleneckReport rep;
  const double T = std::max(1e-12, temperature_kelvin);
  const double kT = kBoltzmannSI * T;
  const double beta_dE = std::max(0.0, energy_gap_joules / kT);

  rep.kms_error_prob = std::exp(-beta_dE);
  rep.kernel_soundness_error = 0.0;
  rep.landauer_bit_joules = kT * std::numbers::ln2;
  rep.landauer_error_floor_joules = (rep.kms_error_prob > 0.0) ? (kT * beta_dE) : 0.0;

  // Exact mean Manhattan distance on a 3D cubic lattice of side L = N^{1/3}:
  // E[|X_1 - Y_1| + |X_2 - Y_2| + |X_3 - Y_3|] = 3 * (L^2 - 1) / (3 L) = (L^2 - 1) / L = L - 1/L.
  const double L = std::cbrt(static_cast<double>(std::max<std::size_t>(1U, n_proof_nodes)));
  rep.cubic_lattice_side_L = L;
  rep.mean_3d_hop_distance = (L > 1.0) ? (L - 1.0 / L) : 0.0;
  rep.symbolic_pointer_hops = 1.0;
  rep.locality_penalty_ratio = std::max(1.0, rep.mean_3d_hop_distance / rep.symbolic_pointer_hops);

  rep.encoding_readout_tax_joules =
      static_cast<double>(n_inference_steps) * rep.landauer_bit_joules *
      std::max(0.0, bits_encode + bits_readout);
  rep.closed_system_entropy_production = 0.0;
  rep.open_system_entropy_production = std::max(0.0, open_flux_dissipation_watts) / T;
  return rep;
}

}  // namespace ploke::lean_field
