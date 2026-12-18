// Compare repeated cross sections by ranks, or paired scenarios by household.
// All welfare measures and lines must refer to the same purchasing power.
#pragma once

#include <economics/distribution/welfare.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace economics::distribution {

struct Growth {
  double first, last;
  double annual; // compound growth as a fraction, NaN if no positive base
};

struct IncidencePoint {
  double percentile; // fraction in (0,1]
  Growth quantile;   // left inverse of the weighted CDF
  Growth band;       // mean from the previous percentile up to this one
};

struct GrowthIncidence {
  Growth all, bottom40;
  double premium;
  std::vector<IncidencePoint> points;
};

namespace detail {
struct Ranks {
  nomos::measurement::LorenzCurve curve;
  std::vector<double> x;
  explicit Ranks(const Survey& s) {
    for (auto i : ordered(s, s.person_weight()))
      x.push_back(s.welfare()[i]);
    require(x.front() >= 0, "incidence: nonnegative welfare required");
    curve = nomos::measurement::lorenz(s.welfare(), s.person_weight());
  }
  double quantile(double p) const {
    const auto it = std::lower_bound(curve.p.begin() + 1, curve.p.end(), p);
    const auto index = static_cast<std::size_t>(it - curve.p.begin() - 1);
    return x[std::min(index, x.size() - 1)];
  }
  double band(double p, double q) const { return curve.mean * nomos::measurement::quantile_share(curve, p, q) / (q - p); }
};
} // namespace detail

// Membership may change completely between dates. A heavy observation spanning
// a rank boundary contributes fractionally to each adjacent band.
inline GrowthIncidence growth_incidence(const Survey& first, const Survey& last, double years,
                                        std::span<const double> percentiles) {
  detail::require(years > 0 && std::isfinite(years), "incidence: positive finite time span required");
  const auto growth = [&](double a, double b) {
    if (a == 0) return Growth{a, b, NAN};
    const double rate = b == 0 ? -1. : std::expm1((std::log(b) - std::log(a)) / years);
    detail::require(std::isfinite(rate), "incidence: annual growth outside numerical range");
    return Growth{a, b, rate};
  };
  const detail::Ranks a(first), b(last);
  GrowthIncidence out;
  out.all = growth(a.curve.mean, b.curve.mean);
  out.bottom40 = growth(a.band(0, .4), b.band(0, .4));
  out.premium = out.bottom40.annual - out.all.annual;
  double previous = 0;
  for (auto p : percentiles) {
    detail::require(p > previous && p <= 1, "incidence: increasing percentiles in (0,1] required");
    out.points.push_back({p, growth(a.quantile(p), b.quantile(p)), growth(a.band(previous, p), b.band(previous, p))});
    previous = p;
  }
  return out;
}

struct PovertyChange {
  double first, last;
  double growth_only, redistribution_only; // FGT at mixed means and shapes
  double growth, redistribution;           // symmetric contributions in index units
};

// FGT(mean,shape) with shape equal to the empirical distribution divided by
// its mean. Average both orders of replacing the mean and the relative incomes.
inline PovertyChange poverty_change(const Survey& first, const Survey& last, double line, double alpha = 0) {
  detail::line(line);
  const auto a = nomos::measurement::mean(first.welfare(), first.person_weight());
  const auto b = nomos::measurement::mean(last.welfare(), last.person_weight());
  detail::require(a > 0 && b > 0, "poverty_change: positive means required");
  const auto f = [&](const Survey& s, double from, double to) {
    auto x = s.welfare();
    for (auto& v : x) {
      detail::require(v >= 0, "poverty_change: nonnegative amounts required");
      if (from != to) v = static_cast<double>(static_cast<long double>(v) * to / from);
    }
    return nomos::measurement::fgt(x, line, alpha, s.person_weight());
  };
  PovertyChange p;
  p.first = f(first, a, a);
  p.last = f(last, b, b);
  p.growth_only = f(first, a, b);
  p.redistribution_only = f(last, b, a);
  p.growth = ((p.growth_only - p.first) + (p.last - p.redistribution_only)) / 2;
  p.redistribution = ((p.redistribution_only - p.first) + (p.last - p.growth_only)) / 2;
  return p;
}

using HouseholdAmounts = std::map<std::string, double>; // new nominal totals, keyed by the original ID

inline Survey revalue(const Survey& baseline, const HouseholdAmounts& amounts) {
  detail::require(amounts.size() == baseline.size(), "revalue: expected a total per original household");
  auto rows = baseline.rows();
  for (auto& row : rows) {
    const auto it = amounts.find(row.id);
    detail::require(it != amounts.end(), "revalue: missing or unmatched household ID");
    row.amount = it->second;
  }
  return Survey(std::move(rows), baseline.design());
}

struct PairedChange {
  Estimate mean, headcount, gap, severity; // alternative minus baseline
  std::optional<Estimate> gini;
  Estimate stay_poor, entry, exit, stay_above; // joint shares of the domain
};

// Hold composition, design, scales and prices fixed. Linearize each difference
// within household before aggregating in Peira, retaining within-PSU covariance.
inline PairedChange paired_change(const Survey& baseline, const HouseholdAmounts& alternative, double line,
                                  std::span<const int> domain = {}, double level = .95) {
  detail::line(line);
  const auto b = revalue(baseline, alternative);
  const auto n = b.size();
  std::vector<double> delta(n), h(n), gap(n), severity(n), stay(n), entry(n), exit(n), above(n);
  for (std::size_t i = 0; i < n; ++i) {
    const auto x = baseline.welfare()[i], y = b.welfare()[i];
    const bool poor = x < line, now = y < line;
    const auto a0 = std::max(0., (line - x) / line), a1 = std::max(0., (line - y) / line);
    delta[i] = y - x;
    h[i] = static_cast<int>(now) - static_cast<int>(poor);
    gap[i] = a1 - a0;
    severity[i] = (a1 - a0) * (a1 + a0);
    stay[i] = poor && now;
    entry[i] = !poor && now;
    exit[i] = poor && !now;
    above[i] = !poor && !now;
  }
  const auto estimate = [&](const auto& v) { return detail::average(baseline, v, domain, level); };
  PairedChange r{estimate(delta), estimate(h),     estimate(gap),  estimate(severity), std::nullopt,
                 estimate(stay),  estimate(entry), estimate(exit), estimate(above)};
  const auto w = baseline.mass(domain);
  if (nomos::measurement::mean(baseline.welfare(), w) > 0 && nomos::measurement::mean(b.welfare(), w) > 0) {
    const auto first = detail::gini_rif(baseline, domain);
    auto last = detail::gini_rif(b, domain);
    for (std::size_t i = 0; i < n; ++i)
      last[i] -= first[i];
    r.gini = estimate(last);
  }
  return r;
}

} // namespace economics::distribution
