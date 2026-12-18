// Stationary transition paths, conditional first-passage times, and routes.
#pragma once
#include "model.hpp"

namespace molecular_science::kinetics {
using Group = std::vector<std::size_t>;
struct Basins {
  Group source, target;
};

namespace detail {
enum class Side { interior, source, target };
using Sides = std::vector<Side>;
inline Sides labels(std::size_t n, const Basins& sets) {
  require(!sets.source.empty() && !sets.target.empty(), "two nonempty basins required");
  Sides side(n, Side::interior);
  for (auto basin : {Side::source, Side::target}) {
    for (auto i : (basin == Side::source ? sets.source : sets.target)) {
      require(i < n && side[i] == Side::interior, "out-of-range or repeated basin member");
      side[i] = basin;
    }
  }
  return side;
}

// Dirichlet solve. Write the diagonal as total exit probability to
// retain rare transitions when 1 - p_ii loses significant digits.
inline Vector boundary_value(const Matrix& p, const Sides& side, Side success, bool absorbing_source, double boundary,
                             std::span<const double> forcing = {}) {
  Matrix a(p.n);
  Vector b(p.n);
  for (std::size_t i = 0; i < p.n; ++i)
    if (side[i] == success || (absorbing_source && side[i] != Side::interior)) {
      a(i, i) = 1;
      b[i] = side[i] == success ? boundary : 0.;
    } else {
      b[i] = forcing.empty() ? 0. : forcing[i];
      for (std::size_t j = 0; j < p.n; ++j)
        if (i != j) {
          a(i, i) += p(i, j);
          a(i, j) = -p(i, j);
        }
    }
  auto x = calx::linalg::solve(std::move(a), std::move(b));
  for (std::size_t i = 0; i < p.n; ++i) {
    auto& v = x[i];
    if (side[i] == success)
      v = boundary;
    else if (absorbing_source && side[i] != Side::interior)
      v = 0.;
    if (!std::isfinite(v) || v < -1e-10) throw std::runtime_error("unresolved kinetic boundary problem");
    v = std::max(v, 0.);
  }
  return x;
}
inline Vector committor(const Matrix& p, const Sides& side, Side success) {
  auto q = boundary_value(p, side, success, true, 1.);
  for (auto& v : q) {
    if (v > 1 + 1e-9) throw std::runtime_error("committor above one");
    v = std::min(1., v);
  }
  return q;
}
} // namespace detail

struct Passage {
  Vector mean, standard_deviation;
};

// First entry into any target. The clock starts at zero in the given state.
inline Passage first_passage(const Model& model, const Group& target) {
  const auto n = model.size();
  detail::require(!target.empty(), "missing first-passage target");
  detail::Sides side(n, detail::Side::interior);
  for (auto i : target) {
    detail::require(i < n && side[i] == detail::Side::interior, "invalid first-passage target");
    side[i] = detail::Side::target;
  }
  const auto& p = model.transition();
  auto time = detail::boundary_value(p, side, detail::Side::target, false, 0., Vector(n, 1.));
  // Solve for the conditional variance using total variance. This avoids
  // subtracting two large raw moments for almost deterministic passage times.
  Vector variance(n);
  for (std::size_t i = 0; i < n; ++i)
    if (side[i] == detail::Side::interior) {
      long double noise = 0;
      for (std::size_t j = 0; j < n; ++j) {
        const auto d = static_cast<long double>(time[j]) - time[i] + 1;
        noise += d * d * p(i, j);
      }
      variance[i] = detail::finite(noise);
    }
  auto sd = detail::boundary_value(p, side, detail::Side::target, false, 0., variance);
  for (std::size_t i = 0; i < n; ++i) {
    time[i] = detail::finite(time[i] * model.interval());
    sd[i] = detail::finite(std::sqrt(sd[i]) * model.interval());
  }
  return {std::move(time), std::move(sd)};
}

struct Reaction {
  Vector forward, backward, density;
  Matrix traffic, current;     // traffic includes holding, current retains positive net flow
  double crossing_probability; // expected completed transitions per lag
  double source_history;       // probability of having visited source more recently
  double rate;                 // transitions per unit physical time spent with source history
  double duration;             // mean time from last source to first target
  std::vector<std::optional<double>> conditional_time;
};

inline Reaction reaction(const Model& model, const Basins& sets) {
  using detail::Side;
  const auto n = model.size();
  const auto side = detail::labels(n, sets);
  const auto& p = model.transition();
  const auto& pi = model.population();
  auto plus = detail::committor(p, side, Side::target);
  auto minus = detail::committor(model.reverse(), side, Side::source);
  auto elapsed = detail::boundary_value(p, side, Side::target, true, 0., plus);
  Matrix traffic(n), current(n);
  Vector density(n);
  std::vector<std::optional<double>> conditional(n);
  long double outgoing = 0, history = 0, incoming = 0, occupation = 0;
  for (std::size_t i = 0; i < n; ++i) {
    if (plus[i] > 0) conditional[i] = detail::finite((elapsed[i] / plus[i]) * model.interval());
    history += pi[i] * minus[i];
    density[i] = pi[i] * minus[i] * plus[i];
    occupation += density[i];
    for (std::size_t j = 0; j < n; ++j) {
      const double v = pi[i] * minus[i] * p(i, j) * plus[j];
      traffic(i, j) = v;
      if (side[i] == Side::source) outgoing += v;
      if (side[j] == Side::target) incoming += v;
    }
  }
  if (!(outgoing > 0 && history > 0 && std::abs(outgoing - incoming) <= 1e-8L * outgoing))
    throw std::runtime_error("unresolved reaction flux");
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j)
      current(i, j) = std::max(0., traffic(i, j) - traffic(j, i));
  return {std::move(plus),
          std::move(minus),
          std::move(density),
          std::move(traffic),
          std::move(current),
          double(outgoing),
          double(history),
          detail::finite(outgoing / history / model.interval()),
          detail::finite((1 + occupation / outgoing) * model.interval()),
          std::move(conditional)};
}

struct Route {
  Group sites;
  double flux;
};
struct Routes {
  std::vector<Route> paths;
  Matrix residual;
  double extracted = 0;
};

// Greedily remove the widest source-to-target path. A nonequilibrium
// current can retain a circulating part after all such paths are removed.
inline Routes decompose(const Matrix& current, const Basins& sets, std::size_t max_routes) {
  detail::weights(current);
  const auto n = current.n;
  const auto side = detail::labels(n, sets);
  Routes out{{}, current};
  while (out.paths.size() < max_routes) {
    Vector best(n);
    Group parent(n, n);
    std::vector<bool> fixed(n, false);
    for (auto i : sets.source)
      best[i] = std::numeric_limits<double>::infinity();
    std::size_t end = n;
    for (std::size_t k = 0; k < n; ++k) {
      std::size_t u = n;
      for (std::size_t j = 0; j < n; ++j)
        if (!fixed[j] && (u == n || best[j] > best[u])) u = j;
      if (!best[u]) break;
      if (side[u] == detail::Side::target) {
        end = u;
        break;
      }
      fixed[u] = true;
      for (std::size_t j = 0; j < n; ++j)
        if (!fixed[j]) {
          const auto capacity = std::min(best[u], out.residual(u, j));
          if (capacity > best[j]) {
            best[j] = capacity;
            parent[j] = u;
          }
        }
    }
    if (end == n) break;
    const auto flux = best[end];
    Group route{end};
    for (auto i = end; parent[i] != n; i = parent[i]) {
      route.push_back(parent[i]);
      out.residual(parent[i], i) -= flux;
    }
    std::reverse(route.begin(), route.end());
    out.paths.push_back({std::move(route), flux});
    out.extracted = detail::finite(out.extracted + flux);
  }
  return out;
}

} // namespace molecular_science::kinetics
