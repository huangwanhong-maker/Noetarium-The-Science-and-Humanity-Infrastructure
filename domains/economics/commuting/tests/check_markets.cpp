#include "common.hpp"

#include <random>

namespace {
void singleton(Suite& s) {
  City b{{13.}, {.6}, {.25}, {{Table::from_rows({{400.}}), 2., .4, 3., 1.}}};
  auto z = unchanged(b);
  z.productivity_hat[0] = 1.3;
  z.stock_hat[0] = 1.1;
  z.amenity_hat(0, 0) = .8;
  z.commute_hat[0](0, 0) = .96;
  const Equilibrium city(b, z);
  const auto& y = city.outcome();
  const auto expected = std::pow(1.3 / 1.1, .8);
  s.check("single-market rent", y.rent_hat[0] - expected, 1e-13);
  s.check("all productivity gains reach wages", y.wage_hat[0] - 1.3, 1e-13);
  s.check("housing supplied", y.housing_hat[0] - 1.1 * std::pow(expected, .25), 1e-13);
  s.check("labour efficiency", y.accounts.labour[0] - 800., 1e-12);
  s.check("money spent on housing", y.accounts.rent_bill[0] - .4 * 1.3 * 13 * 800., 1e-11);
  const auto& w = y.groups[0].welfare;
  s.check("real gain", w.log_change - std::log(1.3 * .8 * .96 / std::pow(expected, .4)), 1e-13);
  s.check("no substitution at one pair", w.log_change - *w.fixed_pairs, 1e-13);
}

void audit(Suite& s, const Equilibrium& eq) {
  const auto& b = eq.city();
  const auto& y = eq.outcome();
  const auto& c = eq.baseline();
  const auto& z = eq.scenario();
  double residual = 0, clearing = 0, mass = 0, entropy = 0, identity = 0;
  for (std::size_t j = 0; j < b.workplaces(); ++j) {
    const auto price = z.productivity_hat[j] * std::pow(c.labour[j] / y.accounts.labour[j], b.inverse_demand[j]);
    residual = std::max(residual, std::abs(price - y.wage_hat[j]));
  }
  for (std::size_t i = 0; i < b.homes(); ++i) {
    const auto demand = y.accounts.rent_bill[i] / c.rent_bill[i] / y.rent_hat[i];
    clearing = std::max(clearing, std::abs(demand - y.housing_hat[i]));
  }
  for (std::size_t g = 0; g < b.groups.size(); ++g) {
    const auto& w = y.groups[g].welfare;
    mass = std::max(mass, std::abs(c.population[g] - y.accounts.population[g]));
    entropy = std::min({entropy, w.job_penalty, w.home_penalty, w.fixed_pairs ? w.log_change - *w.fixed_pairs : 0.});
    identity = std::max(identity, std::abs(w.identity_error()));
  }
  s.check("labour demand at equilibrium", residual, 3e-11);
  s.check("rental market clearing", clearing, 4e-11);
  s.check("group masses conserved", mass, 5e-12);
  s.check("welfare exceeds fixed-pair change, penalties nonnegative", entropy, 2e-13);
  s.check("welfare identity", identity, 1e-13);
}

void reference(Suite& s) {
  const auto b = example();
  auto z = project(b);
  z.commute_hat[0](1, 1) = 0;
  const Equilibrium eq(b, z), gradual(b, z, {1.e-12, 60, 9});
  const auto& y = eq.outcome();
  const auto& a = eq.baseline();
  s.check("effective labour vs head counts", a.labour[1] - 77.42, 1.e-12);
  s.check("housing budgets by group and workplace", a.rent_bill[0] - 42.97025, 1.e-12);
  s.require("fixed-pair option absent only for affected group",
            !y.groups[0].welfare.fixed_pairs && y.groups[1].welfare.fixed_pairs);
  s.require("closure and structural zeros respected", y.groups[0].flow(1, 1) == 0 && y.groups[0].flow(0, 3) == 0 &&
                                                          y.groups[1].home_share[1] == 0 &&
                                                          y.groups[1].job_share(1, 1) == 0);
  // Independent levels solution, see reference.py.
  const Vector wage{1.0552219020443494, 1.1004109586528192, 1.0296020389164244, .947079942140761};
  const Vector rent{.9410132552406912, 1.1800310648765835, 1.010882108028705};
  const Vector flow{47.40549475972826,
                    10.699530206461034,
                    8.593321648871152,
                    0.,
                    28.897048077321884,
                    0.,
                    7.979194656294741,
                    19.42258170785111,
                    5.084058436706528,
                    0.,
                    26.4960275687278,
                    7.422742938037472,
                    7.288156353685976,
                    33.4791432181688,
                    15.349925484273044,
                    15.303131665768907,
                    0.,
                    0.,
                    0.,
                    0.,
                    8.479716649034437,
                    19.77498366888792,
                    16.615550909366476,
                    3.709392050814447};
  for (std::size_t j = 0; j < 4; ++j)
    s.check("workplace wage vs SciPy", y.wage_hat[j] - wage[j], 2e-11);
  for (std::size_t i = 0; i < 3; ++i)
    s.check("rent vs SciPy", y.rent_hat[i] - rent[i], 2e-11);
  double err = 0, path = 0;
  for (std::size_t p = 0; p < 24; ++p) {
    const double v = y.groups[p / 12].flow.a[p % 12];
    err = std::max(err, std::abs(v - flow[p]));
    path = std::max(path, std::abs(v - gradual.outcome().groups[p / 12].flow.a[p % 12]));
  }
  s.check("all group flows vs independent levels equations", err, 1e-9);
  s.check("direct solve vs continuation through closure", path, 1e-9);
  s.check("first group utility vs SciPy", y.groups[0].welfare.log_change + .020231544956306056, 1e-11);
  s.check("second group utility vs SciPy", y.groups[1].welfare.log_change - .08012520865552301, 1e-11);
  audit(s, eq);
}

void properties(Suite& s) {
  const auto b = example();
  const auto z = project(b);
  const Equilibrium baseline(b, unchanged(b)), eq(b, z);
  const auto& y = eq.outcome();
  double error = 0;
  for (std::size_t g = 0; g < 2; ++g)
    for (std::size_t p = 0; p < 12; ++p)
      error = std::max(error, std::abs(baseline.outcome().groups[g].flow.a[p] - b.groups[g].workers.a[p]));
  s.check("benchmark replication", error, 1e-12);
  s.require("benchmark clears without any Newton steps", baseline.outcome().iterations == 0);
  auto scaled = b;
  for (auto& group : scaled.groups)
    for (auto& c : group.workers.a)
      c *= 11.;
  for (auto& wage : scaled.wage)
    wage *= .001;
  const Equilibrium same(scaled, z);
  s.check("currency scale and common population factor cancel",
          same.outcome().groups[0].welfare.log_change - y.groups[0].welfare.log_change, 1e-13);
  s.check("worker units retained", same.outcome().accounts.jobs[0] - 11. * y.accounts.jobs[0], 1e-10);
  auto shifted = z;
  for (double& a : shifted.amenity_hat.a)
    a *= 1.5;
  const Equilibrium amenity(b, shifted);
  s.check("common amenity leaves allocation unchanged", amenity.outcome().accounts.residents[0] - y.accounts.residents[0],
          1e-10);
  s.check("common amenity has unit utility loading",
          amenity.outcome().groups[1].welfare.log_change - y.groups[1].welfare.log_change - std::log(1.5), 1e-12);
  auto fixed = b;
  for (auto& group : fixed.groups)
    group.home_scale = 0.;
  const Equilibrium immobile(fixed, z);
  s.check("no sorting when homes fixed", immobile.outcome().accounts.residents[2] - immobile.baseline().residents[2],
          1e-11);
  s.require("fixed homes can still change jobs",
            std::abs(immobile.outcome().accounts.jobs[1] - immobile.baseline().jobs[1]) > .1);
  auto elastic = fixed;
  elastic.supply[0] = 100.;
  const Equilibrium flexible(elastic, z);
  s.require("elastic housing moderates the rent response",
            std::abs(flexible.outcome().rent_hat[0] - 1) < .025 * std::abs(immobile.outcome().rent_hat[0] - 1));
  // Permute home labels and commuting columns independently.
  auto u = b;
  auto t = z;
  std::swap(u.supply[0], u.supply[2]);
  std::swap(t.stock_hat[0], t.stock_hat[2]);
  std::swap(u.wage[1], u.wage[2]);
  std::swap(u.inverse_demand[1], u.inverse_demand[2]);
  std::swap(t.productivity_hat[1], t.productivity_hat[2]);
  for (std::size_t g = 0; g < 2; ++g) {
    std::swap(t.amenity_hat(g, 0), t.amenity_hat(g, 2));
    for (auto* table : {&u.groups[g].workers, &t.commute_hat[g]}) {
      for (std::size_t i = 0; i < 3; ++i)
        std::swap((*table)(i, 1), (*table)(i, 2));
      for (std::size_t j = 0; j < 4; ++j)
        std::swap((*table)(0, j), (*table)(2, j));
    }
  }
  const Equilibrium reordered(u, t);
  s.check("home and job labels independent", reordered.outcome().groups[1].flow(0, 1) - y.groups[1].flow(2, 2), 1e-11);
  s.check("wage follows workplace label", reordered.outcome().wage_hat[2] - y.wage_hat[1], 1e-13);
  s.check("rent follows residence label", reordered.outcome().rent_hat[0] - y.rent_hat[2], 1e-13);

  std::mt19937 gen(37182);
  std::uniform_real_distribution<double> uniform(-.24, .24);
  for (int k = 0; k < 12; ++k) {
    auto a = unchanged(b);
    for (auto* v : {&a.productivity_hat, &a.stock_hat, &a.amenity_hat.a, &a.commute_hat[0].a, &a.commute_hat[1].a})
      for (double& x : *v)
        x = std::exp(uniform(gen));
    audit(s, Equilibrium(b, a));
  }
}

void errors(Suite& s) {
  const auto b = example();
  const auto bad = [&](auto edit) {
    auto z = project(b);
    edit(z);
    return rejected([&] { Equilibrium eq(b, z); });
  };
  s.require("negative multiplier refused", bad([](Scenario& a) { a.commute_hat[0](2, 2) = -.1; }));
  s.require("stock must remain positive", bad([](Scenario& a) { a.stock_hat[1] = 0.; }));
  s.require("nonfinite amenity refused", bad([](Scenario& a) { a.amenity_hat(0, 2) = NAN; }));
  s.require("wrong productivity dimensions refused", bad([](Scenario& a) { a.productivity_hat.pop_back(); }));
  s.require("wrong route dimensions refused", bad([](Scenario& a) { a.commute_hat[0].cols = 3; }));
  s.require("stranded home refused", bad([](Scenario& a) {
              for (std::size_t j = 0; j < 4; ++j)
                a.commute_hat[0](0, j) = 0.;
            }));
  s.require("eliminated workplace refused", bad([](Scenario& a) {
              for (auto& t : a.commute_hat)
                for (std::size_t i = 0; i < 3; ++i)
                  t(i, 1) = 0.;
            }));
  s.require("iteration limit enforced", rejected([&] { Equilibrium eq(b, project(b), {1.e-12, 1, 1}); }));
  s.require("no zero tolerances", rejected([&] { Equilibrium eq(b, project(b), {0, 20, 1}); }));
  s.require("no zero stages", rejected([&] { Equilibrium eq(b, project(b), {1.e-10, 10, 0}); }));
}
} // namespace

int main() {
  Suite s;
  singleton(s);
  reference(s);
  properties(s);
  errors(s);
  return s.done();
}
