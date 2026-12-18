#include "common.hpp"

#include <urban/heat_routes/access.hpp>

namespace {
void population(Suite& s) {
  const Network graph(
      5, {arc(0, 3, 10, {.1, .9}), arc(0, 3, 10, {.8, .2}), arc(0, 3, 12, {.5, .5}), arc(1, 3, 8, {.25, .5})});
  const std::vector<Cohort> people{{0, 100., {0, {3}, 0, 12}, 6.}, {0, 60., {0, {3}, 0, 12}, 3.},
                                   {1, 30., {1, {3}, 0, 8}, 3.},   {1, 10., {2, {3}, 0, 60}, 5.},
                                   {1, 30., {3, {3}, 0, 0}, 0.},   {2, 4., {1, {3}, 0, 7}, 10.}};
  const auto r = assess(graph, people);
  s.check("all requests", r.all.people - 234., 0.);
  s.check("exclude disconnected or too late", r.all.in_time - 220., 0.);
  s.check("equality at cap is covered", r.all.fixed_route - 130., 0.);
  s.check("distinguish perfect information", r.all.adaptive - 190., 0.);
  s.check("group 0 share", r.groups.at(0).coverage() - .625, 0.);
  s.check("group 1 keeps disconnected people", r.groups.at(1).coverage() - 3. / 7, 0.);
  s.check("least group includes too late", r.least_coverage, 0.);
  s.require("unreachable has no walk", !r.trips[3].minimax && !r.trips[5].fastest);
  s.require("true zero exposure has a walk", r.trips[4].fastest && r.trips[4].fastest->links.empty());
  s.require("least exposure among time ties", r.trips[1].fastest->links == Ids{1});
  s.require("robust route", r.trips[1].minimax->links == Ids{2});
  s.check("scenario first optimum", r.trips[1].adaptive_peak - 2., 1.e-14);
  s.check("fixed person exposure", r.all.minimax_person_exposure - (160 * 6 + 30 * 4), 0.);
  s.check("fastest person exposure", r.all.fastest_person_exposure - (160 * 8 + 30 * 4), 0.);
  s.check("time cost of robustness", r.all.minimax_person_seconds - r.all.fastest_person_seconds - 320., 0.);
}
void equity(Suite& s) {
  const Network graph(4, {arc(0, 3, 10, {0.}), arc(1, 3, 10, {1.}), arc(2, 3, 10, {1.})});
  const std::vector<Cohort> people{
      {0, 50., {0, {3}, 0, 10}, 1.}, {0, 100., {1, {3}, 0, 10}, 1.}, {1, 20., {2, {3}, 0, 10}, 1.}};
  const std::vector<Project> projects{{5, {1}, 0.}, {5, {2}, 0.}, {5, {1, 2}, .2}};
  const auto equity = invest(graph, people, projects, 5);
  const auto total = invest(graph, people, projects, 5, Priority::total_coverage);
  const auto mean = invest(graph, people, projects, 5, Priority::exposure);
  s.require("protect least served", equity.chosen == Ids{1} && equity.cost == 5 && equity.evaluated == 4);
  s.require("most people covered", total.chosen == Ids{0} && total.access.all.fixed_route == 150.);
  s.check("equity raises coverage floor", equity.access.least_coverage - total.access.least_coverage - 1. / 3, 0.);
  // Exposure objective favors a full treatment on the largest route
  // (200 remaining vs 240 on both partially treated).
  s.require("exposure can align with total", mean.chosen == Ids{0});
  auto mixed = projects;
  mixed[2].transmission = .125;
  const auto compromise = invest(graph, people, mixed, 5, Priority::exposure);
  s.require("minimum exposure need not improve count served",
            compromise.chosen == Ids{2} && compromise.access.all.fixed_route == 50.);
  s.check("total exposure after partial treatment", compromise.access.all.minimax_person_exposure - 150., 0.);
  const auto both = invest(graph, people, projects, 10);
  s.require("budget permits both", both.chosen == Ids{0, 1} && both.evaluated == 7 && both.access.least_coverage == 1.);
  const auto none = invest(graph, people, projects, 4);
  s.require("empty portfolio always considered", none.evaluated == 1 && none.chosen.empty() && none.cost == 0);
  const auto expensive = std::numeric_limits<std::uint64_t>::max();
  const auto extreme = invest(graph, people, std::vector<Project>{{expensive, {1}, 0.}, {1, {2}, 0.}}, expensive);
  s.require("cost addition cannot wrap", extreme.chosen == Ids{1} && extreme.evaluated == 3);
}
void interaction(Suite& s) {
  const Network graph(3, {arc(0, 2, 8, {.5}), arc(0, 1, 5, {1.}), arc(1, 2, 5, {1.})});
  const std::vector<Cohort> people{{4, 5., {0, {2}, 0, 10}, 2.}};
  const std::vector<Project> projects{{1, {1}, .125}, {1, {2}, .125}, {2, {0}, .5}};
  const auto one = invest(graph, people, projects, 1), two = invest(graph, people, projects, 2);
  s.require("individual projects have no effect", one.chosen.empty() && one.access.all.fixed_route == 0.);
  s.require("complementary pair changes walk", two.chosen == Ids{0, 1} && two.access.trips[0].minimax->links == Ids{1, 2});
  s.require("counts each subset once", two.evaluated == 5);
  const auto same = invest(graph, people, std::vector<Project>{{2, {0}, .5}, {1, {0}, .5}}, 3);
  s.require("overlap uses minimum transmission and cost breaks ties", same.chosen == Ids{1} && same.cost == 1);
  s.check("no compounded attenuation", same.access.all.minimax_person_exposure - 10., 0.);
  const auto rate = Metric::shortwave();
  const Network flux(2, {{0, 1, 10, {Profile::constant(rate, 600.)}}});
  const auto energy =
      invest(flux, std::vector<Cohort>{{1, 4., {0, {1}, 0, 10}, 1800.}}, std::vector<Project>{{2, {0}, .25}}, 2);
  s.check("shortwave assessment", energy.access.all.minimax_person_exposure - 6000., 0.);
}
void subsets(Suite& s) {
  // Independent bitset enumeration on two non-substitutable links.
  const Network graph(3, {arc(0, 2, 8, {1.}), arc(1, 2, 4, {1.})});
  const std::vector<Cohort> people{{1, 10., {0, {2}, 0, 8}, 0.}, {2, 3., {1, {2}, 0, 4}, 0.}};
  const std::vector<Project> projects{{5, {0}, .25}, {4, {1}, .5}, {8, {0, 1}, .125},
                                      {1, {0}, .75}, {9, {1}, 0.}, {12, {0}, 0.}};
  for (unsigned budget = 0; budget < 42; ++budget) {
    double optimal = INFINITY;
    std::size_t count = 0;
    for (unsigned subset = 0; subset < 64; ++subset) {
      double a = 1., b = 1.;
      unsigned cost = 0;
      for (unsigned k = 0; k < 6; ++k)
        if (subset & (1u << k)) {
          const auto& p = projects[k];
          for (auto link : p.links) {
            if (link)
              b = std::min(b, p.transmission);
            else
              a = std::min(a, p.transmission);
          }
          cost += p.cost;
        }
      if (cost > budget) continue;
      ++count;
      optimal = std::min(optimal, 80 * a + 12 * b);
    }
    const auto result = invest(graph, people, projects, budget, Priority::exposure);
    s.require("affordable subsets", result.evaluated == count && result.cost <= budget);
    s.check("bitset reference optimum", result.access.all.minimax_person_exposure - optimal, 0.);
  }
}
void errors(Suite& s) {
  const Network graph(2, {arc(0, 1, 2, {1.})});
  const Network heat(2, {{0, 1, 2, {Profile::constant(Metric::excess({urban::thermal::Field::air, 30.}), 35.)}}});
  const std::vector<Cohort> people{{2, 5., {0, {1}, 0, 10}, 5.}};
  const std::vector<Project> projects{{1, {0}, .5}};
  s.check("temperature accepted in assessment", assess(heat, people).all.minimax_person_exposure - 50., 0.);
  s.require("empty population", refused([&] { assess(graph, {}); }));
  s.require("invalid weight", refused([&] { assess(graph, std::vector<Cohort>{{2, 0., {0, {1}, 0, 10}, 1.}}); }));
  s.require("invalid cap", refused([&] { assess(graph, std::vector<Cohort>{{2, 5., {0, {1}, 0, 10}, NAN}}); }));
  s.require("wrong multiplier count", refused([&] { assess(graph, people, {}, Values{1., .5}); }));
  s.require("invalid multiplier", refused([&] { assess(graph, people, {}, Values{1.2}); }));
  s.require("cannot scale celsius", refused([&] { assess(heat, people, {}, Values{.5}); }));
  s.require("temperature project", refused([&] { invest(heat, people, projects, 1); }));
  s.require("unknown link", refused([&] { invest(graph, people, std::vector<Project>{{1, {1}, .5}}, 1); }));
  s.require("invalid transmission", refused([&] { invest(graph, people, std::vector<Project>{{1, {0}, -1.}}, 1); }));
  s.require("portfolio exhaustion", refused([&] { invest(graph, people, projects, 1, Priority::least_served, 1); }));
  s.require("propagate route exhaustion",
            refused([&] { invest(graph, people, projects, 1, Priority::least_served, 2, {1}); }));
}
} // namespace
int main() {
  Suite s;
  population(s);
  equity(s);
  interaction(s);
  subsets(s);
  errors(s);
  return s.done();
}
