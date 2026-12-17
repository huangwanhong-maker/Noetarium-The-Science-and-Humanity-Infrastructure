// Receding-horizon impulsive tracking, deterministic contingencies and nonlinear replay.
// Control vectors are scaled by the impulse cost scale. See cislunar/constrained.md.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>
#include <navigation/cislunar/stationkeeping.hpp>

namespace navigation::cislunar {

struct FlightLimits {
  std::vector<double> caps;  // speed, per departure. Zero means a known blackout.
  double budget;             // sum of impulse magnitudes over the whole flight
  std::size_t horizon = 4;
  double corridor = std::numeric_limits<double>::infinity();  // diagnostic position threshold at nodes
};

struct FlightCase {
  State initial_error{};
  std::vector<State> estimate_errors;  // optional additive errors at departures
  std::vector<Vec3> execution_errors;  // optional additive errors on attempted nonzero impulses
  std::vector<std::size_t> missed;     // unforeseen failures, zero-based departures
};

struct FlightRecord {
  std::vector<State> states;           // before each burn, including the final arrival
  std::vector<Vec3> command, applied;
  std::vector<double> error, spent;    // position error and cumulative cost at the nodes
  double peak = 0;
  bool inside = true, converged = true;  // corridor and all subproblem convergence tests
};

struct FlightEnsemble {
  std::vector<FlightRecord> runs;
  State mean_terminal_error{};
  dynamics::Square<6> terminal_covariance{};  // population covariance over equally weighted cases
  std::size_t violations = 0, unconverged = 0;
};

namespace flight_detail {
using Vector = std::vector<double>;

// Euclidean projection onto per-burn balls with a joint sum-of-norms budget. The one
// nonnegative multiplier shrinks every magnitude before the individual caps apply.
inline void project(Vector& u, const Vector& cap, double budget) {
  Vector length(cap.size());
  for (std::size_t k = 0; k < cap.size(); ++k)
    length[k] = std::hypot(u[3*k],u[3*k+1],u[3*k+2]);
  auto sum = [&](double lambda) {
    double total = 0;
    for (std::size_t k = 0; k < cap.size(); ++k) total += std::clamp(length[k] - lambda,0.0,cap[k]);
    return total;
  };
  double lambda = 0;
  if (sum(0) > budget) {
    double lo = 0, hi = *std::max_element(length.begin(),length.end());
    for (int j = 0; j < 60; ++j) {
      const double mid = (lo + hi) / 2;
      if (sum(mid) > budget) lo = mid; else hi = mid;
    }
    lambda = hi;
  }
  for (std::size_t k = 0; k < cap.size(); ++k) {
    const double scale = length[k] == 0 ? 0 : std::clamp(length[k] - lambda,0.0,cap[k]) / length[k];
    for (std::size_t d = 0; d < 3; ++d) u[3*k+d] *= scale;
  }
}

struct Window {
  calx::linalg::Rectangular states, actions;  // weighted free response and response to scaled burns
  Vector defect, caps;
  calx::linalg::Matrix H;
  double bound = 0;

  Vec3 first(const State& error, double budget, bool& converged) const {
    using namespace calx::linalg;
    if (budget == 0 || caps.front() == 0) return {};
    auto target = multiply(states,error);
    for (std::size_t i = 0; i < target.size(); ++i) target[i] = -target[i] - defect[i];
    const auto b = multiply_transpose(actions,target);
    Vector u = cholesky_solve(cholesky(H),b);
    project(u,caps,budget);
    // H = I + AᵀA, so the strong convexity constant is at least 1. The absolute
    // row sum bounds its largest eigenvalue. Test the projected gradient at u itself.
    auto step = [&](const Vector& v) {
      auto y = multiply(H,v);
      for (std::size_t i = 0; i < y.size(); ++i) y[i] = v[i] - (y[i]-b[i]) / bound;
      project(y,caps,budget);
      return y;
    };
    Vector previous = u;
    const double momentum = (std::sqrt(bound)-1) / (std::sqrt(bound)+1);
    for (int iter = 0; iter < 2000; ++iter) {
      const auto trial = step(u);
      double gap = 0, scale = 1;
      for (std::size_t j = 0; j < u.size(); ++j) {
        gap = std::max(gap,std::abs(trial[j]-u[j]));
        scale = std::max(scale,std::abs(u[j]));
      }
      if (bound * gap <= 1e-8 * scale) return {u[0],u[1],u[2]};
      Vector v = u;
      for (std::size_t j = 0; j < u.size(); ++j) v[j] += momentum * (u[j]-previous[j]);
      previous = u;
      u = step(v);
    }
    converged = false;
    return {u[0],u[1],u[2]};
  }
};

inline Window window(const TrackingPlan& plan, const std::vector<State>& defects, TrackingScales scales,
                     const FlightLimits& limits, std::size_t start) {
  using namespace calx::linalg;
  const auto count = std::min(limits.horizon, plan.corrections.size()-start);
  Window w;
  w.states = Rectangular(6*count,6);
  w.actions = Rectangular(6*count,3*count);
  w.defect.resize(6*count);
  auto F = dynamics::identity_matrix<6>();
  Rectangular A(6,3*count);
  State d{};
  for (std::size_t j = 0; j < count; ++j) {
    const auto& phi = plan.corrections[start+j].open;
    for (std::size_t i = 0; i < 3; ++i) A(i+3,3*j+i) = scales.impulse;
    F = dynamics::multiply<6>(phi,F);
    d = dynamics::multiply<6>(phi,d);
    A = Rectangular::from_square(dynamics::dense(phi)) * A;
    w.caps.push_back(limits.caps[start+j] / scales.impulse);
    for (std::size_t i = 0; i < 6; ++i) {
      const double scale = i < 3 ? scales.position : scales.velocity;
      d[i] += defects[start+j][i];
      w.defect[6*j+i] = d[i] / scale;
      for (std::size_t k = 0; k < 6; ++k) w.states(6*j+i,k) = F[i][k] / scale;
      for (std::size_t k = 0; k < 3*count; ++k) w.actions(6*j+i,k) = A(i,k) / scale;
    }
  }
  w.H = gram(w.actions);
  for (std::size_t i = 0; i < w.H.n; ++i) {
    w.H(i,i) += 1;
    double row = 0;
    for (std::size_t j = 0; j < w.H.n; ++j) row += std::abs(w.H(i,j));
    if (!std::isfinite(row)) throw std::domain_error("ill-scaled tracking horizon");
    w.bound = std::max(w.bound,row);
  }
  return w;
}
}  // namespace flight_detail

template<class Field>
inline FlightEnsemble constrained_tracking(const Field& field, const Nodes& path, TrackingScales scales,
                                            const FlightLimits& limits, const std::vector<FlightCase>& cases,
                                            const dynamics::FlowOptions& precision = PRECISION) {
  using namespace physis::geometry::operators;
  const auto plan = stationkeeping(field,path,scales,precision);
  const auto n = plan.corrections.size();
  if (limits.caps.size() != n || !limits.horizon || cases.empty() || !(limits.corridor >= 0) ||
      !(limits.budget >= 0 && std::isfinite(limits.budget / scales.impulse)))
    throw std::invalid_argument("invalid flight limits, horizon or empty ensemble");
  for (double cap : limits.caps)
    if (!(cap >= 0 && std::isfinite(cap / scales.impulse))) throw std::invalid_argument("invalid impulse cap");
  std::vector<State> defects(n);
  for (std::size_t k = 0; k < n; ++k) {
    const auto y = dynamics::flow<6>(field,path.times[k],path.states[k],path.times[k+1],precision).x;
    for (std::size_t j = 0; j < 6; ++j) defects[k][j] = y[j] - path.states[k+1][j];
  }
  std::vector<flight_detail::Window> windows;
  for (std::size_t k = 0; k < n; ++k) windows.push_back(flight_detail::window(plan,defects,scales,limits,k));

  FlightEnsemble out;
  for (const auto& scenario : cases) {
    if ((!scenario.estimate_errors.empty() && scenario.estimate_errors.size() != n) ||
        (!scenario.execution_errors.empty() && scenario.execution_errors.size() != n))
      throw std::invalid_argument("error sequences must be empty or include every departure");
    auto validate = [](const auto& vector) {
      for (double v : vector) if (!std::isfinite(v)) throw std::invalid_argument("nonfinite flight error");
    };
    validate(scenario.initial_error);
    for (const auto& e : scenario.estimate_errors) validate(e);
    for (const auto& e : scenario.execution_errors) validate(e);
    std::vector<bool> missed(n);
    for (auto index : scenario.missed) {
      if (index >= n) throw std::invalid_argument("missed burn index out of range");
      missed[index] = true;
    }
    FlightRecord run;
    State x = path.states.front(), deviation{};
    for (std::size_t j = 0; j < 6; ++j) x[j] += scenario.initial_error[j];
    double spent = 0;
    for (std::size_t k = 0; k <= n; ++k) {
      for (std::size_t j = 0; j < 6; ++j) deviation[j] = x[j] - path.states[k][j];
      run.states.push_back(x);
      run.spent.push_back(spent);
      run.error.push_back(std::hypot(deviation[0],deviation[1],deviation[2]));
      run.peak = std::max(run.peak,run.error.back());
      if (k == n) break;
      if (!scenario.estimate_errors.empty())
        for (std::size_t j = 0; j < 6; ++j) deviation[j] += scenario.estimate_errors[k][j];
      const double available = std::max(0.0,limits.budget-spent);
      auto dv = scales.impulse * windows[k].first(deviation,available/scales.impulse,run.converged);
      run.command.push_back(dv);
      if (missed[k]) dv = {};
      else if (!scenario.execution_errors.empty() && mechanics::norm(dv) > 0) dv = dv + scenario.execution_errors[k];
      const double cap = std::min(available,limits.caps[k]);
      if (mechanics::norm(dv) > cap) dv = (cap / mechanics::norm(dv)) * dv;
      spent += mechanics::norm(dv);
      run.applied.push_back(dv);
      for (std::size_t j = 0; j < 3; ++j) x[3+j] += dv[j];
      x = dynamics::flow<6>(field,path.times[k],x,path.times[k+1],precision).x;
    }
    run.inside = run.peak <= limits.corridor;
    if (!run.inside) ++out.violations;
    if (!run.converged) ++out.unconverged;
    for (std::size_t j = 0; j < 6; ++j) out.mean_terminal_error[j] += deviation[j] / cases.size();
    out.runs.push_back(std::move(run));
  }
  for (const auto& run : out.runs) {
    State centred{};
    for (std::size_t i = 0; i < 6; ++i) centred[i] = run.states.back()[i] - path.states.back()[i] - out.mean_terminal_error[i];
    for (std::size_t i = 0; i < 6; ++i)
      for (std::size_t j = 0; j < 6; ++j) out.terminal_covariance[i][j] += centred[i] * centred[j] / cases.size();
  }
  return out;
}

}  // namespace navigation::cislunar
