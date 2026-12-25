// Rhythm: exact rational durations, Euclidean maximally even cycles, metric syncopation, and polyrhythmic phase lattices.
// The domain's theory note, theory/harmony-rhythm-counterpoint.md, §1.
//
// A rhythm on a cyclic timeline of n equal pulses is a subset of ℤ/nℤ. By Bjorklund (2003) and Toussaint (2005), the
// Euclidean algorithm distributes k onsets among n pulses as evenly as possible, recovering canonical timelines across
// musical traditions (tresillo, cinquillo, bossa nova, Balkan aksak, West African bembé). Exact rational durations on
// morphe::arithmetic::Rational eliminate floating-point drift across nested polyrhythms (3:4:5, 5:7, irrational-free
// phase lattices).
//
// Pure header-only C++20, zero I/O, standing solely on morphe::arithmetic.

#pragma once

#include <morphe/arithmetic/integer.hpp>
#include <morphe/arithmetic/rational.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace musicology::rhythm {

using Duration = morphe::arithmetic::Rational;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("musicology::rhythm: ") + what);
}
}  // namespace detail

// ---- Cyclic rhythms on ℤ/nℤ -------------------------------------------------------------------------------------------------

struct Cycle {
  std::string name;
  std::vector<bool> onsets;

  std::size_t steps() const noexcept { return onsets.size(); }
  std::size_t pulse_count() const noexcept {
    std::size_t c = 0;
    for (bool b : onsets)
      if (b) ++c;
    return c;
  }
  bool at(std::size_t i) const {
    detail::require(!onsets.empty(), "cycle must have at least one step");
    return onsets[i % onsets.size()];
  }
  std::string pattern_string() const {
    std::string s;
    s.reserve(onsets.size());
    for (bool b : onsets) s.push_back(b ? 'x' : '.');
    return s;
  }
  friend bool operator==(const Cycle& a, const Cycle& b) { return a.onsets == b.onsets; }
};

inline Cycle from_pattern(std::string name, std::string_view pattern) {
  detail::require(!pattern.empty(), "pattern must not be empty");
  std::vector<bool> onsets;
  onsets.reserve(pattern.size());
  for (char c : pattern) {
    if (c == 'x' || c == 'X' || c == '1') onsets.push_back(true);
    else if (c == '.' || c == '-' || c == '0') onsets.push_back(false);
    else if (c == ' ' || c == '|') continue;
    else detail::require(false, "pattern character must be x/1 (onset), ./0 (rest), or space/|");
  }
  detail::require(!onsets.empty(), "pattern must contain at least one step");
  return Cycle{std::move(name), std::move(onsets)};
}

// Cyclic rotation by `shift` steps to the right (positive shifts onset i -> (i + shift) mod n).
inline Cycle rotate(const Cycle& c, long long shift) {
  detail::require(!c.onsets.empty(), "cycle must not be empty");
  const long long n = static_cast<long long>(c.onsets.size());
  long long s = ((shift % n) + n) % n;
  Cycle out;
  out.name = c.name;
  out.onsets.resize(c.onsets.size(), false);
  for (std::size_t i = 0; i < c.onsets.size(); ++i) {
    out.onsets[(i + static_cast<std::size_t>(s)) % c.onsets.size()] = c.onsets[i];
  }
  return out;
}

// Complement: swaps onsets and rests.
inline Cycle complement(const Cycle& c) {
  detail::require(!c.onsets.empty(), "cycle must not be empty");
  Cycle out;
  out.name = c.name + " (complement)";
  out.onsets.resize(c.onsets.size(), false);
  for (std::size_t i = 0; i < c.onsets.size(); ++i) out.onsets[i] = !c.onsets[i];
  return out;
}

// Retrograde: reverses step order while keeping step 0 anchored when cyclic_anchor is true.
inline Cycle reverse(const Cycle& c) {
  detail::require(!c.onsets.empty(), "cycle must not be empty");
  Cycle out = c;
  out.name = c.name + " (retrograde)";
  std::reverse(out.onsets.begin(), out.onsets.end());
  return out;
}

// Bjorklund's Euclidean rhythm E(k, n), rotated by `rotation` steps (Bjorklund 2003; Toussaint 2005).
// Places k onsets as evenly as possible among n steps, starting with an onset at step 0 when k > 0 and rotation == 0.
inline Cycle euclidean(std::size_t k, std::size_t n, long long rotation = 0, std::string name = "") {
  detail::require(n >= 1, "Euclidean rhythm requires n >= 1");
  detail::require(k <= n, "Euclidean rhythm requires k <= n");
  if (name.empty()) name = "E(" + std::to_string(k) + "," + std::to_string(n) + ")";
  if (k == 0) return Cycle{std::move(name), std::vector<bool>(n, false)};
  if (k == n) return Cycle{std::move(name), std::vector<bool>(n, true)};

  std::vector<std::vector<bool>> front(k, std::vector<bool>{true});
  std::vector<std::vector<bool>> back(n - k, std::vector<bool>{false});

  while (back.size() > 1) {
    const std::size_t m = std::min(front.size(), back.size());
    std::vector<std::vector<bool>> next_front;
    next_front.reserve(m);
    for (std::size_t i = 0; i < m; ++i) {
      auto merged = front[i];
      merged.insert(merged.end(), back[i].begin(), back[i].end());
      next_front.push_back(std::move(merged));
    }
    std::vector<std::vector<bool>> next_back;
    if (front.size() > m) {
      for (std::size_t i = m; i < front.size(); ++i) next_back.push_back(std::move(front[i]));
    } else {
      for (std::size_t i = m; i < back.size(); ++i) next_back.push_back(std::move(back[i]));
    }
    front = std::move(next_front);
    back = std::move(next_back);
  }

  std::vector<bool> seq;
  seq.reserve(n);
  for (const auto& g : front) seq.insert(seq.end(), g.begin(), g.end());
  for (const auto& g : back) seq.insert(seq.end(), g.begin(), g.end());

  Cycle c{std::move(name), std::move(seq)};
  return rotation == 0 ? c : rotate(c, rotation);
}

// Lexicographically largest rotation (so an onset leads when k > 0): canonical necklace representative.
inline Cycle necklace_canonical(const Cycle& c) {
  detail::require(!c.onsets.empty(), "cycle must not be empty");
  Cycle best = c;
  for (std::size_t s = 1; s < c.steps(); ++s) {
    Cycle r = rotate(c, static_cast<long long>(s));
    if (r.onsets > best.onsets) best = std::move(r);
  }
  best.name = c.name;
  return best;
}

inline bool same_necklace(const Cycle& a, const Cycle& b) {
  if (a.steps() != b.steps() || a.pulse_count() != b.pulse_count()) return false;
  if (a.steps() == 0) return true;
  return necklace_canonical(a).onsets == necklace_canonical(b).onsets;
}

// ---- Exact inter-onset intervals, evenness, entropy, and syncopation --------------------------------------------------------

inline std::vector<std::size_t> inter_onset_intervals(const Cycle& c) {
  std::vector<std::size_t> positions;
  for (std::size_t i = 0; i < c.steps(); ++i)
    if (c.onsets[i]) positions.push_back(i);
  if (positions.empty()) return {};
  std::vector<std::size_t> iois;
  iois.reserve(positions.size());
  for (std::size_t i = 0; i < positions.size(); ++i) {
    const std::size_t cur = positions[i];
    const std::size_t nxt = (i + 1 < positions.size()) ? positions[i + 1] : (positions[0] + c.steps());
    iois.push_back(nxt - cur);
  }
  return iois;
}

// Sum of Euclidean chord lengths on the unit circle S^1 between every unordered pair of onsets.
// Maximized over all (n choose k) subsets by Euclidean / maximally even rhythms (Clough & Douthett 1991; Toussaint 2005).
inline double chord_distance_sum(const Cycle& c) {
  const std::size_t n = c.steps();
  if (n == 0) return 0.0;
  std::vector<std::size_t> pos;
  for (std::size_t i = 0; i < n; ++i)
    if (c.onsets[i]) pos.push_back(i);
  double total = 0.0;
  for (std::size_t i = 0; i < pos.size(); ++i) {
    for (std::size_t j = i + 1; j < pos.size(); ++j) {
      const double angle = std::numbers::pi * static_cast<double>(pos[j] - pos[i]) / static_cast<double>(n);
      total += 2.0 * std::sin(angle);
    }
  }
  return total;
}

// Ratio of the cycle's chord-distance sum to the Euclidean maximum E(k, n). Equals 1.0 iff maximally even.
inline double evenness_ratio(const Cycle& c) {
  const std::size_t k = c.pulse_count();
  const std::size_t n = c.steps();
  if (k <= 1 || n == 0) return 1.0;
  const double max_sum = chord_distance_sum(euclidean(k, n));
  return max_sum > 0.0 ? chord_distance_sum(c) / max_sum : 1.0;
}

// Shannon entropy (in bits) of the cyclic inter-onset interval histogram.
inline double ioi_entropy(const Cycle& c) {
  const auto iois = inter_onset_intervals(c);
  if (iois.size() <= 1) return 0.0;
  std::map<std::size_t, std::size_t> counts;
  for (std::size_t d : iois) ++counts[d];
  double h = 0.0;
  const double total = static_cast<double>(iois.size());
  for (const auto& [interval, cnt] : counts) {
    (void)interval;
    const double p = static_cast<double>(cnt) / total;
    h -= p * std::log2(p);
  }
  return h;
}

// Default hierarchical metric weights on n steps: higher value = metrically stronger beat (beat 0 strongest).
inline std::vector<int> metric_weights(std::size_t n) {
  detail::require(n >= 1, "metric_weights requires n >= 1");
  std::vector<int> w(n, 0);
  // Count prime-factor divisibility depth of gcd(i, n) for natural binary/ternary metric trees.
  auto factor_depth = [](std::size_t x) {
    int d = 0;
    for (std::size_t p = 2; p * p <= x; ++p) {
      while (x % p == 0) {
        ++d;
        x /= p;
      }
    }
    if (x > 1) ++d;
    return d;
  };
  const int top = factor_depth(n) + 1;
  w[0] = top;
  for (std::size_t i = 1; i < n; ++i) {
    w[i] = factor_depth(std::gcd(i, n));
  }
  return w;
}

// Longuet-Higgins & Lee (1984) syncopation index: sums (w[rest] - w[prev_onset]) whenever a rest occupies a stronger
// metric position than the most recent sounding onset preceding it on the cycle.
inline int syncopation_lhl(const Cycle& c, const std::vector<int>& weights) {
  detail::require(!c.onsets.empty(), "cycle must not be empty");
  detail::require(weights.size() == c.steps(), "weights size must match cycle steps");
  if (c.pulse_count() == 0) return 0;
  const std::size_t n = c.steps();
  // Find last onset before step 0 to handle wrap-around cleanly.
  std::size_t last_onset = n;
  for (std::size_t i = n; i-- > 0;) {
    if (c.onsets[i]) {
      last_onset = i;
      break;
    }
  }
  int score = 0;
  for (std::size_t i = 0; i < n; ++i) {
    if (c.onsets[i]) {
      last_onset = i;
    } else if (weights[i] > weights[last_onset]) {
      score += (weights[i] - weights[last_onset]);
    }
  }
  return score;
}

inline int syncopation_lhl(const Cycle& c) { return syncopation_lhl(c, metric_weights(c.steps())); }

// ---- Exact rational polyrhythmic phase lattice ------------------------------------------------------------------------------

struct PolyrhythmEvent {
  Duration time;                   // exact rational time in [0, cycle_duration)
  std::vector<std::size_t> voices; // indices of voices striking at this exact instant
};

struct PolyrhythmAnalysis {
  Duration cycle_duration;            // exact rational LCM duration of one full coupled period
  std::size_t total_events = 0;
  std::size_t coincidence_count = 0;  // instants where all voices strike simultaneously
  std::vector<PolyrhythmEvent> events;
  double coincidence_density = 0.0;   // coincidence_count / total_events
};

// Combines multiple cycles, each with a declared exact rational total duration (defaulting to 1 beat per cycle if omitted),
// into their exact rational least-common-multiple phase lattice.
inline PolyrhythmAnalysis analyze_polyrhythm(const std::vector<Cycle>& cycles, const std::vector<Duration>& cycle_durations = {}) {
  detail::require(!cycles.empty(), "polyrhythm requires at least one cycle");
  detail::require(cycle_durations.empty() || cycle_durations.size() == cycles.size(), "cycle_durations size must match cycles");

  std::vector<Duration> durs;
  durs.reserve(cycles.size());
  for (std::size_t v = 0; v < cycles.size(); ++v) {
    detail::require(cycles[v].steps() >= 1, "each cycle must have at least one step");
    const Duration d = cycle_durations.empty() ? Duration(1) : cycle_durations[v];
    detail::require(d.sign() > 0, "each cycle duration must be positive");
    durs.push_back(d);
  }

  // Compute exact rational LCM of durs: lcm(a/b, c/d) = lcm(a, c) / gcd(b, d).
  auto rational_lcm = [](const Duration& x, const Duration& y) {
    const std::int64_t a = x.numerator().to_int64();
    const std::int64_t b = x.denominator().to_int64();
    const std::int64_t c = y.numerator().to_int64();
    const std::int64_t d = y.denominator().to_int64();
    const std::int64_t num = std::lcm(a, c);
    const std::int64_t den = std::gcd(b, d);
    return Duration(morphe::arithmetic::Integer(num), morphe::arithmetic::Integer(den));
  };

  Duration total = durs[0];
  for (std::size_t v = 1; v < durs.size(); ++v) total = rational_lcm(total, durs[v]);

  // Collect exact rational onset instants.
  std::map<Duration, std::vector<std::size_t>> grid;
  for (std::size_t v = 0; v < cycles.size(); ++v) {
    const std::size_t steps = cycles[v].steps();
    const Duration step_dur = durs[v] / Duration(static_cast<long long>(steps));
    const Duration reps_q = total / durs[v];
    const long long reps = reps_q.numerator().to_int64() / reps_q.denominator().to_int64();
    for (long long r = 0; r < reps; ++r) {
      for (std::size_t i = 0; i < steps; ++i) {
        if (!cycles[v].onsets[i]) continue;
        const Duration t = durs[v] * Duration(r) + step_dur * Duration(static_cast<long long>(i));
        grid[t].push_back(v);
      }
    }
  }

  PolyrhythmAnalysis out;
  out.cycle_duration = total;
  for (auto& [t, vs] : grid) {
    if (vs.size() == cycles.size()) ++out.coincidence_count;
    out.events.push_back(PolyrhythmEvent{t, std::move(vs)});
  }
  out.total_events = out.events.size();
  out.coincidence_density = out.total_events > 0 ? static_cast<double>(out.coincidence_count) / static_cast<double>(out.total_events) : 0.0;
  return out;
}

// ---- Cross-cultural canonical rhythm library --------------------------------------------------------------------------------

inline Cycle tresillo()    { return euclidean(3, 8, 0, "Tresillo E(3,8)"); }
inline Cycle cinquillo()   { return euclidean(5, 8, 0, "Cinquillo E(5,8)"); }
inline Cycle bossa_nova()  { return euclidean(5, 16, 0, "Bossa-Nova E(5,16)"); }
inline Cycle aksak_9()     { return euclidean(4, 9, 0, "Aksak E(4,9)"); }
inline Cycle ruchenitsa()  { return euclidean(3, 7, 0, "Ruchenitsa E(3,7)"); }
inline Cycle bembe_12()    { return euclidean(7, 12, 0, "West African Bembé E(7,12)"); }
inline Cycle son_clave()   { return from_pattern("Son Clave (3-2)", "x..x..x...x.x..."); }
inline Cycle rupak_tala()  { return from_pattern("Rupak Tala (3+2+2)", "x..x.x."); }
inline Cycle jhaptal()     { return from_pattern("Jhaptal (2+3+2+3)", "x.x..x.x.."); }
inline Cycle tintal()      { return from_pattern("Tintal (4+4+4+4)", "x...x...x...x..."); }

}  // namespace musicology::rhythm
