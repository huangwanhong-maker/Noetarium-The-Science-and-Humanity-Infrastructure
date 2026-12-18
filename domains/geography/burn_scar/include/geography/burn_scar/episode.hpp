// Persistent anomalies and interval-censored spectral return.
#pragma once
#include <geography/burn_scar/season.hpp>

namespace geography::burn_scar {
struct Range {
  double low, high;
};
namespace detail {
inline void check(Range r) {
  require(std::isfinite(r.low) && std::isfinite(r.high) && r.low <= r.high, "invalid score bounds");
}
} // namespace detail
struct Rule {
  std::size_t width, hits;
  double threshold;
};
struct Persistence {
  Range peak;                            // maximum kth-largest score across complete windows
  std::optional<std::size_t> certain_by; // first window end meeting the rule even at lower scores
  std::vector<std::size_t> first_ends;   // all attainable first confirmations, not necessarily consecutive
};

// Threshold by >=. A masked period remains in the window with an interval
// score. Inputs can vary independently within the supplied bounds.
inline Persistence scan(std::span<const Range> scores, Rule rule) {
  auto [width, k, t] = rule;
  detail::require(k > 0 && k <= width && width <= scores.size() && std::isfinite(t), "invalid persistence rule");
  std::vector<std::size_t> count(scores.size() + 1);
  for (std::size_t i = 0; i < scores.size(); ++i) {
    detail::check(scores[i]);
    count[i + 1] = count[i] + (scores[i].low >= t);
  }
  constexpr double bottom = std::numeric_limits<double>::lowest();
  Persistence result{{bottom, bottom}, {}, {}};
  std::vector<double> lo(width), hi(width);
  auto rank = [&](auto& x) {
    auto place = x.end() - k;
    std::nth_element(x.begin(), place, x.end());
    return *place;
  };
  for (std::size_t i = width - 1; i < scores.size(); ++i) {
    const auto start = i + 1 - width;
    for (std::size_t j = 0; j < width; ++j) {
      lo[j] = scores[start + j].low;
      hi[j] = scores[start + j].high;
    }
    auto low = rank(lo), high = rank(hi);
    result.peak.low = std::max(result.peak.low, low);
    result.peak.high = std::max(result.peak.high, high);
    if (result.certain_by || high < t) continue;
    if (low >= t) result.certain_by = i;
    // To make i the first confirmation, keep all earlier optional hits
    // off and add only as many as needed, as late in this window as
    // possible. Every earlier window intersects this one in a prefix.
    auto fixed = count[i + 1] - count[start];
    auto needed = k > fixed ? k - fixed : 0;
    bool first = true;
    for (std::size_t j = i; j > start; --j) {
      if (needed && scores[j].low < t && scores[j].high >= t) --needed;
      if (j >= width && count[j] - count[j - width] + needed >= k) {
        first = false;
        break;
      }
    }
    if (first) result.first_ends.push_back(i);
  }
  return result;
}

// Normalize seasonal NBR deficits by a robust historical scale. An outer
// interval remains available even with no baseline or clear observation.
inline Range score(const Contrast& x, double floor, bool include_reference = false) {
  detail::require(floor > 0 && floor <= 2 && std::isfinite(2 / floor), "invalid NBR scale floor");
  if (!x.valid()) return {-2 / floor, 2 / floor};
  const auto& ref = x.matched->nbr;
  double observed = x.frame.clear->value.nbr;
  const auto scale = std::max(floor, 1.4826 * ref.mad);
  if (include_reference) return {(ref.low - observed) / scale, (ref.high - observed) / scale};
  const auto point = (ref.center - observed) / scale;
  return {point, point};
}

struct Evidence {
  Persistence timing;
  std::size_t usable = 0;
  std::optional<std::size_t> predecessor; // previous supported below-threshold observation
  std::optional<std::size_t> crossing;    // first witnessed high in the guaranteed window
};
inline Evidence monitor(std::span<const Contrast> history, Rule rule, double floor, bool include_reference = false) {
  std::vector<Range> scores;
  std::size_t usable = 0;
  for (std::size_t i = 0; i < history.size(); ++i) {
    auto& x = history[i];
    detail::check(x.frame);
    if (i) {
      auto& previous = history[i - 1].frame;
      detail::require(
          (previous.year == x.frame.year && x.frame.first == previous.last + 1) ||
              (previous.year + 1 == x.frame.year && previous.last == detail::days(previous.year) && x.frame.first == 1),
          "missing scheduled composite");
    }
    scores.push_back(score(x, floor, include_reference));
    usable += x.valid();
  }
  Evidence out{scan(scores, rule), usable, {}, {}};
  if (auto end = out.timing.certain_by) {
    for (auto i = *end + 1 - rule.width; i <= *end; ++i) {
      if (!history[i].valid() || scores[i].low < rule.threshold) continue;
      out.crossing = i;
      while (i > 0) {
        --i;
        if (history[i].valid() && scores[i].high < rule.threshold) {
          out.predecessor = i;
          break;
        }
      }
      break;
    }
  }
  return out;
}

struct Median {
  std::optional<double> available; // descriptive median among supported frames
  Range full;                      // median across scheduled frames, varying masked contrasts
};
struct Season {
  int year, first, last;
  std::size_t slots, usable;
  Median nbr, ndvi;
};
namespace detail {
inline Median aggregate(const std::vector<double>& valid, const std::vector<double>& low,
                        const std::vector<double>& high) {
  Median x{{}, {median(low), median(high)}};
  if (!valid.empty()) x.available = median(valid);
  return x;
}
} // namespace detail

// Match the same season in each follow-up year. The full interval uses
// [-2,2] for contrasts at unsupported slots (both indices lie in [-1,1]).
inline Season summarize(std::span<const Contrast> history, bool include_reference = false) {
  detail::require(!history.empty(), "empty follow-up");
  const auto& first = history.front().frame;
  std::vector<double> a, b, al, ah, bl, bh;
  int next = first.first;
  for (auto& x : history) {
    detail::check(x.frame);
    detail::require(x.frame.year == first.year && x.frame.first == next, "noncontiguous annual period");
    next = x.frame.last + 1;
    if (x.valid()) {
      auto loss = x.deficit();
      a.push_back(loss.nbr);
      b.push_back(loss.ndvi);
      const auto& ref = *x.matched;
      auto obs = x.frame.clear->value;
      al.push_back(include_reference ? ref.nbr.low - obs.nbr : loss.nbr);
      ah.push_back(include_reference ? ref.nbr.high - obs.nbr : loss.nbr);
      bl.push_back(include_reference ? ref.ndvi.low - obs.ndvi : loss.ndvi);
      bh.push_back(include_reference ? ref.ndvi.high - obs.ndvi : loss.ndvi);
    } else {
      al.push_back(-2);
      ah.push_back(2);
      bl.push_back(-2);
      bh.push_back(2);
    }
  }
  return {first.year,
          first.first,
          next - 1,
          history.size(),
          a.size(),
          detail::aggregate(a, al, ah),
          detail::aggregate(b, bl, bh)};
}

enum class Channel { nbr, ndvi };
// First sustained return to within an absolute index deficit of baseline.
// Above-baseline values also count. Confirmation is at the last year of
// a qualifying run. Empty first_ends means no return within follow-up.
inline Persistence recovery(std::span<const Season> seasons, Channel channel, std::size_t years, double tolerance) {
  detail::require(!seasons.empty() && tolerance >= 0 && tolerance <= 2, "invalid recovery endpoint");
  std::vector<Range> margins;
  for (auto& x : seasons) {
    detail::require(x.year == seasons.front().year + static_cast<int>(margins.size()) &&
                        x.first == seasons.front().first && x.last == seasons.front().last &&
                        x.slots == seasons.front().slots && x.first >= 1 && x.first <= x.last &&
                        x.last <= detail::days(x.year) && x.slots > 0 && x.usable <= x.slots,
                    "incomparable follow-up periods");
    auto r = channel == Channel::nbr ? x.nbr.full : x.ndvi.full;
    detail::check(r);
    margins.push_back({tolerance - r.high, tolerance - r.low});
  }
  return scan(margins, {years, years, 0});
}
} // namespace geography::burn_scar
