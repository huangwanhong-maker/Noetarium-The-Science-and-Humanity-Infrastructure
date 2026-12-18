#include <molecular_science/dynamics/analysis.hpp>
#include <calx/verification/check.hpp>
#include <calx/integrators/symplectic.hpp>
#include <iostream>
using namespace molecular_science::dynamics;
using namespace molecular_science::geometry;
int main() {
  calx::verification::Suite s;
  auto free = [](const Positions& x) { return Evaluation{0, Positions(x.size())}; };
  auto spring = [](const Positions& x) { return Evaluation{50 * norm2(x[0]), {-100 * x[0]}, -100 * norm2(x[0])}; };
  auto oscillator = [&](int n) {
    State a{{{1, 0, 0}}, {{}}, {1}};
    double worst = 0;
    auto e = verlet(a, spring, {1. / n}, n,
                    [&](auto, auto&, const Energy& e) { worst = std::max(worst, std::abs(e.total() - 50)); });
    s.check("bounded shadow energy", worst, 1260. / (n * n));
    s.check("energy uses final velocity", e.kinetic - kinetic(a), 1e-13);
    return std::abs(a.x[0].x - std::cos(10.));
  };
  s.check("second order convergence", oscillator(100) / oscillator(200) - 4, .05);
  State free_atom{{{1, 0, 0}}, {{1, 2, 3}}, {2}};
  std::vector<State> frames;
  verlet(free_atom, free, {.01}, 100, [&](auto, const State& p, auto) { frames.push_back(p); });
  auto r = correlation(frames, 30);
  s.check("ballistic lag", r.msd - 14 * .09, 1e-12);
  s.check("velocity correlation", r.velocity_correlation - 14, 1e-12);
  auto d = diffusion(frames, 0, 100);
  s.check("ballistic finite-window Einstein slope", d.einstein - 14. / 6, 1e-11);
  s.check("ballistic Green-Kubo integral", d.green_kubo - 14. / 3, 1e-11);
  s.check("virial pressure", Energy{0, 1, 1}.pressure({{2, 2, 2}}) - pressure_bar / 8, 1e-12);

  State rot{{{-.5, 0, 0}, {.5, 0, 0}}, {{0, -.5, 0}, {0, .5, 0}}, {1, 1}};
  const auto initial = rot;
  Step bond{.003, {{0, 1, 1}}};
  // Independent dense RATTLE step from the numerical foundation.
  using Six = calx::integrators::Vec<6>;
  Six x{-.5, 0, 0, .5, 0, 0}, p{0, -.5, 0, 0, .5, 0}, m{1, 1, 1, 1, 1, 1};
  calx::integrators::rattle<6, 1>(
      m, [](const auto&, auto& g) { g.fill(0); },
      [](const Six& q, auto& c, auto& jac) {
        c[0] = -1;
        for (int j = 0; j < 3; ++j) {
          auto z = q[j] - q[j + 3];
          c[0] += z * z;
          jac[0][j] = 2 * z;
          jac[0][j + 3] = -2 * z;
        }
      },
      x, p, bond.dt);
  verlet(rot, free, bond, 1);
  s.check("RATTLE vs Calx coordinate", rot.x[0].x - x[0], 1e-11);
  s.check("RATTLE vs Calx velocity", rot.v[0].x - p[0], 1e-10);
  verlet(rot, free, bond, 999);
  s.check("distance after 1000 steps", norm(rot.x[1] - rot.x[0]) - 1, 1e-10);
  s.check("tangency", dot(rot.x[1] - rot.x[0], rot.v[1] - rot.v[0]), 1e-10);
  s.check("rotor energy", kinetic(rot) - .25, 1e-9);
  for (auto& v : rot.v)
    v = -v;
  verlet(rot, free, bond, 1000);
  s.check("rotor reversed", norm(rot.x[0] - initial.x[0]), 1e-8);
  State bent{{{}, {.1, 0, 0}, {0, .1, 0}}, {{}, {0, 2, 0}, {0, 0, -1}}, {16, 1, 1}};
  auto mom = momentum(bent);
  verlet(bent, free, {.0005, {{0, 1, .1}, {0, 2, .1}, {1, 2, std::sqrt(.02)}}}, 200);
  s.check("coupled bond residual", norm(bent.x[1] - bent.x[2]) - std::sqrt(.02), 2e-11);
  s.check("no net impulse", norm(momentum(bent) - mom), 1e-10);
  bool failed = false;
  auto before = rot;
  try {
    verlet(rot, free, {2, {{0, 1, 1}}}, 1);
  } catch (const std::runtime_error&) {
    failed = true;
  }
  s.require("overlong step leaves position untouched", failed && rot.x == before.x);
  std::mt19937_64 rng(1989);
  State a{{{}}, {{}}, {1}};
  double q2 = 0, temp = 0;
  langevin(a, spring, .01, 150000, {300, 8}, rng, [&](std::size_t i, const State& p, Energy e) {
    if (i > 5000) {
      q2 += norm2(p.x[0]);
      temp += e.temperature(3);
    }
  });
  s.check("canonical configurational moment", 100 * q2 / (3 * gas_constant * 300 * 145000) - 1, .035);
  s.check("canonical kinetic moment", temp / (145000 * 300) - 1, .035);
  State cloud{Positions(64), Positions(64), std::vector<double>(64, 1.)};
  cloud.v = maxwell(cloud.masses, 300, rng);
  langevin(cloud, free, .01, 200, {300, 4, true}, rng);
  s.check("momentum-free bath", norm(momentum(cloud)), 1e-11);
  RadialDistribution hist(.5, 5);
  std::uniform_real_distribution<double> U;
  for (int i = 0; i < 400; ++i) {
    for (auto& z : cloud.x)
      z = {U(rng), U(rng), U(rng)};
    hist.add(cloud.x, {{1, 1, 1}});
  }
  auto y = hist.values();
  for (double g : y)
    s.check("ideal gas g(r)", g - 1, .055);
  Box cell{{4, 4, 4}};
  const double bar = gas_constant * 300 * pressure_bar;
  double avg = 0;
  for (int i = 0; i < 40000; ++i) {
    volume_move(cloud, cell, [](auto&, auto&) { return 0.; }, 300, bar, .3, rng);
    if (i >= 2000) avg += cell.volume();
  }
  s.check("NPT ideal gas mean volume, includes Jacobian", avg / 38000 - 65, .32);
  State moving{{{}, {1, 0, 0}}, {{1, 0, 0}, {}}, {1, 1}};
  langevin(moving, free, .001, 1, {300, 0, true}, rng);
  s.check("constrain COM before first drift", moving.x[0].x + moving.x[1].x - 1, 1e-12);
  State linear{{{}, {1, 0, 0}}, {{1, 0, 0}, {}}, {1, 1}};
  verlet(linear, free, {.001, {{0, 1, 1}}, 1e-11, 1}, 0);
  s.check("last allowed projection counts", norm(linear.v[0] - linear.v[1]), 1e-12);
  State fast{{{}}, {{1e200, 0, 0}}, {1}};
  bool overflow = false;
  try { verlet(fast, free, {.001}, 1); }
  catch (const std::overflow_error&) { overflow = true; }
  s.require("reject infinite kinetic energy from finite velocity", overflow);
  State unstable{{{1, 0, 0}}, {{}}, {1}};
  overflow = false;
  try { verlet(unstable, spring, {1e51}, 1); }
  catch (const std::overflow_error&) { overflow = true; }
  s.require("failed step preserves last finite state", overflow && unstable.time == 0 && unstable.x[0].x == 1);
  return s.done();
}
