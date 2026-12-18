#include "common.hpp"
#include <economics/commuting/attribution.hpp>

namespace {
void simultaneous(Suite& s) {
  const auto b = example();
  const auto p = unchanged(b), z = project(b);
  Target t(b);
  t.welfare = {.4, .6};
  t.jobs = {.1, -.3, .2, 0.};
  t.residents = {.2, -.3, .1};
  t.rent[1] = -.2;
  const auto f = attribute(b, p, z, t, {1e-10, 4});
  const auto r = attribute(b, z, p, t, {1e-10, 4});
  s.require("refined path converged both ways", f.converged && r.converged && f.evaluations >= 12);
  s.check("integral matches finite change", f.discrepancy, 1.e-10);
  s.check("reversal negates housing contribution", f.contributions.stock[0] + r.contributions.stock[0], 1.e-12);
  s.check("reversal negates commuting contribution", f.contributions.commute[1](2, 1) + r.contributions.commute[1](2, 1),
          1.e-12);
  s.check("unchanged routes contribute zero", f.contributions.commute[1](2, 0), 0.);
  s.require("interactions distinguish initial derivative from finite contribution",
            std::abs(f.contributions.stock[0] - gradient(Equilibrium(b, p), t).shock.stock[0] * std::log(z.stock_hat[0])) >
                1e-6);
  // Split the path at its geometric midpoint. Every individual
  // contribution must add along collinear segments.
  auto mid = z;
  for (auto* v : {&mid.productivity_hat, &mid.stock_hat, &mid.amenity_hat.a, &mid.commute_hat[0].a, &mid.commute_hat[1].a})
    for (auto& x : *v)
      x = std::sqrt(x);
  const auto left = attribute(b, p, mid, t), right = attribute(b, mid, z, t);
  s.check("productivity contribution additive along one path",
          left.contributions.productivity[1] + right.contributions.productivity[1] - f.contributions.productivity[1],
          1e-11);
  s.check("amenity contribution additive along one path",
          left.contributions.amenity(1, 0) + right.contributions.amenity(1, 0) - f.contributions.amenity(1, 0), 1e-11);
  auto close = z;
  close.commute_hat[0](1, 1) = 0;
  s.require("log path cannot change support", rejected([&] { attribute(b, z, close, t); }));
  auto also = close;
  also.productivity_hat[0] *= 1.2;
  const auto same = attribute(b, close, also, t);
  s.check("common closure supported", same.contributions.productivity[0] - same.change, 1.e-10);
  s.check("inactive pairs contribute nothing", same.contributions.commute[0](1, 1), 0.);
  s.require("a refinement comparison is required", rejected([&] { attribute(b, p, z, t, {1.e-8, 0}); }));
  auto large = z;
  large.stock_hat[0] = 2.4;
  large.productivity_hat[3] = .4;
  const auto limited = attribute(b, p, large, t, {1.e-15, 1});
  s.require("inadequate quadrature budget visible",
            !limited.converged && limited.evaluations == 12 && limited.refinement > 1.e-12);
}

void exact(Suite& s) {
  const City b{{1.}, {.13}, {.6}, {{Table::from_rows({{6700.}}), .72, .27, 3.1, .3}}};
  auto z = unchanged(b);
  z.productivity_hat[0] = 1.18;
  z.amenity_hat(0, 0) = 1.07;
  z.commute_hat[0](0, 0) = .92;
  z.stock_hat[0] = .76;
  Target t(b);
  t.welfare[0] = 1.;
  const auto p = attribute(b, unchanged(b), z, t);
  s.check("exact productivity contribution", p.contributions.productivity[0] - std::log(1.18) * (1 - .27 / 1.6), 1.e-13);
  s.check("exact housing contribution", p.contributions.stock[0] - std::log(.76) * .27 / 1.6, 1.e-13);
  s.check("exact transport contribution", p.contributions.commute[0](0, 0) - std::log(.92), 1.e-13);
  s.check("exact amenity contribution", p.contributions.amenity(0, 0) - std::log(1.07), 1.e-13);
}

void stages(Suite& s) {
  const auto b = example();
  auto z = project(b);
  auto first = z, second = unchanged(b);
  second.amenity_hat = z.amenity_hat;
  second.stock_hat = z.stock_hat;
  first.amenity_hat = unchanged(b).amenity_hat;
  first.stock_hat = unchanged(b).stock_hat;
  const Equilibrium a(b, first);
  const Equilibrium c(rebase(a), second), direct(b, z);
  const auto& ca = a.outcome();
  const auto& cb = c.outcome();
  const auto& full = direct.outcome();
  s.check("recalibration keeps persons", c.baseline().residents[1] - ca.accounts.residents[1], 1.e-12);
  s.check("recalibration keeps housing budgets", c.baseline().rent_bill[0] - ca.accounts.rent_bill[0], 1.e-12);
  s.check("stagewise wage changes compound", ca.wage_hat[2] * cb.wage_hat[2] - full.wage_hat[2], 2.e-11);
  s.check("stagewise rents compound", ca.rent_hat[0] * cb.rent_hat[0] - full.rent_hat[0], 2.e-11);
  s.check("housing stock ratios compound", ca.housing_hat[2] * cb.housing_hat[2] - full.housing_hat[2], 2.e-11);
  s.check("group gains add in logs",
          ca.groups[1].welfare.log_change + cb.groups[1].welfare.log_change - full.groups[1].welfare.log_change, 2e-11);
  s.check("same final commuters", cb.groups[1].flow(0, 2) - full.groups[1].flow(0, 2), 1e-9);
  auto undo = z;
  for (auto* v :
       {&undo.productivity_hat, &undo.stock_hat, &undo.amenity_hat.a, &undo.commute_hat[0].a, &undo.commute_hat[1].a})
    for (auto& x : *v)
      x = 1. / x;
  const Equilibrium reverse(rebase(direct), undo);
  s.check("undo restores workforce", reverse.outcome().groups[0].flow(1, 1) - b.groups[0].workers(1, 1), 1.e-9);
  s.check("closed cycle zero log gain", reverse.outcome().groups[0].welfare.log_change + full.groups[0].welfare.log_change,
          2.e-11);
}
} // namespace
int main() {
  Suite s;
  simultaneous(s);
  exact(s);
  stages(s);
  return s.done();
}
