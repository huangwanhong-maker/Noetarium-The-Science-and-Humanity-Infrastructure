// Calibrated residence/workplace choices in exact proportional changes.
// Monetary inputs use one common unit and period. See commuting/README.md.
#pragma once

#include <calx/linalg/rectangular.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace economics::commuting {

using Table = calx::linalg::Rectangular;
using Vector = std::vector<double>;
using Tables = std::vector<Table>;

struct Group {
  Table workers;            // home rows, workplace columns, counts in persons
  double efficiency = 0;    // units of labour per worker
  double housing_share = 0; // of wage income
  double job_scale = 0;     // inverse logit scale for the workplace nest
  double home_scale = 0;    // between 0 (fixed residences) and job_scale (joint logit)
};

struct City {
  Vector wage;           // benchmark pay per unit of labour by workplace
  Vector inverse_demand; // magnitude of inverse labour demand elasticity by workplace
  Vector supply;         // housing supply elasticity by residence
  std::vector<Group> groups;
  std::size_t homes() const { return supply.size(); }
  std::size_t workplaces() const { return wage.size(); }
};

struct Scenario {
  Vector productivity_hat, stock_hat; // workplace and housing supply shifters
  Table amenity_hat;                  // group rows by residence columns
  Tables commute_hat;                 // utility multiplier per group and pair, zero closes the pair
};

struct Accounts {
  Vector residents, jobs, labour, rent_bill, population; // population by group
};

namespace detail {
inline void require(bool valid, const char* message) {
  if (!valid) throw std::invalid_argument(message);
}
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline bool nonnegative(double x) { return x >= 0 && std::isfinite(x); }
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::runtime_error("commuting: nonfinite result");
  return x;
}
inline double resolved(double x) {
  if (!positive(x)) throw std::runtime_error("commuting: unresolved positive quantity");
  return x;
}
inline bool shape(const Table& t, std::size_t r, std::size_t c) {
  return t.rows == r && t.cols == c && r && c && r <= Vector{}.max_size() / c && t.a.size() == r * c;
}
inline Table constant(std::size_t r, std::size_t c, double value) {
  if (!r || !c || r > Vector{}.max_size() / c) throw std::length_error("commuting: invalid table size");
  Table t(r, c);
  std::fill(t.a.begin(), t.a.end(), value);
  return t;
}
inline Accounts empty(const City& b) {
  return {Vector(b.homes()), Vector(b.workplaces()), Vector(b.workplaces()), Vector(b.homes()), Vector(b.groups.size())};
}
inline void add(Accounts& a, const City& b, const Vector& pay, std::size_t g, std::size_t i, std::size_t j, double count) {
  const auto& group = b.groups[g];
  const double labour = count * group.efficiency;
  const double bill = group.housing_share * labour * pay[j];
  if (count > 0) {
    resolved(labour);
    resolved(bill);
  }
  a.residents[i] += count;
  a.jobs[j] += count;
  a.labour[j] += labour;
  a.rent_bill[i] += bill;
  a.population[g] += count;
}
inline void check_totals(const Accounts& a) {
  for (const auto* v : {&a.residents, &a.jobs, &a.labour, &a.rent_bill, &a.population})
    for (double x : *v)
      require(positive(x), "commuting: each group, home and workplace needs finite positive mass");
}

struct Choice {
  Vector share;       // probability after the change
  double value = 0;   // inclusive log utility change
  double penalty = 0; // KL(new || old) / scale
};

// Log-sum-exp relative to the benchmark. Negative infinity is a closure.
// Treat scale=0 by its fixed-share limit. Near the limit use expm1 so
// a change of units or a tiny scale cannot erase a common utility shift.
inline Choice choose(const Vector& mass, const Vector& change, double scale) {
  Choice out{Vector(mass.size())};
  const double total = resolved(std::accumulate(mass.begin(), mass.end(), 0.));
  double peak = -std::numeric_limits<double>::infinity();
  for (std::size_t k = 0; k < mass.size(); ++k)
    if (mass[k] > 0) {
      if (!std::isfinite(change[k]) && change[k] != -std::numeric_limits<double>::infinity())
        throw std::runtime_error("commuting: invalid utility change");
      peak = std::max(peak, change[k]);
    }
  require(std::isfinite(peak), "commuting: an entire supported choice set is closed");
  if (scale == 0) {
    for (std::size_t k = 0; k < mass.size(); ++k)
      if (mass[k] > 0) {
        out.share[k] = resolved(mass[k] / total);
        out.value += out.share[k] * finite(change[k]);
      }
    finite(out.value);
    return out;
  }
  long double sum = 0, delta = 0;
  for (std::size_t k = 0; k < mass.size(); ++k)
    if (mass[k] > 0) {
      const double x = scale * (change[k] - peak);
      if (std::isfinite(change[k])) {
        out.share[k] = resolved(mass[k] * std::exp(x));
        sum += out.share[k];
      }
      delta += static_cast<long double>(mass[k]) * std::expm1(x);
    }
  const auto logmean = delta > -.5L * total ? std::log1p(delta / total) : std::log(sum / total);
  out.value = finite(peak + double(logmean / scale));
  long double penalty = 0;
  for (std::size_t k = 0; k < mass.size(); ++k)
    if (mass[k] > 0) {
      const double base = resolved(mass[k] / total);
      if (!out.share[k]) {
        penalty += base;
        continue;
      }
      const double p = out.share[k] = resolved(double(out.share[k] / sum));
      const double v = scale * (change[k] - peak) - double(logmean);
      // p log(p/base) - p + base. Expand the cancelling terms near zero.
      if (std::abs(v) < .001)
        penalty += base * v * v * (.5 + v * (1. / 3 + v * (1. / 8 + v * (1. / 30 + v / 144))));
      else
        penalty += p * v - p + base;
    }
  out.penalty = finite(double(penalty / scale));
  return out;
}

inline void check_shock(const City& b, const Scenario& s) {
  const auto m = b.homes(), n = b.workplaces(), k = b.groups.size();
  require(s.productivity_hat.size() == n && s.stock_hat.size() == m && shape(s.amenity_hat, k, m) &&
              s.commute_hat.size() == k,
          "commuting: scenario dimensions disagree");
  for (const auto* v : {&s.productivity_hat, &s.stock_hat, &s.amenity_hat.a})
    for (double x : *v)
      require(positive(x), "commuting: price, supply and amenity shifters must be finite and positive");
  std::vector<bool> active(n);
  for (std::size_t g = 0; g < k; ++g) {
    const auto& t = s.commute_hat[g];
    require(shape(t, m, n), "commuting: wrong commuting table dimensions");
    for (std::size_t i = 0; i < m; ++i) {
      bool present = false, reachable = false;
      for (std::size_t j = 0; j < n; ++j) {
        require(nonnegative(t(i, j)), "commuting: invalid commuting multiplier");
        if (!b.groups[g].workers(i, j)) continue;
        present = true;
        if (t(i, j) > 0) active[j] = reachable = true;
      }
      require(!present || reachable, "commuting: closure strands a populated group at a home");
    }
  }
  require(std::all_of(active.begin(), active.end(), [](bool a) { return a; }), "commuting: closure removes a workplace");
}
} // namespace detail

inline Accounts calibrate(const City& b) {
  using namespace detail;
  const auto m = b.homes(), n = b.workplaces();
  require(m && n && b.groups.size() && b.inverse_demand.size() == n, "commuting: empty city or missing market");
  for (double x : b.wage)
    require(positive(x), "commuting: invalid benchmark wage");
  for (double x : b.inverse_demand)
    require(x >= 0 && x < 1, "commuting: inverse demand outside [0,1)");
  for (double x : b.supply)
    require(nonnegative(x), "commuting: invalid housing supply elasticity");
  auto a = empty(b);
  for (std::size_t g = 0; g < b.groups.size(); ++g) {
    const auto& group = b.groups[g];
    require(shape(group.workers, m, n) && positive(group.efficiency) && group.housing_share > 0 &&
                group.housing_share < 1 && positive(group.job_scale) && group.home_scale >= 0 &&
                group.home_scale <= group.job_scale,
            "commuting: invalid worker table, efficiency, expenditure share or nested choice scales");
    for (std::size_t i = 0; i < m; ++i)
      for (std::size_t j = 0; j < n; ++j) {
        const double c = group.workers(i, j);
        require(nonnegative(c), "commuting: worker counts must be nonnegative and finite");
        add(a, b, b.wage, g, i, j, c);
      }
  }
  check_totals(a);
  return a;
}

inline Scenario unchanged(const City& b) {
  calibrate(b);
  const auto m = b.homes(), n = b.workplaces(), k = b.groups.size();
  return {Vector(n, 1), Vector(m, 1), detail::constant(k, m, 1), Tables(k, detail::constant(m, n, 1))};
}
} // namespace economics::commuting
