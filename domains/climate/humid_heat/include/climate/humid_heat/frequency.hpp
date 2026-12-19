#pragma once

#include <climate/humid_heat/thermo.hpp>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace climate::humid_heat {

// Joint thresholds (both inclusive). Leave dry at zero for a wet-bulb-only event.
struct Threshold {
  double wet;
  double dry = 0;
};
enum class Moisture { relative_humidity, vapour_pressure };

namespace detail {
inline void validate(Threshold c, Moisture m) {
  if (!(c.wet >= 0 && c.wet <= 60 && c.dry >= 0 && c.dry <= 60))
    throw std::invalid_argument("thresholds in [0,60] C required");
  if (m != Moisture::relative_humidity && m != Moisture::vapour_pressure)
    throw std::invalid_argument("unknown moisture coordinate");
}

// A dry, cool combination can have an ice-branch wet bulb: classify
// relative to a nonnegative threshold without extrapolating the liquid law.
struct Receiver {
  double t, p, s;
  double lhs, d;
  Receiver(Air a, Threshold c)
      : t(a.dry), p(a.pressure), s(saturation(t)), lhs(latent(c.wet) * ratio(saturation(c.wet), p) - 1.006 * (t - c.wet)),
        d(vapour(t, c.wet)) {}
  bool hit(double donor, Threshold c, Moisture m) const {
    if (t < c.wet || t < c.dry) return false;
    const double e = m == Moisture::relative_humidity ? s * (donor / 100) : donor;
    if (e == s) return true;
    if (t == c.wet) return false;
    const double r = ratio(e, p);
    const double f = lhs - d * r;
    // Keep an exact threshold taken from evaluate() inclusive even if
    // the last bit of a bracketed root lies above the zero of F.
    if (std::abs(f) < 1e-9) {
      if (residual(t, p, r, 0) > 0) return false;
      return solve(t, p, r) >= c.wet;
    }
    return f < 0;
  }
};
struct Table {
  std::vector<Receiver> rows;
  std::vector<double> donors;
  Table(std::span<const Air> data, Threshold c, Moisture m) {
    validate(c, m);
    if (data.empty()) throw std::invalid_argument("no observations");
    for (Air a : data) {
      validate(a);
      rows.emplace_back(a, c);
      donors.push_back(m == Moisture::relative_humidity ? a.rh : rows.back().s * (a.rh / 100));
    }
  }
  // Permissible donors for a row may be restricted to its time slot.
  void admissible(std::size_t slots, Moisture m) const {
    if (m != Moisture::vapour_pressure) return;
    for (std::size_t j = 0; j < slots; j++) {
      double lo = rows[j].s, hi = donors[j];
      for (std::size_t i = j + slots; i < rows.size(); i += slots) {
        lo = std::min(lo, rows[i].s);
        hi = std::max(hi, donors[i]);
      }
      if (hi > lo) throw std::domain_error("a potential pairing implies supersaturation");
    }
  }
};
} // namespace detail

inline bool exceeds(Air x, Threshold c) {
  constexpr auto m = Moisture::relative_humidity;
  detail::validate(x);
  detail::validate(c, m);
  return detail::Receiver(x, c).hit(x.rh, c, m);
}

struct Frequency {
  std::size_t observations = 0, certain = 0, observed = 0, possible = 0;
};

// A deterministic envelope for the number of events, *not* a sampling interval.
inline Frequency frequency(std::span<const Air> data, Threshold c, Tolerance u = {}) {
  if (data.empty()) throw std::invalid_argument("no observations");
  if (!(u.dry >= 0 && u.rh >= 0 && std::isfinite(u.rh) && u.pressure >= 0))
    throw std::invalid_argument("nonnegative finite tolerances required");
  Frequency f;
  f.observations = data.size();
  for (Air a : data) {
    f.observed += exceeds(a, c);
    f.certain += exceeds({a.dry - u.dry, std::max(0., a.rh - u.rh), a.pressure - u.pressure}, c);
    f.possible += exceeds({a.dry + u.dry, std::min(100., a.rh + u.rh), a.pressure + u.pressure}, c);
  }
  return f;
}

struct Pairings {
  std::size_t observations = 0, observed = 0, least = 0, most = 0;
  double mean = 0, variance = 0;
};

// Exact extrema and random matching moments without a quadratic matrix.
// Match the n moisture readings one-to-one to the n fixed (T, p) rows.
// Repeated donor values retain their sampling multiplicity.
inline Pairings pairings(std::span<const Air> data, Threshold c, Moisture m) {
  detail::Table table(data, c, m);
  table.admissible(1, m);
  const std::size_t n = data.size();
  Pairings result;
  result.observations = n;
  for (std::size_t i = 0; i < n; i++)
    result.observed += table.rows[i].hit(table.donors[i], c, m);
  std::sort(table.donors.begin(), table.donors.end());
  // The binary event matrix is a staircase. k_i columns miss before row i starts hitting.
  std::vector<std::size_t> k;
  k.reserve(n);
  for (const auto& row : table.rows) {
    auto start =
        std::partition_point(table.donors.begin(), table.donors.end(), [&](double h) { return !row.hit(h, c, m); });
    k.push_back(static_cast<std::size_t>(start - table.donors.begin()));
  }
  std::sort(k.begin(), k.end());
  std::size_t next = 0, misses = 0;
  long double total = 0, sum_k = 0, sum_diff = 0, sum_weighted = 0, pairs = 0;
  for (std::size_t i = 0; i < n; i++) {
    next = std::max(next, k[i]);
    if (next < n) {
      ++next;
      ++result.most;
    }
    if (misses < k[i]) ++misses;
    total += n - k[i];
    // Pairwise form of the squared norm after double centering:
    // sum_{j<i} d(n-d), d=k_i-k_j. Accumulate nonnegative pieces
    // d*k_j and d*(n-k_i) instead of subtracting nearly equal sums.
    long double delta = i == 0 ? 0 : k[i] - k[i - 1];
    sum_diff += delta * i;
    sum_weighted += delta * sum_k;
    pairs += sum_weighted + sum_diff * (n - k[i]);
    sum_k += k[i];
  }
  result.least = n - misses;
  result.mean = static_cast<double>(total / n);
  if (n > 1) result.variance = static_cast<double>(pairs / n / n / (n - 1));
  return result;
}

struct BlockDistribution {
  int observed, first; // score "first+i" occurs counts[i] times
  std::vector<std::uint64_t> counts;
  std::uint64_t permutations;
  double mean, variance;
  int last() const { return first + static_cast<int>(counts.size()) - 1; }
  double at_least(int score) const {
    if (score <= first) return 1;
    if (score > last()) return 0;
    const auto sum = std::accumulate(counts.begin() + (score - first), counts.end(), std::uint64_t{0});
    return static_cast<double>(sum) / static_cast<double>(permutations);
  }
};

namespace detail {
// Permanent of the polynomial matrix z^score(i,j), by subsets of
// already-used donor blocks. Negative powers use a fixed offset.
inline BlockDistribution distribution(std::span<const int> score, std::size_t n, std::size_t slots, bool paired) {
  const std::size_t states = std::size_t{1} << n;
  const int limit = static_cast<int>(n * slots);
  const int offset = paired ? limit : 0;
  const int width = limit + offset + 1;
  std::vector<std::uint64_t> mass(states * width);
  mass[offset] = 1;
  for (std::size_t used = 0; used + 1 < states; used++) {
    const int i = std::popcount(used);
    const int end = i * static_cast<int>(slots);
    const auto src = mass.begin() + used * width;
    for (std::size_t j = 0; j < n; j++) {
      const std::size_t bit = std::size_t{1} << j;
      if (used & bit) continue;
      auto dst = mass.begin() + (used | bit) * width;
      const int change = score[i * n + j];
      for (int k = paired ? -end : 0; k <= end; k++)
        dst[offset + k + change] += src[offset + k];
    }
  }
  auto start = mass.end() - width, stop = mass.end();
  while (*start == 0)
    ++start;
  while (*(stop - 1) == 0)
    --stop;
  BlockDistribution r{0, static_cast<int>(start - (mass.end() - width)) - offset, {start, stop}, 0, 0, 0};
  for (std::size_t i = 0; i < n; i++)
    r.observed += score[i * n + i];
  long double moment = 0, variance = 0;
  for (std::size_t k = 0; k < r.counts.size(); k++) {
    r.permutations += r.counts[k];
    moment += (r.first + static_cast<int>(k)) * static_cast<long double>(r.counts[k]);
  }
  moment /= r.permutations;
  for (std::size_t k = 0; k < r.counts.size(); k++) {
    const long double dev = r.first + static_cast<int>(k) - moment;
    variance += dev * dev * r.counts[k];
  }
  r.mean = static_cast<double>(moment);
  r.variance = static_cast<double>(variance / r.permutations);
  return r;
}
inline void check_shape(std::size_t n, std::size_t blocks, std::size_t ref_size) {
  if (blocks == 0 || blocks > 13 || n == 0 || n % blocks != 0 || (ref_size != 0 && ref_size != n))
    throw std::invalid_argument("need 1 to 13 equal-length, nonempty, aligned blocks");
  // 13! fits uint64_t. Limit scratch to 2^24 integer coefficients.
  if (n > (((std::size_t{1} << (24 - blocks)) - 1) / (ref_size ? 2 : 1)))
    throw std::length_error("panel exceeds the exact permutation workspace");
}
} // namespace detail

// A rectangular panel in block-major order. Compare unlike sites by
// passing reference with identical alignment: each permutation moves
// both sites' moisture traces together, scoring data minus reference.
inline BlockDistribution block_pairings(std::span<const Air> data, std::size_t blocks, Threshold c, Moisture m,
                                        std::span<const Air> reference = {}) {
  detail::check_shape(data.size(), blocks, reference.size());
  const bool paired = !reference.empty();
  const std::size_t slots = data.size() / blocks;
  std::vector<int> score(blocks * blocks);
  auto accumulate = [&](std::span<const Air> input, int sign) {
    const detail::Table table(input, c, m);
    table.admissible(slots, m);
    for (std::size_t i = 0; i < blocks; i++)
      for (std::size_t j = 0; j < blocks; j++)
        for (std::size_t t = 0; t < slots; t++)
          if (table.rows[i * slots + t].hit(table.donors[j * slots + t], c, m)) score[i * blocks + j] += sign;
  };
  accumulate(data, 1);
  if (paired) accumulate(reference, -1);
  return detail::distribution(score, blocks, slots, paired);
}

struct ClockDistribution {
  int observed = 0, first = 0;
  std::vector<long double> probability{1};
  long double mean = 0, variance = 0;
  int last() const { return first + static_cast<int>(probability.size()) - 1; }
  long double at_least(int score) const {
    if (score <= first) return 1;
    if (score > last()) return 0;
    return std::min(1.L, std::accumulate(probability.begin() + (score - first), probability.end(), 0.L));
  }
};

// Same input layout as block_pairings, but draw a fresh permutation at
// each within-block clock time. Convolve site differences only *after*
// the aligned stations have been paired within that time.
inline ClockDistribution clock_pairings(std::span<const Air> data, std::size_t blocks, Threshold c, Moisture m,
                                        std::span<const Air> reference = {}) {
  detail::check_shape(data.size(), blocks, reference.size());
  if (data.size() > 8192) throw std::length_error("panel exceeds direct convolution limit");
  const std::size_t slots = data.size() / blocks;
  std::vector<Air> panel(blocks), ref(reference.empty() ? 0 : blocks);
  ClockDistribution out;
  for (std::size_t t = 0; t < slots; t++) {
    for (std::size_t d = 0; d < blocks; d++) {
      panel[d] = data[d * slots + t];
      if (!reference.empty()) ref[d] = reference[d * slots + t];
    }
    const auto dist = block_pairings(panel, blocks, c, m, ref);
    out.observed += dist.observed;
    out.first += dist.first;
    out.mean += dist.mean;
    out.variance += dist.variance;
    if (dist.counts.size() == 1) continue;
    std::vector<long double> result(out.probability.size() + dist.counts.size() - 1);
    for (std::size_t i = 0; i < dist.counts.size(); i++) {
      const auto mass = static_cast<long double>(dist.counts[i]) / dist.permutations;
      for (std::size_t j = 0; j < out.probability.size(); j++)
        result[i + j] += mass * out.probability[j];
    }
    out.probability.swap(result);
  }
  return out;
}

} // namespace climate::humid_heat
