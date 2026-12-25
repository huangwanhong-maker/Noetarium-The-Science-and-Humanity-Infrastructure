// Microbiology — Microbial Communities & Compositional Geometry: Aitchison (1986) Euclidean geometry on the simplex
// (closure, perturbation, powering, centered log-ratio CLR, orthonormal Helmert isometric log-ratio ILR, exact Aitchison
// distance), alpha/beta diversity (Hill numbers, Shannon, Simpson, Bray-Curtis, Jensen-Shannon), and MacArthur-Marsland
// consumer-resource cross-feeding community dynamics (competitive exclusion vs. metabolic syntrophy).
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0284)

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace microbiology::communities {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("microbiology::communities: ") + what);
}
}  // namespace detail

// ---- 1. Aitchison (1986) Compositional Geometry on the Simplex Delta^{D-1} -------------------------------------------------

inline std::vector<double> closure(const std::vector<double>& x) {
  detail::require(!x.empty(), "composition must be non-empty");
  double s = 0.0;
  for (double v : x) {
    detail::require(v > 0.0, "strictly positive components required for Aitchison simplex operations");
    s += v;
  }
  std::vector<double> out(x.size());
  for (std::size_t i = 0; i < x.size(); ++i) out[i] = x[i] / s;
  return out;
}

// Perturbation x (+) y = closure(x_i * y_i): vector addition in the Aitchison Hilbert space on Delta^{D-1}.
inline std::vector<double> perturbation(const std::vector<double>& x, const std::vector<double>& y) {
  detail::require(x.size() == y.size() && !x.empty(), "perturbation requires equal non-empty lengths");
  std::vector<double> prod(x.size());
  for (std::size_t i = 0; i < x.size(); ++i) {
    detail::require(x[i] > 0.0 && y[i] > 0.0, "perturbation requires positive entries");
    prod[i] = x[i] * y[i];
  }
  return closure(prod);
}

// Powering alpha (*) x = closure(x_i^alpha): scalar multiplication in the Aitchison Hilbert space on Delta^{D-1}.
inline std::vector<double> powering(double alpha, const std::vector<double>& x) {
  detail::require(!x.empty(), "powering requires non-empty vector");
  std::vector<double> log_v(x.size());
  double max_lv = -1e300;
  for (std::size_t i = 0; i < x.size(); ++i) {
    detail::require(x[i] > 0.0, "powering requires positive entries");
    log_v[i] = alpha * std::log(x[i]);
    max_lv = std::max(max_lv, log_v[i]);
  }
  std::vector<double> pw(x.size());
  for (std::size_t i = 0; i < x.size(); ++i) pw[i] = std::exp(log_v[i] - max_lv);
  return closure(pw);
}

// Centered Log-Ratio (CLR): clr_i(x) = ln(x_i) - (1/D) sum_j ln(x_j). Satisfies sum_i clr_i(x) == 0 exactly.
inline std::vector<double> clr(const std::vector<double>& x) {
  detail::require(!x.empty(), "clr requires non-empty vector");
  const std::size_t D = x.size();
  std::vector<double> l(D);
  double mean_l = 0.0;
  for (std::size_t i = 0; i < D; ++i) {
    detail::require(x[i] > 0.0, "clr requires strictly positive components");
    l[i] = std::log(x[i]);
    mean_l += l[i];
  }
  mean_l /= static_cast<double>(D);
  for (double& v : l) v -= mean_l;
  return l;
}

// Orthonormal Helmert Isometric Log-Ratio (ILR): exact Euclidean isometry from (Delta^{D-1}, d_A) to R^{D-1}.
inline std::vector<double> ilr(const std::vector<double>& x) {
  detail::require(x.size() >= 2, "ilr requires at least 2 components");
  const auto c = clr(x);
  const std::size_t D = c.size();
  std::vector<double> z(D - 1, 0.0);
  double cum_sum = 0.0;
  for (std::size_t i = 0; i + 1 < D; ++i) {
    cum_sum += c[i];
    const double k = static_cast<double>(i + 1);
    z[i] = (cum_sum - k * c[i + 1]) / std::sqrt(k * (k + 1.0));
  }
  return z;
}

inline double aitchison_inner_product(const std::vector<double>& x, const std::vector<double>& y) {
  detail::require(x.size() == y.size() && !x.empty(), "aitchison_inner_product requires matching lengths");
  const auto cx = clr(x);
  const auto cy = clr(y);
  double acc = 0.0;
  for (std::size_t i = 0; i < cx.size(); ++i) acc += cx[i] * cy[i];
  return acc;
}

inline double aitchison_distance(const std::vector<double>& x, const std::vector<double>& y) {
  detail::require(x.size() == y.size() && !x.empty(), "aitchison_distance requires matching lengths");
  const auto cx = clr(x);
  const auto cy = clr(y);
  double ss = 0.0;
  for (std::size_t i = 0; i < cx.size(); ++i) {
    const double d = cx[i] - cy[i];
    ss += d * d;
  }
  return std::sqrt(ss);
}

// ---- 2. Microbiome Alpha & Beta Diversity ----------------------------------------------------------------------------------

struct AlphaDiversity {
  std::size_t richness_D0 = 0;
  double shannon_H = 0.0;
  double hill_D1 = 0.0;      // exp(H)
  double simpson_index = 0.0; // 1 - sum p_i^2
  double hill_D2 = 0.0;      // 1 / sum p_i^2 (inverse Simpson)
  double pielou_evenness = 0.0;
};

inline AlphaDiversity alpha_diversity(const std::vector<double>& counts) {
  detail::require(!counts.empty(), "counts must be non-empty");
  double total = 0.0;
  for (double c : counts) {
    detail::require(c >= 0.0, "counts must be non-negative");
    total += c;
  }
  detail::require(total > 0.0, "total abundance must be positive");
  AlphaDiversity out;
  double sum_p2 = 0.0;
  for (double c : counts) {
    if (c <= 0.0) continue;
    ++out.richness_D0;
    const double p = c / total;
    out.shannon_H -= p * std::log(p);
    sum_p2 += p * p;
  }
  out.hill_D1 = std::exp(out.shannon_H);
  out.simpson_index = 1.0 - sum_p2;
  out.hill_D2 = sum_p2 > 0.0 ? (1.0 / sum_p2) : 0.0;
  out.pielou_evenness = out.richness_D0 > 1 ? out.shannon_H / std::log(static_cast<double>(out.richness_D0)) : 1.0;
  return out;
}

inline double bray_curtis_dissimilarity(const std::vector<double>& a, const std::vector<double>& b) {
  detail::require(a.size() == b.size() && !a.empty(), "bray_curtis requires equal non-empty lengths");
  double num = 0.0, den = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    detail::require(a[i] >= 0.0 && b[i] >= 0.0, "abundances must be non-negative");
    num += std::fabs(a[i] - b[i]);
    den += a[i] + b[i];
  }
  return den > 0.0 ? num / den : 0.0;
}

// ---- 3. MacArthur-Marsland Consumer-Resource Cross-Feeding Microbiome Model ------------------------------------------------

struct CrossFeedingModel {
  std::size_t n_species = 0;
  std::size_t n_resources = 0;
  std::vector<std::vector<double>> uptake_c;     // [S][M]: uptake rate c_{i,alpha}
  std::vector<std::vector<double>> cross_feed_D; // [M][M]: fraction of leaked resource beta converted to alpha (columns sum to 1)
  std::vector<double> leakage_l;                 // [M]: metabolic leakage fraction l_alpha in [0, 1)
  std::vector<double> energy_w;                  // [M]: energetic value w_alpha
  std::vector<double> maintenance_m;             // [S]: maintenance cost m_i
  std::vector<double> supply_R0;                 // [M]: external supply concentration R_alpha^0
  std::vector<double> dilution_tau;              // [M]: resource dilution timescale tau_alpha
};

struct CrossFeedingResult {
  std::vector<double> final_species;
  std::vector<double> final_resources;
  std::size_t surviving_species = 0;
};

inline CrossFeedingResult simulate_cross_feeding(const CrossFeedingModel& m,
                                                 const std::vector<double>& N0,
                                                 const std::vector<double>& R0_init,
                                                 double t_end = 150.0, double dt = 0.05) {
  detail::require(m.n_species > 0 && m.n_resources > 0 && N0.size() == m.n_species && R0_init.size() == m.n_resources,
                  "invalid cross-feeding dimensions");
  const std::size_t S = m.n_species;
  const std::size_t M = m.n_resources;
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end / dt));

  std::vector<double> N = N0;
  std::vector<double> R = R0_init;
  std::vector<double> dN1(S), dR1(M), dN2(S), dR2(M), dN3(S), dR3(M), dN4(S), dR4(M), Nt(S), Rt(M);

  auto rhs = [&](const std::vector<double>& Nv, const std::vector<double>& Rv,
                 std::vector<double>& dN, std::vector<double>& dR) {
    for (std::size_t i = 0; i < S; ++i) {
      double growth = 0.0;
      for (std::size_t a = 0; a < M; ++a) {
        growth += (1.0 - m.leakage_l[a]) * m.energy_w[a] * m.uptake_c[i][a] * std::max(0.0, Rv[a]);
      }
      dN[i] = std::max(0.0, Nv[i]) * (growth - m.maintenance_m[i]);
    }
    for (std::size_t a = 0; a < M; ++a) {
      double cons = 0.0;
      for (std::size_t i = 0; i < S; ++i) cons += m.uptake_c[i][a] * std::max(0.0, Nv[i]) * std::max(0.0, Rv[a]);
      double sec = 0.0;
      for (std::size_t b = 0; b < M; ++b) {
        if (m.leakage_l[b] <= 0.0 || m.cross_feed_D[a][b] <= 0.0) continue;
        double flux_b = 0.0;
        for (std::size_t i = 0; i < S; ++i) flux_b += m.uptake_c[i][b] * std::max(0.0, Nv[i]) * std::max(0.0, Rv[b]);
        sec += m.cross_feed_D[a][b] * m.leakage_l[b] * (m.energy_w[b] / m.energy_w[a]) * flux_b;
      }
      dR[a] = (m.supply_R0[a] - Rv[a]) / m.dilution_tau[a] - cons + sec;
    }
  };

  for (std::size_t step = 0; step < steps; ++step) {
    rhs(N, R, dN1, dR1);
    for (std::size_t i = 0; i < S; ++i) Nt[i] = std::max(0.0, N[i] + 0.5 * dt * dN1[i]);
    for (std::size_t a = 0; a < M; ++a) Rt[a] = std::max(0.0, R[a] + 0.5 * dt * dR1[a]);
    rhs(Nt, Rt, dN2, dR2);
    for (std::size_t i = 0; i < S; ++i) Nt[i] = std::max(0.0, N[i] + 0.5 * dt * dN2[i]);
    for (std::size_t a = 0; a < M; ++a) Rt[a] = std::max(0.0, R[a] + 0.5 * dt * dR2[a]);
    rhs(Nt, Rt, dN3, dR3);
    for (std::size_t i = 0; i < S; ++i) Nt[i] = std::max(0.0, N[i] + dt * dN3[i]);
    for (std::size_t a = 0; a < M; ++a) Rt[a] = std::max(0.0, R[a] + dt * dR3[a]);
    rhs(Nt, Rt, dN4, dR4);
    for (std::size_t i = 0; i < S; ++i) N[i] = std::max(0.0, N[i] + (dt / 6.0) * (dN1[i] + 2.0 * dN2[i] + 2.0 * dN3[i] + dN4[i]));
    for (std::size_t a = 0; a < M; ++a) R[a] = std::max(0.0, R[a] + (dt / 6.0) * (dR1[a] + 2.0 * dR2[a] + 2.0 * dR3[a] + dR4[a]));
  }

  CrossFeedingResult out;
  out.final_species = N;
  out.final_resources = R;
  for (double ni : N) {
    if (ni > 1e-4) ++out.surviving_species;
  }
  return out;
}

}  // namespace microbiology::communities
