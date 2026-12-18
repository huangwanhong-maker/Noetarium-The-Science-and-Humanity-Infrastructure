#include <astronomy/localization/followup.hpp>
#include <astronomy/localization/volume.hpp>
#include <array>
#include <iomanip>
#include <iostream>

namespace {
using namespace astronomy::localization;
Posterior read() {
  std::size_t n;
  if (!(std::cin >> n) || n > 1000000) throw std::invalid_argument("map size");
  std::vector<Tile> rows;
  for (std::size_t j = 0; j < n; ++j) {
    Index code;
    double density, mu, sigma, norm;
    if (!(std::cin >> code >> density >> mu >> sigma >> norm)) throw std::invalid_argument("short sky map");
    Tile t{Cell(code), density};
    if (norm > 0) {
      t.distance.emplace(mu, sigma);
      if (std::abs(t.distance->log_normalization() - std::log(norm)) > 2.e-6)
        throw std::invalid_argument("distance normalization");
    } else if (norm != 0 || mu != 0 || sigma != 0)
      throw std::invalid_argument("distance sentinel");
    rows.push_back(t);
  }
  return Posterior(std::move(rows));
}
void report(const Posterior& sky, unsigned id) {
  const double deg = std::numbers::pi / 180;
  const auto& host = sky.locate(astronomy::large_scale_structure::SkyPosition{197.450341598 * deg, -23.3814675445 * deg});
  auto rank = sky.rank(host.density);
  const auto all = Coverage::sky();
  const auto rad = sky.radial(all);
  auto shell = sky.shell(all, 30, 50);
  std::cout << "map " << id << " " << sky.order() << " " << sky.initial_mass() << " " << host.cell.uniq() << " "
            << rank.above << " " << rank.through << " " << rank.area_above / (deg * deg) << " "
            << rank.area_through / (deg * deg) << " " << rad.represented << " " << rad.unknown << " " << rad.mean << " "
            << rad.sd << " " << shell.lower << " " << shell.upper;
  for (auto p : {.5, .9}) {
    auto c = sky.credible(p);
    std::cout << " " << c.area(p) / (deg * deg) << " " << sky.mass(sky.region(c.density));
  }
  const auto& d = host.distance.value();
  for (auto p : {.05, .5, .95})
    std::cout << " " << d.quantile(p);
  auto vol = credible_volume(sky, .9);
  std::cout << " " << vol.mass << " " << vol.volume << " " << vol.log_threshold;
  std::cout << "\n";
}

void followup(const Posterior& sky, unsigned id, const std::vector<Visit>& visits) {
  auto inputs = Campaign(sky, visits);
  for (unsigned k : {1u, 2u}) {
    auto best = inputs.optimize(3, k);
    std::cout << "best " << id << " " << k << " " << best.visits << " " << best.detection.lower << " "
              << best.detection.upper << " " << best.optimistic << " " << best.enumerated << "\n";
  }
  for (int j = 0; j < 343; ++j) {
    Index mask = 0;
    int x = j;
    for (int slot = 0; slot < 3; ++slot) {
      if (x % 7) mask |= Index{1} << (slot * 6 + x % 7 - 1);
      x /= 7;
    }
    auto a = inputs.evaluate(mask, 1), b = inputs.evaluate(mask, 2);
    std::cout << "plan " << id << " " << mask << " " << a.lower << " " << a.upper << " " << b.lower << " " << b.upper
              << "\n";
  }
}
} // namespace

int main() {
  std::cout << std::setprecision(17);
  std::vector<Posterior> maps;
  for (unsigned i = 0; i < 4; ++i)
    maps.push_back(read());
  std::vector<Coverage> masks;
  for (unsigned j = 0; j < 6; ++j) {
    std::size_t n;
    if (!(std::cin >> n) || n > 10000) return 1;
    std::vector<Cell> cells;
    for (std::size_t i = 0; i < n; ++i) {
      Index pixel;
      if (!(std::cin >> pixel)) return 1;
      cells.push_back(Cell::nested(7, pixel));
    }
    masks.emplace_back(cells);
  }
  std::vector<Visit> visits;
  for (unsigned j = 0; j < 3; ++j)
    for (auto& f : masks)
      visits.push_back({f, std::array{48., 42., 36.}[j], std::array{.83, .90, .77}[j], j});
  for (unsigned i = 0; i < 4; ++i) {
    report(maps[i], i);
    followup(maps[i], i, visits);
    for (unsigned j = 0; j < i; ++j) {
      auto r = compare(maps[j], maps[i]);
      std::cout << "pair " << j << " " << i << " " << r.overlap << " " << r.affinity << " " << r.js << "\n";
    }
  }
}
