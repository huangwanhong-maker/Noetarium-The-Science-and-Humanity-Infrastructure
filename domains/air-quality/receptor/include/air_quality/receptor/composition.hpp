// Partial identification with uncertain source composition, hard
// measurement intervals, and an optional independently measured mass.
// Joint uncertainty in composition and contributions lifts to an LP.
#pragma once

#include "observations.hpp"
#include <calx/optimisation/linear_programming.hpp>
#include <optional>

namespace air_quality::receptor {

struct Interval {
  double lower = 0, upper = std::numeric_limits<double>::infinity();
};
struct Balance {
  double value;
  Values contributions;
  Rectangular assigned; // source by species, in concentration units
};
struct Bounds {
  Balance lower;
  std::optional<Balance> upper; // absent if the upper objective is unbounded
};

class Composition {
  using Program = calx::optimisation::LinearProgram;
  using Status = calx::optimisation::LpStatus;
  Rectangular low_, high_;
  std::vector<Interval> fraction_;
  std::vector<std::size_t> variable_;
  std::size_t count_;
  // z_kj = lo_kj*x_k + (hi_kj-lo_kj)*v_kj,   0<=v_kj<=x_k.
  void add(Values& row, std::size_t k, std::size_t j) const {
    row[k] += low_(k, j);
    if (high_(k, j) > low_(k, j)) row[variable_[k * low_.cols + j]] += high_(k, j) - low_(k, j);
  }
  static void valid(Interval b) {
    if (!(b.lower >= 0 && std::isfinite(b.lower) && b.lower <= b.upper))
      throw std::invalid_argument("receptor: invalid nonnegative interval");
  }
  Program problem(Interval total, std::span<const Interval> measurements, const Panel* panel, std::size_t index) const {
    const auto n = count_ + (panel ? 1 : 0);
    const auto k = low_.rows;
    Program problem;
    std::vector<Values> rows;
    auto constrain = [&](Values row, double bound) {
      double scale = 0;
      for (double a : row)
        scale = std::max(scale, std::abs(a));
      if (scale) {
        for (double& a : row)
          a /= scale;
        bound = detail::finite(bound / scale);
      }
      rows.push_back(std::move(row));
      problem.b_ub.push_back(bound);
    };
    auto restrict = [&](Values row, Interval band) {
      valid(band);
      if (std::isfinite(band.upper)) constrain(row, band.upper);
      if (band.lower > 0) {
        for (double& v : row)
          v = -v;
        constrain(row, -band.lower);
      }
    };
    Values mass(n);
    for (std::size_t s = 0; s < k; ++s) {
      mass[s] = 1;
      Values sum(n);
      for (std::size_t j = 0; j < low_.cols; ++j) {
        add(sum, s, j);
        if (high_(s, j) > low_(s, j)) {
          Values row(n);
          row[s] = -1;
          row[variable_[s * low_.cols + j]] = 1;
          constrain(row, 0);
        }
      }
      // A fixed row was checked at construction. Do not normalize
      // roundoff in the sum of mass fractions into a binding row.
      const bool fixed =
          std::all_of(sum.begin() + static_cast<std::ptrdiff_t>(k), sum.end(), [](double v) { return v == 0; });
      if (fixed) continue;
      auto bottom = sum;
      sum[s] -= fraction_[s].upper;
      constrain(sum, 0);
      bottom[s] -= fraction_[s].lower;
      for (double& v : bottom)
        v = -v;
      constrain(bottom, 0);
    }
    restrict(mass, total);
    for (std::size_t j = 0; j < low_.cols; ++j) {
      Values row(n);
      for (std::size_t s = 0; s < k; ++s)
        add(row, s, j);
      if (!panel)
        restrict(row, measurements[j]);
      else if (panel->has(index, j)) {
        const auto y = panel->concentration()(index, j), u = panel->uncertainty()(index, j);
        row.back() = -u;
        constrain(row, y);
        for (double& v : row)
          v = -v;
        row.back() = -u;
        constrain(row, -y);
      }
    }
    problem.a_ub = Rectangular::from_rows(rows);
    problem.c.resize(n);
    return problem;
  }

  std::optional<Balance> solve(const Program& p, bool maximum = false) const {
    const auto result = calx::optimisation::simplex(p, {.tolerance = 1e-10});
    if ((!maximum && result.status == Status::infeasible) || (maximum && result.status == Status::unbounded))
      return std::nullopt;
    if (result.status != Status::optimal) throw std::runtime_error("receptor: linear program failed");
    auto x = result.x;
    const auto check = [](bool valid) {
      if (!valid) throw std::runtime_error("receptor: failed linear program certificate");
    };
    long double dual = 0, primal = 0;
    std::vector<long double> reduced(p.c.begin(), p.c.end());
    for (std::size_t j = 0; j < x.size(); ++j) {
      check(std::isfinite(x[j]) && x[j] >= -1e-8);
      x[j] = std::max(0., x[j]);
      primal += static_cast<long double>(x[j]) * p.c[j];
    }
    for (std::size_t i = 0; i < p.b_ub.size(); ++i) {
      const auto d = result.duals_ub[i];
      check(d <= 1e-8);
      dual += static_cast<long double>(d) * p.b_ub[i];
      long double value = 0;
      for (std::size_t j = 0; j < x.size(); ++j) {
        reduced[j] -= static_cast<long double>(d) * p.a_ub(i, j);
        value += static_cast<long double>(p.a_ub(i, j)) * x[j];
      }
      check(value <= p.b_ub[i] + 1e-8L * (1 + std::abs(p.b_ub[i])));
    }
    for (auto cost : reduced)
      check(cost >= -1e-8L);
    check(std::abs(primal - dual) <= 1e-7L * (1 + std::abs(primal)));
    Rectangular z(low_.rows, low_.cols);
    for (std::size_t k = 0; k < low_.rows; ++k)
      for (std::size_t j = 0; j < low_.cols; ++j) {
        z(k, j) = low_(k, j) * x[k];
        if (high_(k, j) > low_(k, j)) z(k, j) += (high_(k, j) - low_(k, j)) * x[variable_[k * low_.cols + j]];
      }
    x.resize(low_.rows);
    return Balance{detail::finite(maximum ? -primal : primal), std::move(x), std::move(z)};
  }

public:
  // Row sums are represented fractions of the source total. Species
  // must be disjoint and in the same mass units for this interpretation.
  Composition(Rectangular low, Rectangular high, std::vector<Interval> represented)
      : low_(std::move(low)), high_(std::move(high)), fraction_(std::move(represented)), count_(low_.rows) {
    detail::profiles(low_);
    detail::profiles(high_);
    if (low_.rows != high_.rows || low_.cols != high_.cols || fraction_.size() != low_.rows)
      throw std::invalid_argument("receptor: inconsistent composition shapes");
    for (std::size_t k = 0; k < low_.rows; ++k) {
      valid(fraction_[k]);
      long double lo = 0, hi = 0;
      for (std::size_t j = 0; j < low_.cols; ++j) {
        if (!(low_(k, j) <= high_(k, j) && high_(k, j) <= 1))
          throw std::invalid_argument("receptor: fractions must satisfy 0<=low<=high<=1");
        lo += low_(k, j);
        hi += high_(k, j);
        variable_.push_back(low_(k, j) < high_(k, j) ? count_++ : 0);
      }
      if (fraction_[k].upper > 1 || lo > fraction_[k].upper + 1e-13L || hi < fraction_[k].lower - 1e-13L)
        throw std::invalid_argument("receptor: impossible source composition");
    }
  }

  // Absent result means incompatible intervals. An absent upper only
  // means an unbounded target. One feasible composition per endpoint.
  std::optional<Bounds> support(std::span<const Interval> observed, View target, Interval total = {}) const {
    if (observed.size() != low_.cols || target.size() != low_.rows)
      throw std::invalid_argument("receptor: expected one interval per tracer and one weight per source");
    detail::nonnegative(target);
    auto p = problem(total, observed, nullptr, 0);
    auto scale = *std::max_element(target.begin(), target.end());
    if (!scale) scale = 1;
    for (std::size_t k = 0; k < target.size(); ++k)
      p.c[k] = target[k] / scale;
    auto lower = solve(p);
    if (!lower) return std::nullopt;
    for (double& a : p.c)
      a = -a;
    auto upper = solve(p, true);
    lower->value = detail::finite(lower->value * scale);
    if (upper) upper->value = detail::finite(upper->value * scale);
    return Bounds{*lower, std::move(upper)};
  }
  // Minimize the largest absolute standardized residual required for
  // compatibility, allowing each source its own feasible composition.
  Balance minimum_slack(const Panel& p, std::size_t index, Interval total = {}) const {
    if (p.species() != low_.cols) throw std::invalid_argument("receptor: species mismatch");
    auto model = problem(total, {}, &p, index);
    model.c.back() = 1;
    auto result = solve(model);
    if (!result) throw std::runtime_error("receptor: no numerical solution for composition slack");
    return std::move(*result);
  }
};
} // namespace air_quality::receptor
