// Topological Dynamics, Operator-Algebraic Systems, Statistical Criticality & Multilayer
// Relational Topology for the Noetarium API (ADR 0191, ADR 0192).
//
// Composes all six pure C++20 modules of `foundations/ploke` (`opalg`, `topalg`, `topologize`,
// `triangulate`, `criticality`, `multilayer`) behind one JSON request/response interface
// (`science::topological_dynamics::answer`), driven from Python by
// `api/python/science/topological_dynamics.py`:
//
//   1. opalg_diagnose          C*-norm & C*-identity residual, exact GNS Hilbert space & fidelity,
//                              Von Neumann commutant/bicommutant/center & noncommutativity_index,
//                              Tomita-Takesaki modular flow & KMS equilibrium, optional Lindblad W*
//   2. lift_markov_wstar       classical-to-W* Koopman-Perron-Frobenius CPTP lift + center analysis
//   3. rips_persistence        metric/Euclidean/Takens Vietoris-Rips Z/2 persistence + exact
//                              bottleneck & 1-Wasserstein distances against optional comparison cloud
//   4. conley_morse            Tarjan SCCs, isolating neighborhoods (N_k, L_k), relative Conley
//                              homology (beta0, beta1, euler_chi), classification & Morse Hasse poset
//   5. analyze_braid           planar trajectory braid reading/certification OR explicit Artin word,
//                              Dehornoy handle reduction, Burau/Dynnikov entropy, Alexander polynomial,
//                              U_q(sl_2) Temperley-Lieb & unitary Jones-Wenzl A_{k-1} C* path rep
//   6. chern_and_bott          momentum-space FHS Chern number (QWZ or custom Bloch Hamiltonians) +
//                              optional real-space disordered Loring-Hastings Bott index
//   7. topologicalize_classical end-to-end classical topologicalization functor + regime + LossManifest
//   8. topologicalize_quantum   end-to-end quantum topologicalization functor + regime + LossManifest
//   9. verify_invariance       paired classical topologicalization + topological invariance comparison
//  10. triangulate_classical   2D Delaunay/alpha ManifestComplex + Forman Morse + Hodge + U(1) gauge
//  11. triangulate_quantum     QWZ/band Brillouin torus T^2 OR open quantum state-cloud MDS
//                              triangulation -> ManifestComplex + Forman Morse + Berry-Chern + U(1) gauge
//  12. fit_tail_models         CSN (2009) tail MLE + KS bootstrap + Exp/LN/TPL competitors + Vuong (1989)
//  13. estimate_mr_branching   Wilting-Priesemann (2018) MR branching ratio + Huang Triple Bind diagnostic
//  14. simulate_counter_perturbation Coupled asymmetric counter-perturbation network SDE phase analysis
//  15. analyze_supra_laplacian Radicchi-Arenas multilayer supra-Laplacian spectral transition & regime
//  16. analyze_multilayer_percolation Buldyrev-Baxter GMCC percolation & inclusion barrier-removal ranking
//  17. analyze_relational_diversity_inclusion Hill/Rao functional diversity, exposure/isolation & Forman-Ricci
//  18. analyze_spatial_gis_field Cliff-Ord Moran's I, LISA, Ord-Getis Gi* geodesic GIS & spatial divergence

#pragma once

#include "json.hpp"

#include <calx/linalg/dense.hpp>
#include <kinesis/braids/trajectories.hpp>
#include <morphe/algebra/braid.hpp>
#include <phainein/ir/complex.hpp>
#include <phainein/rep/representations.hpp>
#include <physis/quantum/lindblad.hpp>
#include <ploke/criticality.hpp>
#include <ploke/multilayer.hpp>
#include <ploke/opalg/operator_algebra.hpp>
#include <ploke/topalg/topological_algebra.hpp>
#include <ploke/topologize/topologize.hpp>
#include <ploke/triangulate/triangulate.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace science::topological_dynamics {

using Complex = ploke::opalg::Complex;
using Op = ploke::opalg::Op;

namespace detail {

inline std::string lower_copy(std::string s) {
  for (char& ch : s) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return s;
}

inline double require_finite(double v, const char* field_name) {
  if (!std::isfinite(v)) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: non-finite number for '") + field_name + "'");
  }
  return v;
}

inline double json_double(const Json& obj, const char* key, double fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return require_finite(v->as_number(), key);
}

inline double json_required_double(const Json& obj, const char* key) {
  const Json* v = obj.find(key);
  if (!v) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: missing required number '") + key + "'");
  }
  return require_finite(v->as_number(), key);
}

inline std::size_t parse_exact_size(double num, const char* key) {
  constexpr double kMaxExactInt = 9007199254740992.0;  // 2^53
  if (!std::isfinite(num) || num < 0.0 || num > kMaxExactInt || std::floor(num) != num) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: invalid non-negative integer for '") + key + "'");
  }
  return static_cast<std::size_t>(num);
}

inline std::uint64_t parse_exact_u64(double num, const char* key) {
  constexpr double kTwoPow64 = 18446744073709551616.0;  // 2^64
  if (!std::isfinite(num) || num < 0.0 || num >= kTwoPow64 || std::floor(num) != num) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: invalid uint64 integer for '") + key + "'");
  }
  return static_cast<std::uint64_t>(num);
}

inline int parse_exact_int(double num, const char* key) {
  if (!std::isfinite(num) || std::floor(num) != num ||
      num < static_cast<double>(std::numeric_limits<int>::min()) ||
      num > static_cast<double>(std::numeric_limits<int>::max())) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: invalid integer for '") + key + "'");
  }
  return static_cast<int>(num);
}

inline std::size_t json_size(const Json& obj, const char* key, std::size_t fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return parse_exact_size(v->as_number(), key);
}

inline std::uint64_t json_u64(const Json& obj, const char* key, std::uint64_t fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return parse_exact_u64(v->as_number(), key);
}

inline bool json_bool(const Json& obj, const char* key, bool fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return v->as_bool();
}

inline std::vector<double> parse_double_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: expected array for '") + field_name + "'");
  }
  std::vector<double> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    out.push_back(require_finite(el.as_number(), field_name));
  }
  return out;
}

inline std::vector<int> parse_int_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: expected integer array for '") + field_name + "'");
  }
  std::vector<int> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    out.push_back(parse_exact_int(el.as_number(), field_name));
  }
  return out;
}

inline std::vector<std::size_t> parse_size_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: expected index array for '") + field_name + "'");
  }
  std::vector<std::size_t> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    out.push_back(parse_exact_size(el.as_number(), field_name));
  }
  return out;
}

inline std::vector<std::vector<double>> parse_double_matrix(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: expected 2D array for '") + field_name + "'");
  }
  std::vector<std::vector<double>> out;
  out.reserve(j.size());
  for (const auto& row : j.as_array()) {
    out.push_back(parse_double_vec(row, field_name));
  }
  return out;
}

inline calx::linalg::Matrix parse_square_matrix(const Json& j, const char* field_name) {
  const auto rows = parse_double_matrix(j, field_name);
  const std::size_t n = rows.size();
  if (n == 0) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: matrix '") + field_name + "' must be non-empty");
  }
  calx::linalg::Matrix M(n);
  for (std::size_t i = 0; i < n; ++i) {
    if (rows[i].size() != n) {
      throw std::invalid_argument(
          std::string("science::topological_dynamics: matrix '") + field_name + "' must be square");
    }
    for (std::size_t c = 0; c < n; ++c) {
      M(i, c) = rows[i][c];
    }
  }
  return M;
}

inline Op parse_operator(const Json& j, const char* field_name) {
  if (j.is_array()) {
    const auto re = parse_double_matrix(j, field_name);
    const std::size_t n = re.size();
    if (n == 0) {
      throw std::invalid_argument(
          std::string("science::topological_dynamics: operator '") + field_name + "' must be non-empty");
    }
    Op M(n);
    for (std::size_t i = 0; i < n; ++i) {
      if (re[i].size() != n) {
        throw std::invalid_argument(
            std::string("science::topological_dynamics: operator '") + field_name + "' must be square");
      }
      for (std::size_t c = 0; c < n; ++c) {
        M(i, c) = Complex(re[i][c], 0.0);
      }
    }
    return M;
  }

  if (j.is_object()) {
    const Json* re_j = j.find("re");
    const Json* im_j = j.find("im");
    if (!re_j || re_j->is_null()) {
      throw std::invalid_argument(
          std::string("science::topological_dynamics: operator '") + field_name + "' object requires 're' 2D array");
    }
    const auto re = parse_double_matrix(*re_j, field_name);
    const std::size_t n = re.size();
    if (n == 0) {
      throw std::invalid_argument(
          std::string("science::topological_dynamics: operator '") + field_name + "' must be non-empty");
    }
    std::vector<std::vector<double>> im;
    const bool has_im = (im_j != nullptr && !im_j->is_null());
    if (has_im) {
      im = parse_double_matrix(*im_j, field_name);
      if (im.size() != n) {
        throw std::invalid_argument(
            std::string("science::topological_dynamics: operator '") + field_name + "' 'im' row count mismatch");
      }
    }
    Op M(n);
    for (std::size_t i = 0; i < n; ++i) {
      if (re[i].size() != n) {
        throw std::invalid_argument(
            std::string("science::topological_dynamics: operator '") + field_name + "' 're' must be square");
      }
      if (has_im && im[i].size() != n) {
        throw std::invalid_argument(
            std::string("science::topological_dynamics: operator '") + field_name + "' 'im' must be square");
      }
      for (std::size_t c = 0; c < n; ++c) {
        M(i, c) = Complex(re[i][c], has_im ? im[i][c] : 0.0);
      }
    }
    return M;
  }

  throw std::invalid_argument(
      std::string("science::topological_dynamics: expected complex matrix object {re, im} or 2D array for '") +
      field_name + "'");
}

inline std::vector<Op> parse_operator_list(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: expected array of matrices for '") + field_name + "'");
  }
  std::vector<Op> out;
  out.reserve(j.size());
  for (const auto& item : j.as_array()) {
    out.push_back(parse_operator(item, field_name));
  }
  return out;
}

inline std::vector<Complex> parse_complex_vec(const Json& j, const char* field_name) {
  if (j.is_object()) {
    const Json* re_j = j.find("re");
    const Json* im_j = j.find("im");
    if (!re_j || re_j->is_null()) {
      throw std::invalid_argument(
          std::string("science::topological_dynamics: complex vector '") + field_name + "' requires 're' array");
    }
    const auto re = parse_double_vec(*re_j, field_name);
    std::vector<double> im(re.size(), 0.0);
    if (im_j && !im_j->is_null()) {
      im = parse_double_vec(*im_j, field_name);
      if (im.size() != re.size()) {
        throw std::invalid_argument(
            std::string("science::topological_dynamics: complex vector '") + field_name + "' re/im length mismatch");
      }
    }
    std::vector<Complex> out;
    out.reserve(re.size());
    for (std::size_t i = 0; i < re.size(); ++i) {
      out.emplace_back(re[i], im[i]);
    }
    return out;
  }

  if (j.is_array()) {
    if (j.size() == 0) return {};
    std::vector<Complex> out;
    out.reserve(j.size());
    for (const auto& el : j.as_array()) {
      if (el.is_number() || el.is_null()) {
        out.emplace_back(require_finite(el.as_number(), field_name), 0.0);
      } else if (el.is_array() && el.size() == 2) {
        const double r = require_finite(el[0].as_number(), field_name);
        const double im = require_finite(el[1].as_number(), field_name);
        out.emplace_back(r, im);
      } else if (el.is_object()) {
        const double r = json_double(el, "re", 0.0);
        const double im = json_double(el, "im", 0.0);
        out.emplace_back(r, im);
      } else {
        throw std::invalid_argument(
            std::string("science::topological_dynamics: invalid complex entry in '") + field_name + "'");
      }
    }
    return out;
  }

  throw std::invalid_argument(
      std::string("science::topological_dynamics: expected complex vector for '") + field_name + "'");
}

inline std::vector<std::array<double, 2>> parse_points_2d(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: expected 2D point array for '") + field_name + "'");
  }
  std::vector<std::array<double, 2>> out;
  out.reserve(j.size());
  for (const auto& pt : j.as_array()) {
    if (!pt.is_array() || pt.size() != 2) {
      throw std::invalid_argument(
          std::string("science::topological_dynamics: each entry in '") + field_name + "' must be [x, y]");
    }
    out.push_back({require_finite(pt[0].as_number(), field_name),
                   require_finite(pt[1].as_number(), field_name)});
  }
  return out;
}

inline std::vector<std::vector<std::pair<double, double>>> parse_planar_strands(
    const Json& j,
    const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: expected 3D array for '") + field_name + "'");
  }
  std::vector<std::vector<std::pair<double, double>>> out;
  out.reserve(j.size());
  for (const auto& strand_j : j.as_array()) {
    if (!strand_j.is_array()) {
      throw std::invalid_argument(
          std::string("science::topological_dynamics: each strand in '") + field_name + "' must be an array");
    }
    std::vector<std::pair<double, double>> row;
    row.reserve(strand_j.size());
    for (const auto& pt : strand_j.as_array()) {
      if (!pt.is_array() || pt.size() != 2) {
        throw std::invalid_argument(
            std::string("science::topological_dynamics: each coordinate in '") + field_name + "' must be [x, y]");
      }
      row.emplace_back(require_finite(pt[0].as_number(), field_name),
                       require_finite(pt[1].as_number(), field_name));
    }
    out.push_back(std::move(row));
  }
  return out;
}

inline kinesis::braids::Assumptions parse_assumptions(const Json& j) {
  kinesis::braids::Assumptions a;
  if (j.is_null()) return a;
  if (!j.is_object()) {
    throw std::invalid_argument("science::topological_dynamics: 'assumptions' must be a JSON object");
  }
  if (const Json* sp = j.find("speed"); sp && !sp->is_null()) {
    if (sp->is_number()) {
      const double v = require_finite(sp->as_number(), "assumptions.speed");
      if (v < 0.0) {
        throw std::invalid_argument("science::topological_dynamics: assumptions.speed must be >= 0");
      }
      a.speed = {v};
    } else if (sp->is_array()) {
      a.speed = parse_double_vec(*sp, "assumptions.speed");
      for (double v : a.speed) {
        if (v < 0.0) {
          throw std::invalid_argument("science::topological_dynamics: assumptions.speed entries must be >= 0");
        }
      }
    } else {
      throw std::invalid_argument("science::topological_dynamics: assumptions.speed must be number or array");
    }
  }
  a.error = json_double(j, "error", 0.0);
  a.separation = json_double(j, "separation", 0.0);
  a.angle = json_double(j, "angle", 0.0);
  if (a.error < 0.0 || a.separation < 0.0) {
    throw std::invalid_argument("science::topological_dynamics: assumptions.error and separation must be >= 0");
  }
  return a;
}

inline morphe::algebra::Braid parse_braid(const Json& j, const char* field_name) {
  if (!j.is_object()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: expected braid object for '") + field_name + "'");
  }
  morphe::algebra::Braid b;
  if (j.has("strands")) {
    b.strands = json_size(j, "strands", 0);
  } else if (j.has("n_strands")) {
    b.strands = json_size(j, "n_strands", 0);
  } else {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: braid '") + field_name + "' requires 'strands' or 'n_strands'");
  }
  if (const Json* w = j.find("word"); w && !w->is_null()) {
    b.word = parse_int_vec(*w, "word");
  } else if (const Json* aw = j.find("artin_word"); aw && !aw->is_null()) {
    b.word = parse_int_vec(*aw, "artin_word");
  }
  b.validate();
  return b;
}

inline ploke::topologize::UlamBinningStrategy parse_ulam_strategy(const Json& j) {
  if (j.is_null()) return ploke::topologize::UlamBinningStrategy::AutoPrincipalGrid;
  const std::string s = lower_copy(j.text());
  if (s.empty() || s == "autoprincipalgrid" || s == "auto_principal_grid" || s == "auto") {
    return ploke::topologize::UlamBinningStrategy::AutoPrincipalGrid;
  }
  if (s == "principal1duniform" || s == "principal_1d_uniform" || s == "1d_uniform") {
    return ploke::topologize::UlamBinningStrategy::Principal1DUniform;
  }
  if (s == "principal2duniform" || s == "principal_2d_uniform" || s == "2d_uniform") {
    return ploke::topologize::UlamBinningStrategy::Principal2DUniform;
  }
  if (s == "principal1dquantile" || s == "principal_1d_quantile" || s == "1d_quantile") {
    return ploke::topologize::UlamBinningStrategy::Principal1DQuantile;
  }
  throw std::invalid_argument("science::topological_dynamics: unknown ulam_strategy '" + j.text() + "'");
}

inline std::vector<double> make_site_disorder(std::size_t n_sites, double strength, std::uint64_t seed) {
  if (strength < 0.0) {
    throw std::invalid_argument("science::topological_dynamics: disorder_strength must be >= 0");
  }
  if (strength == 0.0) return {};
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<double> dist(-strength, strength);
  std::vector<double> disorder(n_sites, 0.0);
  for (double& w : disorder) w = dist(rng);
  return disorder;
}

// Damped power-iteration stationary density matrix for a MarkovWStarLift CPTP channel.
inline std::pair<Op, double> compute_markov_lift_stationary(
    const calx::linalg::Matrix& P,
    const ploke::opalg::MarkovWStarLift& lift,
    std::size_t max_iters = 2500,
    double tol = 1e-12) {
  const std::size_t n = P.n;
  Op rho(n);
  const double inv_n = 1.0 / static_cast<double>(n);
  for (std::size_t i = 0; i < n; ++i) rho(i, i) = Complex(inv_n, 0.0);

  const Op U_dag = physis::quantum::dagger(lift.mixing_unitary);
  for (std::size_t iter = 0; iter < max_iters; ++iter) {
    std::vector<double> q(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
      const double pi = std::max(0.0, rho(i, i).real());
      if (pi == 0.0) continue;
      for (std::size_t j = 0; j < n; ++j) q[j] += pi * P(i, j);
    }
    double sum_q = 0.0;
    for (double v : q) sum_q += v;
    const double inv_sum = (sum_q > 0.0) ? (1.0 / sum_q) : 0.0;
    Op diag_q(n);
    for (std::size_t j = 0; j < n; ++j) diag_q(j, j) = Complex(q[j] * inv_sum, 0.0);
    const Op next = (lift.gamma == 0.0)
                        ? diag_q
                        : ploke::opalg::hermitian_part(lift.mixing_unitary * diag_q * U_dag);
    if (ploke::opalg::frobenius_norm(next - rho) <= tol) {
      rho = next;
      break;
    }
    rho = Complex(0.5, 0.0) * (rho + next);
  }
  rho = ploke::opalg::hermitian_part(rho);
  const double tr = physis::quantum::trace(rho).real();
  if (tr > 0.0) rho = Complex(1.0 / tr, 0.0) * rho;
  const double residual = ploke::opalg::frobenius_norm(lift.evolve_state(rho) - rho);
  return {rho, residual};
}

inline std::vector<Op> default_gns_observables(const Op& H) {
  const std::size_t n = H.n;
  std::vector<Op> obs;
  obs.reserve(3);
  obs.push_back(H);
  obs.push_back(physis::quantum::basis_state(n, 0));
  if (n >= 2) {
    Op hop(n);
    hop(0, 1) = Complex(1.0, 0.0);
    hop(1, 0) = Complex(1.0, 0.0);
    obs.push_back(std::move(hop));
  }
  return obs;
}

inline double exact_relative_entropy_to_gibbs(
    const Op& rho,
    const std::vector<double>& rho_evals,
    const Op& H,
    const ploke::opalg::HermitianEigen& h_eig,
    double beta) {
  const double e0 = h_eig.eigenvalues.front();
  double z_shift = 0.0;
  for (double lam : h_eig.eigenvalues) z_shift += std::exp(-beta * (lam - e0));
  double s_rho = 0.0;
  for (double lam : rho_evals) {
    if (lam > 1e-15) s_rho -= lam * std::log(lam);
  }
  const double energy_shift = physis::quantum::trace(rho * H).real() - e0;
  const double rel = -s_rho + beta * energy_shift + std::log(z_shift);
  if (rel < 0.0 && rel > -1e-12) return 0.0;
  return rel;
}

inline std::array<std::size_t, 3> compute_peak_betti(const ploke::topalg::RipsPersistenceResult& rips) {
  std::array<std::size_t, 3> peak{0, 0, 0};
  for (const auto& sample : rips.betti_curve) {
    for (std::size_t k = 0; k < 3; ++k) {
      peak[k] = std::max(peak[k], sample.betti[k]);
    }
  }
  return peak;
}

inline std::string_view morse_set_kind_name(ploke::topalg::MorseSetKind k) {
  switch (k) {
    case ploke::topalg::MorseSetKind::Attractor: return "Attractor";
    case ploke::topalg::MorseSetKind::Repeller: return "Repeller";
    case ploke::topalg::MorseSetKind::Saddle: return "Saddle";
    case ploke::topalg::MorseSetKind::IsolatedFixedOrPeriodic: return "IsolatedFixedOrPeriodic";
  }
  return "IsolatedFixedOrPeriodic";
}

// ============================================================================
// JSON Serializers
// ============================================================================

inline Json array3_json(const std::array<std::size_t, 3>& a) {
  return Json::array({Json(a[0]), Json(a[1]), Json(a[2])});
}

inline Json complex_json(Complex z) {
  return Json::object({
      {"re", z.real()},
      {"im", z.imag()},
      {"abs", std::abs(z)},
      {"arg", std::arg(z)},
  });
}

inline Json real_matrix_json(const calx::linalg::Matrix& M) {
  Json rows = Json::array();
  for (std::size_t i = 0; i < M.n; ++i) {
    Json row = Json::array();
    for (std::size_t j = 0; j < M.n; ++j) row.push(M(i, j));
    rows.push(std::move(row));
  }
  return rows;
}

inline Json loss_manifest_json(const phainein::rep::LossManifest& m) {
  return Json::object({
      {"representation_name", m.representation_name},
      {"algebraic_target", m.algebraic_target},
      {"preserved", Json(m.preserved)},
      {"lost", Json(m.lost)},
      {"reversible", m.reversible},
  });
}

inline Json gns_json(const ploke::opalg::GnsRepresentation& g) {
  return Json::object({
      {"algebra_dim", g.algebra_dim},
      {"state_rank", g.state_rank},
      {"hilbert_dim", g.hilbert_dim},
      {"kernel_dim", g.kernel_dim},
      {"is_pure", g.is_pure},
      {"is_faithful", g.is_faithful},
      {"cyclic_norm_error", g.cyclic_norm_error},
      {"gram_orthonormality_error", g.gram_orthonormality_error},
      {"max_fidelity_error", g.max_fidelity_error},
      {"star_homomorphism_error", g.star_homomorphism_error},
      {"loss_manifest", loss_manifest_json(g.loss_manifest)},
  });
}

inline Json von_neumann_json(const ploke::opalg::VonNeumannStructure& vn) {
  return Json::object({
      {"algebra_dim", vn.algebra_dim},
      {"dim_commutant_complex", vn.dim_commutant_complex},
      {"dim_bicommutant_complex", vn.dim_bicommutant_complex},
      {"dim_center_complex", vn.dim_center_complex},
      {"is_abelian", vn.is_abelian},
      {"is_factor", vn.is_factor},
      {"noncommutativity_index", vn.noncommutativity_index},
      {"commutant_residual", vn.commutant_residual},
      {"bicommutant_residual", vn.bicommutant_residual},
      {"center_residual", vn.center_residual},
      {"bicommutant_closure_error", vn.bicommutant_closure_error},
      {"loss_manifest", loss_manifest_json(vn.loss_manifest)},
  });
}

inline Json kms_json(const ploke::opalg::TomitaTakesakiKms& k) {
  return Json::object({
      {"beta", k.beta},
      {"modular_time", k.modular_time},
      {"von_neumann_entropy", k.von_neumann_entropy},
      {"gibbs_entropy", k.gibbs_entropy},
      {"relative_entropy", k.relative_entropy},
      {"gibbs_distance", k.gibbs_distance},
      {"min_state_eigenvalue", k.min_state_eigenvalue},
      {"kms_residual_ab", k.kms_residual_ab},
      {"kms_basis_mean_residual", k.kms_basis_mean_residual},
      {"kms_basis_max_residual", k.kms_basis_max_residual},
      {"modular_invariance_error", k.modular_invariance_error},
      {"modular_kms_residual", k.modular_kms_residual},
      {"is_kms_equilibrium", k.is_kms_equilibrium},
      {"loss_manifest", loss_manifest_json(k.loss_manifest)},
  });
}

inline Json lindblad_json(const ploke::opalg::LindbladWStarDiagnostics& l) {
  return Json::object({
      {"algebra_dim", l.algebra_dim},
      {"evolution_time", l.evolution_time},
      {"beta", l.beta},
      {"spectral_gap", l.spectral_gap},
      {"stationary_dimension", l.stationary_dimension},
      {"stationary_residual", l.stationary_residual},
      {"entropy_t", l.entropy_t},
      {"purity_t", l.purity_t},
      {"coherence_ratio_t", l.coherence_ratio_t},
      {"entropy_stationary", l.entropy_stationary},
      {"purity_stationary", l.purity_stationary},
      {"coherence_ratio_stationary", l.coherence_ratio_stationary},
      {"relative_entropy_to_gibbs", l.relative_entropy_to_gibbs},
      {"gibbs_distance", l.gibbs_distance},
      {"kms_mean_residual_stationary", l.kms_mean_residual_stationary},
      {"kms_max_residual_stationary", l.kms_max_residual_stationary},
      {"stationary_is_faithful", l.stationary_is_faithful},
      {"is_kms_equilibrium", l.is_kms_equilibrium},
      {"loss_manifest", loss_manifest_json(l.loss_manifest)},
  });
}

inline Json bar_json(const ploke::topalg::MetricPersistenceBar& b) {
  const bool finite_bar = !b.is_essential && b.death_radius.has_value();
  return Json::object({
      {"dimension", b.dimension},
      {"birth_stage", b.birth_stage},
      {"death_stage", b.death_stage.has_value() ? Json(*b.death_stage) : Json(nullptr)},
      {"birth", b.birth_radius},
      {"death", finite_bar ? Json(*b.death_radius) : Json(nullptr)},
      {"lifetime", finite_bar ? Json(*b.death_radius - b.birth_radius) : Json(nullptr)},
      {"is_essential", b.is_essential},
  });
}

inline Json bars_list_json(const std::vector<ploke::topalg::MetricPersistenceBar>& bars) {
  Json arr = Json::array();
  for (const auto& b : bars) arr.push(bar_json(b));
  return arr;
}

inline Json rips_json(const ploke::topalg::RipsPersistenceResult& r) {
  Json curve = Json::array();
  for (const auto& s : r.betti_curve) {
    curve.push(Json::object({
        {"radius", s.radius},
        {"betti", array3_json(s.betti)},
    }));
  }
  return Json::object({
      {"n_points", r.n_points},
      {"max_dim", r.max_dim},
      {"n_edges", r.n_edges},
      {"n_triangles", r.n_triangles},
      {"n_tetrahedra", r.n_tetrahedra},
      {"n_stages", r.n_stages},
      {"max_radius", r.max_radius},
      {"betti_at_max_radius", array3_json(r.betti_at_max_radius)},
      {"peak_betti", array3_json(compute_peak_betti(r))},
      {"barcodes", Json::object({
          {"H0", bars_list_json(r.bars_h0)},
          {"H1", bars_list_json(r.bars_h1)},
          {"H2", bars_list_json(r.bars_h2)},
      })},
      {"betti_curve", std::move(curve)},
      {"total_persistence_h0", r.total_persistence_h0},
      {"total_persistence_h1", r.total_persistence_h1},
      {"total_persistence_h2", r.total_persistence_h2},
      {"max_lifetime_h0", r.max_lifetime_h0},
      {"max_lifetime_h1", r.max_lifetime_h1},
      {"max_lifetime_h2", r.max_lifetime_h2},
      {"persistence_entropy_h0", r.persistence_entropy_h0},
      {"persistence_entropy_h1", r.persistence_entropy_h1},
      {"persistence_entropy_h2", r.persistence_entropy_h2},
      {"loss_manifest", loss_manifest_json(r.loss_manifest)},
  });
}

inline Json conley_morse_json(const ploke::topalg::ConleyMorseResult& cm) {
  Json msets = Json::array();
  for (const auto& ms : cm.morse_sets) {
    msets.push(Json::object({
        {"id", ms.id},
        {"cells", Json(ms.cells)},
        {"isolating_neighborhood", Json(ms.isolating_neighborhood)},
        {"exit_set", Json(ms.exit_set)},
        {"entry_set", Json(ms.entry_set)},
        {"internal_edges", ms.internal_edges},
        {"exit_edges", ms.exit_edges},
        {"beta0", ms.conley_betti_0},
        {"beta1", ms.conley_betti_1},
        {"euler_chi", ms.conley_euler_characteristic},
        {"classification", morse_set_kind_name(ms.kind)},
    }));
  }
  Json poset_edges = Json::array();
  for (const auto& [u, v] : cm.morse_poset_edges) {
    poset_edges.push(Json::array({Json(u), Json(v)}));
  }
  Json reach_edges = Json::array();
  for (const auto& [u, v] : cm.morse_reachability_edges) {
    reach_edges.push(Json::array({Json(u), Json(v)}));
  }
  return Json::object({
      {"n_cells", cm.n_cells},
      {"n_sccs", cm.n_sccs},
      {"morse_sets", std::move(msets)},
      {"transient_cells", Json(cm.transient_cells)},
      {"transient_fraction", cm.transient_fraction},
      {"n_attractors", cm.n_attractors},
      {"n_saddles", cm.n_saddles},
      {"n_repellers", cm.n_repellers},
      {"n_isolated", cm.n_isolated},
      {"condensation_acyclic", cm.condensation_acyclic},
      {"morse_poset_acyclic", cm.morse_poset_acyclic},
      {"morse_poset_edges", std::move(poset_edges)},
      {"morse_reachability_edges", std::move(reach_edges)},
      {"loss_manifest", loss_manifest_json(cm.loss_manifest)},
  });
}

inline Json braid_result_json(const ploke::topalg::DynamicalBraidResult& br) {
  return Json::object({
      {"strands", br.strands},
      {"artin_word", Json(br.braid.word)},
      {"word_length", br.word_length},
      {"reduced_word", Json(br.reduced_word)},
      {"reduced_word_length", br.reduced_word_length},
      {"handle_reduction_steps", br.handle_reduction_steps},
      {"handle_reduction_finished", br.handle_reduction_finished},
      {"is_trivial", br.is_trivial},
      {"is_pure", br.is_pure},
      {"writhe", static_cast<long long>(br.writhe)},
      {"permutation", Json(br.permutation)},
      {"has_certificate", br.has_certificate},
      {"certified", br.certified},
      {"certificate_margin", br.certificate_margin},
      {"coarse_margin", br.coarse_margin},
      {"certificate_reason", br.certificate_reason},
      {"burau_lower_bound", br.burau_entropy_lower_bound},
      {"dynnikov_entropy", br.dynnikov_entropy},
      {"entropy_settled", br.entropy_settled},
      {"entropy_applications", br.entropy_applications},
      {"braiding_exponent", br.braiding_exponent},
      {"alexander_computed", br.alexander_computed},
      {"alexander_polynomial", br.alexander_str},
      {"alexander_degree", br.alexander_degree},
      {"loss_manifest", loss_manifest_json(br.loss_manifest)},
  });
}

inline Json tl_uq_json(const ploke::topalg::TemperleyLiebRepResult& tl) {
  return Json::object({
      {"strands", tl.strands},
      {"hilbert_dim", tl.hilbert_dim},
      {"phi", tl.phi},
      {"parameter_A", complex_json(tl.parameter_A)},
      {"loop_parameter_d", tl.loop_parameter_d},
      {"normalized_trace", complex_json(tl.normalized_trace)},
      {"kauffman_trace", complex_json(tl.quantum_markov_trace)},
      {"jones_bracket", complex_json(tl.jones_bracket_value)},
      {"jones_modulus", tl.jones_modulus},
      {"spectral_phase_spread", tl.spectral_phase_spread},
      {"artin_residual", tl.max_braid_relation_error},
      {"tl_relation_error", tl.max_tl_relation_error},
      {"idempotence_error", tl.max_idempotence_error},
      {"far_commutation_error", tl.max_far_commutation_error},
      {"inverse_error", tl.max_inverse_error},
      {"spin_flip_unitarity_error", tl.max_spin_flip_unitarity_error},
      {"unitarity_error", tl.max_unitarity_error},
      {"loss_manifest", loss_manifest_json(tl.loss_manifest)},
  });
}

inline Json tl_unitary_json(const ploke::topalg::TemperleyLiebRepResult& tl) {
  return Json::object({
      {"strands", tl.strands},
      {"hilbert_dim", tl.hilbert_dim},
      {"jones_level_k", tl.jones_level_k},
      {"phi", tl.phi},
      {"parameter_A", complex_json(tl.parameter_A)},
      {"loop_parameter_d", tl.loop_parameter_d},
      {"normalized_trace", complex_json(tl.normalized_trace)},
      {"markov_trace", complex_json(tl.quantum_markov_trace)},
      {"markov_trace_abs", std::abs(tl.quantum_markov_trace)},
      {"jones_bracket", complex_json(tl.jones_bracket_value)},
      {"jones_modulus", tl.jones_modulus},
      {"spectral_phase_spread", tl.spectral_phase_spread},
      {"hermiticity_error", tl.max_hermiticity_error},
      {"idempotence_error", tl.max_idempotence_error},
      {"tl_relation_error", tl.max_tl_relation_error},
      {"far_commutation_error", tl.max_far_commutation_error},
      {"inverse_error", tl.max_inverse_error},
      {"artin_residual", tl.max_braid_relation_error},
      {"generator_unitarity_error", tl.max_unitarity_error},
      {"braid_unitarity_error", tl.braid_unitarity_error},
      {"unitarity_residual", std::max(tl.max_unitarity_error, tl.braid_unitarity_error)},
      {"loss_manifest", loss_manifest_json(tl.loss_manifest)},
  });
}

inline Json chern_json(const ploke::topalg::ChernNumberResult& ch, double min_band_gap) {
  return Json::object({
      {"nk1", ch.nk1},
      {"nk2", ch.nk2},
      {"n_occupied_bands", ch.n_occupied_bands},
      {"min_band_gap", min_band_gap},
      {"chern_raw", ch.chern_raw},
      {"chern_integer", ch.chern_integer},
      {"quantization_error", ch.quantization_error},
      {"min_link_overlap", ch.min_link_overlap},
      {"berry_curvature", Json(ch.berry_curvature)},
      {"loss_manifest", loss_manifest_json(ch.loss_manifest)},
  });
}

inline Json bott_json(const ploke::topalg::BottIndexResult& bt) {
  return Json::object({
      {"hilbert_dim", bt.hilbert_dim},
      {"occupied_rank", bt.occupied_rank},
      {"bott_raw", bt.bott_raw},
      {"bott_integer", bt.bott_integer},
      {"quantization_error", bt.quantization_error},
      {"commutator_norm", bt.commutator_norm},
      {"min_eigenvalue_modulus", bt.min_eigenvalue_modulus},
      {"gap_open", bt.gap_open},
      {"loss_manifest", loss_manifest_json(bt.loss_manifest)},
  });
}

inline Json berry_json(const ploke::topologize::PancharatnamBerryResult& bp) {
  return Json::object({
      {"n_states", bp.n_states},
      {"phase", bp.phase},
      {"holonomy", complex_json(bp.holonomy)},
      {"min_link_overlap", bp.min_link_overlap},
      {"overlap_product_modulus", bp.overlap_product_modulus},
      {"is_well_defined", bp.is_well_defined},
      {"from_dominant_eigenstates", bp.from_dominant_eigenstates},
  });
}

inline Json complex_summary_json(
    const phainein::ir::ManifestComplex& c,
    const phainein::ir::StructuralDiagnostics& d) {
  return Json::object({
      {"name", c.name},
      {"domain_tag", c.domain_tag},
      {"V", d.vertices},
      {"E", d.edges},
      {"F", d.faces},
      {"chi", d.euler_chi},
      {"betti", Json(d.betti)},
      {"valid", d.valid},
      {"error", d.error},
      {"digest_hex", d.digest_hex},
      {"stabilization_face_count", d.stabilization_faces},
      {"coupling_face_count", d.coupling_faces},
      {"exclusion_face_count", d.exclusion_faces},
  });
}

inline Json forman_morse_json(const ploke::triangulate::FormanMorseReport& m) {
  const bool holds = m.is_valid_matching && m.is_acyclic &&
                     m.weak_morse_inequalities && m.strong_morse_inequalities &&
                     m.euler_identity_satisfied;
  return Json::object({
      {"num_vertices", m.num_vertices},
      {"num_edges", m.num_edges},
      {"num_faces", m.num_faces},
      {"c0", m.c0},
      {"c1", m.c1},
      {"c2", m.c2},
      {"betti", array3_json(m.betti)},
      {"euler_chi", m.euler_chi},
      {"morse_euler", m.morse_euler},
      {"valid_matching", m.is_valid_matching},
      {"acyclic", m.is_acyclic},
      {"weak_morse_inequalities", m.weak_morse_inequalities},
      {"strong_morse_inequalities", m.strong_morse_inequalities},
      {"euler_identity_satisfied", m.euler_identity_satisfied},
      {"inequalities_hold", holds},
      {"critical_vertices", Json(m.critical_vertices)},
      {"critical_edges", Json(m.critical_edges)},
      {"critical_faces", Json(m.critical_faces)},
  });
}

inline Json hodge_summary_json(const phainein::rep::SpectralHodgeEvaluation& h) {
  return Json::object({
      {"boundary_squared_norm", h.boundary_squared_norm},
      {"harmonic_dim_h0", h.harmonic_dim_h0},
      {"harmonic_dim_h1", h.harmonic_dim_h1},
      {"harmonic_dim_h2", h.harmonic_dim_h2},
      {"spectral_gap_l0", h.spectral_gap_l0},
      {"spectral_gap_l1", h.spectral_gap_l1},
      {"total_energy", h.total_energy},
      {"gradient_share", h.gradient_fraction},
      {"curl_share", h.curl_fraction},
      {"harmonic_share", h.harmonic_fraction},
      {"orthogonality_error", h.orthogonality_error},
      {"harmonic_residual_norm", h.harmonic_residual_norm},
      {"loss_manifest", loss_manifest_json(h.loss_manifest)},
  });
}

inline Json gauge_summary_json(const phainein::rep::GaugeFieldEvaluation& g) {
  return Json::object({
      {"group_name", g.group_name},
      {"beta", g.beta},
      {"wilson_action", g.wilson_action},
      {"mean_plaquette", g.mean_plaquette},
      {"frustration_ratio", g.frustration_ratio},
      {"gauge_invariance_error", g.gauge_invariance_error},
      {"n_faces", g.faces.size()},
      {"frustrated_face_count", g.frustrated_face_indices.size()},
      {"loss_manifest", loss_manifest_json(g.loss_manifest)},
  });
}

inline Json delaunay_mesh_json(const ploke::triangulate::DelaunayAlphaResult& m) {
  Json verts = Json::array();
  for (const auto& p : m.vertices) verts.push(Json::array({Json(p[0]), Json(p[1])}));
  Json edges = Json::array();
  for (const auto& e : m.edges) edges.push(Json::array({Json(e[0]), Json(e[1])}));
  Json tris = Json::array();
  for (const auto& t : m.triangles) tris.push(Json::array({Json(t[0]), Json(t[1]), Json(t[2])}));
  return Json::object({
      {"vertices", std::move(verts)},
      {"edges", std::move(edges)},
      {"triangles", std::move(tris)},
      {"triangle_circumradii", Json(m.triangle_circumradii)},
      {"triangle_areas", Json(m.triangle_areas)},
      {"raw_delaunay_triangles", m.raw_delaunay_triangles},
      {"pruned_triangles", m.pruned_triangles},
      {"max_circumradius", m.max_circumradius},
      {"degenerate_collinear", m.degenerate_collinear},
  });
}

// ============================================================================
// Structured Spec Parsers
// ============================================================================

inline ploke::topologize::ClassicalDynamicsSpec parse_classical_spec(const Json& j) {
  if (!j.is_object()) {
    throw std::invalid_argument("science::topological_dynamics: classical spec must be a JSON object");
  }
  ploke::topologize::ClassicalDynamicsSpec spec;

  if (const Json* tp = j.find("trajectory_points"); tp && !tp->is_null()) {
    spec.trajectory_points = parse_double_matrix(*tp, "trajectory_points");
  } else if (const Json* ser = j.find("series"); ser && !ser->is_null()) {
    if (!ser->is_array()) {
      throw std::invalid_argument("science::topological_dynamics: 'series' must be an array");
    }
    if (ser->size() > 0 && (*ser)[0].is_array()) {
      spec.trajectory_points = parse_double_matrix(*ser, "series");
    } else {
      const auto vals = parse_double_vec(*ser, "series");
      spec.trajectory_points.reserve(vals.size());
      for (double v : vals) spec.trajectory_points.push_back({v});
    }
  }

  if (const Json* segs = j.find("trajectory_segment_lengths"); segs && !segs->is_null()) {
    spec.trajectory_segment_lengths = parse_size_vec(*segs, "trajectory_segment_lengths");
  }

  spec.embed_dim = json_size(j, "embed_dim", 1);
  spec.embed_delay = json_size(j, "embed_delay", 1);

  if (const Json* ps = j.find("planar_strands"); ps && !ps->is_null()) {
    spec.planar_strands = parse_planar_strands(*ps, "planar_strands");
  }
  spec.planar_strands_time_major = json_bool(j, "planar_strands_time_major", false);
  if (const Json* st = j.find("strand_times"); st && !st->is_null()) {
    spec.strand_times = parse_double_vec(*st, "strand_times");
  } else if (const Json* tm = j.find("times"); tm && !tm->is_null()) {
    spec.strand_times = parse_double_vec(*tm, "times");
  }
  if (const Json* ba = j.find("braid_assumptions"); ba && !ba->is_null()) {
    spec.braid_assumptions = parse_assumptions(*ba);
  } else if (const Json* asmp = j.find("assumptions"); asmp && !asmp->is_null()) {
    spec.braid_assumptions = parse_assumptions(*asmp);
  }

  if (const Json* tm = j.find("explicit_transition_matrix"); tm && !tm->is_null()) {
    spec.explicit_transition_matrix = parse_double_matrix(*tm, "explicit_transition_matrix");
  } else if (const Json* tm2 = j.find("transition_matrix"); tm2 && !tm2->is_null()) {
    spec.explicit_transition_matrix = parse_double_matrix(*tm2, "transition_matrix");
  }

  spec.ulam_bins = json_size(j, "ulam_bins", 8);
  spec.ulam_lag = json_size(j, "ulam_lag", 1);
  if (const Json* us = j.find("ulam_strategy"); us && !us->is_null()) {
    spec.ulam_strategy = parse_ulam_strategy(*us);
  }

  spec.rips_max_radius = json_double(j, "rips_max_radius", 0.0);
  spec.max_homology_dim = json_size(j, "max_homology_dim", 2);
  spec.max_rips_points = json_size(j, "max_rips_points", 36);
  spec.h1_dominance_ratio = json_double(j, "h1_dominance_ratio", 0.15);

  spec.conley_threshold = json_double(j, "conley_threshold", 0.0);
  spec.tl_level_k = json_size(j, "tl_level_k", 5);
  spec.wstar_coherence_gamma = json_double(j, "wstar_coherence_gamma", 0.0);
  spec.kms_beta = json_double(j, "kms_beta", 1.0);
  spec.tolerance = json_double(j, "tolerance", 1e-9);
  return spec;
}

inline Json classical_report_json(const ploke::topologize::ClassicalTopologicalReport& rep) {
  Json out = Json::object({
      {"raw_trajectory_length", rep.raw_trajectory_length},
      {"embedded_trajectory_length", rep.embedded_trajectory_length},
      {"embedded_dimension", rep.embedded_dimension},
      {"takens_applied", rep.takens_applied},
      {"rips_subsampled", rep.rips_subsampled},
      {"rips_landmark_count", rep.rips_landmark_count},
      {"point_cloud_diameter", rep.point_cloud_diameter},
      {"regime", ploke::topologize::regime_name(rep.regime)},
      {"has_rips", rep.has_rips},
      {"peak_betti", array3_json(rep.peak_betti)},
      {"dominant_h1_persistence", rep.dominant_h1_persistence},
      {"has_dominant_h1_loop", rep.has_dominant_h1_loop},
      {"has_ulam", rep.has_ulam},
      {"used_explicit_transition_matrix", rep.used_explicit_transition_matrix},
      {"has_conley_morse", rep.has_conley_morse},
      {"has_braid", rep.has_braid},
      {"has_temperley_lieb", rep.has_temperley_lieb},
      {"has_wstar", rep.has_wstar},
  });

  out.set("rips", rep.has_rips ? rips_json(rep.rips) : Json(nullptr));

  if (rep.has_ulam) {
    out.set("transition_matrix", real_matrix_json(rep.transition_matrix));
    if (!rep.used_explicit_transition_matrix) {
      out.set("ulam", Json::object({
          {"n_cells", rep.ulam.n_cells},
          {"grid_dim", rep.ulam.grid_dim},
          {"grid_bins_axis1", rep.ulam.grid_bins_axis1},
          {"grid_bins_axis2", rep.ulam.grid_bins_axis2},
          {"n_transitions_counted", rep.ulam.n_transitions_counted},
          {"occupation_weights", Json(rep.ulam.occupation_weights)},
          {"principal_variances", Json(rep.ulam.principal_variances)},
          {"row_stochastic_error", rep.ulam.row_stochastic_error},
      }));
    } else {
      out.set("ulam", Json(nullptr));
    }
  } else {
    out.set("transition_matrix", Json(nullptr));
    out.set("ulam", Json(nullptr));
  }

  out.set("conley_morse", rep.has_conley_morse ? conley_morse_json(rep.conley_morse) : Json(nullptr));
  out.set("braid", rep.has_braid ? braid_result_json(rep.braid) : Json(nullptr));
  out.set("temperley_lieb", rep.has_temperley_lieb ? tl_unitary_json(rep.temperley_lieb) : Json(nullptr));

  if (rep.has_wstar) {
    out.set("wstar", Json::object({
        {"dim", rep.wstar.lift.dim},
        {"gamma", rep.wstar.lift.gamma},
        {"beta", rep.wstar.beta},
        {"cptp_residual", rep.wstar.cptp_residual},
        {"classical_diagonal_fidelity", rep.wstar.classical_diagonal_fidelity},
        {"decoherence_rate", rep.wstar.lift.decoherence_rate},
        {"dim_center_complex", rep.wstar.dim_center_complex},
        {"noncommutativity_index", rep.wstar.noncommutativity_index},
        {"is_abelian", rep.wstar.is_abelian},
        {"stationary_entropy", rep.wstar.stationary_entropy},
        {"stationary_residual", rep.wstar.stationary_residual},
        {"von_neumann", von_neumann_json(rep.wstar.von_neumann)},
        {"has_kms", rep.wstar.has_kms},
        {"kms", rep.wstar.has_kms ? kms_json(rep.wstar.kms) : Json(nullptr)},
        {"loss_manifest", loss_manifest_json(rep.wstar.loss_manifest)},
    }));
  } else {
    out.set("wstar", Json(nullptr));
  }

  out.set("loss_manifest", loss_manifest_json(rep.loss_manifest));
  return out;
}

inline ploke::topologize::BandTorusInput parse_band_torus_input(const Json& j) {
  if (!j.is_object()) {
    throw std::invalid_argument("science::topological_dynamics: 'band_torus' must be a JSON object");
  }
  ploke::topologize::BandTorusInput bt;
  if (j.has("nk1") && j.has("nk2")) {
    bt.nk1 = json_size(j, "nk1", 0);
    bt.nk2 = json_size(j, "nk2", 0);
  } else if (j.has("nk")) {
    bt.nk1 = bt.nk2 = json_size(j, "nk", 0);
  } else {
    throw std::invalid_argument("science::topological_dynamics: band_torus requires (nk1, nk2) or nk");
  }
  bt.n_occupied_bands = json_size(j, "n_occupied_bands", 1);

  if (const Json* hams = j.find("hamiltonians"); hams && !hams->is_null()) {
    bt.hamiltonians = parse_operator_list(*hams, "band_torus.hamiltonians");
  }
  if (const Json* projs = j.find("projectors"); projs && !projs->is_null()) {
    bt.projectors = parse_operator_list(*projs, "band_torus.projectors");
  }
  if (const Json* frames = j.find("occupied_frames"); frames && !frames->is_null()) {
    if (!frames->is_array()) {
      throw std::invalid_argument("science::topological_dynamics: band_torus.occupied_frames must be an array");
    }
    bt.occupied_frames.reserve(frames->size());
    for (const auto& f : frames->as_array()) {
      if (!f.is_array()) {
        throw std::invalid_argument("science::topological_dynamics: each occupied_frame must be an array of states");
      }
      std::vector<std::vector<Complex>> frame;
      frame.reserve(f.size());
      for (const auto& st : f.as_array()) {
        frame.push_back(parse_complex_vec(st, "band_torus.occupied_frames"));
      }
      bt.occupied_frames.push_back(std::move(frame));
    }
  }
  return bt;
}

inline ploke::topologize::BottLatticeInput parse_bott_lattice_input(const Json& j) {
  if (!j.is_object()) {
    throw std::invalid_argument("science::topological_dynamics: 'bott_lattice' must be a JSON object");
  }
  ploke::topologize::BottLatticeInput bl;
  if (const Json* basis = j.find("occupied_basis"); basis && !basis->is_null()) {
    if (!basis->is_array()) {
      throw std::invalid_argument("science::topological_dynamics: bott_lattice.occupied_basis must be an array");
    }
    bl.occupied_basis.reserve(basis->size());
    for (const auto& st : basis->as_array()) {
      bl.occupied_basis.push_back(parse_complex_vec(st, "bott_lattice.occupied_basis"));
    }
  } else if (const Json* proj = j.find("occupied_projector"); proj && !proj->is_null()) {
    bl.occupied_projector = parse_operator(*proj, "bott_lattice.occupied_projector");
  } else {
    throw std::invalid_argument(
        "science::topological_dynamics: bott_lattice requires 'occupied_basis' or 'occupied_projector'");
  }
  bl.x_coords = parse_double_vec(j["x_coords"], "bott_lattice.x_coords");
  bl.y_coords = parse_double_vec(j["y_coords"], "bott_lattice.y_coords");
  bl.Lx = json_required_double(j, "Lx");
  bl.Ly = json_required_double(j, "Ly");
  return bl;
}

// ============================================================================
// Criticality & Multilayer Parsers and Serializers (ADR 0192)
// ============================================================================

inline int json_int(const Json& obj, const char* key, int fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return parse_exact_int(v->as_number(), key);
}

inline int json_required_int(const Json& obj, const char* key) {
  const Json* v = obj.find(key);
  if (!v) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: missing required integer '") + key + "'");
  }
  return parse_exact_int(v->as_number(), key);
}

inline std::vector<std::string> parse_string_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: expected string array for '") + field_name + "'");
  }
  std::vector<std::string> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    if (!el.is_string()) {
      throw std::invalid_argument(
          std::string("science::topological_dynamics: expected string element in '") + field_name + "'");
    }
    out.push_back(el.as_string());
  }
  return out;
}

inline std::vector<std::vector<std::vector<double>>> parse_double_tensor3(
    const Json& j,
    const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: expected 3D array for '") + field_name + "'");
  }
  std::vector<std::vector<std::vector<double>>> out;
  out.reserve(j.size());
  for (const auto& mat : j.as_array()) {
    out.push_back(parse_double_matrix(mat, field_name));
  }
  return out;
}

inline ploke::multilayer::MultilayerGraph parse_multilayer_graph(
    const Json& req,
    const char* op_name) {
  if (!req.has("layer_adj") || req["layer_adj"].is_null()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics::") + op_name + ": missing 'layer_adj'");
  }
  const int n_nodes = json_required_int(req, "n_nodes");
  if (n_nodes < 1) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics::") + op_name + ": 'n_nodes' must be >= 1");
  }
  auto layer_adj = parse_double_tensor3(req["layer_adj"], "layer_adj");
  if (layer_adj.empty()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics::") + op_name + ": 'layer_adj' must have >= 1 layer");
  }
  const std::size_t n = static_cast<std::size_t>(n_nodes);
  for (std::size_t a = 0; a < layer_adj.size(); ++a) {
    if (layer_adj[a].size() != n) {
      throw std::invalid_argument(
          std::string("science::topological_dynamics::") + op_name +
          ": each layer in 'layer_adj' must have n_nodes rows");
    }
    for (std::size_t i = 0; i < n; ++i) {
      if (layer_adj[a][i].size() != n) {
        throw std::invalid_argument(
            std::string("science::topological_dynamics::") + op_name +
            ": each row in 'layer_adj' must have length n_nodes");
      }
    }
  }
  const double coupling = json_double(req, "interlayer_coupling", 1.0);
  if (coupling < 0.0) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics::") + op_name +
        ": 'interlayer_coupling' must be >= 0");
  }

  ploke::multilayer::MultilayerGraph g;
  g.n_nodes = n_nodes;
  g.n_layers = static_cast<int>(layer_adj.size());
  if (const Json* ln = req.find("layer_names"); ln && !ln->is_null()) {
    g.layer_names = parse_string_vec(*ln, "layer_names");
  }
  g.layer_adj = std::move(layer_adj);
  g.interlayer_coupling = coupling;
  return g;
}

inline std::vector<ploke::multilayer::SpatialUnit> parse_spatial_units(
    const Json& j,
    const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::topological_dynamics: expected array for '") + field_name + "'");
  }
  std::vector<ploke::multilayer::SpatialUnit> out;
  out.reserve(j.size());
  for (const auto& item : j.as_array()) {
    if (!item.is_object()) {
      throw std::invalid_argument(
          std::string("science::topological_dynamics: each entry in '") + field_name +
          "' must be an object {lat_deg, lon_deg, value}");
    }
    ploke::multilayer::SpatialUnit u;
    u.lat_deg = json_required_double(item, "lat_deg");
    u.lon_deg = json_required_double(item, "lon_deg");
    u.value = json_required_double(item, "value");
    out.push_back(u);
  }
  return out;
}

inline Json vuong_json(const ploke::criticality::VuongResult& v) {
  return Json::object({
      {"R", v.R},
      {"p_value", v.p_value},
      {"preferred", v.preferred},
  });
}

inline Json tail_fit_json(const ploke::criticality::TailFitReport& r) {
  return Json::object({
      {"n_total", r.n_total},
      {"n_tail", r.n_tail},
      {"xmin", r.xmin},
      {"alpha", r.alpha},
      {"alpha_se", r.alpha_se},
      {"ks_stat", r.ks_stat},
      {"gof_p_value", r.gof_p_value},
      {"pl_ll", r.pl_ll},
      {"exp_lambda", r.exp_lambda},
      {"exp_ll", r.exp_ll},
      {"ln_mu", r.ln_mu},
      {"ln_sigma", r.ln_sigma},
      {"ln_ll", r.ln_ll},
      {"tpl_alpha", r.tpl_alpha},
      {"tpl_lambda", r.tpl_lambda},
      {"tpl_ll", r.tpl_ll},
      {"vuong_pl_vs_exp", vuong_json(r.vuong_pl_vs_exp)},
      {"vuong_pl_vs_ln", vuong_json(r.vuong_pl_vs_ln)},
      {"vuong_tpl_vs_ln", vuong_json(r.vuong_tpl_vs_ln)},
      {"vuong_tpl_vs_exp", vuong_json(r.vuong_tpl_vs_exp)},
      {"tpl_vs_pl_lr", r.tpl_vs_pl_lr},
      {"tpl_vs_pl_p", r.tpl_vs_pl_p},
      {"verdict", r.verdict},
  });
}

inline Json mr_branching_json(const ploke::criticality::MRBranchingReport& r) {
  return Json::object({
      {"m_mr", r.m_mr},
      {"tau_mr", r.tau_mr},
      {"chi_mr", r.chi_mr},
      {"intercept_b", r.intercept_b},
      {"r2_fit", r.r2_fit},
      {"m_naive_ar1", r.m_naive_ar1},
      {"n_samples", r.n_samples},
      {"lags_used", r.lags_used},
      {"ar1_kendall_bias", r.ar1_kendall_bias},
      {"true_recovery_rate_est", r.true_recovery_rate_est},
      {"biased_recovery_rate", r.biased_recovery_rate},
      {"safety_overstatement_ratio", r.safety_overstatement_ratio},
      {"regime_hint", r.regime_hint},
      {"lag_slopes", Json(r.lag_slopes)},
  });
}

inline Json counter_perturbation_json(
    const ploke::criticality::CounterPerturbationReport& r,
    bool return_series) {
  return Json::object({
      {"mean_abs_order", r.mean_abs_order},
      {"susceptibility_fd", r.susceptibility_fd},
      {"lock_in_fraction", r.lock_in_fraction},
      {"basin_escape_rate", r.basin_escape_rate},
      {"repertoire_entropy", r.repertoire_entropy},
      {"mr_branching_m", r.mr_branching_m},
      {"mr_chi", r.mr_chi},
      {"effective_participation", r.effective_participation},
      {"regime_classification", r.regime_classification},
      {"series_length", r.order_series.size()},
      {"order_series", return_series ? Json(r.order_series) : Json::array()},
  });
}

inline Json supra_laplacian_json(const ploke::multilayer::SupraLaplacianReport& r) {
  return Json::object({
      {"fiedler_lambda2", r.fiedler_lambda2},
      {"lambda_max", r.lambda_max},
      {"spectral_gap_ratio", r.spectral_gap_ratio},
      {"layer_participation_entropy", r.layer_participation_entropy},
      {"diffusion_susceptibility", r.diffusion_susceptibility},
      {"p_critical_est", r.p_critical_est},
      {"max_dlambda2_dp", r.max_dlambda2_dp},
      {"regime", r.regime},
      {"coupling_grid", Json(r.coupling_grid)},
      {"fiedler_curve", Json(r.fiedler_curve)},
      {"eigenvalues_low", Json(r.eigenvalues_low)},
  });
}

inline Json barrier_candidate_json(const ploke::multilayer::BarrierCandidate& b) {
  return Json::object({
      {"layer", b.layer},
      {"u", b.u},
      {"v", b.v},
      {"delta_gmcc", b.delta_gmcc},
      {"delta_inclusion_index", b.delta_inclusion_index},
  });
}

inline Json percolation_json(const ploke::multilayer::PercolationReport& r) {
  Json bridges = Json::array();
  for (const auto& b : r.top_bridges) {
    bridges.push(barrier_candidate_json(b));
  }
  return Json::object({
      {"gmcc_fraction", r.gmcc_fraction},
      {"mean_layer_gcc_fraction", r.mean_layer_gcc_fraction},
      {"percolation_susceptibility", r.percolation_susceptibility},
      {"critical_threshold_est", r.critical_threshold_est},
      {"n_mutually_connected_components", r.n_mutually_connected_components},
      {"inclusion_accessibility_index", r.inclusion_accessibility_index},
      {"threshold_grid", Json(r.threshold_grid)},
      {"gmcc_curve", Json(r.gmcc_curve)},
      {"susceptibility_curve", Json(r.susceptibility_curve)},
      {"top_bridges", std::move(bridges)},
  });
}

inline Json diversity_inclusion_json(const ploke::multilayer::DiversityInclusionReport& r) {
  return Json::object({
      {"hill_d0_richness", r.hill_d0_richness},
      {"hill_d1_shannon", r.hill_d1_shannon},
      {"hill_d2_simpson", r.hill_d2_simpson},
      {"rao_quadratic_entropy", r.rao_quadratic_entropy},
      {"cross_group_bridging_ratio", r.cross_group_bridging_ratio},
      {"exposure_index", r.exposure_index},
      {"isolation_index", r.isolation_index},
      {"mean_forman_ricci", r.mean_forman_ricci},
      {"min_forman_ricci", r.min_forman_ricci},
      {"negative_curvature_fraction", r.negative_curvature_fraction},
      {"inclusion_diversity_balance", r.inclusion_diversity_balance},
  });
}

inline Json spatial_gis_json(const ploke::multilayer::SpatialGISReport& r) {
  return Json::object({
      {"n_units", r.n_units},
      {"morans_i", r.morans_i},
      {"morans_i_expected", r.morans_i_expected},
      {"morans_i_variance", r.morans_i_variance},
      {"morans_i_z", r.morans_i_z},
      {"morans_i_p_two_sided", r.morans_i_p_two_sided},
      {"spatial_relational_divergence", r.spatial_relational_divergence},
      {"n_hotspots_p05", r.n_hotspots_p05},
      {"n_coldspots_p05", r.n_coldspots_p05},
      {"getis_ord_gi_star_z", Json(r.getis_ord_gi_star_z)},
      {"local_moran_i", Json(r.local_moran_i)},
  });
}

}  // namespace detail

// ============================================================================
// Main JSON Operation Dispatcher (18 operations)
// ============================================================================

inline Json answer(const Json& req) {
  if (!req.is_object()) {
    throw std::invalid_argument("science::topological_dynamics: request must be a JSON object");
  }
  const std::string op = req["op"].text("");

  // --------------------------------------------------------------------------
  // 1. opalg_diagnose
  // --------------------------------------------------------------------------
  if (op == "opalg_diagnose") {
    if (!req.has("rho") || req["rho"].is_null()) {
      throw std::invalid_argument("science::topological_dynamics::opalg_diagnose: missing 'rho'");
    }
    if (!req.has("H") || req["H"].is_null()) {
      throw std::invalid_argument("science::topological_dynamics::opalg_diagnose: missing 'H'");
    }
    const Op rho = detail::parse_operator(req["rho"], "rho");
    const Op H = detail::parse_operator(req["H"], "H");
    const double beta = detail::json_double(req, "beta", 1.0);
    const double t = detail::json_double(req, "t", 1.0);
    const double tol = detail::json_double(req, "tolerance", 1e-9);
    const double faithfulness_tol = detail::json_double(req, "faithfulness_tol", 1e-12);

    const bool has_jumps = req.has("jumps") && !req["jumps"].is_null();
    std::vector<Op> jumps;
    if (has_jumps) {
      jumps = detail::parse_operator_list(req["jumps"], "jumps");
    }

    std::vector<Op> generators;
    if (req.has("generators") && !req["generators"].is_null()) {
      generators = detail::parse_operator_list(req["generators"], "generators");
    } else {
      generators.push_back(H);
      for (const Op& J : jumps) generators.push_back(J);
    }

    std::vector<Op> observables;
    if (req.has("observables") && !req["observables"].is_null()) {
      observables = detail::parse_operator_list(req["observables"], "observables");
    } else {
      observables = detail::default_gns_observables(H);
    }

    // Validate Hamiltonian & state spectra and C*-identities.
    const auto h_eig = ploke::opalg::hermitian_eigen(H, tol);
    const double h_cstar_norm = ploke::opalg::cstar_norm(H);
    const double h_cstar_residual = ploke::opalg::cstar_identity_residual(H);
    const double rho_cstar_norm = ploke::opalg::cstar_norm(rho);
    const double rho_cstar_residual = ploke::opalg::cstar_identity_residual(rho);

    const double s_vn = ploke::opalg::von_neumann_entropy(rho, tol);
    const double pur = physis::quantum::purity(rho);
    const double coh = ploke::opalg::coherence_ratio(rho);
    const auto rho_eig = ploke::opalg::hermitian_eigen(ploke::opalg::hermitian_part(rho), tol);

    const auto gns = ploke::opalg::gns_representation(rho, observables, tol);
    const auto vn = ploke::opalg::von_neumann_structure(H.n, generators, tol);

    bool has_kms = false;
    ploke::opalg::TomitaTakesakiKms kms;
    double rel_entropy = 0.0;
    double gibbs_dist = 0.0;
    if (rho_eig.eigenvalues.front() > faithfulness_tol) {
      if (req.has("A") && !req["A"].is_null() && req.has("B") && !req["B"].is_null()) {
        const Op A = detail::parse_operator(req["A"], "A");
        const Op B = detail::parse_operator(req["B"], "B");
        kms = ploke::opalg::tomita_takesaki_kms(rho, H, beta, A, B, t, tol, faithfulness_tol);
      } else {
        kms = ploke::opalg::tomita_takesaki_kms(rho, H, beta, t, tol, faithfulness_tol);
      }
      has_kms = true;
      rel_entropy = kms.relative_entropy;
      gibbs_dist = kms.gibbs_distance;
    } else {
      const Op rho_beta = ploke::opalg::gibbs_state(H, beta, tol);
      rel_entropy = detail::exact_relative_entropy_to_gibbs(rho, rho_eig.eigenvalues, H, h_eig, beta);
      gibbs_dist = ploke::opalg::frobenius_norm(rho - rho_beta);
    }

    ploke::opalg::LindbladWStarDiagnostics lindblad;
    if (has_jumps) {
      lindblad = ploke::opalg::lindblad_wstar_diagnostics(H, jumps, rho, t, beta, tol);
    }

    phainein::rep::LossManifest composite;
    composite.representation_name = "opalg_diagnose";
    composite.algebraic_target =
        "Finite-dimensional C*/W* diagnostics (C*-norm, GNS, Von Neumann center, Tomita-Takesaki KMS" +
        std::string(has_jumps ? ", GKSL Lindblad semigroup" : "") + ")";
    composite.preserved = {
        "exact C*-algebra spectral norm ||A|| and C*-identity ||A*A|| = ||A||^2",
        "exact GNS cyclic Hilbert space H_omega and *-homomorphism expectation fidelity",
        "exact von Neumann commutant M', bicommutant M'', superselection center Z(M), and noncommutativity index",
        "exact von Neumann entropy S(rho) and relative entropy D(rho || rho_beta)",
    };
    if (has_kms) {
      composite.preserved.push_back(
          "exact Tomita-Takesaki modular flow sigma_t^omega and (beta, H)-KMS equilibrium residual");
    }
    if (has_jumps) {
      composite.preserved.push_back(
          "exact GKSL Lindblad relaxation spectral gap, stationary state, purity, and coherence ratio");
    }
    composite.lost = {
        "full operator entries compressed into spectral, center, modular, and equilibrium invariants",
    };
    if (!gns.is_faithful) {
      composite.lost.push_back(
          "Gelfand left-ideal kernel N_omega of dimension " + std::to_string(gns.kernel_dim) +
          " quotiented to zero");
    }
    composite.reversible = false;

    return Json::object({
        {"algebra_dim", H.n},
        {"cstar_norm", h_cstar_norm},
        {"cstar_identity_residual", h_cstar_residual},
        {"rho_cstar_norm", rho_cstar_norm},
        {"rho_cstar_identity_residual", rho_cstar_residual},
        {"hamiltonian_eigenvalues", Json(h_eig.eigenvalues)},
        {"hamiltonian_reconstruction_error", h_eig.reconstruction_error},
        {"hamiltonian_unitarity_error", h_eig.unitarity_error},
        {"von_neumann_entropy", s_vn},
        {"relative_entropy", rel_entropy},
        {"gibbs_distance", gibbs_dist},
        {"purity", pur},
        {"coherence_ratio", coh},
        {"gns", detail::gns_json(gns)},
        {"von_neumann", detail::von_neumann_json(vn)},
        {"has_kms", has_kms},
        {"kms", has_kms ? detail::kms_json(kms) : Json(nullptr)},
        {"has_lindblad", has_jumps},
        {"lindblad", has_jumps ? detail::lindblad_json(lindblad) : Json(nullptr)},
        {"loss_manifest", detail::loss_manifest_json(composite)},
    });
  }

  // --------------------------------------------------------------------------
  // 2. lift_markov_wstar
  // --------------------------------------------------------------------------
  if (op == "lift_markov_wstar") {
    const Json* p_json = req.find("P");
    if (!p_json) p_json = req.find("transition_matrix");
    if (!p_json || p_json->is_null()) {
      throw std::invalid_argument("science::topological_dynamics::lift_markov_wstar: missing 'P'");
    }
    const calx::linalg::Matrix P = detail::parse_square_matrix(*p_json, "P");
    const double gamma = detail::json_double(req, "gamma", 0.0);
    const double beta = detail::json_double(req, "beta", 1.0);
    const double tol = detail::json_double(req, "tolerance", 1e-10);
    if (beta <= 0.0) {
      throw std::invalid_argument("science::topological_dynamics::lift_markov_wstar: beta must be > 0");
    }

    ploke::opalg::MarkovWStarLift lift;
    if (req.has("H_mix") && !req["H_mix"].is_null()) {
      const Op H_mix = detail::parse_operator(req["H_mix"], "H_mix");
      lift = ploke::opalg::lift_markov_to_wstar(P, gamma, H_mix, tol);
    } else {
      lift = ploke::opalg::lift_markov_to_wstar(P, gamma, tol);
    }

    const std::size_t m = P.n;
    std::vector<Op> wstar_gens;
    wstar_gens.reserve(m + 2);
    Op D_center(m);
    for (std::size_t i = 0; i < m; ++i) {
      D_center(i, i) = Complex(m > 1 ? static_cast<double>(i) / static_cast<double>(m - 1) : 0.0, 0.0);
    }
    wstar_gens.push_back(D_center);
    if (gamma > 0.0) {
      wstar_gens.push_back(Complex(gamma, 0.0) * lift.mixing_hamiltonian);
    }
    for (std::size_t k = 0; k < m; ++k) {
      wstar_gens.push_back(lift.evolve_state(physis::quantum::basis_state(m, k)));
    }
    const auto vn = ploke::opalg::von_neumann_structure(m, wstar_gens, std::max(tol, 1e-9));

    const auto [rho_stat, stat_res] = detail::compute_markov_lift_stationary(P, lift);
    const auto stat_eig = ploke::opalg::hermitian_eigen(rho_stat, std::max(tol, 1e-7));
    double stat_entropy = 0.0;
    for (double lam : stat_eig.eigenvalues) {
      if (lam > 1e-15) stat_entropy -= lam * std::log(lam);
    }
    stat_entropy = std::max(0.0, stat_entropy);
    const double stat_purity = physis::quantum::purity(rho_stat);

    bool has_kms = false;
    ploke::opalg::TomitaTakesakiKms kms;
    if (stat_eig.eigenvalues.front() > 1e-12) {
      kms = ploke::opalg::tomita_takesaki_kms(
          rho_stat, lift.mixing_hamiltonian, beta, 1.0, std::max(tol, 1e-7), 1e-12);
      has_kms = true;
    }

    return Json::object({
        {"dim", lift.dim},
        {"gamma", lift.gamma},
        {"beta", beta},
        {"n_kraus", lift.kraus_operators.size()},
        {"cptp_residual", lift.cptp_residual},
        {"classical_diagonal_error", lift.classical_diagonal_error},
        {"classical_diagonal_fidelity", lift.classical_diagonal_fidelity},
        {"koopman_dual_error", lift.koopman_dual_error},
        {"coherence_generated", lift.coherence_generated},
        {"decoherence_rate", lift.decoherence_rate},
        {"classical_center_breaking", lift.classical_center_breaking},
        {"preserves_abelian_center", lift.preserves_abelian_center},
        {"dim_commutant_complex", vn.dim_commutant_complex},
        {"dim_bicommutant_complex", vn.dim_bicommutant_complex},
        {"dim_center_complex", vn.dim_center_complex},
        {"is_abelian", vn.is_abelian},
        {"is_factor", vn.is_factor},
        {"noncommutativity_index", vn.noncommutativity_index},
        {"stationary_entropy", stat_entropy},
        {"stationary_purity", stat_purity},
        {"stationary_residual", stat_res},
        {"von_neumann", detail::von_neumann_json(vn)},
        {"has_kms", has_kms},
        {"kms", has_kms ? detail::kms_json(kms) : Json(nullptr)},
        {"loss_manifest", detail::loss_manifest_json(lift.loss_manifest)},
    });
  }

  // --------------------------------------------------------------------------
  // 3. rips_persistence
  // --------------------------------------------------------------------------
  if (op == "rips_persistence") {
    const double req_max_radius = detail::json_double(req, "max_radius", 0.0);
    const std::size_t max_dim = detail::json_size(req, "max_dim", 2);
    const std::size_t embed_dim = detail::json_size(req, "embed_dim", 1);
    const std::size_t embed_delay = detail::json_size(req, "embed_delay", 1);

    calx::linalg::Matrix D;
    bool has_input = false;
    if (req.has("distance_matrix") && !req["distance_matrix"].is_null()) {
      D = detail::parse_square_matrix(req["distance_matrix"], "distance_matrix");
      has_input = true;
    } else if (req.has("points") && !req["points"].is_null()) {
      auto pts = detail::parse_double_matrix(req["points"], "points");
      if (embed_dim > 1) {
        pts = ploke::topalg::takens_embed(pts, embed_dim, embed_delay);
      }
      D = ploke::topalg::pairwise_distance_matrix(pts);
      has_input = true;
    } else if (req.has("series") && !req["series"].is_null()) {
      const Json& ser = req["series"];
      const std::size_t eff_embed_dim = req.has("embed_dim") ? embed_dim : 2;
      if (!ser.is_array()) {
        throw std::invalid_argument("science::topological_dynamics::rips_persistence: 'series' must be an array");
      }
      std::vector<std::vector<double>> cloud;
      if (ser.size() > 0 && ser[0].is_array()) {
        cloud = ploke::topalg::takens_embed(detail::parse_double_matrix(ser, "series"), eff_embed_dim, embed_delay);
      } else {
        cloud = ploke::topalg::takens_embed(detail::parse_double_vec(ser, "series"), eff_embed_dim, embed_delay);
      }
      D = ploke::topalg::pairwise_distance_matrix(cloud);
      has_input = true;
    }
    if (!has_input) {
      throw std::invalid_argument(
          "science::topological_dynamics::rips_persistence: provide 'points', 'series', or 'distance_matrix'");
    }

    const double eff_radius =
        (req_max_radius > 0.0) ? req_max_radius : ploke::topologize::auto_rips_max_radius(D, max_dim);
    const auto rips = ploke::topalg::rips_persistent_homology_from_distances(D, eff_radius, max_dim);
    Json out = detail::rips_json(rips);

    const bool has_cmp_pts = req.has("compare_points") && !req["compare_points"].is_null();
    const bool has_cmp_dist = req.has("compare_distance_matrix") && !req["compare_distance_matrix"].is_null();
    if (has_cmp_pts || has_cmp_dist) {
      calx::linalg::Matrix D2;
      if (has_cmp_dist) {
        D2 = detail::parse_square_matrix(req["compare_distance_matrix"], "compare_distance_matrix");
      } else {
        auto pts2 = detail::parse_double_matrix(req["compare_points"], "compare_points");
        if (embed_dim > 1) {
          pts2 = ploke::topalg::takens_embed(pts2, embed_dim, embed_delay);
        }
        D2 = ploke::topalg::pairwise_distance_matrix(pts2);
      }
      const double eff_radius2 =
          (req_max_radius > 0.0) ? req_max_radius : ploke::topologize::auto_rips_max_radius(D2, max_dim);
      const auto rips2 = ploke::topalg::rips_persistent_homology_from_distances(D2, eff_radius2, max_dim);

      out.set("has_comparison", true);
      out.set("bottleneck_h0", ploke::topalg::diagram_bottleneck(rips, rips2, 0));
      out.set("bottleneck_h1", ploke::topalg::diagram_bottleneck(rips, rips2, 1));
      out.set("bottleneck_h2", ploke::topalg::diagram_bottleneck(rips, rips2, 2));
      out.set("wasserstein1_h0", ploke::topalg::diagram_wasserstein_1(rips, rips2, 0));
      out.set("wasserstein1_h1", ploke::topalg::diagram_wasserstein_1(rips, rips2, 1));
      out.set("wasserstein1_h2", ploke::topalg::diagram_wasserstein_1(rips, rips2, 2));
      out.set("compare_betti_at_max_radius", detail::array3_json(rips2.betti_at_max_radius));
    } else {
      out.set("has_comparison", false);
    }

    return out;
  }

  // --------------------------------------------------------------------------
  // 4. conley_morse
  // --------------------------------------------------------------------------
  if (op == "conley_morse") {
    const Json* t_json = req.find("T");
    if (!t_json) t_json = req.find("transition_matrix");

    if (t_json && !t_json->is_null()) {
      const calx::linalg::Matrix T = detail::parse_square_matrix(*t_json, "T");
      const double threshold = detail::json_double(req, "threshold", 0.0);
      const auto cm = ploke::topalg::conley_morse_decomposition(T, threshold);
      return detail::conley_morse_json(cm);
    }

    if (const Json* adj_j = req.find("adjacency"); adj_j && !adj_j->is_null()) {
      if (!adj_j->is_array()) {
        throw std::invalid_argument("science::topological_dynamics::conley_morse: 'adjacency' must be an array");
      }
      const std::size_t n_cells = req.has("n_cells") ? detail::json_size(req, "n_cells", 0) : adj_j->size();
      std::vector<std::vector<std::size_t>> adj;
      adj.reserve(adj_j->size());
      for (const auto& row : adj_j->as_array()) {
        adj.push_back(detail::parse_size_vec(row, "adjacency"));
      }
      const auto cm = ploke::topalg::conley_morse_decomposition(n_cells, adj);
      return detail::conley_morse_json(cm);
    }

    if (const Json* edges_j = req.find("edges"); edges_j && !edges_j->is_null()) {
      if (!edges_j->is_array()) {
        throw std::invalid_argument("science::topological_dynamics::conley_morse: 'edges' must be an array");
      }
      std::vector<std::pair<std::size_t, std::size_t>> pairs;
      pairs.reserve(edges_j->size());
      std::size_t max_v = 0;
      for (const auto& ej : edges_j->as_array()) {
        std::size_t u = 0;
        std::size_t v = 0;
        if (ej.is_array() && ej.size() == 2) {
          u = detail::parse_exact_size(ej[0].as_number(), "edges[].u");
          v = detail::parse_exact_size(ej[1].as_number(), "edges[].v");
        } else if (ej.is_object()) {
          u = ej.has("from") ? detail::json_size(ej, "from", 0) : detail::json_size(ej, "u", 0);
          v = ej.has("to") ? detail::json_size(ej, "to", 0) : detail::json_size(ej, "v", 0);
        } else {
          throw std::invalid_argument(
              "science::topological_dynamics::conley_morse: each edge must be [u, v] or {from, to}");
        }
        pairs.emplace_back(u, v);
        max_v = std::max({max_v, u, v});
      }
      const std::size_t inferred_n = pairs.empty() ? 0 : (max_v + 1);
      const std::size_t n_cells = req.has("n_cells") ? detail::json_size(req, "n_cells", 0) : inferred_n;
      if (n_cells == 0) {
        throw std::invalid_argument("science::topological_dynamics::conley_morse: n_cells must be >= 1");
      }
      std::vector<std::vector<std::size_t>> adj(n_cells);
      for (const auto& [u, v] : pairs) {
        if (u >= n_cells || v >= n_cells) {
          throw std::invalid_argument("science::topological_dynamics::conley_morse: edge index >= n_cells");
        }
        adj[u].push_back(v);
      }
      const auto cm = ploke::topalg::conley_morse_decomposition(n_cells, adj);
      return detail::conley_morse_json(cm);
    }

    throw std::invalid_argument(
        "science::topological_dynamics::conley_morse: provide 'T' (or 'transition_matrix'), 'edges', or 'adjacency'");
  }

  // --------------------------------------------------------------------------
  // 5. analyze_braid
  // --------------------------------------------------------------------------
  if (op == "analyze_braid") {
    const std::size_t tl_level_k = detail::json_size(req, "tl_level_k", 5);
    const double tl_phi = detail::json_double(req, "tl_phi", std::numbers::pi / 5.0);
    const double ent_tol = detail::json_double(req, "entropy_tolerance", 1e-10);
    const std::size_t max_ent_steps = detail::json_size(req, "max_entropy_steps", 400);
    const std::size_t burau_grid = detail::json_size(req, "burau_grid", 180);

    ploke::topalg::DynamicalBraidResult braid_res;
    if (req.has("planar_strands") && !req["planar_strands"].is_null()) {
      const auto strands_raw = detail::parse_planar_strands(req["planar_strands"], "planar_strands");
      const bool time_major = detail::json_bool(req, "planar_strands_time_major", false);
      kinesis::braids::Samples samples;
      std::size_t n_strands = 0;
      std::size_t n_times = 0;

      if (time_major) {
        n_times = strands_raw.size();
        if (n_times < 2 || strands_raw[0].size() < 2) {
          throw std::invalid_argument(
              "science::topological_dynamics::analyze_braid: planar_strands (time-major) requires >= 2 times & >= 2 strands");
        }
        n_strands = strands_raw[0].size();
        samples.at.resize(n_times, std::vector<kinesis::braids::Point>(n_strands));
        for (std::size_t k = 0; k < n_times; ++k) {
          if (strands_raw[k].size() != n_strands) {
            throw std::invalid_argument("science::topological_dynamics::analyze_braid: non-uniform strand count");
          }
          for (std::size_t s = 0; s < n_strands; ++s) {
            samples.at[k][s] = {strands_raw[k][s].first, strands_raw[k][s].second};
          }
        }
      } else {
        n_strands = strands_raw.size();
        if (n_strands < 2 || strands_raw[0].size() < 2) {
          throw std::invalid_argument(
              "science::topological_dynamics::analyze_braid: planar_strands (strand-major) requires >= 2 strands & >= 2 times");
        }
        n_times = strands_raw[0].size();
        samples.at.resize(n_times, std::vector<kinesis::braids::Point>(n_strands));
        for (std::size_t s = 0; s < n_strands; ++s) {
          if (strands_raw[s].size() != n_times) {
            throw std::invalid_argument("science::topological_dynamics::analyze_braid: non-uniform time length across strands");
          }
          for (std::size_t k = 0; k < n_times; ++k) {
            samples.at[k][s] = {strands_raw[s][k].first, strands_raw[s][k].second};
          }
        }
      }

      if (req.has("times") && !req["times"].is_null()) {
        samples.times = detail::parse_double_vec(req["times"], "times");
        if (samples.times.size() != n_times) {
          throw std::invalid_argument("science::topological_dynamics::analyze_braid: 'times' length mismatch");
        }
      } else {
        samples.times.resize(n_times);
        for (std::size_t k = 0; k < n_times; ++k) {
          samples.times[k] = static_cast<double>(k) / static_cast<double>(n_times - 1);
        }
      }

      const auto assumptions =
          (req.has("assumptions") && !req["assumptions"].is_null())
              ? detail::parse_assumptions(req["assumptions"])
              : kinesis::braids::Assumptions{};

      if (!assumptions.speed.empty()) {
        braid_res = ploke::topalg::analyze_dynamical_braid(
            samples, assumptions, ent_tol, max_ent_steps, burau_grid);
      } else {
        const auto reading = kinesis::braids::read(samples, assumptions.angle);
        const double duration = samples.times.back() - samples.times.front();
        braid_res = ploke::topalg::analyze_dynamical_braid(
            reading.braid, duration, ent_tol, max_ent_steps, burau_grid);
      }
    } else if (req.has("n_strands") || req.has("strands")) {
      const auto b = detail::parse_braid(req, "braid");
      const double duration = detail::json_double(req, "duration", 1.0);
      braid_res = ploke::topalg::analyze_dynamical_braid(b, duration, ent_tol, max_ent_steps, burau_grid);
    } else {
      throw std::invalid_argument(
          "science::topological_dynamics::analyze_braid: provide 'planar_strands' or ('n_strands' + 'artin_word')");
    }

    Json out = detail::braid_result_json(braid_res);
    if (braid_res.strands >= 2 && braid_res.strands <= 6) {
      const auto tl_uq = ploke::topalg::temperley_lieb_braid_rep(braid_res.braid, tl_phi);
      const auto tl_un = ploke::topalg::temperley_lieb_unitary_path_rep(braid_res.braid, tl_level_k);
      out.set("has_temperley_lieb", true);
      out.set("tl_uq_sl2", detail::tl_uq_json(tl_uq));
      out.set("tl_unitary_path", detail::tl_unitary_json(tl_un));
    } else {
      out.set("has_temperley_lieb", false);
      out.set("tl_uq_sl2", Json(nullptr));
      out.set("tl_unitary_path", Json(nullptr));
    }
    return out;
  }

  // --------------------------------------------------------------------------
  // 6. chern_and_bott
  // --------------------------------------------------------------------------
  if (op == "chern_and_bott") {
    const double tol = detail::json_double(req, "tolerance", 1e-9);
    const bool has_qwz = req.has("qwz_mass");
    const bool has_custom_h = req.has("hamiltonians") && !req["hamiltonians"].is_null();
    const bool has_custom_p = req.has("projectors") && !req["projectors"].is_null();
    const bool has_custom_f = req.has("occupied_frames") && !req["occupied_frames"].is_null();

    bool has_chern = false;
    ploke::topalg::ChernNumberResult chern_res;
    double min_band_gap = 0.0;

    if (has_qwz) {
      const double mass_m = detail::json_required_double(req, "qwz_mass");
      const std::size_t nk = detail::json_size(req, "nk", 16);
      const auto model = ploke::topalg::qwz_chern_model(nk, mass_m);
      min_band_gap = model.min_band_gap;
      chern_res = ploke::topalg::discrete_chern_number(nk, nk, model.lower_band_states);
      has_chern = true;
    } else if (has_custom_h || has_custom_p || has_custom_f) {
      const std::size_t nk1 = req.has("nk1") ? detail::json_size(req, "nk1", 0) : detail::json_size(req, "nk", 0);
      const std::size_t nk2 = req.has("nk2") ? detail::json_size(req, "nk2", 0) : nk1;
      if (nk1 < 2 || nk2 < 2) {
        throw std::invalid_argument("science::topological_dynamics::chern_and_bott: nk1 and nk2 must be >= 2");
      }
      if (has_custom_h) {
        const auto hams = detail::parse_operator_list(req["hamiltonians"], "hamiltonians");
        if (hams.size() != nk1 * nk2) {
          throw std::invalid_argument("science::topological_dynamics::chern_and_bott: hamiltonians size != nk1 * nk2");
        }
        const std::size_t band_dim = hams[0].n;
        const std::size_t n_occ = detail::json_size(req, "n_occupied_bands", 1);
        if (n_occ == 0 || n_occ >= band_dim) {
          throw std::invalid_argument(
              "science::topological_dynamics::chern_and_bott: n_occupied_bands must lie in [1, band_dim - 1]");
        }
        std::vector<std::vector<std::vector<Complex>>> frames;
        frames.reserve(hams.size());
        double gap = std::numeric_limits<double>::infinity();
        for (const Op& Hk : hams) {
          if (Hk.n != band_dim) {
            throw std::invalid_argument("science::topological_dynamics::chern_and_bott: non-uniform Bloch Hamiltonian dim");
          }
          const auto eig = ploke::opalg::hermitian_eigen(Hk, tol);
          gap = std::min(gap, eig.eigenvalues[n_occ] - eig.eigenvalues[n_occ - 1]);
          std::vector<std::vector<Complex>> frame(n_occ, std::vector<Complex>(band_dim));
          for (std::size_t b = 0; b < n_occ; ++b) {
            for (std::size_t r = 0; r < band_dim; ++r) frame[b][r] = eig.eigenvectors(r, b);
          }
          frames.push_back(std::move(frame));
        }
        min_band_gap = std::isfinite(gap) ? gap : 0.0;
        chern_res = ploke::topalg::discrete_chern_number_multiband(nk1, nk2, frames);
        has_chern = true;
      } else if (has_custom_p) {
        const auto projs = detail::parse_operator_list(req["projectors"], "projectors");
        chern_res = ploke::topalg::discrete_chern_number_from_projectors(nk1, nk2, projs);
        has_chern = true;
      } else {
        auto bt = detail::parse_band_torus_input(req);
        chern_res = ploke::topalg::discrete_chern_number_multiband(bt.nk1, bt.nk2, bt.occupied_frames);
        has_chern = true;
      }
    }

    bool has_bott = false;
    ploke::topalg::BottIndexResult bott_res;
    double bott_spectral_gap = 0.0;
    std::size_t bott_lx = 0;
    std::size_t bott_ly = 0;
    double disorder_strength = detail::json_double(req, "disorder_strength", 0.0);
    const std::uint64_t seed = detail::json_u64(req, "seed", 42);

    if (req.has("bott_lattice") && !req["bott_lattice"].is_null()) {
      const auto bl = detail::parse_bott_lattice_input(req["bott_lattice"]);
      if (!bl.occupied_basis.empty()) {
        bott_res = ploke::topalg::bott_index_from_basis(bl.occupied_basis, bl.x_coords, bl.y_coords, bl.Lx, bl.Ly);
      } else {
        bott_res = ploke::topalg::bott_index(bl.occupied_projector, bl.x_coords, bl.y_coords, bl.Lx, bl.Ly);
      }
      has_bott = true;
    } else if (has_qwz && (req.has("real_space_size") || req.has("lx") || req.has("ly"))) {
      const double mass_m = detail::json_required_double(req, "qwz_mass");
      const std::size_t default_l = req.has("real_space_size") ? detail::json_size(req, "real_space_size", 0) : 0;
      bott_lx = req.has("lx") ? detail::json_size(req, "lx", default_l) : default_l;
      bott_ly = req.has("ly") ? detail::json_size(req, "ly", bott_lx) : bott_lx;
      if (bott_lx > 0 || bott_ly > 0) {
        std::vector<double> site_disorder;
        if (req.has("site_disorder") && !req["site_disorder"].is_null()) {
          site_disorder = detail::parse_double_vec(req["site_disorder"], "site_disorder");
        } else {
          site_disorder = detail::make_site_disorder(bott_lx * bott_ly, disorder_strength, seed);
        }
        const auto rs = ploke::topalg::qwz_real_space_model(bott_lx, bott_ly, mass_m, site_disorder);
        bott_spectral_gap = rs.spectral_gap;
        bott_res = ploke::topalg::bott_index_from_basis(
            rs.occupied_basis, rs.x_coords, rs.y_coords, static_cast<double>(bott_lx), static_cast<double>(bott_ly));
        has_bott = true;
      }
    }

    if (!has_chern && !has_bott) {
      throw std::invalid_argument(
          "science::topological_dynamics::chern_and_bott: provide 'qwz_mass', 'hamiltonians', 'projectors', or 'bott_lattice'");
    }

    Json out = Json::object({
        {"has_chern", has_chern},
        {"has_bott", has_bott},
    });
    if (has_chern) {
      out.set("nk1", chern_res.nk1);
      out.set("nk2", chern_res.nk2);
      out.set("n_occupied_bands", chern_res.n_occupied_bands);
      out.set("min_band_gap", min_band_gap);
      out.set("chern_raw", chern_res.chern_raw);
      out.set("chern_integer", chern_res.chern_integer);
      out.set("quantization_error", chern_res.quantization_error);
      out.set("min_link_overlap", chern_res.min_link_overlap);
      out.set("chern", detail::chern_json(chern_res, min_band_gap));
    } else {
      out.set("chern", Json(nullptr));
    }

    if (has_bott) {
      Json bt_obj = detail::bott_json(bott_res);
      bt_obj.set("lx", bott_lx);
      bt_obj.set("ly", bott_ly);
      bt_obj.set("disorder_strength", disorder_strength);
      bt_obj.set("seed", static_cast<double>(seed));
      bt_obj.set("spectral_gap", bott_spectral_gap);
      out.set("bott_raw", bott_res.bott_raw);
      out.set("bott_integer", bott_res.bott_integer);
      out.set("bott_quantization_error", bott_res.quantization_error);
      out.set("commutator_norm", bott_res.commutator_norm);
      out.set("bott_gap_open", bott_res.gap_open);
      out.set("bott_spectral_gap", bott_spectral_gap);
      out.set("bott_min_eigenvalue_modulus", bott_res.min_eigenvalue_modulus);
      out.set("bott", std::move(bt_obj));
    } else {
      out.set("bott", Json(nullptr));
    }

    if (has_chern && has_bott) {
      phainein::rep::LossManifest lm;
      lm.representation_name = "chern_and_bott";
      lm.algebraic_target =
          "Momentum-space FHS first Chern number C_1 in Z paired with real-space Loring-Hastings Bott index in Z";
      lm.preserved = chern_res.loss_manifest.preserved;
      for (const auto& s : bott_res.loss_manifest.preserved) lm.preserved.push_back(s);
      lm.lost = chern_res.loss_manifest.lost;
      for (const auto& s : bott_res.loss_manifest.lost) lm.lost.push_back(s);
      lm.reversible = false;
      out.set("loss_manifest", detail::loss_manifest_json(lm));
    } else if (has_chern) {
      out.set("loss_manifest", detail::loss_manifest_json(chern_res.loss_manifest));
    } else {
      out.set("loss_manifest", detail::loss_manifest_json(bott_res.loss_manifest));
    }
    return out;
  }

  // --------------------------------------------------------------------------
  // 7. topologicalize_classical
  // --------------------------------------------------------------------------
  if (op == "topologicalize_classical") {
    const auto spec = detail::parse_classical_spec(req);
    const auto rep = ploke::topologize::topologicalize_classical_dynamics(spec);
    return detail::classical_report_json(rep);
  }

  // --------------------------------------------------------------------------
  // 8. topologicalize_quantum
  // --------------------------------------------------------------------------
  if (op == "topologicalize_quantum") {
    if (!req.has("H") || req["H"].is_null()) {
      throw std::invalid_argument("science::topological_dynamics::topologicalize_quantum: missing 'H'");
    }
    if (!req.has("rho0") || req["rho0"].is_null()) {
      throw std::invalid_argument("science::topological_dynamics::topologicalize_quantum: missing 'rho0'");
    }

    ploke::topologize::QuantumDynamicsSpec spec;
    spec.H = detail::parse_operator(req["H"], "H");
    spec.rho0 = detail::parse_operator(req["rho0"], "rho0");
    if (req.has("jumps") && !req["jumps"].is_null()) {
      spec.jumps = detail::parse_operator_list(req["jumps"], "jumps");
    }
    spec.duration = detail::json_double(req, "duration", 1.0);
    spec.n_steps = detail::json_size(req, "n_steps", 24);
    spec.beta = detail::json_double(req, "beta", 1.0);

    if (req.has("gns_observables") && !req["gns_observables"].is_null()) {
      spec.gns_observables = detail::parse_operator_list(req["gns_observables"], "gns_observables");
    }

    spec.rips_max_radius = detail::json_double(req, "rips_max_radius", 0.0);
    spec.max_homology_dim = detail::json_size(req, "max_homology_dim", 2);
    spec.max_rips_points = detail::json_size(req, "max_rips_points", 36);
    spec.h1_dominance_ratio = detail::json_double(req, "h1_dominance_ratio", 0.15);

    if (req.has("band_torus") && !req["band_torus"].is_null()) {
      spec.band_torus = detail::parse_band_torus_input(req["band_torus"]);
    }
    if (req.has("qwz_mass")) {
      spec.qwz_mass = detail::json_required_double(req, "qwz_mass");
      if (req.has("nk")) {
        spec.qwz_nk = detail::json_size(req, "nk", 16);
      } else if (req.has("qwz_nk")) {
        spec.qwz_nk = detail::json_size(req, "qwz_nk", 16);
      }
    }

    if (req.has("bott_lattice") && !req["bott_lattice"].is_null()) {
      spec.bott_lattice = detail::parse_bott_lattice_input(req["bott_lattice"]);
    } else if (spec.qwz_mass.has_value() && (req.has("real_space_size") || req.has("disorder_strength"))) {
      const std::size_t L = req.has("real_space_size") ? detail::json_size(req, "real_space_size", 6) : 6;
      const double disorder_strength = detail::json_double(req, "disorder_strength", 0.0);
      const std::uint64_t seed = detail::json_u64(req, "seed", 42);
      if (L > 0) {
        const auto site_disorder = detail::make_site_disorder(L * L, disorder_strength, seed);
        const auto rs = ploke::topalg::qwz_real_space_model(L, L, *spec.qwz_mass, site_disorder);
        ploke::topologize::BottLatticeInput bl;
        bl.occupied_basis = rs.occupied_basis;
        bl.x_coords = rs.x_coords;
        bl.y_coords = rs.y_coords;
        bl.Lx = static_cast<double>(L);
        bl.Ly = static_cast<double>(L);
        spec.bott_lattice = std::move(bl);
      }
    }

    if (req.has("pure_state_loop") && !req["pure_state_loop"].is_null()) {
      if (!req["pure_state_loop"].is_array()) {
        throw std::invalid_argument("science::topological_dynamics::topologicalize_quantum: 'pure_state_loop' must be array");
      }
      for (const auto& st : req["pure_state_loop"].as_array()) {
        spec.pure_state_loop.push_back(detail::parse_complex_vec(st, "pure_state_loop"));
      }
    }

    if (req.has("exchange_braid") && !req["exchange_braid"].is_null()) {
      spec.exchange_braid = detail::parse_braid(req["exchange_braid"], "exchange_braid");
    }
    spec.tl_level_k = detail::json_size(req, "tl_level_k", 5);
    spec.tolerance = detail::json_double(req, "tolerance", 1e-9);
    spec.faithfulness_tol = detail::json_double(req, "faithfulness_tol", 1e-12);

    const auto rep = ploke::topologize::topologicalize_quantum_dynamics(spec);
    return Json::object({
        {"hilbert_dim", rep.hilbert_dim},
        {"regime", ploke::topologize::regime_name(rep.regime)},
        {"times", Json(rep.times)},
        {"purity_trajectory", Json(rep.purity_trajectory)},
        {"coherence_trajectory", Json(rep.coherence_trajectory)},
        {"entropy_trajectory", Json(rep.entropy_trajectory)},
        {"min_purity", rep.min_purity},
        {"max_purity", rep.max_purity},
        {"orbit_diameter", rep.orbit_diameter},
        {"orbit_trace_length", rep.orbit_trace_length},
        {"rips_subsampled", rep.rips_subsampled},
        {"rips_landmark_count", rep.rips_landmark_count},
        {"trace_rips", detail::rips_json(rep.trace_rips)},
        {"peak_betti", detail::array3_json(rep.peak_betti)},
        {"dominant_h1_persistence", rep.dominant_h1_persistence},
        {"has_dominant_h1_loop", rep.has_dominant_h1_loop},
        {"von_neumann", detail::von_neumann_json(rep.von_neumann)},
        {"lindblad", detail::lindblad_json(rep.lindblad)},
        {"has_gns", rep.has_gns},
        {"gns", rep.has_gns ? detail::gns_json(rep.gns) : Json(nullptr)},
        {"has_kms", rep.has_kms},
        {"kms", rep.has_kms ? detail::kms_json(rep.kms) : Json(nullptr)},
        {"has_chern", rep.has_chern},
        {"chern", rep.has_chern ? detail::chern_json(rep.chern, rep.band_min_gap) : Json(nullptr)},
        {"band_min_gap", rep.band_min_gap},
        {"has_bott", rep.has_bott},
        {"bott", rep.has_bott ? detail::bott_json(rep.bott) : Json(nullptr)},
        {"has_berry_phase", rep.has_berry_phase},
        {"berry_phase", rep.has_berry_phase ? detail::berry_json(rep.berry_phase) : Json(nullptr)},
        {"has_exchange_braid", rep.has_exchange_braid},
        {"exchange_braid", rep.has_exchange_braid ? detail::braid_result_json(rep.exchange_braid) : Json(nullptr)},
        {"has_temperley_lieb", rep.has_temperley_lieb},
        {"temperley_lieb", rep.has_temperley_lieb ? detail::tl_unitary_json(rep.temperley_lieb) : Json(nullptr)},
        {"loss_manifest", detail::loss_manifest_json(rep.loss_manifest)},
    });
  }

  // --------------------------------------------------------------------------
  // 9. verify_invariance
  // --------------------------------------------------------------------------
  if (op == "verify_invariance") {
    if (!req.has("system_a") || !req["system_a"].is_object()) {
      throw std::invalid_argument("science::topological_dynamics::verify_invariance: missing 'system_a' object");
    }
    if (!req.has("system_b") || !req["system_b"].is_object()) {
      throw std::invalid_argument("science::topological_dynamics::verify_invariance: missing 'system_b' object");
    }

    const auto spec_a = detail::parse_classical_spec(req["system_a"]);
    const auto spec_b = detail::parse_classical_spec(req["system_b"]);

    ploke::topologize::InvarianceTolerances tol;
    const Json& tol_src = (req.has("tolerances") && req["tolerances"].is_object()) ? req["tolerances"] : req;
    tol.braid_entropy_tol = detail::json_double(tol_src, "braid_entropy_tol", tol.braid_entropy_tol);
    tol.max_normalized_h1_bottleneck =
        detail::json_double(tol_src, "max_normalized_h1_bottleneck", tol.max_normalized_h1_bottleneck);

    const auto rep_a = ploke::topologize::topologicalize_classical_dynamics(spec_a);
    const auto rep_b = ploke::topologize::topologicalize_classical_dynamics(spec_b);
    const auto cmp = ploke::topologize::verify_topological_invariance(rep_a, rep_b, tol);

    auto brief = [](const ploke::topologize::ClassicalTopologicalReport& r) {
      Json o = Json::object({
          {"regime", ploke::topologize::regime_name(r.regime)},
          {"point_cloud_diameter", r.point_cloud_diameter},
          {"peak_betti", detail::array3_json(r.peak_betti)},
          {"dominant_h1_persistence", r.dominant_h1_persistence},
          {"has_dominant_h1_loop", r.has_dominant_h1_loop},
      });
      if (r.has_rips) o.set("betti_at_max_radius", detail::array3_json(r.rips.betti_at_max_radius));
      if (r.has_conley_morse) {
        o.set("n_attractors", r.conley_morse.n_attractors);
        o.set("n_isolated", r.conley_morse.n_isolated);
        o.set("morse_set_count", r.conley_morse.morse_sets.size());
      }
      if (r.has_braid) {
        o.set("dynnikov_entropy", r.braid.dynnikov_entropy);
        o.set("reduced_word", Json(r.braid.reduced_word));
      }
      if (r.has_wstar) {
        o.set("is_abelian", r.wstar.is_abelian);
        o.set("dim_center_complex", r.wstar.dim_center_complex);
      }
      return o;
    };

    return Json::object({
        {"topologically_equivalent", cmp.topologically_equivalent},
        {"regime_a", ploke::topologize::regime_name(rep_a.regime)},
        {"regime_b", ploke::topologize::regime_name(rep_b.regime)},
        {"regime_match", cmp.regime_match},
        {"compared_rips", cmp.compared_rips},
        {"h0_bottleneck", cmp.h0_bottleneck},
        {"h0_wasserstein_1", cmp.h0_wasserstein_1},
        {"h1_bottleneck", cmp.h1_bottleneck},
        {"h1_wasserstein_1", cmp.h1_wasserstein_1},
        {"normalized_h0_bottleneck", cmp.normalized_h0_bottleneck},
        {"normalized_h1_bottleneck", cmp.normalized_h1_bottleneck},
        {"normalized_h1_wasserstein_1", cmp.normalized_h1_wasserstein_1},
        {"betti_at_max_radius_match", cmp.betti_at_max_radius_match},
        {"peak_betti_match", cmp.peak_betti_match},
        {"peak_betti_h1_match", cmp.peak_betti_h1_match},
        {"dominant_h1_loop_match", cmp.dominant_h1_loop_match},
        {"compared_conley_morse", cmp.compared_conley_morse},
        {"conley_attractor_count_match", cmp.conley_attractor_count_match},
        {"conley_morse_count_match", cmp.conley_morse_count_match},
        {"compared_braid", cmp.compared_braid},
        {"braid_entropy_diff", cmp.braid_entropy_diff},
        {"braid_entropy_match", cmp.braid_entropy_match},
        {"braid_isotopy_match", cmp.braid_isotopy_match},
        {"compared_wstar", cmp.compared_wstar},
        {"wstar_abelian_match", cmp.wstar_abelian_match},
        {"summary_a", brief(rep_a)},
        {"summary_b", brief(rep_b)},
        {"loss_manifests", Json::object({
            {"system_a", detail::loss_manifest_json(rep_a.loss_manifest)},
            {"system_b", detail::loss_manifest_json(rep_b.loss_manifest)},
        })},
    });
  }

  // --------------------------------------------------------------------------
  // 10. triangulate_classical
  // --------------------------------------------------------------------------
  if (op == "triangulate_classical") {
    if (!req.has("points") || req["points"].is_null()) {
      throw std::invalid_argument("science::topological_dynamics::triangulate_classical: missing 'points'");
    }
    ploke::triangulate::ClassicalTriangulationSpec spec;
    spec.points = detail::parse_points_2d(req["points"], "points");
    if (req.has("velocities") && !req["velocities"].is_null()) {
      spec.velocities = detail::parse_points_2d(req["velocities"], "velocities");
    }
    spec.ordered_trajectory = detail::json_bool(req, "ordered_trajectory", false);
    spec.alpha_radius = detail::json_double(req, "alpha_radius", 0.0);
    spec.disable_alpha_pruning = detail::json_bool(req, "disable_alpha_pruning", false);
    spec.phase_scale = detail::json_double(req, "phase_scale", 1.0);
    spec.gauge_beta = detail::json_double(req, "gauge_beta", 1.0);
    spec.hodge_tolerance = detail::json_double(req, "hodge_tolerance", 1e-9);
    spec.name = req["name"].text("classical_dynamics");

    const auto rep = ploke::triangulate::triangulate_classical_dynamics(spec);
    Json mesh = detail::delaunay_mesh_json(rep.mesh);
    mesh.set("effective_alpha_radius", rep.effective_alpha_radius);
    mesh.set("median_nearest_neighbor_dist", rep.median_nearest_neighbor_dist);

    return Json::object({
        {"complex", detail::complex_summary_json(rep.complex, rep.diagnostics)},
        {"mesh", std::move(mesh)},
        {"forman_morse", detail::forman_morse_json(rep.morse)},
        {"hodge", detail::hodge_summary_json(rep.hodge)},
        {"gauge", detail::gauge_summary_json(rep.gauge)},
        {"flow_cochain", Json(rep.flow_cochain)},
        {"face_divergences", Json(rep.face_divergences)},
        {"face_vorticities", Json(rep.face_vorticities)},
        {"contracting_faces", rep.contracting_faces},
        {"coupling_faces", rep.coupling_faces},
        {"loss_manifest", detail::loss_manifest_json(rep.loss_manifest)},
    });
  }

  // --------------------------------------------------------------------------
  // 11. triangulate_quantum
  // --------------------------------------------------------------------------
  if (op == "triangulate_quantum") {
    const std::string mode = detail::lower_copy(req["mode"].text("qwz_torus"));
    const double gauge_beta = detail::json_double(req, "gauge_beta", 1.0);
    const double hodge_tol = detail::json_double(req, "hodge_tolerance", 1e-9);

    if (mode == "qwz_torus" || mode == "band_torus") {
      ploke::triangulate::QuantumTriangulationReport rep;
      bool random_gauge_applied = false;
      std::uint64_t gauge_seed = 0;

      if (mode == "qwz_torus") {
        const std::size_t nk = detail::json_size(req, "nk", 8);
        const double mass_m = req.has("mass_m")
                                  ? detail::json_required_double(req, "mass_m")
                                  : detail::json_required_double(req, "qwz_mass");
        if (req.has("random_gauge_seed") && !req["random_gauge_seed"].is_null()) {
          gauge_seed = detail::json_u64(req, "random_gauge_seed", 0);
          random_gauge_applied = true;
          auto model = ploke::topalg::qwz_chern_model(nk, mass_m);
          std::mt19937_64 rng(gauge_seed);
          std::uniform_real_distribution<double> angle_dist(-std::numbers::pi, std::numbers::pi);
          for (auto& psi : model.lower_band_states) {
            const Complex phase = std::polar(1.0, angle_dist(rng));
            for (Complex& c : psi) c *= phase;
          }
          rep = ploke::triangulate::triangulate_quantum_band_torus(
              nk, nk, model.lower_band_states, gauge_beta, hodge_tol);
        } else {
          rep = ploke::triangulate::triangulate_qwz_torus(nk, mass_m, gauge_beta, hodge_tol);
        }
      } else {
        const std::size_t nk1 = req.has("nk1") ? detail::json_size(req, "nk1", 0) : detail::json_size(req, "nk", 0);
        const std::size_t nk2 = req.has("nk2") ? detail::json_size(req, "nk2", 0) : nk1;
        if (!req.has("states_grid") || !req["states_grid"].is_array()) {
          throw std::invalid_argument(
              "science::topological_dynamics::triangulate_quantum(band_torus): missing 'states_grid' array");
        }
        std::vector<std::vector<Complex>> states;
        states.reserve(req["states_grid"].size());
        for (const auto& st : req["states_grid"].as_array()) {
          states.push_back(detail::parse_complex_vec(st, "states_grid"));
        }
        if (req.has("random_gauge_seed") && !req["random_gauge_seed"].is_null()) {
          gauge_seed = detail::json_u64(req, "random_gauge_seed", 0);
          random_gauge_applied = true;
          std::mt19937_64 rng(gauge_seed);
          std::uniform_real_distribution<double> angle_dist(-std::numbers::pi, std::numbers::pi);
          for (auto& psi : states) {
            const Complex phase = std::polar(1.0, angle_dist(rng));
            for (Complex& c : psi) c *= phase;
          }
        }
        rep = ploke::triangulate::triangulate_quantum_band_torus(nk1, nk2, states, gauge_beta, hodge_tol);
      }

      return Json::object({
          {"mode", mode},
          {"nk1", rep.nk1},
          {"nk2", rep.nk2},
          {"random_gauge_applied", random_gauge_applied},
          {"complex", detail::complex_summary_json(rep.complex, rep.diagnostics)},
          {"forman_morse", detail::forman_morse_json(rep.morse)},
          {"chern_raw", rep.triangulated_chern_raw},
          {"chern_integer", rep.triangulated_chern_integer},
          {"quantization_error", rep.chern_quantization_error},
          {"total_berry_flux", rep.total_berry_flux},
          {"total_geometric_phase", rep.total_geometric_phase},
          {"min_link_overlap", rep.min_link_overlap},
          {"triangle_holonomies", Json(rep.triangle_holonomies)},
          {"triangle_berry_curvatures", Json(rep.triangle_berry_curvatures)},
          {"wilson_action", rep.gauge.wilson_action},
          {"gauge_invariance_error", rep.gauge.gauge_invariance_error},
          {"gauge", detail::gauge_summary_json(rep.gauge)},
          {"hodge", detail::hodge_summary_json(rep.hodge)},
          {"loss_manifest", detail::loss_manifest_json(rep.loss_manifest)},
      });
    }

    if (mode == "state_cloud") {
      const double alpha_radius = detail::json_double(req, "alpha_radius", 0.0);
      std::vector<Op> rhos;

      if (req.has("density_matrices") && !req["density_matrices"].is_null()) {
        rhos = detail::parse_operator_list(req["density_matrices"], "density_matrices");
      } else if (req.has("H") && !req["H"].is_null() && req.has("rho0") && !req["rho0"].is_null()) {
        const Op H = detail::parse_operator(req["H"], "H");
        const Op rho0 = detail::parse_operator(req["rho0"], "rho0");
        std::vector<Op> jumps;
        if (req.has("jumps") && !req["jumps"].is_null()) {
          jumps = detail::parse_operator_list(req["jumps"], "jumps");
        }
        const double duration = detail::json_double(req, "duration", 2.0);
        const std::size_t n_steps = detail::json_size(req, "n_steps", 16);
        if (duration < 0.0) {
          throw std::invalid_argument(
              "science::topological_dynamics::triangulate_quantum(state_cloud): duration must be >= 0");
        }
        const double tol = detail::json_double(req, "tolerance", 1e-8);
        if (!ploke::opalg::is_hermitian(H, tol)) {
          throw std::invalid_argument(
              "science::topological_dynamics::triangulate_quantum(state_cloud): H must be Hermitian");
        }
        if (rho0.n != H.n) {
          throw std::invalid_argument(
              "science::topological_dynamics::triangulate_quantum(state_cloud): rho0 dimension must match H");
        }
        for (const Op& J : jumps) {
          if (J.n != H.n) {
            throw std::invalid_argument(
                "science::topological_dynamics::triangulate_quantum(state_cloud): jump dimension must match H");
          }
        }
        Op cur = ploke::opalg::hermitian_part(rho0);
        (void)ploke::opalg::von_neumann_entropy(cur, tol);

        const auto L = physis::quantum::lindbladian(H, jumps);
        rhos.reserve(n_steps + 1);
        rhos.push_back(cur);
        if (duration > 0.0 && n_steps > 0) {
          const double dt = duration / static_cast<double>(n_steps);
          const calx::linalg::Matrix P_step = physis::quantum::propagator(L, dt);
          for (std::size_t step = 1; step <= n_steps; ++step) {
            cur = ploke::opalg::hermitian_part(physis::quantum::stepped(P_step, cur));
            const double tr = physis::quantum::trace(cur).real();
            if (tr > 0.0 && std::fabs(tr - 1.0) > 1e-13) {
              cur = Complex(1.0 / tr, 0.0) * cur;
            }
            rhos.push_back(cur);
          }
        }
      } else {
        throw std::invalid_argument(
            "science::topological_dynamics::triangulate_quantum(state_cloud): provide 'density_matrices' or ('H' + 'rho0')");
      }

      const auto rep = ploke::triangulate::triangulate_quantum_state_cloud(
          rhos, alpha_radius, gauge_beta, hodge_tol);

      Json mds = Json::array();
      for (const auto& p : rep.mds_points_2d) mds.push(Json::array({Json(p[0]), Json(p[1])}));

      return Json::object({
          {"mode", "state_cloud"},
          {"n_input_states", rhos.size()},
          {"complex", detail::complex_summary_json(rep.complex, rep.diagnostics)},
          {"mesh", detail::delaunay_mesh_json(rep.mesh)},
          {"forman_morse", detail::forman_morse_json(rep.morse)},
          {"chern_raw", rep.triangulated_chern_raw},
          {"chern_integer", rep.triangulated_chern_integer},
          {"quantization_error", rep.chern_quantization_error},
          {"total_berry_flux", rep.total_berry_flux},
          {"total_geometric_phase", rep.total_geometric_phase},
          {"min_link_overlap", rep.min_link_overlap},
          {"triangle_holonomies", Json(rep.triangle_holonomies)},
          {"triangle_berry_curvatures", Json(rep.triangle_berry_curvatures)},
          {"wilson_action", rep.gauge.wilson_action},
          {"gauge_invariance_error", rep.gauge.gauge_invariance_error},
          {"gauge", detail::gauge_summary_json(rep.gauge)},
          {"hodge", detail::hodge_summary_json(rep.hodge)},
          {"mds_points_2d", std::move(mds)},
          {"mds_variance_explained", rep.mds_variance_explained},
          {"mds_stress", rep.mds_stress},
          {"state_purities", Json(rep.state_purities)},
          {"state_entropies", Json(rep.state_entropies)},
          {"mean_purity", rep.mean_purity},
          {"mean_von_neumann_entropy", rep.mean_von_neumann_entropy},
          {"loss_manifest", detail::loss_manifest_json(rep.loss_manifest)},
      });
    }

    throw std::invalid_argument(
        "science::topological_dynamics::triangulate_quantum: unknown mode '" + mode +
        "' (expected 'qwz_torus', 'band_torus', or 'state_cloud')");
  }

  // --------------------------------------------------------------------------
  // 12. fit_tail_models (ploke::criticality, ADR 0192)
  // --------------------------------------------------------------------------
  if (op == "fit_tail_models") {
    if (!req.has("samples") || req["samples"].is_null()) {
      throw std::invalid_argument("science::topological_dynamics::fit_tail_models: missing 'samples'");
    }
    const auto samples = detail::parse_double_vec(req["samples"], "samples");
    ploke::criticality::TailOptions opts;
    opts.min_tail_n = detail::json_int(req, "min_tail_n", 20);
    opts.bootstrap_reps = detail::json_int(req, "bootstrap_reps", 200);
    opts.seed = detail::json_u64(req, "seed", 20261130ULL);
    opts.fixed_xmin = detail::json_double(req, "fixed_xmin", 0.0);
    if (opts.min_tail_n < 2) {
      throw std::invalid_argument("science::topological_dynamics::fit_tail_models: min_tail_n must be >= 2");
    }
    if (opts.bootstrap_reps < 0) {
      throw std::invalid_argument("science::topological_dynamics::fit_tail_models: bootstrap_reps must be >= 0");
    }
    if (opts.fixed_xmin < 0.0) {
      throw std::invalid_argument("science::topological_dynamics::fit_tail_models: fixed_xmin must be >= 0");
    }
    return detail::tail_fit_json(ploke::criticality::fit_tail_models(samples, opts));
  }

  // --------------------------------------------------------------------------
  // 13. estimate_mr_branching (ploke::criticality, ADR 0192)
  // --------------------------------------------------------------------------
  if (op == "estimate_mr_branching") {
    if (!req.has("series") || req["series"].is_null()) {
      throw std::invalid_argument("science::topological_dynamics::estimate_mr_branching: missing 'series'");
    }
    const auto series = detail::parse_double_vec(req["series"], "series");
    const int k_min = detail::json_int(req, "k_min", 1);
    const int k_max = detail::json_int(req, "k_max", 12);
    if (k_min < 1) {
      throw std::invalid_argument("science::topological_dynamics::estimate_mr_branching: k_min must be >= 1");
    }
    if (k_max < k_min) {
      throw std::invalid_argument("science::topological_dynamics::estimate_mr_branching: k_max must be >= k_min");
    }
    return detail::mr_branching_json(ploke::criticality::estimate_mr_branching(series, k_min, k_max));
  }

  // --------------------------------------------------------------------------
  // 14. simulate_counter_perturbation (ploke::criticality, ADR 0192)
  // --------------------------------------------------------------------------
  if (op == "simulate_counter_perturbation") {
    ploke::criticality::CounterPerturbationParams params;
    params.n_actors = detail::json_int(req, "n_actors", 24);
    params.power_asymmetry = detail::json_double(req, "power_asymmetry", 1.0);
    params.coupling = detail::json_double(req, "coupling", 1.0);
    params.counter_perturbation = detail::json_double(req, "counter_perturbation", 0.25);
    params.damping = detail::json_double(req, "damping", 0.35);
    params.dt = detail::json_double(req, "dt", 0.05);
    params.steps = detail::json_int(req, "steps", 800);
    params.burn_in = detail::json_int(req, "burn_in", 200);
    params.seed = detail::json_u64(req, "seed", 20261130ULL);
    const bool return_series = detail::json_bool(req, "return_series", false);

    if (params.n_actors < 2) {
      throw std::invalid_argument("science::topological_dynamics::simulate_counter_perturbation: n_actors must be >= 2");
    }
    if (params.power_asymmetry < 0.0 || params.coupling < 0.0 ||
        params.counter_perturbation < 0.0 || params.damping < 0.0) {
      throw std::invalid_argument(
          "science::topological_dynamics::simulate_counter_perturbation: rates and asymmetry must be >= 0");
    }
    if (params.dt <= 0.0) {
      throw std::invalid_argument("science::topological_dynamics::simulate_counter_perturbation: dt must be > 0");
    }
    if (params.steps < 2 || params.burn_in < 0) {
      throw std::invalid_argument(
          "science::topological_dynamics::simulate_counter_perturbation: steps must be >= 2 and burn_in >= 0");
    }
    const auto rep = ploke::criticality::simulate_counter_perturbation(params);
    return detail::counter_perturbation_json(rep, return_series);
  }

  // --------------------------------------------------------------------------
  // 15. analyze_supra_laplacian (ploke::multilayer, ADR 0192)
  // --------------------------------------------------------------------------
  if (op == "analyze_supra_laplacian") {
    const auto g = detail::parse_multilayer_graph(req, "analyze_supra_laplacian");
    std::vector<double> sweep;
    if (req.has("coupling_sweep") && !req["coupling_sweep"].is_null()) {
      sweep = detail::parse_double_vec(req["coupling_sweep"], "coupling_sweep");
      for (double p : sweep) {
        if (p < 0.0) {
          throw std::invalid_argument(
              "science::topological_dynamics::analyze_supra_laplacian: coupling_sweep entries must be >= 0");
        }
      }
    }
    return detail::supra_laplacian_json(ploke::multilayer::analyze_supra_laplacian(g, sweep));
  }

  // --------------------------------------------------------------------------
  // 16. analyze_multilayer_percolation (ploke::multilayer, ADR 0192)
  // --------------------------------------------------------------------------
  if (op == "analyze_multilayer_percolation") {
    const auto g = detail::parse_multilayer_graph(req, "analyze_multilayer_percolation");
    const int n_thresholds = detail::json_int(req, "n_thresholds", 25);
    const int max_bridge_candidates = detail::json_int(req, "max_bridge_candidates", 10);
    if (n_thresholds < 2) {
      throw std::invalid_argument(
          "science::topological_dynamics::analyze_multilayer_percolation: n_thresholds must be >= 2");
    }
    if (max_bridge_candidates < 0) {
      throw std::invalid_argument(
          "science::topological_dynamics::analyze_multilayer_percolation: max_bridge_candidates must be >= 0");
    }
    return detail::percolation_json(
        ploke::multilayer::analyze_multilayer_percolation(g, n_thresholds, max_bridge_candidates));
  }

  // --------------------------------------------------------------------------
  // 17. analyze_relational_diversity_inclusion (ploke::multilayer, ADR 0192)
  // --------------------------------------------------------------------------
  if (op == "analyze_relational_diversity_inclusion") {
    if (!req.has("adj") || req["adj"].is_null()) {
      throw std::invalid_argument(
          "science::topological_dynamics::analyze_relational_diversity_inclusion: missing 'adj'");
    }
    if (!req.has("group_labels") || req["group_labels"].is_null()) {
      throw std::invalid_argument(
          "science::topological_dynamics::analyze_relational_diversity_inclusion: missing 'group_labels'");
    }
    const auto adj = detail::parse_double_matrix(req["adj"], "adj");
    if (adj.empty()) {
      throw std::invalid_argument(
          "science::topological_dynamics::analyze_relational_diversity_inclusion: 'adj' must be non-empty");
    }
    const std::size_t n = adj.size();
    for (const auto& row : adj) {
      if (row.size() != n) {
        throw std::invalid_argument(
            "science::topological_dynamics::analyze_relational_diversity_inclusion: 'adj' must be square");
      }
    }
    const auto group_labels = detail::parse_int_vec(req["group_labels"], "group_labels");
    if (group_labels.size() != n) {
      throw std::invalid_argument(
          "science::topological_dynamics::analyze_relational_diversity_inclusion: 'group_labels' length must match 'adj'");
    }
    std::vector<std::vector<double>> dissim;
    if (req.has("functional_dissimilarity") && !req["functional_dissimilarity"].is_null()) {
      dissim = detail::parse_double_matrix(req["functional_dissimilarity"], "functional_dissimilarity");
      const std::size_t g_sz = dissim.size();
      for (const auto& row : dissim) {
        if (row.size() != g_sz) {
          throw std::invalid_argument(
              "science::topological_dynamics::analyze_relational_diversity_inclusion: 'functional_dissimilarity' must be square");
        }
        for (double d : row) {
          if (d < 0.0) {
            throw std::invalid_argument(
                "science::topological_dynamics::analyze_relational_diversity_inclusion: 'functional_dissimilarity' entries must be >= 0");
          }
        }
      }
    }
    return detail::diversity_inclusion_json(
        ploke::multilayer::analyze_relational_diversity_inclusion(adj, group_labels, dissim));
  }

  // --------------------------------------------------------------------------
  // 18. analyze_spatial_gis_field (ploke::multilayer, ADR 0192)
  // --------------------------------------------------------------------------
  if (op == "analyze_spatial_gis_field") {
    if (!req.has("units") || req["units"].is_null()) {
      throw std::invalid_argument("science::topological_dynamics::analyze_spatial_gis_field: missing 'units'");
    }
    const auto units = detail::parse_spatial_units(req["units"], "units");
    const int k_nearest = detail::json_int(req, "k_nearest", 6);
    const double idw_power = detail::json_double(req, "idw_power", 1.0);
    if (k_nearest < 1) {
      throw std::invalid_argument("science::topological_dynamics::analyze_spatial_gis_field: k_nearest must be >= 1");
    }
    if (idw_power < 0.0) {
      throw std::invalid_argument("science::topological_dynamics::analyze_spatial_gis_field: idw_power must be >= 0");
    }
    std::vector<std::vector<double>> rel_adj;
    if (req.has("relational_adj") && !req["relational_adj"].is_null()) {
      rel_adj = detail::parse_double_matrix(req["relational_adj"], "relational_adj");
      if (!rel_adj.empty()) {
        if (rel_adj.size() != units.size()) {
          throw std::invalid_argument(
              "science::topological_dynamics::analyze_spatial_gis_field: 'relational_adj' size must match 'units'");
        }
        for (const auto& row : rel_adj) {
          if (row.size() != units.size()) {
            throw std::invalid_argument(
                "science::topological_dynamics::analyze_spatial_gis_field: 'relational_adj' must be square matching 'units'");
          }
        }
      }
    }
    return detail::spatial_gis_json(
        ploke::multilayer::analyze_spatial_gis_field(units, k_nearest, idw_power, rel_adj));
  }

  throw std::invalid_argument("science::topological_dynamics: unknown operation '" + op + "'");
}

}  // namespace science::topological_dynamics
