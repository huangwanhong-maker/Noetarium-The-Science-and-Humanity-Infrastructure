#include "passage_checks.hpp"

namespace {
void enumerate(Suite& s) {
  // A mixed origin, a return edge, a parallel arc, two exits, imperfect
  // survival and immediate success. Enumerate all first-hitting walks.
  Passage p{{.35, .45, .2, 0},
            {2, 3},
            {{0, 1, .5, .5},
             {1, 0, .3, .7},
             {1, 3, .25, 2},
             {0, 2, .3, .4},
             {0, 1, .12, 1.2},
             {3, 0, 1, 1},
             {1, 1, .3, 1.8},
             {1, 2, 0, 7}},
            6};
  std::array<double, 8> feature{2, 1, -2, 3, 1, 7, 0, 4};
  for (auto steps : {0u, 1u, 4u, 6u, 9u})
    for (double beta : {0., .35, 1.6}) {
      p.deadline = steps;
      auto result = passage(p, beta, feature).value();
      std::vector<double> origins(4), visits(4), destinations(4), used(feature.size()), times(steps + 1);
      std::vector<std::size_t> path;
      double z = 0, c = 0, r = 0, cc = 0, rr = 0, cr = 0;
      for (std::size_t start = 0; start < 4; ++start) {
        auto walk = [&](auto&& self, std::size_t i, double probability, double cost, double reward) -> void {
          if (i >= 2) {
            const double q = probability * std::exp(-beta * cost);
            z += q;
            c += q * cost;
            r += q * reward;
            cc += q * cost * cost;
            rr += q * reward * reward;
            cr += q * cost * reward;
            times[path.size()] += q;
            origins[start] += q;
            visits[start] += q;
            destinations[i] += q;
            for (auto k : path) {
              used[k] += q;
              visits[p.moves[k].to] += q;
            }
            return;
          }
          if (path.size() == steps) return;
          for (std::size_t k = 0; k < p.moves.size(); ++k) {
            auto e = p.moves[k];
            if (e.from != i) continue;
            path.push_back(k);
            self(self, e.to, probability * e.probability, cost + e.cost, reward + feature[k]);
            path.pop_back();
          }
        };
        walk(walk, start, p.start[start], 0, 0);
      }
      near(s, "log normalizer", result.log_mass, std::log(z));
      near(s, "rolling normalizer", log_arrival(p, beta), std::log(z));
      near(s, "path cost", result.cost, c / z);
      near(s, "path reward", result.reward, r / z);
      near(s, "cost variance", result.cost_variance, cc / z - c * c / (z * z));
      near(s, "reward variance", result.reward_variance, rr / z - r * r / (z * z));
      near(s, "joint covariance", result.covariance, cr / z - c * r / (z * z));
      near(s, "length from traversals", result.steps, std::accumulate(used.begin(), used.end(), 0.) / z);
      auto same = [&](std::string_view what, const auto& actual, const auto& raw) {
        s.require("output length", actual.size() == raw.size());
        for (std::size_t j = 0; j < raw.size(); ++j)
          near(s, what, actual.at(j), raw[j] / z);
      };
      same("starts", result.origins, origins);
      same("destinations", result.destinations, destinations);
      same("visits", result.visits, visits);
      same("edge traversals", result.traversals, used);
      same("first arrivals", result.first_hit, times);
    }
}

void responses(Suite& s) {
  auto p = loop();
  double beta = .8, d = 1e-5;
  std::array<double, 3> reward = {-1, 1, 0};
  auto a = passage(p, beta - d, reward).value(), b = passage(p, beta, reward).value(),
       c = passage(p, beta + d, reward).value();
  near(s, "score identity", (a.log_mass - c.log_mass) / (2 * d), b.cost, 1e-8);
  near(s, "curvature", (a.cost - c.cost) / (2 * d), b.cost_variance, 1e-8);
  near(s, "response", (a.reward - c.reward) / (2 * d), b.covariance, 1e-8);
  near(s, "target outgoing arcs unused", b.traversals[2], 0);
  near(s, "target visited once", b.visits[1], 1);
  p.moves[1].cost = 2000;
  auto tiny = passage(p, 1).value();
  s.require("underflow handled in log space", tiny.log_mass < -1999 && std::isfinite(tiny.cost));
  near(s, "rare route moments", tiny.cost - 2000, tiny.steps - 1, 1e-8);
  Passage equal{{1, 0}, {1}, {{0, 1, .3, 1e10}, {0, 1, .7, 1e10 + 1}}, 1};
  near(s, "low variance on large baseline", passage(equal, 0)->cost_variance, .21, 2e-7);
}

void grid(Suite& s) {
  ResistanceGrid g{2, 2, 2, {1, 2, 3, 4}, false};
  auto a = movement(g, {1, 0, 0, 0}, {3}, 2);
  near(s, "two monotone routes", std::exp(log_arrival(a, 0)), .5);
  near(s, "metric costs", passage(a, 0)->cost, 10);
  auto b = movement(g, {1, 0, 0, 0}, {3}, 2, true);
  near(s, "conductance kernel", std::exp(log_arrival(b, 0)),
       (2. / 3.5) * (1. / 3.) / (1. / 3. + 1. / 1.5) + (1.5 / 3.5) * (1. / 3.5) / (.5 + 1. / 3.5));
  g.resistance[1] = g.resistance[2] = infinity;
  s.require("no route", !passage(movement(g, {1, 0, 0, 0}, {3}, 20), .1));
  g.eight = true;
  near(s, "diagonal option", passage(movement(g, {1, 0, 0, 0}, {3}, 1), 0)->cost, 5 * std::numbers::sqrt2);
  reject(s, "blocked origin", [&] { movement(g, {0, 1, 0, 0}, {3}, 1); });
  reject(s, "blocked target", [&] { movement(g, {1, 0, 0, 0}, {2}, 1); });
  g.cell = 0;
  reject(s, "zero edge lengths", [&] { movement(g, {1, 0, 0, 0}, {3}, 1); });
  g.nx = std::numeric_limits<std::size_t>::max();
  reject(s, "size overflow", [&] { movement(g, {1, 0, 0, 0}, {3}, 1); });
}

void errors(Suite& s) {
  auto p = loop();
  for (double b : {invalid, -1., infinity})
    reject(s, "penalty", [&] { log_arrival(p, b); });
  reject(s, "reward length", [&] { passage(p, 0, std::array{1.}); });
  reject(s, "reward nonfinite", [&] { passage(p, 0, std::array{1., invalid, 1.}); });
  for (double v : {invalid, -.3, 1.5, 0., .5})
    reject(s, "bad origin", [&] {
      auto z = p;
      z.start[0] = v;
      passage(z, 0);
    });
  reject(s, "row mass", [&] {
    auto z = p;
    z.moves[0].probability += .01;
    passage(z, 1);
  });
  reject(s, "cost", [&] {
    auto z = p;
    z.moves[0].cost = -1;
    passage(z, 1);
  });
  reject(s, "unknown arc endpoint", [&] {
    auto z = p;
    z.moves[0].to = 2;
    passage(z, 1);
  });
  reject(s, "duplicate target", [&] {
    auto z = p;
    z.targets.push_back(1);
    passage(z, 1);
  });
  reject<std::overflow_error>(s, "penalty overflow", [&] { passage(p, std::numeric_limits<double>::max()); });
  reject<std::length_error>(s, "excess time", [&] {
    auto z = p;
    z.deadline = 1'000'001;
    passage(z, 1);
  });
}
} // namespace
int main() {
  Suite s;
  enumerate(s);
  responses(s);
  grid(s);
  errors(s);
  return s.done();
}
