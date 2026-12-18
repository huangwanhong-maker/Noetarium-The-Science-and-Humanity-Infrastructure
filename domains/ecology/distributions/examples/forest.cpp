#include <ecology/distributions/intensity.hpp>
#include <ecology/distributions/spatial.hpp>

#include <array>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <string>

namespace {
using namespace ecology::distributions;
constexpr double area = .0025; // hectares
constexpr Rectangle window{0, 0, 1000, 500};
constexpr int rows = 100, cols = 200, n = rows * cols;
struct Site {
  Point p;
  double elevation, slope, effort;
  unsigned int count, sampled;
};
int index(Point p) {
  if (!window.contains(p)) throw std::invalid_argument("outside plot");
  return int(p.x / 5) + cols * int(p.y / 5);
}
Vector features(const Site& s, int mode) {
  Vector x{1.};
  if (mode == 0) return x;
  const auto h = (s.elevation - 140) * .1, g = (s.slope - .05) * 20;
  x.push_back(h);
  x.push_back(g);
  if (mode >= 2) x.insert(x.end(), {h * h, h * g, g * g});
  if (mode >= 3)
    for (int j : {125, 375})
      for (int i : {125, 375, 625, 875}) {
        const auto r = std::hypot(s.p.x - i, s.p.y - j) / 120;
        x.push_back(std::exp(-.5 * r * r));
      }
  return x;
}
std::vector<Cell> design(std::span<const Site> sites, int mode, int sample) {
  std::vector<Cell> result;
  for (const auto& s : sites) {
    auto x = features(s, mode);
    if (sample) x.erase(x.begin()); // remove scale from the conditional experiment
    result.push_back({std::move(x), area * (sample == 3 ? s.effort : 1.), sample >= 2 ? s.sampled : s.count,
                      sample ? Survey::conditional : Survey::count, 0,
                      static_cast<std::size_t>(int(s.p.x / 50) + 20 * int(s.p.y / 50))});
  }
  return result;
}
Fit train(std::span<const Cell> data, int mode) {
  Vector start(data.front().x.size(), 0.);
  if (data.front().survey == Survey::count) start[0] = std::log(70.);
  Options opt;
  opt.tolerance = 2e-10;
  if (mode == 3) {
    opt.penalty.resize(start.size());
    std::fill(opt.penalty.begin() + 6, opt.penalty.end(), 3.);
  }
  return fit(data, start, opt);
}
void model(int id, int experiment, const Fit& result) {
  std::cout << "model " << id << " " << experiment << " " << result.log_likelihood;
  for (double x : result.beta)
    std::cout << " " << x;
  for (double x : result.inverse.a)
    std::cout << " " << x;
  for (double x : result.sandwich.value().a)
    std::cout << " " << x;
  std::cout << "\n";
}
void pairs(int id, const std::vector<Point>& trees, std::span<const Cell> cells, const Fit& result) {
  std::vector<Stem> points;
  for (auto xy : trees)
    points.push_back({xy, expected_count(result, cells[index(xy)].x, .0001)});
  auto k = clustering(window, points, std::array{5., 10., 20., 40., 80.}, Reference::fixed_total);
  for (auto r : k)
    std::cout << "pairs " << id << " " << r.radius << " " << r.pairs << " " << r.k << " " << r.centered_l << "\n";
}
void scores(int id, const std::vector<Cell>& cells, const std::vector<Point>& centers) {
  for (int split = 0; split < 3; ++split)
    for (int j = 0; j < 5; ++j) {
      Split fold;
      if (split == 0) {
        for (int i = 0; i < n; ++i)
          ((2 * (i % cols) + i / cols) % 5 == j ? fold.test : fold.train).push_back(i);
      } else
        fold = holdout(centers, {200. * j, 0, 200. * (j + 1), 500}, split == 1 ? 0 : 50);
      std::vector<Cell> train_set, test;
      for (auto i : fold.train)
        train_set.push_back(cells[i]);
      for (auto i : fold.test)
        test.push_back(cells[i]);
      auto estimate = train(train_set, id);
      auto report = assess(estimate, test);
      std::cout << "score " << id << " " << split << " " << j << " " << train_set.size() << " " << test.size() << " "
                << report.observed << " " << report.expected.value() << " " << report.deviance.value() << " "
                << report.allocation_gain << "\n";
    }
}
} // namespace

int main() {
  std::cout << std::setprecision(17);
  std::vector<Site> data;
  std::vector<Point> centers, trees;
  for (int i = 0; i < n; ++i) {
    Site s{};
    s.p = {5 * (i % cols) + 2.5, 5 * (i / cols) + 2.5};
    if (!(std::cin >> s.elevation >> s.slope >> s.effort)) return 1;
    data.push_back(s);
    centers.push_back(s.p);
  }
  Point p{};
  unsigned sampled;
  while (std::cin >> p.x >> p.y >> sampled) {
    auto& site = data[index(p)];
    ++site.count;
    site.sampled += sampled;
    trees.push_back(p);
  }
  if (!std::cin.eof()) return 1;
  for (int mode = 0; mode <= 3; ++mode) {
    auto cells = design(data, mode, 0);
    auto result = train(cells, mode);
    model(mode, 0, result);
    pairs(mode, trees, cells, result);
    scores(mode, cells, centers);
  }
  for (int experiment : {1, 2, 3}) {
    auto cells = design(data, 1, experiment);
    model(1, experiment, train(cells, 1));
  }
}
