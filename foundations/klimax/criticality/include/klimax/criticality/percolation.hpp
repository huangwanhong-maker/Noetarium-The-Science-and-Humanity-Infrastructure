// Incremental site percolation on rectangular lattices. Unit steps point to the
// right and down. Lifted positions distinguish a seam crossing from a cycle.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace klimax::criticality::percolation {

enum class Boundary { open, torus };
enum class Neighbours { sides, sides_and_corners };

struct Grid {
  std::size_t rows, columns;
  Boundary boundary = Boundary::open;
  Neighbours neighbours = Neighbours::sides;

  std::size_t size() const {
    // Torus dimensions below three would require loops or parallel edges.
    if (rows == 0 || columns == 0 || rows > std::numeric_limits<std::int32_t>::max() / columns ||
        (boundary == Boundary::torus && (rows < 3 || columns < 3)) ||
        (boundary != Boundary::torus && boundary != Boundary::open) ||
        (neighbours != Neighbours::sides && neighbours != Neighbours::sides_and_corners))
      throw std::invalid_argument("invalid site lattice or unsupported dimensions");
    return rows * columns;
  }
};

struct Clusters {
  std::size_t sites = 0, components = 0, largest = 0;
  std::uint64_t links = 0, perimeter = 0; // perimeter counts exposed sides, not diagonals.
  std::uint64_t sum_squares = 0;
  std::size_t crossing_components = 0, crossing_sites = 0;
  std::uint64_t crossing_squares = 0;
  bool horizontal = false, vertical = false;
  // Independent winding directions in one component. Always false on open grids.
  bool rank_two = false;

  bool crosses() const { return horizontal || vertical; }
  std::uint64_t cycle_rank() const { return links + components - sites; }
  std::optional<double> finite_mean_mass() const {
    if (sites == crossing_sites) return {};
    return double(sum_squares - crossing_squares) / double(sites - crossing_sites);
  }
};

namespace detail {
struct Step {
  std::int64_t x = 0, y = 0;
  Step operator+(Step b) const { return {x + b.x, y + b.y}; }
  Step operator-(Step b) const { return {x - b.x, y - b.y}; }
  bool operator==(const Step&) const = default;
};

struct Winding {
  Step direction{};
  bool independent = false;
  void insert(Step v) {
    if (independent || v == Step{}) return;
    const auto g = std::gcd(v.x, v.y);
    if (v.x < 0 || (v.x == 0 && v.y < 0)) v = Step{} - v;
    v = {v.x / g, v.y / g};
    if (direction == Step{})
      direction = v;
    else if (direction != v)
      independent = true;
  }
};
} // namespace detail

class Lattice {
  using Step = detail::Step;
  struct Node {
    std::size_t parent = 0, mass = 0;
    Step relative{}; // position(site) - position(parent) in a spanning forest
    unsigned edges = 0;
    detail::Winding wind{};
    bool horizontal() const { return (edges & 3) == 3 || wind.independent || wind.direction.x != 0; }
    bool vertical() const { return (edges & 12) == 12 || wind.independent || wind.direction.y != 0; }
  };
  Grid grid_;
  std::vector<Node> nodes_;
  Clusters counts_;

  std::size_t find(std::size_t i) {
    auto& n = nodes_[i];
    if (i == n.parent) return i;
    const auto p = n.parent;
    n.parent = find(p);
    n.relative = n.relative + nodes_[p].relative;
    return n.parent;
  }

  void erase(const Node& n) {
    --counts_.components;
    const auto m = std::uint64_t(n.mass);
    counts_.sum_squares -= m * m;
    if (n.horizontal() || n.vertical()) {
      --counts_.crossing_components;
      counts_.crossing_sites -= n.mass;
      counts_.crossing_squares -= m * m;
    }
  }

  void record(const Node& n) {
    ++counts_.components;
    const auto m = std::uint64_t(n.mass);
    counts_.sum_squares += m * m;
    counts_.largest = std::max(counts_.largest, n.mass);
    // All four flags (including 'crosses') are monotone under adding sites.
    counts_.horizontal |= n.horizontal();
    counts_.vertical |= n.vertical();
    counts_.rank_two |= n.wind.independent;
    if (n.horizontal() || n.vertical()) {
      ++counts_.crossing_components;
      counts_.crossing_sites += n.mass;
      counts_.crossing_squares += m * m;
    }
  }

  void link(std::size_t i, std::size_t j, Step step) {
    ++counts_.links;
    if (step.x == 0 || step.y == 0) counts_.perimeter -= 2;
    auto a = find(i), b = find(j);
    auto displacement = nodes_[i].relative + step - nodes_[j].relative;
    if (a == b) {
      if (displacement != Step{}) {
        auto& n = nodes_[a];
        erase(n);
        n.wind.insert({displacement.x / std::int64_t(grid_.columns), displacement.y / std::int64_t(grid_.rows)});
        record(n);
      }
      return;
    }
    if (nodes_[a].mass < nodes_[b].mass) {
      std::swap(a, b);
      displacement = Step{} - displacement;
    }
    auto& root = nodes_[a];
    auto& child = nodes_[b];
    erase(root);
    erase(child);
    child.parent = a;
    child.relative = displacement;
    root.mass += child.mass;
    root.edges |= child.edges;
    root.wind.independent |= child.wind.independent;
    root.wind.insert(child.wind.direction);
    record(root);
  }

public:
  explicit Lattice(Grid grid) : grid_(grid), nodes_(grid.size()) {}
  Clusters counts() const { return counts_; }
  bool occupied(std::size_t i) const { return nodes_.at(i).mass != 0; }
  std::optional<std::size_t> label(std::size_t i) {
    if (!occupied(i)) return {};
    return find(i);
  }
  Clusters add(std::size_t i) {
    if (occupied(i)) throw std::invalid_argument("duplicate site");
    const auto w = std::int64_t(grid_.columns), h = std::int64_t(grid_.rows);
    const auto x = std::int64_t(i % grid_.columns), y = std::int64_t(i / grid_.columns);
    auto& n = nodes_[i];
    n.parent = i;
    n.mass = 1;
    if (grid_.boundary == Boundary::open)
      n.edges = (x == 0 ? 1 : 0) | (x == w - 1 ? 2 : 0) | (y == 0 ? 4 : 0) | (y == h - 1 ? 8 : 0);
    ++counts_.sites;
    counts_.perimeter += 4;
    record(n);
    for (int dy = -1; dy <= 1; ++dy)
      for (int dx = -1; dx <= 1; ++dx) {
        if ((dx == 0 && dy == 0) || (dx && dy && grid_.neighbours == Neighbours::sides)) continue;
        auto u = x + dx, v = y + dy;
        if (u < 0 || u >= w || v < 0 || v >= h) {
          if (grid_.boundary == Boundary::open) continue;
          u = (u + w) % w;
          v = (v + h) % h;
        }
        const auto j = static_cast<std::size_t>(v * w + u);
        if (nodes_[j].mass) link(i, j, {dx, dy});
      }
    return counts_;
  }
};

struct Level {
  double threshold;
  Clusters clusters;
};

// Superlevel sets include the threshold. Equal values enter at once and an
// absent site never enters. Components are counted on the whole grid.
inline std::vector<Level> sweep(Grid grid, std::span<const std::optional<double>> field) {
  if (grid.size() != field.size()) throw std::invalid_argument("field extent");
  std::vector<std::size_t> order;
  for (std::size_t i = 0; i < field.size(); ++i) {
    if (!field[i]) continue;
    if (!std::isfinite(*field[i])) throw std::invalid_argument("nonfinite field value");
    order.push_back(i);
  }
  std::sort(order.begin(), order.end(), [&](auto i, auto j) { return *field[i] > *field[j]; });
  Lattice lattice(grid);
  std::vector<Level> levels;
  for (std::size_t k = 0; k < order.size(); ++k) {
    const auto value = *field[order[k]];
    lattice.add(order[k]);
    if (k + 1 == order.size() || *field[order[k + 1]] != value) levels.push_back({value, lattice.counts()});
  }
  return levels;
}

// Microcanonical averages at fixed occupation count k can be converted to
// independent site occupation at probability p by a Bernstein polynomial.
// Work from the mode so endpoint powers and binomial coefficients never overflow.
inline std::vector<double> binomial_weights(std::size_t n, double p) {
  if (!(p >= 0 && p <= 1) || n > std::numeric_limits<std::int32_t>::max())
    throw std::invalid_argument("invalid binomial law");
  std::vector<double> weights(n + 1);
  if (p == 0 || p == 1) {
    weights[p == 0 ? 0 : n] = 1;
    return weights;
  }
  const auto mode = std::min(n, static_cast<std::size_t>(double(n + 1) * p));
  weights[mode] = 1;
  for (auto i = mode; i > 0; --i)
    weights[i - 1] = weights[i] * (double(i) / double(n + 1 - i)) * ((1 - p) / p);
  for (auto i = mode; i < n; ++i)
    weights[i + 1] = weights[i] * (double(n - i) / double(i + 1)) * (p / (1 - p));
  const long double sum = std::accumulate(weights.begin(), weights.end(), 0.L);
  for (auto& w : weights)
    w = static_cast<double>(w / sum);
  return weights;
}

struct Response {
  double value, slope;
};
inline Response convolve(std::span<const double> averages, double p) {
  if (averages.empty()) throw std::invalid_argument("missing k=0 average");
  const auto n = averages.size() - 1;
  const auto weights = binomial_weights(n, p);
  const auto lower = n ? binomial_weights(n - 1, p) : std::vector<double>{};
  long double mean = 0, slope = 0;
  for (std::size_t k = 0; k <= n; ++k) {
    if (!std::isfinite(averages[k])) throw std::invalid_argument("nonfinite percolation average");
    mean += static_cast<long double>(weights[k]) * averages[k];
    if (k) slope += static_cast<long double>(lower[k - 1]) * (static_cast<long double>(averages[k]) - averages[k - 1]);
  }
  const Response result{static_cast<double>(mean), static_cast<double>(n * slope)};
  if (!std::isfinite(result.value) || !std::isfinite(result.slope)) throw std::overflow_error("percolation response");
  return result;
}

struct Wrapping {
  std::size_t first, second; // first counts with nonzero and full winding rank
};

inline Wrapping winding_counts(Grid grid, std::span<const std::size_t> order) {
  if (grid.size() != order.size() || grid.boundary != Boundary::torus)
    throw std::invalid_argument("expected torus permutation");
  Lattice lattice(grid);
  Wrapping event{};
  for (auto site : order) {
    const auto state = lattice.add(site);
    if (!event.first && state.crosses()) event.first = state.sites;
    if (!event.second && state.rank_two) event.second = state.sites;
  }
  return event;
}

// Uniform Fisher-Yates orders. Stream::below(k) draws uniform integers in [0,k).
template <class Stream> std::vector<Wrapping> simulate(Grid grid, std::size_t repetitions, Stream& rng) {
  if (grid.boundary != Boundary::torus || repetitions == 0)
    throw std::invalid_argument("expected positive number of torus trials");
  std::vector<std::size_t> order(grid.size());
  std::iota(order.begin(), order.end(), 0);
  std::vector<Wrapping> trials;
  trials.reserve(repetitions);
  for (std::size_t r = 0; r < repetitions; ++r) {
    for (auto k = order.size(); k > 1; --k)
      std::swap(order[k - 1], order.at(rng.below(k)));
    trials.push_back(winding_counts(grid, order));
  }
  return trials;
}

struct Sectors {
  double zero, one, two;
  Response polynomial;   // Pr(rank 2) - Pr(rank 0)
  double standard_error; // computed over independent permutations
};

inline Sectors estimate(Grid grid, std::span<const Wrapping> trials, double p) {
  if (grid.boundary != Boundary::torus || trials.size() < 2)
    throw std::invalid_argument("two or more torus permutations required");
  const auto n = grid.size();
  auto tails = binomial_weights(n, p);
  const auto lower = binomial_weights(n - 1, p);
  auto cdf = tails;
  for (std::size_t k = n; k > 0; --k)
    tails[k - 1] += tails[k];
  for (std::size_t k = 1; k <= n; ++k)
    cdf[k] += cdf[k - 1];
  long double zero = 0, one = 0, two = 0, slope = 0, mean = 0, m2 = 0;
  std::size_t count = 0;
  for (auto [a, b] : trials) {
    if (!a || a > b || b > n) throw std::invalid_argument("invalid winding events");
    zero += cdf[a - 1];
    two += tails[b];
    // Compute the middle interval from the nearer tail, also for very small p.
    one += (cdf[b - 1] < tails[a]) ? cdf[b - 1] - cdf[a - 1] : tails[a] - tails[b];
    slope += lower[a - 1] + lower[b - 1];
    const auto score = tails[b] - cdf[a - 1];
    const auto delta = score - mean;
    mean += delta / ++count;
    m2 += delta * (score - mean);
  }
  const auto r0 = double(zero / count), r2 = double(two / count);
  return {std::min(1., r0),
          std::min(1., double(one / count)),
          std::min(1., r2),
          {double(mean), double(n * slope / count)},
          double(std::sqrt(m2 / count / (count - 1)))};
}

struct Root {
  double probability;
  double standard_error; // first-order delta method
  Sectors sectors;
};

inline Root solve(Grid grid, std::span<const Wrapping> trials) {
  double lo = 0, hi = 1;
  for (int step = 0; step < 54; ++step) {
    const double p = std::midpoint(lo, hi);
    const double y = estimate(grid, trials, p).polynomial.value;
    if (y == 0) {
      lo = hi = p;
      break;
    }
    if (y < 0)
      lo = p;
    else
      hi = p;
  }
  const double p = std::midpoint(lo, hi);
  const auto s = estimate(grid, trials, p);
  if (!(s.polynomial.slope > 0)) throw std::domain_error("unresolved critical polynomial slope");
  return {p, s.standard_error / s.polynomial.slope, s};
}

} // namespace klimax::criticality::percolation
