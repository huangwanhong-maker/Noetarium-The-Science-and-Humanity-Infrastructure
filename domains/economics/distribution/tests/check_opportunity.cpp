#include "common.hpp"

#include <algorithm>
#include <numeric>
#include <random>

namespace {
void access(Suite& s) {
  const auto data = sample();
  const auto rows = service();
  const auto p = human_opportunity(data, rows, true);
  s.check("eligible population", p.eligible - 19, 0);
  s.check("served population", p.served - 12, 0);
  s.check("coverage", p.coverage - 12. / 19, 1e-13);
  s.check("coverage penalty", p.penalty - .1163434903047, 1e-13);
  s.check("D index", p.dissimilarity - .1842105263158, 1e-13);
  s.check("HOI", p.hoi - .5152354570637, 1e-13);
  s.check("HOI identity", p.hoi - p.coverage * (1 - p.dissimilarity), 1e-13);
  s.check("group denominator", p.groups.at({1, 0}).eligible - 7, 0);
  s.check("group rate", p.groups.at({1, 0}).coverage - 4. / 7, 1e-13);
  s.check("first circumstance", p.contributions[0] - .06094182825484764, 1e-13);
  s.check("second circumstance", p.contributions[1] - .05540166204986147, 1e-13);
  s.check("Shapley efficiency", p.contributions[0] + p.contributions[1] - p.penalty, 1e-13);
  const auto e = opportunity_estimates(data, rows);
  s.check("coverage survey SE", e.coverage.se - .1035359090981, 1e-9);
  s.check("HOI survey SE", e.hoi->se - .0692047935199, 1e-9);
  s.check("recentered HOI", e.hoi->value - p.hoi, 1e-13);
  auto extra = rows;
  for (auto& [id, a] : extra)
    a.circumstances.push_back(7);
  auto r = human_opportunity(data, extra, true);
  s.check("dummy attribute", r.contributions.back(), 1e-14);
  s.check("other contributions invariant", r.contributions[0] - p.contributions[0], 1e-13);
  for (auto& [id, a] : extra)
    a.circumstances.back() = a.circumstances.front();
  r = human_opportunity(data, extra, true);
  s.check("duplicate symmetry", r.contributions[0] - r.contributions[2], 1e-13);

  for (auto& [id, a] : extra)
    a.served = a.eligible;
  r = human_opportunity(data, extra);
  s.require("universal coverage", r.hoi == 1 && r.dissimilarity == 0 && r.contributions.empty());
  s.require("tie blocks linearization", !opportunity_estimates(data, extra).hoi);
  for (auto& [id, a] : extra)
    a.served = 0;
  r = human_opportunity(data, extra, true);
  s.require("unserved population", !r.hoi && !r.penalty && std::isnan(r.dissimilarity));
  extra = rows;
  for (auto& [id, a] : extra)
    a.circumstances.clear();
  r = human_opportunity(data, extra, true);
  s.require("one observed group", r.groups.size() == 1 && r.hoi == r.coverage && r.contributions.empty());
  s.check("one group HOI SE", opportunity_estimates(data, extra).hoi->se - e.coverage.se, 1e-13);
}

void properties(Suite& s) {
  const auto data = sample();
  std::mt19937 gen(82);
  bool monotone = true;
  double max_error = 0;
  for (int rep = 0; rep < 100; ++rep) {
    auto rows = service();
    for (auto& [id, a] : rows) {
      a.served = gen() % (a.eligible + 1);
      a.circumstances.push_back(static_cast<int>(gen() % 3));
    }
    const auto p = human_opportunity(data, rows, true);
    const auto components = std::accumulate(p.contributions.begin(), p.contributions.end(), 0.);
    max_error = std::max(max_error, std::abs(components - p.penalty));
    for (auto v : p.contributions)
      monotone &= v >= -1e-13;
    for (auto& [id, a] : rows)
      a.circumstances.pop_back();
    monotone &= p.hoi <= human_opportunity(data, rows).hoi + 1e-13 && p.hoi >= -1e-13 && p.hoi <= p.coverage;
  }
  s.check("exact attribution over 100 profiles", max_error, 1e-12);
  s.require("finer partition cannot reduce penalty", monotone);
}

void invalid(Suite& s) {
  const auto data = sample();
  auto rows = service();
  const auto bad = [&] { return rejects([&] { human_opportunity(data, rows, true); }); };
  rows.erase("a");
  s.require("missing service ID", bad());
  rows["x"] = {0, 0, {1, 1}};
  s.require("unknown service ID", bad());
  rows = service();
  rows.at("b").served = 1;
  s.require("served exceeds eligible", bad());
  rows = service();
  rows.at("a").eligible = 3;
  s.require("eligible exceeds household", bad());
  rows = service();
  rows.at("c").circumstances.pop_back();
  s.require("consistent dimensions", bad());
  rows = service();
  for (auto& [id, a] : rows)
    a.circumstances.resize(25);
  s.require("exact attribution supported size", bad());
  s.require("descriptive profile without enumeration", human_opportunity(data, rows).groups.size() == 4);
  for (auto& [id, a] : rows)
    a.served = a.eligible = 0;
  s.require("no eligible members", bad());
  s.require("invalid confidence", rejects([&] { opportunity_estimates(data, service(), NAN); }));
}
} // namespace
int main() {
  Suite s;
  access(s);
  properties(s);
  invalid(s);
  return s.done();
}
