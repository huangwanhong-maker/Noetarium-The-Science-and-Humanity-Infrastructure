// Checks of the interferometer mesh (mesh.hpp): exact factorisation of unitaries and general matrices, balanced
// loss as a scalar, phase quantisation against the small-error formula, thermal crosstalk and its compensation,
// the energy terms, and the backend's determinism.
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <physical_computing/photonics/mesh.hpp>

namespace ph = physical_computing::photonics;
namespace po = physis::optics;

static po::ComplexMatrix ginibre(std::size_t n, calx::random::Stream& z) {
  po::ComplexMatrix a(n, n);
  for (auto& v : a.a) v = po::Complex(z.normal(), z.normal()) / std::sqrt(2.0);
  return a;
}

int main() {
  calx::verification::Suite s;
  calx::random::Stream z(30, 1, 0, 0);

  // 1. The monograph's EC5 case: a Haar SU(4) by Clements's rectangle, six interferometers in four columns.
  {
    const auto u = po::haar_unitary(4, z, true);
    ph::InterferometerMesh m(u);
    const auto r = m.realised();
    po::ComplexMatrix d = r;
    for (std::size_t k = 0; k < d.a.size(); k++) d.a[k] -= u.a[k];
    std::printf("  SU(4): %zu interferometers, depth %zu, Frobenius error %.3e (EC5 reports 9.374e-16)\n", m.interferometers(), m.depth(), po::frobenius(d));
    s.require("SU(4): six interferometers in four columns", m.interferometers() == 6 && m.depth() == 4);
    s.check("SU(4): Frobenius reconstruction error", po::frobenius(d), 4e-15);
  }
  // 2. Larger N: U(16) and U(32), N(N−1)/2 interferometers in N columns.
  for (std::size_t n : {16u, 32u}) {
    const auto u = po::haar_unitary(n, z);
    ph::InterferometerMesh m(u);
    char name[96];
    std::snprintf(name, sizeof name, "U(%zu): N(N-1)/2 interferometers, depth N", n);
    s.require(name, m.interferometers() == n * (n - 1) / 2 && m.depth() == n);
    std::snprintf(name, sizeof name, "U(%zu): largest entry error", n);
    s.check(name, po::max_difference(m.realised(), u), 1e-13);
  }
  // 3. A general complex matrix by its singular value decomposition: two meshes and attenuators.
  {
    const std::size_t n = 6;
    const auto a = ginibre(n, z);
    ph::InterferometerMesh m(a);
    s.require("general matrix: N(N-1) interferometers in 2N columns", !m.unitary_target() && m.interferometers() == n * (n - 1) && m.depth() == 2 * n);
    s.check("general matrix: relative Frobenius error", 1 - m.fidelity(), 1e-13);
  }
  // 4. Balanced insertion loss is the scalar t^N (Clements), and the detected power falls by t^{2N}.
  {
    const std::size_t n = 8;
    const auto u = po::haar_unitary(n, z);
    ph::MeshDevice dev;
    dev.element_loss_db = 0.2;
    ph::MeshNonidealities non;
    non.loss = true;
    ph::InterferometerMesh m(u, dev, non);
    const double t = std::pow(10.0, -0.2 / 20);
    po::ComplexMatrix scaled = u;
    for (auto& v : scaled.a) v *= std::pow(t, static_cast<double>(n));
    s.check("loss 0.2 dB: realised = t^N U", po::max_difference(m.realised(), scaled), 1e-14);
    s.check("loss 0.2 dB: fidelity", 1 - po::fidelity(u, m.realised()), 1e-14);
    std::vector<double> x(n);
    double in = 0;
    for (auto& v : x) v = z.normal(), in += v * v;
    m.apply(x, 1e-10);
    double out = 0;
    for (double p : m.read()) out += p;
    s.check("loss 0.2 dB: detected power over input power = 10^(-0.2 N/10)", out / in / m.transmission() - 1, 1e-13);
  }
  // 5. Phase quantisation: b-bit phases have errors of variance (2π/2^b)²/12, so E[1−F] ≈ σ²M(N−1)/N² with
  //    M = 2K + N shifters (the small-error formula of physis::optics; quantisation errors taken as independent
  //    and uniform over random targets).
  {
    const std::size_t n = 8, draws = 300;
    double mean8 = 0, mean6 = 0;
    for (std::size_t k = 0; k < draws; k++) {
      const auto u = po::haar_unitary(n, z);
      for (int b : {6, 8}) {
        ph::MeshNonidealities non;
        non.phase_bits = b;
        ph::InterferometerMesh m(u, {}, non);
        (b == 8 ? mean8 : mean6) += (1 - m.fidelity()) / draws;
      }
    }
    const std::size_t shifters = 2 * n * (n - 1) / 2 + n;
    auto predicted = [&](int b) {
      const double step = 2 * std::numbers::pi / std::exp2(b);
      return po::phase_error_infidelity(step / std::sqrt(12.0), shifters, n);
    };
    std::printf("  quantisation at N = 8: 1-F = %.3e at 8 bits (predicted %.3e), %.3e at 6 bits (predicted %.3e)\n", mean8, predicted(8), mean6, predicted(6));
    s.check("8-bit phases: mean infidelity against the formula", mean8 / predicted(8) - 1, 0.1);
    s.check("6-bit phases: mean infidelity against the formula", mean6 / predicted(6) - 1, 0.1);
  }
  // 6. Thermal crosstalk κ = 0.05 between neighbouring heaters of a column spoils the matrix; compensating by solving
  //    for the commands (whole turns added where a command would be negative) restores it exactly, at a cost in power.
  {
    const std::size_t n = 8;
    const auto u = po::haar_unitary(n, z);
    ph::MeshNonidealities raw, fixed;
    raw.crosstalk = fixed.crosstalk = 0.05;
    fixed.compensate_crosstalk = true;
    ph::InterferometerMesh ideal(u), spoilt(u, {}, raw), mended(u, {}, fixed);
    bool non_negative = true;
    for (double c : mended.commands(0)) non_negative = non_negative && c >= 0;
    std::printf("  crosstalk 0.05 at N = 8: 1-F = %.3e uncompensated, %.3e compensated; holding power %.1f mW against %.1f mW without crosstalk\n",
                1 - spoilt.fidelity(), 1 - mended.fidelity(), 1e3 * mended.holding_power(), 1e3 * ideal.holding_power());
    s.require("crosstalk 0.05: uncompensated infidelity above 1e-3", 1 - spoilt.fidelity() > 1e-3);
    s.check("crosstalk 0.05: compensated infidelity", 1 - mended.fidelity(), 1e-12);
    s.require("crosstalk 0.05: every compensated command non-negative", non_negative);
  }
  // 7. Energy per matrix–vector product: holding power P_π Σφ/π over the symbol rate, and the light that b bits need
  //    at each of the N detectors, divided by the transmission and the laser's efficiency.
  {
    const std::size_t n = 8;
    const auto u = po::haar_unitary(n, z);
    ph::MeshDevice dev;
    ph::InterferometerMesh m(u, dev);
    double sum = 0;
    for (double c : m.commands(0)) sum += c;
    s.check("holding energy = P_pi * sum(phi)/pi / f_s", m.holding_energy_per_product() / (dev.p_pi * sum / std::numbers::pi / dev.symbol_rate) - 1, 1e-14);
    const double light = static_cast<double>(n) * 1.5 * std::exp2(16) * po::photon_energy(dev.wavelength) / (dev.detector_efficiency * dev.laser_efficiency);
    s.check("optical energy at 8 bits, lossless", m.optical_energy_per_product(8) / light - 1, 1e-14);
    std::printf("  N = 8 at 10 mW per pi and 10 GHz: holding %.3f pJ per product (%.4f pJ per MAC), light %.4f pJ per product at 8 bits\n",
                1e12 * m.holding_energy_per_product(), 1e12 * m.holding_energy_per_product() / (n * n), 1e12 * m.optical_energy_per_product(8));
  }
  // 8. The backend: a seed fixes the fabrication errors; the materials' marks name the critical raw materials.
  {
    const std::size_t n = 8;
    const auto u = po::haar_unitary(n, z);
    ph::MeshNonidealities non;
    non.splitter_error = 0.03, non.phase_error = 0.01;
    ph::InterferometerMesh m(u, {}, non);
    m.reset(7);
    const auto a = m.realised();
    m.reset(8);
    const auto b = m.realised();
    m.reset(7);
    s.require("fabrication: the same seed gives the same matrix, another seed another", po::max_difference(a, m.realised()) == 0 && po::max_difference(a, b) > 1e-6);
    std::printf("  fabrication errors (couplers 0.03 rad, phases 0.01 rad) at N = 8: 1-F = %.3e\n", 1 - m.fidelity());
    const auto crit = m.describe().materials.critical();
    s.require("materials: silicon metal, titanium metal, germanium and phosphorus are critical", crit.size() == 4);
  }
  return s.done();
}
