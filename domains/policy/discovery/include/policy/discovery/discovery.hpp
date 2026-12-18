// Weighted, tie-preserving rectangular scenario discovery. See README.md.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace policy::discovery {
using Factors = std::vector<double>;

struct Scenario {
  Factors factors;
  bool failure;
  double weight = 1;
};
struct Interval {
  double lower = -std::numeric_limits<double>::infinity();
  double upper = std::numeric_limits<double>::infinity();
  bool full() const { return !std::isfinite(lower) && !std::isfinite(upper); }
  bool accepts(double x) const { return lower <= x && x <= upper; }
};
struct Box {
  std::vector<Interval> axes;
  std::size_t restricted() const {
    return std::count_if(axes.begin(), axes.end(), [](auto a) { return !a.full(); });
  }
  bool contains(std::span<const double> x) const {
    if (x.size() != axes.size() || x.empty()) throw std::invalid_argument("discovery: inconsistent dimensions");
    bool accepted = true;
    for (std::size_t i = 0; i < x.size(); ++i) {
      const auto& a = axes[i];
      if (!(a.lower <= a.upper && a.lower < std::numeric_limits<double>::infinity() &&
            a.upper > -std::numeric_limits<double>::infinity() && std::isfinite(x[i])))
        throw std::invalid_argument("discovery: invalid box or factor");
      accepted &= a.accepts(x[i]);
    }
    return accepted;
  }
};
struct Score {
  std::size_t matched, hits; // raw counts
  double mass;               // fraction of total weight in the box
  std::optional<double> coverage, density, f_beta;
};
struct Options {
  double peel = .1;               // share of current box weight to peel or paste, ties kept together
  double minimum_mass = .05;      // fraction of full design weight
  double beta = 1;                // F-beta, larger values favour coverage
  std::size_t max_dimensions = 0; // zero permits all axes
  std::size_t max_steps = 100;    // per phase
};
struct Rule {
  Box box;
  Score training;
};
struct Search {
  std::vector<Rule> path; // starts with the whole space
  std::size_t chosen_peel;
  std::vector<Rule> pastes; // starts after the selected peel
  const Rule& best() const { return pastes.empty() ? path.at(chosen_peel) : pastes.back(); }
};

namespace detail {
using Rows = std::vector<std::size_t>;
struct Count {
  std::size_t n = 0, hits = 0;
  long double mass = 0, adverse = 0;
  void add(const Scenario& s) {
    ++n;
    mass += s.weight;
    if (s.failure) {
      ++hits;
      adverse += s.weight;
    }
  }
};
struct Design {
  std::span<const Scenario> data;
  std::size_t d;
  Count all;
  explicit Design(std::span<const Scenario> sample) : data(sample), d(data.empty() ? 0 : data.front().factors.size()) {
    if (!d) throw std::invalid_argument("discovery: empty design");
    for (const auto& s : data) {
      if (!(s.weight > 0 && std::isfinite(s.weight)) || s.factors.size() != d ||
          !std::all_of(s.factors.begin(), s.factors.end(), [](double f) { return std::isfinite(f); }))
        throw std::invalid_argument("discovery: invalid weight, dimensions or factors");
      all.add(s);
    }
    if (!std::isfinite(all.mass)) throw std::overflow_error("discovery: nonfinite ensemble weight");
  }

  Count matches(const Box& box, Rows* rows = nullptr) const {
    Count c;
    if (rows) rows->clear();
    for (std::size_t i = 0; i < data.size(); ++i)
      if (box.contains(data[i].factors)) {
        if (rows) rows->push_back(i);
        c.add(data[i]);
      }
    return c;
  }

  Score score(Count c, double beta) const {
    if (!(beta > 0 && std::isfinite(beta))) throw std::invalid_argument("discovery: invalid beta");
    Score s{c.n, c.hits, double(c.mass / all.mass), {}, {}, {}};
    if (c.n) s.density = double(c.adverse / c.mass);
    if (all.hits) {
      s.coverage = double(c.adverse / all.adverse);
      // Scale both coefficients to avoid overflow at large beta.
      const long double b = beta;
      const long double precision = b <= 1 ? 1 / (1 + b * b) : (1 / b) / (b + 1 / b);
      const long double recall = b <= 1 ? (b * b) / (1 + b * b) : 1 / (1 + (1 / b) / b);
      if (!c.hits)
        s.f_beta = 0;
      else
        s.f_beta = double(c.adverse / (precision * c.mass + recall * all.adverse));
    }
    return s;
  }
};

// Return a cut whose removed mass comes as close as possible to the
// requested fraction, without slicing a group of equal factor values.
// Order is outward-to-inward for a peel and inward-to-outward for a paste.
inline std::optional<double> cut(const Design& d, Rows& order, std::size_t axis, bool ascending, bool paste,
                                 long double target, long double maximum) {
  if (order.empty()) return std::nullopt;
  auto key = [&](std::size_t i) { return d.data[i].factors[axis]; };
  std::sort(order.begin(), order.end(), [&](auto i, auto j) {
    if (key(i) == key(j)) return i < j;
    return ascending ? key(i) < key(j) : key(i) > key(j);
  });
  std::optional<double> best;
  long double consumed = 0, error = std::numeric_limits<long double>::infinity();
  for (std::size_t i = 0; i < order.size();) {
    const double v = key(order[i]);
    do {
      consumed += d.data[order[i++]].weight;
    } while (i < order.size() && key(order[i]) == v);
    if (consumed > maximum || (!paste && i == order.size())) break;
    if (std::abs(consumed - target) < error) {
      error = std::abs(consumed - target);
      if (!paste)
        best = key(order[i]);
      else if (i == order.size())
        best = ascending ? std::numeric_limits<double>::infinity() : -std::numeric_limits<double>::infinity();
      else
        best = v;
    }
    if (consumed >= target) break;
  }
  return best;
}

inline std::optional<Rule> next(const Design& d, const Rule& current, Options options, bool paste) {
  Rows included;
  const auto mass = d.matches(current.box, &included).mass;
  std::optional<Rule> best;
  long double highest = -std::numeric_limits<long double>::infinity();
  for (std::size_t j = 0; j < d.d; ++j) {
    auto limit = current.box.axes[j];
    if (!paste && limit.full() && options.max_dimensions && current.box.restricted() >= options.max_dimensions) continue;
    for (bool lower : {true, false}) {
      if (paste && !std::isfinite(lower ? limit.lower : limit.upper)) continue;
      Rows order;
      if (!paste)
        order = included;
      else {
        auto extended = current.box;
        auto& range = extended.axes[j];
        if (lower)
          range.lower = Interval{}.lower;
        else
          range.upper = Interval{}.upper;
        for (std::size_t i = 0; i < d.data.size(); ++i) {
          const auto& x = d.data[i].factors;
          if (!limit.accepts(x[j]) && extended.contains(x)) order.push_back(i);
        }
      }
      auto bound = cut(d, order, j, lower != paste, paste, options.peel * mass,
                       paste ? d.all.mass : mass - std::nextafter(options.minimum_mass, 0.) * d.all.mass);
      if (!bound) continue;
      Box box = current.box;
      if (lower)
        box.axes[j].lower = *bound;
      else
        box.axes[j].upper = *bound;
      const auto c = d.matches(box);
      if (!c.hits) continue;
      auto performance = d.score(c, options.beta);
      long double merit;
      if (paste) {
        if (*performance.f_beta <= *current.training.f_beta) continue;
        merit = *performance.f_beta;
      } else {
        if (performance.mass < options.minimum_mass || c.mass >= mass) continue;
        merit = (*performance.density - *current.training.density) / ((mass - c.mass) / d.all.mass);
      }
      if (!best || merit > highest || (merit == highest && performance.mass > best->training.mass)) {
        highest = merit;
        best = Rule{std::move(box), performance};
      }
    }
  }
  return best;
}
} // namespace detail

// Evaluate a locked rule on another design. Density has no denominator
// when nothing matches. Coverage and F-beta need observed failures.
inline Score evaluate(const Box& box, std::span<const Scenario> records, double beta = 1) {
  detail::Design d(records);
  return d.score(d.matches(box), beta);
}

inline Search discover(std::span<const Scenario> training, Options options = {}) {
  detail::Design d(training);
  if (!(options.peel > 0 && options.peel < 1 && options.minimum_mass > 0 && options.minimum_mass <= 1 &&
        options.max_steps))
    throw std::invalid_argument("discovery: invalid peel, mass limit or path length");
  if (!d.all.hits) throw std::invalid_argument("discovery: no failures in training");
  Search result{{Rule{Box{std::vector<Interval>(d.d)}, d.score(d.all, options.beta)}}, 0, {}};
  for (std::size_t i = 0; i < options.max_steps; ++i) {
    if (result.path.back().training.hits == result.path.back().training.matched) break;
    auto candidate = detail::next(d, result.path.back(), options, false);
    if (!candidate) break;
    const auto k = result.path.size();
    result.path.push_back(std::move(*candidate));
    if (*result.path[k].training.f_beta > *result.path[result.chosen_peel].training.f_beta) result.chosen_peel = k;
  }
  for (std::size_t i = 0; i < options.max_steps; ++i) {
    auto candidate = detail::next(d, result.best(), options, true);
    if (!candidate) break;
    result.pastes.push_back(std::move(*candidate));
  }
  return result;
}
} // namespace policy::discovery
