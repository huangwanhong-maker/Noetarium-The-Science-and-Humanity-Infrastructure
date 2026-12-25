// Mathematical household demography:
//   - UN (1973) headship-rate household projection with exact population/household balance
//   - Mean household size identity s_bar = P / H and age-weighted average headship rate
//   - OECD-modified & square-root equivalence scales with exact subadditive pooling surplus
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact demographic accounting & concavity identities): H = sum_a P_a h_a,
//     s_bar * H == P identically, exact subadditivity E(n1 + n2) < E(n1) + E(n2) for both
//     square-root and OECD-modified equivalence scales.

#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace demography::households {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("demography::households: ") + what);
}
}  // namespace detail

// ============================================================================================
// 1. UN (1973) Headship-Rate Household Projection
// ============================================================================================

struct HeadshipProjection {
  double total_population      = 0.0;
  double total_households      = 0.0;
  double mean_household_size   = 0.0;  // P / H (exact identity s_bar * H == P)
  double crude_headship_rate   = 0.0;  // H / P = 1 / s_bar
  std::vector<double> households_by_age;
};

// Projects household counts from age-specific population P_a >= 0 and headship rates h_a in [0, 1].
inline HeadshipProjection project_headship_rates(const std::vector<double>& pop_by_age,
                                                 const std::vector<double>& headship_by_age) {
  detail::require(!pop_by_age.empty() && pop_by_age.size() == headship_by_age.size(),
                  "matching non-empty age vectors required");
  HeadshipProjection out;
  out.households_by_age.resize(pop_by_age.size());
  for (std::size_t a = 0; a < pop_by_age.size(); ++a) {
    detail::require(pop_by_age[a] >= 0.0 && headship_by_age[a] >= 0.0 && headship_by_age[a] <= 1.0,
                    "non-negative population and headship rates in [0, 1] required");
    out.total_population += pop_by_age[a];
    out.households_by_age[a] = pop_by_age[a] * headship_by_age[a];
    out.total_households += out.households_by_age[a];
  }
  detail::require(out.total_households > 0.0 && out.total_population > 0.0,
                  "strictly positive projected households and population required");
  out.mean_household_size = out.total_population / out.total_households;
  out.crude_headship_rate = out.total_households / out.total_population;
  return out;
}

// ============================================================================================
// 2. Household Equivalence Scales & Economies-of-Scale Pooling Surplus
// ============================================================================================

// Square-root equivalence scale E_sqrt(n) = sqrt(n) for household size n >= 1.
inline double equivalence_sqrt(double household_size) {
  detail::require(household_size >= 1.0, "household size must be >= 1");
  return std::sqrt(household_size);
}

// OECD-modified equivalence scale: 1.0 for first adult + 0.5 per additional adult + 0.3 per child.
inline double equivalence_oecd_modified(int n_adults, int n_children) {
  detail::require(n_adults >= 1 && n_children >= 0, "at least 1 adult and non-negative children required");
  return 1.0 + 0.5 * static_cast<double>(n_adults - 1) + 0.3 * static_cast<double>(n_children);
}

// Equivalized disposable income Y_eq = Y_total / E.
inline double equivalized_income(double total_household_income, double equivalence_factor) {
  detail::require(total_household_income >= 0.0 && equivalence_factor > 0.0,
                  "non-negative income and positive equivalence factor required");
  return total_household_income / equivalence_factor;
}

// Strict economies-of-scale pooling surplus when merging two households of sizes n1, n2 under sqrt scale:
//   surplus = (sqrt(n1) + sqrt(n2)) - sqrt(n1 + n2) > 0 strictly for all n1, n2 > 0!
inline double pooling_economies_surplus_sqrt(double n1, double n2) {
  detail::require(n1 >= 1.0 && n2 >= 1.0, "household sizes >= 1 required");
  return (std::sqrt(n1) + std::sqrt(n2)) - std::sqrt(n1 + n2);
}

}  // namespace demography::households