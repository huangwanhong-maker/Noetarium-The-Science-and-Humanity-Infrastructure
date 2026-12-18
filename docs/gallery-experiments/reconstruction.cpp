// Plate 30. Matched initial phases isolate the acoustic part of the power.
// Same synthetic spectra as check_reconstruction.cpp, with finer radial bins.
#include <astronomy/large_scale_structure/reconstruction.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
namespace ls = astronomy::large_scale_structure;
namespace pa = physis::analysis;
const pa::PeriodicCube cube{64, 512.}; // comoving Mpc
const ls::PeriodicReconstruction box(cube, {1., 0., 14.}); // matter in real space
using Shells = std::vector<ls::CrossBand>;

void check(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}

std::pair<Shells, Shells> mock(double amplitude, const std::vector<ls::Tracer>& uniform,
                              const std::array<double, 29>& edges) {
  // A fixed Fourier amplitude with or without the 146 Mpc acoustic feature.
  calx::scheduler::ThreadPool serial(1);
  const auto waves = pa::gaussian_waves(cube, [&](double k) {
    if (k >= .15) return 0.;
    const double smooth = 2e5*std::exp(-std::pow(k/.13, 4))/std::pow(1 + std::pow(k/.026, 2), 1.45);
    return smooth*(1 + amplitude*std::sin(146*k));
  }, 467, serial, true);
  const auto initial = pa::field_of(waves, cube, serial);
  const auto gradient = physis::gravitation::inverse_laplacian_slopes(waves, cube, serial);
  auto matter = uniform;
  // The uniform catalogue samples cell centres. Start the particles at the
  // grid nodes instead and evolve by the Zel'dovich map x = q - grad phi.
  for (std::size_t p = 0; p < matter.size(); ++p)
    for (int j = 0; j < 3; ++j)
      matter[p].position[j] -= .5*cube.cell() + gradient[j][p];
  const auto raw = box.contrast(matter);
  const auto post = box.reconstruct(matter, uniform).contrast;
  return {box.power(raw, initial, edges, ls::MeshWindow::cic),
          box.power(post, initial, edges, ls::MeshWindow::cic)};
}
} // namespace

int main() {
  std::array<double, 29> edges{};
  for (std::size_t i = 0; i < edges.size(); ++i) edges[i] = (2.5 + .25*i)*cube.fundamental();
  check(edges.back() < cube.last()/2, "requested band extends beyond half Nyquist");
  const auto uniform = box.uniform_reference(cube.n);
  const auto [raw0, post0] = mock(0., uniform, edges);
  const auto [raw, post] = mock(.1, uniform, edges);
  const auto n = raw.size();
  check(n >= 24 && post.size() == n && raw0.size() == n && post0.size() == n, "inconsistent mode support");

  std::ofstream out("acoustic.csv");
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out << std::setprecision(16) << "k,modes,initial,evolved,reconstructed,r_evolved,r_reconstructed\n";
  double before = 0, after = 0, sum_r = 0, sum_rec = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const double initial = raw[i].reference[0] / raw0[i].reference[0] - 1;
    const double evolved = raw[i].signal[0] / raw0[i].signal[0] - 1;
    const double reconstructed = post[i].signal[0] / post0[i].signal[0] - 1;
    const double r = raw[i].correlation().value(), rec = post[i].correlation().value();
    check(std::abs(initial) <= .1000001 && raw[i].k == post[i].k && raw[i].k == raw0[i].k &&
          raw[i].k == post0[i].k, "inconsistent acoustic pair");
    before += std::pow(evolved - initial, 2);
    after += std::pow(reconstructed - initial, 2);
    sum_r += r;
    sum_rec += rec;
    out << raw[i].k << ',' << raw[i].modes << ',' << initial << ',' << evolved << ',' << reconstructed
        << ',' << r << ',' << rec << '\n';
  }
  check(std::sqrt(before/n) > .02 && std::sqrt(after/n) < .01, "acoustic recovery failed");
  check(sum_rec/n > .95 && (sum_rec-sum_r)/n > .1, "initial-field correlation did not improve");
  out.close();
}
