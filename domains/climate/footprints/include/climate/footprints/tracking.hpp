// Connected spatial patches, linked in time by weighted overlap. The
// directed graph retains all splits and mergers within each event.
#pragma once
#include "monthly.hpp"
#include <map>
#include <numeric>

namespace climate::footprints {
using Edge = std::pair<std::size_t, std::size_t>;
inline constexpr std::size_t none = std::numeric_limits<std::size_t>::max();

class Network {
  std::vector<double> weights_;
  std::vector<std::vector<std::size_t>> neighbors_;
  long double total_ = 0;

public:
  explicit Network(std::vector<double> weights, std::vector<Edge> edges = {})
      : weights_(std::move(weights)), neighbors_(weights_.size()) {
    if (weights_.empty()) throw std::invalid_argument("footprints: empty network");
    for (double w : weights_) {
      if (!(std::isfinite(w) && w > 0)) throw std::invalid_argument("footprints: invalid site weight");
      total_ += w;
    }
    detail::finite(double(total_));
    for (auto [a, b] : edges) {
      if (a >= size() || b >= size() || a == b) throw std::invalid_argument("footprints: invalid edge");
      neighbors_[a].push_back(b);
      neighbors_[b].push_back(a);
    }
    for (auto& row : neighbors_) {
      std::sort(row.begin(), row.end());
      if (std::adjacent_find(row.begin(), row.end()) != row.end())
        throw std::invalid_argument("footprints: duplicate undirected edge");
    }
  }
  std::size_t size() const { return weights_.size(); }
  long double total() const { return total_; }
  double weight(std::size_t j) const { return weights_.at(j); }
  std::span<const std::size_t> neighbors(std::size_t j) const { return neighbors_.at(j); }
};

struct Linking {
  double minimum_patch = 0; // same units as network weights
  double minimum_shared = 0;
  double fraction = 0; // shared weight divided by the smaller patch's weight
};

struct Extent {
  double active = 0, uncertain = 0;         // unfiltered weight in definite and unresolved cells
  double largest = 0, possible_largest = 0; // extremes over all completions of uncertain cells
  double kept = 0;                          // definite weight after patch filtering
};

struct Patch {
  std::size_t time = 0, event = none;
  std::vector<std::size_t> sites;
  double weight = 0, heat = 0, deficit = 0; // totals weighted by site mass
  std::size_t parents = 0, children = 0;
  bool touches_unknown = false;
};

struct Link {
  std::size_t from, to;
  double shared, fraction;
};

struct Event {
  std::size_t first = none, last = 0, peak_time = none;
  double peak = 0, volume = 0, union_weight = 0; // peak simultaneous, weight-months, distinct site mass
  double heat = 0, deficit = 0;                  // weighted sums over space and time
  std::size_t splits = 0, mergers = 0;
  bool left_edge = false, right_edge = false, touches_unknown = false;
  std::vector<std::size_t> patches, sites;
};

struct Catalogue {
  std::vector<Extent> extents;
  std::vector<Patch> patches;
  std::vector<Link> links;
  std::vector<Event> events;
  std::vector<std::size_t> labels; // patch ID per input cell, or none
};

namespace detail {
inline void components(const Network& g, std::span<const Signal> data, std::size_t t, double minimum, bool possible,
                       Catalogue& out) {
  const auto n = g.size(), offset = t * n;
  const auto row = data.subspan(offset, n);
  auto& stats = out.extents[t];
  std::vector<bool> seen(n);
  for (std::size_t i = 0; i < n; ++i) {
    const auto state = row[i].state();
    seen[i] = state == State::no || (!possible && state == State::unknown);
  }
  for (std::size_t i = 0; i < n; ++i) {
    if (seen[i]) continue;
    seen[i] = true;
    Patch p;
    p.time = t;
    p.sites.push_back(i);
    long double weight = 0, heat = 0, deficit = 0;
    for (std::size_t j = 0; j < p.sites.size(); ++j) {
      const auto k = p.sites[j];
      const long double w = g.weight(k);
      weight += w;
      if (!possible) {
        heat += w * row[k].heat;
        deficit += w * row[k].deficit;
        if ((t && data[offset - n + k].state() == State::unknown) ||
            (offset + n < data.size() && data[offset + n + k].state() == State::unknown))
          p.touches_unknown = true;
      }
      for (const auto v : g.neighbors(k)) {
        if (row[v].state() == State::unknown) p.touches_unknown = true;
        if (!seen[v]) {
          p.sites.push_back(v);
          seen[v] = true;
        }
      }
    }
    p.weight = finite(double(weight));
    if (possible) {
      stats.possible_largest = std::max(stats.possible_largest, p.weight);
      continue;
    }
    stats.largest = std::max(stats.largest, p.weight);
    if (p.weight < minimum) continue;
    p.heat = finite(double(heat));
    p.deficit = finite(double(deficit));
    stats.kept = finite(stats.kept + p.weight);
    for (auto k : p.sites)
      out.labels[offset + k] = out.patches.size();
    out.patches.push_back(std::move(p));
  }
}

inline void link(const Network& g, Catalogue& out, std::size_t t, Linking rule) {
  const auto n = g.size();
  std::map<Edge, long double> overlap;
  for (std::size_t i = 0; i < n; ++i) {
    const auto a = out.labels[(t - 1) * n + i], b = out.labels[t * n + i];
    if (a != none && b != none) overlap[{a, b}] += g.weight(i);
  }
  for (auto [pair, area] : overlap) {
    auto [i, j] = pair;
    Patch& a = out.patches[i];
    Patch& b = out.patches[j];
    const double shared = double(area);
    const double fraction = std::min(1., shared / std::min(a.weight, b.weight));
    if (shared < rule.minimum_shared || fraction < rule.fraction) continue;
    out.links.push_back({i, j, shared, fraction});
    ++a.children;
    ++b.parents;
  }
}

// Weak components avoid a forced assignment at a split or merger.
inline void events(const Network& g, Catalogue& out) {
  std::vector<std::size_t> root(out.patches.size()), labels(out.patches.size(), none);
  std::iota(root.begin(), root.end(), 0);
  auto find = [&](std::size_t i) {
    while (root[i] != i) {
      root[i] = root[root[i]];
      i = root[i];
    }
    return i;
  };
  for (auto link : out.links) {
    auto a = find(link.from), b = find(link.to);
    root[std::max(a, b)] = std::min(a, b);
  }
  for (std::size_t i = 0; i < out.patches.size(); ++i) {
    auto& id = labels[find(i)];
    if (id == none) {
      id = out.events.size();
      out.events.emplace_back();
    }
    out.patches[i].event = id;
    out.events[id].patches.push_back(i);
  }

  for (auto& e : out.events) {
    long double volume = 0, heat = 0, deficit = 0, now = 0, peak = 0;
    for (auto i : e.patches) {
      const auto& p = out.patches[i];
      if (e.last != p.time) now = 0;
      e.first = std::min(e.first, p.time);
      e.last = p.time;
      now += p.weight;
      if (now > peak) {
        peak = now;
        e.peak_time = p.time;
      }
      volume += p.weight;
      heat += p.heat;
      deficit += p.deficit;
      if (p.parents > 1) ++e.mergers;
      if (p.children > 1) ++e.splits;
      e.touches_unknown |= p.touches_unknown;
      e.sites.insert(e.sites.end(), p.sites.begin(), p.sites.end());
    }
    e.left_edge = e.first == 0;
    e.right_edge = e.last + 1 == out.extents.size();
    e.volume = finite(double(volume));
    e.peak = finite(double(peak));
    e.heat = finite(double(heat));
    e.deficit = finite(double(deficit));
    std::sort(e.sites.begin(), e.sites.end());
    e.sites.erase(std::unique(e.sites.begin(), e.sites.end()), e.sites.end());
    long double weight = 0;
    for (auto i : e.sites)
      weight += g.weight(i);
    e.union_weight = finite(double(weight));
  }
}
} // namespace detail

// Pass consecutive months with no gaps. Times index this span from zero.
inline Catalogue track(const Network& g, std::span<const Signal> data, Linking rule = {}) {
  const auto n = g.size();
  if (data.empty() || data.size() % n) throw std::invalid_argument("footprints: expected complete network slices");
  if (!(rule.fraction >= 0 && rule.fraction <= 1 && std::isfinite(rule.minimum_patch) && rule.minimum_patch >= 0 &&
        std::isfinite(rule.minimum_shared) && rule.minimum_shared >= 0))
    throw std::invalid_argument("footprints: invalid patch or overlap threshold");
  Catalogue out;
  out.labels.resize(data.size(), none);
  out.extents.resize(data.size() / n);
  for (std::size_t t = 0; t < out.extents.size(); ++t) {
    long double active = 0, unknown = 0;
    for (std::size_t i = 0; i < n; ++i) {
      const auto x = data[t * n + i];
      detail::validate(x);
      if (x.state() == State::yes) active += g.weight(i);
      if (x.state() == State::unknown) unknown += g.weight(i);
    }
    auto& row = out.extents[t];
    row.active = double(active);
    row.uncertain = double(unknown);
    detail::components(g, data, t, rule.minimum_patch, false, out);
    row.possible_largest = row.largest;
    if (unknown > 0) detail::components(g, data, t, 0, true, out);
    if (t) detail::link(g, out, t, rule);
  }
  detail::events(g, out);
  return out;
}

inline Catalogue track(const Network& g, const Signals& x, int first, int last, Linking rule = {}) {
  if (g.size() != x.sites()) throw std::invalid_argument("footprints: panel and network must match");
  return track(g, x.years(first, last), rule);
}
} // namespace climate::footprints
