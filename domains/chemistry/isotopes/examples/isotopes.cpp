// Run without arguments for the nitrate doublet, or via reference.py for the public cases.
#include <chemistry/isotopes/observation.hpp>
#include <chemistry/isotopes/ratios.hpp>

#include <array>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace {
using namespace chemistry::isotopes;

void doublet() {
  const Composition nitrate{{element(7), element(8, 3)}, -1};
  const auto pattern = fine(nitrate, {1});
  const auto coarse = nominal(nitrate, 1);
  const auto& m1 = coarse.peaks.at(1);
  std::cout << "Nitrate nominal 63 centroid " << m1.centroid << ", within-bin SD " << std::sqrt(m1.variance) << '\n';
  for (const auto& p : pattern.peaks)
    if (p.nominal == 63) std::cout << "  m/z " << mz(p.mass, -1) << "   probability " << p.probability << '\n';
  const auto nitrogen = fine({{element(7, 1, 15), element(8, 3, 16)}, -1});
  const auto oxygen = fine({{element(7, 1, 14), element(8, 2, 16), element(8, 1, 17)}, -1});
  const double lower = nitrogen.peaks.front().mass, upper = oxygen.peaks.front().mass;
  const std::array edges{62., std::midpoint(lower, upper), 64.};
  for (double r : {1000., 5000., 45000.}) {
    const auto a = observe(nitrogen, edges, {r});
    const auto b = observe(oxygen, edges, {r});
    // A deterministic illustration at 30% oxygen with 1000 total counts.
    const auto n = static_cast<std::uint64_t>(std::llround(1000 * (.7 * a.probabilities[0] + .3 * b.probabilities[0])));
    const std::array<std::uint64_t, 2> counts{n, 1000 - n};
    const auto m = mixture(a.probabilities, b.probabilities, counts);
    std::cout << "R " << r << "  separation " << m.total_variation << "  oxygen fraction " << m.second.value()
              << "  profile interval [" << m.lower << ", " << m.upper << "]\n";
  }
}

void caffeine() {
  // C8H10N4O2 + a specified light H, with one electron removed.
  const Composition ion{{element(6, 8), element(1, 10), element(7, 4), element(8, 2), element(1, 1, 1)}, 1};
  const auto peaks = fine(ion, {1 - 1.e-9});
  if (peaks.stop != Stop::coverage) throw std::runtime_error("incomplete caffeine coverage");
  for (const auto& p : peaks.peaks) {
    std::cout << "fine " << p.nominal << ' ' << p.mass << ' ' << p.probability;
    for (int k : p.counts)
      std::cout << ' ' << k;
    std::cout << '\n';
  }
  for (const auto& p : nominal(ion, 7).peaks)
    std::cout << "nominal " << p.nominal << ' ' << p.centroid << ' ' << p.probability << ' ' << p.variance << '\n';
}

void noble_gas() {
  for (int z : {36, 54}) {
    const auto pattern = nominal({{element(z)}, 1}, 16);
    std::vector<double> measured;
    for (const auto& p : pattern.peaks) {
      int element_number, nominal_number;
      double y;
      if (!(std::cin >> element_number >> nominal_number >> y) || z != element_number || p.nominal != nominal_number ||
          !(y >= 0 && std::isfinite(y)))
        throw std::invalid_argument("expected a singly charged peak for each isotope");
      measured.push_back(y);
    }
    const double total = std::accumulate(measured.begin(), measured.end(), 0.);
    if (!(total > 0 && std::isfinite(total))) throw std::invalid_argument("invalid total intensity");
    double distance = 0, shift = 0;
    for (std::size_t j = 0; j < measured.size(); ++j) {
      const auto& p = pattern.peaks[j];
      const double error = measured[j] / total - p.probability;
      distance += .5 * std::abs(error);
      shift += error * p.nominal;
    }
    std::cout << z << ' ' << distance << ' ' << shift << '\n';
  }
}

void paired() {
  for (int j = 0; j < 3; ++j) {
    int n;
    if (!(std::cin >> n) || n < 3 || n > 1000) throw std::invalid_argument("expected method comparison rows");
    std::vector<Pair> pairs;
    double average = 0;
    for (int k = 0; k < n; ++k) {
      Pair r;
      if (!(std::cin >> r.x.value >> r.y.value >> r.x.sd >> r.y.sd)) throw std::invalid_argument("invalid paired data");
      average += (r.y.value - r.x.value) / n;
      pairs.push_back(r);
    }
    const auto fit = calibrate(pairs);
    if (!fit.converged) throw std::runtime_error("York fit did not converge");
    std::cout << n << ' ' << average << ' ' << fit.intercept << ' ' << fit.slope << ' ' << fit.variance_intercept << ' '
              << fit.variance_slope << ' ' << fit.covariance << ' ' << fit.chi_square / (n - 2) << '\n';
  }
  for (int i = 0; i < 24; ++i) {
    Pair r;
    if (!(std::cin >> r.x.value >> r.y.value)) throw std::invalid_argument("expected oxygen deltas");
    std::cout << anomaly(r, .52, Scale::linear).value << '\n';
  }
}
} // namespace

int main(int argc, char** argv) try {
  std::cout << std::setprecision(17);
  if (argc == 1) {
    doublet();
    return 0;
  }
  if (argc != 2) return 2;
  const std::string_view mode = argv[1];
  if (mode == "--caffeine") {
    caffeine();
    return 0;
  }
  if (mode == "--noble")
    noble_gas();
  else if (mode == "--pairs")
    paired();
  else
    return 2;
  std::cin >> std::ws;
  if (!std::cin.eof()) throw std::invalid_argument("surplus measurements");
  return 0;
} catch (const std::exception& e) {
  std::cerr << e.what() << '\n';
  return 1;
}
