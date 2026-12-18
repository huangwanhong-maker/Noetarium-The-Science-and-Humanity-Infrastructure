// Plates 26 and 27. Harmonic vibrational overlaps and a periodic Green potential.
#include <molecular_science/spectra/vibronic.hpp>
#include <physis/geometry/flat_torus.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <fstream>
#include <iomanip>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace {
using std::numbers::pi;

auto csv(const char* path, const char* labels) {
  std::ofstream out(path);
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out << std::setprecision(16) << labels << '\n';
  return out;
}

void check(bool test, const char* message) {
  if (!test) throw std::runtime_error(message);
}

void vibronic() {
  using namespace molecular_science::spectra;
  // Water ionization model of Wang et al., PRX 10, 021060 (2020), Table II.
  // See spectra/vibronic.md for the angle convention and ezSpectrum comparison.
  constexpr double angle = -.16598; // radians
  calx::linalg::Matrix u(2);
  u(0, 0) = u(1, 1) = std::cos(angle);
  u(1, 0) = std::sin(angle);
  u(0, 1) = -u(1, 0);
  const double scale = molecular_science::geometry::bohr_nm * std::sqrt(9.1093837139e-31 / 1.66053906892e-27);
  std::vector<double> shift(2);
  for (int i = 0; i < 2; ++i) shift[i] = -scale * (5.05 * u(i, 0) + 49.47 * u(i, 1));
  const Duschinsky model{{3830.91, 1649.27}, {2619.09, 1602.85}, u, shift};

  // Only the squared vibrational overlaps and offsets from 0–0 enter the plot.
  const auto band = FranckCondon(model).absorption(1., {{1., 0., 0.}}, {0, 48});
  check(band.final.size() == 1225 && std::abs(band.captured_probability - 1.) < 2e-12,
        "Franck-Condon basis is incomplete");
  auto lines = csv("water.csv", "stretch,bend,offset_cm,probability");
  auto profile = csv("progressions.csv", "offset_cm,zero,one,many,sigma_cm");
  constexpr double sigma = 260., step = 20.; // cm^-1, illustrative Gaussian resolution
  constexpr int left = -100, right = 3000;
  std::vector<std::array<double, 3>> density(right - left + 1);
  double maximum = 0.;
  for (std::size_t j = 0; j < band.final.size(); ++j) {
    const auto& state = band.final[j];
    const unsigned s = state.quanta[0], b = state.quanta[1];
    const double offset = state.excitation_cm, p = band.at(0, j).franck_condon;
    check(p >= 0. && std::abs(offset - (2619.09 * s + 1602.85 * b)) < 1e-8,
          "invalid water progression");
    maximum = std::max(p, maximum);
    lines << s << ',' << b << ',' << offset << ',' << p << '\n';
    for (int i = left; i <= right; ++i) {
      const double t = (i * step - offset) / sigma;
      density[i - left][std::min(2u, s)] += p * std::exp(-.5 * t * t) / (std::sqrt(2 * pi) * sigma);
    }
  }
  const double peak = band.transition(std::array{0u, 0u}, std::array{1u, 8u}).franck_condon;
  check(maximum == peak && std::abs(peak - .0592) < 6e-5, "water reference peak changed");
  double integral = 0.;
  for (int i = left; i <= right; ++i) {
    const auto& d = density[i - left];
    profile << i * step << ',' << d[0] << ',' << d[1] << ',' << d[2] << ',' << sigma << '\n';
    integral += step * (d[0] + d[1] + d[2]);
  }
  check(std::abs(integral - 1.) < 1e-8, "lost probability during Gaussian broadening");
}

void green() {
  using physis::geometry::FlatTorus;
  using C = FlatTorus::Complex;
  auto field = csv("green.csv", "model,x,y,potential");
  auto points = csv("critical.csv", "model,x,y,minimum,potential,determinant");
  for (int model = 0; model < 2; ++model) {
    const C tau = model ? C(.5, std::sqrt(.75)) : C(0., 1.);
    const C a = 1. / std::sqrt(tau.imag()), b = a * tau;
    const FlatTorus torus(a, b);
    check(std::abs(torus.area() - 1.) < 1e-14, "torus area changed");

    // Average horizontally over a period, then integrate the quadratic mean by Gauss quadrature.
    double mean = 0.;
    for (double side : {-1., 1.})
      for (int k = 0; k < 64; ++k)
        mean += torus.green((k / 64.) * a + (.5 + side * .5 / std::sqrt(3.)) * b).potential / 128.;
    check(std::abs(mean) < 1e-13, "potential is not mean zero");

    // Evaluate the Hessian at the half periods and the two triangle centres for the hexagonal lattice.
    std::vector<C> critical{a / 2., b / 2., (a + b) / 2.};
    if (model) {
      critical.push_back((a + b) / 3.);
      critical.push_back(2. * (a + b) / 3.);
    }
    int minima = 0;
    for (const C z : critical) {
      const auto g = torus.green(z);
      const double det = g.xx * g.yy - g.xy * g.xy;
      check(std::abs(g.gradient) < 1e-11 && std::abs(g.xx + g.yy - 2 * pi) < 1e-11 &&
            std::abs(det) > 1e-6, "failed critical point test");
      // For a lattice endomorphism c, sum_{u in ker c} G(z+u) = G(cz).
      // Taking z to zero leaves -log|c| summed over nonzero kernel points.
      // The minima use c = 1+tau. Doubling gives the sum at all half periods.
      const double minimum = model ? -std::log(3.) / 4 : -std::log(2.) / 2;
      const double saddle = -std::log(2.) / (model ? 3 : 4);
      check(std::abs(g.potential - (det > 0. ? minimum : saddle)) < 1e-13,
            "Green potential violates the multiplication identity");
      minima += det > 0.;
      points << model << ',' << z.real() << ',' << z.imag() << ',' << (det > 0.) << ','
             << g.potential << ',' << det << '\n';
    }
    check(minima == model + 1, "unexpected critical point signatures");

    // Translate the cell to show each critical point and pole once. Avoid sampling the pole.
    constexpr int n = 180;
    for (int j = 0; j <= n; ++j)
      for (int i = 0; i <= n; ++i) {
        const C z = (double(i) / n - .125) * a + (double(j) / n - .125) * b;
        field << model << ',' << z.real() << ',' << z.imag() << ',' << torus.green(z).potential << '\n';
      }
  }
}
} // namespace

int main() {
  vibronic();
  green();
}
