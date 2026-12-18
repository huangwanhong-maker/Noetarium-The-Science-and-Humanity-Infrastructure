#include "common.hpp"
#include <geography/terrain/transport.hpp>
#include <numeric>
#include <iostream>
#include <iomanip>

namespace {
using namespace cases;
void example(Suite& s) {
  Routing flow(Connection(Surface({1, 4, 2, 1}, {0, 3, 2, 0}), {0, 3}), {Method::multiple, 1});
  Field source{0, 8, 0, 0}, value{2, 0, 0, 6};
  Mask both{1, 0, 0, 1};
  auto r = transport(flow, source);
  s.require("two basins", r.through == Field{6, 8, 2, 2});
  s.require("mass exits", r.exported == Field{6, 0, 0, 2});
  auto q = first_hit(flow, both, value);
  s.check("all reach a target", q[1].probability - 1, 0);
  s.check("already arrived", q[3].conditional->distance, 0);
  s.check("mean of two path lengths", q[1].conditional->distance - 2.5, 1e-15);
  s.check("variance of length", q[1].conditional->distance_variance - .75, 1e-15);
  s.check("target mean", q[1].conditional->target - 3, 1e-15);
  s.check("target variance", q[1].conditional->target_variance - 3, 1e-15);
  s.check("length and target covariance", q[1].conditional->covariance - 1.5, 1e-15);
  Field half(4, std::log(2) / 2);
  auto observed = transport(flow, source, both, half);
  s.check("loss along first links", observed.lost[1] - 4., 1e-15);
  s.check("loss on second link", observed.lost[2] - .5, 1e-15);
  s.check("near branch survival", observed.intercepted[0] - 3, 1e-15);
  s.check("far branch survival", observed.intercepted[3] - .5, 1e-15);
  s.require("stops have priority over external outlets", observed.exported == Field(4));
  auto selected = first_hit(flow, both, value, half);
  s.check("probability of surviving to a target", selected[1].probability - 3.5 / 8., 1.e-15);
  s.check("length conditional on survival", selected[1].conditional->distance - 16. / 7, 1.e-15);
  s.check("target conditional on survival", selected[1].conditional->target - 18. / 7, 1.e-15);
  auto far = first_hit(flow, Mask{0, 0, 0, 1}, value);
  s.check("probability of reaching far outlet", far[1].probability - .25, 1.e-15);
  s.require("undefined conditional moment at failure", !far[0].conditional);
  s.check("conditioned distance", far[1].conditional->distance - 4, 1e-15);
  auto early = transport(flow, source, Mask{0, 0, 1, 1});
  s.require("supply intercepted once", early.intercepted == Field{0, 0, 2, 0} && early.exported[0] == 6.);
  auto grad = sensitivity(flow, source, value, both);
  s.check("reward at sinks", grad.objective - 24, 1e-14);
  s.check("reverse marginal equals expected target", grad.supply[1] - 3, 1e-15);
  s.check("power derivative", -6 * std::log(3.) - grad.exponent, 1e-14);
  // Downstream signs: raising the left outlet pushes water right.
  s.check("height adjoint of left outlet", grad.level[0] - 2., 1.e-14);
  s.check("height adjoint of right neighbour", grad.level[2] + 6., 1.e-14);
  s.check("height shift invariant", std::accumulate(grad.level.begin(), grad.level.end(), 0.), 1.e-14);
  s.check("loss derivative at zero", grad.decay[1] + 48, 1.e-14);
  s.check("small decay uses expm1", transport(flow, source, {}, Field(4, 1.e-22)).lost[1] - 1.6e-21, 1.e-35);
}

struct Bench {
  Field z{14, 11, 10, 8, 6, 12, 11.3, 9.6, 8.4, 4, 11.1, 8.5, 7.4, 6.6, 5, 10.1, 7.1, 5.7, 4.2, 2, 9, 8.1, 7.2, 3.2, 1};
  double exponent = 1.3;
  Field supply, decay, reward;
  Mask stop = Mask(25);
  Bench() {
    for (Cell i = 0; i < 25; ++i) {
      supply.push_back(.8 + i * .02);
      decay.push_back(.1 + .01 * (i % 4));
      reward.push_back(std::sin(i * .71));
    }
    stop[13] = stop[21] = 1;
  }
  Routing routing() const {
    return Routing(Connection(Surface({5, 5, 1.25, .75, Neighbours::sides_and_corners}, z), {9, 24}),
                   {Method::multiple, exponent});
  }
  double value() const {
    auto r = transport(routing(), supply, stop, decay);
    return std::inner_product(reward.begin(), reward.end(), r.through.begin(), 0.);
  }
};

void oracle() {
  Bench test;
  auto routing = test.routing();
  auto x = transport(routing, test.supply, test.stop, test.decay);
  auto a = sensitivity(routing, test.supply, test.reward, test.stop, test.decay);
  std::cout << std::setprecision(17);
  auto write = [](const Field& field) {
    for (auto z : field)
      std::cout << z << ' ';
    std::cout << '\n';
  };
  for (const auto* f : {&x.through, &x.intercepted, &x.exported, &x.lost, &a.supply, &a.decay, &a.level})
    write(*f);
  write({a.objective, a.exponent});
  for (auto h : first_hit(routing, test.stop, test.z, test.decay)) {
    auto v = h.conditional.value_or(Arrival{});
    write({h.probability, v.distance, v.distance_variance, v.target, v.target_variance, v.covariance});
  }
}
void gradients(Suite& s) {
  Bench t;
  auto flow = t.routing();
  for (Cell i : flow.order()) {
    s.require("no conditioning or flat adjustment in this check", flow.level(i) == t.z[i] && flow.flat_rank(i) == 0);
  }
  auto a = sensitivity(flow, t.supply, t.reward, t.stop, t.decay);
  auto numeric = [&](double& x) {
    double center = x, h = 2e-5;
    x = center + h;
    double plus = t.value();
    x = center - h;
    double minus = t.value();
    x = center;
    return (plus - minus) / (2 * h);
  };
  for (Cell i = 0; i < t.z.size(); ++i) {
    s.check("supply perturbation", numeric(t.supply[i]) - a.supply[i], 1.e-9);
    s.check("distance loss perturbation", numeric(t.decay[i]) - a.decay[i], 1.e-8);
    s.check("conditioned level perturbation", numeric(t.z[i]) - a.level[i], 2.e-8);
  }
  s.check("exponent perturbation", numeric(t.exponent) - a.exponent, 1.e-8);
  s.check("reverse accumulation", std::inner_product(a.supply.begin(), a.supply.end(), t.supply.begin(), 0.) - a.objective,
          1.e-12);
}

void invalid(Suite& s) {
  Routing flow(Connection(Surface({1, 3}, {1, 2, NAN}, {}, {1, 1, 0}), {0}));
  Field ok{1, 2, 0};
  s.require("no derivative claimed for angular or steepest elevations", sensitivity(flow, ok, ok).level.empty());
  reject(s, "missing field", [&] { transport(flow, {}); });
  reject(s, "negative supply", [&] { transport(flow, Field{1, -2, 0}); });
  reject(s, "unmapped supply", [&] { transport(flow, Field{0, 0, 2}); });
  reject(s, "invalid stops", [&] { transport(flow, ok, {1, 2, 0}); });
  reject(s, "short stop mask", [&] { transport(flow, ok, {1, 1}); });
  reject(s, "stop over missing cell", [&] { transport(flow, ok, {0, 0, 1}); });
  reject(s, "wrong loss", [&] { transport(flow, ok, {}, Field{-1, 1, 0}); });
  reject(s, "invalid reward", [&] { sensitivity(flow, ok, Field{NAN, 0, 0}); });
  reject(s, "invalid attribute", [&] { first_hit(flow, {}, Field(2)); });
  reject(s, "overflow in accumulation", [&] { transport(flow, Field{1.e308, 1.e308, 0}); });
  auto missing = first_hit(flow, {}, ok);
  s.require("empty target list", !missing[0].conditional && !missing[1].conditional && !missing[2].conditional);
}
} // namespace
int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--reference") {
    oracle();
    return 0;
  }
  calx::verification::Suite s;
  example(s);
  gradients(s);
  invalid(s);
  return s.done();
}
