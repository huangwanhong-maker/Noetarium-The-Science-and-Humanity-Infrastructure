// Impulsive, finite-horizon tracking of time-tagged cislunar trajectories.
// State order (r, v). For AmongBodies use ICRF axes, m, m/s, s from the field's TDB epoch.
// For a restricted problem use the same rotating frame and canonical units throughout.
// See theory/astrodynamics.md for the objective, reference defects and uncertainty model.
#pragma once

#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/rectangular.hpp>
#include <navigation/cislunar/ephemeris.hpp>

namespace navigation::cislunar {

struct TrackingScales {
  double position, velocity, impulse;  // error sizes given equal cost
};

struct Correction {
  State reference;
  Vec3 bias{};  // feedforward for gaps along the reference
  std::array<State, 3> gain{};
  dynamics::Square<6> open{}, closed{};  // one arc, without and with feedback

  Vec3 command(const State& estimate) const {
    Vec3 u = bias;
    for (std::size_t j = 0; j < 6; ++j) {
      if (!std::isfinite(estimate[j])) throw std::invalid_argument("stationkeeping: non-finite estimate");
      for (std::size_t i = 0; i < 3; ++i) u[i] -= gain[i][j] * (estimate[j] - reference[j]);
    }
    return u;
  }
};

struct TrackingPlan {
  std::vector<double> times;
  std::vector<Correction> corrections;  // one at each departure, none at the final point
};

// x' = A(x + E u) + d, where x is the error from the reference and E inserts
// a velocity increment. The value function at arrival is x'ᵀP x' + 2 pᵀx' + c.
// Add the tracking cost Q at arrival, then minimise over u at departure.
template <class Field>
inline TrackingPlan stationkeeping(const Field& field, const Nodes& path, TrackingScales scales,
                                   const dynamics::FlowOptions& precision = PRECISION) {
  using namespace calx::linalg;
  if (path.times.size() < 2 || path.states.size() != path.times.size())
    throw std::invalid_argument("stationkeeping: need a state at each of at least two times");
  for (std::size_t k = 0; k < path.times.size(); ++k) {
    if (!std::isfinite(path.times[k]) || (k && path.times[k] <= path.times[k - 1]))
      throw std::invalid_argument("stationkeeping: reference times must increase");
    for (double v : path.states[k])
      if (!std::isfinite(v)) throw std::invalid_argument("stationkeeping: non-finite reference");
  }
  auto weight = [](double scale) {
    const double w = 1 / scale / scale;
    if (!(scale > 0 && w > 0 && std::isfinite(w))) throw std::invalid_argument("stationkeeping: invalid scale");
    return w;
  };
  const double R = weight(scales.impulse);
  Matrix P(6), Q(6);
  for (std::size_t i = 0; i < 6; ++i) Q(i, i) = weight(i < 3 ? scales.position : scales.velocity);
  State p{};
  TrackingPlan plan{path.times, std::vector<Correction>(path.times.size() - 1)};
  for (std::size_t k = plan.corrections.size(); k-- > 0;) {
    auto& law = plan.corrections[k];
    law.reference = path.states[k];
    const auto step = dynamics::transition<6>(field, path.times[k], law.reference, path.times[k + 1], precision);
    law.open = step.phi;
    const Matrix A = dynamics::dense(step.phi), W = Q + P, G = transpose(A) * W * A;
    State d{};
    for (std::size_t i = 0; i < 6; ++i) d[i] = step.x[i] - path.states[k + 1][i];
    auto h = multiply(W, d);
    for (std::size_t i = 0; i < 6; ++i) h[i] += p[i];
    const auto g = multiply(transpose(A), h);

    Matrix H(3);
    for (std::size_t i = 0; i < 3; ++i)
      for (std::size_t j = 0; j < 3; ++j) H(i, j) = G(i + 3, j + 3) + (i == j ? R : 0);
    const auto factor = cholesky(H);
    const auto offset = cholesky_solve(factor, Vec3{g[3], g[4], g[5]});
    for (std::size_t i = 0; i < 3; ++i) law.bias[i] = -offset[i];
    for (std::size_t j = 0; j < 6; ++j) {
      const auto col = cholesky_solve(factor, Vec3{G(3, j), G(4, j), G(5, j)});
      for (std::size_t i = 0; i < 3; ++i) law.gain[i][j] = col[i];
    }

    // Use a sum of positive terms for P, avoiding a subtraction of large matrices.
    law.closed = step.phi;
    for (std::size_t i = 0; i < 6; ++i)
      for (std::size_t j = 0; j < 6; ++j)
        for (std::size_t a = 0; a < 3; ++a) law.closed[i][j] -= step.phi[i][a + 3] * law.gain[a][j];
    const Matrix F = dynamics::dense(law.closed);
    P = transpose(F) * W * F;
    const auto linear = multiply(transpose(F), h);
    for (std::size_t i = 0; i < 6; ++i) {
      p[i] = linear[i];
      for (std::size_t j = 0; j < 6; ++j)
        for (std::size_t a = 0; a < 3; ++a) P(i, j) += R * law.gain[a][i] * law.gain[a][j];
    }
  }
  return plan;
}

// Dispersion about the mean. Independent fresh estimation and execution errors
// at every departure. Keep all induced cross-correlations in the propagated state.
struct TrackingNoise {
  State initial_sigma{}, estimate_sigma{};
  Vec3 execution_sigma{};
};

inline std::vector<dynamics::Square<6>> tracking_covariance(const TrackingPlan& plan, const TrackingNoise& noise) {
  auto variance = [](double s) {
    if (!(s >= 0 && std::isfinite(s * s))) throw std::invalid_argument("stationkeeping: invalid standard deviation");
    return s * s;
  };
  std::vector<dynamics::Square<6>> out(plan.corrections.size() + 1);
  for (std::size_t i = 0; i < 6; ++i) out[0][i][i] = variance(noise.initial_sigma[i]);
  for (std::size_t k = 0; k < plan.corrections.size(); ++k) {
    const auto& law = plan.corrections[k];
    const auto fp = dynamics::multiply(law.closed, out[k]);
    for (std::size_t i = 0; i < 6; ++i)
      for (std::size_t j = 0; j <= i; ++j) {
        double v = 0;
        for (std::size_t a = 0; a < 6; ++a) {
          const double di = law.closed[i][a] - law.open[i][a], dj = law.closed[j][a] - law.open[j][a];
          v += fp[i][a] * law.closed[j][a] + di * dj * variance(noise.estimate_sigma[a]);
        }
        for (std::size_t a = 0; a < 3; ++a)
          v += law.open[i][a + 3] * law.open[j][a + 3] * variance(noise.execution_sigma[a]);
        out[k + 1][i][j] = out[k + 1][j][i] = v;
      }
  }
  return out;
}

}  // namespace navigation::cislunar
