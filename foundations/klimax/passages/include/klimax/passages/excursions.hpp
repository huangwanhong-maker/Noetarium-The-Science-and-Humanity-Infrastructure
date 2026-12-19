#pragma once

#include <klimax/passages/paths.hpp>

namespace klimax::passages {

struct Excursions {
  Vector count;    // Probability of 0, 1, ... completed passages.
  Vector duration; // Expected number completed with each duration, in steps.
  Vector returned; // Expected unsuccessful departures by duration until next A.
  Vector pending;  // Probability of an unfinished excursion by age at T.
  double mean = 0, variance = 0;
};

// A marks the most recent visit to the source. An A-B transition clears
// this memory. Consecutive visits in A reset the clock without departing.
inline Excursions excursions(const Chain& chain, const Partition& sets) {
  detail::check(chain, sets);
  const auto n = sets.size(), h = chain.step.size(), bins = (h + 1) / 2 + 1;
  Excursions out{Vector(bins), Vector(h + 1), Vector(h + 1), Vector(h + 1)};
  // Count and elapsed time are separate marginal recursions. The joint law
  // would need an extra factor of h in storage and in running time.
  Table clear(bins, Vector(n)), armed = clear, ages(h + 1, Vector(n));
  for (std::size_t i = 0; i < n; ++i) {
    if (sets[i] == Region::source)
      ages[0][i] = armed[0][i] = chain.initial[i];
    else
      clear[0][i] = chain.initial[i];
  }
  for (std::size_t t = 0; t < h; ++t) {
    const auto& p = chain.step[t];
    Table free_next(bins, Vector(n)), armed_next = free_next;
    for (std::size_t k = 0; k <= (t + 1) / 2; ++k) {
      auto a = detail::push(armed[k], p), b = detail::push(clear[k], p);
      for (std::size_t j = 0; j < n; ++j) {
        if (sets[j] == Region::source)
          armed_next[k][j] += a[j] + b[j];
        else if (sets[j] == Region::target) {
          free_next[k][j] += b[j];
          // The last attainable count at an odd time ends in B.
          if (a[j] > 0) free_next.at(k + 1)[j] += a[j];
        } else {
          armed_next[k][j] += a[j];
          free_next[k][j] += b[j];
        }
      }
    }
    clear.swap(free_next);
    armed.swap(armed_next);
    // Update from oldest to youngest to reuse storage.
    for (std::size_t u = t + 1; u > 0; --u) {
      auto q = detail::push(ages[u - 1], p);
      for (std::size_t j = 0; j < n; ++j) {
        if (sets[j] == Region::target) out.duration[u] += q[j];
        if (sets[j] == Region::source && u > 1) out.returned[u] += q[j];
        ages[u][j] = sets[j] == Region::interior ? q[j] : 0;
      }
    }
    std::ranges::fill(ages[0], 0.);
    for (const auto& law : armed)
      for (std::size_t i = 0; i < n; ++i)
        if (sets[i] == Region::source) ages[0][i] += law[i];
  }
  for (std::size_t k = 0; k < bins; ++k) {
    for (std::size_t i = 0; i < n; ++i)
      out.count[k] += armed[k][i] + clear[k][i];
    out.mean += k * out.count[k];
  }
  for (std::size_t k = 0; k < bins; ++k)
    out.variance += (k - out.mean) * (k - out.mean) * out.count[k];
  for (std::size_t u = 1; u <= h; ++u)
    out.pending[u] = std::accumulate(ages[u].begin(), ages[u].end(), 0.);
  return out;
}

} // namespace klimax::passages
