// Three changes in five-year mean levels for each complete historical
// stress trajectory. See tests/baltimore.py for the archive reader.
#include <policy/pathways/audit.hpp>
#include <policy/pathways/capacity.hpp>

#include <array>
#include <iomanip>
#include <iostream>
#include <stdexcept>

int main() {
  using namespace policy::pathways;
  std::array<Values, 3> load;
  while (std::cin >> std::ws && !std::cin.eof()) {
    for (auto& period : load) {
      double x;
      if (!(std::cin >> x)) throw std::invalid_argument("expected three changes per trajectory");
      period.push_back(x);
    }
  }
  const auto n = load.front().size();
  if (!n) throw std::invalid_argument("expected pressure trajectories");
  std::cout << std::setprecision(15);
  for (bool robust : {false, true}) {
    const Risk risk = robust ? Risk{.025, .25, .25} : Risk{};
    const auto model = capacity_model({Values(n, 1. / n),
                                       {{20, 0, 0}, {55, 6, 15}, {105, 6, 15}},
                                       {{load[0], .45, 25, 1, false, Monitor{30, .85, .85, 1, .4}, risk},
                                        {load[1], .45, 25, 1, false, Monitor{50, .85, .85, 1, .4}, risk},
                                        {load[2], .45, 25, 1, false, {}, risk}},
                                       13,
                                       risk});
    const auto result = solve(model);
    if (!robust) {
      const auto info = information(model);
      std::cout << "information " << info.blind.score.mean << ' ' << info.adaptive.score.mean << ' ' << info.perfect_loss
                << '\n';
    }
    for (const auto& [name, cap] :
         std::array{std::pair{"free", 1.}, std::pair{"limited", .065}, std::pair{"reliable", 0.}}) {
      const auto policy = result.best(cap).value();
      const auto assessment = audit(model, policy.rule);
      const auto& x = assessment.score;
      std::cout << (robust ? "nested_" : "nominal_") << name << ' ' << x.risk << ' ' << x.worst_failure << ' ' << x.mean
                << ' ' << x.failure << ' ' << x.mean_spend << '\n';
      std::cout << (robust ? "nested_" : "nominal_") << name << "_actions";
      for (const auto& visit : assessment.visits)
        std::cout << ' ' << visit.action;
      std::cout << '\n';
    }
  }
}
