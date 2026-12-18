// Conditional spatial scans of binary marks or counts with a known exposure.
// See README.md for the sampling assumptions and the alternative in each stratum.
#pragma once

#include <geography/scan/windows.hpp>
#include <calx/random/multinomial.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::scan {
using Counts = std::vector<std::int64_t>;
struct Binary {
  Counts units, marked;
};
struct Events {
  std::vector<double> exposure;
  Counts observed;
};

enum class Direction { high, low, either };
struct Options {
  Direction direction = Direction::high;
  std::uint32_t simulations = 0; // zero gives scores only
  std::uint64_t seed = 1;
};
struct Score {
  Window sites;
  double expected;
  std::int64_t observed;
  double log_ratio;
  Direction direction;
  std::optional<double> adjusted_p; // maximum over the entire set of candidate windows
};
struct Result {
  std::vector<Score> windows; // deterministic lexicographic order
  std::size_t best;
  std::size_t excluded; // windows with no within-stratum contrast
  std::vector<double> null_maxima;
  const Score& strongest() const { return windows.at(best); }
};

namespace detail {
constexpr std::int64_t max_total = (std::int64_t{1} << 53) - 1; // exact even where long double == double

inline std::int64_t checked_sum(const Counts& values) {
  std::int64_t s = 0;
  for (auto v : values) {
    if (v < 0 || v > max_total - s) throw std::invalid_argument("scan: negative or unrepresentable count");
    s += v;
  }
  return s;
}

struct Totals {
  std::int64_t observed;
  std::int64_t units; // zero for a Poisson stratum
};
inline Totals validate(const Binary& b, std::size_t sites) {
  if (b.units.size() != sites || b.marked.size() != sites)
    throw std::invalid_argument("scan: binary data do not match sites");
  const Totals result{checked_sum(b.marked), checked_sum(b.units)};
  for (std::size_t i = 0; i < sites; ++i)
    if (b.marked[i] > b.units[i]) throw std::invalid_argument("scan: more marks than units");
  return result;
}
inline Totals validate(const Events& e, std::size_t sites) {
  if (e.exposure.size() != sites || e.observed.size() != sites)
    throw std::invalid_argument("scan: event data do not match sites");
  double total = 0;
  for (std::size_t i = 0; i < sites; ++i) {
    const double w = e.exposure[i];
    if (!(w >= 0 && std::isfinite(w)) || (w == 0 && e.observed[i]))
      throw std::invalid_argument("scan: invalid event exposure");
    total += w;
  }
  if (!(total > 0 && std::isfinite(total))) throw std::invalid_argument("scan: invalid total exposure");
  return {checked_sum(e.observed), 0};
}

inline const Counts& observations(const Binary& b) { return b.marked; }
inline const Counts& observations(const Events& e) { return e.observed; }

struct Simulation {
  std::uint64_t seed;
  std::uint32_t replicate, stratum;
  calx::random::Stream stream(std::uint32_t batch = 0) const { return {seed, 0x5343414eu + batch, replicate, stratum}; }
};

// Sequential, exact sampling of labels without replacement, using constant
// auxiliary memory per site regardless of the number of individual units.
inline Counts draw(const Binary& b, Totals t, Simulation id) {
  // Give long permutations fresh counter ranges, including those whose
  // population exceeds the 32-bit block-counter range of a single stream.
  auto rng = id.stream();
  std::uint32_t batch = 0, draws = 0;
  Counts sample(b.units.size());
  for (std::size_t k = 0; k < b.units.size(); ++k) {
    auto remaining = b.units[k];
    while (remaining > 0 && t.observed > 0 && t.observed < t.units) {
      if (draws == (1u << 30)) {
        rng = id.stream(++batch);
        draws = 0;
      }
      ++draws;
      if (rng.below(t.units) < static_cast<std::uint64_t>(t.observed)) {
        ++sample[k];
        --t.observed;
      }
      --remaining;
      --t.units;
    }
    if (t.observed == t.units) {
      sample[k] += remaining;
      t.observed -= remaining;
    }
    t.units -= remaining;
  }
  return sample;
}
inline Counts draw(const Events& e, Totals t, Simulation id) {
  auto rng = id.stream();
  return calx::random::multinomial(rng, t.observed, e.exposure);
}

// x log(x/m) - x + m. The linear terms cancel between the fitted cells
// and the null cells. Keeping them within each term avoids cancellation.
inline long double divergence(std::int64_t x, long double m) {
  if (x == 0) return m;
  const long double u = (x - m) / m;
  if (std::abs(u) < 1e-4L) return m * u * u * (.5L + u * (-1.L / 6 + u * (1.L / 12 + u * (-1.L / 20 + u / 30))));
  if (std::abs(u) < .5L) return m * ((1 + u) * std::log1p(u) - u);
  return x * (std::log(static_cast<long double>(x)) - std::log(m)) + (m - x);
}

struct Split {
  Totals total;
  std::int64_t inside; // population, for the binary model only
  long double expected_in, expected_out, unmarked_in, unmarked_out;
  bool informative() const {
    return expected_in > 0 && expected_out > 0 && (!total.units || total.observed < total.units);
  }
  long double score(std::int64_t marks) const {
    const auto outside = total.observed - marks;
    auto value = divergence(marks, expected_in) + divergence(outside, expected_out);
    if (total.units)
      value += divergence(inside - marks, unmarked_in) + divergence(total.units - inside - outside, unmarked_out);
    return value;
  }
};

inline std::int64_t count_in(const Window& window, const Counts& counts) {
  std::int64_t result = 0;
  for (auto j : window)
    result += counts[j];
  return result;
}
inline Split divide(const Binary& b, Totals t, const Window& window) {
  const auto n = count_in(window, b.units);
  if (!t.units) return {t, n, 0, 0, 0, 0};
  const auto expect = [&](std::int64_t a, std::int64_t c) { return static_cast<long double>(a) * c / t.units; };
  return {t,
          n,
          expect(n, t.observed),
          expect(t.units - n, t.observed),
          expect(n, t.units - t.observed),
          expect(t.units - n, t.units - t.observed)};
}
inline Split divide(const Events& e, Totals t, const Window& window) {
  // Sum the two sides separately. Subtraction can lose a small exterior.
  long double in = 0, out = 0;
  std::size_t k = 0;
  for (std::size_t j = 0; j < e.exposure.size(); ++j)
    if (k < window.size() && j == window[k]) {
      in += e.exposure[j];
      ++k;
    } else
      out += e.exposure[j];
  const auto expected = [&](long double part) {
    const auto mu = (part / (in + out)) * t.observed;
    if (part > 0 && t.observed && mu == 0) throw std::overflow_error("scan: expected count underflow");
    return mu;
  };
  return {t, 0, expected(in), expected(out), 0, 0};
}

struct Contrast {
  std::size_t layer;
  Split split;
};
struct Statistic {
  double value;
  Direction direction;
};
inline Statistic score(const Window& window, const std::vector<Contrast>& terms, const std::vector<Counts>& counts,
                       Direction direction) {
  long double hi = 0, lo = 0;
  for (const auto& term : terms) {
    const auto v = count_in(window, counts[term.layer]);
    if (v > term.split.expected_in && direction != Direction::low) hi += term.split.score(v);
    if (v < term.split.expected_in && direction != Direction::high) lo += term.split.score(v);
  }
  if (direction == Direction::low || (direction == Direction::either && lo > hi)) return {double(lo), Direction::low};
  return {double(hi), Direction::high};
}

template <class Model> Result run(const Windows& windows, std::span<const Model> data, Options options) {
  if (data.empty() || data.size() > std::numeric_limits<std::uint32_t>::max())
    throw std::invalid_argument("scan: need a representable number of strata");
  if (options.direction != Direction::high && options.direction != Direction::low &&
      options.direction != Direction::either)
    throw std::invalid_argument("scan: invalid direction");
  std::vector<Totals> totals;
  std::vector<Counts> sample;
  std::int64_t combined = 0;
  for (const auto& layer : data) {
    const auto t = validate(layer, windows.sites());
    if (t.observed > max_total - combined) throw std::invalid_argument("scan: combined count overflow");
    combined += t.observed;
    totals.push_back(t);
    sample.push_back(observations(layer));
  }
  Result out{{}, 0, 0, {}};
  std::vector<std::vector<Contrast>> contrasts;
  for (const auto& window : windows.members()) {
    std::vector<Contrast> terms;
    long double expected = 0;
    std::int64_t observed = 0;
    for (std::size_t k = 0; k < data.size(); ++k) {
      const auto part = divide(data[k], totals[k], window);
      expected += part.expected_in;
      observed += count_in(window, sample[k]);
      if (part.informative()) terms.push_back({k, part});
    }
    if (terms.empty()) {
      ++out.excluded;
      continue;
    }
    auto s = score(window, terms, sample, options.direction);
    contrasts.push_back(std::move(terms));
    out.windows.push_back({window, double(expected), observed, s.value, s.direction, std::nullopt});
    if (s.value > out.strongest().log_ratio) out.best = out.windows.size() - 1;
  }
  if (out.windows.empty()) throw std::invalid_argument("scan: no window has a testable contrast");
  if (!options.simulations) return out;

  out.null_maxima.reserve(options.simulations);
  for (std::uint32_t i = 0; i < options.simulations; ++i) {
    for (std::size_t k = 0; k < data.size(); ++k) {
      sample[k] = draw(data[k], totals[k], {options.seed, i, static_cast<std::uint32_t>(k)});
    }
    double maximum = 0;
    for (std::size_t j = 0; j < contrasts.size(); ++j)
      maximum = std::max(maximum, score(out.windows[j].sites, contrasts[j], sample, options.direction).value);
    out.null_maxima.push_back(maximum);
  }
  auto ordered = out.null_maxima;
  std::sort(ordered.begin(), ordered.end());
  for (auto& s : out.windows) {
    // Count near ties conservatively, including equality at the null.
    const double cutoff = s.log_ratio - 64 * std::numeric_limits<double>::epsilon() * std::max(1., s.log_ratio);
    auto as_extreme = ordered.end() - std::lower_bound(ordered.begin(), ordered.end(), cutoff);
    s.adjusted_p = (1. + as_extreme) / (1. + options.simulations);
  }
  return out;
}
} // namespace detail

inline Result bernoulli(const Windows& windows, std::span<const Binary> strata, Options options = {}) {
  return detail::run(windows, strata, options);
}
inline Result poisson(const Windows& windows, std::span<const Events> strata, Options options = {}) {
  return detail::run(windows, strata, options);
}
} // namespace geography::scan
