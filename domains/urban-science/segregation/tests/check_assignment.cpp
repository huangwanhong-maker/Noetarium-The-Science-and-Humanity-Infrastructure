#include <urban/segregation/assignment.hpp>
#include "common.hpp"

namespace {
void enumeration(Suite& s) {
  // Labels on five, four and one distinct job slots, repeated labels
  // exchanged only within their own origin. There is a fourth, empty home.
  const std::vector<Ids> slots{{0, 1, 1, 2, 3}, {0, 0, 2, 3}, {3}, {}};
  std::vector<Ids> labels{{0, 0, 1, 1, 2}, {0, 1, 2, 2}, {0}, {}};
  Table cost = Table::from_rows({{-1, 4, 7, 1}, {2, -3, 0, 1}, {2, 5, 2, 8}, {0, 0, 0, 0}});
  auto f = zeros(4, 4, 3);
  Values mean(3), cross(9), exposure(9), local(4), neutral(12);
  int count = 0;
  auto visit = [&](auto& self, Index i) -> void {
    if (i < labels.size()) {
      auto& a = labels[i];
      do {
        self(self, i + 1);
      } while (std::next_permutation(a.begin(), a.end()));
      return;
    }
    std::fill(f.cells.a.begin(), f.cells.a.end(), 0.);
    Values z(3);
    for (Index o = 0; o < labels.size(); ++o)
      for (Index j = 0; j < labels[o].size(); ++j) {
        auto g = labels[o][j], d = slots[o][j];
        ++f(o, d, g);
        z[g] += cost(o, d);
      }
    auto a = sorting(f);
    auto m = margins(f);
    for (Index g = 0; g < 3; ++g)
      mean[g] += z[g] / m.groups[g];
    for (Index g = 0; g < 3; ++g)
      for (Index h = 0; h < 3; ++h) {
        cross[g * 3 + h] += z[g] * z[h] / m.groups[g] / m.groups[h];
        exposure[g * 3 + h] += a.work.exposure(g, h);
      }
    for (Index j = 0; j < 4; ++j)
      local[j] += a.by_home[j];
    for (Index j = 0; j < 12; ++j)
      neutral[j] += m.work.a[j];
    ++count;
  };
  visit(visit, 0);
  for (auto v : {&mean, &cross, &local, &exposure, &neutral})
    for (auto& x : *v)
      x /= count;
  for (Index g = 0; g < 3; ++g)
    for (Index h = 0; h < 3; ++h)
      cross[3 * g + h] -= mean[g] * mean[h];
  auto null = assignment(f);
  auto v = assignment_cost(f, cost);
  s.require("all 30 by 12 distinct assignments enumerated", count == 360);
  s.check("exact mean by group", gap(v.expected, mean), 1.e-13);
  s.check("full assignment covariance", gap(v.covariance.a, cross), 5.e-13);
  s.check("local conditional information", gap(null.expected_by_home, local), 1.e-13);
  s.check("overall permutation correction", null.expected - total(local), 1.e-13);
  s.check("workplace exposure expectation", gap(null.expected_exposure.a, exposure), 1.e-13);
  s.check("mean counts are group-blind routing", gap(sorting(f).reference_counts.a, neutral), 1.e-13);
  s.require("mean exposure differs from exposure of mean counts",
            gap(null.expected_exposure.a, sorting(f).reference.exposure.a) > .01);
  auto m = margins(f);
  double balance = 0;
  for (Index g = 0; g < 3; ++g) {
    double sum = 0;
    for (Index h = 0; h < 3; ++h)
      sum += v.covariance(g, h) * m.groups[h];
    balance = std::max(balance, std::abs(sum));
  }
  s.check("population total cost has zero variance", balance, 1.e-13);
  for (auto& x : cost.a)
    x = 3 * x - 7;
  auto other = assignment_cost(f, cost);
  for (auto& x : cross)
    x *= 9;
  s.check("affine rescaling of signed scores", gap(other.covariance.a, cross), 4.e-12);
}

void cases(Suite& s) {
  Flows one{1, 2, Table::from_rows({{1, 0}, {0, 1}})};
  auto p = assignment(one);
  s.check("one job per destination always separates two labels", p.expected - std::log(2.), 1.e-15);
  s.check("no excess beyond chance", p.excess, 1.e-15);
  s.check("diagonal exposure for singleton workplaces", p.expected_exposure(1, 1) - 1, 0);
  s.check("impossible cross-group exposure is zero", p.expected_exposure(0, 1), 0);
  auto diff = assignment_cost(one, Table::from_rows({{-2, 4}}));
  s.check("two slots have exact negative covariance", diff.covariance(0, 1) + 9, 0);
  Flows three{1, 2, Table::from_rows({{0, 0}, {1, 2}})};
  auto fixed = assignment_cost(three, Table::from_rows({{0, 1.e170}}));
  s.check("large constant score has zero variance", fixed.covariance(0, 0), 0);
  three.cells = Table::from_rows({{1, 1}, {0, 1}});
  auto offset = assignment_cost(three, Table::from_rows({{1.e18, 1.e18 + 128}}));
  s.check("large offsets preserve small cost differences", offset.covariance(0, 0) - 2. * 128. * 128. / 9, 1.e-10);
  Flows equal{1, 2, Table::from_rows({{1, 1}, {1, 1}})};
  auto a = assignment(equal);
  s.check("two of six assignments fully sort", a.expected - std::log(2.) / 3, 1.e-15);
  s.require("negative chance excess retained", a.excess < 0);
  s.require("budget reports exact support cost",
            a.terms == 12 && assignment(equal, 12).terms == 12 && refused([&] { assignment(equal, 11); }));
  Flows full{1, 1, Table::from_rows({{30000, 21099}})};
  auto none = assignment(full, 0);
  s.check("routing with one destination is deterministic", none.expected, 0);
  s.require("no support evaluations for fixed slots", none.terms == 0);
  // Choose one of two groups of equal size in a population of 2^51.
  // At one destination exactly one job is drawn. The complement cell
  // has support at the upper endpoint, testing both tails and large N.
  constexpr double half = 0x1p50;
  Flows huge{1, 2, Table::from_rows({{1, 0}, {half - 1, half}})};
  auto r = assignment(huge);
  s.check("large population singleton contributes log two over population", r.expected * 2 * half - std::log(2.), 1.e-14);
  s.require("nonintegral labels", refused([&] {
              one(0, 0, 0) = .5;
              assignment(one);
            }));
  s.require("wrong score geometry", refused([&] { assignment_cost(equal, Table(2, 1)); }));
  s.require("nonfinite score",
            refused([&] { assignment_cost(equal, Table::from_rows({{0, std::numeric_limits<double>::quiet_NaN()}})); }));
  s.require("label total beyond exact range", refused([&] { assignment(Flows{1, 1, Table::from_rows({{0x1p52, 1}})}); }));
}
} // namespace
int main() {
  Suite s;
  enumeration(s);
  cases(s);
  return s.done();
}
