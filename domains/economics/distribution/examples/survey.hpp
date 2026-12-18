// Synthetic household survey. PSU labels are reused in different strata.
// All monetary amounts are arbitrary, with a common reference period.
#pragma once

#include <economics/distribution/opportunity.hpp>
#include <economics/distribution/vulnerability.hpp>

#include <array>
#include <vector>

namespace distribution_example {
using economics::distribution::Design;
using economics::distribution::Household;
using economics::distribution::HouseholdAmounts;
using economics::distribution::Scenario;
using economics::distribution::Service;
using economics::distribution::Survey;

inline Survey sample() {
  std::vector<Household> rows{{"a", 2, 8, 2, {}},  {"b", 1, 5, 1.25, {}}, {"c", 3, 15, 1, {}}, {"d", 2, 12, 1, {}},
                              {"e", 4, 64, 2, {}}, {"f", 2, 15, 1, 1.5},  {"g", 1, 12, 1, {}}, {"h", 3, 30, .5, {}}};
  Design d{{1, 2, 1, 2, 1, 2, 4, 1},
           {1, 1, 1, 1, 2, 2, 2, 2},
           {10, 10, 20, 20, 10, 10, 20, 20},
           {.25, .25, .25, .25, .5, .5, .5, .5}};
  return Survey(rows, d);
}

inline HouseholdAmounts totals(const std::array<double, 8>& real) {
  const auto s = sample();
  HouseholdAmounts amounts;
  for (std::size_t i = 0; i < s.size(); ++i) {
    const auto& row = s.rows()[i];
    const auto scale = row.equivalent_units.value_or(static_cast<double>(row.members));
    amounts[row.id] = real[i] * row.price_index * scale;
  }
  return amounts;
}

inline HouseholdAmounts alternative() { return totals({3, 7, 4, 10, 5, 12, 9, 25}); }

inline Service service() {
  return {{"a", {2, 0, {0, 0}}}, {"b", {0, 0, {0, 0}}}, {"c", {2, 0, {0, 1}}}, {"d", {1, 1, {0, 1}}},
          {"e", {3, 2, {1, 0}}}, {"f", {2, 1, {1, 0}}}, {"g", {1, 1, {1, 1}}}, {"h", {2, 2, {1, 1}}}};
}

inline std::vector<Scenario> scenarios() {
  return {{"alternative", .25, alternative()},
          {"shock", .25, totals({7, 4, 8, 6, 8, 4, 8, 1})},
          {"same", .5, totals({2, 4, 5, 6, 8, 10, 12, 20})}};
}

inline constexpr std::array local{1, 1, 0, 0, 1, 0, 1, 0};
} // namespace distribution_example
