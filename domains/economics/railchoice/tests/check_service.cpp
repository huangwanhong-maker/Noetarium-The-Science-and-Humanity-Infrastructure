#include "support.hpp"
#include <economics/railchoice/service.hpp>

namespace {
using namespace test;
void incidence(Suite& s) {
  const std::vector<Taste> points{{.1,4,0,1},{.4,40,6,3},{1,24,12,5}};
  Menu before{{25,8,30,1},{35,6,30,0}};
  Menu after = before;
  after[0].headway = 15;
  after[0].fare += 1.5;
  auto policy = compare(points,before,after,0,0);
  s.require("headway benefits vary by taste", policy.benefit[0] < 0 && policy.benefit[2] > 0);
  s.check("break-even taste", policy.benefit[1],1e-13);
  s.require("ties excluded from loss", policy.losses == Vector{1,0,0});
  s.require("demand moves towards cheaper generalized cost",
            policy.passengers[0] > policy.after[0] && policy.passengers[2] < policy.after[2]);
  s.check("incremental receipts for the indifferent type", policy.revenue[1] - policy.after[1]*1.5,1e-13);
  for (auto& route : before) route.fare += 2;
  for (auto& route : after) route.fare += 2;
  auto shifted = compare(points,before,after,0,0);
  for (std::size_t j = 0; j < points.size(); ++j) {
    s.check("common currency origin welfare", policy.benefit[j]-shifted.benefit[j],1e-13);
    s.check("common currency origin revenue", policy.revenue[j]-shifted.revenue[j],1e-13);
  }
  after = before;
  for (auto& route : after) route.fare += 2;
  auto tax = compare(points,before,after,0,0);
  for (std::size_t j = 0; j < points.size(); ++j)
    s.check("transfer with fixed ridership", tax.benefit[j] + tax.revenue[j], 1e-13);
  const Menu one{{25,8,30,1}}, duplicate{one[0],one[0]};
  auto expanded = compare(points,one,duplicate,0,0);
  for (std::size_t j = 0; j < points.size(); ++j) {
    s.check("duplicate option logit artifact", expanded.benefit[j] - std::log(2.)/points[j].scale,1e-14);
    s.check("same fare after duplication", expanded.revenue[j],1e-15);
  }
  rejects(s, "invalid route id", [&] { compare(points, one, duplicate, 1, 1); });
}

void loads(Suite& s) {
  const Menu menu{{30,10,30,0},{30,10,30,0}};
  const Mixture one(Rectangular::from_rows({{0},{0}}),{1},.1);
  const std::vector<Taste> grid{{.5,3,4,1}};
  for (double target : {.1,.4,.5,.6,.9}) {
    auto fare = fare_for_share(one,grid,menu,1,target,0,20);
    s.check("closed-form logit fare", fare.amount - 10 - 2*std::log((1-target)/target),1e-13);
    s.check("known own-price derivative", fare.slope + .5*target*(1-target),1e-13);
    s.check("target achieved", fare.share - target,1e-14);
    s.check("no unknown mixture proportions", fare.standard_error,0);
  }
  const std::vector<Taste> tastes{{.2,1,2,4},{.8,2,4,3}};
  const auto mixed = Mixture(Rectangular::from_rows({{0,impossible},{impossible,0}}),{.5,.5},.5);
  const auto amount = fare_for_share(mixed,tastes,menu,0,.3,0,20);
  s.require("positive slope uncertainty", amount.standard_error > 0 && amount.slope < 0);
  auto inverse = [&](double first_mass) {
    double low = 0, high = 20;
    for (int it = 0; it < 80; ++it) {
      const double x = (low + high) / 2;
      const double p = first_mass/(1+std::exp(.2*(x-10))) + (1-first_mass)/(1+std::exp(.8*(x-10)));
      if (p > .3) low = x;
      else high = x;
    }
    return low;
  };
  const double derivative = (inverse(.50001)-inverse(.49999)) / .00002;
  s.check("implicit fare SE",amount.standard_error - derivative*mixed.estimate({1,0}).standard_error,1e-8);
  rejects<std::domain_error>(s, "unreachable target", [&]{ fare_for_share(one,grid,menu,0,.9,10,20); });
  rejects(s, "invalid bracket", [&]{ fare_for_share(one,grid,menu,0,.9,20,10); });
  rejects(s, "wrong support", [&]{ fare_for_share(one,tastes,menu,0,.5,0,20); });
  rejects(s, "unit share", [&]{ fare_for_share(one,grid,menu,0,1,0,20); });
}
} // namespace

int main() {
  test::Suite s;
  incidence(s);
  loads(s);
  return s.done();
}
