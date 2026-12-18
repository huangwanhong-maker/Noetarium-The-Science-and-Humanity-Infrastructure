#include <molecular_science/geometry/stationary.hpp>
#include <calx/verification/check.hpp>
#include <numbers>
using namespace molecular_science::geometry;
int main() {
  calx::verification::Suite s;
  std::istringstream file("3\nwater\nO 0 0 0\nH 1 0 0\nH -0.25 0.97 0\n");
  auto water = read_xyz(file);
  auto m = water.masses();
  s.check("molar mass", m[0] + m[1] + m[2] - 18.015, 1e-10);
  s.check("angstrom to nm", water.positions[1].x - .1, 1e-14);
  std::istringstream back(xyz(water));
  s.check("XYZ round trip", norm(read_xyz(back).positions[2] - water.positions[2]), 1e-15);
  auto w = inertia(water.positions, m);
  s.check("perpendicular axis theorem", w[2] - w[0] - w[1], 1e-13);
  Positions a{{1, 2, 3}, {-1, 2, 1}, {-2, 0, 2}, {1, 4, 5}}, b;
  std::vector<double> weights{3, 1, 2, 5};
  for (auto p : a)
    b.push_back({p.z - 7, p.x + 5, p.y + 2});
  s.check("mass-weighted proper fit", align(a, b, weights).rmsd, 1e-12);
  for (auto& p : b)
    p.x = -p.x;
  s.require("a mirror image cannot be superposed", align(a, b, weights).rmsd > 0.01);
  Box box{{4, 3, 2}};
  s.check("periodic nearest image", norm(box.minimum_image({7.5, -9.3, 2.2}) - Vec3{-.5, -.3, .2}), 1e-14);
  s.check("wrapping", norm(box.wrap({-1, 6, 1}) - Vec3{3, 0, 1}), 1e-15);
  s.check("right angle", angle({1, 0, 0}, {}, {0, 1, 0}) - std::numbers::pi / 2, 1e-15);
  s.check("signed twist", dihedral({1, 0, 0}, {}, {0, 1, 0}, {0, 1, -1}) - std::numbers::pi / 2, 1e-15);
  auto potential = [](const Positions& x) {
    auto d = x[1] - x[0];
    double r = norm(d) - .1;
    auto f = 1e5 * r * unit(d);
    return Evaluation{.5e5 * r * r, {f, -f}};
  };
  const auto fit = minimise(potential, {{0, 0, 0}, {.17, 0, 0}});
  s.require("relaxation converged", fit.converged);
  s.check("dimer minimum", fit.energy, 1e-12);
  const std::array masses{1., 2.};
  auto spectrum = vibrations(potential, fit.positions, masses);
  s.require("one internal dimer mode", spectrum.modes.size() == 1);
  auto& mode = spectrum.modes.at(0);
  s.check("reduced mass frequency", mode.wavenumber - std::sqrt(1.5e5) / (2 * std::numbers::pi * .0299792458), 1e-6);
  s.check("zero-point correction", spectrum.zpe - .5 * .01196265656387 * mode.wavenumber, 1e-10);
  s.check("mass normalization", norm2(mode.displacement[0]) + 2 * norm2(mode.displacement[1]) - 1, 1e-12);
  auto saddle = [](const Positions& x) {
    const auto p = x[0];
    return Evaluation{(-p.x * p.x + p.y * p.y + p.z * p.z) / 2, {{p.x, -p.y, -p.z}}};
  };
  s.require("unstable mode retains its sign",
            vibrations(saddle, {{}}, std::array{1.}, 1e-5, false).modes[0].wavenumber < 0);
  auto reject = [&](auto action) {
    try {
      action();
      return false;
    } catch (const std::exception&) {
      return true;
    }
  };
  s.require("invalid box", reject([] { Box{{1, -1, 1}}.volume(); }));
  s.require("undefined torsion", reject([] { dihedral({}, {}, {}, {}); }));
  s.require("short frame", reject([] {
              std::istringstream in("1\nframe\n");
              read_xyz(in);
            }));
  s.require("unknown element", reject([] {
              std::istringstream in("1\nframe\nXx 0 0 0\n");
              read_xyz(in);
            }));
  s.require("refuse implicit hydrogen match", reject([&] { water.check_order({{{8, 0, 2}, {1}, {1}}, {}}); }));
  s.require("unrepresentable Hessian step", reject([&] { vibrations(potential, fit.positions, masses, 1e-21); }));
  return s.done();
}
