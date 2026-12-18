// Single-thread, steady-state cost of complete energy/force/virial evaluations.
// CSV to stdout. No machine-dependent timing assertion in CTest.
#include <molecular_science/mesh/particle_mesh.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>

using namespace molecular_science;
using geometry::Positions;

namespace {
struct Timing {
  double milliseconds;
  geometry::Evaluation result;
};

Timing measure(auto& field, const Positions& x) {
  auto result = field(x);  // construct the initial pair list and warm up
  std::array<double, 5> elapsed{};
  for (double& t : elapsed) {
    const auto start = std::chrono::steady_clock::now();
    result = field(x);
    const auto stop = std::chrono::steady_clock::now();
    t = std::chrono::duration<double, std::milli>(stop - start).count();
  }
  std::sort(elapsed.begin(), elapsed.end());
  return {elapsed[2], std::move(result)};
}

double rms_error(const Positions& a, const Positions& b) {
  double sum = 0;
  for (std::size_t i = 0; i < a.size(); ++i) sum += norm2(a[i] - b[i]);
  return std::sqrt(sum / static_cast<double>(a.size()));
}
}  // namespace

int main() {
  std::puts("sites,direct_ms,mesh_ms,speedup,direct_force_rms,mesh_force_rms,direct_abs_energy_per_site,mesh_abs_energy_per_site");
  for (std::size_t n = 2; n <= 512; n *= 2) {
    std::mt19937_64 rng(31);
    mechanics::Parameters p;
    Positions x;
    const auto jitter = [&]() { return .3 + .4 * static_cast<double>(rng() >> 11) * 0x1.p-53; };
    for (std::size_t i = 0; i < n; ++i) {
      const auto cell = (157 * i + 57) % 512;
      x.push_back(.3 * geometry::Vec3{double(cell % 8) + jitter(), double(cell / 8 % 8) + jitter(),
                                     double(cell / 64) + jitter()});
      p.particles.push_back({i % 2 ? -.5 : .5, 0, 0});
    }
    mechanics::Nonbonded o;
    o.box = geometry::Box{{2.4, 2.4, 2.4}};
    o.cutoff = 1;
    o.ewald = mechanics::Ewald{4, {15, 15, 15}};
    const auto target = mechanics::ForceField(p, o)(x);
    o.ewald->modes = {10, 10, 10};
    const mechanics::ForceField direct(p, o);
    const mesh::ParticleMesh mesh_field(p, o, {4, {32, 32, 32}, 8});
    const auto a = measure(direct, x), b = measure(mesh_field, x);
    std::printf("%zu,%.8g,%.8g,%.8g,%.8g,%.8g,%.8g,%.8g\n",
                n, a.milliseconds, b.milliseconds, a.milliseconds / b.milliseconds,
                rms_error(a.result.forces, target.forces), rms_error(b.result.forces, target.forces),
                std::abs(a.result.energy - target.energy) / double(n),
                std::abs(b.result.energy - target.energy) / double(n));
  }
}
