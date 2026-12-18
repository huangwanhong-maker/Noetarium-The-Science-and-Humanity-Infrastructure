#pragma once

#include <oceanography/reef_heat/stress.hpp>
#include <utility>

namespace oceanography::reef_heat {

namespace detail {
using Wide = std::int64_t;

struct Arc {
  std::size_t from, to;
  Wide cap;
};

// A variable is an integer daily heat contribution. Prefix differences
// encode arbitrary overlapping reports, including ones with repeated dates.
struct Feasible {
  std::vector<Range> amounts;
  std::vector<Arc> edges;
  int gate;
  std::size_t remaining;

  void limit(std::size_t i, std::size_t j, Wide low, Wide high) {
    edges.push_back({i, j, high});
    edges.push_back({j, i, -low});
  }
  // Difference constraints on prefix sums. Integer edge weights give
  // integer labels. An update on pass n witnesses a negative cycle.
  std::optional<std::vector<int>> relaxation() const {
    const std::size_t n = amounts.size() + 1;
    std::vector<Wide> label(n);
    for (std::size_t it = 0; it < n; ++it) {
      bool changed = false;
      for (auto e : edges) {
        const Wide t = label[e.from] + e.cap;
        if (t < label[e.to]) {
          label[e.to] = t;
          changed = true;
        }
      }
      if (!changed) {
        std::vector<int> x(amounts.size());
        for (std::size_t i = 0; i < x.size(); ++i)
          x[i] = static_cast<int>(label[i + 1] - label[i]);
        return x;
      }
    }
    return std::nullopt;
  }

  std::optional<std::vector<int>> solve() {
    if (!remaining) throw std::runtime_error("thermal gap search budget exhausted");
    --remaining;
    auto candidate = relaxation();
    if (!candidate) return std::nullopt;
    for (std::size_t i = 0; i < amounts.size(); ++i) {
      int x = (*candidate)[i];
      if (x == 0 || x >= gate) continue;
      // Convex relaxation has used a forbidden subthreshold contribution.
      // Every true witness must lie on one of these two branches.
      const auto old = edges.size();
      limit(i, i + 1, 0, 0);
      auto zero = solve();
      if (zero) return zero;
      edges.resize(old);
      limit(i, i + 1, gate, amounts[i].high);
      auto hot = solve();
      edges.resize(old);
      return hot;
    }
    return candidate;
  }
};
} // namespace detail

// Empty means that no daily trajectory can attain all rounded reports.
// Failure to finish a branch search raises an exception instead.
inline std::optional<std::vector<int>> reconcile(std::span<const Range> temperatures, int reference,
                                                 std::span<const Report> reports, Rule rule = {},
                                                 std::size_t nodes = 65536) {
  rule.validate();
  detail::temperature({reference, reference});
  detail::length(temperatures.size());
  detail::validate(reports, temperatures.size(), rule);
  if (!nodes) throw std::invalid_argument("zero search budget");
  detail::Feasible f{{}, {}, rule.trigger, nodes};
  // Compress the time axis to positions of uncertain heat increments.
  std::vector<detail::Wide> fixed(temperatures.size() + 1);
  std::vector<std::size_t> count(temperatures.size() + 1);
  for (std::size_t i = 0; i < temperatures.size(); ++i) {
    const auto& t = temperatures[i];
    detail::temperature(t);
    const int low = detail::contribution(t.low, reference, rule.trigger),
              high = detail::contribution(t.high, reference, rule.trigger);
    fixed[i + 1] = fixed[i];
    if (low == high)
      fixed[i + 1] += low;
    else {
      const auto j = f.amounts.size();
      if (j >= 512) throw std::length_error("too many uncertain heat contributions");
      f.amounts.push_back({low, high});
      f.limit(j, j + 1, low, high);
    }
    count[i + 1] = f.amounts.size();
  }
  for (auto r : reports) {
    auto start = r.end - rule.days;
    const auto total = fixed[r.end] - fixed[start];
    // Rounding to the nearest hundredth of a week on a daily centidegree
    // lattice permits exactly seven integer totals per displayed value.
    const auto low = 7 * r.published.low - 3 - total, high = 7 * r.published.high + 3 - total;
    if (count[start] == count[r.end]) {
      if (low > 0 || high < 0) return std::nullopt;
    } else
      f.limit(count[start], count[r.end], low, high);
  }
  auto solution = f.solve();
  if (!solution) return std::nullopt;
  std::vector<int> result(temperatures.size());
  for (std::size_t i = 0; i < result.size(); ++i) {
    const int x = count[i] == count[i + 1] ? static_cast<int>(fixed[i + 1] - fixed[i]) : (*solution)[count[i]];
    result[i] = x ? reference + x : temperatures[i].low;
    if (!temperatures[i].contains(result[i]) || detail::contribution(result[i], reference, rule.trigger) != x)
      throw std::logic_error("invalid thermal witness");
  }
  return result;
}

struct Recovery {
  Range envelope;
  std::vector<int> cold, warm;
};

// Smallest and largest possible temperature on one day. Values between
// them need not all be feasible. Witnesses can differ between queries.
inline std::optional<Recovery> recover(std::span<const Range> temperatures, int reference, std::span<const Report> reports,
                                       std::size_t index, Rule rule = {}, std::size_t nodes = 65536) {
  if (index >= temperatures.size()) throw std::invalid_argument("day outside record");
  auto witness = reconcile(temperatures, reference, reports, rule, nodes);
  if (!witness) return std::nullopt;
  const auto initial = temperatures[index];
  std::vector<Range> trial(temperatures.begin(), temperatures.end());
  auto extreme = [&](bool upper) {
    auto best = *witness;
    int a = upper ? best[index] : initial.low, b = upper ? initial.high : best[index];
    while (a < b) {
      const int middle = a + (b - a + static_cast<int>(upper)) / 2;
      trial[index] = upper ? Range{middle, initial.high} : Range{initial.low, middle};
      auto v = reconcile(trial, reference, reports, rule, nodes);
      if (v) {
        best = std::move(*v);
        if (upper)
          a = best[index];
        else
          b = best[index];
      } else if (upper)
        b = middle - 1;
      else
        a = middle + 1;
    }
    return best;
  };
  auto cold = extreme(false), warm = extreme(true);
  return Recovery{{cold[index], warm[index]}, std::move(cold), std::move(warm)};
}
} // namespace oceanography::reef_heat
