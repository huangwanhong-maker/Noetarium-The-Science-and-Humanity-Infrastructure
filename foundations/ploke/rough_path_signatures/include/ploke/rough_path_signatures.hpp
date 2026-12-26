// Rough-Path Truncated Signatures, Exact Chen's Tensor Concatenation Identity,
// Shuffle Product Algebra, Reparametrization Invariance, and Levy Lead-Lag Area
// (`ploke::rough_path_signatures`, ADR 0311).
//
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace ploke::rough_path_signatures {

// Truncated Level-2 Signature S^{(2)}(X) = (1, S1 in R^d, S2 in R^{d x d})
struct Signature2 {
  std::size_t dim{0};
  std::vector<double> s1{};
  std::vector<std::vector<double>> s2{};
};

// Exact Chen tensor product S(X) (x) S(Y) truncated at level 2:
//   S1(X * Y)_i   = S1(X)_i + S1(Y)_i
//   S2(X * Y)_{ij} = S2(X)_{ij} + S2(Y)_{ij} + S1(X)_i * S1(Y)_j
inline Signature2 chen_product(const Signature2& a, const Signature2& b) {
  if (a.dim != b.dim || a.dim == 0) {
    throw std::invalid_argument("Chen product requires equal non-zero signature dimensions");
  }
  const std::size_t d = a.dim;
  Signature2 out{d, std::vector<double>(d, 0.0),
                 std::vector<std::vector<double>>(d, std::vector<double>(d, 0.0))};
  for (std::size_t i = 0; i < d; ++i) {
    out.s1[i] = a.s1[i] + b.s1[i];
    for (std::size_t j = 0; j < d; ++j) {
      out.s2[i][j] = a.s2[i][j] + b.s2[i][j] + a.s1[i] * b.s1[j];
    }
  }
  return out;
}

inline Signature2 signature_of_segment(const std::vector<double>& x0,
                                       const std::vector<double>& x1) {
  const std::size_t d = x0.size();
  if (d == 0 || x1.size() != d) {
    throw std::invalid_argument("Segment endpoints must have matching non-zero dimension");
  }
  Signature2 out{d, std::vector<double>(d, 0.0),
                 std::vector<std::vector<double>>(d, std::vector<double>(d, 0.0))};
  for (std::size_t i = 0; i < d; ++i) out.s1[i] = x1[i] - x0[i];
  for (std::size_t i = 0; i < d; ++i) {
    for (std::size_t j = 0; j < d; ++j) {
      out.s2[i][j] = 0.5 * out.s1[i] * out.s1[j];
    }
  }
  return out;
}

inline Signature2 compute_signature_2(const std::vector<std::vector<double>>& path) {
  if (path.size() < 2 || path[0].empty()) {
    throw std::invalid_argument("Path requires at least 2 points of dimension >= 1");
  }
  const std::size_t d = path[0].size();
  Signature2 acc{d, std::vector<double>(d, 0.0),
                 std::vector<std::vector<double>>(d, std::vector<double>(d, 0.0))};
  for (std::size_t t = 0; t + 1 < path.size(); ++t) {
    acc = chen_product(acc, signature_of_segment(path[t], path[t + 1]));
  }
  return acc;
}

// Antisymmetric Levy Signed Area A_{ij} = (S2_{ij} - S2_{ji}) / 2
inline double levy_area(const Signature2& sig, std::size_t i, std::size_t j) {
  if (i >= sig.dim || j >= sig.dim) throw std::invalid_argument("Invalid Levy area indices");
  return 0.5 * (sig.s2[i][j] - sig.s2[j][i]);
}

struct SignatureAlgebraAudit {
  double chen_identity_residual{0.0};       // || S(X*Y) - S(X) (x) S(Y) ||_max
  double shuffle_identity_residual{0.0};    // max_{i,j} |S1_i S1_j - (S2_{ij} + S2_{ji})|
  double reparam_invariance_residual{0.0};  // || S(reparam(X)) - S(X) ||_max
  double levy_area_01{0.0};
  double reversed_levy_area_01{0.0};
  double levy_antisymmetry_residual{0.0};   // |A(rev) + A(fwd)| for closed/general check |A_01 + A_10|
  bool all_rough_path_laws_exact{false};
};

inline SignatureAlgebraAudit audit_path_signature(const std::vector<std::vector<double>>& path) {
  if (path.size() < 3 || path[0].size() < 2) {
    throw std::invalid_argument("Audit path needs >= 3 time points and dimension >= 2");
  }
  const std::size_t d = path[0].size();
  const auto full_sig = compute_signature_2(path);

  // 1. Chen's Identity across midpoint split
  const std::size_t mid = path.size() / 2;
  std::vector<std::vector<double>> left(path.begin(), path.begin() + static_cast<std::ptrdiff_t>(mid + 1));
  std::vector<std::vector<double>> right(path.begin() + static_cast<std::ptrdiff_t>(mid), path.end());
  const auto chen_sig = chen_product(compute_signature_2(left), compute_signature_2(right));

  double chen_err = 0.0;
  for (std::size_t i = 0; i < d; ++i) {
    chen_err = std::max(chen_err, std::abs(full_sig.s1[i] - chen_sig.s1[i]));
    for (std::size_t j = 0; j < d; ++j) {
      chen_err = std::max(chen_err, std::abs(full_sig.s2[i][j] - chen_sig.s2[i][j]));
    }
  }

  // 2. Shuffle Product Identity: S1_i * S1_j == S2_{ij} + S2_{ji}
  double shuf_err = 0.0;
  for (std::size_t i = 0; i < d; ++i) {
    for (std::size_t j = 0; j < d; ++j) {
      shuf_err = std::max(shuf_err,
                          std::abs(full_sig.s1[i] * full_sig.s1[j] -
                                   (full_sig.s2[i][j] + full_sig.s2[j][i])));
    }
  }

  // 3. Time-Reparametrization Invariance: subdivide every segment non-uniformly (0.27 / 0.73)
  std::vector<std::vector<double>> reparam{};
  reparam.push_back(path[0]);
  for (std::size_t t = 0; t + 1 < path.size(); ++t) {
    std::vector<double> pt(d);
    for (std::size_t k = 0; k < d; ++k) {
      pt[k] = 0.73 * path[t][k] + 0.27 * path[t + 1][k];
    }
    reparam.push_back(std::move(pt));
    reparam.push_back(path[t + 1]);
  }
  const auto rep_sig = compute_signature_2(reparam);
  double rep_err = 0.0;
  for (std::size_t i = 0; i < d; ++i) {
    rep_err = std::max(rep_err, std::abs(full_sig.s1[i] - rep_sig.s1[i]));
    for (std::size_t j = 0; j < d; ++j) {
      rep_err = std::max(rep_err, std::abs(full_sig.s2[i][j] - rep_sig.s2[i][j]));
    }
  }

  // 4. Levy area & channel-swapped reversal
  const double a01 = levy_area(full_sig, 0, 1);
  const double a10 = levy_area(full_sig, 1, 0);
  std::vector<std::vector<double>> swapped = path;
  for (auto& pt : swapped) std::swap(pt[0], pt[1]);
  const double a_swap = levy_area(compute_signature_2(swapped), 0, 1);

  SignatureAlgebraAudit out{};
  out.chen_identity_residual = chen_err;
  out.shuffle_identity_residual = shuf_err;
  out.reparam_invariance_residual = rep_err;
  out.levy_area_01 = a01;
  out.reversed_levy_area_01 = a_swap;
  out.levy_antisymmetry_residual = std::max(std::abs(a01 + a10), std::abs(a01 + a_swap));
  out.all_rough_path_laws_exact =
      (chen_err < 1e-12 && shuf_err < 1e-12 && rep_err < 1e-12 &&
       out.levy_antisymmetry_residual < 1e-12);
  return out;
}

}  // namespace ploke::rough_path_signatures
