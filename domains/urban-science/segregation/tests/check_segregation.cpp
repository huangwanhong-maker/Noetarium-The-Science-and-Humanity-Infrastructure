#include "common.hpp"
#include <urban/segregation/proximity.hpp>

namespace {
void classical(Suite& s) {
  auto x = Table::from_rows({{3, 1}, {1, 3}, {0, 0}});
  auto p = profile(x);
  s.check("balanced city entropy", p.information.entropy - std::log(2.), 1.e-15);
  s.check("local divergence", p.information.departure - (.75 * std::log(1.5) + .25 * std::log(.5)), 1.e-15);
  s.check("Duncan dissimilarity", p.dissimilarity(0, 1) - .5, 0);
  s.check("with-replacement isolation", p.exposure(0, 0) - .625, 0);
  s.check("average isolation", p.same_group - .625, 0);
  s.check("another job sampled at the same place", peers(x).exposure(0, 0) - .5, 1.e-15);
  auto z = peers(Table::from_rows({{1, 0}, {1, 1}, {0, 1}}));
  s.check("singleton mass stays unpaired", z.alone[1] - .5, 0);
  s.check("unpaired share excluded from exposure", z.exposure(0, 1) - .5, 0);
  s.check("perfect separation", profile(Table::from_rows({{5, 0}, {0, 3}})).information.normalised - 1, 1.e-15);
  s.check("one group", profile(Table::from_rows({{1}, {3}})).information.departure, 1.e-15);
  s.require("absent group", refused([&] { profile(Table::from_rows({{1, 0}})); }));
  s.require("negative and nonfinite population", refused([&] { profile(Table::from_rows({{-1, 2}})); }) && refused([&] {
                                                   profile(Table::from_rows({{std::numeric_limits<double>::infinity()}}));
                                                 }));
  s.require("fractional job excluded from distinct sampling", refused([&] { peers(Table::from_rows({{1.5, 1}})); }));
  x.a.pop_back();
  s.require("damaged shape", refused([&] { profile(x); }));
  s.require("guard dimension product", refused([&] { zeros(std::numeric_limits<Index>::max(), 2, 1); }));
}

void links(Suite& s) {
  auto f = tiny();
  auto m = margins(f);
  s.require("OD labels and margins", m.od.a == Values{8, 2, 2, 8} && m.groups == Values{10, 10} &&
                                         m.home.a == Values{8, 2, 2, 8} && m.work.a == Values{6, 4, 4, 6});
  auto a = sorting(f);
  s.check("neutral routing keeps home mix on each route", a.reference_counts(0, 0) - 6.8, 1.e-14);
  s.require("destination difference can be negative", a.destination_difference < 0 && a.work_given_home > 0);
  Flows xor_case{2, 2, Table::from_rows({{1, 0}, {0, 1}, {0, 1}, {1, 0}})};
  auto b = sorting(xor_case);
  s.check("endpoints alone miss joint separation", b.home.information.departure + b.work.information.departure, 0);
  s.check("checkerboard determines group on each link", b.joint - std::log(2.), 1.e-14);
  s.check("checkerboard is conditionally separated", b.work_given_home - std::log(2.), 1.e-14);
  auto agg = rezone(f, partition(Ids{0, 0}, 1), partition(Ids{0, 1}, 2));
  s.require("aggregate retains workplace counts", margins(agg).work.a == m.work.a);
  s.check("aggregate removes residential sorting", sorting(agg).home.information.departure, 1.e-15);
  auto split = rezone(f, Table::from_rows({{.25, .75}, {.25, .75}}), Table::from_rows({{.2, .8}, {.2, .8}}));
  s.check("independent destination and origin crosswalk", split(0, 1, 0) - 2, 1.e-14);
  s.check("identical rows erase joint sorting", sorting(split).joint, 1.e-14);
  s.require("refuse leaking crosswalk",
            refused([&] { rezone(f, Table::from_rows({{.9}, {1}}), partition(Ids{0, 0}, 1)); }));
  s.require("refuse missing label", refused([&] { partition(Ids{0, 2}, 2); }));
  f.homes = 3;
  s.require("reject malformed link population", refused([&] { sorting(f); }));
}

void spatial(Suite& s) {
  auto x = Table::from_rows({{3, 0}, {0, 1}});
  auto d = Table::from_rows({{0, 1}, {std::numeric_limits<double>::infinity(), 0}});
  s.require("closed radius and unreachable reverse", proximity(d, 1).a == Values{1, 1, 0, 1});
  s.require("biweight vanishes at radius", proximity(d, 1, Shape::biweight).a == Values{1, 0, 0, 1});
  auto e = environment(x, proximity(d, 1));
  s.check("group zero can see group one", e.exposure(0, 1) - .25, 0);
  s.check("one-way access", e.exposure(1, 0), 0);
  s.check("overlap shifts mean composition", e.average[0] - .5625, 0);
  s.check("local divergence weighted by focal population", e.divergence - .25 * std::log(4.), 1.e-14);
  s.check("mean shift plus variation", e.divergence - e.shift - e.variation, 1.e-14);
  auto one = environment(x, Table::from_rows({{2, 0}, {1, 0}}));
  s.check("constant context can be unrepresentative", one.divergence - std::log(4. / 3.), 1.e-14);
  s.check("no variation in common context", one.variation, 1.e-14);
  auto global = environment(x, Table::from_rows({{1, 1}, {2, 2}}));
  s.check("uniform kernel erases sorting", global.divergence, 1.e-14);
  auto scale = environment(x, Table::from_rows({{1.e290, 1.e290}, {0, 1.e-300}}));
  s.check("invariance to rescaling each kernel row", gap(scale.composition.a, e.composition.a), 1.e-15);
  s.require("reject unsupported populated rows", refused([&] { environment(x, Table::from_rows({{0, 0}, {1, 2}})); }));
  s.require("empty focal rows have no contribution",
            environment(Table::from_rows({{0, 0}, {1, 2}}), Table::from_rows({{0, 0}, {1, 2}})).local[0] == 0);
  s.require("unreachable negative distances refused", refused([&] { proximity(Table::from_rows({{-1}}), 1); }));
  s.require("radius must be finite and positive", refused([&] { proximity(d, 0); }));
}

void properties(Suite& s) {
  std::mt19937 rng(1278);
  double chain = 0, rows = 0, reciprocal = 0, ordered = 0, reduced = 0, identity = 0;
  for (int j = 0; j < 100; ++j) {
    auto f = random_flows(rng, 4, 5, 3);
    auto a = sorting(f);
    auto h = partition(Ids{0, 1, 1, 0}, 2), w = partition(Ids{0, 1, 1, 0, 2}, 3);
    auto b = sorting(rezone(f, h, w));
    reduced = std::max({reduced, b.joint - a.joint, b.home.information.departure - a.home.information.departure,
                        b.work.information.departure - a.work.information.departure, a.pooling});
    chain = std::max(
        {chain, std::abs(a.joint - a.home.information.departure - a.work_given_home),
         std::abs(a.joint - a.work.information.departure - a.home_given_work),
         std::abs(a.work.information.departure - a.home.information.departure - a.pooling - a.destination_difference)});
    auto p = a.work;
    auto m = margins(f);
    auto peers_at_work = peers(m.work);
    auto local = environment(m.work, partition(Ids{0, 1, 2, 3, 4}, 5));
    identity =
        std::max({identity, gap(p.exposure.a, local.exposure.a), std::abs(local.divergence - p.information.departure)});
    for (Index g = 0; g < 3; ++g) {
      double x = 0, y = peers_at_work.alone[g];
      for (Index k = 0; k < 3; ++k) {
        x += p.exposure(g, k);
        y += peers_at_work.exposure(g, k);
        reciprocal = std::max(reciprocal, std::abs(p.exposure(g, k) * p.group[g] - p.exposure(k, g) * p.group[k]));
        ordered = std::max(ordered, b.work.dissimilarity(g, k) - p.dissimilarity(g, k));
      }
      rows = std::max({rows, std::abs(x - 1), std::abs(y - 1)});
    }
  }
  s.check("both chain rules and pooling identity on 100 cities", chain, 2.e-14);
  s.check("exposure rows including unpaired outcomes sum to one", rows, 2.e-14);
  s.check("global pair reciprocity", reciprocal, 2.e-13);
  s.check("aggregation contracts all pairwise dissimilarities", ordered, 2.e-14);
  s.check("group-blind pooling and coarsening contract information", reduced, 2.e-14);
  s.check("identity kernel reproduces aspatial measures", identity, 2.e-14);
}
} // namespace
int main() {
  Suite s;
  classical(s);
  links(s);
  spatial(s);
  properties(s);
  return s.done();
}
