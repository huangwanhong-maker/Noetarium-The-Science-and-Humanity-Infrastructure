// Deterministic experiments for the mathematical methods gallery.
// Run inside an ignored build directory, as done by fields.py.
#include <morphe/algebra/arithmetic_tensor.hpp>
#include <physis/quantum/counting.hpp>
#include <molecular_science/polarization/induced.hpp>
#include <astronomy/cosmology/spin_spectra.hpp>
#include <array>
#include <fstream>
#include <iomanip>
#include <cmath>

namespace {
std::ofstream csv(const char* name, const char* columns) {
  std::ofstream f(name);
  f.exceptions(std::ios::badbit | std::ios::failbit);
  f << std::setprecision(16) << columns << '\n';
  return f;
}
void geometry() {
  using namespace morphe::algebra::tensor;
  Placement triangle{{0, 0}, {3, 0}, {0, 4}};
  auto out = csv("labels.csv", "bits,diagonal,wires,gap");
  for (unsigned bits = 1; bits <= 20; bits++) {
    size_t d = 1U << bits;
    SharedIndices y(triangle, {{{0, 1, 2}, d}});
    std::vector<SharedIndices> sources;
    for (auto edge : std::array<Shape, 3>{{{0, 1}, {0, 2}, {1, 2}}})
      sources.emplace_back(triangle, std::vector<Diagonal>{{edge, d - 1}});
    auto lo = y.cost().lo, hi = sum_upper(sources);
    out << bits << ',' << lo.to_double() << ',' << hi.to_double() << ',' << (lo - hi).to_double() << '\n';
  }
}
void counts() {
  using namespace physis::quantum;
  auto a = lowering();
  auto l = lindbladian(Operator(2), {std::sqrt(1.3) * a, std::sqrt(.6) * dagger(a)});
  auto steady = open::ergodic_projection(l).apply(basis_state(2, 0));
  auto out = csv("counts.csv", "time,g2,ideal,partial");
  auto fano = [&](double t, double eta) {
    auto m = open::count_moments(l, steady, t, std::array{eta, 0.});
    return m.variance / m.mean;
  };
  for (int i = 0; i <= 140; i++) {
    double t = std::pow(10., -2. + i / 35.);
    double g = open::intensity_correlation(l, steady, t, std::array{1., 0.});
    if (std::abs(g - (1 - std::exp(-1.9 * t))) > 1e-9) throw std::logic_error("two-level correlation");
    out << t << ',' << g << ',' << fano(t, 1.) << ',' << fano(t, .35) << '\n';
  }
}
void dipoles() {
  using namespace molecular_science::polarization;
  std::vector<Site> pair{{.5, .0013}, {-.5, .0013}};
  InducedDipoles mutual(pair), direct(pair, Options{.coupling = Coupling::direct});
  auto out = csv("dipoles.csv", "r,direct,mutual,parallel,perpendicular");
  for (int i = 0; i <= 180; i++) {
    double r = .12 + .002 * i;
    Positions x{{0, 0, 0}, {r, 0, 0}};
    auto a = direct.solve(x), b = mutual.solve(x);
    if (b.minimum_eigenvalue <= 0 || b.relative_residual > 1e-10) throw std::logic_error("unstable dipoles");
    out << r << ',' << a.induction << ',' << b.induction << ',' << b.polarizability(0, 0) / .0026 << ','
        << b.polarizability(1, 1) / .0026 << '\n';
  }
}
void spin() {
  using namespace astronomy::cosmology;
  SpinPower sky{std::vector<double>(36, 1.)};
  sky.ee[0] = sky.ee[1] = 0;
  std::vector<double> beam(36);
  for (int l = 0; l < 36; l++)
    beam[l] = std::exp(-.0005 * l * (l + 1));
  auto mask = ring_mask_power(std::array{-1., -.45, .25, 1.}, std::array{.75, 0., 1.}, 70);
  auto power = pseudo_spin_power(sky, mask, 35, beam);
  auto out = csv("mask.csv", "ell,ee,bb,corrected_e,corrected_b");
  SpinBandResponse response({2, 6, 13, 24, 36}, mask, beam);
  auto bands = response.decouple(power);
  for (int l = 2; l <= 35; l++) {
    auto i = (l >= 6) + (l >= 13) + (l >= 24);
    if (std::abs(bands.ee[i] - 1) > 1e-10 || std::abs(bands.bb[i]) > 1e-10) throw std::logic_error("band recovery");
    out << l << ',' << power.ee[l] << ',' << power.bb[l] << ',' << bands.ee[i] << ',' << bands.bb[i] << '\n';
  }
}
} // namespace
int main() {
  geometry();
  counts();
  dipoles();
  spin();
}
