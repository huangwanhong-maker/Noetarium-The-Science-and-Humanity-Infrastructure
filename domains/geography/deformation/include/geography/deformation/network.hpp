// A single spatial contrast measured by a network of unwrapped pairs.
// Values can represent any one length unit. Covariance must use its square.
#pragma once

#include <geography/deformation/adjustment.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::deformation {

struct Pair {
  std::size_t from, to;
  double change; // state[to] - state[from]
};

namespace detail {
inline void pairs(std::size_t n, std::span<const Pair> edges) {
  size(n);
  size(edges.size());
  for (const auto& e : edges) {
    if (e.from >= n || e.to >= n || e.from == e.to) throw std::invalid_argument("deformation: invalid acquisition pair");
    finite(e.change);
  }
}
} // namespace detail

// Add shared acquisition noise B K B^T to independent pair noise.
// A constant acquisition error cancels. Differencing the *same* date in
// two pairs gives positive or negative correlation according to orientation.
inline Matrix pair_covariance(std::span<const Pair> edges, std::span<const double> pair_sd, const Matrix& epoch) {
  detail::pairs(epoch.n, edges);
  detail::semidefinite(epoch, epoch.n);
  if (pair_sd.size() != edges.size()) throw std::invalid_argument("deformation: one uncertainty per pair");
  auto c = independent(pair_sd);
  for (std::size_t i = 0; i < edges.size(); i++)
    for (std::size_t j = 0; j <= i; j++) {
      const auto& a = edges[i];
      const auto& b = edges[j];
      const double cov = (epoch(a.to, b.to) - epoch(a.to, b.from)) - (epoch(a.from, b.to) - epoch(a.from, b.from));
      c(i, j) = c(j, i) = detail::checked(c(i, j) + cov);
    }
  return c;
}

struct Patch {
  std::vector<std::size_t> indices; // finite inputs retained in the same order
  Vector relative;
  Matrix covariance;
};

// Spatial reference within a single interferogram. Positive reference
// weights define fixed support; if any required site is missing, discard
// the pair instead of changing datum. Missing non-reference cells are omitted.
inline std::optional<Patch> reference_patch(std::span<const double> cells, std::span<const double> weights,
                                            const Matrix& errors) {
  const auto n = cells.size();
  if (weights.size() != n) throw std::invalid_argument("deformation: one reference weight per cell");
  detail::semidefinite(errors, n);
  Patch out;
  bool complete = true;
  long double mass = 0;
  for (std::size_t i = 0; i < n; i++) {
    if (detail::finite(weights[i]) < 0 || std::isinf(cells[i]))
      throw std::invalid_argument("deformation: negative reference weight or infinite cell");
    if (std::isnan(cells[i]))
      complete = complete && weights[i] == 0;
    else
      out.indices.push_back(i);
    mass += weights[i];
  }
  if (!(mass > 0 && std::isfinite(mass))) throw std::invalid_argument("deformation: empty reference patch");
  if (!complete) return std::nullopt;
  std::vector<long double> cw(n);
  long double mean = 0, variance = 0;
  for (const auto i : out.indices) {
    mean += weights[i] / mass * cells[i];
    for (const auto j : out.indices)
      cw[i] += weights[j] / mass * errors(i, j);
    variance += weights[i] / mass * cw[i];
  }
  const auto m = out.indices.size();
  out.covariance = Matrix(m);
  for (std::size_t a = 0; a < m; a++) {
    const auto i = out.indices[a];
    out.relative.push_back(detail::checked(static_cast<double>(cells[i] - mean)));
    for (std::size_t b = 0; b <= a; b++) {
      const auto j = out.indices[b];
      const double cov = detail::checked(static_cast<double>(errors(i, j) - cw[i] - cw[j] + variance));
      out.covariance(a, b) = out.covariance(b, a) = a == b ? std::max(0., cov) : cov;
    }
  }
  return out;
}

struct Cycle {
  std::vector<std::pair<std::size_t, int>> edges; // chord first, then signed tree path
  double closure, sd;
};

struct Innovation {
  double difference; // observed minus prediction conditional on all other pairs
  double sd;
  double standardized;
};

class Network {
  std::vector<Pair> pairs_;
  std::vector<std::size_t> datum_;
  std::vector<bool> supported_, bridge_;
  Vector state_, whitened_;
  Matrix covariance_;
  Design map_;
  std::vector<Cycle> cycles_;

  // Add one fundamental cycle for each chord. Mark every edge on a
  // cycle. The remaining tree edges disconnect their endpoints on removal.
  void close(std::size_t chord, const std::vector<std::size_t>& parent, const std::vector<std::size_t>& tree_edge,
             const std::vector<std::size_t>& depth, const Matrix& l) {
    const auto& e = pairs_[chord];
    Cycle c{{{chord, 1}}, 0, 0};
    auto i = e.from, j = e.to;
    auto up = [&](std::size_t& v, int sign) {
      auto k = tree_edge[v];
      c.edges.emplace_back(k, pairs_[k].from == v ? sign : -sign);
      v = parent[v];
    };
    // Chord from i to j, then j to their common ancestor, then down to i.
    while (i != j) {
      if (depth[i] > depth[j])
        up(i, -1);
      else
        up(j, 1);
    }
    Vector weights(l.n);
    for (const auto& [k, s] : c.edges) {
      bridge_[k] = false;
      c.closure += s * pairs_[k].change;
      for (std::size_t a = 0; a <= k; a++)
        weights[a] += s * l(k, a);
    }
    c.sd = detail::norm(weights);
    detail::checked(c.closure);
    if (!(c.sd > 0)) throw std::range_error("deformation: unresolved closure uncertainty");
    cycles_.push_back(std::move(c));
  }

public:
  Network(std::size_t n, std::span<const Pair> edges, const Matrix& errors, std::size_t reference = 0) {
    detail::pairs(n, edges);
    if (reference >= n) throw std::invalid_argument("deformation: reference out of range");
    pairs_.assign(edges.begin(), edges.end());
    const auto m = pairs_.size();
    std::vector<std::vector<std::size_t>> adj(n);
    for (std::size_t k = 0; k < m; k++) {
      adj[edges[k].from].push_back(k);
      adj[edges[k].to].push_back(k);
    }
    // Build a spanning forest, with the requested datum first. Other
    // components use their smallest index. Isolated dates stay explicit.
    std::vector<std::size_t> parent(n), depth(n), tree_edge(n), column(n, n), queue;
    std::vector<bool> tree(m);
    datum_.assign(n, n);
    supported_.resize(n);
    auto visit = [&](std::size_t root) {
      if (datum_[root] != n) return;
      datum_[root] = root;
      queue.clear();
      queue.push_back(root);
      for (std::size_t a = 0; a < queue.size(); a++) {
        const auto i = queue[a];
        supported_[i] = !adj[i].empty();
        for (auto k : adj[i]) {
          const auto& e = edges[k];
          const auto j = e.to == i ? e.from : e.to;
          if (datum_[j] != n) continue;
          datum_[j] = root;
          tree[k] = true;
          parent[j] = i;
          depth[j] = depth[i] + 1;
          tree_edge[j] = k;
          queue.push_back(j);
        }
      }
    };
    visit(reference);
    std::size_t r = 0;
    for (std::size_t i = 0; i < n; i++) {
      visit(i);
      if (i != datum_[i]) column[i] = r++;
    }
    Design b(m, r);
    Vector y(m);
    for (std::size_t k = 0; k < m; k++) {
      const auto& e = edges[k];
      if (column[e.from] != n) b(k, column[e.from]) = -1.;
      if (column[e.to] != n) b(k, column[e.to]) = 1.;
      y[k] = e.change;
    }
    const detail::Adjustment fit(std::move(b), std::move(y), errors);
    const auto beta = fit.solution();
    const auto sigma = fit.covariance();
    state_.resize(n);
    covariance_ = Matrix(n);
    for (std::size_t i = 0; i < n; i++)
      if (column[i] != n) {
        state_[i] = beta[column[i]];
        for (std::size_t j = 0; j < n; j++)
          if (column[j] != n) covariance_(i, j) = sigma(column[i], column[j]);
      }
    const auto residual = fit.residual();
    whitened_.assign(residual.begin(), residual.end());
    map_ = fit.residual_map();
    bridge_.assign(m, true);
    for (std::size_t k = 0; k < m; k++)
      if (!tree[k]) close(k, parent, tree_edge, depth, fit.lower());
  }

  std::size_t epochs() const { return state_.size(); }
  std::size_t pairs() const { return pairs_.size(); }
  std::size_t components() const { return epochs() - (pairs() - cycles_.size()); }
  std::size_t degrees_of_freedom() const { return whitened_.size(); }
  double chi_square() const { return detail::square(whitened_); }
  std::size_t datum(std::size_t i) const { return datum_.at(i); }
  bool supported(std::size_t i) const { return supported_.at(i); }
  const Vector& displacements() const { return state_; }
  const Matrix& covariance() const { return covariance_; }
  const std::vector<Cycle>& cycles() const { return cycles_; }
  const Design& closure_map() const { return map_; }
  const Vector& whitened_closures() const { return whitened_; }

  std::optional<Estimate> difference(std::size_t from, std::size_t to) const {
    if (datum(from) != datum(to) || !supported(from) || !supported(to)) return {};
    if (from == to) return Estimate{0., 0.};
    const double variance =
        (covariance_(to, to) - covariance_(from, to)) + (covariance_(from, from) - covariance_(to, from));
    if (!(variance > 0)) throw std::range_error("deformation: unresolved displacement variance");
    return Estimate{detail::checked(state_[to] - state_[from]), std::sqrt(detail::checked(variance))};
  }

  std::optional<Innovation> innovation(std::size_t k) const {
    if (bridge_.at(k)) return {};
    // P = D^T D is the residual precision. Profiling an additive shift
    // of observation k gives a residual (Py)_k/P_kk with SD 1/sqrt(P_kk).
    double norm = 0, z = 0;
    for (std::size_t i = 0; i < map_.rows; i++)
      norm = std::hypot(norm, map_(i, k));
    if (!(norm > 0)) throw std::range_error("deformation: unresolved innovation variance");
    for (std::size_t i = 0; i < map_.rows; i++)
      z += (map_(i, k) / norm) * whitened_[i];
    return Innovation{detail::checked(z / norm), detail::checked(1 / norm), detail::checked(z)};
  }
};

} // namespace geography::deformation
