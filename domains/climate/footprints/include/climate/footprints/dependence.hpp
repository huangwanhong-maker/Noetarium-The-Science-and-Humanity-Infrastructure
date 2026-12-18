// Calendar-month analogues of the area fraction in a compound state.
// Separate loss of dependence between hazards from loss between sites.
#pragma once

#include "tracking.hpp"
#include <calx/random/stream.hpp>
#include <array>

namespace climate::footprints {
struct Atom {
  double share, probability;
};

struct Estimate {
  double value, lower, upper; // deterministic bounds for area discretization only
};

namespace detail {
inline void unit(double x) {
  if (!(x >= 0 && x <= 1)) throw std::invalid_argument("footprints: expected a fraction between zero and one");
}
} // namespace detail

class Distribution {
  std::vector<Atom> atoms_;
  double error_;
  double mean_ = 0, variance_ = 0;

public:
  // A coupling with the underlying area fraction differs everywhere
  // by at most error. Normalize positive frequencies to unit mass.
  explicit Distribution(std::vector<Atom> atoms, double error = 0) : atoms_(std::move(atoms)), error_(error) {
    detail::unit(error);
    long double sum = 0, mean = 0;
    for (auto x : atoms_) {
      detail::unit(x.share);
      if (!(std::isfinite(x.probability) && x.probability > 0))
        throw std::invalid_argument("footprints: invalid frequency");
      sum += x.probability;
      mean += static_cast<long double>(x.probability) * x.share;
    }
    if (!(sum > 0 && std::isfinite(sum))) throw std::invalid_argument("footprints: empty or invalid probability law");
    std::sort(atoms_.begin(), atoms_.end(), [](Atom a, Atom b) { return a.share < b.share; });
    mean_ = double(mean / sum);
    long double variance = 0;
    for (auto& x : atoms_) {
      x.probability = double(x.probability / sum);
      const long double d = x.share - mean_;
      variance += x.probability * d * d;
    }
    variance_ = double(variance);
  }
  std::span<const Atom> atoms() const { return atoms_; }
  double mean() const { return mean_; }
  double variance() const { return variance_; }
  double error() const { return error_; }
  Estimate at_least(double q) const {
    detail::unit(q);
    long double mass = 0, low = 0, high = 0;
    for (auto [x, p] : atoms_) {
      if (x >= q) mass += p;
      if (x - error_ >= q || !q) low += p;
      if (x + error_ >= q) high += p;
    }
    return {std::min(1., double(mass)), std::min(1., double(low)), std::min(1., double(high))};
  }

  // Integrate the two pieces of the squared CDF error directly.
  Estimate crps(double y) const {
    detail::unit(y);
    long double previous = 0, cdf = 0, loss = 0;
    auto interval = [&](long double right) {
      const auto split = std::clamp(static_cast<long double>(y), previous, right);
      loss += (split - previous) * cdf * cdf + (right - split) * (1 - cdf) * (1 - cdf);
      previous = right;
    };
    for (auto [x, p] : atoms_) {
      interval(x);
      cdf += p;
    }
    interval(1);
    const double v = double(loss);
    // Squared CDF distance is 2-Lipschitz in W1.
    return {v, std::max(0., v - 2 * error_), std::min(1., v + 2 * error_)};
  }
};

struct Independent {
  Distribution law;
  double mean, variance; // exact moments using the original weights
};

// Weighted Poisson-binomial law. Largest remainders conserve total
// weight. The same Bernoulli outcomes before/after rounding give an
// explicit bound on every possible footprint displacement.
inline Independent independent(const Network& g, std::span<const double> probability, std::size_t bins) {
  const auto n = g.size();
  if (probability.size() != n || !bins || bins >= std::vector<long double>().max_size())
    throw std::invalid_argument("footprints: invalid independent marginals or bin count");
  std::vector<std::size_t> order(n), units(n);
  std::vector<long double> residual(n);
  std::iota(order.begin(), order.end(), 0);
  long double mean = 0, variance = 0;
  std::size_t unassigned = bins;
  for (std::size_t i = 0; i < n; ++i) {
    detail::unit(probability[i]);
    const long double w = g.weight(i) / g.total();
    const auto p = probability[i];
    mean += w * p;
    variance += w * w * p * (1 - p);
    const auto exact = w * bins;
    if (exact < 0 || std::floor(exact) > unassigned) throw std::range_error("footprints: unresolved weight rounding");
    units[i] = std::size_t(exact);
    unassigned -= units[i];
    residual[i] = exact - units[i];
  }
  if (unassigned > n) throw std::range_error("footprints: rounding does not conserve weight");
  std::stable_sort(order.begin(), order.end(), [&](auto i, auto j) { return residual[i] > residual[j]; });
  for (std::size_t k = 0; k < unassigned; ++k)
    ++units[order[k]];
  std::vector<long double> mass(bins + 1);
  mass[0] = 1;
  std::size_t end = 0;
  long double positive = 0, negative = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const auto k = units[i];
    const long double p = probability[i];
    const long double error = static_cast<long double>(k) / bins - g.weight(i) / g.total();
    if (error > 0)
      positive += error;
    else
      negative -= error;
    if (!k) continue;
    for (std::size_t j = end + 1; j > 0; --j) {
      const auto amount = mass[j - 1] * p;
      mass[j - 1] *= 1 - p;
      mass[j - 1 + k] += amount;
    }
    end += k;
  }
  std::vector<Atom> atoms;
  for (std::size_t k = 0; k <= bins; ++k)
    if (double(mass[k]) > 0) atoms.push_back({double(k) / bins, double(mass[k])});
  const double error = double(std::max(positive, negative));
  return {Distribution(std::move(atoms), error ? std::min(1., error + 8 * std::numeric_limits<double>::epsilon()) : 0.),
          double(mean), double(variance)};
}

struct Scenarios {
  Distribution paired;  // intact paired observations from a training year
  Distribution crossed; // heat and dryness maps drawn from independent years
  Independent separate; // intact compound indicator, independent across sites
};

inline double observed(const Network& g, std::span<const Signal> sample) {
  if (sample.size() != g.size()) throw std::invalid_argument("footprints: wrong signal count");
  long double total = 0;
  for (std::size_t i = 0; i < g.size(); ++i) {
    detail::validate(sample[i]);
    if (sample[i].state() == State::unknown) throw std::domain_error("footprints: cannot score unresolved occurrence");
    if (sample[i].state() == State::yes) total += g.weight(i);
  }
  return double(total / g.total());
}

inline Scenarios scenarios(const Network& g, const Signals& data, int first, int last, unsigned month,
                           std::size_t bins = 10000) {
  if (data.sites() != g.size()) throw std::invalid_argument("footprints: network and signals must match");
  data.years(first, last);
  if (first == last) throw std::invalid_argument("footprints: at least two training years required");
  std::vector<std::span<const Signal>> maps;
  std::vector<double> marginal(g.size());
  for (int y = first; y <= last; ++y) {
    const auto sample = data.month(y, month);
    maps.push_back(sample);
    for (std::size_t i = 0; i < g.size(); ++i) {
      if (!std::isfinite(sample[i].heat) || !std::isfinite(sample[i].deficit))
        throw std::domain_error("footprints: incomplete fields for crossed climatology");
      if (sample[i].state() == State::yes) ++marginal[i];
    }
  }
  std::vector<Atom> pairs, crosses;
  for (std::size_t y = 0; y < maps.size(); ++y) {
    for (std::size_t z = 0; z < maps.size(); ++z) {
      long double area = 0;
      for (std::size_t i = 0; i < g.size(); ++i)
        if (maps[y][i].heat > 0 && maps[z][i].deficit > 0) area += g.weight(i);
      const Atom x{double(area / g.total()), 1.};
      crosses.push_back(x); // includes diagonal, independent draws with replacement
      if (y == z) pairs.push_back(x);
    }
  }
  for (auto& p : marginal)
    p /= maps.size();
  return {Distribution(std::move(pairs)), Distribution(std::move(crosses)), independent(g, marginal, bins)};
}

struct Scores {
  Estimate probability, crps, brier;
};
inline Scores score(const Distribution& forecast, double share, double threshold) {
  detail::unit(share);
  const auto p = forecast.at_least(threshold);
  const bool event = share >= threshold;
  auto loss = [&](double q) {
    const double d = q - double(event);
    return d * d;
  };
  return {p, forecast.crps(share), {loss(p.value), loss(event ? p.upper : p.lower), loss(event ? p.lower : p.upper)}};
}

struct Case {
  int year;
  unsigned month;
  double observed;
  Scores paired, crossed, separate;
};

struct Validation {
  std::vector<unsigned> months;
  std::vector<Scenarios> fitted; // same order as months
  std::vector<Case> cases;       // year-major, then same order as months
};

inline Validation validate(const Network& g, const Signals& data, std::span<const unsigned> months, int train_first,
                           int train_last, int test_first, int test_last, double threshold, std::size_t bins = 10000) {
  detail::unit(threshold);
  data.years(test_first, test_last);
  if (train_last >= test_first || months.empty())
    throw std::invalid_argument("footprints: need distinct later test years");
  Validation out;
  std::array<bool, 12> used{};
  for (auto m : months) {
    if (m < 1 || m > 12 || used[m - 1]) throw std::invalid_argument("footprints: expected distinct calendar months");
    used[m - 1] = true;
    out.months.push_back(m);
    out.fitted.push_back(scenarios(g, data, train_first, train_last, m, bins));
  }
  for (int y = test_first; y <= test_last; ++y)
    for (std::size_t i = 0; i < months.size(); ++i) {
      const auto m = months[i];
      const double share = observed(g, data.month(y, m));
      const auto& f = out.fitted[i];
      out.cases.push_back({y, m, share, score(f.paired, share, threshold), score(f.crossed, share, threshold),
                           score(f.separate.law, share, threshold)});
    }
  return out;
}

enum class Alternative { crossed, separate };
enum class Loss { crps, brier };

// Pair on the identical field and average within each test year before
// any resampling. Negative is a smaller loss with paired fields.
inline std::vector<double> differences(const Validation& v, Alternative alternative, Loss loss) {
  const auto months = v.months.size();
  if (!months || v.cases.empty() || v.cases.size() % months)
    throw std::invalid_argument("footprints: incomplete validation");
  auto metric = [&](const Scores& s) { return loss == Loss::crps ? s.crps.value : s.brier.value; };
  std::vector<double> x(v.cases.size() / months);
  for (std::size_t i = 0; i < v.cases.size(); ++i) {
    const auto& c = v.cases[i];
    if (c.month != v.months[i % months] ||
        static_cast<long long>(c.year) - v.cases[0].year != static_cast<long long>(i / months))
      throw std::invalid_argument("footprints: incomplete test-year pairing");
    x[i / months] += (metric(c.paired) - metric(alternative == Alternative::crossed ? c.crossed : c.separate)) / months;
  }
  return x;
}

struct Interval {
  double mean, lower, upper;
};

inline Interval circular_interval(std::span<const double> years, std::size_t block, std::size_t draws,
                                  calx::random::Stream& rng, double level = .95) {
  if (years.size() < 2 || !block || block >= years.size() || draws < 2 || !(level > 0 && level < 1))
    throw std::invalid_argument("footprints: invalid circular bootstrap specification");
  long double observed = 0;
  for (double d : years)
    observed += detail::finite(d);
  std::vector<double> sample(draws);
  for (auto& x : sample) {
    long double sum = 0;
    for (std::size_t t = 0; t < years.size();) {
      const auto i = rng.below(years.size());
      for (std::size_t k = 0; k < block && t < years.size(); ++k, ++t)
        sum += years[(i + k) % years.size()];
    }
    x = detail::finite(double(sum / years.size()));
  }
  return {detail::finite(double(observed / years.size())), tyche::descriptive::quantile(sample, .5 * (1 - level)),
          tyche::descriptive::quantile(sample, .5 * (1 + level))};
}
} // namespace climate::footprints
