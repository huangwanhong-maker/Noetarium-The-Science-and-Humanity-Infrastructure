// Input: complete annual rows of daily rainfall in tenths of mm, first
// Miami then the Palm Beach station. All financial terms are illustrative.
#include <policy/liquidity/design.hpp>
#include <array>
#include <iomanip>
#include <iostream>

using namespace policy::liquidity;
namespace {
Year read_year(int count) {
  Year y{410, std::nullopt, {}, {}};
  for (int day = 0; day < count; ++day) {
    int mi, pb;
    if (!(std::cin >> mi >> pb) || mi < 0 || pb < 0) throw std::runtime_error("invalid precipitation input");
    const auto d = static_cast<Day>(day);
    const auto need = .02 * (std::clamp(mi - 550, 0, 1000) + std::clamp(pb - 550, 0, 1000));
    if (need > 0) y.needs.push_back({d, need});
    if (mi > 850) y.occurrences.push_back({d, mi * .1});
    if (!y.unlocked && std::max(mi, pb) >= 900) y.unlocked = d + 7;
  }
  return y;
}
constexpr Costs costs{.08, .02, .03, .24, .0002, .0003};
constexpr Limits limits{55., 55., 16.};
void run(const Cover& cover, std::size_t index, const std::vector<Year>& years, std::size_t n, int mode) {
  const bool stress = mode >= 2;
  Ambiguity a;
  a.probabilities.assign(n, 1. / n);
  a.fraction = mode == 0 ? 1. : .25;
  a.radius = stress ? .06 : 0.;
  std::vector<Schedule> cases;
  for (std::size_t j = 0; j < n; ++j)
    cases.emplace_back(years[j], cover);
  if (stress)
    for (std::size_t j = 0; j < n; ++j) {
      auto delayed = years[j];
      delayed.extra_delay = 21;
      if (delayed.unlocked) *delayed.unlocked += 30;
      cases.emplace_back(delayed, cover);
    }
  a.distance.assign(n, Vector(cases.size()));
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < cases.size(); ++j)
      a.distance[i][j] = (i == j % n ? 0. : 1.) + (j >= n ? (mode == 2 ? .2 : .02) : 0.);
  const auto result = design(cases, costs, limits, a);
  if (!result) throw std::runtime_error("infeasible design");
  const auto& fit = *result;
  std::cout << "design " << index << " " << mode << " " << fit.capacity.reserve << " " << fit.capacity.line << " "
            << fit.lower << " " << fit.upper << " " << fit.threshold << " " << fit.price << " " << fit.iterations << " "
            << fit.cuts << '\n';
  for (const auto& table : {&fit.transport, &fit.tail}) {
    std::cout << "mass";
    for (const auto& row : *table)
      for (auto x : row)
        std::cout << " " << x;
    std::cout << '\n';
  }
  for (const auto& year : years) {
    const Schedule history(year, cover);
    const auto out = replay(history, fit.capacity, costs);
    std::cout << "year " << history.needs() << " " << history.payout() << " " << history.charges() << " "
              << history.curtailed() << " " << out.cash << " " << out.line << " " << out.emergency << " " << out.debt_days
              << " " << out.emergency_days << " " << out.cost << '\n';
  }
}
} // namespace
int main() {
  std::cout << std::setprecision(17);
  std::vector<Year> years;
  std::size_t fit = 0;
  for (int year = 1980; year <= 2024; ++year) {
    if (year == 2009) continue;
    int tag, count;
    if (!(std::cin >> tag >> count) || tag != year || count != 365 + (year % 4 == 0)) return 2;
    years.push_back(read_year(count));
    if (year < 2009) ++fit;
  }
  const std::array packages{Cover{}, Cover{85., 160., 20., 0., 0., 12., 14}, Cover{85., 160., 20., 20., .20, 12., 14},
                            Cover{85., 160., 20., 20., .20, 13., 1}};
  for (std::size_t k = 0; k < packages.size(); ++k)
    for (int mode = 0; mode < 4; ++mode)
      run(packages[k], k, years, fit, mode);
}
