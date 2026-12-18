// Hypothetical regional preparedness. Inputs are 16 joint frequencies
// from the paired historical records, never independent marginal draws.
#include <policy/commitment/solver.hpp>

#include <array>
#include <iomanip>
#include <iostream>

namespace {
using namespace policy::commitment;
namespace pa = policy::pathways;

struct Option {
  std::string name;
  int a, b;
  double price;
  pa::Units units;
};
const std::array<Option, 6> options{{{"none", 0, 0, 0., 0},
                                     {"A1", 1, 0, 1.35, 1},
                                     {"B1", 0, 1, 1.35, 1},
                                     {"A2", 2, 0, 1.8, 2},
                                     {"B2", 0, 2, 1.8, 2},
                                     {"both", 1, 1, 2.6, 3}}};

Problem problem(const Values& prior, double radius, double cap, bool observe) {
  pa::Stage early, late;
  // Distinct actions, resource charges and losses for the reporting channels.
  for (int test = 0; test < (observe ? 4 : 1); ++test) {
    pa::Test reading;
    if (test) {
      const std::size_t count = test == 3 ? 4 : 2;
      for (std::size_t j = 0; j < count; ++j)
        reading.signals.push_back(std::to_string(j));
      for (std::size_t s = 0; s < 16; ++s) {
        const auto y = test == 1 ? s / 8 : test == 2 ? (s / 4) % 2 : s / 4;
        reading.likelihood.emplace_back(count, 0.)[y] = 1.;
      }
    }
    early.actions.push_back({"report " + std::to_string(test),
                             0,
                             0,
                             pa::Units(test > 0),
                             Values(16, test == 3 ? .2
                                        : test    ? .1
                                                  : 0.),
                             {},
                             reading});
  }
  Guard a{"A shortfall", cap, {Rows(early.actions.size(), Values(16)), {}}, Accumulation::any};
  Guard b = a;
  b.name = "B shortfall";
  for (auto& option : options) {
    Values loss;
    auto& first = a.values[1].emplace_back();
    auto& second = b.values[1].emplace_back();
    for (int s = 0; s < 16; ++s) {
      const int remaining_a = std::max(0, s / 8 + (s / 2) % 2 - option.a);
      const int remaining_b = std::max(0, (s / 4) % 2 + s % 2 - option.b);
      loss.push_back(option.price + 4. * (remaining_a + remaining_b));
      first.push_back(remaining_a > 0);
      second.push_back(remaining_b > 0);
    }
    late.actions.push_back({option.name, 0, 0, option.units, loss, {}, {}});
  }

  Laws laws(16);
  laws.variation = policy::robustness::Variation{prior, radius};
  Values both(16);
  double share = 0;
  for (std::size_t i = 3; i < prior.size(); i += 4) {
    both[i] = 1;
    share += prior[i];
  }
  laws.constraints.push_back({both, share - .035, share + .035});
  return {pa::Model{prior, {early, late}, {}, 0, 3}, laws, {a, b}};
}

void print(const Search& r) {
  const auto& answer = r.best.value();
  const auto& report = answer.audit;
  std::cout << " " << report.loss.adverse.value << " " << r.lower_bound << " " << report.loss.nominal;
  for (const auto& g : report.guards)
    std::cout << " " << g.adverse.value;
  std::cout << " " << report.peak_spend << " " << r.cuts << " " << r.branches << " " << answer.rules.size();
  for (const auto& [w, rule] : answer.rules) {
    std::cout << " " << w << " " << rule->action;
    for (const auto& response : rule->after)
      std::cout << " " << response->action;
  }
  std::cout << "\n";
}
} // namespace

int main() {
  Values p(16);
  for (auto& value : p)
    if (!(std::cin >> value)) throw std::invalid_argument("expected sixteen scenario frequencies");
  std::cout << std::setprecision(17);
  for (auto radius : {0., .08})
    for (auto cap : {.25, .35})
      for (bool observe : {false, true}) {
        const auto q = problem(p, radius, cap, observe);
        const auto r = solve(q);
        for (bool lottery : {false, true}) {
          std::cout << radius << " " << cap << " " << observe << " " << lottery;
          if (lottery)
            print(solve(q, Choice::lottery));
          else
            print(r);
        }
      }
}
