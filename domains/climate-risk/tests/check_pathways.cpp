#include <climate_risk/pathways.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace {
using namespace climate_risk;
using namespace climate_risk::pathways;
using calx::verification::Suite;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}
exposure::Impact impact(double loss, double days) { return {loss, 10 * days, 10, {days}}; }
void timing(Suite& s) {
  Scenario test;
  for (double signal : {1., 0., 1., 1., 1., 1., 2., 2.})
    test.push_back({signal, {impact(100, 5), impact(45, 2), impact(20, 1)}});
  Pathway p{{1, 1, 2, 2, 60, 4}, {2, 2, 1, 1, 100, 10}};
  const auto a = evaluate(test, p, 0, 2);
  s.require("reset persistence after interruption", a.history[3].committed == 0 && !a.history[2].committed);
  s.require("two full years construction", a.history[4].alternative == 0 && a.history[5].alternative == 1);
  s.require("sequential delivery", a.history[6].committed == 1 && a.history[7].alternative == 2);
  s.check("capital paid once", a.capital - 160, 0);
  s.check("operating costs replace one another", a.operations - 18, 0);
  s.check("cost-benefit identity", a.net_benefit() - 12, 1e-12);
  s.check("benefit cost ratio", *a.benefit_cost() - 190. / 178, 1e-12);
  s.check("service person-days", a.person_days - 300, 1e-12);
  s.require("service breaches", a.years_above_target == 5);
  auto shortened = test;
  shortened.pop_back();
  const auto b = evaluate(shortened, p, 0, 2);
  s.require("uncompleted investment", b.under_construction && b.capital == 160 && b.operations == 8);
  for (std::size_t i = 0; i < b.history.size(); ++i)
    s.require("prefix invariance",
              a.history[i].alternative == b.history[i].alternative && a.history[i].committed == b.history[i].committed);
  const auto c = evaluate(test, p, .1, 2);
  s.check("capital discounted at start of year", c.capital - 60 / std::pow(1.1, 3) - 100 / std::pow(1.1, 6), 2e-12);
  s.check("service not discounted", c.person_days - a.person_days, 0);
  s.check("cash flows at year end", c.baseline - 1000 * (1 - std::pow(1.1, -8)), 1e-11);
  s.require("undefined BCR at zero cost", !evaluate(test, {}, 0, 1).benefit_cost());
  auto bad = p;
  bad[0].consecutive = 0;
  s.require("reject absent confirmation", rejects([&] { evaluate(test, bad, 0, 2); }));
  test.back().impacts[1].people = 50;
  s.require("inconsistent group populations", rejects([&] { evaluate(test, p, 0, 2); }));
}

void regret(Suite& s) {
  // Totals are [10,40,60,70] in mild and [120,80,60,70] in severe.
  Scenario mild{{0, {impact(10, 2), impact(10, 1), impact(0, .5)}}};
  Scenario severe{{1, {impact(120, 10), impact(50, 4), impact(0, .5)}}};
  const std::array futures{mild, severe};
  const std::array plans{Pathway{}, Pathway{{1, 0, 1, 0, 30, 0}}, Pathway{{2, 0, 1, 0, 60, 0}},
                         Pathway{{2, 0, 1, 0, 70, 0}}};
  auto loose = compare(futures, plans, 0, 10, 0);
  s.require("least worst regret", loose.minimax_regret == 1);
  s.check("regret relative to other plan", loose.alternatives[1].max_regret - 30, 0);
  s.require("cross-scenario dominance", loose.alternatives[3].dominated && !loose.alternatives[2].dominated);
  s.require("most adverse scenario", loose.alternatives[0].regret_scenario == 1);
  s.require("binding service constraint", compare(futures, plans, 0, 1, 0).minimax_regret == 2);
  s.require("report infeasibility", !compare(futures, plans, 0, .2, 0).minimax_regret);
  s.require("different lengths rejected", rejects([&] { compare(std::array{mild, Scenario{}}, plans, 0, 1, 0); }));
}

void climate_link(Suite& s) {
  const exposure::Response damage({{0, 0}, {1, .5}, {2, 1}});
  const exposure::Response outage({{0, 0}, {1, 5}, {2, 20}});
  const std::array groups{exposure::Group{1e6, 100, .1, damage, outage}, exposure::Group{2e6, 500, .5, damage, outage}};
  const std::array shifts{0., .4};
  const hazards::Trend local{{.25, .18, .1}, 0, .2, .08};
  const auto warming = forcing_step({}, 3.7, local, groups, shifts, 30, .01, .02);
  const auto fixed = forcing_step({}, 0, local, groups, shifts, 30, .01, .02);
  s.check("observed before any forcing", warming[0].observed, 0);
  const auto tiny = evaluate(warming, Pathway{{1, 1e-15, 1, 0, 100, 0}}, 0, 1);
  s.require("avoid spurious initial commitment", !tiny.history.front().committed && tiny.history[1].committed == 0);
  s.require("warming raises expected damage", warming.back().impacts[0].direct_loss > fixed.back().impacts[0].direct_loss);
  s.check("asset growth only",
          fixed.back().impacts[1].direct_loss / fixed.front().impacts[1].direct_loss - std::pow(1.01, 29), 1e-12);
  s.check("population growth only",
          fixed.back().impacts[0].person_days / fixed.front().impacts[0].person_days - std::pow(1.02, 29), 1e-12);
  const auto p = evaluate(warming, Pathway{{1, .5, 2, 3, 3e5, 1e4}}, .03, 2);
  s.require("triggered adaptation saves service",
            p.person_days < p.baseline_person_days && p.history.back().alternative == 1);
  s.require("explicit unadapted case required", rejects([&] { forcing_step({}, 1, local, groups, std::array{1.}, 10); }));
}
} // namespace
int main() {
  Suite s;
  timing(s);
  regret(s);
  climate_link(s);
  return s.done();
}
