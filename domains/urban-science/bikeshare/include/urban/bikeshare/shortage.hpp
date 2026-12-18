// Distribution of the total count of denied individual requests, both
// directions combined. Retain overflow probability and first excess moment.
#pragma once
#include "snapshots.hpp"
#include <optional>

namespace urban::bikeshare {
struct LossLaw {
  Series mass;       // 0, ..., K-1, then P(loss >= K)
  double excess = 0; // E[(loss-K)_+]

  double mean() const {
    detail::Real m = excess;
    for (std::size_t j = 1; j < mass.size(); ++j)
      m += detail::Real(mass[j]) * j;
    return detail::number(m);
  }

  // Mean over the worst 1-level fraction, taking partial probability at an
  // atom. A tail lying within the aggregate overflow bin is unresolved.
  std::optional<double> expected_shortfall(double level) const {
    detail::require(level >= 0 && level < 1 && mass.size() > 1, "bikeshare: invalid shortfall level or count support");
    detail::Real tail = 1 - detail::Real(level), remaining = tail, integral = excess;
    if (mass.back() > tail) return std::nullopt;
    for (std::size_t k = mass.size(); k-- > 0 && remaining > 0;) {
      auto amount = std::min(remaining, detail::Real(mass[k]));
      integral += amount * k;
      remaining -= amount;
    }
    return detail::number(integral / tail);
  }
};

// Forward, unlike the all-start reward calculation. Given a compound
// arrival, propagate (stock, min(K,loss)) and integrate the excess increment
// on the same transition. A request that leaves stock unchanged still counts.
inline LossLaw shortage(std::size_t c, std::size_t initial, std::span<const Period> schedule, std::size_t threshold) {
  using namespace detail;
  capacity(c);
  require(initial <= c && !schedule.empty(), "bikeshare: invalid opening stock or horizon");
  require(threshold > 0 && threshold < std::vector<Real>{}.max_size() / (c + 1),
          "bikeshare: positive, representable loss threshold required");
  auto bins = threshold + 1, n = (c + 1) * bins;
  std::vector<Real> law(n), next(n), aggregate(n);
  law[initial * bins] = 1;
  Real excess = 0;
  for (const auto& period : schedule) {
    Clock clock(period);
    if (clock.events == 0) continue;
    require(clock.events <= 1e6L, "bikeshare: split periods above one million expected arrivals");
    auto slices = static_cast<std::size_t>(std::ceil(clock.events / 32));
    Real mu = clock.events / slices;
    auto last = threshold + static_cast<std::size_t>(terms(mu));
    for (std::size_t slice = 0; slice < slices; ++slice) {
      std::fill(aggregate.begin(), aggregate.end(), 0);
      Real expected = 0, weight = std::exp(-mu);
      for (std::size_t k = 0; k <= last; ++k) {
        for (std::size_t j = 0; j < n; ++j)
          aggregate[j] += weight * law[j];
        expected += weight * excess;
        if (k == last || weight == 0) break;
        std::fill(next.begin(), next.end(), 0);
        for (std::size_t i = 0; i <= c; ++i)
          for (const auto& m : clock.moves) {
            const auto s = step(m, i, c);
            // Use integer differences for the bin update, also for large batches.
            const auto used = s.to >= i ? s.to - i : i - s.to;
            const auto denied = m.count - used;
            for (std::size_t j = 0; j < bins; ++j) {
              auto prob = law[i * bins + j] * m.p;
              auto increment = std::min(denied, threshold - j);
              next[s.to * bins + j + increment] += prob;
              excess += prob * (denied - increment);
            }
          }
        law.swap(next);
        weight *= mu / (k + 1);
      }
      law.swap(aggregate);
      excess = expected;
    }
  }
  LossLaw out{Series(bins), number(excess)};
  for (std::size_t j = 0; j < bins; ++j) {
    Real p = 0;
    for (std::size_t i = 0; i <= c; ++i)
      p += law[i * bins + j];
    out.mass[j] = probability(p);
  }
  return out;
}

inline LossLaw shortage(const Belief& b, std::size_t initial, double hours, std::size_t threshold,
                        double batched_share = 0, std::size_t size = 3) {
  using namespace detail;
  belief(b);
  LossLaw result;
  for (const auto& h : b.posterior)
    if (h.mass > 0) {
      auto law = shortage(b.capacity, initial, std::array{period(hours, h.rate, batched_share, size)}, threshold);
      if (result.mass.empty()) result.mass.resize(law.mass.size());
      for (std::size_t j = 0; j < law.mass.size(); ++j)
        result.mass[j] += h.mass * law.mass[j];
      result.excess = number(Real(result.excess) + Real(h.mass) * law.excess);
    }
  return result;
}
} // namespace urban::bikeshare
