#include "common.hpp"

#include <array>
#include <random>
#include <set>

namespace {
void integrals(Suite& s) {
  const auto m = Metric::sunlight();
  const Profile moving(m, {{0, 3, {{.5, 0., 1.}, {1., 0., 0.}}}, {3, 8, {{.5, 0., 0.}, {1., 1., 1.}}}});
  s.check("intersect spatial bands and clock windows", moving.integrate(0, 8) - 5.5, 1.e-14);
  s.check("reverse spatial ordering only", moving.reversed().integrate(0, 8) - 1., 1.e-14);
  s.check("late traversal fully within second window", moving.integrate(4, 4) - 2., 1.e-14);
  const auto a = Profile::steady(m, {{.3, .2, .2}, {1., 1., 1.}});
  s.check("fractional transition", a.integrate(-225, 7) - 5.32, 1.e-13);
  s.check("stationary exposure reversal", a.reversed().integrate(0, 7) - a.integrate(0, 7), 1.e-13);
  const auto tiny = Profile::steady(m, {{1.e-22, 1., 1.}, {1., 0., 0.}});
  s.check("collapsed reversal breakpoint", tiny.reversed().integrate(0, 20), 1.e-18);
  const Profile flux(Metric::shortwave(), {{100, 160, {{1., 300., 600.}}}});
  s.check("joules per square metre", flux.integrate(120, 10) - 4250., 1.e-10);
  const auto base = Metric::excess({urban::thermal::Field::air, 30.});
  const Profile temp(base, {{-3, 7, {{1., 28., 36.}}}});
  s.check("positive part across fractional crossing", temp.integrate(-3, 10) - 22.5, 1.e-14);
  s.check("traverse below reference", temp.integrate(-3, 2), 0.);
  s.check("reverse ramp", Profile(base, {{0, 10, {{1., 36., 28.}}}}).integrate(0, 10) - 22.5, 1.e-14);
  s.check("time translation invariance",
          Profile(base, {{1780794000, 1780794010, {{1., 28., 36.}}}}).integrate(1780794000, 10) - 22.5, 1.e-14);
  s.require("typed quantities preserved",
            temp.metric().field == urban::thermal::Field::air && temp.metric().quantity == Quantity::degree_seconds);
}

void clocks(Suite& s) {
  // At the same junction a later and already hotter arrival has the
  // best continuation. A static earliest-arrival dominance test fails.
  const Profile clock(Metric::sunlight(), {{0, 5, {{1., 1., 1.}}}, {5, 10, {{1., 0., 0.}}}});
  const Network changing(4, {arc(0, 1, 1, {0.}), arc(0, 2, 3, {.25}), arc(2, 1, 2, {0.}), {1, 3, 4, {clock}}});
  const auto f = changing.frontier({0, {3}, 0, 10});
  s.require("later junction arrival retained", f.walks.size() == 2 && f.walks[0].elapsed == 5 && f.walks[1].elapsed == 9);
  s.require("detour reconstructs physical link IDs", f.walks[1].links == Ids{1, 2, 3});
  s.check("faster route gets full exposure", f.walks[0].exposure[0] - 4., 1.e-14);
  s.check("cool detour", select(f).score - .75, 1.e-14);
  s.require("one second less budget changes available paths", changing.frontier({0, {3}, 0, 8}).walks.size() == 1);
  s.check("departure matters", select(changing.frontier({0, {3}, 5, 5})).score, 0.);
  const Network rest(3, {arc(0, 1, 1, {0.}), arc(1, 1, 2, {.125}), {1, 2, 3, {clock}}});
  const auto waiting = rest.frontier({0, {2}, 0, 10});
  s.require("explicit waiting is charged", waiting.walks.size() == 3 && waiting.walks.back().links == Ids{0, 1, 1, 2});
  s.check("time spent in refuge counted", select(waiting).score - .5, 1.e-14);
  const auto zero = rest.frontier({0, {0}, 0, 0});
  s.require("origin at service has empty walk",
            zero.walks.size() == 1 && zero.walks[0].elapsed == 0 && zero.walks[0].links.empty());
  const auto too_short = rest.frontier({0, {2}, 0, 3});
  s.require("reverse time lower bound prunes unreachable service", too_short.walks.empty() && too_short.generated == 0);
  s.require("no reverse travel without link", rest.frontier({2, {0}, 0, 10}).walks.empty());
  const auto ends = rest.frontier({0, {1, 2}, 0, 10});
  s.require("first service truncates search", ends.walks.size() == 1 && ends.walks[0].destination == 1);
}

void risk(Suite& s) {
  // The middle path is Pareto optimal yet can never minimize time times
  // a nonnegative price plus exposure. A deadline still makes it useful.
  const Network unsupported(
      2, {arc(0, 1, 5, {1.}), arc(0, 1, 7, {4. / 7.}), arc(0, 1, 9, {0.}), arc(0, 1, 8, {.75}), arc(0, 1, 9, {0.})});
  const auto f = unsupported.frontier({0, {1}, 100, 10});
  s.require("nonconvex frontier and duplicate merging", f.walks.size() == 3 && f.walks[1].links == Ids{1});
  s.check("unsupported point needed at deadline", select(unsupported.frontier({0, {1}, 100, 7})).score - 4., 1.e-14);
  s.require("high time price selects fast walk", select(f, {{}, 0., false, 1.5}).index == 0);
  const Network alternatives(2, {arc(0, 1, 10, {.2, .9}), arc(0, 1, 10, {.8, .3}), arc(0, 1, 11, {6. / 11., 6. / 11.})});
  const auto choices = alternatives.frontier({0, {1}, 0, 11});
  const auto worst = select(choices);
  s.require("ex ante compromise", choices.walks[worst.index].links == Ids{2});
  s.require("ex post minima", worst.clairvoyant == Values{2., 3.});
  s.check("minimax exposure", worst.score - 6., 1.e-14);
  s.check("minimax regret", select(choices, {{}, 0., true}).score - 4., 1.e-14);
  const auto mean = select(choices, {{9., 1.}, 1.});
  s.require("weights change route", choices.walks[mean.index].links == Ids{0});
  s.check("weighted expectation", mean.score - 2.7, 1.e-14);
  s.check("fractional upper tail", select(choices, {{9., 1.}, .2}).score - 5.5, 1.e-14);
  s.check("tail in regrets", select(choices, {{9., 1.}, .2, true}).score - 3., 1.e-14);
  s.check("scaled probabilities equivalent", select(choices, {{.9, .1}, .2}).score - 5.5, 1.e-14);
  s.require("missing scenario probability refused", refused([&] { select(choices, {{1.}, .5}); }));
  s.require("zero weight refused", refused([&] { select(choices, {{0., 1.}, .5}); }));
  s.require("invalid tail refused", refused([&] { select(choices, {{}, 1.1}); }));
}

void exhaustive(Suite& s) {
  // Independent whole-second enumerator. Dyadic rates avoid ambiguity
  // from floating-point ties. Include loops and parallel links.
  using Cost = std::array<int, 3>;
  struct Arc {
    int i, j, t;
    Cost first, last;
  };
  std::mt19937 engine(982653);
  for (int run = 0; run < 60; ++run) {
    const bool dynamic = run % 2;
    std::vector<Arc> graph;
    std::vector<Link> edges;
    for (int i = 0; i < 4; ++i)
      for (int d = 0; d < 3; ++d) {
        const int j = d ? int(engine() % 4) : (i + 1) % 4;
        Arc a{i, j, int(engine() % 3 + 1), {}, {}};
        Link e{std::size_t(i), std::size_t(j), a.t, {}};
        for (int k = 0; k < 2; ++k) {
          a.first[k] = engine() % 9;
          a.last[k] = dynamic ? engine() % 9 : a.first[k];
          const auto x = a.first[k] * .125, y = a.last[k] * .125;
          if (dynamic)
            e.profiles.push_back(Profile(Metric::sunlight(), {{0, 4, {{1., x, x}}}, {4, 8, {{1., y, y}}}}));
          else
            e.profiles.push_back(sun(x));
        }
        graph.push_back(a);
        edges.push_back(e);
      }
    std::set<Cost> all;
    const auto visit = [&](auto&& self, int v, Cost c) -> void {
      if (v == 3) {
        all.insert(c);
        return;
      }
      for (auto a : graph)
        if (a.i == v && c[2] + a.t <= 8) {
          auto next = c;
          for (int step = 0; step < a.t; ++step) {
            auto& rate = next[2] < 4 ? a.first : a.last;
            next[0] += rate[0];
            next[1] += rate[1];
            ++next[2];
          }
          self(self, a.j, next);
        }
    };
    visit(visit, 0, {});
    std::set<Cost> expected, actual;
    for (auto c : all) {
      bool efficient = true;
      for (auto d : all)
        if (c != d && d[0] <= c[0] && d[1] <= c[1] && d[2] <= c[2]) efficient = false;
      if (efficient) expected.insert(c);
    }
    const Network network(4, edges);
    const auto f = network.frontier({0, {3}, 0, 8});
    for (const auto& w : f.walks)
      actual.insert({int(w.exposure[0] * 8), int(w.exposure[1] * 8), int(w.elapsed)});
    s.require(dynamic ? "time-varying enumeration" : "static enumeration",
              actual == expected && actual.size() == f.walks.size());
  }
}

void errors(Suite& s) {
  const auto m = Metric::sunlight();
  const auto heat = Profile::constant(Metric::excess({urban::thermal::Field::radiant_sphere, 30.}), 35.);
  const Profile limited(m, {{2, 5, {{1., 1., 0.}}}});
  const Network graph(2, {{0, 1, 2, {limited}}});
  s.require("nonfinite exposure refused", refused([] { sun(NAN); }));
  s.require("transmission above one refused", refused([] { sun(1.01); }));
  s.require("negative irradiance refused", refused([] { Profile::constant(Metric::shortwave(), -1.); }));
  s.require("unknown temperature refused",
            refused([] { Profile::constant(Metric::excess({urban::thermal::Field::air}), 28.); }));
  s.require("incomplete spatial support refused", refused([&] { Profile::steady(m, {{.8, 1., 1.}}); }));
  s.require("time gap refused", refused([&] { Profile(m, {{0, 3, {{1., 1., 1.}}}, {4, 9, {{1., 0., 0.}}}}); }));
  s.require("overlapping windows refused", refused([&] { Profile(m, {{0, 3, {{1., 1., 1.}}}, {2, 9, {{1., 0., 0.}}}}); }));
  s.require("unresolved times refused", refused([&] { limited.integrate(2, std::numeric_limits<Second>::max()); }));
  s.require("negative duration refused", refused([&] { limited.integrate(2, -1); }));
  s.require("missing profile support refused", refused([&] { limited.integrate(0, 4); }));
  s.require("outside planning horizon refused", refused([&] { graph.frontier({0, {1}, 2, 4}); }));
  s.require("unknown destination refused", refused([&] { graph.frontier({0, {2}, 2, 2}); }));
  s.require("no destinations refused", refused([&] { graph.frontier({0, {}, 2, 2}); }));
  s.require("exhausted search raises", refused([&] { graph.frontier({0, {1}, 2, 2}, {1}); }));
  s.require("closed link duration refused", refused([&] { Network n(2, {arc(0, 1, 0, {1.})}); }));
  s.require("invalid endpoint refused", refused([&] { Network n(2, {arc(0, 2, 3, {1.})}); }));
  s.require("unequal scenario count refused",
            refused([&] { Network n(2, {arc(0, 1, 1, {1.}), arc(1, 0, 1, {1., .5})}); }));
  s.require("field mixing refused", refused([&] { Network n(2, {{0, 1, 2, {limited, heat}}}); }));
  s.require("temperature receiver mismatch refused", refused([&] {
              Network n(2, {{0, 1, 2, {heat, Profile::constant(Metric::excess({urban::thermal::Field::air, 30.}), 35.)}}});
            }));
  s.require("empty result cannot be selected", refused([&] { select(graph.frontier({0, {1}, 2, 1})); }));
}
} // namespace
int main() {
  Suite s;
  integrals(s);
  clocks(s);
  risk(s);
  exhaustive(s);
  errors(s);
  return s.done();
}
