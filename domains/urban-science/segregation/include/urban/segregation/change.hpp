// Longitudinal accounting on explicitly aligned home, work and group labels.
// The joint job distribution factors as P(G) P(O|G) P(D|O,G).
#pragma once
#include <urban/segregation/segregation.hpp>
#include <nomos/games/claims.hpp>

#include <array>
#include <cstdint>

namespace urban::segregation {
struct Support {
  std::array<Flows, 2> retained;
  std::array<Values, 2> share_by_group;
  std::array<double, 2> share{};
  Index unshared = 0; // home-group pairs observed in exactly one snapshot
};

namespace detail {
inline void aligned(const Flows& a, const Flows& b) {
  require(a.homes == b.homes && a.works == b.works && a.cells.cols == b.cells.cols,
          "segregation: align home, work and group labels first");
}
} // namespace detail

// Drop whole home-group strata absent from either snapshot. A common
// destination support within a stratum is unnecessary. A new route can open.
inline Support common_support(const Flows& a, const Flows& b) {
  detail::aligned(a, b);
  std::array<Margins, 2> m{margins(a), margins(b)};
  Support out;
  out.retained = {a, b};
  for (Index i = 0; i < a.homes; ++i)
    for (Index g = 0; g < a.cells.cols; ++g)
      if ((m[0].home(i, g) > 0) != (m[1].home(i, g) > 0)) {
        ++out.unshared;
        for (auto& f : out.retained)
          for (Index d = 0; d < f.works; ++d)
            f(i, d, g) = 0;
      }
  for (Index j = 0; j < 2; ++j) {
    auto r = margins(out.retained[j]);
    out.share[j] = r.total / m[j].total;
    for (Index g = 0; g < a.cells.cols; ++g)
      out.share_by_group[j].push_back(r.groups[g] / m[j].groups[g]);
  }
  return out;
}

enum class Missing { refuse, use_observed_route };
struct Outcomes {
  double home_information = 0, work_information = 0, normalized_work = 0;
  double same_group = 0, dissimilarity = 0, exposure = 0;
};
struct Change {
  std::array<Outcomes, 8> corners;  // bit 0 composition, 1 residence, 2 destinations
  std::array<double, 8> borrowed{}; // mass assigned using a route from the opposite period
  Outcomes composition, residence, destinations;
};

inline Change decompose(const Flows& a, const Flows& b, Index group, Index other, Missing missing = Missing::refuse) {
  detail::aligned(a, b);
  detail::require(group < a.cells.cols && other < a.cells.cols && group != other,
                  "segregation: need two distinct group labels");
  std::array<Margins, 2> m{margins(a), margins(b)};
  Change out;
  for (Index mask = 0; mask < 8; ++mask) {
    const auto& comp = m[mask & 1];
    const auto& home = m[(mask >> 1) & 1];
    const Index period = (mask >> 2) & 1;
    auto h = detail::table(a.homes, a.cells.cols), w = detail::table(a.works, a.cells.cols);
    for (Index i = 0; i < a.homes; ++i)
      for (Index g = 0; g < a.cells.cols; ++g)
        if (home.home(i, g) > 0) {
          double share = (comp.groups[g] / comp.total) * (home.home(i, g) / home.groups[g]);
          if (!(share > 0)) throw std::overflow_error("segregation: positive counterfactual share underflow");
          h(i, g) = share;
          Index source = period;
          if (m[period].home(i, g) == 0) {
            detail::require(missing == Missing::use_observed_route,
                            "segregation: missing home-group support in one period");
            source = 1 - period;
            out.borrowed[mask] += share;
          }
          const auto& f = source ? b : a;
          for (Index d = 0; d < f.works; ++d)
            w(d, g) += share * (f(i, d, g) / m[source].home(i, g));
        }
    auto hp = profile(h), wp = profile(w);
    out.corners[mask] = {hp.information.departure,       wp.information.departure,
                         wp.information.normalised,      wp.same_group,
                         wp.dissimilarity(group, other), wp.exposure(group, other)};
  }
  for (auto field : {&Outcomes::home_information, &Outcomes::work_information, &Outcomes::normalized_work,
                     &Outcomes::same_group, &Outcomes::dissimilarity, &Outcomes::exposure}) {
    auto phi = nomos::games::shapley(3, [&](std::uint32_t mask) { return out.corners[mask].*field; });
    out.composition.*field = phi[0];
    out.residence.*field = phi[1];
    out.destinations.*field = phi[2];
  }
  return out;
}
} // namespace urban::segregation
