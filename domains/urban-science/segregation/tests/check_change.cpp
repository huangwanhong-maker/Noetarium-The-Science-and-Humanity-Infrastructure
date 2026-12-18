#include <urban/segregation/change.hpp>
#include "common.hpp"

namespace {
constexpr auto fields = std::array{&Outcomes::home_information, &Outcomes::work_information, &Outcomes::normalized_work,
                                   &Outcomes::same_group,       &Outcomes::dissimilarity,    &Outcomes::exposure};

// Exact count products. Residence shares have denominator five and
// destination shares have denominator ten in every corner.
Flows synthetic(Index mask) {
  auto f = zeros(2, 2, 2);
  for (Index g = 0; g < 2; ++g) {
    double raw = (mask & 1) ? 1 + g : 3 - g;
    for (Index i = 0; i < 2; ++i) {
      double homes = (mask & 2) ? (i == g ? 2 : 3) : (i == g ? 4 : 1);
      for (Index j = 0; j < 2; ++j) {
        double remain = (mask & 4) ? 1 + g + 2 * i : 8 - g - i;
        f(i, j, g) = raw * homes * (i == j ? remain : 10 - remain);
      }
    }
  }
  return f;
}

void factors(Suite& s) {
  auto a = synthetic(0), b = synthetic(7);
  auto c = decompose(a, b, 0, 1);
  bool corners = true;
  for (Index mask = 0; mask < 8; ++mask) {
    auto v = sorting(synthetic(mask));
    auto& h = v.home;
    auto& w = v.work;
    auto expected = Outcomes{h.information.departure, w.information.departure, w.information.normalised, w.same_group,
                             w.dissimilarity(0, 1),   w.exposure(0, 1)};
    for (auto field : fields)
      corners &= std::abs(c.corners[mask].*field - expected.*field) < 1.e-14;
  }
  s.require("all eight independently constructed count tables", corners);
  s.check("composition shifts leave pairwise dissimilarity fixed", c.composition.dissimilarity, 1.e-14);
  s.check("work routes leave home information fixed", c.destinations.home_information, 1.e-14);
  s.require("composition affects workplace information", std::abs(c.composition.work_information) > 1.e-4);
  for (auto& x : a.cells.a)
    x *= .25;
  auto unchanged = decompose(a, synthetic(0), 0, 1);
  bool zero = true;
  for (auto field : fields)
    zero &= std::abs(unchanged.composition.*field) + std::abs(unchanged.residence.*field) +
                std::abs(unchanged.destinations.*field) <
            1.e-14;
  s.require("no contributions under common rescaling", zero);
  s.require("distinct groups required", refused([&] { decompose(a, b, 1, 1); }));
  s.require("align axes first", refused([&] { decompose(a, zeros(1, 1, 2), 0, 1); }));
}

void support(Suite& s) {
  auto a = tiny(), b = a;
  a(0, 0, 1) = 0;
  s.require("missing route cannot be guessed by default", refused([&] { decompose(a, b, 0, 1); }));
  auto keep = common_support(a, b);
  s.require("drop only the unsupported stratum",
            keep.unshared == 1 && keep.retained[0].cells.a == keep.retained[1].cells.a);
  s.check("coverage for the second period", keep.share[1] - .9, 1.e-15);
  s.check("group-specific coverage", keep.share_by_group[1][1] - .8, 1.e-15);
  auto retained = decompose(keep.retained[0], keep.retained[1], 0, 1);
  s.check("same distribution on shared support",
          retained.corners[7].work_information - retained.corners[0].work_information, 0);
  auto all = decompose(a, b, 0, 1, Missing::use_observed_route);
  s.check("mass borrowed for old route with end-period population", all.borrowed[3] - .1, 1.e-15);
  s.check("mass borrowed for old route at baseline group mix", all.borrowed[2] - (8. / 18.) * .2, 1.e-15);
  s.check("no route imputation at observed endpoints", all.borrowed[0] + all.borrowed[7], 0);
  s.check("retained full change under explicit assumption",
          all.corners[7].work_information - all.corners[0].work_information -
              (sorting(b).work.information.departure - sorting(a).work.information.departure),
          1.e-15);
  b(1, 0, 1) = 0;
  b(1, 1, 1) = 0;
  s.require("do not erase a group in common support", refused([&] { common_support(a, b); }));
}

void randomized(Suite& s) {
  std::mt19937 rng(9033);
  double efficiency = 0, exchange = 0, reversal = 0, perm = 0;
  for (int trial = 0; trial < 50; ++trial) {
    auto a = random_flows(rng, 3, 4, 3), b = random_flows(rng, 3, 4, 3);
    for (auto f : {&a, &b})
      for (Index o = 0; o < f->homes; ++o)
        for (Index g = 0; g < 3; ++g)
          (*f)(o, 0, g) += 1;
    auto c = decompose(a, b, 0, 2), d = decompose(b, a, 0, 2);
    auto h = partition(Ids{1, 2, 0}, 3), w = partition(Ids{3, 1, 0, 2}, 4);
    auto same = decompose(rezone(a, h, w), rezone(b, h, w), 0, 2);
    for (auto field : fields) {
      double sum = c.composition.*field + c.residence.*field + c.destinations.*field;
      efficiency = std::max(efficiency, std::abs(sum - c.corners[7].*field + c.corners[0].*field));
      Values v(3);
      Ids order{0, 1, 2};
      do {
        Index mask = 0;
        for (auto x : order) {
          Index next = mask | (1 << x);
          v[x] += (c.corners[next].*field - c.corners[mask].*field) / 6;
          mask = next;
        }
      } while (std::next_permutation(order.begin(), order.end()));
      auto read = [&](const Change& e) { return Values{e.composition.*field, e.residence.*field, e.destinations.*field}; };
      auto r = read(d);
      for (auto& x : r)
        x = -x;
      exchange = std::max(exchange, gap(v, read(c)));
      reversal = std::max(reversal, gap(r, read(c)));
      perm = std::max(perm, gap(read(same), read(c)));
    }
  }
  s.check("six accounting identities on fifty random pairs", efficiency, 2.e-14);
  s.check("six possible orders of factor substitution", exchange, 2.e-14);
  s.check("time reversal", reversal, 2.e-14);
  s.check("independent home and workplace relabelling", perm, 2.e-14);
}
} // namespace

int main() {
  Suite s;
  factors(s);
  support(s);
  randomized(s);
  return s.done();
}
