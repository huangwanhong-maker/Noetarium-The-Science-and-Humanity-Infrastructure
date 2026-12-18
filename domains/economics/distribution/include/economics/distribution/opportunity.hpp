// Human Opportunity Index for access to a specified service. All eligible
// members on one row have the same categorical circumstances.
#pragma once

#include <economics/distribution/welfare.hpp>
#include <nomos/games/claims.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace economics::distribution {

struct Access {
  std::size_t eligible, served;
  std::vector<int> circumstances;
};
using Service = std::map<std::string, Access>; // one row per household ID

struct AccessGroup {
  double eligible = 0, served = 0, coverage = 0;
};

struct Opportunity {
  double eligible = 0, served = 0, coverage = 0;
  double penalty = 0, hoi = 0, dissimilarity = NAN;
  std::map<std::vector<int>, AccessGroup> groups;
  std::vector<double> contributions; // exact Shapley values for the coverage penalty
};

namespace detail {
struct ServiceData {
  std::vector<const Access*> cells;
  double eligible = 0, served = 0;
  std::size_t dimensions;

  ServiceData(const Survey& s, const Service& service) {
    require(service.size() == s.size(), "opportunity: one access record per household");
    dimensions = service.begin()->second.circumstances.size();
    for (std::size_t i = 0; i < s.size(); ++i) {
      const auto it = service.find(s.rows()[i].id);
      require(it != service.end(), "opportunity: unmatched household");
      const auto& a = it->second;
      require(a.served <= a.eligible && a.eligible <= s.rows()[i].members && a.circumstances.size() == dimensions,
              "opportunity: inconsistent eligibility or circumstance columns");
      cells.push_back(&a);
      eligible += s.design().weight[i] * static_cast<double>(a.eligible);
      served += s.design().weight[i] * static_cast<double>(a.served);
    }
    require(eligible > 0, "opportunity: no eligible population");
  }

  Opportunity summarize(const Survey& s, std::optional<std::uint32_t> columns = {}) const {
    Opportunity r;
    r.eligible = eligible;
    r.served = served;
    r.coverage = served / eligible;
    for (std::size_t i = 0; i < s.size(); ++i) {
      const auto& a = *cells[i];
      if (!a.eligible) continue;
      std::vector<int> key;
      for (std::size_t k = 0; k < dimensions; ++k)
        if (!columns || (*columns & (std::uint32_t{1} << k))) key.push_back(a.circumstances[k]);
      auto& g = r.groups[key];
      g.eligible += s.design().weight[i] * static_cast<double>(a.eligible);
      g.served += s.design().weight[i] * static_cast<double>(a.served);
    }
    for (auto& [key, g] : r.groups) {
      g.coverage = g.served / g.eligible;
      r.penalty += .5 * (g.eligible / eligible) * std::abs(g.coverage - r.coverage);
    }
    r.hoi = r.coverage - r.penalty;
    if (r.coverage > 0) r.dissimilarity = r.penalty / r.coverage;
    return r;
  }
};
} // namespace detail

// Use observed cell rates. Optional attribution enumerates every subset of the
// declared circumstance columns using Nomos's exact cooperative game solution.
inline Opportunity human_opportunity(const Survey& s, const Service& service, bool attribute = false) {
  const detail::ServiceData data(s, service);
  auto result = data.summarize(s);
  if (attribute && data.dimensions) {
    result.contributions = nomos::games::shapley(
        data.dimensions, [&](std::uint32_t mask) { return mask ? data.summarize(s, mask).penalty : 0.; });
  }
  return result;
}

struct OpportunityEstimates {
  Estimate coverage;
  std::optional<Estimate> hoi;
};

// Taylor linearization of H=C−1/2 sum_g |a_g−C v_g| where a_g and v_g
// are served and eligible masses relative to all eligible people. At a tie
// between a cell and total coverage the absolute value has no unique gradient.
inline OpportunityEstimates opportunity_estimates(const Survey& s, const Service& service, double level = .95) {
  detail::confidence(level);
  const detail::ServiceData data(s, service);
  const auto summary = data.summarize(s);
  std::vector<double> served, eligible;
  for (const auto* a : data.cells) {
    served.push_back(static_cast<double>(a->served));
    eligible.push_back(static_cast<double>(a->eligible));
  }
  OpportunityEstimates out{peira::surveys::ratio(served, eligible, s.design(), level), std::nullopt};
  if (summary.groups.size() == 1) {
    out.hoi = out.coverage;
    return out;
  }
  const auto sign = [](double difference) { return difference > 0 ? 1. : -1.; };
  double average_sign = 0;
  for (const auto& [key, g] : summary.groups) {
    const auto d = g.coverage - summary.coverage;
    if (std::abs(d) <= 32 * std::numeric_limits<double>::epsilon()) return out;
    average_sign += g.eligible / data.eligible * sign(d);
  }
  for (std::size_t i = 0; i < s.size(); ++i)
    if (eligible[i] > 0) {
      const auto& group = summary.groups.at(data.cells[i]->circumstances);
      const double contrast = sign(group.coverage - summary.coverage) - average_sign;
      served[i] -= .5 * contrast * (served[i] - summary.coverage * eligible[i]);
    }
  out.hoi = peira::surveys::ratio(served, eligible, s.design(), level);
  return out;
}

} // namespace economics::distribution
