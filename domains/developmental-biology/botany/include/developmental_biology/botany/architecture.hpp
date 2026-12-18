// A rooted geometric interpretation of a bracketed L-system.
#pragma once

#include <developmental_biology/botany/lindenmayer.hpp>
#include <physis/geometry/rotation.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace developmental_biology::botany {
using physis::geometry::Rotation;
using physis::geometry::Vec3;

// The local axes +x, +y, +z are heading, left and up. All angles in radians.
struct Turtle {
  Vec3 origin{};
  Rotation frame{};
  double step = 1., radius = .03;
  double yaw = std::numbers::pi / 6, pitch = std::numbers::pi / 6, roll = std::numbers::pi / 2;
  double step_factor = .75, radius_factor = .7;
  std::size_t max_symbols = 1'000'000, max_stack = 4096;
};

struct Node {
  Vec3 position{};
  std::size_t parent = 0;
  double radius = 0.;  // cylinder from parent to this node
  std::size_t bracket_depth = 0;
};
struct Organ {
  std::size_t node;
  Rotation frame;
};
struct Architecture {
  // Node 0 is the base point. Other nodes have exactly one earlier parent.
  std::vector<Node> nodes;
  std::vector<Organ> organs;
};

namespace detail {
inline double positive(double x) {
  if (!(x > 0 && std::isfinite(x))) throw std::domain_error("botanical scale must be positive and finite");
  return x;
}
inline void check_position(const Vec3& x) {
  for (double a : x)
    if (!std::isfinite(a)) throw std::domain_error("nonfinite botanical coordinate");
}
inline Rotation normalized(Rotation r) {
  positive(std::hypot(std::hypot(r.w(), r.x()), std::hypot(r.y(), r.z())));
  return Rotation::from_quaternion(r.w(), r.x(), r.y(), r.z());
}
} // namespace detail

inline Architecture develop(const LSystem& grammar, std::size_t generation, const Turtle& t = {}) {
  using namespace physis::geometry::operators;
  detail::check_position(t.origin);
  for (double a : {t.yaw, t.pitch, t.roll})
    if (!std::isfinite(a)) throw std::invalid_argument("nonfinite turtle turn");
  detail::positive(t.step_factor);
  detail::positive(t.radius_factor);
  const Rotation yaw = Rotation::about({0, 0, 1}, t.yaw);
  const Rotation pitch = Rotation::about({0, 1, 0}, t.pitch);
  const Rotation roll = Rotation::about({1, 0, 0}, t.roll);
  const Rotation reverse = Rotation::about({0, 0, 1}, std::numbers::pi);

  struct State {
    std::size_t node;
    Rotation frame;
    double step, radius;
  };
  State state{0, detail::normalized(t.frame), detail::positive(t.step), detail::positive(t.radius)};
  std::vector<State> stack;
  Architecture plant;
  plant.nodes.push_back({t.origin});
  auto turn = [&](Rotation local) { state.frame = detail::normalized(state.frame * local); };
  grammar.stream(generation, t.max_symbols, [&](char c) {
    switch (c) {
      case 'F': {
        const auto& from = plant.nodes[state.node].position;
        const auto step = state.step * state.frame.apply({1, 0, 0});
        const auto to = from + step;
        detail::check_position(to);
        detail::positive(physis::geometry::norm(to - from));
        if (physis::geometry::norm((to - from) - step) >
            std::sqrt(std::numeric_limits<double>::epsilon()) * state.step)
          throw std::domain_error("turtle step loses precision at this position");
        plant.nodes.push_back({to, state.node, state.radius, stack.size()});
        state.node = plant.nodes.size() - 1;
        break;
      }
      case 'L': plant.organs.push_back({state.node, state.frame}); break;
      case '[':
        if (stack.size() == t.max_stack) throw std::length_error("turtle stack limit exceeded");
        stack.push_back(state);
        break;
      case ']':
        if (stack.empty()) throw std::logic_error("empty turtle stack");
        state = stack.back();
        stack.pop_back();
        break;
      case '+': turn(yaw); break;
      case '-': turn(yaw.inverse()); break;
      case '&': turn(pitch); break;
      case '^': turn(pitch.inverse()); break;
      case '\\': turn(roll); break;
      case '/': turn(roll.inverse()); break;
      case '|': turn(reverse); break;
      case '>': state.step = detail::positive(state.step * t.step_factor); break;
      case '!': state.radius = detail::positive(state.radius * t.radius_factor); break;
      default: break; // Other nonterminals have no geometric action.
    }
  });
  return plant;
}

struct BranchStatistics {
  double total_length = 0., cylinder_volume = 0., longest_path = 0.;
  std::size_t junctions = 0, tips = 0, order = 0;
  // Per-node quantities. Order and downstream tips include the base.
  std::vector<std::size_t> children, downstream_tips, strahler;
  std::vector<double> path_length;
};

inline BranchStatistics statistics(const Architecture& plant) {
  using namespace physis::geometry::operators;
  const auto n = plant.nodes.size();
  if (!n || plant.nodes[0].parent != 0) throw std::invalid_argument("invalid plant base");
  detail::check_position(plant.nodes[0].position);
  for (const auto& organ : plant.organs) {
    if (organ.node >= n) throw std::invalid_argument("unknown organ attachment");
    detail::normalized(organ.frame);
  }
  BranchStatistics s;
  s.children.resize(n);
  s.downstream_tips.resize(n);
  s.strahler.resize(n);
  s.path_length.resize(n);
  long double length = 0., volume = 0.;
  for (std::size_t i = 1; i < n; ++i) {
    const auto& node = plant.nodes[i];
    const auto p = node.parent;
    if (p >= i) throw std::invalid_argument("a plant parent must precede its child");
    ++s.children[p];
    const auto d = detail::positive(physis::geometry::norm(node.position - plant.nodes[p].position));
    length += d;
    const long double r = detail::positive(node.radius);
    volume += std::numbers::pi_v<long double> * r * r * d;
    s.path_length[i] = s.path_length[p] + d;
    s.longest_path = std::max(s.longest_path, s.path_length[i]);
  }
  if (n == 1) return s;
  s.total_length = detail::positive(static_cast<double>(length));
  s.cylinder_volume = detail::positive(static_cast<double>(volume));

  // Keep the maximum unincremented until all children have contributed.
  // This matters when a later child exceeds a repeated lower order.
  std::vector<bool> repeated(n);
  for (std::size_t i = n; i-- > 0;) {
    if (s.children[i] == 0) s.strahler[i] = s.downstream_tips[i] = 1;
    if (s.children[i] > 1) ++s.junctions;
    if (repeated[i]) ++s.strahler[i];
    if (i == 0) break;
    const auto p = plant.nodes[i].parent;
    s.downstream_tips[p] += s.downstream_tips[i];
    if (s.strahler[i] > s.strahler[p]) {
      s.strahler[p] = s.strahler[i];
      repeated[p] = false;
    } else if (s.strahler[i] == s.strahler[p]) repeated[p] = true;
  }
  s.tips = s.downstream_tips[0];
  s.order = s.strahler[0];
  return s;
}

// Equal demand per terminal tip. Includes the virtual incoming pipe at the
// base. The default conserves cross-sectional area at every junction.
inline std::vector<double> pipe_radii(const Architecture& plant, double tip_radius, double exponent = 2.) {
  detail::positive(tip_radius);
  detail::positive(exponent);
  const auto s = statistics(plant);
  std::vector<double> radii(s.downstream_tips.size());
  for (std::size_t i = 0; i < radii.size(); ++i)
    if (s.downstream_tips[i])
      radii[i] = detail::positive(tip_radius * std::pow(double(s.downstream_tips[i]), 1. / exponent));
  return radii;
}
} // namespace developmental_biology::botany
