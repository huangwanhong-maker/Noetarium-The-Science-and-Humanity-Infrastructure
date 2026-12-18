// One adjoint solve for the effect of every route, productivity and supply
// change on a weighted sum of log real consumption per worker.
#pragma once

#include <economics/equilibrium/counterfactual.hpp>

namespace economics::equilibrium {

struct Exposure {
  Routes transport, gross_tariff; // log changes in iceberg cost and in 1 + rate
  Rectangular productivity;       // log Hicks-neutral productivity
  Vector labour;                  // log workforce
  double transfers = 0;           // additive change in the common transfer multiplier
  double residual = 0;            // largest absolute adjoint residual
};

// Weights need not be normalized. For one region, use a unit vector. A
// difference of two unit vectors gives relative consumption incidence.
inline Exposure exposure(const Benchmark& b, const Vector& weights) {
  using namespace detail;
  const auto base = calibrate(b);
  const auto s = unchanged(b);
  const System model{b, base, s};
  const auto n = model.n, k = model.k;
  require(weights.size() == n, "equilibrium: one weight per region");
  for (double w : weights)
    require(std::isfinite(w), "equilibrium: nonfinite welfare weight");

  Vector dx(model.dim), gradient(model.dim);
  const auto y = model.evaluate(dx, 0);
  for (std::size_t c = 0; c < model.dim; ++c) {
    dx[c] = 1;
    const auto d = model.derivative(y, 0, dx, 0);
    for (std::size_t i = 0; i < n; ++i)
      gradient[c] += weights[i] * (d.budget[i] / base.budget[i] - model.consumer_price(i, dx));
    dx[c] = 0;
  }
  // J P = Q R. Solve J^T lambda = gradient with the minimum-norm
  // multiplier. Rank is checked even for an objective with zero gradient.
  const auto J = model.jacobian(y, 0);
  const auto qr = calx::linalg::qr(J);
  if (qr.rank != model.dim) throw std::runtime_error("equilibrium: unidentified incidence");
  Vector permuted(model.dim);
  for (std::size_t c = 0; c < model.dim; ++c)
    permuted[c] = gradient[qr.permutation[c]];
  auto z = calx::linalg::solve_upper_transpose(calx::linalg::r_factor(qr), permuted);
  z.resize(model.dim + 1);
  const auto lambda = calx::linalg::apply_q(qr, z);
  Exposure out{Routes(k, Matrix(n)), Routes(k, Matrix(n)), Rectangular(n, k), Vector(n)};
  const auto check = calx::linalg::multiply_transpose(J, lambda);
  for (std::size_t c = 0; c < model.dim; ++c) {
    const auto err = std::abs(check[c] - gradient[c]);
    if (!std::isfinite(err)) throw std::runtime_error("equilibrium: nonfinite incidence");
    out.residual = std::max(err, out.residual);
  }

  // In dW - lambda^T dF, collect the coefficients of a unit of budget
  // and a unit of producer revenue. This includes intermediate demand.
  Vector budget(n);
  Rectangular producer(n, k);
  for (std::size_t i = 0; i < n; ++i) {
    budget[i] = weights[i] / base.budget[i];
    for (std::size_t h = 0; h < k; ++h)
      budget[i] += base.final_share(i, h) * lambda[model.spending(i, h)] / base.spending(i, h);
    for (std::size_t g = 0; g < k; ++g) {
      producer(i, g) = base.labour_share(i, g) * lambda[i] / base.value_added[i];
      for (std::size_t h = 0; h < k; ++h)
        producer(i, g) += b.inputs[i](h, g) * lambda[model.spending(i, h)] / base.spending(i, h);
    }
    out.labour[i] = base.value_added[i] * (budget[i] - lambda.back() / model.world) - weights[i] - lambda[i];
    out.transfers += budget[i] * base.transfer[i];
  }
  // Changing one delivered price alters its own and all rival shares
  // through a single CES mean. Tariffs also move a unit of net revenue
  // from the producer to the importing household at fixed purchaser value.
  Vector value(n);
  for (std::size_t j = 0; j < n; ++j)
    for (std::size_t g = 0; g < k; ++g) {
      double mean = 0;
      for (std::size_t i = 0; i < n; ++i) {
        const double t = b.tariff[g](i, j);
        value[i] = (producer(i, g) + t * budget[j]) / (1 + t);
        mean += value[i] * b.purchases[g](i, j) / base.spending(j, g);
      }
      for (std::size_t i = 0; i < n; ++i) {
        const auto f = b.purchases[g](i, j);
        const auto route = f * (lambda[model.price(j, g)] / base.spending(j, g) - b.elasticity[g] * (value[i] - mean));
        out.transport[g](i, j) = route;
        if (i != j) out.gross_tariff[g](i, j) = route + f / (1 + b.tariff[g](i, j)) * (budget[j] - producer(i, g));
        out.productivity(i, g) -= route;
      }
    }
  for (const auto& m : out.transport)
    finite_response(m.a);
  for (const auto& m : out.gross_tariff)
    finite_response(m.a);
  finite_response(out.productivity.a);
  finite_response(out.labour);
  if (!std::isfinite(out.transfers)) throw std::runtime_error("equilibrium: nonfinite transfer derivative");
  return out;
}
} // namespace economics::equilibrium
