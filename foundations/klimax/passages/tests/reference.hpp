#pragma once
#include <klimax/passages/conditioned.hpp>
#include <klimax/passages/excursions.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace klimax::passages;
using enum Region;
using calx::verification::Suite;
template <class E = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}
const Partition basins{source, interior, interior, target};
Chain sample() {
  const Table p{{.3, .4, .1, .2}, {0, .5, .2, .3}, {.2, .1, .4, .3}, {.5, 0, .25, .25}};
  const Table r{{.1, .2, .3, .4}, {.3, .4, .3, 0}, {.1, .2, 0, .7}, {.6, .2, .1, .1}};
  return {{.2, .1, .3, .4}, {p, p, r, p, r, r}};
}
double sum(const Vector& v) { return std::accumulate(v.begin(), v.end(), 0.); }

// Enumerate trajectories as base-n integers, then scan each completed
// record. No propagation of counts or conditional state probabilities.
struct Reference {
  Vector mass, count, duration, returned, pending, arrive_a, arrive_b;
  Table marginal, last, next, inside;
  std::vector<Table> flow;
  double z = 0, unresolved = 0;

  Reference(const Chain& c, const Partition& sets, Table evidence = {}) {
    const std::size_t n = sets.size(), h = c.step.size();
    if (evidence.empty()) evidence.assign(h + 1, Vector(n, 1));
    count.resize((h + 1) / 2 + 1);
    duration.resize(h + 1);
    returned = pending = arrive_a = arrive_b = duration;
    flow.assign(h, Table(n, Vector(n)));
    marginal.assign(h + 1, Vector(n));
    last = next = inside = marginal;
    std::vector<std::size_t> x(h + 1);
    std::size_t words = 1;
    for (std::size_t t = 0; t <= h; ++t)
      words *= n;
    for (std::size_t w = 0; w < words; ++w) {
      std::size_t temp = w;
      double p = 1;
      for (std::size_t t = 0; t <= h; ++t) {
        x[t] = temp % n;
        temp /= n;
        p *= evidence[t][x[t]] * (t == 0 ? c.initial[x[t]] : c.step[t - 1][x[t - 1]][x[t]]);
      }
      if (!p) continue;
      z += p;
      bool visited = false;
      std::size_t start = h + 1, total = 0;
      for (std::size_t t = 0; t <= h; ++t) {
        auto i = x[t];
        marginal[t][i] += p;
        if (sets[i] != interior) {
          if (!visited) (sets[i] == source ? arrive_a : arrive_b)[t] += p;
          visited = true;
        }
        if (sets[i] == source) {
          if (start <= h && t - start > 1) returned[t - start] += p;
          start = t;
        }
        if (sets[i] == target && start <= h) {
          ++total;
          duration[t - start] += p;
          for (auto u = start; u < t; ++u) {
            flow[u][x[u]][x[u + 1]] += p;
            if (u > start) inside[u][x[u]] += p;
          }
          start = h + 1;
        }
        if (start <= h) last[t][i] += p;
        auto u = t;
        while (u <= h && sets[x[u]] == interior)
          ++u;
        if (u <= h && sets[x[u]] == target) next[t][i] += p;
      }
      if (start < h) pending[h - start] += p;
      if (!visited) unresolved += p;
      count[total] += p;
    }
  }
};

[[maybe_unused]] void compare(Suite& s, const Vector& got, const Vector& v, double z = 1) {
  s.require("extent", got.size() == v.size());
  for (std::size_t i = 0; i < std::min(got.size(), v.size()); ++i)
    s.check("mass", got[i] - v[i] / z, 3.e-13);
}
} // namespace
