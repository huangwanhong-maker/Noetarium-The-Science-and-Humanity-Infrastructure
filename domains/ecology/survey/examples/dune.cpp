// Input from dune.py. Treat the reference plots as a closed frame.
// Detection probabilities and integer effort costs are sensitivity inputs.
#include <ecology/survey/design.hpp>
#include <ecology/survey/risk.hpp>

#include <iostream>
#include <iomanip>

using namespace ecology::survey;

namespace {
struct Study {
  std::vector<Frame> pooled{3, Frame(1)}, stratified{3, Frame(4)};
  std::vector<Feature> rare;
  const std::vector<Feature> taxa = species(30);
  Study() {
    std::vector<int> count(taxa.size());
    for (int i = 0; i < 20; ++i) {
      std::size_t h;
      if (!(std::cin >> h) || h >= 4) throw std::runtime_error("missing group");
      std::vector<Plot> sites{{{}, 1}, {{}, .9}, {{}, .9}};
      for (auto& x : count) {
        int c;
        if (!(std::cin >> c) || c < 0 || c > 9) throw std::runtime_error("invalid cover class");
        x += c > 0;
        sites[0].detection.push_back(c > 0 ? 1 : 0);
        sites[1].detection.push_back(c > 0 ? .6 : 0);
        sites[2].detection.push_back(c > 0 ? (c <= 2 ? .35 : .85) : 0);
      }
      for (std::size_t m = 0; m < 3; ++m) {
        pooled[m][0].push_back(sites[m]);
        stratified[m][h].push_back(sites[m]);
      }
    }
    for (std::size_t i = 0; i < count.size(); ++i)
      if (count[i] == 1) rare.push_back({{i}});
    if (rare.size() != 3) throw std::runtime_error("unexpected number of singletons");
  }
};
void curve(const Study& s) {
  for (int m = 0; m < 3; ++m)
    for (std::size_t visits = 1; visits <= (m ? 2u : 1u); ++visits) {
      const auto& f = s.pooled[m];
      for (std::size_t k = 0; k <= 20; ++k) {
        const Plan plan{{k, visits}};
        const auto result = assess(f, s.taxa, plan);
        const auto list = recovery(f, s.rare, plan);
        std::cout << "curve " << m << ' ' << visits << ' ' << k << ' ' << result.mean << ' ' << result.site_variance << ' '
                  << result.observation_variance << ' ' << list.all() << ' ' << 1 - list.detected_count[0] << '\n';
      }
    }
}
void optimize(const Study& s) {
  const std::vector<Frame> scenarios{s.stratified[1], s.stratified[2]};
  for (int policy = 0; policy < 3; ++policy) {
    Menu choices(4);
    for (std::size_t h = 0; h < 4; ++h)
      for (std::size_t k = 1; k <= scenarios[0][h].size(); ++k)
        for (std::size_t visits = 1; visits <= (policy ? 2u : 1u); ++visits)
          choices[h].push_back({{k, visits}, k * (2 + visits)});
    std::vector<double> floor(s.taxa.size());
    if (policy == 2)
      for (const auto& a : s.rare)
        floor[a.taxa[0]] = .35;
    for (std::size_t budget = 12; budget <= 80; budget += 4) {
      const auto result = allocate(scenarios, s.taxa, choices, budget, floor);
      std::cout << "plan " << policy << ' ' << budget << ' ' << result.within_budget << ' ' << result.feasible;
      if (result.optimum) {
        const auto& a = *result.optimum;
        std::cout << ' ' << a.cost;
        for (auto e : a.plan)
          std::cout << ' ' << e.plots << ' ' << e.visits;
        for (const auto& frame : scenarios) {
          const auto moments = assess(frame, s.taxa, a.plan);
          const auto dist = recovery(frame, s.rare, a.plan);
          std::cout << ' ' << moments.mean << ' ' << moments.variance() << ' ' << dist.all();
        }
      }
      std::cout << '\n';
    }
  }
}
} // namespace
int main() {
  std::cout << std::setprecision(16);
  const Study data;
  curve(data);
  optimize(data);
}
