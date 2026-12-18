// Exact proportional changes in a multi-region Armington economy.
// Household budgets include rebated duties and the declared net transfers.
// See README.md for the equations and the scope of this closure.
#pragma once

#include <economics/equilibrium/benchmark.hpp>
#include <calx/solvers/systems.hpp>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace economics::equilibrium {

struct Options {
  double tolerance = 1e-11;
  int max_iterations = 80; // per step
  int steps = 1;           // continuation along the log shock path
};

struct Outcome {
  Routes purchases; // purchaser values after the shock
  Rectangular spending, sales, price_hat, cost_hat, output_hat;
  Vector value_added, duty, budget, transfer;                               // in benchmark world labour income units
  Vector wage_hat, consumer_price_hat, real_wage_hat, real_consumption_hat; // last per consumer
  std::size_t iterations = 0;
  double residual = 0; // largest absolute scaled equilibrium residual
};

struct Response {
  // Derivative at zero along the scenario path. Flows in money, the
  // remaining fields in logs (a zero baseline flow stays zero).
  Routes purchases;
  Vector wage, consumer_price, real_wage, real_consumption;
  Rectangular price, cost, output;
  double residual = 0;
};

namespace detail {
// Unknowns are changes in log wages, sector price indices and expenditure.
// Keep every labour market and the numeraire. Walras' law makes one
// equation redundant. A rectangular QR step avoids picking one to omit.
struct Point {
  Rectangular cost, index, spending, sales; // log unit cost and log CES index, then levels
  Routes flows;
  Vector value_added, duty, budget;
  Point(std::size_t n, std::size_t k)
      : cost(n, k), index(n, k), spending(n, k), sales(n, k), flows(k, Matrix(n)), value_added(n), duty(n), budget(n) {}
};

struct System {
  const Benchmark& b;
  const Accounts& base;
  const Scenario& shock;
  std::size_t n = b.regions(), k = b.sectors(), cells = n * k, dim = n + 2 * cells;
  double world = std::accumulate(base.value_added.begin(), base.value_added.end(), 0.);

  std::size_t price(std::size_t i, std::size_t s) const { return n + i * k + s; }
  std::size_t spending(std::size_t i, std::size_t s) const { return n + cells + i * k + s; }
  double log_tariff(std::size_t s, std::size_t i, std::size_t j) const {
    return std::log1p(shock.tariff[s](i, j)) - std::log1p(b.tariff[s](i, j));
  }
  double transport(std::size_t s, std::size_t i, std::size_t j) const {
    return std::log(shock.transport_hat[s](i, j)) + log_tariff(s, i, j);
  }

  // Unit costs are linear in the log variables and log shock path.
  // The same formula gives their directional derivative.
  void costs(Point& y, const Vector& x, double step) const {
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t s = 0; s < k; ++s) {
        double c = base.labour_share(i, s) * x[i] - step * std::log(shock.productivity_hat(i, s));
        for (std::size_t h = 0; h < k; ++h)
          c += b.inputs[i](h, s) * x[price(i, h)];
        y.cost(i, s) = c;
      }
  }
  Point evaluate(const Vector& x, double step) const {
    Point y(n, k);
    costs(y, x, step);
    Vector logits(n);
    for (std::size_t j = 0; j < n; ++j)
      for (std::size_t s = 0; s < k; ++s) {
        const auto theta = b.elasticity[s];
        const auto X = base.spending(j, s) * std::exp(x[spending(j, s)]);
        y.spending(j, s) = X;
        // Normalize only over the original route support. No missing route
        // is opened by a numerical epsilon in the logarithm.
        double peak = -std::numeric_limits<double>::infinity(), change = 0;
        bool small = true;
        for (std::size_t i = 0; i < n; ++i) {
          const auto f = b.purchases[s](i, j);
          const auto shift = -theta * (y.cost(i, s) + step * transport(s, i, j));
          if (f > 0) {
            if (std::abs(shift) > .5) small = false;
            if (small) change += (f / base.spending(j, s)) * std::expm1(shift);
          }
          logits[i] =
              f > 0 ? std::log(f) - std::log(base.spending(j, s)) + shift : -std::numeric_limits<double>::infinity();
          peak = std::max(peak, logits[i]);
        }
        double mass = 0;
        for (auto& v : logits) {
          v = std::exp(v - peak);
          mass += v;
        }
        // For tiny elasticities a cancellation error here would be
        // amplified by 1/theta. Sum changes relative to baseline instead.
        y.index(j, s) = -(small ? std::log1p(change) : peak + std::log(mass)) / theta;
        for (std::size_t i = 0; i < n; ++i) {
          const double flow = X * (logits[i] / mass);
          y.flows[s](i, j) = flow;
          const double rate = std::expm1(std::log1p(b.tariff[s](i, j)) + step * log_tariff(s, i, j));
          const auto sales = flow / (1 + rate);
          y.sales(i, s) += sales;
          y.duty[j] += rate * sales;
        }
      }
    for (std::size_t i = 0; i < n; ++i) {
      y.value_added[i] = base.value_added[i] * std::exp(x[i] + step * std::log(shock.labour_hat[i]));
      y.budget[i] = y.value_added[i] + y.duty[i] + base.transfer[i] * (1 + step * (shock.transfer_scale - 1));
    }
    return y;
  }

  // Forward derivative in the joint direction (dx,ds), including the
  // endogenous tariff base. At a fixed shock ds=0. A path derivative is
  // requested only at step=0, with the original tariff rates.
  Point derivative(const Point& y, double step, const Vector& dx, double ds) const {
    Point d(n, k);
    costs(d, dx, ds);
    Vector delivered(n);
    for (std::size_t j = 0; j < n; ++j)
      for (std::size_t s = 0; s < k; ++s) {
        const auto dlogx = dx[spending(j, s)];
        d.spending(j, s) = y.spending(j, s) * dlogx;
        for (std::size_t i = 0; i < n; ++i) {
          delivered[i] = d.cost(i, s) + ds * transport(s, i, j);
          d.index(j, s) += y.flows[s](i, j) / y.spending(j, s) * delivered[i];
        }
        for (std::size_t i = 0; i < n; ++i) {
          const auto dlogflow = dlogx - b.elasticity[s] * (delivered[i] - d.index(j, s));
          const auto flow = y.flows[s](i, j);
          d.flows[s](i, j) = flow * dlogflow;
          const auto rate = std::expm1(std::log1p(b.tariff[s](i, j)) + step * log_tariff(s, i, j));
          const auto sales = flow / (1 + rate);
          const auto tax_change = ds * log_tariff(s, i, j);
          d.sales(i, s) += sales * (dlogflow - tax_change);
          d.duty[j] += sales * (rate * dlogflow + tax_change);
        }
      }
    for (std::size_t i = 0; i < n; ++i) {
      d.value_added[i] = y.value_added[i] * (dx[i] + ds * std::log(shock.labour_hat[i]));
      d.budget[i] = d.value_added[i] + d.duty[i] + base.transfer[i] * ds * (shock.transfer_scale - 1);
    }
    return d;
  }

  // These identities are linear in the arguments, apart from the
  // numeraire constant. They also evaluate a linearized residual.
  Vector balance(const Vector& x, const Point& y, bool tangent = false) const {
    Vector residual(dim + 1);
    for (std::size_t i = 0; i < n; ++i) {
      double labour = 0;
      for (std::size_t s = 0; s < k; ++s) {
        labour += base.labour_share(i, s) * y.sales(i, s);
        double demand = base.final_share(i, s) * y.budget[i];
        for (std::size_t h = 0; h < k; ++h)
          demand += b.inputs[i](s, h) * y.sales(i, h);
        residual[spending(i, s)] = (y.spending(i, s) - demand) / base.spending(i, s);
        residual[price(i, s)] = x[price(i, s)] - y.index(i, s);
      }
      residual[i] = (y.value_added[i] - labour) / base.value_added[i];
    }
    residual.back() = std::accumulate(y.value_added.begin(), y.value_added.end(), 0.) / world - (tangent ? 0. : 1.);
    return residual;
  }

  Rectangular jacobian(const Point& y, double step) const {
    if (!fits(dim + 1, dim)) throw std::length_error("equilibrium: Jacobian dimensions overflow");
    Rectangular J(dim + 1, dim);
    Vector dx(dim);
    for (std::size_t c = 0; c < dim; ++c) {
      dx[c] = 1;
      const auto column = balance(dx, derivative(y, step, dx, 0), true);
      for (std::size_t r = 0; r <= dim; ++r)
        J(r, c) = column[r];
      dx[c] = 0;
    }
    for (double v : J.a)
      if (!std::isfinite(v)) throw std::runtime_error("equilibrium: nonfinite Jacobian");
    return J;
  }

  double consumer_price(std::size_t i, const Vector& x) const {
    double v = 0;
    for (std::size_t s = 0; s < k; ++s)
      v += base.final_share(i, s) * x[price(i, s)];
    return v;
  }
};

inline calx::linalg::Qr identified(const System& model, const Point& y, double step) {
  auto qr = calx::linalg::qr(model.jacobian(y, step));
  if (qr.rank != model.dim) throw std::runtime_error("equilibrium: rank deficient, check integration across regions");
  return qr;
}

inline void finite_response(const Vector& v) {
  for (double x : v)
    if (!std::isfinite(x)) throw std::runtime_error("equilibrium: nonfinite derivative");
}

inline double checked(double v) {
  if (!positive(v)) throw std::runtime_error("equilibrium: nonpositive or nonfinite outcome");
  return v;
}
} // namespace detail

inline Outcome simulate(const Benchmark& b, const Scenario& s, Options options = {}) {
  using namespace detail;
  const auto base = calibrate(b);
  check_scenario(b, s);
  require(positive(options.tolerance) && options.tolerance < 1 && options.max_iterations > 0 && options.steps > 0,
          "equilibrium: invalid solver options");
  const System model{b, base, s};
  const auto n = model.n, k = model.k;
  Vector x(model.dim);
  Outcome out;
  calx::solvers::SystemOptions settings;
  settings.residual = options.tolerance;
  settings.maximum_iterations = options.max_iterations;
  for (int stage = 0; stage < options.steps; ++stage) {
    const double step = static_cast<double>(stage + 1) / options.steps;
    const auto result = calx::solvers::newton_system(
        [&](const Vector& v) { return model.balance(v, model.evaluate(v, step)); },
        [&](const Vector& v) { return model.jacobian(model.evaluate(v, step), step); }, x, settings);
    if (!result.converged)
      throw std::runtime_error("equilibrium: Newton iteration failed, inspect shocks and continuation");
    x = result.x;
    out.iterations += static_cast<std::size_t>(result.iterations);
    out.residual = result.norm;
  }
  auto y = model.evaluate(x, 1.);
  identified(model, y, 1.);
  out.price_hat = Rectangular(n, k);
  out.cost_hat = Rectangular(n, k);
  out.output_hat = Rectangular(n, k);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t h = 0; h < k; ++h) {
      out.price_hat(i, h) = checked(std::exp(x[model.price(i, h)]));
      out.cost_hat(i, h) = checked(std::exp(y.cost(i, h)));
      out.output_hat(i, h) = checked((y.sales(i, h) / base.sales(i, h)) / out.cost_hat(i, h));
      checked(y.spending(i, h));
      for (std::size_t j = 0; j < n; ++j)
        if (b.purchases[h](i, j) > 0) checked(y.flows[h](i, j));
    }
    checked(y.value_added[i]);
    const auto w = checked(std::exp(x[i])), p = checked(std::exp(model.consumer_price(i, x)));
    out.wage_hat.push_back(w);
    out.consumer_price_hat.push_back(p);
    out.real_wage_hat.push_back(checked(w / p));
    out.real_consumption_hat.push_back(checked(y.budget[i] / base.budget[i] / s.labour_hat[i] / p));
    out.transfer.push_back(s.transfer_scale * base.transfer[i]);
  }
  out.purchases = std::move(y.flows);
  out.spending = std::move(y.spending);
  out.sales = std::move(y.sales);
  out.value_added = std::move(y.value_added);
  out.duty = std::move(y.duty);
  out.budget = std::move(y.budget);
  return out;
}

// Implicit first-order response to a path from the benchmark towards s.
// A ratio r follows r^h, gross tariffs follow the same log path and the
// transfer multiplier is linear. Return the derivative at h=0.
inline Response local_response(const Benchmark& b, const Scenario& s) {
  using namespace detail;
  const auto base = calibrate(b);
  check_scenario(b, s);
  const System model{b, base, s};
  const auto n = model.n, k = model.k;
  Vector zero(model.dim);
  const auto y = model.evaluate(zero, 0);
  const auto rhs = model.balance(zero, model.derivative(y, 0, zero, -1), true);
  const auto dx = calx::linalg::least_squares(identified(model, y, 0), rhs);
  auto d = model.derivative(y, 0, dx, 1);
  Response out;
  for (double v : model.balance(dx, d, true)) {
    if (!std::isfinite(v)) throw std::runtime_error("equilibrium: nonfinite linear response");
    out.residual = std::max(out.residual, std::abs(v));
  }
  out.price = Rectangular(n, k);
  out.output = Rectangular(n, k);
  for (std::size_t i = 0; i < n; ++i) {
    out.wage.push_back(dx[i]);
    const auto p = model.consumer_price(i, dx);
    out.consumer_price.push_back(p);
    out.real_wage.push_back(dx[i] - p);
    out.real_consumption.push_back(d.budget[i] / base.budget[i] - std::log(s.labour_hat[i]) - p);
    for (std::size_t h = 0; h < k; ++h) {
      out.price(i, h) = dx[model.price(i, h)];
      out.output(i, h) = d.sales(i, h) / base.sales(i, h) - d.cost(i, h);
    }
  }
  out.purchases = std::move(d.flows);
  out.cost = std::move(d.cost);
  for (const auto& m : out.purchases)
    finite_response(m.a);
  for (const auto* v :
       {&out.wage, &out.consumer_price, &out.real_wage, &out.real_consumption, &out.price.a, &out.cost.a, &out.output.a})
    finite_response(*v);
  return out;
}

} // namespace economics::equilibrium
