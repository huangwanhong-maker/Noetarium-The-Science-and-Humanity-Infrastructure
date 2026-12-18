#include "common.hpp"
#include <economics/commuting/modes.hpp>

namespace {
void conditional(Suite& s) {
  // Workplace pay is exogenous with inverse demand slopes set to zero.
  // Conditioning on residence removes the local rent and amenity entirely.
  const City b{{1., 1.}, {0., 0.}, {0.}, {{Table::from_rows({{60., 40.}}), 1., .3, 2., 0.}}};
  auto a = unchanged(b);
  a.commute_hat[0](0, 1) = 1.5;
  const Equilibrium eq(b, a);
  const auto& y = eq.outcome().groups[0];
  s.check("logit odds", y.job_share(0, 1) / y.job_share(0, 0) - 1.5, 1e-13);
  s.check("conditional access", y.access[0] - .5 * std::log(1.5), 1e-13);
  s.check("fixed residence utility", y.welfare.log_change - y.access[0], 1e-13);
  s.check("relative entropy wage normalization", y.welfare.job_penalty - (.6 * std::log(1.5) - .5 * std::log(1.5)), 1e-13);
  s.check("baseline exposure", *y.welfare.fixed_pairs - .4 * std::log(1.5), 1e-13);
  a.commute_hat[0](0, 0) = 1.5;
  const auto both = Equilibrium(b, a).outcome().groups[0];
  s.check("common multiplier keeps shares", both.job_share(0, 0) - .6, 1e-14);
  s.check("common gain", both.welfare.log_change - std::log(1.5), 1e-14);

  auto small = b;
  small.groups[0].job_scale = 1.e-11;
  a.commute_hat[0](0, 0) = 1;
  const auto low = Equilibrium(small, a).outcome().groups[0];
  s.check("tiny workplace scale approaches fixed-pair utility", low.welfare.log_change - *low.welfare.fixed_pairs, 3e-13);
  s.check("tiny scale keeps first-order entropy cost", low.welfare.job_penalty / 1.e-11 - .12 * std::pow(std::log(1.5), 2),
          1.e-12);
}

void modes(Suite& s) {
  const auto row = Table::from_rows;
  const std::vector<Mode> a{{row({{20., 40., 0., 5.}}), row({{0., 1., 1., 0.}})},
                            {row({{80., 60., 0., 5.}}), row({{1., 2., 4., 0.}})}};
  const auto m = mode_choice(a, 2., 1.);
  s.require("mode counts pool within a pair", m.workers.a == Vector{100., 100., 0., 10.});
  s.check("withdrawal reduces the inclusive value", m.commute_hat(0, 0) - std::sqrt(.8), 1e-14);
  s.check("mode logsum", m.commute_hat(0, 1) - std::sqrt(2.8), 1e-14);
  s.check("odds elasticity", m.share[0](0, 1) - 1. / 7, 1e-14);
  s.require("unsupported and closed pairs inactive", m.commute_hat(0, 2) == 0 && m.commute_hat(0, 3) == 0);
  auto flow = m.allocate(row({{125., 70., 0., 0.}}));
  s.check("surviving mode has all users", flow[1](0, 0) - 125, 1e-13);
  s.check("post-equilibrium assignment", flow[0](0, 1) - 10., 1e-13);
  s.check("flows conserved over modes", flow[1](0, 1) - 60., 1e-13);
  s.require("positive count on closed pair refused", rejected([&] { m.allocate(m.workers); }));
  s.require("negative mode assignment refused", rejected([&] { m.allocate(row({{1., -1., 0., 0.}})); }));
  s.require("mode assignment shape checked", rejected([&] { m.allocate(Table(4, 1)); }));
  s.require("empty mode set refused", rejected([&] { mode_choice({}, 1., 1.); }));
  s.require("inconsistent nesting refused", rejected([&] { mode_choice(a, .9, 1.); }));
  auto bad = a;
  bad[0].workers.a.pop_back();
  s.require("malformed mode count table refused", rejected([&] { mode_choice(bad, 2., 1.); }));
  bad = a;
  bad[1].utility_hat(0, 2) = -1.;
  s.require("invalid unsupported multiplier refused", rejected([&] { mode_choice(bad, 2., 1.); }));

  std::vector<Mode> duplicate{a[0], a[1], a[1]};
  for (double& v : duplicate[1].workers.a)
    v *= .42;
  for (double& v : duplicate[2].workers.a)
    v *= .58;
  const auto same = mode_choice(duplicate, 2., 1.);
  s.check("splitting the mass of a mode leaves value invariant", same.commute_hat(0, 1) - m.commute_hat(0, 1), 1e-14);
  s.check("split mode probabilities add", same.share[1](0, 1) + same.share[2](0, 1) - m.share[1](0, 1), 1e-14);
}

void pooled(Suite& s) {
  // When all inverse scales coincide, flattening three nests must
  // recover a joint multinomial logit with the solved prices.
  std::vector<Mode> a{{Table::from_rows({{2., 6.}, {8., 9.}}), Table::from_rows({{0., .95}, {1.04, 1.}})},
                      {Table::from_rows({{7., 4.}, {11., 1.}}), Table::from_rows({{1., 1.05}, {.88, 1.12}})}};
  const auto modes = mode_choice(a, 3., 3.);
  const City b{{.9, 1.2}, {.32, .44}, {.4, .75}, {{modes.workers, 1., .3, 3., 3.}}};
  auto z = unchanged(b);
  z.commute_hat[0] = modes.commute_hat;
  z.amenity_hat(0, 1) = 1.15;
  z.stock_hat[0] = 1.1;
  const Equilibrium e(b, z);
  const auto& y = e.outcome();
  const auto allocation = modes.allocate(y.groups[0].flow);
  auto raw = allocation;
  double sum = 0;
  for (std::size_t d = 0; d < 2; ++d)
    for (std::size_t i = 0; i < 2; ++i)
      for (std::size_t j = 0; j < 2; ++j) {
        const double v = y.wage_hat[j] * std::pow(y.rent_hat[i], -.3) * z.amenity_hat(0, i) * a[d].utility_hat(i, j);
        raw[d](i, j) = a[d].workers(i, j) * std::pow(v, 3);
        sum += raw[d](i, j);
      }
  for (std::size_t d = 0; d < 2; ++d)
    for (std::size_t r = 0; r < 4; ++r)
      s.check("three nests agree with flat logit", allocation[d].a[r] - 48. * raw[d].a[r] / sum, 1.e-12);
  s.check("flat inclusive value", y.groups[0].welfare.log_change - std::log(sum / 48.) / 3., 1.e-13);
}

void validation(Suite& s) {
  const auto invalid = [&](auto edit) {
    auto b = example();
    edit(b);
    return rejected([&] { calibrate(b); });
  };
  s.require("empty city refused", rejected([] { unchanged({}); }));
  s.require("invalid wage refused", invalid([](City& b) { b.wage[1] = 0; }));
  s.require("invalid labour curve refused", invalid([](City& b) { b.inverse_demand[0] = 1; }));
  s.require("NaN elasticity refused", invalid([](City& b) { b.supply[0] = NAN; }));
  s.require("housing budget required", invalid([](City& b) { b.groups[0].housing_share = 0; }));
  s.require("efficiency required", invalid([](City& b) { b.groups[0].efficiency = INFINITY; }));
  s.require("inconsistent scales refused", invalid([](City& b) { b.groups[1].home_scale = 7.; }));
  s.require("negative population refused", invalid([](City& b) { b.groups[1].workers(1, 1) = -3.; }));
  s.require("invalid count storage refused", invalid([](City& b) { b.groups[1].workers.a.clear(); }));
  s.require("zero group refused", invalid([](City& b) { b.groups[0].workers = Table(3, 4); }));
  s.require("zero residence refused", invalid([](City& b) {
              for (std::size_t j = 0; j < 4; ++j)
                b.groups[0].workers(1, j) = 0.;
            }));
  s.require("zero workplace refused", invalid([](City& b) {
              for (auto& g : b.groups)
                for (std::size_t i = 0; i < 3; ++i)
                  g.workers(i, 0) = 0.;
            }));
}
} // namespace

int main() {
  Suite s;
  conditional(s);
  modes(s);
  pooled(s);
  validation(s);
  return s.done();
}
