// Exact nominal moments and best-first enumeration of fine isotope configurations.
#pragma once

#include <chemistry/isotopes/composition.hpp>

#include <numbers>
#include <queue>
#include <set>

namespace chemistry::isotopes {

struct NominalPeak {
  int nominal; // sum of isotope mass numbers, before division by |charge|
  double probability;
  double centroid; // ion or neutral mass in u
  double variance; // intrinsic variance within the bin, u^2
};

struct NominalPattern {
  int charge;
  std::vector<NominalPeak> peaks;
  double retained;
};

namespace detail {
// Conditional mixture update keeps the within-bin mass spread even for a heavy ion.
struct Bin {
  long double p = 0, mean = 0, variance = 0;
  void merge(long double weight, long double center, long double var) {
    const long double total = p + weight, delta = center - mean;
    if (weight == 0) return;
    variance = (p / total) * variance + (weight / total) * var + (p / total) * (weight / total) * delta * delta;
    mean += delta * (weight / total);
    p = total;
  }
};
using Polynomial = std::vector<Bin>;

inline Polynomial convolve(const Polynomial& a, const Polynomial& b, std::size_t width) {
  Polynomial out(std::min(width, a.size() + b.size() - 1));
  for (std::size_t i = 0; i < a.size(); ++i)
    if (a[i].p > 0)
      for (std::size_t j = 0; j < b.size() && i + j < out.size(); ++j)
        if (b[j].p > 0) out[i + j].merge(a[i].p * b[j].p, a[i].mean + b[j].mean, a[i].variance + b[j].variance);
  return out;
}
} // namespace detail

// Keep shifts 0 through max_shift relative to the lightest allowed composition.
// Discarded high-degree terms can never feed back into lower shifts.
inline NominalPattern nominal(const Composition& c, int max_shift) {
  const auto origin = detail::origin(c);
  if (max_shift < 0) throw std::invalid_argument("isotopes: negative nominal cutoff");
  const std::size_t width = static_cast<std::size_t>(max_shift) + 1;
  detail::Polynomial result{{1, 0, 0}};
  for (const auto& group : c.groups) {
    const auto& first = group.isotopes.front();
    const auto total = detail::validate(group);
    detail::Polynomial base;
    for (const auto& nuclide : group.isotopes) {
      const auto j = static_cast<std::size_t>(nuclide.number - first.number);
      if (j >= width) break;
      base.resize(j + 1);
      base[j] = {nuclide.probability / total, nuclide.mass - first.mass, 0};
    }
    for (int n = group.atoms; n > 0; n >>= 1) {
      if (n & 1) result = detail::convolve(result, base, width);
      if (n > 1) base = detail::convolve(base, base, width);
    }
  }
  NominalPattern out{c.charge, {}, 0};
  long double sum = 0;
  for (std::size_t j = 0; j < result.size(); ++j) {
    const auto& peak = result[j];
    if (static_cast<double>(peak.p) == 0) continue;
    sum += peak.p;
    out.peaks.push_back({origin.nominal + static_cast<int>(j), static_cast<double>(peak.p),
                         detail::finite(origin.mass + peak.mean), detail::finite(peak.variance)});
  }
  out.retained = std::min(1., detail::finite(sum));
  return out;
}

struct FinePeak {
  int nominal;
  double mass, probability, log_probability;
  std::vector<int> counts; // flattened in group order, then increasing isotope number
};

struct Enumeration {
  double coverage = .999999;
  std::size_t max_peaks = 10000;
  std::size_t max_states = 200000; // includes queued states
};
enum class Stop { exhausted, coverage, peak_limit, state_limit };

struct FinePattern {
  int charge;
  std::vector<FinePeak> peaks; // decreasing probability, equal masses may occur
  double retained;
  Stop stop;
};

namespace detail {
struct State {
  long double logp = 0;
  std::vector<int> k;
  bool operator<(const State& rhs) const { return logp == rhs.logp ? k < rhs.k : logp < rhs.logp; }
};

// log(k!) - k log k + k. Avoid subtracting two O(k log k) terms at large k.
inline long double remainder_factorial(int k) {
  if (!k) return 0;
  const long double n = k;
  if (k < 32) return std::lgamma(n + 1) - n * std::log(n) + n;
  const long double q = 1 / (n * n);
  return .5L * std::log(2 * std::numbers::pi_v<long double> * n) +
         (1.L / 12 + q * (-1.L / 360 + q * (1.L / 1260 + q * (-1.L / 1680 + q / 1188)))) / n;
}

// The n largest quotients p_i/j (j>=1) give a multinomial mode. Each of the
// first floor(n*p_i) quotients for i is at least 1/n. Greedily fill the remainder.
inline State mode(const Composition& c) {
  State s;
  for (const auto& g : c.groups) {
    const long double norm = validate(g);
    const std::size_t offset = s.k.size();
    int left = g.atoms;
    for (const auto& a : g.isotopes) {
      const int m = std::min(left, static_cast<int>(std::floor(g.atoms * (a.probability / norm))));
      s.k.push_back(m);
      left -= m;
    }
    for (; left > 0; --left) {
      std::size_t best = 0;
      for (std::size_t i = 1; i < g.isotopes.size(); ++i)
        if (g.isotopes[i].probability / (1.L + s.k[offset + i]) >
            g.isotopes[best].probability / (1.L + s.k[offset + best]))
          best = i;
      ++s.k[offset + best];
    }
    s.logp += remainder_factorial(g.atoms);
    for (std::size_t i = 0; i < g.isotopes.size(); ++i) {
      const int k = s.k[offset + i];
      if (k) s.logp += k * std::log(g.atoms * (g.isotopes[i].probability / norm) / k) - remainder_factorial(k);
    }
  }
  return s;
}

inline FinePeak make_peak(const Composition& c, const State& s) {
  int number = 0;
  long double mass = -static_cast<long double>(c.charge) * electron_mass_u;
  std::size_t i = 0;
  for (const auto& group : c.groups)
    for (const auto& atom : group.isotopes) {
      number += s.k[i] * atom.number;
      mass += static_cast<long double>(s.k[i]) * atom.mass;
      ++i;
    }
  return {number, finite(mass), finite(std::exp(s.logp)), finite(s.logp), s.k};
}
} // namespace detail

// Every count vector has a path from a mode along nonincreasing probabilities.
// Each edge transfers one atom, preserving the count of its own group.
inline FinePattern fine(const Composition& c, const Enumeration& options = {}) {
  detail::origin(c);
  if (!detail::positive(options.coverage) || options.coverage > 1 || !options.max_peaks || !options.max_states)
    throw std::invalid_argument("isotopes: invalid fine enumeration budget");
  auto initial = detail::mode(c);
  std::priority_queue<detail::State> pending;
  std::set<std::vector<int>> seen;
  seen.insert(initial.k);
  pending.push(std::move(initial));
  FinePattern out{c.charge, {}, 0, Stop::exhausted};
  long double sum = 0;
  while (!pending.empty()) {
    auto current = pending.top();
    pending.pop();
    out.peaks.push_back(detail::make_peak(c, current));
    sum += std::exp(current.logp);
    out.retained = std::min(1., detail::finite(sum));
    if (options.coverage < 1 && sum >= options.coverage) {
      out.stop = Stop::coverage;
      return out;
    }
    std::size_t offset = 0;
    for (const auto& g : c.groups) {
      const auto& atoms = g.isotopes;
      for (std::size_t i = 0; i < atoms.size(); ++i) {
        const auto src = offset + i;
        if (!current.k[src]) continue;
        for (std::size_t j = 0; j < atoms.size(); ++j) {
          if (i == j) continue;
          const auto dst = offset + j;
          auto next = current;
          --next.k[src];
          ++next.k[dst];
          if (seen.contains(next.k)) continue;
          if (out.peaks.size() >= options.max_peaks) {
            out.stop = Stop::peak_limit;
            return out;
          }
          if (seen.size() >= options.max_states) {
            out.stop = Stop::state_limit;
            return out;
          }
          seen.insert(next.k);
          next.logp += std::log(static_cast<long double>(current.k[src]) / next.k[dst]) +
                       std::log(static_cast<long double>(atoms[j].probability)) -
                       std::log(static_cast<long double>(atoms[i].probability));
          pending.push(std::move(next));
        }
      }
      offset += atoms.size();
    }
    if (out.peaks.size() >= options.max_peaks && !pending.empty()) {
      out.stop = Stop::peak_limit;
      return out;
    }
  }
  return out;
}
} // namespace chemistry::isotopes
