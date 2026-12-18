#pragma once

#include <calx/optimisation/linear_programming.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace social_provision::overlap {
using Values = std::vector<double>;
using Mask = unsigned;

inline double mean(const Values& mass, const Values& score) {
  if (mass.size() != score.size()) throw std::invalid_argument("mass and score lengths");
  return std::inner_product(mass.begin(), mass.end(), score.begin(), 0.);
}

struct Moment {
  Values score;
  double low, high;
};

class Laws {
  unsigned dimensions_;
  std::vector<Moment> data_;

public:
  explicit Laws(unsigned dimensions) : dimensions_(dimensions) {
    if (!dimensions || dimensions > 10) throw std::invalid_argument("one to ten binary dimensions");
  }
  unsigned dimensions() const { return dimensions_; }
  Mask size() const { return 1u << dimensions_; }
  const std::vector<Moment>& reports() const { return data_; }
  void check(const Values& score) const {
    if (score.size() != size() || !std::ranges::all_of(score, [](double x) { return x >= -1 && x <= 1; }))
      throw std::invalid_argument("one score in [-1,1] per pattern");
  }
  Values event(Mask present, Mask absent = 0) const {
    if ((present | absent) >= size() || (present & absent)) throw std::invalid_argument("event masks");
    Values s(size());
    for (Mask k = 0; k < size(); ++k)
      s[k] = ((k & present) == present && !(k & absent));
    return s;
  }
  void observe(Values score, double low, double high) {
    check(score);
    if (!(low >= -1 && low <= high && high <= 1)) throw std::invalid_argument("report bounds");
    if (data_.size() >= 128) throw std::length_error("too many dense reports");
    data_.push_back({std::move(score), low, high});
  }
  void observe(Values score, double value) { observe(std::move(score), value, value); }
  bool accepts(const Values& p, double tolerance = 1e-8) const {
    if (!(tolerance >= 0 && std::isfinite(tolerance))) throw std::invalid_argument("mass tolerance");
    if (p.size() != size() || !std::ranges::all_of(p, [=](double x) { return x >= -tolerance && x <= 1 + tolerance; }))
      return false;
    if (std::abs(std::accumulate(p.begin(), p.end(), 0.) - 1) > tolerance) return false;
    for (auto& r : data_) {
      double x = mean(p, r.score);
      if (x < r.low - tolerance || x > r.high + tolerance) return false;
    }
    return true;
  }
};

struct Endpoint {
  double value;
  Values mass;
};
struct Bounds {
  Endpoint lower, upper;
  double width() const { return upper.value - lower.value; }
};

namespace detail {
namespace opt = calx::optimisation;
using Index = std::size_t;

// All variables are nonnegative. Keep equalities as such to avoid two
// degenerate slacks per reported point. Audit the returned primal and dual.
class Program {
  opt::LinearProgram p_;
  void add(bool exact, Values row, double rhs) {
    if (row.size() != p_.c.size()) throw std::logic_error("row length");
    auto& a = exact ? p_.a_eq : p_.a_ub;
    a.cols = row.size();
    ++a.rows;
    a.a.insert(a.a.end(), row.begin(), row.end());
    (exact ? p_.b_eq : p_.b_ub).push_back(rhs);
  }

public:
  explicit Program(Values objective) { p_.c = std::move(objective); }
  Values row() const { return Values(p_.c.size()); }
  void le(Values x, double b) { add(false, std::move(x), b); }
  void eq(Values x, double b) { add(true, std::move(x), b); }
  // If homogeneous, variables are unnormalised masses. The sum of
  // these masses plays the role of the scale in the fractional program.
  void population(const Laws& s, Index offset = 0, bool homogeneous = false) {
    if (offset + s.size() > p_.c.size()) throw std::logic_error("population offset");
    if (!homogeneous) {
      auto x = row();
      std::fill_n(x.begin() + offset, s.size(), 1.);
      eq(std::move(x), 1);
    }
    for (auto& r : s.reports()) {
      auto constraint = [&](double bound, double sign, bool exact) {
        auto x = row();
        for (Mask j = 0; j < s.size(); ++j)
          x[j + offset] = sign * (r.score[j] - (homogeneous ? bound : 0.));
        add(exact, std::move(x), homogeneous ? 0. : sign * bound);
      };
      constraint(r.high, 1, r.low == r.high);
      if (r.low != r.high) constraint(r.low, -1, false);
    }
  }

  opt::LpResult solve() const {
    auto fit = opt::simplex(p_, {1e-11});
    if (fit.status == opt::LpStatus::infeasible) throw std::domain_error("incompatible reports or conditioning event");
    if (fit.status != opt::LpStatus::optimal) throw std::runtime_error("overlap optimization failed");
    constexpr double tol = 2e-8;
    auto require = [](bool ok) {
      if (!ok) throw std::runtime_error("overlap primal or dual audit failed");
    };
    double dual = 0;
    Values reduced = p_.c;
    auto rows = [&](const auto& a, const auto& b, const auto& y, bool exact) {
      require(y.size() == a.rows);
      for (Index i = 0; i < a.rows; ++i) {
        require(std::isfinite(y[i]) && (exact || y[i] <= tol));
        dual += y[i] * b[i];
        double v = 0;
        for (Index j = 0; j < a.cols; ++j) {
          v += a(i, j) * fit.x[j];
          reduced[j] -= a(i, j) * y[i];
        }
        require(v <= b[i] + tol && (!exact || v >= b[i] - tol));
      }
    };
    rows(p_.a_eq, p_.b_eq, fit.duals_eq, true);
    rows(p_.a_ub, p_.b_ub, fit.duals_ub, false);
    for (Index j = 0; j < reduced.size(); ++j) {
      require(std::isfinite(fit.x[j]) && fit.x[j] >= -tol);
      require(std::isfinite(reduced[j]) && reduced[j] >= -tol);
    }
    require(std::abs(dual - mean(p_.c, fit.x)) <= tol);
    return fit;
  }
};
} // namespace detail

inline Values contrast(const Values& a, const Values& b) {
  if (a.size() != b.size()) throw std::invalid_argument("different score lengths");
  Values result = a;
  for (std::size_t i = 0; i < a.size(); ++i)
    result[i] -= b[i];
  return result;
}

// Minimum and maximum averaged score. Each endpoint includes an attaining
// probability law, so any other quantity can be checked on the same population.
inline Bounds bounds(const Laws& s, const Values& score) {
  s.check(score);
  auto end = [&](double sign) {
    auto c = score;
    for (auto& x : c)
      x *= sign;
    detail::Program lp(std::move(c));
    lp.population(s);
    auto p = lp.solve().x;
    if (!s.accepts(p, 2e-8)) throw std::runtime_error("invalid endpoint mass");
    return Endpoint{mean(p, score), std::move(p)};
  };
  return {end(1), end(-1)};
}

// Bounds conditional on positive event mass. No division by the unconditional
// lower bound and no assumption that the same law optimizes both moments.
inline Bounds conditional(const Laws& s, const Values& score, const Values& event) {
  s.check(score);
  s.check(event);
  Values weighted = score;
  for (Mask j = 0; j < s.size(); ++j) {
    if (event[j] != 0 && event[j] != 1) throw std::invalid_argument("binary conditioning event");
    weighted[j] *= event[j];
  }
  auto end = [&](double sign) {
    auto c = weighted;
    for (auto& x : c)
      x *= sign;
    detail::Program lp(std::move(c));
    lp.population(s, 0, true);
    lp.eq(event, 1);
    auto result = lp.solve();
    double total = std::accumulate(result.x.begin(), result.x.end(), 0.);
    for (double& v : result.x)
      v /= total;
    if (!s.accepts(result.x, 2e-8)) throw std::runtime_error("invalid conditional mass");
    const double value = mean(result.x, weighted) / mean(result.x, event);
    if (!(std::abs(value - sign * result.value) <= 2e-8)) throw std::runtime_error("unstable conditional mean");
    return Endpoint{value, std::move(result.x)};
  };
  return {end(1), end(-1)};
}
} // namespace social_provision::overlap
