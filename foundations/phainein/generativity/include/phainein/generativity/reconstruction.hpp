// Generativity reconstruction (Method 1) and active oracle perturbation tomography (Method 2).
//
// Part A implements multi-surrogate generator alignment and partial-identification equivalence
// classes over five competing generator families:
//   1. ZeroDriftStaticMixture      (I1 static mixture null hypothesis: v = 0)
//   2. LinearRestoringWell         (diagonal linear restoring well: v_j = c_j - k_j x_j)
//   3. DoubleWellPotential         (cubic fold / double-well gradient: v_j = sum_{m=0}^3 c_{j,m} x_j^m)
//   4. NonEquilibriumLandscapeFlux (affine field v = b + A x decomposed into symmetric gradient
//                                   S = (A + A^T)/2 and rotational flux Omega = (A - A^T)/2; I2)
//   5. ForcedSelfConfirmingDrift   (decision-forced drift v_j = c_j - k_j x_j + beta_j u_t,
//                                   separating unforced mechanism from policy forcing; I4 / H7)
//
// Fitting uses ridge-regularized Householder QR least squares (calx::linalg::least_squares)
// on the chronological first 75% of longitudinal transitions and evaluates out-of-sample RMSE
// on the final 25%. All eligible families within the equivalence tolerance form the partial-
// identification equivalence class G_cons (I5: Equal Manifestations). Whenever |G_cons| >= 2,
// an off-orbit discriminating probe (x_probe, delta) is synthesized to maximize predicted
// divergence between the top two rival generators.
//
// Part B implements reproducible active perturbation tomography (calx::random::Stream) against
// a black-box StepOracle, measuring basin stability, critical escape radius, contraction rate,
// quasi-static hysteresis area and latching, non-commutative probe commutator [T_A, T_B], and
// scaffolding fading retention (s: 1 -> 0) to separate deep generative attractors from thin
// scaffolding compliance and metastable bistable regimes.
//
// Pure header-only C++20; performs no file, network, or console I/O.

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/qr.hpp>
#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>
#include <phainein/markers/system_markers.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <numeric>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace phainein::generativity {

// -----------------------------------------------------------------------------
// Part A: Multi-Surrogate Generativity Reconstruction (Method 1)
// -----------------------------------------------------------------------------

enum class GeneratorFamily {
  ZeroDriftStaticMixture,
  LinearRestoringWell,
  DoubleWellPotential,
  NonEquilibriumLandscapeFlux,
  ForcedSelfConfirmingDrift
};

inline std::string family_name(GeneratorFamily f) {
  switch (f) {
    case GeneratorFamily::ZeroDriftStaticMixture: return "ZeroDriftStaticMixture";
    case GeneratorFamily::LinearRestoringWell: return "LinearRestoringWell";
    case GeneratorFamily::DoubleWellPotential: return "DoubleWellPotential";
    case GeneratorFamily::NonEquilibriumLandscapeFlux: return "NonEquilibriumLandscapeFlux";
    case GeneratorFamily::ForcedSelfConfirmingDrift: return "ForcedSelfConfirmingDrift";
  }
  return "Unknown";
}

struct FittedSurrogate {
  GeneratorFamily family = GeneratorFamily::ZeroDriftStaticMixture;
  std::string name;
  std::vector<double> parameters;
  double train_rmse = 0.0;
  double holdout_rmse = 0.0;
  double parsimony_score = 0.0;
  bool admissible = false;
};

struct DiscriminatingProbe {
  bool available = false;
  std::vector<double> probe_state;
  std::vector<double> perturbation_delta;
  double probe_forcing = 0.0;
  double predicted_divergence = 0.0;
  std::string rival_a;
  std::string rival_b;
};

enum class IdentifiabilityStatus {
  UniquelyIdentified,
  UnderdeterminedEqualManifestations,
  Unexplained
};

inline std::string identifiability_status_name(IdentifiabilityStatus s) {
  switch (s) {
    case IdentifiabilityStatus::UniquelyIdentified: return "UniquelyIdentified";
    case IdentifiabilityStatus::UnderdeterminedEqualManifestations: return "UnderdeterminedEqualManifestations";
    case IdentifiabilityStatus::Unexplained: return "Unexplained";
  }
  return "Unexplained";
}

struct GenerativityReport {
  IdentifiabilityStatus status = IdentifiabilityStatus::Unexplained;
  std::vector<FittedSurrogate> candidates;
  std::vector<std::string> admissible_families;
  std::string best_family;
  double best_holdout_rmse = 0.0;
  double unforced_drift_estimate = 0.0;
  double forcing_confound_estimate = 0.0;
  DiscriminatingProbe recommended_probe;
};

namespace detail {

struct Transition {
  double time = 0.0;
  std::string subject_id;
  std::vector<double> x;
  std::vector<double> velocity;
  double forcing = 0.0;
  bool under_decision = false;
};

inline double vector_norm(const std::vector<double>& v) {
  double max_abs = 0.0;
  for (double x : v) max_abs = std::max(max_abs, std::fabs(x));
  if (max_abs == 0.0 || !std::isfinite(max_abs)) return max_abs;
  double ss = 0.0;
  for (double x : v) {
    const double r = x / max_abs;
    ss += r * r;
  }
  return max_abs * std::sqrt(ss);
}

inline double vector_distance(const std::vector<double>& a, const std::vector<double>& b) {
  double max_abs = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    max_abs = std::max(max_abs, std::fabs(a[i] - b[i]));
  }
  if (max_abs == 0.0 || !std::isfinite(max_abs)) return max_abs;
  double ss = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    const double r = (a[i] - b[i]) / max_abs;
    ss += r * r;
  }
  return max_abs * std::sqrt(ss);
}

inline bool all_finite(const std::vector<double>& v) {
  for (double x : v) {
    if (!std::isfinite(x)) return false;
  }
  return true;
}

// Ridge-regularized least squares via augmented Householder QR with column pivoting.
// Minimizes ||X w - y||_2^2 + sum_j ridge_diag[j] * w_j^2 without squaring kappa(X).
inline std::vector<double> solve_ridge(
    const calx::linalg::Rectangular& X,
    const std::vector<double>& y,
    const std::vector<double>& ridge_diag) {
  const std::size_t n = X.rows;
  const std::size_t p = X.cols;
  if (p == 0 || n == 0) return std::vector<double>(p, 0.0);

  calx::linalg::Rectangular aug(n + p, p);
  std::vector<double> b(n + p, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < p; ++j) aug(i, j) = X(i, j);
    b[i] = y[i];
  }
  for (std::size_t j = 0; j < p; ++j) {
    const double lam = (j < ridge_diag.size() && ridge_diag[j] > 0.0) ? ridge_diag[j] : 1e-8;
    aug(n + j, j) = std::sqrt(lam);
    b[n + j] = 0.0;
  }

  std::vector<double> w = calx::linalg::least_squares(aug, b);
  for (double& coeff : w) {
    if (!std::isfinite(coeff)) coeff = 0.0;
  }
  return w;
}

inline std::vector<double> predict_surrogate(
    const FittedSurrogate& s,
    const std::vector<double>& x,
    double forcing,
    std::size_t dim) {
  std::vector<double> v(dim, 0.0);
  switch (s.family) {
    case GeneratorFamily::ZeroDriftStaticMixture:
      return v;

    case GeneratorFamily::LinearRestoringWell:
      for (std::size_t d = 0; d < dim; ++d) {
        const double c = s.parameters[2 * d];
        const double k = s.parameters[2 * d + 1];
        v[d] = c - k * x[d];
      }
      return v;

    case GeneratorFamily::DoubleWellPotential:
      for (std::size_t d = 0; d < dim; ++d) {
        const double xd = x[d];
        const std::size_t base = 4 * d;
        v[d] = s.parameters[base] +
               xd * (s.parameters[base + 1] +
                     xd * (s.parameters[base + 2] + xd * s.parameters[base + 3]));
      }
      return v;

    case GeneratorFamily::NonEquilibriumLandscapeFlux:
      for (std::size_t d = 0; d < dim; ++d) {
        double val = s.parameters[d];
        const std::size_t row_off = dim + d * dim;
        for (std::size_t k = 0; k < dim; ++k) {
          val += s.parameters[row_off + k] * x[k];
        }
        v[d] = val;
      }
      return v;

    case GeneratorFamily::ForcedSelfConfirmingDrift:
      for (std::size_t d = 0; d < dim; ++d) {
        const std::size_t base = 3 * d;
        v[d] = s.parameters[base] - s.parameters[base + 1] * x[d] + s.parameters[base + 2] * forcing;
      }
      return v;
  }
  return v;
}

inline double evaluate_rmse(
    const FittedSurrogate& s,
    const std::vector<Transition>& transitions,
    std::size_t begin_idx,
    std::size_t end_idx,
    std::size_t dim) {
  if (end_idx <= begin_idx) return 0.0;
  double sum_sq = 0.0;
  const std::size_t count = end_idx - begin_idx;
  for (std::size_t i = begin_idx; i < end_idx; ++i) {
    const auto pred = predict_surrogate(s, transitions[i].x, transitions[i].forcing, dim);
    for (std::size_t d = 0; d < dim; ++d) {
      const double err = pred[d] - transitions[i].velocity[d];
      sum_sq += err * err;
    }
  }
  return std::sqrt(sum_sq / static_cast<double>(count * dim));
}

inline double parsimony(double holdout_rmse, std::size_t n_params, std::size_t n_train) {
  const double penalty = 0.01 * std::log(static_cast<double>(n_train + 1)) *
                         static_cast<double>(n_params) / static_cast<double>(n_train + 1);
  return holdout_rmse + penalty;
}

}  // namespace detail

// Reconstructs candidate generator families from longitudinal same-subject transitions,
// computes honest out-of-sample holdout RMSE, builds the partial-identification equivalence
// class G_cons (I5), separates unforced drift from decision forcing (I4 / H7), and synthesizes
// an off-orbit discriminating probe when multiple rival generators remain observationally equal.
inline GenerativityReport reconstruct_generativity(
    const markers::SpacetimeStream& stream,
    double equivalence_tol = 0.10,
    double abs_tol = 0.02,
    double max_explainable_rmse = 5.0) {
  const std::size_t dim = markers::validate_stream(stream);
  if (equivalence_tol < 0.0 || !std::isfinite(equivalence_tol)) {
    throw std::invalid_argument("phainein::generativity::reconstruct_generativity: equivalence_tol must be non-negative");
  }
  if (abs_tol < 0.0 || !std::isfinite(abs_tol)) {
    throw std::invalid_argument("phainein::generativity::reconstruct_generativity: abs_tol must be non-negative");
  }
  if (!(max_explainable_rmse > 0.0) || !std::isfinite(max_explainable_rmse)) {
    throw std::invalid_argument(
        "phainein::generativity::reconstruct_generativity: max_explainable_rmse must be positive and finite");
  }

  GenerativityReport report;

  // Group samples by subject_id and extract chronological longitudinal transitions.
  std::map<std::string, std::vector<const markers::SpacetimeSample*>> by_subject;
  for (const auto& s : stream.samples) by_subject[s.subject_id].push_back(&s);

  std::vector<detail::Transition> transitions;
  for (auto& [sid, traj] : by_subject) {
    std::stable_sort(traj.begin(), traj.end(), [](const auto* a, const auto* b) { return a->time < b->time; });
    for (std::size_t i = 0; i + 1 < traj.size(); ++i) {
      const double dt = traj[i + 1]->time - traj[i]->time;
      if (dt <= 1e-12) continue;
      detail::Transition tr;
      tr.time = traj[i]->time;
      tr.subject_id = sid;
      tr.x = traj[i]->state;
      tr.velocity.resize(dim, 0.0);
      for (std::size_t d = 0; d < dim; ++d) {
        tr.velocity[d] = (traj[i + 1]->state[d] - traj[i]->state[d]) / dt;
      }
      tr.forcing = traj[i]->forcing;
      tr.under_decision = traj[i]->under_decision;
      transitions.push_back(std::move(tr));
    }
  }

  if (transitions.size() < 2) {
    report.status = IdentifiabilityStatus::Unexplained;
    return report;
  }

  std::stable_sort(transitions.begin(), transitions.end(), [](const auto& a, const auto& b) {
    if (a.time != b.time) return a.time < b.time;
    return a.subject_id < b.subject_id;
  });

  const std::size_t n_total = transitions.size();
  const std::size_t n_train = std::clamp<std::size_t>((3 * n_total) / 4, 1, n_total - 1);

  // Inspect forcing sample variance on the training split (I4 / H7) so constant nonzero forcing
  // does not introduce collinearity with the intercept column.
  double forcing_sum = 0.0;
  double max_abs_forcing = 0.0;
  for (std::size_t i = 0; i < n_train; ++i) {
    const double u = transitions[i].forcing;
    forcing_sum += u;
    max_abs_forcing = std::max(max_abs_forcing, std::fabs(u));
  }
  const double forcing_mean = forcing_sum / static_cast<double>(n_train);
  double forcing_var_sum = 0.0;
  for (std::size_t i = 0; i < n_train; ++i) {
    const double du = transitions[i].forcing - forcing_mean;
    forcing_var_sum += du * du;
  }
  const double forcing_var = forcing_var_sum / static_cast<double>(n_train);
  const bool has_forcing = (forcing_var > 1e-12);

  // --- Family 1: ZeroDriftStaticMixture ---
  FittedSurrogate s_zero;
  s_zero.family = GeneratorFamily::ZeroDriftStaticMixture;
  s_zero.name = family_name(s_zero.family);
  s_zero.train_rmse = detail::evaluate_rmse(s_zero, transitions, 0, n_train, dim);
  s_zero.holdout_rmse = detail::evaluate_rmse(s_zero, transitions, n_train, n_total, dim);
  s_zero.parsimony_score = detail::parsimony(s_zero.holdout_rmse, 0, n_train);

  // --- Family 2: LinearRestoringWell (v_j = c_j - k_j x_j) ---
  FittedSurrogate s_lin;
  s_lin.family = GeneratorFamily::LinearRestoringWell;
  s_lin.name = family_name(s_lin.family);
  s_lin.parameters.resize(2 * dim, 0.0);
  for (std::size_t d = 0; d < dim; ++d) {
    calx::linalg::Rectangular X(n_train, 2);
    std::vector<double> y(n_train, 0.0);
    for (std::size_t i = 0; i < n_train; ++i) {
      X(i, 0) = 1.0;
      X(i, 1) = -transitions[i].x[d];
      y[i] = transitions[i].velocity[d];
    }
    const auto w = detail::solve_ridge(X, y, {1e-8, 1e-8});
    s_lin.parameters[2 * d] = w[0];
    s_lin.parameters[2 * d + 1] = w[1];
  }
  s_lin.train_rmse = detail::evaluate_rmse(s_lin, transitions, 0, n_train, dim);
  s_lin.holdout_rmse = detail::evaluate_rmse(s_lin, transitions, n_train, n_total, dim);
  s_lin.parsimony_score = detail::parsimony(s_lin.holdout_rmse, 2 * dim, n_train);

  // --- Family 3: DoubleWellPotential (v_j = c0 + c1 x + c2 x^2 + c3 x^3) ---
  FittedSurrogate s_dw;
  s_dw.family = GeneratorFamily::DoubleWellPotential;
  s_dw.name = family_name(s_dw.family);
  s_dw.parameters.resize(4 * dim, 0.0);
  for (std::size_t d = 0; d < dim; ++d) {
    calx::linalg::Rectangular X(n_train, 4);
    std::vector<double> y(n_train, 0.0);
    for (std::size_t i = 0; i < n_train; ++i) {
      const double xd = transitions[i].x[d];
      X(i, 0) = 1.0;
      X(i, 1) = xd;
      X(i, 2) = xd * xd;
      X(i, 3) = xd * xd * xd;
      y[i] = transitions[i].velocity[d];
    }
    const auto w = detail::solve_ridge(X, y, {1e-8, 1e-8, 1e-5, 1e-5});
    for (std::size_t m = 0; m < 4; ++m) s_dw.parameters[4 * d + m] = w[m];
  }
  s_dw.train_rmse = detail::evaluate_rmse(s_dw, transitions, 0, n_train, dim);
  s_dw.holdout_rmse = detail::evaluate_rmse(s_dw, transitions, n_train, n_total, dim);
  s_dw.parsimony_score = detail::parsimony(s_dw.holdout_rmse, 4 * dim, n_train);

  // --- Family 4: NonEquilibriumLandscapeFlux (v = b + (S + Omega) x) ---
  FittedSurrogate s_flux;
  s_flux.family = GeneratorFamily::NonEquilibriumLandscapeFlux;
  s_flux.name = family_name(s_flux.family);
  s_flux.parameters.resize(dim + dim * dim + 2, 0.0);
  calx::linalg::Matrix A(dim);
  {
    calx::linalg::Rectangular X(n_train, 1 + dim);
    std::vector<double> ridge(1 + dim, 1e-6);
    ridge[0] = 1e-8;
    for (std::size_t i = 0; i < n_train; ++i) {
      X(i, 0) = 1.0;
      for (std::size_t k = 0; k < dim; ++k) X(i, 1 + k) = transitions[i].x[k];
    }
    for (std::size_t d = 0; d < dim; ++d) {
      std::vector<double> y(n_train, 0.0);
      for (std::size_t i = 0; i < n_train; ++i) y[i] = transitions[i].velocity[d];
      const auto w = detail::solve_ridge(X, y, ridge);
      s_flux.parameters[d] = w[0];
      for (std::size_t k = 0; k < dim; ++k) {
        A(d, k) = w[1 + k];
        s_flux.parameters[dim + d * dim + k] = w[1 + k];
      }
    }
  }
  double omega_frob_sq = 0.0;
  double sym_frob_sq = 0.0;
  for (std::size_t i = 0; i < dim; ++i) {
    for (std::size_t j = 0; j < dim; ++j) {
      const double sym = 0.5 * (A(i, j) + A(j, i));
      const double asym = 0.5 * (A(i, j) - A(j, i));
      sym_frob_sq += sym * sym;
      omega_frob_sq += asym * asym;
    }
  }
  const double omega_frob = std::sqrt(omega_frob_sq);
  const double sym_frob = std::sqrt(sym_frob_sq);
  s_flux.parameters[dim + dim * dim] = omega_frob;
  s_flux.parameters[dim + dim * dim + 1] = sym_frob;
  s_flux.train_rmse = detail::evaluate_rmse(s_flux, transitions, 0, n_train, dim);
  s_flux.holdout_rmse = detail::evaluate_rmse(s_flux, transitions, n_train, n_total, dim);
  s_flux.parsimony_score = detail::parsimony(s_flux.holdout_rmse, dim * (dim + 1), n_train);

  // --- Family 5: ForcedSelfConfirmingDrift (v_j = c_j - k_j x_j + beta_j u_t) ---
  FittedSurrogate s_forced;
  s_forced.family = GeneratorFamily::ForcedSelfConfirmingDrift;
  s_forced.name = family_name(s_forced.family);
  s_forced.parameters.resize(3 * dim, 0.0);
  for (std::size_t d = 0; d < dim; ++d) {
    calx::linalg::Rectangular X(n_train, 3);
    std::vector<double> y(n_train, 0.0);
    for (std::size_t i = 0; i < n_train; ++i) {
      X(i, 0) = 1.0;
      X(i, 1) = -transitions[i].x[d];
      X(i, 2) = transitions[i].forcing;
      y[i] = transitions[i].velocity[d];
    }
    const auto w = detail::solve_ridge(X, y, {1e-8, 1e-8, 1e-8});
    s_forced.parameters[3 * d] = w[0];
    s_forced.parameters[3 * d + 1] = w[1];
    s_forced.parameters[3 * d + 2] = w[2];
  }
  s_forced.train_rmse = detail::evaluate_rmse(s_forced, transitions, 0, n_train, dim);
  s_forced.holdout_rmse = detail::evaluate_rmse(s_forced, transitions, n_train, n_total, dim);
  s_forced.parsimony_score = detail::parsimony(s_forced.holdout_rmse, 3 * dim, n_train);

  // Report unforced drift k_0 and forcing confound beta_0 (I4 / H7).
  if (has_forcing) {
    report.unforced_drift_estimate = s_forced.parameters[1];
    report.forcing_confound_estimate = s_forced.parameters[2];
  } else {
    report.unforced_drift_estimate = s_lin.parameters[1];
    report.forcing_confound_estimate = 0.0;
  }

  report.candidates = {s_zero, s_lin, s_dw, s_flux, s_forced};

  // Eligibility prevents degenerate families from creating spurious observational ambiguity:
  // - NonEquilibriumLandscapeFlux requires dim >= 2 and non-trivial rotational flux Omega;
  // - ForcedSelfConfirmingDrift requires active forcing variation on the training split.
  const std::vector<bool> eligible = {
      true,
      true,
      true,
      (dim >= 2) && (omega_frob > 0.05 * (sym_frob + 1e-6)),
      has_forcing};

  double best_rmse = std::numeric_limits<double>::infinity();
  std::size_t best_idx = 0;
  for (std::size_t i = 0; i < report.candidates.size(); ++i) {
    if (!eligible[i]) continue;
    const double r = report.candidates[i].holdout_rmse;
    if (r < best_rmse || (std::fabs(r - best_rmse) <= 1e-12 &&
                          report.candidates[i].parsimony_score < report.candidates[best_idx].parsimony_score)) {
      best_rmse = r;
      best_idx = i;
    }
  }

  report.best_holdout_rmse = std::isfinite(best_rmse) ? best_rmse : 0.0;
  if (!std::isfinite(best_rmse) || best_rmse > max_explainable_rmse) {
    report.status = IdentifiabilityStatus::Unexplained;
    return report;
  }

  const double cutoff = best_rmse * (1.0 + equivalence_tol) + abs_tol;
  std::vector<std::size_t> admissible_indices;
  for (std::size_t i = 0; i < report.candidates.size(); ++i) {
    if (eligible[i] && report.candidates[i].holdout_rmse <= cutoff) {
      report.candidates[i].admissible = true;
      admissible_indices.push_back(i);
    }
  }

  std::sort(admissible_indices.begin(), admissible_indices.end(), [&](std::size_t a, std::size_t b) {
    const double ra = report.candidates[a].holdout_rmse;
    const double rb = report.candidates[b].holdout_rmse;
    if (std::fabs(ra - rb) > 1e-12) return ra < rb;
    return report.candidates[a].parsimony_score < report.candidates[b].parsimony_score;
  });

  for (std::size_t idx : admissible_indices) {
    report.admissible_families.push_back(report.candidates[idx].name);
  }
  report.best_family = report.candidates[admissible_indices.front()].name;

  if (admissible_indices.size() == 1) {
    report.status = IdentifiabilityStatus::UniquelyIdentified;
    return report;
  }

  // Theorem I5 (Equal Manifestations): synthesize an off-orbit discriminating probe
  // maximizing ||f_a(x_probe + delta) - f_b(x_probe + delta)|| between the top two rivals.
  report.status = IdentifiabilityStatus::UnderdeterminedEqualManifestations;

  const auto& rival_a = report.candidates[admissible_indices[0]];
  const auto& rival_b = report.candidates[admissible_indices[1]];

  std::vector<double> x_min = transitions.front().x;
  std::vector<double> x_max = x_min;
  std::vector<double> x_mean(dim, 0.0);
  for (const auto& tr : transitions) {
    for (std::size_t d = 0; d < dim; ++d) {
      x_min[d] = std::min(x_min[d], tr.x[d]);
      x_max[d] = std::max(x_max[d], tr.x[d]);
      x_mean[d] += tr.x[d];
    }
  }
  for (std::size_t d = 0; d < dim; ++d) x_mean[d] /= static_cast<double>(n_total);

  std::vector<double> span(dim, 0.5);
  for (std::size_t d = 0; d < dim; ++d) {
    span[d] = std::max(x_max[d] - x_min[d], 0.5);
  }

  const bool involves_forcing = (rival_a.family == GeneratorFamily::ForcedSelfConfirmingDrift) ||
                                (rival_b.family == GeneratorFamily::ForcedSelfConfirmingDrift);
  std::vector<double> probe_forcings = {0.0};
  if (involves_forcing) {
    probe_forcings.push_back(std::max(1.0, max_abs_forcing));
  }

  // Deterministic off-orbit perturbation grid around x_mean.
  std::vector<std::vector<double>> candidate_deltas;
  const double rel_scales[] = {-3.0, -2.0, -1.5, -1.0, -0.5, 0.5, 1.0, 1.5, 2.0, 3.0};
  const double abs_offsets[] = {-2.0, -1.5, -1.0, 1.0, 1.5, 2.0};
  for (std::size_t d = 0; d < dim; ++d) {
    for (double sc : rel_scales) {
      std::vector<double> delta(dim, 0.0);
      delta[d] = sc * span[d];
      candidate_deltas.push_back(std::move(delta));
    }
    for (double off : abs_offsets) {
      std::vector<double> delta(dim, 0.0);
      delta[d] = off;
      candidate_deltas.push_back(std::move(delta));
    }
  }
  if (dim >= 2) {
    const double diag_scales[] = {-2.0, -1.0, 1.0, 2.0};
    for (double s0 : diag_scales) {
      for (double s1 : diag_scales) {
        std::vector<double> delta(dim, 0.0);
        delta[0] = s0 * span[0];
        delta[1] = s1 * span[1];
        candidate_deltas.push_back(std::move(delta));
      }
    }
  }

  double best_div = -1.0;
  double best_forcing = 0.0;
  std::vector<double> best_delta(dim, 0.0);
  for (const auto& delta : candidate_deltas) {
    std::vector<double> x_eval(dim, 0.0);
    for (std::size_t d = 0; d < dim; ++d) x_eval[d] = x_mean[d] + delta[d];
    for (double u_eval : probe_forcings) {
      const auto fa = detail::predict_surrogate(rival_a, x_eval, u_eval, dim);
      const auto fb = detail::predict_surrogate(rival_b, x_eval, u_eval, dim);
      const double div = detail::vector_distance(fa, fb);
      if (std::isfinite(div) && div > best_div) {
        best_div = div;
        best_delta = delta;
        best_forcing = u_eval;
      }
    }
  }

  report.recommended_probe.rival_a = rival_a.name;
  report.recommended_probe.rival_b = rival_b.name;
  report.recommended_probe.probe_state = x_mean;
  report.recommended_probe.perturbation_delta = best_delta;
  report.recommended_probe.probe_forcing = best_forcing;
  report.recommended_probe.predicted_divergence = std::max(0.0, best_div);
  report.recommended_probe.available = (best_div > 1e-9);
  return report;
}

// -----------------------------------------------------------------------------
// Part B: Active Oracle Perturbation Tomography (Method 2)
// -----------------------------------------------------------------------------

using StepOracle = std::function<std::vector<double>(
    const std::vector<double>& state,
    const std::vector<double>& perturbation,
    double scaffolding_strength)>;

struct OracleProbeConfig {
  std::vector<double> baseline_state;
  std::vector<double> probe_a;
  std::vector<double> probe_b;
  double return_tolerance = 0.20;
  double max_radius = 2.0;
  std::size_t radii_steps = 8;
  std::size_t trials_per_radius = 12;
  std::size_t settle_steps = 12;
  double hysteresis_max_force = 1.5;
  std::size_t hysteresis_steps = 10;
  std::uint64_t seed = 20261129ULL;
};

enum class AttractorClass {
  DeepGenerativeAttractor,
  ThinComplianceAttractor,
  MetastableBistableAttractor,
  UnstableOrDrift
};

inline std::string attractor_class_name(AttractorClass c) {
  switch (c) {
    case AttractorClass::DeepGenerativeAttractor: return "DeepGenerativeAttractor";
    case AttractorClass::ThinComplianceAttractor: return "ThinComplianceAttractor";
    case AttractorClass::MetastableBistableAttractor: return "MetastableBistableAttractor";
    case AttractorClass::UnstableOrDrift: return "UnstableOrDrift";
  }
  return "UnstableOrDrift";
}

struct OracleTomographyReport {
  AttractorClass classification = AttractorClass::UnstableOrDrift;
  double basin_stability_fraction = 0.0;
  double critical_escape_radius = 0.0;
  double contraction_rate = 0.0;
  double hysteresis_area = 0.0;
  bool permanent_latch = false;
  double commutator_norm = 0.0;
  std::vector<double> state_a;
  std::vector<double> state_b;
  std::vector<double> state_ab;
  std::vector<double> state_ba;
  double full_scaffolding_retention = 0.0;
  double zero_scaffolding_retention = 0.0;
  double fading_test_ratio = 0.0;
};

// Performs active perturbation tomography on a black-box StepOracle using deterministic
// Philox random streams (calx::random::Stream):
//   1. Spherical basin-stability sweep & critical escape radius;
//   2. Small-perturbation exponential contraction rate;
//   3. Quasi-static hysteresis loop & permanent latching along probe_a;
//   4. Non-commutative commutator [T_A, T_B] = ||state_ab - state_ba||_2;
//   5. Scaffolding fading test (s: 1.0 -> 0.0) distinguishing deep attractors from compliance.
inline OracleTomographyReport probe_attractor_oracle(
    const StepOracle& oracle,
    const OracleProbeConfig& config) {
  if (!oracle) {
    throw std::invalid_argument("phainein::generativity::probe_attractor_oracle: oracle must be callable");
  }
  if (config.baseline_state.empty() || !detail::all_finite(config.baseline_state)) {
    throw std::invalid_argument("phainein::generativity::probe_attractor_oracle: baseline_state must be non-empty and finite");
  }
  if (!(config.return_tolerance > 0.0) || !std::isfinite(config.return_tolerance)) {
    throw std::invalid_argument("phainein::generativity::probe_attractor_oracle: return_tolerance must be positive");
  }
  if (!(config.max_radius > 0.0) || !std::isfinite(config.max_radius)) {
    throw std::invalid_argument("phainein::generativity::probe_attractor_oracle: max_radius must be positive");
  }
  if (config.hysteresis_max_force < 0.0 || !std::isfinite(config.hysteresis_max_force)) {
    throw std::invalid_argument(
        "phainein::generativity::probe_attractor_oracle: hysteresis_max_force must be non-negative and finite");
  }
  if (config.radii_steps == 0 || config.trials_per_radius == 0 || config.settle_steps == 0 || config.hysteresis_steps == 0) {
    throw std::invalid_argument("phainein::generativity::probe_attractor_oracle: step/trial counts must be positive");
  }

  const std::size_t dim = config.baseline_state.size();
  const std::vector<double> zero(dim, 0.0);

  std::vector<double> probe_a = config.probe_a;
  if (probe_a.empty()) {
    probe_a.assign(dim, 0.0);
    probe_a[0] = 1.0;
  } else if (probe_a.size() != dim || !detail::all_finite(probe_a)) {
    throw std::invalid_argument("phainein::generativity::probe_attractor_oracle: probe_a dimension mismatch or non-finite");
  }

  std::vector<double> probe_b = config.probe_b;
  if (probe_b.empty()) {
    probe_b.assign(dim, 0.0);
    if (dim >= 2) {
      probe_b[1] = 1.0;
    } else {
      probe_b[0] = -1.0;
    }
  } else if (probe_b.size() != dim || !detail::all_finite(probe_b)) {
    throw std::invalid_argument("phainein::generativity::probe_attractor_oracle: probe_b dimension mismatch or non-finite");
  }

  auto safe_step = [&](const std::vector<double>& x, const std::vector<double>& p, double s, bool& ok) -> std::vector<double> {
    if (!ok) return x;
    std::vector<double> nxt = oracle(x, p, s);
    if (nxt.size() != dim || !detail::all_finite(nxt)) {
      ok = false;
      return x;
    }
    for (double v : nxt) {
      if (std::fabs(v) > 1e150) {
        ok = false;
        return x;
      }
    }
    return nxt;
  };

  auto sample_unit_direction = [&](calx::random::Stream& rng, std::size_t trial_index) -> std::vector<double> {
    std::vector<double> dir(dim, 0.0);
    if (dim == 1) {
      dir[0] = (trial_index % 2 == 0) ? 1.0 : -1.0;
      return dir;
    }
    for (int attempt = 0; attempt < 32; ++attempt) {
      for (std::size_t d = 0; d < dim; ++d) dir[d] = rng.normal();
      const double nrm = detail::vector_norm(dir);
      if (nrm > 1e-12) {
        for (double& v : dir) v /= nrm;
        return dir;
      }
    }
    dir[0] = 1.0;
    return dir;
  };

  OracleTomographyReport report;

  // 1. Basin-Stability Sweep & Critical Escape Radius (s = 1.0).
  calx::random::Stream rng_basin(config.seed, 0x62617369u, 0x6e737770u, 0u);
  std::size_t total_returned = 0;
  const std::size_t total_trials = config.radii_steps * config.trials_per_radius;
  bool escape_found = false;
  report.critical_escape_radius = config.max_radius;

  for (std::size_t m = 1; m <= config.radii_steps; ++m) {
    const double radius = config.max_radius * static_cast<double>(m) / static_cast<double>(config.radii_steps);
    std::size_t returned_at_r = 0;
    for (std::size_t t = 0; t < config.trials_per_radius; ++t) {
      const auto dir = sample_unit_direction(rng_basin, t);
      std::vector<double> x = config.baseline_state;
      for (std::size_t d = 0; d < dim; ++d) x[d] += radius * dir[d];

      bool ok = true;
      for (std::size_t step = 0; step < config.settle_steps; ++step) {
        x = safe_step(x, zero, 1.0, ok);
        if (!ok) break;
      }
      if (ok && detail::vector_distance(x, config.baseline_state) <= config.return_tolerance) {
        returned_at_r += 1;
      }
    }
    total_returned += returned_at_r;
    const double rate = static_cast<double>(returned_at_r) / static_cast<double>(config.trials_per_radius);
    if (!escape_found && rate <= 0.50 + 1e-12) {
      report.critical_escape_radius = radius;
      escape_found = true;
    }
  }
  report.basin_stability_fraction = static_cast<double>(total_returned) / static_cast<double>(total_trials);

  // 2. Small-Perturbation Contraction Rate.
  calx::random::Stream rng_contract(config.seed, 0x636f6e74u, 0x72616374u, 0u);
  const double r_small = std::min(config.max_radius, std::max(0.15 * config.max_radius, 1.5 * config.return_tolerance));
  const std::size_t k_eval = std::min<std::size_t>(config.settle_steps, 6);
  double rate_sum = 0.0;
  std::size_t rate_count = 0;
  for (std::size_t t = 0; t < config.trials_per_radius; ++t) {
    const auto dir = sample_unit_direction(rng_contract, t);
    std::vector<double> x = config.baseline_state;
    for (std::size_t d = 0; d < dim; ++d) x[d] += r_small * dir[d];

    bool ok = true;
    double last_dist = r_small;
    std::size_t used_steps = 0;
    for (std::size_t step = 1; step <= k_eval; ++step) {
      x = safe_step(x, zero, 1.0, ok);
      if (!ok) break;
      const double dk = detail::vector_distance(x, config.baseline_state);
      last_dist = dk;
      used_steps = step;
      if (dk < 1e-9 * r_small) break;
    }
    if (ok && used_steps > 0) {
      const double lam = std::log(r_small / std::max(last_dist, 1e-12 * r_small)) / static_cast<double>(used_steps);
      rate_sum += lam;
      rate_count += 1;
    }
  }
  report.contraction_rate = (rate_count > 0) ? (rate_sum / static_cast<double>(rate_count)) : 0.0;

  // 3. Quasi-Static Hysteresis Loop along probe_a (0 -> +F_max -> 0) & Permanent Latch.
  std::vector<double> dir_a = probe_a;
  const double norm_a = detail::vector_norm(dir_a);
  if (norm_a > 1e-12) {
    for (double& v : dir_a) v /= norm_a;
  } else {
    dir_a.assign(dim, 0.0);
    dir_a[0] = 1.0;
  }

  const std::size_t K = config.hysteresis_steps;
  const double df = config.hysteresis_max_force / static_cast<double>(K);
  const std::size_t ramp_substeps = std::max<std::size_t>(4, config.settle_steps / 2);

  std::vector<std::vector<double>> up_states(K + 1, config.baseline_state);
  std::vector<std::vector<double>> down_states(K + 1, config.baseline_state);

  std::vector<double> x_hyst = config.baseline_state;
  bool hyst_ok = true;
  for (std::size_t k = 0; k <= K; ++k) {
    const double force = df * static_cast<double>(k);
    std::vector<double> pert(dim, 0.0);
    for (std::size_t d = 0; d < dim; ++d) pert[d] = force * dir_a[d];
    for (std::size_t s = 0; s < ramp_substeps; ++s) {
      x_hyst = safe_step(x_hyst, pert, 1.0, hyst_ok);
    }
    up_states[k] = x_hyst;
  }
  down_states[K] = up_states[K];
  for (std::size_t k = K; k-- > 0;) {
    const double force = df * static_cast<double>(k);
    std::vector<double> pert(dim, 0.0);
    for (std::size_t d = 0; d < dim; ++d) pert[d] = force * dir_a[d];
    for (std::size_t s = 0; s < ramp_substeps; ++s) {
      x_hyst = safe_step(x_hyst, pert, 1.0, hyst_ok);
    }
    down_states[k] = x_hyst;
  }
  // Additional unforced relaxation after returning force to 0 to test permanent latching.
  for (std::size_t s = 0; s < config.settle_steps; ++s) {
    x_hyst = safe_step(x_hyst, zero, 1.0, hyst_ok);
  }

  double hyst_area = 0.0;
  if (hyst_ok) {
    for (std::size_t k = 0; k < K; ++k) {
      const double d0 = detail::vector_distance(down_states[k], up_states[k]);
      const double d1 = detail::vector_distance(down_states[k + 1], up_states[k + 1]);
      hyst_area += 0.5 * (d0 + d1) * df;
    }
  }
  report.hysteresis_area = hyst_area;
  report.permanent_latch = hyst_ok && (detail::vector_distance(x_hyst, config.baseline_state) > config.return_tolerance);

  // 4. Non-Commutative Commutator [T_A, T_B]: probe_a then probe_b vs probe_b then probe_a.
  constexpr std::size_t kBriefRelax = 2;
  bool comm_ab_ok = true;
  {
    std::vector<double> x = config.baseline_state;
    x = safe_step(x, probe_a, 1.0, comm_ab_ok);
    for (std::size_t s = 0; s < kBriefRelax; ++s) x = safe_step(x, zero, 1.0, comm_ab_ok);
    report.state_a = x;
    x = safe_step(x, probe_b, 1.0, comm_ab_ok);
    for (std::size_t s = 0; s < kBriefRelax; ++s) x = safe_step(x, zero, 1.0, comm_ab_ok);
    report.state_ab = std::move(x);
  }
  bool comm_ba_ok = true;
  {
    std::vector<double> x = config.baseline_state;
    x = safe_step(x, probe_b, 1.0, comm_ba_ok);
    for (std::size_t s = 0; s < kBriefRelax; ++s) x = safe_step(x, zero, 1.0, comm_ba_ok);
    report.state_b = x;
    x = safe_step(x, probe_a, 1.0, comm_ba_ok);
    for (std::size_t s = 0; s < kBriefRelax; ++s) x = safe_step(x, zero, 1.0, comm_ba_ok);
    report.state_ba = std::move(x);
  }
  const bool comm_ok = comm_ab_ok && comm_ba_ok;
  if (comm_ok) {
    const double cdist = detail::vector_distance(report.state_ab, report.state_ba);
    report.commutator_norm = std::isfinite(cdist) ? cdist : 0.0;
  } else {
    report.commutator_norm = 0.0;
  }

  // 5. Fading Test (scaffolding_strength: 1.0 -> 0.0) on paired modest perturbations.
  calx::random::Stream rng_fade(config.seed, 0x66616465u, 0x74657374u, 0u);
  const double r_fade = std::min(config.max_radius, std::max(0.35 * config.max_radius, 2.0 * config.return_tolerance));
  std::size_t retained_full = 0;
  std::size_t retained_zero = 0;
  for (std::size_t t = 0; t < config.trials_per_radius; ++t) {
    const auto dir = sample_unit_direction(rng_fade, t);
    std::vector<double> start = config.baseline_state;
    for (std::size_t d = 0; d < dim; ++d) start[d] += r_fade * dir[d];

    {
      std::vector<double> x = start;
      bool ok = true;
      for (std::size_t step = 0; step < config.settle_steps; ++step) {
        x = safe_step(x, zero, 1.0, ok);
        if (!ok) break;
      }
      if (ok && detail::vector_distance(x, config.baseline_state) <= config.return_tolerance) {
        retained_full += 1;
      }
    }
    {
      std::vector<double> x = start;
      bool ok = true;
      for (std::size_t step = 0; step < config.settle_steps; ++step) {
        x = safe_step(x, zero, 0.0, ok);
        if (!ok) break;
      }
      if (ok && detail::vector_distance(x, config.baseline_state) <= config.return_tolerance) {
        retained_zero += 1;
      }
    }
  }
  report.full_scaffolding_retention = static_cast<double>(retained_full) / static_cast<double>(config.trials_per_radius);
  report.zero_scaffolding_retention = static_cast<double>(retained_zero) / static_cast<double>(config.trials_per_radius);
  if (report.full_scaffolding_retention <= 1e-9) {
    report.fading_test_ratio = (report.zero_scaffolding_retention <= 1e-9) ? 0.0 : 1.0;
  } else {
    report.fading_test_ratio =
        std::min(1.0, report.zero_scaffolding_retention / report.full_scaffolding_retention);
  }

  // Final classification separating deep attractors, thin compliance, bistable latching, and drift.
  // Numerical blow-up during hysteresis or commutator probing is never misclassified as bistable.
  if (!hyst_ok || !comm_ok) {
    report.classification = AttractorClass::UnstableOrDrift;
  } else if (report.full_scaffolding_retention < 0.40 &&
             report.basin_stability_fraction < 0.20 &&
             report.contraction_rate <= 0.02) {
    report.classification = AttractorClass::UnstableOrDrift;
  } else if (report.full_scaffolding_retention >= 0.50 && report.fading_test_ratio < 0.50) {
    report.classification = AttractorClass::ThinComplianceAttractor;
  } else if (report.hysteresis_area > 0.25 || report.permanent_latch) {
    report.classification = AttractorClass::MetastableBistableAttractor;
  } else if (report.contraction_rate > 0.05 &&
             report.basin_stability_fraction >= 0.40 &&
             report.fading_test_ratio >= 0.70) {
    report.classification = AttractorClass::DeepGenerativeAttractor;
  } else if (report.full_scaffolding_retention >= 0.50 && report.fading_test_ratio < 0.70) {
    report.classification = AttractorClass::ThinComplianceAttractor;
  } else {
    report.classification = AttractorClass::UnstableOrDrift;
  }

  return report;
}

}  // namespace phainein::generativity
