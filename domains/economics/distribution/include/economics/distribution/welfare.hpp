// Distribution of real resources assigned to people in a household survey.
// Amounts are household totals. Design weights expand households, and each
// member receives the household's real amount per declared equivalent unit.
#pragma once

#include <nomos/measurement/decomposition.hpp>
#include <peira/surveys/surveys.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace economics::distribution {

using peira::surveys::Design;
using peira::surveys::Estimate;

struct Household {
  std::string id;
  std::size_t members;
  double amount;                          // total nominal income, consumption or net wealth for the row
  double price_index = 1;                 // divide to common purchasing power
  std::optional<double> equivalent_units; // default per capita
};

namespace detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}

inline void confidence(double level) { require(level > 0 && level < 1, "distribution: confidence must be in (0,1)"); }

inline double real_amount(const Household& row, double amount) {
  const double units = row.equivalent_units.value_or(static_cast<double>(row.members));
  require(units > 0 && std::isfinite(units) && row.price_index > 0 && std::isfinite(row.price_index),
          "distribution: positive price and equivalence scales required");
  const double value = amount / row.price_index / units;
  require(std::isfinite(value), "distribution: invalid real amount");
  return value;
}

inline void line(double z) { require(z > 0 && std::isfinite(z), "distribution: positive finite line required"); }
} // namespace detail

class Survey {
  std::vector<Household> rows_;
  Design households_;
  std::vector<double> welfare_, person_weight_;

public:
  Survey(std::vector<Household> rows, Design design) : rows_(std::move(rows)), households_(std::move(design)) {
    using detail::require;
    const auto n = rows_.size();
    const auto& d = households_;
    require(n && d.weight.size() == n && (d.psu.empty() || d.psu.size() == n) &&
                (d.stratum.empty() || d.stratum.size() == n) && (d.fraction.empty() || d.fraction.size() == n),
            "distribution: align design arrays with households");
    std::set<std::string> ids;
    std::map<int, double> fractions;
    double population = 0, absolute = 0;
    for (std::size_t i = 0; i < n; ++i) {
      const auto& row = rows_[i];
      require(!row.id.empty() && ids.insert(row.id).second && row.members > 0,
              "distribution: unique ID and members required");
      require(d.weight[i] > 0 && std::isfinite(d.weight[i]),
              "distribution: positive household expansion weights required");
      if (!d.fraction.empty()) {
        const double f = d.fraction[i];
        require(f >= 0 && f <= 1, "distribution: sampling fraction outside [0,1]");
        const int h = d.stratum.empty() ? 0 : d.stratum[i];
        require(fractions.emplace(h, f).first->second == f, "distribution: inconsistent stratum sampling fraction");
      }
      welfare_.push_back(detail::real_amount(row, row.amount));
      person_weight_.push_back(d.weight[i] * static_cast<double>(row.members));
      population += person_weight_.back();
      absolute += person_weight_.back() * std::abs(welfare_.back());
    }
    require(std::isfinite(population) && std::isfinite(absolute), "distribution: expanded totals outside numerical range");
  }

  std::size_t size() const { return rows_.size(); }
  const std::vector<Household>& rows() const { return rows_; }
  const Design& design() const { return households_; }
  const std::vector<double>& welfare() const { return welfare_; }
  const std::vector<double>& person_weight() const { return person_weight_; }

  // Keep every PSU in the variance design. Zero the contributions of households
  // outside a domain, including when a complete PSU has no members in it.
  std::vector<double> mass(std::span<const int> domain = {}) const {
    detail::require(domain.empty() || domain.size() == size(), "distribution: one binary domain flag per row");
    auto w = person_weight_;
    bool any = domain.empty();
    for (std::size_t i = 0; i < domain.size(); ++i) {
      detail::require(domain[i] == 0 || domain[i] == 1, "distribution: binary domain required");
      if (!domain[i])
        w[i] = 0;
      else
        any = true;
    }
    detail::require(any, "distribution: domain has no observations");
    return w;
  }
};

struct Profile {
  double people = 0, mean = 0, median = 0, negative_share = 0, zero_share = 0;
  double gini = NAN, bottom40_share = NAN, top10_share = NAN;
  double theil_t = NAN, mean_log_deviation = NAN;
};

namespace detail {
inline auto ordered(const Survey& s, std::span<const double> w) {
  std::vector<std::size_t> index;
  for (std::size_t i = 0; i < s.size(); ++i)
    if (w[i] > 0) index.push_back(i);
  std::sort(index.begin(), index.end(), [&](std::size_t a, std::size_t b) { return s.welfare()[a] < s.welfare()[b]; });
  return index;
}
} // namespace detail

// Signed net worth is permitted. Gini and shares require positive aggregate
// resources and can lie outside [0,1] when some holdings are negative.
inline Profile profile(const Survey& s, std::span<const int> domain = {}) {
  const auto w = s.mass(domain);
  const auto& x = s.welfare();
  Profile r;
  r.people = std::accumulate(w.begin(), w.end(), 0.);
  r.mean = nomos::measurement::mean(x, w);
  const auto order = detail::ordered(s, w);
  double below = 0;
  std::vector<double> active, weights;
  for (auto i : order) {
    if (x[i] < 0) r.negative_share += w[i] / r.people;
    if (x[i] == 0) r.zero_share += w[i] / r.people;
    if (below < .5 * r.people && below + w[i] >= .5 * r.people) r.median = x[i];
    below += w[i];
    active.push_back(x[i]);
    weights.push_back(w[i]);
  }
  if (r.mean > 0) {
    const auto curve = nomos::measurement::lorenz(active, weights);
    r.gini = nomos::measurement::gini(curve);
    r.bottom40_share = curve.at(.4);
    r.top10_share = nomos::measurement::top_share(curve, .1);
    if (active.front() >= 0) r.theil_t = nomos::measurement::theil_t(active, weights);
    if (active.front() > 0) r.mean_log_deviation = nomos::measurement::mean_log_deviation(active, weights);
  }
  return r;
}

struct Poverty {
  double people, poor, headcount, gap, severity;
};

inline Poverty poverty(const Survey& s, double line, std::span<const int> domain = {}) {
  detail::line(line);
  const auto w = s.mass(domain);
  const auto& x = s.welfare();
  const double n = std::accumulate(w.begin(), w.end(), 0.);
  const double h = nomos::measurement::headcount_ratio(x, line, w);
  const double gap = nomos::measurement::poverty_gap_index(x, line, w);
  const double severity = nomos::measurement::poverty_severity(x, line, w);
  detail::require(std::isfinite(severity), "distribution: poverty severity overflow");
  return {n, n * h, h, gap, severity};
}

struct GroupPoverty {
  double population_share, rate, contribution;
};

// FGT(alpha) by a declared partition. Recode arbitrary labels to dense indices
// for Nomos and retain the original labels in the report.
inline std::map<int, GroupPoverty> poverty_groups(const Survey& s, std::span<const int> group, double line,
                                                  double alpha = 0) {
  detail::require(group.size() == s.size(), "distribution: group length mismatch");
  std::map<int, std::size_t> index;
  std::vector<std::size_t> dense;
  for (const auto g : group)
    dense.push_back(index.try_emplace(g, index.size()).first->second);
  const auto d = nomos::measurement::decompose_fgt(s.welfare(), dense, line, alpha, s.person_weight());
  detail::require(std::isfinite(d.total), "distribution: FGT overflow");
  std::map<int, GroupPoverty> r;
  for (const auto& [g, k] : index)
    r[g] = {d.population_share[k], d.index[k], d.contribution[k]};
  return r;
}

namespace detail {
// Average a household-level variable over people. The ratio denominator is
// the survey estimate of eligible population. Values outside a domain are zeroed.
inline Estimate average(const Survey& s, std::span<const double> value, std::span<const int> domain, double level) {
  confidence(level);
  require(value.size() == s.size(), "distribution: one variable per household");
  const auto w = s.mass(domain);
  std::vector<double> y(s.size()), people(s.size());
  for (std::size_t i = 0; i < s.size(); ++i)
    if (w[i] > 0) {
      people[i] = static_cast<double>(s.rows()[i].members);
      y[i] = people[i] * value[i];
      require(std::isfinite(y[i]), "distribution: nonfinite expanded variable");
    }
  const auto r = peira::surveys::ratio(y, people, s.design(), level);
  require(std::isfinite(r.value) && std::isfinite(r.se), "distribution: invalid survey result");
  return r;
}

// Recentered influence at x for G=E|X-X'|/(2 mu). Split each pairwise
// absolute distance at its rank for O(n log n) work.
inline std::vector<double> gini_rif(const Survey& s, std::span<const int> domain) {
  const auto w = s.mass(domain);
  const auto& x = s.welfare();
  const double g = nomos::measurement::gini(x, w);
  const long double total = std::accumulate(w.begin(), w.end(), 0.L);
  long double sum = 0;
  for (std::size_t i = 0; i < s.size(); ++i)
    sum += static_cast<long double>(w[i]) * x[i];
  const long double mean = sum / total;
  require(mean > 0 && std::isfinite(g), "distribution: positive finite mean required for Gini");
  long double below = 0, lower = 0;
  std::vector<double> rif(s.size());
  for (auto i : ordered(s, w)) {
    const long double distance = (x[i] * below - lower + sum - lower - x[i] * (total - below)) / total;
    rif[i] = static_cast<double>((distance - g * x[i]) / mean);
    below += w[i];
    lower += static_cast<long double>(x[i]) * w[i];
  }
  return rif;
}
} // namespace detail

struct WelfareEstimates {
  Estimate mean, headcount, gap, severity;
  std::optional<Estimate> gini;
};

// Taylor linearization conditional on the fixed line and declared scales.
inline WelfareEstimates welfare_estimates(const Survey& s, double line, std::span<const int> domain = {},
                                          double level = .95) {
  detail::line(line);
  std::vector<double> h(s.size()), g(s.size()), severity(s.size());
  for (std::size_t i = 0; i < s.size(); ++i) {
    h[i] = s.welfare()[i] < line;
    g[i] = std::max(0., (line - s.welfare()[i]) / line);
    severity[i] = g[i] * g[i];
  }
  WelfareEstimates r{detail::average(s, s.welfare(), domain, level), detail::average(s, h, domain, level),
                     detail::average(s, g, domain, level), detail::average(s, severity, domain, level), std::nullopt};
  if (r.mean.value > 0) r.gini = detail::average(s, detail::gini_rif(s, domain), domain, level);
  return r;
}

// The average multiplicative factor for a declared standard. Include people
// above the standard. Require positive welfare and perform no hidden flooring.
inline Estimate prosperity_gap(const Survey& s, double standard, std::span<const int> domain = {}, double level = .95) {
  detail::line(standard);
  const auto w = s.mass(domain);
  std::vector<double> factors(s.size());
  for (std::size_t i = 0; i < s.size(); ++i)
    if (w[i] > 0) {
      detail::require(s.welfare()[i] > 0, "distribution: prosperity gap needs positive welfare");
      factors[i] = standard / s.welfare()[i];
    }
  return detail::average(s, factors, domain, level);
}

} // namespace economics::distribution
