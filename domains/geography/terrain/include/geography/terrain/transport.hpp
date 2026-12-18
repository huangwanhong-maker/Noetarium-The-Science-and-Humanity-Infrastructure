// Mass transport, reverse sensitivities and conditional path moments.
// All calculations use one fixed conditioned surface and flow graph.
#pragma once

#include "routing.hpp"

namespace geography::terrain {

namespace detail {
inline void routing_input(const Routing& flow, std::span<const double> field, bool positive) {
  detail::field(field, flow.size(), positive);
  for (Cell i = 0; i < flow.size(); ++i)
    if (!flow.active(i) && field[i] != 0) throw std::invalid_argument("terrain: nonzero field on an inactive cell");
}
inline void check_transport(const Routing& flow, const Mask& stop, std::span<const double> decay) {
  if (!stop.empty()) {
    if (stop.size() != flow.size()) throw std::invalid_argument("terrain: stop mask size");
    for (Cell i = 0; i < flow.size(); ++i)
      if (stop[i] > 1 || (stop[i] && !flow.active(i))) throw std::invalid_argument("terrain: invalid stopping cell");
  }
  if (!decay.empty()) routing_input(flow, decay, true);
}
inline bool stops(const Mask& stop, Cell i) { return !stop.empty() && stop[i]; }
inline double attenuation(std::span<const double> decay, Cell i, const Arc& a) {
  return decay.empty() ? 0 : finite(decay[i] * a.distance);
}
} // namespace detail

struct Flux {
  Field through;     // total arriving, including local supply
  Field intercepted; // stopped at specified cells, including specified outlets
  Field exported;    // at remaining outlets
  Field lost;        // along the outward links at a sender
};

// Nonnegative supply, optionally stopped upon first visit or reduced
// along links by exp(-decay[i] * length). Without either, the through
// field for cell area as supply is total contributing area.
inline Flux transport(const Routing& flow, std::span<const double> supply, const Mask& stop = {},
                      std::span<const double> decay = {}) {
  detail::routing_input(flow, supply, true);
  detail::check_transport(flow, stop, decay);
  const Cell n = flow.size();
  Flux out{Field(supply.begin(), supply.end()), Field(n), Field(n), Field(n)};
  for (Cell i : flow.order()) {
    double value = detail::finite(out.through[i]);
    if (detail::stops(stop, i)) {
      out.intercepted[i] = value;
      continue;
    }
    if (flow.outlet(i)) {
      out.exported[i] = value;
      continue;
    }
    for (auto a : flow.arcs(i)) {
      const double moved = a.fraction * value;
      const double exponent = detail::attenuation(decay, i, a);
      out.through[a.to] += moved * std::exp(-exponent);
      out.lost[i] += moved * (-std::expm1(-exponent));
    }
    detail::finite(out.lost[i]);
  }
  return out;
}

// W = sum_i reward[i] * through[i]. A nonzero reward may be paid on
// several successive visits unless the first such visit stops transport.
struct Sensitivity {
  double objective = 0;
  Field supply;        // dW/d supply[i]
  Field decay;         // dW/d decay[i], evaluated at zero when omitted
  double exponent = 0; // dW/d exponent for multiple, zero otherwise
  Field level;         // multiple only, conditioned levels with links and flat ties frozen
};

inline Sensitivity sensitivity(const Routing& flow, std::span<const double> supply, std::span<const double> reward,
                               const Mask& stop = {}, std::span<const double> decay = {}) {
  detail::routing_input(flow, reward, false);
  auto flux = transport(flow, supply, stop, decay);
  const auto n = flow.size();
  Sensitivity out{0, Field(reward.begin(), reward.end()), Field(n), 0,
                  Field(flow.rule().method == Method::multiple ? n : 0)};
  for (auto it = flow.order().rbegin(); it != flow.order().rend(); ++it) {
    const Cell i = *it;
    out.objective += flux.through[i] * reward[i];
    if (detail::stops(stop, i)) continue;
    auto next = [&](const Arc& a) { return out.supply[a.to] * std::exp(-detail::attenuation(decay, i, a)); };
    double avg = 0;
    for (auto a : flow.arcs(i)) {
      const double w = a.fraction * next(a);
      avg += w;
      out.decay[i] -= flux.through[i] * w * a.distance;
    }
    out.supply[i] = detail::finite(out.supply[i] + avg);
    detail::finite(out.decay[i]);
    // The fractions of a multiple-flow row are a softmax of p log(slope).
    // Elevation derivatives do not describe rerouting at ties or a DEM refill.
    if (flow.rule().method == Method::multiple && flow.flat_rank(i) == 0 && flow.arcs(i).size() > 1)
      for (auto a : flow.arcs(i)) {
        const double t = flux.through[i] * a.fraction * (next(a) - avg);
        out.exponent += t * std::log(a.slope);
        const double u = t * flow.rule().exponent / (flow.level(i) - flow.level(a.to));
        out.level[i] += u;
        out.level[a.to] -= u;
      }
  }
  detail::finite(out.objective);
  detail::finite(out.exponent);
  for (double x : out.level)
    detail::finite(x);
  return out;
}

struct Arrival {
  double distance = 0; // average distance to first target
  double distance_variance = 0;
  double target = 0; // average target elevation or attribute
  double target_variance = 0;
  double covariance = 0; // distance with target attribute
};

struct Passage {
  double probability = 0;
  std::optional<Arrival> conditional; // undefined without a path
};

// Conditional mixture via total covariance. Use attenuated branch
// weights when decay is specified. An unmarked outlet is a failure.
inline std::vector<Passage> first_hit(const Routing& flow, const Mask& targets, std::span<const double> attribute,
                                      std::span<const double> decay = {}) {
  detail::check_transport(flow, targets, decay);
  detail::routing_input(flow, attribute, false);
  std::vector<Passage> result(flow.size());
  for (auto it = flow.order().rbegin(); it != flow.order().rend(); ++it) {
    const Cell i = *it;
    auto& out = result[i];
    if (detail::stops(targets, i)) {
      out = {1., Arrival{0., 0., attribute[i], 0., 0.}};
      continue;
    }
    for (auto a : flow.arcs(i)) {
      const auto& child = result[a.to];
      const double p = a.fraction * child.probability * std::exp(-detail::attenuation(decay, i, a));
      if (!p) continue;
      const auto& v = *child.conditional;
      const double length = detail::finite(v.distance + a.distance);
      if (!out.conditional) {
        out = {p, Arrival{length, v.distance_variance, v.target, v.target_variance, v.covariance}};
        continue;
      }
      auto& u = *out.conditional;
      double sum = out.probability + p, w = p / sum, r = out.probability / sum;
      const double dx = length - u.distance, dy = v.target - u.target;
      u.covariance = detail::finite(r * u.covariance + w * v.covariance + w * r * dx * dy);
      u.distance_variance = detail::finite(r * u.distance_variance + w * v.distance_variance + w * r * dx * dx);
      u.target_variance = detail::finite(r * u.target_variance + w * v.target_variance + w * r * dy * dy);
      u.distance = detail::finite(u.distance + w * dx);
      u.target = detail::finite(u.target + w * dy);
      out.probability = sum;
    }
  }
  return result;
}
} // namespace geography::terrain
