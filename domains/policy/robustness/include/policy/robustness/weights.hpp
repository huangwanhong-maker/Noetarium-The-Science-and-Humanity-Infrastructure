// Linear restrictions on criterion increments or scenario probabilities.
// A model for partial judgements, separate from sampling error.
#pragma once
#include <calx/optimisation/linear_programming.hpp>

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

namespace policy::robustness {
using Values = std::vector<double>;
using Alternatives = std::vector<Values>;
inline constexpr double infinity = std::numeric_limits<double>::infinity();

struct Bound {
  Values coefficients;
  double minimum = -infinity, maximum = infinity;
};
struct Variation {
  Values reference;
  double radius; // half the L1 distance
};

struct Weights {
  explicit Weights(std::size_t n) : dimension(n) {
    if (!n) throw std::invalid_argument("policy: empty weight system");
  }
  std::size_t dimension;
  std::vector<Bound> constraints;
  std::optional<Variation> variation;

  void limit(std::size_t axis, double minimum, double maximum) {
    Values unit(dimension);
    unit.at(axis) = 1;
    constraints.push_back({std::move(unit), minimum, maximum});
  }
};

struct Witness {
  double value;
  Values weights;
};
struct Range {
  Witness lower, upper;
};

namespace detail {
using calx::linalg::Rectangular;
using calx::optimisation::LinearProgram;
using calx::optimisation::LpStatus;
inline void require(bool condition, const char* why) {
  if (!condition) throw std::invalid_argument(why);
}
inline void check(std::span<const double> v, std::size_t n) {
  require(v.size() == n && n != 0 && std::all_of(v.begin(), v.end(), [](double y) { return std::isfinite(y); }),
          "policy: incomplete or nonfinite data");
}
inline double dot(std::span<const double> a, std::span<const double> b) {
  long double x = 0;
  for (std::size_t j = 0; j < a.size(); ++j)
    x += static_cast<long double>(a[j]) * b[j];
  if (!std::isfinite(double(x))) throw std::overflow_error("policy: nonfinite utility or loss");
  return double(x);
}

inline Values difference(std::span<const double> a, std::span<const double> b) {
  check(a, b.size());
  check(b, a.size());
  Values result(a.size());
  for (std::size_t i = 0; i < a.size(); ++i)
    result[i] = a[i] - b[i];
  check(result, a.size());
  return result;
}

// All LP rows are scaled before the dense two-phase simplex. TV auxiliary
// variables hold positive deviations, whose sum is half the L1 distance for laws.
class Program {
public:
  explicit Program(const Weights& w, bool tail = false)
      : n(w.dimension), columns(n * (1 + std::size_t(tail) + std::size_t(bool(w.variation)))) {
    require(n > 0 && columns >= n, "policy: invalid dimensions");
    simplex_sum(0);
    for (const auto& band : w.constraints) {
      check(band.coefficients, n);
      require(band.minimum <= band.maximum && band.minimum < infinity && band.maximum > -infinity,
              "policy: invalid bounds");
      auto row = band.coefficients;
      row.resize(columns);
      if (std::isfinite(band.maximum)) at_most(row, band.maximum);
      if (std::isfinite(band.minimum)) {
        for (auto& a : row)
          a = -a;
        at_most(row, -band.minimum);
      }
    }
    if (w.variation) {
      const auto& v = *w.variation;
      check(v.reference, n);
      require(v.radius >= 0 && v.radius <= 1 &&
                  std::abs(std::accumulate(v.reference.begin(), v.reference.end(), 0.L) - 1) < 1e-12L,
              "policy: invalid reference weights or variation radius");
      Values total(columns);
      for (std::size_t i = 0; i < n; ++i) {
        require(v.reference[i] >= 0, "policy: negative reference weight");
        Values row(columns);
        row[i] = 1;
        row[n + i] = -1;
        total[n + i] = 1;
        at_most(std::move(row), v.reference[i]);
      }
      at_most(std::move(total), v.radius);
    }
    if (tail) simplex_sum(columns - n);
  }

  void at_most(Values row, double bound) {
    check(row, columns);
    require(std::isfinite(bound), "policy: nonfinite bound");
    double unit = std::abs(bound);
    for (double c : row)
      unit = std::max(unit, std::abs(c));
    if (unit == 0) return;
    for (auto& c : row)
      c /= unit;
    inequalities.push_back(std::move(row));
    caps.push_back(bound / unit);
  }

  std::optional<Values> solve(std::span<const double> objective, bool maximize, std::size_t offset = 0) const {
    check(objective, n);
    require(offset <= columns - n, "policy: invalid objective location");
    LinearProgram lp;
    lp.c.assign(columns, 0.);
    // A common shift does not affect which probability vector attains the
    // extremum. Removing it is important when costs have a large base value.
    const auto [lo, hi] = std::minmax_element(objective.begin(), objective.end());
    const double center = std::midpoint(*lo, *hi);
    const double range = std::max(*hi - center, center - *lo);
    if (range > 0)
      for (std::size_t j = 0; j < n; ++j)
        lp.c[offset + j] = (maximize ? -1. : 1.) * ((objective[j] - center) / range);
    if (!inequalities.empty()) lp.a_ub = Rectangular::from_rows(inequalities);
    lp.b_ub = caps;
    lp.a_eq = Rectangular::from_rows(equalities);
    lp.b_eq.assign(equalities.size(), 1.);
    auto answer = calx::optimisation::simplex(lp, {1e-11, 0});
    if (answer.status == LpStatus::infeasible) return std::nullopt;
    if (answer.status != LpStatus::optimal) throw std::runtime_error("policy: unresolved weight problem");
    // Check feasibility independently on the normalized constraints.
    auto& x = answer.x;
    for (double& a : x) {
      if (!std::isfinite(a) || a < -1e-9) throw std::runtime_error("policy: invalid witness");
      if (a < 0) a = 0;
    }
    for (std::size_t r = 0; r < inequalities.size(); ++r)
      if (dot(inequalities[r], x) > caps[r] + 1e-9) throw std::runtime_error("policy: inequality residual");
    for (const auto& eq : equalities)
      if (std::abs(dot(eq, x) - 1) > 1e-9) throw std::runtime_error("policy: probability mass residual");
    return std::move(x);
  }
  const std::size_t n, columns;

private:
  Alternatives inequalities, equalities;
  Values caps;
  void simplex_sum(std::size_t offset) {
    Values row(columns);
    for (std::size_t j = 0; j < n; ++j)
      row[offset + j] = 1;
    equalities.push_back(std::move(row));
  }
};

inline Witness extremum(const Program& lp, std::span<const double> values, bool maximize) {
  auto result = lp.solve(values, maximize);
  require(result.has_value(), "policy: incompatible weight restrictions");
  result->resize(lp.n);
  return {dot(*result, values), std::move(*result)};
}
inline Range range(const Program& lp, std::span<const double> values) {
  return {extremum(lp, values, false), extremum(lp, values, true)};
}
} // namespace detail

inline Range attainable(const Weights& w, std::span<const double> values) {
  return detail::range(detail::Program(w), values);
}
} // namespace policy::robustness
