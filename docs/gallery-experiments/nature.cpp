// Repeated visits with imperfect detection and a budgeted portfolio under
// three environmental scenarios. Both experiments use synthetic data.
#include <ecology/conservation/planning.hpp>
#include <ecology/occupancy/dynamic.hpp>
#include <array>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
auto table(const char* path, const char* header) {
  std::ofstream file(path);
  file.exceptions(std::ios::badbit | std::ios::failbit);
  file << std::setprecision(15) << header << '\n';
  return file;
}

void monitoring() {
  using namespace ecology::occupancy;
  // Initial occupancy .60 is the equilibrium of the two transition rates.
  constexpr std::size_t n = 320;
  constexpr std::array effort{5, 5, 4, 3, 2, 1, 1, 2, 3, 4, 5, 4, 2, 1};
  std::mt19937 rng(2026);
  auto draw = [&](unsigned threshold) { return rng() % 1000 < threshold; };
  std::vector<SiteVisits> data;
  std::array<int, effort.size()> actual{};
  for (int visits : effort)
    data.emplace_back(n, visits);
  for (std::size_t i = 0; i < n; ++i) {
    bool occupied = draw(600);
    for (std::size_t t = 0; t < data.size(); ++t) {
      if (t) occupied = draw(occupied ? 860 : 210);
      actual[t] += occupied;
      for (std::size_t j = 0; j < data[t].visits; ++j)
        data[t](i, j) = occupied && draw(320);
    }
  }

  const Survey model(std::move(data));
  const auto fit = model.fit();
  if (!fit.converged || !fit.information_positive) throw std::runtime_error("occupancy fit did not converge");
  const double p = probability(fit.theta[3]);
  const auto state = model.smooth(fit.theta);
  auto out = table("occupancy.csv", "season,effort,naive,expected,smoothed,truth,lower,upper,p");
  for (std::size_t t = 0; t < state.size(); ++t) {
    const auto& s = state[t];
    const double detected = s.predicted * (1 - std::pow(1 - p, effort[t]));
    const double truth = static_cast<double>(actual[t]) / n;
    out << t + 1 << ',' << effort[t] << ',' << s.naive << ',' << detected << ',' << s.smoothed_mean << ',' << truth << ','
        << s.lower << ',' << s.upper << ',' << p << '\n';
  }
}

void restoration() {
  using namespace ecology::conservation;
  // Same experiment as domains/ecology/conservation/tests/planning_reference.py.
  const Landscape land({{12., 2.}, {8., 2.}, {15., 1.}},
                       {{4, {{10, 0, 9}, {5, 0, 7}, {2, 0, 5}}},
                        {5, {{7, 1, 8}, {7, 1, 8}, {6, 1, 7}}},
                        {4, {{2, 5, 3}, {0, 2, 1}, {1, 2, 2}}},
                        {3, {{0, 3, 4}, {0, 4, 3}, {0, 3, 4}}},
                        {2, {{3, 1, 1}, {4, 0, 1}, {5, 0, 1}}},
                        {5, {{1, 6, 2}, {1, 6, 2}, {1, 5, 2}}},
                        {3, {{2, 0, 6}, {2, 1, 6}, {1, 1, 6}}},
                        {2, {{2, 0, 1}, {3, 1, 2}, {0, 2, 1}}}},
                       {.6, .25, .15});
  auto curve = table("conservation.csv", "budget,criterion,first,second,third,mean,worst");
  for (Cost budget = 4; budget <= 16; ++budget) {
    for (auto c : {Criterion::mean, Criterion::worst}) {
      const auto best = land.optimize(budget, c);
      if (!best.complete || best.cost > budget) throw std::runtime_error("incomplete or infeasible conservation plan");
      if (budget == 8 && std::abs(best.worst - (c == Criterion::mean ? 22. / 75 : 41. / 75)) > 1e-12)
        throw std::runtime_error("unexpected conservation score");
      curve << budget << ',' << (c == Criterion::mean ? 0 : 1);
      for (auto x : best.scores)
        curve << ',' << x;
      curve << ',' << best.mean << ',' << best.worst << '\n';
    }
  }
}
} // namespace

int main() {
  monitoring();
  restoration();
}
