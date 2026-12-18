// Equal-size blocks. Refit the full kinetic model for each deletion, so
// changes to a transition matrix and its invariant measure are coupled.
#pragma once

#include "model.hpp"

namespace molecular_science::kinetics {

struct Jackknife {
  Vector estimate, deletion_mean, standard_error;
  Matrix covariance;
  std::vector<Vector> deletions;
};

template <class Observable>
Jackknife jackknife(std::span<const Matrix> blocks, double interval, Observable observable,
                    Constraint constraint = Constraint::detailed_balance) {
  detail::require(blocks.size() >= 3, "at least three independently deletable blocks required");
  const auto n = blocks.front().n;
  detail::size(n);
  Matrix total(n);
  long double weight = 0;
  for (const auto& c : blocks) {
    detail::weights(c);
    detail::require(c.n == n, "block count dimension");
    auto w = std::accumulate(c.a.begin(), c.a.end(), 0.L);
    if (!weight) weight = w;
    detail::require(w > 0 && std::isfinite(w) && std::abs(w - weight) <= 1.e-12L * weight,
                    "expected equal positive block weights");
    total = total + c;
  }
  Jackknife out;
  out.estimate = observable(fit(total, interval, constraint).model);
  const auto m = out.estimate.size();
  detail::size(m);
  for (auto v : out.estimate)
    detail::finite(v);
  out.covariance = Matrix(m);
  out.deletion_mean.resize(m);
  out.standard_error.resize(m);
  const auto count = blocks.size();
  for (const auto& c : blocks) {
    auto values = observable(fit(total - c, interval, constraint).model);
    detail::require(values.size() == m, "inconsistent observable size");
    for (std::size_t i = 0; i < m; ++i)
      out.deletion_mean[i] += detail::finite(values[i]) / count;
    out.deletions.push_back(std::move(values));
  }
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t j = 0; j <= i; ++j) {
      long double sum = 0;
      for (const auto& v : out.deletions)
        sum += (static_cast<long double>(v[i]) - out.deletion_mean[i]) * (v[j] - out.deletion_mean[j]);
      out.covariance(i, j) = out.covariance(j, i) = detail::finite(sum * (count - 1) / count);
    }
    out.standard_error[i] = std::sqrt(out.covariance(i, i));
  }
  return out;
}

} // namespace molecular_science::kinetics
