// Nested choices beneath a workplace, e.g. several transport modes.
// A change in generalized cost delta maps to exp(-coefficient * delta).
#pragma once

#include "city.hpp"

namespace economics::commuting {

struct Mode {
  Table workers, utility_hat; // benchmark counts by pair, mode-specific utility multiplier
};

struct ModeChoice {
  Table workers, commute_hat; // aggregate over modes, ready for Group and Scenario
  Table penalty;              // KL(mode shares || baseline) / mode_scale for every surviving pair
  Tables share;               // post-change mode probabilities given each pair

  Tables allocate(const Table& flows) const {
    const auto m = flows.rows, n = flows.cols;
    detail::require(detail::shape(flows, m, n) && !share.empty(), "commuting: invalid flows for mode assignment");
    auto results = share;
    for (auto& s : results)
      detail::require(detail::shape(s, m, n), "commuting: mode table shape mismatch");
    for (std::size_t p = 0; p < flows.a.size(); ++p) {
      double sum = 0;
      for (auto& s : results) {
        detail::require(detail::nonnegative(s.a[p]), "commuting: invalid mode share");
        sum += s.a[p];
        s.a[p] *= flows.a[p];
      }
      detail::require(detail::nonnegative(flows.a[p]) && (!flows.a[p] || std::abs(sum - 1) < 1.e-10),
                      "commuting: positive flows require an open pair and normalized mode shares");
    }
    return results;
  }
};

// Marginalize over modes holding their costs fixed. With no surviving
// modes, close the pair. A missing observation cannot create support.
inline ModeChoice mode_choice(std::span<const Mode> modes, double mode_scale, double job_scale) {
  using namespace detail;
  require(!modes.empty() && positive(job_scale) && positive(mode_scale) && mode_scale >= job_scale,
          "commuting: modes require a positive scale at least as large as the workplace scale");
  const auto m = modes.front().workers.rows, n = modes.front().workers.cols;
  for (const auto& a : modes)
    require(shape(a.workers, m, n) && shape(a.utility_hat, m, n), "commuting: inconsistent mode tables");
  ModeChoice out{Table(m, n), Table(m, n), Table(m, n), Tables(modes.size(), Table(m, n))};
  Vector count(modes.size()), gain(modes.size());
  for (std::size_t p = 0; p < m * n; ++p) {
    bool reachable = false;
    for (std::size_t d = 0; d < modes.size(); ++d) {
      const double c = count[d] = modes[d].workers.a[p], u = modes[d].utility_hat.a[p];
      require(nonnegative(c) && nonnegative(u), "commuting: invalid mode count or utility multiplier");
      gain[d] = u > 0 ? std::log(u) : -std::numeric_limits<double>::infinity();
      reachable |= c > 0 && u > 0;
      out.workers.a[p] += c;
    }
    finite(out.workers.a[p]);
    if (!reachable) continue;
    const auto modes_at_pair = choose(count, gain, mode_scale);
    out.penalty.a[p] = modes_at_pair.penalty;
    out.commute_hat.a[p] = resolved(std::exp(modes_at_pair.value));
    for (std::size_t d = 0; d < modes.size(); ++d)
      out.share[d].a[p] = modes_at_pair.share[d];
  }
  return out;
}
} // namespace economics::commuting
