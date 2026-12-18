// Two aggregated snapshots in a common geography. The optional companion
// Python script reads the public releases and independently checks each row.
#include <urban/segregation/assignment.hpp>
#include <urban/segregation/bounds.hpp>
#include <urban/segregation/change.hpp>
#include <urban/segregation/proximity.hpp>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace urban::segregation;

void print(double x) { std::cout << " " << x; }
void print(const Values& a) {
  for (auto x : a)
    print(x);
}
void print(const Table& t) { print(t.a); }
void print(const Outcomes& x) {
  print(x.home_information);
  print(x.work_information);
  print(x.normalized_work);
  print(x.same_group);
  print(x.dissimilarity);
  print(x.exposure);
}
template <class... Items> void line(const std::string& key, const Items&... items) {
  std::cout << key;
  (print(items), ...);
  std::cout << "\n";
}
void snapshot(const std::string& prefix, const Flows& f, const Table& cost, const Table* distance = nullptr) {
  auto m = margins(f, true);
  auto s = sorting(f);
  auto a = assignment(f);
  auto v = assignment_cost(f, cost);
  auto others = peers(m.work);
  auto report = [&](std::string name, const Profile& p) {
    line(prefix + name, p.information.departure, p.information.normalised, p.same_group, p.dissimilarity(0, 2),
         p.exposure);
  };
  line(prefix + "population", m.total, m.groups);
  report("home", s.home);
  report("work", s.work);
  report("neutral", s.reference);
  line(prefix + "chain", s.joint, s.work_given_home, s.home_given_work, s.pooling, s.destination_difference);
  line(prefix + "others", others.alone, others.exposure);
  line(prefix + "chance", a.expected, a.excess, a.expected_exposure);
  line(prefix + "crossing", v.observed, v.expected, v.covariance);
  if (distance) {
    for (int radius : {2000, 5000, 10000, 20000}) {
      auto kernel = proximity(*distance, radius, Shape::biweight);
      for (bool work : {false, true}) {
        auto x = environment(work ? m.work : m.home, kernel);
        line(prefix + (work ? "work_" : "home_") + std::to_string(radius), x.divergence, x.variation, x.shift,
             x.same_group, x.average, x.exposure);
      }
    }
  }
  {
    Problem p{m.od, cost, {}, {}};
    for (Index o = 0; o < f.homes; ++o)
      p.home.push_back(m.home(o, 0));
    auto one = std::get<Range>(identify(p));
    for (Index d = 0; d < f.works; ++d)
      p.work.push_back(m.work(d, 0));
    auto both = std::get<Range>(identify(p));
    line(prefix + "low_bounds", one.lower.total, one.upper.total, both.lower.total, both.upper.total);
  }
}
void boundary(const std::string& prefix, const Flows& jobs, const Table& incoming) {
  auto in_state = margins(jobs, true);
  auto all = in_state.work;
  for (Index i = 0; i < all.a.size(); ++i)
    all.a[i] += incoming.a[i];
  auto p = profile(all);
  Values coverage;
  for (Index g = 0; g < p.group.size(); ++g)
    coverage.push_back(in_state.groups[g] / p.group[g]);
  line(prefix + "inbound", p.total, in_state.total / p.total, coverage, p.information.departure, p.information.normalised,
       p.same_group, p.dissimilarity(0, 2), p.exposure);
}
void change(const std::string& prefix, const Flows& a, const Flows& b) {
  auto support = common_support(a, b);
  line(prefix + "support", support.unshared, support.share[0], support.share[1], support.share_by_group[0],
       support.share_by_group[1]);
  auto print_change = [](const std::string& name, const Change& c) {
    for (Index mask = 0; mask < 8; ++mask)
      line(name + std::to_string(mask), c.corners[mask], c.borrowed[mask]);
    line(name + "parts", c.composition, c.residence, c.destinations);
  };
  print_change(prefix + "observed_", decompose(a, b, 0, 2, Missing::use_observed_route));
  print_change(prefix + "retained_", decompose(support.retained[0], support.retained[1], 0, 2));
}
} // namespace

int main() try {
  std::cout << std::setprecision(17);
  Index areas, regions;
  if (!(std::cin >> areas >> regions) || areas < 1 || areas > 512 || regions < 1 || regions > 32)
    throw std::invalid_argument("expected area and region counts");
  Ids zones(areas);
  for (auto& i : zones)
    if (!(std::cin >> i)) throw std::invalid_argument("expected area mapping");
  auto map = partition(zones, regions);
  Table cost(areas, areas), border(regions, regions), distance(areas, areas);
  for (double& x : distance.a)
    if (!(std::cin >> x)) throw std::invalid_argument("expected area distances");
  for (Index i = 0; i < areas; ++i)
    for (Index j = 0; j < areas; ++j)
      cost(i, j) = zones[i] != zones[j];
  for (Index i = 0; i < regions; ++i)
    for (Index j = 0; j < regions; ++j)
      border(i, j) = i != j;
  std::array<Flows, 2> tracts, counties;
  for (Index t = 0; t < 2; ++t) {
    auto& f = tracts[t];
    f = zeros(areas, areas, 3);
    for (double& x : f.cells.a)
      if (!(std::cin >> x)) throw std::invalid_argument("two tables of OD counts in three groups required");
    margins(f, true);
    counties[t] = rezone(f, map, map);
    snapshot("tract_" + std::to_string(t) + "_", f, cost, &distance);
    snapshot("county_" + std::to_string(t) + "_", counties[t], border);
  }
  for (Index t = 0; t < 2; ++t) {
    auto outside = zeros(1, areas, 3);
    for (double& x : outside.cells.a)
      if (!(std::cin >> x)) throw std::invalid_argument("expected inbound job counts");
    auto in = margins(outside, true);
    auto coarse = margins(rezone(outside, Table::from_rows({{1}}), map), true);
    boundary("tract_" + std::to_string(t) + "_", tracts[t], in.work);
    boundary("county_" + std::to_string(t) + "_", counties[t], coarse.work);
  }
  change("tract_", tracts[0], tracts[1]);
  change("county_", counties[0], counties[1]);
  return 0;
} catch (const std::exception& e) {
  std::cerr << e.what() << "\n";
  return 1;
}
