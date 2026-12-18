// Population-weighted exposure to overlapping local environments.
// A row of the kernel specifies which context one focal place sees.
// Such averaging need not preserve the marginal group distribution.
#pragma once
#include <urban/segregation/segregation.hpp>

namespace urban::segregation {
enum class Shape { uniform, biweight };

// Distances may be asymmetric and +infinity denotes an unreachable pair.
inline Table proximity(const Table& distance, double radius, Shape shape = Shape::uniform) {
  detail::shape(distance);
  detail::require(distance.rows == distance.cols && std::isfinite(radius) && radius > 0,
                  "segregation: proximity needs square distances and a positive finite radius");
  auto kernel = detail::table(distance.rows, distance.cols);
  for (Index a = 0; a < distance.a.size(); ++a) {
    auto d = distance.a[a];
    detail::require(d >= 0, "segregation: invalid distance");
    if (d > radius) continue;
    double u = d / radius, w = 1 - u * u;
    kernel.a[a] = shape == Shape::uniform ? 1. : w * w;
  }
  return kernel;
}

struct Environment {
  Table composition, exposure; // focal place by group, focal group by context group
  Values local, average;       // focal KL values, population-weighted mean context
  double divergence = 0, variation = 0, shift = 0, same_group = 0;
};

inline Environment environment(const Table& counts, const Table& kernel) {
  auto m = detail::margins(counts);
  detail::shape(kernel);
  auto n = counts.rows, groups = counts.cols;
  detail::require(kernel.rows == n && kernel.cols == n, "segregation: kernel must index the same places");
  for (double w : kernel.a)
    detail::require(std::isfinite(w) && w >= 0, "segregation: invalid context weight");
  Environment out{detail::table(n, groups), detail::table(groups, groups), Values(n), Values(groups)};
  for (Index i = 0; i < n; ++i)
    if (m.row[i] > 0) {
      std::vector<long double> v(groups);
      long double total = 0;
      double scale = 0;
      for (Index j = 0; j < n; ++j)
        if (m.row[j] > 0) scale = std::max(scale, kernel(i, j));
      detail::require(scale > 0, "segregation: no context at a populated focal place");
      for (Index j = 0; j < n; ++j)
        if (kernel(i, j) > 0 && m.row[j] > 0) {
          long double w = static_cast<long double>(kernel(i, j)) / scale;
          for (Index h = 0; h < groups; ++h)
            v[h] += w * counts(j, h);
          total += w * m.row[j];
        }
      long double info = 0;
      for (Index h = 0; h < groups; ++h)
        if (v[h] > 0) {
          long double q = v[h] / total;
          double local = detail::finite(q);
          if (!local) throw std::overflow_error("segregation: local share underflow");
          out.composition(i, h) = local;
          out.average[h] += local * (m.row[i] / m.total);
          info += q * std::log(q * m.total / m.column[h]);
          for (Index g = 0; g < groups; ++g)
            out.exposure(g, h) += local * (counts(i, g) / m.column[g]);
        }
      out.local[i] = std::max(0., detail::finite(info));
      out.divergence += out.local[i] * (m.row[i] / m.total);
    }
  long double shift = 0, variation = 0;
  for (Index h = 0; h < groups; ++h) {
    long double mean = out.average[h];
    if (mean > 0) shift += mean * std::log(mean * m.total / m.column[h]);
    out.same_group += out.exposure(h, h) * (m.column[h] / m.total);
    for (Index i = 0; i < n; ++i)
      if (out.composition(i, h) > 0) {
        long double q = out.composition(i, h);
        variation += q * m.row[i] / m.total * std::log(q / mean);
      }
  }
  out.variation = std::max(0., detail::finite(variation));
  out.shift = std::max(0., detail::finite(shift));
  return out;
}
} // namespace urban::segregation
