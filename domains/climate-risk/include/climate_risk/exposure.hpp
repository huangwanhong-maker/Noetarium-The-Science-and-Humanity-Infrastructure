// Event-loss accounting and continuous exposure under annual maxima.
// The two estimands differ when several losses can occur in one year.
#pragma once

#include <climate_risk/hazards.hpp>
#include <calx/quadrature/gauss_kronrod.hpp>
#include <tyche/descriptive/exceedance.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace climate_risk::exposure {

struct Loss {
  std::size_t period; // zero based, including any empty years in the catalogue horizon
  std::uint64_t event;
  double amount;
};

// Each row can be a component of an event. Aggregate by event within each year
// before applying any deductible, occurrence limit or annual aggregate cap.
struct Cover {
  double deductible = 0;
  double occurrence_limit = 0;
  double annual_limit = 0;
};

struct AnnualLoss {
  std::vector<double> aggregate, largest, recovered, retained;
  std::size_t events = 0;

  double mean() const { return tyche::descriptive::average_annual_loss(aggregate, double(aggregate.size())); }
  std::vector<double> annual_curve(const std::vector<double>& periods) const {
    return tyche::descriptive::occurrence_curve(aggregate, double(aggregate.size()), periods);
  }
  std::vector<double> occurrence_curve(const std::vector<double>& periods) const {
    return tyche::descriptive::occurrence_curve(largest, double(largest.size()), periods);
  }
};

inline AnnualLoss catalogue(std::size_t periods, std::span<const Loss> rows, Cover cover = {0, 0, 0}) {
  const auto valid = [](double x) { return x >= 0 && std::isfinite(x); };
  if (!periods || !(valid(cover.deductible) && valid(cover.occurrence_limit) && valid(cover.annual_limit)))
    throw std::invalid_argument("loss catalogue: invalid duration or limits");
  AnnualLoss out;
  for (auto* a : {&out.aggregate, &out.largest, &out.recovered, &out.retained})
    a->resize(periods);
  std::map<std::pair<std::size_t, std::uint64_t>, double> combined;
  for (const auto& row : rows) {
    if (row.period >= periods || !valid(row.amount)) throw std::invalid_argument("loss catalogue: invalid row");
    combined[{row.period, row.event}] += row.amount;
  }
  out.events = combined.size();
  for (const auto& [id, value] : combined) {
    auto t = id.first;
    out.aggregate[t] += value;
    if (!valid(out.aggregate[t])) throw std::overflow_error("loss catalogue: annual loss overflow");
    out.largest[t] = std::max(out.largest[t], value);
    const double paid = std::clamp(value - cover.deductible, 0., cover.occurrence_limit);
    out.recovered[t] = std::min(cover.annual_limit, out.recovered[t] + paid);
    out.retained[t] = out.aggregate[t] - out.recovered[t];
  }
  return out;
}

// Mean over the worst fraction of a uniform empirical distribution. Count
// exactly the requested mass including a fractional observation at the cutoff.
inline double expected_shortfall(std::vector<double> losses, double fraction) {
  if (losses.empty() || !(fraction > 0 && fraction <= 1))
    throw std::invalid_argument("expected shortfall: invalid sample or tail mass");
  for (double v : losses)
    if (!(v >= 0 && std::isfinite(v))) throw std::invalid_argument("expected shortfall: invalid loss");
  std::sort(losses.begin(), losses.end(), std::greater<>());
  const long double mass = static_cast<long double>(fraction) * losses.size();
  const auto whole = static_cast<std::size_t>(mass);
  long double sum = std::accumulate(losses.begin(), losses.begin() + whole, 0.L);
  if (whole < losses.size()) sum += (mass - whole) * losses[whole];
  return double(sum / mass);
}

struct Knot {
  double level, consequence;
};

// Continuous, bounded, piecewise-linear response. Constant outside knots.
// Non-monotone ordinates are allowed for service responses and paired changes.
class Response {
public:
  explicit Response(std::vector<Knot> points) : points_(std::move(points)) {
    if (points_.empty()) throw std::invalid_argument("response: empty curve");
    for (std::size_t i = 0; i < points_.size(); ++i) {
      const auto& p = points_[i];
      if (!(std::isfinite(p.level) && std::isfinite(p.consequence) && (!i || p.level > points_[i - 1].level)))
        throw std::invalid_argument("response: unordered or nonfinite curve");
    }
  }

  bool within(double low, double high) const {
    return std::all_of(points_.begin(), points_.end(),
                       [&](Knot p) { return p.consequence >= low && p.consequence <= high; });
  }

  double operator()(double h) const {
    if (!std::isfinite(h)) throw std::invalid_argument("response: nonfinite level");
    const auto it = std::lower_bound(points_.begin(), points_.end(), h, [](Knot a, double b) { return a.level < b; });
    if (it == points_.begin()) return it->consequence;
    if (it == points_.end()) return points_.back().consequence;
    const auto& a = *(it - 1);
    return std::lerp(a.consequence, it->consequence, (h - a.level) / (it->level - a.level));
  }

  // E[L(H)] = L(-infinity) + integral L'(x) Pr(H>x) dx. A reduction
  // shifts every knot to the right, e.g. a raised floor in the hazard datum.
  double expected(const hazards::AnnualMax& h, double reduction = 0) const {
    h.validate();
    if (!std::isfinite(reduction)) throw std::invalid_argument("response: nonfinite shift");
    double sum = points_.front().consequence;
    for (std::size_t i = 1; i < points_.size(); ++i) {
      const auto& a = points_[i - 1];
      const auto& b = points_[i];
      const double delta = b.consequence - a.consequence;
      if (delta == 0) continue;
      // Integrate on the unit segment. Explicit splits prevent an adaptive
      // rule from overlooking a very narrow transition near either edge.
      const auto survival = [&](double u) { return h.exceedance(std::lerp(a.level, b.level, u) + reduction); };
      const auto split = [&](double level) {
        return std::clamp((level - reduction - a.level) / (b.level - a.level), 0., 1.);
      };
      double last = 0;
      for (double end : {split(h.location - 8 * h.scale), split(h.location), split(h.location + 8 * h.scale), 1.}) {
        if (end <= last) continue;
        const auto q = calx::quadrature::integrate(survival, last, end, 1e-13, 1e-10);
        if (!q.converged || !std::isfinite(q.value)) throw std::domain_error("response: risk quadrature failed");
        sum += delta * q.value;
        last = end;
      }
    }
    if (!std::isfinite(sum)) throw std::overflow_error("response: expected value overflow");
    return sum;
  }

private:
  std::vector<Knot> points_;
};

struct Group {
  double assets; // replacement value in a common price year
  double people;
  double datum; // elevation relative to modeled hazard
  Response damage_fraction, interruption_days;
};

struct Impact {
  double direct_loss = 0, person_days = 0, people = 0;
  std::vector<double> group_days;
};

// Expectations add without an independence assumption across groups.
inline Impact impacts(const hazards::AnnualMax& h, std::span<const Group> groups, double reduction = 0) {
  if (groups.empty()) throw std::invalid_argument("impact: no exposed groups");
  Impact result;
  for (const auto& g : groups) {
    if (!(g.assets >= 0 && g.people >= 0 && std::isfinite(g.assets) && std::isfinite(g.people)))
      throw std::invalid_argument("impact: invalid exposure");
    if (!g.damage_fraction.within(0, 1) || !g.interruption_days.within(0, 366))
      throw std::invalid_argument("impact: invalid exposure curve");
    const double f = g.damage_fraction.expected(h, reduction + g.datum);
    const double d = g.interruption_days.expected(h, reduction + g.datum);
    if (!(f >= 0 && f <= 1 && d >= 0)) throw std::domain_error("impact: invalid damage fraction or service interruption");
    result.direct_loss += f * g.assets;
    result.person_days += d * g.people;
    result.people += g.people;
    result.group_days.push_back(d);
  }
  if (!std::isfinite(result.direct_loss + result.person_days + result.people))
    throw std::overflow_error("impact: overflow");
  return result;
}

} // namespace climate_risk::exposure
