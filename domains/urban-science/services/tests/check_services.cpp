#include <urban/services/services.hpp>
#include <urban/access/catchment.hpp>
#include <calx/verification/check.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <string_view>
#include <vector>

namespace {
using namespace urban::services;
using calx::verification::Suite;

template <class F> bool rejects(F action) {
  try {
    action();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}

// The optional Toronto adapter passes only numeric arrays. No centre names,
// addresses or provider identifiers are needed for a capacity analysis.
int toronto() {
  std::size_t cases, providers, count;
  if (!(std::cin >> cases >> providers >> count) || !cases || providers < count || count > 20) return 2;
  std::vector<Provider> sites(providers);
  for (auto& j : sites)
    if (!(std::cin >> j.capacity >> j.attraction)) return 2;
  std::vector<Project> projects;
  for (std::size_t k = providers - count; k < providers; ++k)
    projects.push_back({k, 30, 1});
  std::vector<Scenario> scenarios(cases);
  std::cout << std::setprecision(17);
  for (auto& case_ : scenarios) {
    auto& m = case_.market;
    m.providers = sites;
    std::size_t rows, links;
    if (!(std::cin >> rows >> links >> m.beta >> case_.weight)) return 2;
    m.origins.resize(rows);
    m.links.resize(links);
    for (auto& i : m.origins)
      if (!(std::cin >> i.demand >> i.group >> i.outside)) return 2;
    for (auto& e : m.links)
      if (!(std::cin >> e.demand >> e.supply >> e.cost)) return 2;
    const auto a = analyze(m);
    const auto& cut = a.limit;
    const auto& inequality = a.access.inequality.value();
    std::cout << cut.demand << ' ' << cut.reachable_capacity << ' ' << cut.maximum << ' ' << cut.isolated << ' '
              << cut.aggregate_shortage << ' ' << cut.spatial_mismatch << ' '
              << cut.constrained_demand - cut.neighbour_capacity << '\n';
    std::cout << a.choice.served << ' ' << a.choice.travel << ' ' << a.choice.surplus << ' ' << a.choice.dual << ' '
              << a.choice.max_relative_error << ' ' << a.access.mean_squared_shortfall << ' ' << inequality.gini << ' '
              << inequality.theil << ' ' << inequality.between << '\n';
    for (const auto& x : a.access.groups)
      std::cout << x.second.rate() << ' ';
    std::cout << '\n';
    for (const auto& v : {a.choice.probability, a.floating.access, a.gravity, a.choice.load, a.choice.flow}) {
      for (auto x : v)
        std::cout << x << ' ';
      std::cout << '\n';
    }
  }
  const auto frontier = plan(scenarios, projects, 2, Criterion::squared_shortfall);
  for (const auto& x : frontier.feasible) {
    unsigned mask = 0;
    for (const auto j : x.projects)
      mask |= 1u << j;
    std::cout << mask << ' ' << x.expected << ' ' << x.regret;
    for (auto score : x.score)
      std::cout << ' ' << score;
    std::cout << '\n';
  }
  std::cout << frontier.best_expected << ' ' << frontier.minimax_regret;
  for (const auto j : frontier.best_per_scenario)
    std::cout << ' ' << j;
  std::cout << '\n';
  return 0;
}

void simple(Suite& s) {
  const Market market{{{10}}, {{3, 2}}, {{0, 0, 0}}};
  const auto a = analyze(market);
  s.check("capacity binding", a.choice.served - 3, 1e-8);
  s.check("price matches capacity multiplier", *a.choice.price[0] - std::log(14. / 3), 1e-8);
  s.check("zero duality gap", a.choice.dual - a.choice.surplus, 1e-8);
  s.check("flow ceiling", a.limit.maximum - 3, 1e-12);
}

Market shared() {
  // The two demand rows have effective weights (2,1,1) and (1,2,2)
  // including the outside option when provider zero faces price log(2).
  return Market{{{10, 8, 1}, {20, 10, 2}}, {{9, 4}, {11, 2}}, {{0, 0, 0}, {0, 1, 1}, {1, 0, 1}, {1, 1, 0}}, std::log(2.)};
}

void equilibrium(Suite& s) {
  const auto m = shared();
  const auto study = analyze(m);
  const auto& result = study.choice;
  const Vector exact{5, 2.5, 4, 8};
  for (std::size_t k = 0; k < 4; ++k)
    s.check("joint choice by pair", result.flow[k] - exact[k], 1e-8);
  s.check("origin one outside", result.outside[0] - 2.5, 1e-8);
  s.check("origin two outside", result.outside[1] - 8, 1e-8);
  s.check("first provider price", *result.price[0] - std::log(2.), 1e-8);
  s.check("slack site", *result.price[1], 1e-15);
  s.check("slack capacity", result.load[1] - 10.5, 1e-8);
  s.check("total cost", result.travel - 6.5, 1e-8);
  s.check("modeled demand", result.served - 19.5, 1e-8);
  s.check("entropy surplus", result.surplus - 10 * std::log(4.) - 20 * std::log(2.5) - 9 * std::log(2.), 1e-8);
  s.check("primal and dual", result.dual - result.surplus, 1e-8);
  s.check("structural ceiling", study.limit.maximum - 20, 1e-12);
  s.check("access group floor", study.access.group_floor - .6, 1e-8);
  s.check("group one travel", study.access.groups.at(8).travel - 2.5, 1e-8);
  s.check("group two travel", study.access.groups.at(10).travel - 4, 1e-8);
  s.check("access inequality between singletons", study.access.inequality->between - study.access.inequality->theil,
          1e-12);
  s.check("weighted Gini", study.access.inequality->gini - .15 * (1. / 3) * (2. / 3) / .65, 1e-8);
  s.check("gravity opportunity", study.gravity[0] - 14.5, 1e-12);
  s.check("2SFCA weighted mean", 10 * study.floating.access[0] + 20 * study.floating.access[1] - 20, 1e-12);
  s.check("quadratic shortfall", study.access.mean_squared_shortfall - (.25 * .25 + 2 * .4 * .4) / 3, 1e-8);

  auto greater = m, lesser = m;
  greater.providers[0].capacity += .0001;
  lesser.providers[0].capacity -= .0001;
  s.check("envelope derivative of capacity", (choose(greater).surplus - choose(lesser).surplus) / .0002 - *result.price[0],
          1e-7);
  greater = m;
  lesser = m;
  greater.beta += .0001;
  lesser.beta -= .0001;
  s.check("envelope derivative of travel penalty",
          (choose(greater).surplus - choose(lesser).surplus) / .0002 + result.travel, 1e-7);

  auto scaled = m;
  for (auto& i : scaled.origins) {
    i.demand *= 17;
    i.outside *= 3;
  }
  for (auto& j : scaled.providers) {
    j.capacity *= 17;
    j.attraction *= 3;
  }
  std::reverse(scaled.links.begin(), scaled.links.end());
  const auto scale = choose(scaled);
  for (std::size_t k = 0; k < 4; ++k)
    s.check("scale and permutation invariance", scale.flow[3 - k] / 17 - exact[k], 1e-8);
  auto split = m;
  split.providers[0] = {3, 4. / 3};
  split.providers.push_back({6, 8. / 3});
  split.links.push_back({0, 2, 0});
  split.links.push_back({1, 2, 1});
  const auto expanded = choose(split);
  for (std::size_t i = 0; i < 2; ++i)
    s.check("proportional site split", expanded.probability[i] - result.probability[i], 1e-8);
  s.check("proportional split preserves value", expanded.surplus - result.surplus, 1e-8);
}

void geography(Suite& s) {
  // One isolated origin, one congested cluster and a surplus elsewhere.
  Market m{{{6, 9}, {3, 9}, {2, 11}, {1, 200}}, {{3}, {5}, {0}, {20}}, {{0, 0, 0}, {1, 0, 0}, {2, 1, 0}, {3, 2, 0}}};
  const auto study = analyze(m);
  const auto& b = study.limit;
  s.check("maximum flow across components", b.maximum - 5, 1e-12);
  s.check("network isolation", b.isolated - 1, 1e-12);
  s.check("reachable supply", b.reachable_capacity - 8, 1e-12);
  s.check("aggregate shortage", b.aggregate_shortage - 3, 1e-12);
  s.check("geographic shortage", b.spatial_mismatch - 3, 1e-12);
  s.check("cut certifies shortage", b.constrained_demand - b.neighbour_capacity - 7, 1e-12);
  s.require("cut names affected origins", b.constrained_origins == std::vector<std::size_t>({0, 1, 3}));
  s.require("cut names reachable sites including closed", b.neighbours == std::vector<std::size_t>({0, 2}));
  s.require("unavailable provider has no price", !study.choice.price[2]);
  s.require("unreachable provider has zero price", study.choice.price[3].value() == 0);
  s.check("isolated group", study.access.groups.at(200).isolated - 1, 1e-12);
  s.check("full group exclusion", study.access.group_floor, 1e-12);
  s.check("zero-mean group is allowed", study.access.inequality->within, 1e-12);
  s.check("2SFCA is not a probability", study.floating.access[2] - 2.5, 1e-12);
  s.check("feasible choice remains bounded", study.choice.probability[2] - .5, 1e-8);
  m.origins[1].group = 11;
  const auto ineq = analyze(m).access.inequality.value();
  s.require("both inequality components present", ineq.within > 0 && ineq.between > 0);
  s.check("Theil decomposition", ineq.within + ineq.between - ineq.theil, 1e-14);
  const auto empty = analyze(Market{{{8}}, {}, {}});
  s.require("no sites leaves mass outside",
            !empty.access.inequality && empty.choice.outside[0] == 8 && empty.limit.maximum == 0);

  const auto roads = urban::access::network_of({{{0, 0, 60, 0, 120, 0}, 1}});
  const auto eligible = urban::access::pairs_within(roads, {{0, 0}, {120, 0}}, {{60, 0}}, 60);
  s.require("road catchment boundary included", eligible.size() == 2);
  const auto on_network = analyze(Market{{{6}, {6}}, {{3}}, eligible, std::log(2.) / 60});
  s.check("network costs affect choice", on_network.choice.travel - 180, 1e-8);
  s.check("network-derived demand", on_network.choice.served - 3, 1e-8);
}

void enumerate(Suite& s) {
  // Enumerate all 3x3 binary supports. Compare maximum flow with every
  // origin subset's unmet demand, independent of the flow algorithm.
  Market m{{{3}, {4}, {5}}, {{6}, {3}, {1}}, {}, .2};
  double worst = 0, feasibility = 0, duality = 0, stationarity = 0;
  for (unsigned mask = 0; mask < 512; ++mask) {
    m.links.clear();
    for (unsigned k = 0; k < 9; ++k)
      if (mask & (1u << k)) m.links.push_back({k / 3, k % 3, double(k)});
    double shortage = 0;
    for (unsigned subset = 0; subset < 8; ++subset) {
      double difference = 0;
      for (unsigned i = 0; i < 3; ++i)
        if (subset & (1u << i)) difference += m.origins[i].demand;
      unsigned neighbours = 0;
      for (const auto& edge : m.links)
        if (subset & (1u << edge.demand)) neighbours |= 1u << edge.supply;
      for (unsigned j = 0; j < 3; ++j)
        if (neighbours & (1u << j)) difference -= m.providers[j].capacity;
      shortage = std::max(shortage, difference);
    }
    const auto b = bottleneck(m);
    worst = std::max({worst, std::abs(12 - b.maximum - shortage),
                      std::abs(b.constrained_demand - b.neighbour_capacity - shortage),
                      std::abs(b.isolated + b.aggregate_shortage + b.spatial_mismatch - shortage)});
    const auto x = choose(m);
    duality = std::max(duality, std::abs(x.dual - x.surplus));
    Vector assigned(3), used(3);
    for (std::size_t k = 0; k < m.links.size(); ++k) {
      const auto& [i, j, cost] = m.links[k];
      assigned[i] += x.flow[k];
      used[j] += x.flow[k];
      stationarity = std::max(stationarity, std::abs(std::log(x.flow[k] / x.outside[i]) + m.beta * cost + *x.price[j]));
    }
    for (std::size_t j = 0; j < 3; ++j) {
      const double excess = used[j] - m.providers[j].capacity;
      feasibility = std::max({feasibility, excess, std::abs(excess * *x.price[j]), std::abs(x.load[j] - used[j]),
                              std::abs(assigned[j] + x.outside[j] - m.origins[j].demand), x.served - b.maximum});
    }
  }
  s.check("all 512 supports agree with subset enumeration", worst, 1e-12);
  s.check("all choices conserve mass and satisfy complementary slackness", feasibility, 1e-8);
  s.check("all supports primal-dual agreement", duality, 1e-8);
  s.check("all equilibrium log odds", stationarity, 1e-8);
}

void planning(Suite& s) {
  const std::array sites{Provider{0, 5}, Provider{0, 5}, Provider{0, 5}};
  const std::array cases{Scenario{Market{{{10}}, {sites.begin(), sites.end()}, {{0, 0, 0}, {0, 2, 0}}}, 19},
                         Scenario{Market{{{10}}, {sites.begin(), sites.end()}, {{0, 1, 0}, {0, 2, 0}}}, 1}};
  const std::array projects{Project{0, 6, 1}, Project{1, 6, 1}, Project{2, 4, 1}};
  auto best = [&](const auto& frontier, std::size_t index, std::size_t project) {
    return frontier.feasible[index].projects == std::vector<std::size_t>{project};
  };
  const auto f = plan(cases, projects, 1, Criterion::served_share);
  s.require("budget enumerated", f.feasible.size() == 4 && f.feasible.front().projects.empty());
  s.require("best expected serves higher-weight scenario", best(f, f.best_expected, 0));
  s.require("lowest regret serves both scenarios", best(f, f.minimax_regret, 2));
  s.require("adaptive answers differ", best(f, f.best_per_scenario[0], 0) && best(f, f.best_per_scenario[1], 1));
  s.check("expected score", f.feasible[f.best_expected].expected - .57, 1e-8);
  s.check("maximum regret", f.feasible[f.minimax_regret].regret - .2, 1e-8);
  const auto g = plan(cases, projects, 1, Criterion::squared_shortfall);
  s.check("mean squared criterion", g.feasible[g.minimax_regret].expected - .64, 1e-8);
  const std::array split{Scenario{Market{{{30, 4}, {10, 2}}, {{15, 4}, {2, 4}}, {{0, 0, 0}, {1, 1, 0}}}}};
  const std::array competing{Project{0, 4, 1}, Project{1, 3, 1}};
  const auto throughput = plan(split, competing, 1, Criterion::served_share);
  const auto floor = plan(split, competing, 1, Criterion::minimum_group_share);
  s.require("mean and floor choose different interventions",
            best(throughput, throughput.best_expected, 0) && best(floor, floor.best_expected, 1));
  const std::array mixed{Project{0, 1, 1}, Project{1, 1, 2}, Project{1, 1, 3}, Project{1, 1, 4}};
  const auto h = plan(split, mixed, 4, Criterion::served_share);
  s.require("heterogeneous costs and additive expansions", h.feasible.size() == 7);
  s.require("ties prefer cheaper portfolio", h.feasible[h.best_expected].cost == 3);
  s.require("no funding still returns baseline", plan(cases, projects, 0, Criterion::served_share).feasible.size() == 1);
  s.require("no partial ranking", rejects([&] { plan(cases, projects, 1, Criterion::served_share, {}, 3); }));
  s.require("invalid additions", rejects([&] { plan(cases, std::array{Project{3, 1, 1}}, 1, Criterion::served_share); }));
  s.require("no scenarios", rejects([&] { plan({}, projects, 0, Criterion::served_share); }));
  auto bad = cases;
  bad[0].weight = 0;
  s.require("invalid scenario weight", rejects([&] { plan(bad, projects, 0, Criterion::served_share); }));
  bad = cases;
  bad[1].market.providers.pop_back();
  s.require("unaligned sites", rejects([&] { plan(bad, projects, 0, Criterion::served_share); }));
}

void derivatives(Suite& s) {
  for (double second : {11., 8.}) {
    auto m = shared();
    m.providers[1].capacity = second;
    const auto dx = Vector{1., -.5};
    const auto slope = marginal(m, dx);
    auto plus = m, minus = m;
    constexpr double step = .0001;
    for (std::size_t j = 0; j < dx.size(); ++j) {
      plus.providers[j].capacity += step * dx[j];
      minus.providers[j].capacity -= step * dx[j];
    }
    const auto p = choose(plus), q = choose(minus);
    for (std::size_t k = 0; k < m.links.size(); ++k)
      s.check("joint flow derivative", slope.flow[k] - (p.flow[k] - q.flow[k]) / (2 * step), 1e-7);
    for (std::size_t j = 0; j < dx.size(); ++j) {
      s.check("load derivative", slope.load[j] - (p.load[j] - q.load[j]) / (2 * step), 1e-7);
      s.check("shadow value derivative", slope.price[j] - (*p.price[j] - *q.price[j]) / (2 * step), 1e-7);
      s.check("probability derivative", slope.probability[j] - (p.probability[j] - q.probability[j]) / (2 * step), 1e-7);
    }
    s.check("service response", slope.served - (p.served - q.served) / (2 * step), 1e-7);
    s.check("travel response", slope.travel - (p.travel - q.travel) / (2 * step), 1e-7);
    s.check("surplus response", slope.surplus - (p.surplus - q.surplus) / (2 * step), 1e-7);
    if (second == 11)
      s.require("additional places partly redistribute demand", slope.served > 0 && slope.served < 1 && slope.load[1] < 0);
    else
      s.check("two binding sites give exact net addition", slope.served - .5, 1e-8);
  }
  s.require("cannot differentiate active-set switch",
            rejects([] { marginal(Market{{{2}}, {{1}}, {{0, 0, 0}}}, Vector{1}); }));
  s.require("cannot differentiate new opportunities",
            rejects([] { marginal(Market{{{2}}, {{0}}, {{0, 0, 0}}}, Vector{1}); }));
  s.require("need a direction per site", rejects([] { marginal(shared(), Vector{1}); }));
}

void invalid(Suite& s) {
  s.require("missing demand", rejects([] { choose({}); }));
  auto m = shared();
  m.origins[0].demand = 0;
  s.require("zero demand", rejects([&] { choose(m); }));
  m = shared();
  m.origins[0].outside = 0;
  s.require("missing outside alternative", rejects([&] { choose(m); }));
  m = shared();
  m.providers[0].capacity = -1;
  s.require("negative supply", rejects([&] { choose(m); }));
  m = shared();
  m.providers[0].attraction = NAN;
  s.require("invalid attraction", rejects([&] { bottleneck(m); }));
  m = shared();
  m.beta = INFINITY;
  s.require("invalid decay", rejects([&] { choose(m); }));
  m = shared();
  m.links.push_back(m.links.back());
  s.require("duplicate pair", rejects([&] { choose(m); }));
  m = shared();
  m.links[0].cost = -.5;
  s.require("negative cost", rejects([&] { choose(m); }));
  m = shared();
  m.links[0].supply = m.providers.size();
  s.require("invalid provider index", rejects([&] { choose(m); }));
  m = shared();
  m.links[0].demand = m.origins.size();
  s.require("invalid origin index", rejects([&] { choose(m); }));
  s.require("invalid tolerance", rejects([] { choose(shared(), {0, 100}); }));
  s.require("floating catchment underflow", rejects([] { analyze(Market{{{3}}, {{2}}, {{0, 0, 1000}}, 1}); }));
  s.require("iteration limit", rejects([] { choose(shared(), {1e-12, 1}); }));
  const auto rare = choose(Market{{{10, 0, 1e-200}}, {{3, 1e200}}, {{0, 0, 0}}});
  s.check("extreme relative attraction", rare.served - 3, 1e-8);
  s.check("large finite price", *rare.price[0] - 400 * std::log(10.) - std::log(7. / 3), 1e-8);
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--toronto") return toronto();
  if (argc != 1) return 2;
  Suite s;
  simple(s);
  equilibrium(s);
  geography(s);
  enumerate(s);
  planning(s);
  derivatives(s);
  invalid(s);
  return s.done();
}
