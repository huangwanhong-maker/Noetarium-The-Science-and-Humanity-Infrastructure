// Input and independent replay in mixtures.py. Training uses only sample 1g.
#include <chemistry/powder/composition.hpp>
#include <array>
#include <iomanip>
#include <iostream>

namespace {
using namespace chemistry::powder;
constexpr std::size_t n = 7251, first = 500, end = 4751;
const Vector weighed{31.37, 34.21, 34.42}; // corundum, zincite, fluorite

Vector noise(const Vector& counts) {
  Vector sd;
  for (std::size_t i = first; i < end; ++i) sd.push_back(std::sqrt(std::max(1., counts[i])));
  return sd;
}

void print(const Vector& v) {
  for (double x : v) std::cout << ' ' << x;
}

void analyze(const std::vector<Vector>& library, const std::array<Vector, 9>& scans, std::size_t radius) {
  const Window w{first, end, radius, 4};
  const auto standard = fit(scans[6], library, w);
  const auto sd = noise(scans[6]);
  for (std::size_t i = 0; i < scans.size(); ++i) {
    const auto result = i == 6 ? standard : fit(scans[i], library, w);
    std::cout << "fit " << radius << ' ' << i << ' ' << result.relative_residual;
    print(result.amplitudes);
    print(result.shifts);
    print(result.background);
    std::cout << '\n';
    if (i != 6 && i != 8) {
      const auto composition = quantify(result, standard, weighed, noise(scans[i]), sd, 100);
      std::cout << "mass " << radius << ' ' << i << ' ' << composition.on_knot;
      print(composition.mass);
      print(composition.independent.a);
      print(composition.paired_blocks.a);
      std::cout << '\n';
    }
    std::cout << "pattern " << radius << ' ' << i;
    print(result.fitted);
    std::cout << '\n';
  }
}
} // namespace

int main() try {
  std::vector<Vector> library(3, Vector(n));
  std::array<Vector, 9> scans;
  for (auto& v : scans) v.resize(n);
  auto read = [](double& x) {
    if (!(std::cin >> x) || !std::isfinite(x) || x < 0) throw std::invalid_argument("expected finite intensities");
  };
  for (std::size_t i = 0; i < n; ++i) {
    for (auto& v : library) read(v[i]);
    for (auto& v : scans) read(v[i]);
  }
  std::cin >> std::ws;
  if (!std::cin.eof()) throw std::invalid_argument("surplus input");
  std::cout << std::setprecision(17);
  analyze(library, scans, 0);
  analyze(library, scans, 5);
} catch (const std::exception& error) {
  std::cerr << error.what() << '\n';
  return 1;
}
