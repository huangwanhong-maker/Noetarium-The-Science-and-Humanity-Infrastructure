// Conditional random assignment. Shuffle group labels among jobs from
// each home independently, holding the home-group and OD tables fixed.
#pragma once
#include <urban/segregation/segregation.hpp>
#include <cstdint>

namespace urban::segregation {
namespace detail {
using Count = std::uint64_t;

// E[X log(X / mean)] for X ~ Hypergeometric(N,K,n).
// Summing x log(x / mean) - x + mean instead avoids cancellation across tails.
// Anchor the PMF at its mode, walk to both ends by ratios, then normalize.
inline long double expected_cell(Count N, Count K, Count n, Index& remaining) {
  const Count lo = n > N - K ? n - (N - K) : 0, hi = std::min(K, n);
  if (lo == hi) return 0;
  if (hi - lo + 1 > remaining) throw std::length_error("segregation: hypergeometric support budget exhausted");
  remaining -= static_cast<Index>(hi - lo + 1);
  auto mode = std::clamp(static_cast<Count>((static_cast<long double>(K + 1) * (n + 1)) / (N + 2)), lo, hi);
  long double mean = static_cast<long double>(K) * n / N;
  auto deviance = [mean](Count x) {
    if (!x) return mean;
    long double u = (x - mean) / mean;
    if (std::abs(u) < 1.e-4L) return mean * u * u * (.5L + u * (-1.L / 6 + u * (1.L / 12 + u * (-1.L / 20 + u / 30))));
    if (u < -.5L) return x * std::log(x / mean) - x + mean;
    return x * std::log1p(u) - (x - mean);
  };
  long double weight = 1, total = 1, score = deviance(mode);
  for (Count x = mode; x < hi; ++x) {
    weight *= (static_cast<long double>(K - x) * (n - x)) / (static_cast<long double>(x + 1) * (N - K - (n - x) + 1));
    total += weight;
    score += weight * deviance(x + 1);
  }
  weight = 1;
  for (Count x = mode; x > lo; --x) {
    weight *= (static_cast<long double>(x) * (N - K - (n - x))) / (static_cast<long double>(K - x + 1) * (n - x + 1));
    total += weight;
    score += weight * deviance(x - 1);
  }
  return score / total;
}
inline long double group_covariance(const Margins& m, Index o, Index g, Index h) {
  long double p = static_cast<long double>(m.home(o, g)) / m.residents[o];
  long double q = static_cast<long double>(m.home(o, h)) / m.residents[o];
  return p * ((g == h ? 1.L : 0.L) - q);
}
} // namespace detail

struct Assignment {
  double observed = 0, expected = 0, excess = 0; // conditional information in nats
  Values expected_by_home;
  Table expected_exposure; // E[workplace exposure] with replacement
  Index terms = 0;         // support points summed in nondegenerate cells
};

inline Assignment assignment(const Flows& f, Index max_terms = 10000000) {
  auto m = margins(f, true);
  auto s = sorting(f);
  auto remaining = max_terms;
  Assignment result;
  result.observed = s.work_given_home;
  result.expected_by_home.resize(f.homes);
  auto groups = f.cells.cols;
  result.expected_exposure = detail::table(groups, groups);
  std::vector<long double> values(result.expected_exposure.a.size()), bias(f.homes);
  for (Index d = 0; d < f.works; ++d)
    if (m.jobs[d] > 0) {
      std::vector<long double> pairs(values.size()), previous(groups), current(groups);
      for (Index o = 0; o < f.homes; ++o)
        if (m.od(o, d) > 0) {
          auto N = static_cast<detail::Count>(m.residents[o]), n = static_cast<detail::Count>(m.od(o, d));
          // Count ordered pairs directly. Distinct homes are independent.
          // Within one home, count self pairs and draws without replacement.
          for (Index g = 0; g < groups; ++g) {
            bias[o] += detail::expected_cell(N, static_cast<detail::Count>(m.home(o, g)), n, remaining);
            current[g] = static_cast<long double>(n) * m.home(o, g) / N;
          }
          for (Index g = 0; g < groups; ++g)
            for (Index h = 0; h < groups; ++h) {
              long double same = g == h ? current[g] : 0.L;
              if (n > 1 && current[g] > 0) same += current[g] * (n - 1) * (m.home(o, h) - (g == h ? 1. : 0.)) / (N - 1);
              pairs[g * groups + h] += same + current[g] * previous[h] + current[h] * previous[g];
            }
          for (Index g = 0; g < groups; ++g)
            previous[g] += current[g];
        }
      for (Index g = 0; g < groups; ++g)
        for (Index h = 0; h < groups; ++h) {
          auto j = g * groups + h;
          values[j] += pairs[j] / m.jobs[d] / m.groups[g];
        }
    }
  for (Index i = 0; i < values.size(); ++i)
    result.expected_exposure.a[i] = detail::finite(values[i]);
  for (Index o = 0; o < f.homes; ++o) {
    result.expected_by_home[o] = detail::finite(bias[o] / m.total);
    result.expected += result.expected_by_home[o];
  }
  result.excess = result.observed - result.expected;
  result.terms = max_terms - remaining;
  return result;
}

struct CostMoments {
  Values observed, expected; // mean signed cost per job by group
  Table covariance;          // exact assignment covariance of the group means
};

// Finite-population covariance for arbitrary signed, fixed OD scores.
// Within each home, labels at two distinct slots have covariance -C/(N-1)
// with C the single-slot covariance diag(p)-p p^T.
inline CostMoments assignment_cost(const Flows& f, const Table& cost) {
  auto m = margins(f, true);
  detail::shape(cost);
  detail::require(cost.rows == f.homes && cost.cols == f.works, "segregation: cost must match the OD table");
  for (double x : cost.a)
    detail::require(std::isfinite(x), "segregation: nonfinite cost");
  auto groups = f.cells.cols;
  CostMoments out{Values(groups), Values(groups), detail::table(groups, groups)};
  std::vector<long double> a(groups), b(groups), c(out.covariance.a.size());
  for (Index o = 0; o < f.homes; ++o)
    if (m.residents[o] > 0) {
      // Center before summing to preserve small costs on a large common baseline.
      Index first = 0;
      while (m.od(o, first) == 0)
        ++first;
      const long double anchor = cost(o, first);
      long double mean = 0, ss = 0;
      for (Index d = 0; d < f.works; ++d)
        if (m.od(o, d) > 0) {
          auto w = static_cast<long double>(cost(o, d));
          mean += (w - anchor) * m.od(o, d);
          for (Index g = 0; g < groups; ++g)
            a[g] += w * f(o, d, g);
        }
      mean /= m.residents[o];
      for (Index d = 0; d < f.works; ++d)
        if (m.od(o, d) > 0) {
          const long double delta = (cost(o, d) - anchor) - mean;
          ss += m.od(o, d) * delta * delta;
        }
      for (Index g = 0; g < groups; ++g) {
        b[g] += (anchor + mean) * m.home(o, g);
        if (m.residents[o] > 1)
          for (Index h = 0; h < groups; ++h)
            c[g * groups + h] += ss * (m.residents[o] / (m.residents[o] - 1)) * detail::group_covariance(m, o, g, h);
      }
    }
  for (Index g = 0; g < groups; ++g) {
    out.observed[g] = detail::finite(a[g] / m.groups[g]);
    out.expected[g] = detail::finite(b[g] / m.groups[g]);
    for (Index h = 0; h < groups; ++h)
      out.covariance(g, h) = detail::finite(c[g * groups + h] / m.groups[g] / m.groups[h]);
  }
  return out;
}
} // namespace urban::segregation
