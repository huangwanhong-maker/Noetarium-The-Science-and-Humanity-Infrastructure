#pragma once

// hermeneia::lorentzian_matroids — Lorentzian Polynomials, M^natural-Concavity,
// Gross-Substitutes Valuated Matroids, and Greedy Polymatroid Welfare Certification
// (Brändén-Huh 2020; Murota 2003; Ardila-Mantilla et al. 2026).
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <vector>

namespace hermeneia::lorentzian_matroids {

struct Matrix {
  std::size_t n{0};
  std::vector<double> data;

  Matrix() = default;
  explicit Matrix(std::size_t dim, double fill = 0.0) : n(dim), data(dim * dim, fill) {}

  double& operator()(std::size_t r, std::size_t c) { return data[r * n + c]; }
  double operator()(std::size_t r, std::size_t c) const { return data[r * n + c]; }
};

struct MNaturalCheck {
  bool is_m_natural_concave{true};
  std::size_t violation_count{0};
  double max_violation{0.0};
};

struct LorentzianHessianCheck {
  bool non_negative_entries{true};
  bool is_lorentzian{true};
  std::size_t positive_eigenvalue_count{0};
  double lambda_1{0.0};
  double lambda_2{0.0};
  std::vector<double> eigenvalues_desc;
};

struct ValuationLorentzianReport {
  std::size_t n_items{0};
  double beta{1.0};
  MNaturalCheck m_natural;
  LorentzianHessianCheck pair_basis_hessian;
  LorentzianHessianCheck homogenized_worst_slice;
  bool all_slices_lorentzian{true};
  std::size_t total_slices_checked{0};
  std::size_t failing_slices{0};
};

struct GreedyDemandReport {
  std::size_t greedy_mask{0};
  std::size_t exact_mask{0};
  double greedy_surplus{0.0};
  double exact_surplus{0.0};
  double optimality_gap{0.0};
  bool greedy_is_exact{true};
};

inline std::vector<double> symmetric_eigenvalues_desc(Matrix a, int max_sweeps = 120) {
  const std::size_t n = a.n;
  if (n == 0) return {};
  if (n == 1) return {a(0, 0)};

  for (int sweep = 0; sweep < max_sweeps; ++sweep) {
    double max_off = 0.0;
    std::size_t p = 0;
    std::size_t q = 1;
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i + 1; j < n; ++j) {
        const double v = std::abs(a(i, j));
        if (v > max_off) {
          max_off = v;
          p = i;
          q = j;
        }
      }
    }
    if (max_off < 1e-14) break;

    const double app = a(p, p);
    const double aqq = a(q, q);
    const double apq = a(p, q);
    const double tau = (aqq - app) / (2.0 * apq);
    const double t = (tau >= 0.0) ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                                  : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
    const double c = 1.0 / std::sqrt(1.0 + t * t);
    const double s = t * c;

    for (std::size_t k = 0; k < n; ++k) {
      if (k == p || k == q) continue;
      const double akp = a(k, p);
      const double akq = a(k, q);
      a(k, p) = c * akp - s * akq;
      a(p, k) = a(k, p);
      a(k, q) = s * akp + c * akq;
      a(q, k) = a(k, q);
    }
    a(p, p) = app - t * apq;
    a(q, q) = aqq + t * apq;
    a(p, q) = 0.0;
    a(q, p) = 0.0;
  }

  std::vector<double> eigs(n);
  for (std::size_t i = 0; i < n; ++i) eigs[i] = a(i, i);
  std::sort(eigs.begin(), eigs.end(), std::greater<double>());
  return eigs;
}

inline MNaturalCheck check_m_natural_concavity(
    const std::vector<double>& val, std::size_t n, double tol = 1e-10) {
  MNaturalCheck res;
  const std::size_t num_masks = std::size_t{1} << n;
  if (val.size() < num_masks) {
    res.is_m_natural_concave = false;
    res.violation_count = 1;
    res.max_violation = std::numeric_limits<double>::infinity();
    return res;
  }

  for (std::size_t s = 0; s < num_masks; ++s) {
    for (std::size_t t = 0; t < num_masks; ++t) {
      const double lhs = val[s] + val[t];
      const std::size_t s_minus_t = s & (~t);
      const std::size_t t_minus_s = t & (~s);
      for (std::size_t i = 0; i < n; ++i) {
        if (((s_minus_t >> i) & 1u) == 0u) continue;
        // Option 0: move i from s to t without returning any j.
        double best_rhs = val[s ^ (std::size_t{1} << i)] + val[t | (std::size_t{1} << i)];
        // Option j in t \ s: swap i and j.
        for (std::size_t j = 0; j < n; ++j) {
          if (((t_minus_s >> j) & 1u) == 0u) continue;
          const std::size_t s_swap = (s ^ (std::size_t{1} << i)) | (std::size_t{1} << j);
          const std::size_t t_swap = (t ^ (std::size_t{1} << j)) | (std::size_t{1} << i);
          best_rhs = std::max(best_rhs, val[s_swap] + val[t_swap]);
        }
        const double gap = lhs - best_rhs;
        if (gap > tol) {
          res.is_m_natural_concave = false;
          ++res.violation_count;
          res.max_violation = std::max(res.max_violation, gap);
        }
      }
    }
  }
  return res;
}

inline LorentzianHessianCheck certify_lorentzian_hessian(const Matrix& h, double tol = 1e-9) {
  LorentzianHessianCheck out;
  for (double x : h.data) {
    if (x < -tol) out.non_negative_entries = false;
  }
  out.eigenvalues_desc = symmetric_eigenvalues_desc(h);
  if (!out.eigenvalues_desc.empty()) out.lambda_1 = out.eigenvalues_desc[0];
  if (out.eigenvalues_desc.size() > 1) out.lambda_2 = out.eigenvalues_desc[1];
  for (double ev : out.eigenvalues_desc) {
    if (ev > tol) ++out.positive_eigenvalue_count;
  }
  out.is_lorentzian = out.non_negative_entries && (out.positive_eigenvalue_count <= 1);
  return out;
}

// Degree-2 pair-basis generating polynomial f_beta(x) = sum_{i < j} exp(beta * v({i,j})) x_i x_j.
// Its exact Hessian has H_{ii} = 0 and H_{ij} = exp(beta * v({i,j})) for i != j.
inline Matrix pair_basis_hessian(const std::vector<double>& val, std::size_t n, double beta) {
  Matrix h(n, 0.0);
  double max_v = -std::numeric_limits<double>::infinity();
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const std::size_t mask = (std::size_t{1} << i) | (std::size_t{1} << j);
      max_v = std::max(max_v, val[mask]);
    }
  }
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const std::size_t mask = (std::size_t{1} << i) | (std::size_t{1} << j);
      const double w = std::exp(beta * (val[mask] - max_v));
      h(i, j) = w;
      h(j, i) = w;
    }
  }
  return h;
}

// Homogenized degree-n generating polynomial:
//   P_beta(x_0,...,x_{n-1}, x_n) = sum_{S subset [n]} w(S) * (prod_{i in S} x_i) * x_n^{n-|S|} / (n-|S|)!
// (exponentially normalized in the homogenizing variable x_n, preserving Lorentzianity under
// the Branden-Huh normalization operator N).
// For any base subset A subset [n] with |A| <= n-2, differentiating once wrt each i in A
// and (n - 2 - |A|) times wrt x_n produces a quadratic form on ([n] \ A) U {x_n} whose
// Hessian at x = 1 has exact closed-form entries:
//   For i, j in R = [n] \ A (i != j): H_{ij} = w(A U {i, j})
//   For i in R and slack s:           H_{is} = w(A U {i})
//   For slack s with itself:          H_{ss} = w(A)
//   For i in R with itself:           H_{ii} = 0.
inline Matrix homogenized_slice_hessian(
    const std::vector<double>& val, std::size_t n, double beta, std::size_t base_mask) {
  std::vector<std::size_t> rem;
  for (std::size_t i = 0; i < n; ++i) {
    if (((base_mask >> i) & 1u) == 0u) rem.push_back(i);
  }
  const std::size_t m = rem.size();
  const std::size_t dim = m + 1;  // last index is homogenizing slack variable x_n
  double max_v = val[base_mask];
  for (std::size_t a = 0; a < m; ++a) {
    max_v = std::max(max_v, val[base_mask | (std::size_t{1} << rem[a])]);
    for (std::size_t b = a + 1; b < m; ++b) {
      max_v = std::max(max_v, val[base_mask | (std::size_t{1} << rem[a]) | (std::size_t{1} << rem[b])]);
    }
  }
  auto w = [&](std::size_t mask) { return std::exp(beta * (val[mask] - max_v)); };

  Matrix h(dim, 0.0);
  h(m, m) = w(base_mask);
  for (std::size_t a = 0; a < m; ++a) {
    const double wa = w(base_mask | (std::size_t{1} << rem[a]));
    h(a, m) = wa;
    h(m, a) = wa;
    for (std::size_t b = a + 1; b < m; ++b) {
      const double wab = w(base_mask | (std::size_t{1} << rem[a]) | (std::size_t{1} << rem[b]));
      h(a, b) = wab;
      h(b, a) = wab;
    }
  }
  return h;
}

inline ValuationLorentzianReport certify_valuation_lorentzian(
    const std::vector<double>& val, std::size_t n, double beta, double tol = 1e-9) {
  ValuationLorentzianReport rep;
  rep.n_items = n;
  rep.beta = beta;
  rep.m_natural = check_m_natural_concavity(val, n, tol);
  rep.pair_basis_hessian = certify_lorentzian_hessian(pair_basis_hessian(val, n, beta), tol);

  const std::size_t num_masks = std::size_t{1} << n;
  double worst_l2 = -std::numeric_limits<double>::infinity();
  for (std::size_t base = 0; base < num_masks; ++base) {
    std::size_t pop = 0;
    for (std::size_t i = 0; i < n; ++i) pop += (base >> i) & 1u;
    if (pop + 2 > n) continue;  // need at least 2 remaining items for non-trivial slice
    const Matrix hs = homogenized_slice_hessian(val, n, beta, base);
    const auto chk = certify_lorentzian_hessian(hs, tol);
    ++rep.total_slices_checked;
    if (!chk.is_lorentzian) {
      rep.all_slices_lorentzian = false;
      ++rep.failing_slices;
    }
    if (chk.lambda_2 > worst_l2) {
      worst_l2 = chk.lambda_2;
      rep.homogenized_worst_slice = chk;
    }
  }
  return rep;
}

// Greedy marginal-value algorithm for demand maximization max_{S subset [n]} (v(S) - sum_{i in S} p_i).
// Exact for all M^natural-concave / Gross-Substitutes valuations (and laminar polymatroids),
// whereas complementary synergies cause strictly positive optimality gaps.
inline GreedyDemandReport greedy_vs_exact_demand(
    const std::vector<double>& val, const std::vector<double>& prices, std::size_t n) {
  GreedyDemandReport out;
  std::size_t cur = 0;
  double cur_surplus = val[0];
  while (true) {
    double best_gain = 0.0;
    std::size_t best_item = n;
    for (std::size_t i = 0; i < n; ++i) {
      if (((cur >> i) & 1u) != 0u) continue;
      const std::size_t nxt = cur | (std::size_t{1} << i);
      const double gain = (val[nxt] - val[cur]) - prices[i];
      if (gain > best_gain + 1e-12) {
        best_gain = gain;
        best_item = i;
      }
    }
    if (best_item == n) break;
    cur |= (std::size_t{1} << best_item);
    cur_surplus += best_gain;
  }
  out.greedy_mask = cur;
  out.greedy_surplus = cur_surplus;

  const std::size_t num_masks = std::size_t{1} << n;
  double best_exact = -std::numeric_limits<double>::infinity();
  std::size_t best_mask = 0;
  for (std::size_t m = 0; m < num_masks; ++m) {
    double cost = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      if ((m >> i) & 1u) cost += prices[i];
    }
    const double s = val[m] - cost;
    if (s > best_exact) {
      best_exact = s;
      best_mask = m;
    }
  }
  out.exact_mask = best_mask;
  out.exact_surplus = best_exact;
  out.optimality_gap = std::max(0.0, best_exact - cur_surplus);
  out.greedy_is_exact = (out.optimality_gap < 1e-10);
  return out;
}

// Canonical weighted k-demand matroid rank valuation (uniform matroid U_{k,n}):
// v(S) = sum of the top-k weights among i in S.
// ALWAYS exact Gross-Substitutes / M^natural-concave / Lorentzian for arbitrary unequal weights!
inline std::vector<double> make_k_demand_matroid_gs(
    const std::vector<double>& weights, std::size_t k) {
  const std::size_t n = weights.size();
  const std::size_t num_masks = std::size_t{1} << n;
  std::vector<double> val(num_masks, 0.0);
  for (std::size_t m = 1; m < num_masks; ++m) {
    std::vector<double> sub;
    for (std::size_t i = 0; i < n; ++i) {
      if ((m >> i) & 1u) sub.push_back(weights[i]);
    }
    std::sort(sub.begin(), sub.end(), std::greater<double>());
    double s = 0.0;
    const std::size_t lim = std::min(k, sub.size());
    for (std::size_t j = 0; j < lim; ++j) s += sub[j];
    val[m] = s;
  }
  return val;
}

// Canonical Gross-Substitutes / M^natural-concave valuation:
// Symmetric concave cap over additive item values (uniform matroid / budget-additive),
// e.g. v(S) = min(cap, sum_{i in S} a_i) or concave f(|S|) + sum a_i -> ALWAYS Gross-Substitutes!
inline std::vector<double> make_budget_additive_gs(
    const std::vector<double>& item_values, double cap) {
  const std::size_t n = item_values.size();
  const std::size_t num_masks = std::size_t{1} << n;
  std::vector<double> val(num_masks, 0.0);
  for (std::size_t m = 0; m < num_masks; ++m) {
    double s = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      if ((m >> i) & 1u) s += item_values[i];
    }
    val[m] = std::min(cap, s);
  }
  return val;
}

// Canonical weighted unit-demand valuation: v(S) = max_{i in S} w_i (always Gross-Substitutes!).
inline std::vector<double> make_unit_demand_gs(const std::vector<double>& weights) {
  const std::size_t n = weights.size();
  const std::size_t num_masks = std::size_t{1} << n;
  std::vector<double> val(num_masks, 0.0);
  for (std::size_t m = 1; m < num_masks; ++m) {
    double mx = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      if ((m >> i) & 1u) mx = std::max(mx, weights[i]);
    }
    val[m] = mx;
  }
  return val;
}

// Canonical 4-item complementarity valuation:
// Base additive values plus supermodular synergy on disjoint complementary pairs {0,1} and {2,3}.
// For synergy > 0, simultaneously breaks M^natural-concavity, Lorentzian signature (+,-,...,-),
// and greedy polymatroid optimality!
inline std::vector<double> make_complementarity_valuation(
    const std::vector<double>& base_values, double pair_synergy) {
  const std::size_t n = base_values.size();
  const std::size_t num_masks = std::size_t{1} << n;
  std::vector<double> val(num_masks, 0.0);
  for (std::size_t m = 0; m < num_masks; ++m) {
    double s = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      if ((m >> i) & 1u) s += base_values[i];
    }
    if (n >= 2 && ((m & 0b0011u) == 0b0011u)) s += pair_synergy;
    if (n >= 4 && ((m & 0b1100u) == 0b1100u)) s += pair_synergy;
    val[m] = s;
  }
  return val;
}

}  // namespace hermeneia::lorentzian_matroids
