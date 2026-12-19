#include <ecology/connectivity/corridors.hpp>
#include <array>
#include <iomanip>
#include <iostream>

namespace {
using namespace ecology::connectivity;
constexpr std::size_t width = 33, height = 22, size = width * height;
struct Cover {
  double forest, developed, water, woody;
};
using Map = std::array<Cover, size>;

Crossing scenario(const Map& cover, int id) {
  const bool reverse = id == 3;
  ResistanceGrid r{width, height, 1, {}, id != 2};
  std::vector<double> start(size);
  std::vector<std::size_t> goals;
  for (std::size_t j = 0; j < size; ++j) {
    const auto [forest, developed, water, woody] = cover[j];
    const double habitat = forest + (id >= 2 ? woody : 0);
    r.resistance.push_back(.18 + .82 * (1 - habitat) + 2.5 * developed + 1.5 * water);
    if (forest <= .5) continue;
    if (j % width == (reverse ? width - 1 : 0)) start[j] = forest;
    if (j % width == (reverse ? 0 : width - 1)) goals.push_back(j);
  }
  double total = std::accumulate(start.begin(), start.end(), 0.);
  if (!(total > 0)) throw std::invalid_argument("no forest origins");
  for (double& x : start)
    x /= total;
  return {movement(r, std::move(start), std::move(goals), reverse ? 48 : 72, id >= 2), std::array{.14, .44, .14, .28}[id]};
}

void row(const char* label, int id, const std::vector<double>& v) {
  std::cout << label << " " << id;
  for (auto x : v)
    std::cout << " " << x;
  std::cout << "\n";
}

void run(const Map& cover) {
  std::vector<Improvement> proposals;
  for (std::size_t i = 0; i < height; i += 2)
    proposals.push_back({{width * i + 16, width * (i + 1) + 16}, .65, 1});
  const std::vector<Crossing> design = {scenario(cover, 0), scenario(cover, 1), scenario(cover, 2)};
  const auto chosen = compare_corridors(design, proposals, 2);
  auto mask = chosen.plans[chosen.minimax].mask;
  std::cout << "choice 0 " << chosen.plans[chosen.robust].mask << " " << mask << "\n";
  for (const auto& plan : chosen.plans)
    std::cout << "plan " << plan.mask << " " << plan.gain[0] << " " << plan.gain[1] << " " << plan.gain[2] << " "
              << plan.floor << " " << plan.regret << "\n";
  auto test = scenario(cover, 3);
  auto evaluation = compare_corridors({test}, proposals, 2);
  for (const auto& plan : evaluation.plans)
    std::cout << "test " << plan.mask << " " << plan.gain[0] << "\n";
  for (int i = 0; i < 4; ++i) {
    const auto& trial = i == 3 ? test : design[i];
    const auto& p = trial.proposal;
    std::vector<double> reward;
    for (const auto& e : p.moves)
      reward.push_back(e.to % width == 16 && ((mask >> (e.to / width / 2)) & 1u) ? e.cost : 0);
    const auto path = passage(p, trial.beta, reward).value();
    row("summary", i,
        {path.log_mass, path.steps, path.cost, path.cost_variance, path.reward, path.reward_variance, path.covariance,
         log_arrival(p, 0)});
    row("visits", i, path.visits);
    row("times", i, path.first_hit);
    std::vector<double> probabilities;
    for (const auto& action : proposals)
      probabilities.push_back(contact(p, trial.beta, action.sites).value());
    row("touch", i, probabilities);
  }
}
} // namespace
int main() try {
  std::cout << std::setprecision(17);
  Map cover{};
  for (auto& x : cover) {
    if (!(std::cin >> x.forest >> x.developed >> x.water >> x.woody) ||
        !(x.forest >= 0 && x.developed >= 0 && x.water >= 0 && x.woody >= 0 &&
          x.forest + x.developed + x.water + x.woody <= 1 + 1e-12))
      throw std::invalid_argument("invalid cover fractions");
  }
  run(cover);
} catch (const std::exception& e) {
  std::cerr << e.what() << "\n";
  return 1;
}
