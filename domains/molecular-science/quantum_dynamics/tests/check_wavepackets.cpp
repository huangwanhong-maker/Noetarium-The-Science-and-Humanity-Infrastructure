#include <molecular_science/quantum_dynamics/scattering.hpp>
#include <calx/verification/check.hpp>

#include <molecular_science/quantum_dynamics/photoexcitation.hpp>
#include <molecular_science/spectra/vibronic.hpp>
#include <numbers>
#include <numeric>

namespace {
using namespace molecular_science::quantum_dynamics::packet;
using calx::verification::Suite;
constexpr double pi = std::numbers::pi;

Matrix tully(const Coordinates& x) {
  Matrix v(2);
  v(0, 0) = std::copysign(-.01 * std::expm1(-1.6 * std::abs(x[0])), x[0]);
  v(1, 1) = -v(0, 0);
  v(0, 1) = v(1, 0) = .005 * std::exp(-x[0] * x[0]);
  return v;
}

Scattering crossing(std::size_t n, double dt, double end = 16800) {
  const Hamiltonian h(Grid({{n, -40, 80. / n, 2000}}), 2, tully);
  const auto x = gaussian(h.grid(), {{-20, 1.2, 12}}, {1., 0.});
  return Scattering(h, x, {dt, 2, Absorber{0, 12, 12, .03, 3}}, std::lround(end / dt),
                    {3 * n / 8, 5 * n / 8, {-.01, .01}, {.01, -.01}, 2.e-9}, std::lround(4 / dt));
}

Scattering barrier(std::size_t n, double dt, double end = 144.) {
  const Hamiltonian h(Grid({{n, -80, 160. / n, 1}}), 1, [](const Coordinates& x) {
    Matrix v(1);
    v(0, 0) = 2 / std::pow(std::cosh(x[0]), 2);
    return v;
  });
  const auto x = gaussian(h.grid(), {{-36, 2.5, 2}});
  return Scattering(h, x, {dt, 2, Absorber{0, 28, 28, 4., 4}}, std::lround(end / dt),
                    {27 * n / 64, 37 * n / 64, {0}, {0}, 2.e-10}, std::lround(.08 / dt));
}

double exact_barrier(double energy) {
  const auto a = std::sinh(pi * std::sqrt(2 * energy));
  const auto b = std::cosh(pi / 2 * std::sqrt(15.));
  return a * a / (a * a + b * b);
}

template <class F> bool rejected(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}
double difference(const State& a, const State& b) {
  double sum = 0;
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t p = 0; p < a[i].size(); ++p)
      sum += std::norm(a[i][p] - b[i][p]);
  return std::sqrt(sum);
}

void free_motion(Suite& s) {
  const Grid g({{256, -24, .1875, 2}});
  const Hamiltonian h(g, 1, [](const auto&) { return Matrix(1); });
  auto x = gaussian(g, {{-3., 1.1, 1.7}});
  const auto start = observe(h, x);
  s.check("normalization including quadrature weight", start.survival - 1, 5e-15);
  s.check("Gaussian mean", start.mean_position_bohr[0] + 3., 2e-13);
  s.check("Gaussian momentum", start.mean_momentum_au[0] - 1.7, 2e-13);
  s.check("analytic Gaussian kinetic energy", start.kinetic_hartree - (1.7 * 1.7 + 1. / (4 * 1.1 * 1.1)) / 4, 2e-13);
  s.check("free potential", start.potential_hartree, 0.);
  s.require("localized at input", start.edge_probability < 1e-20 && start.high_momentum_probability < 1e-20);
  std::vector<std::size_t> times;
  const SplitOperator op(h, {.125});
  const auto end = op.evolve(x, 40, [&](std::size_t i, double, const State&) { times.push_back(i); }, 17);
  const auto final = observe(h, end.state);
  s.require("stride includes both endpoints", times == std::vector<std::size_t>{0, 17, 34, 40});
  s.check("free norm preservation", end.balance_error, 3e-14);
  s.check("free kinetic energy preservation", final.kinetic_hartree - start.kinetic_hartree, 2e-13);
  const auto mean = -3. + 5. * 1.7 / 2;
  s.check("free packet group velocity", final.mean_position_bohr[0] - mean, 4e-13);
  double variance = 0;
  for (std::size_t i = 0; i < g.size(); ++i)
    variance += std::norm(end.state[0][i]) * std::pow(g.coordinate(0, i) - mean, 2);
  s.check("analytic position variance at five atomic time units", variance - 1.1 * 1.1 - std::pow(5. / (4 * 1.1), 2),
          6e-13);
  const auto identity = op.evolve(x, 0);
  s.check("zero steps preserve input", difference(identity.state, x), 0.);
  const auto back = SplitOperator(h, {-.125}).evolve(end.state, 40);
  s.check("inverse time step", difference(x, back.state), 2e-13);
  auto fast = gaussian(g, {{-3., 1., .94 * pi / g.axis(0).spacing_bohr}});
  s.require("high-momentum tail visible", observe(h, fast).high_momentum_probability > .99);
  auto near = gaussian(g, {{-23., .3, 0.}});
  s.require("edge risk visible", observe(h, near).edge_probability > .99);
  s.check("Nyquist mode convention", g.momentum(0, 128) + pi / g.axis(0).spacing_bohr, 3e-15);
  const Grid odd({{9, -1., .2, 1.}, {5, -1., .5, 2.}});
  s.check("last odd positive Fourier mode", odd.momentum(0, 20) - 8 * pi / 1.8, 3e-15);
  s.check("first odd negative Fourier mode", odd.momentum(0, 25) + 8 * pi / 1.8, 3e-15);
  s.check("tensor grid cell volume", odd.volume() - .1, 0.);
}

Matrix three_state(const Coordinates& q) {
  Matrix v(3);
  const auto x = q[0], y = q[1];
  v(0, 0) = .12 * x * x + .15 * y * y;
  v(1, 1) = .27 - .2 * x + .05 * y;
  v(2, 2) = -.38 + .17 * y + .15 * x;
  v(0, 1) = {.3, .08 * y};
  v(0, 2) = {.09 * x, -.07};
  v(1, 2) = {-.17 * y, .06 * x};
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < i; ++j)
      v(i, j) = std::conj(v(j, i));
  return v;
}

void dense_reference(Suite& s) {
  const Grid grid({{7, -2.4, .8, 1.2}, {5, -2., 1., 2.3}});
  const Hamiltonian h(grid, 3, three_state);
  const auto x = gaussian(grid, {{-.31, .7, .63}, {.5, .78, -.23}}, {1., Complex(0, .25), Complex(-.18, .13)});
  const auto initial = observe(h, x);
  s.check("mean energy vs dense 105-dimensional Fourier Hamiltonian", initial.energy_hartree - .669540301507325, 2e-13);
  s.check("energy sigma vs dense reference", initial.energy_sigma_hartree - .5727868391958819, 2e-13);
  s.check("direct Hamiltonian application", std::abs(overlap(x, h.apply(x)) - initial.energy_hartree), 2.e-13);
  const Complex exact(.5978206831574667, -.5485566014618483);
  for (unsigned order : {2u, 4u}) {
    double previous = 0;
    for (std::size_t n : {24, 48, 96}) {
      const double dt = 1.2 / n;
      const auto out = SplitOperator(h, {dt, order}).evolve(x, n);
      const double error = std::abs(overlap(x, out.state) - exact);
      if (previous)
        s.require("time refinement order",
                  error < previous * (order == 2 ? .27 : .074) && error > previous * (order == 2 ? .23 : .05));
      previous = error;
      s.check("unitarity on odd tensor grid", out.balance_error, 3e-12);
      if (n == 96 && order == 4) {
        const auto final = observe(h, out.state);
        s.check("channel zero amplitude", std::abs(out.state[0][4] - Complex(-.005616844124561136, -.0057599107201581875)),
                2e-9);
        s.check("channel one amplitude", std::abs(out.state[1][11] - Complex(.008537277990446382, -.024249205727716317)),
                2e-9);
        s.check("channel two amplitude", std::abs(out.state[2][28] - Complex(-.023300369626089, -.027164229491223987)),
                2e-9);
        s.check("two-mode overlap", error, 3.e-9);
        s.check("electronic population vs partial trace", std::abs(final.electronic_density(2, 2) - .02415875515129918),
                2.e-9);
        s.check("complex electronic coherence",
                std::abs(final.electronic_density(0, 1) - Complex(-.032053877713539895, .12959134039351983)), 3e-9);
        s.check("electronic density unit trace", std::abs(physis::quantum::trace(final.electronic_density) - 1.), 2e-13);
        s.check("fourth-order energy change", final.energy_hartree - initial.energy_hartree, 5.e-9);
        const auto backward = SplitOperator(h, {-dt, 4}).evolve(out.state, n);
        s.check("reversible three-surface propagation", difference(backward.state, x), 5e-12);
      }
    }
  }
  // Covariance under a constant rephasing of one diabatic state.
  const auto phase = std::polar(1., .78);
  const Hamiltonian rotated(grid, 3, [&](const auto& z) {
    auto v = three_state(z);
    for (std::size_t i = 0; i < 3; ++i)
      if (i != 1) {
        v(1, i) *= phase;
        v(i, 1) *= std::conj(phase);
      }
    return v;
  });
  auto y = x;
  for (auto& z : y[1])
    z *= phase;
  auto original = SplitOperator(h, {.02, 4}).evolve(x, 35);
  const auto changed = SplitOperator(rotated, {.02, 4}).evolve(y, 35);
  const auto original_band = h.band(original.state, 0, 1);
  s.check("adiabatic population gauge invariance", rotated.band(changed.state, 0, 1).selected - original_band.selected,
          2e-12);
  for (auto& z : original.state[1])
    z *= phase;
  s.check("diabatic evolution gauge covariance", difference(original.state, changed.state), 3e-12);
}

Matrix vibronic(double x, double y, double gap = 0) {
  Matrix v(2);
  const double confinement = .5 * (x * x + y * y);
  v(0, 0) = confinement + .8 * x;
  v(1, 1) = confinement - .8 * x;
  v(0, 1) = {.8 * y, -gap};
  v(1, 0) = std::conj(v(0, 1));
  return v;
}

void intersection(Suite& s) {
  const auto loop = [](std::size_t n, double center, double gap) {
    std::vector<Matrix> matrices;
    for (std::size_t i = 0; i < n; ++i) {
      const auto angle = 2 * pi * i / n;
      matrices.push_back(vibronic(center + std::cos(angle), std::sin(angle), gap));
    }
    return matrices;
  };
  const auto around = berry_phase(loop(64, 0, 0), 0);
  s.check("Berry phase around real conical intersection", std::abs(around.phase_rad) - pi, 1.e-13);
  s.check("minimum loop gap", around.minimum_gap_hartree - 1.6, 1.e-13);
  s.check("overlap diagnostic", around.minimum_overlap - std::cos(pi / 64), 1.e-13);
  s.check("loop missing intersection", berry_phase(loop(64, 1.8, 0), 0).phase_rad, 1.e-13);
  const auto exact = pi * (1 - .4 / std::hypot(.4, .8));
  const auto coarse = berry_phase(loop(64, 0, .4), 0);
  const auto fine = berry_phase(loop(128, 0, .4), 0);
  s.require("complex avoided intersection converges to half solid angle",
            std::abs(std::abs(fine.phase_rad) - exact) < .27 * std::abs(std::abs(coarse.phase_rad) - exact));
  s.check("fine half-solid-angle limit", std::abs(fine.phase_rad) - exact, 3e-4);
  s.check("opposite band reverses phase", fine.phase_rad + berry_phase(loop(128, 0, .4), 1).phase_rad, 1e-12);
  s.require("degenerate path point refused", rejected([&] { berry_phase(loop(16, 1, 0), 0, 1.e-10); }));
  s.require("orthogonal neighboring projectors refused",
            rejected([] { berry_phase({vibronic(-1., 0.), vibronic(1., 0.), vibronic(1., 1.)}, 0); }));
  const Grid grid({{32, -8, .5, 1}, {32, -8, .5, 1}});
  const Hamiltonian h(grid, 2, [](const auto& q) { return vibronic(q[0], q[1]); });
  const auto x = gaussian(grid, {{-1.8, std::sqrt(.5), .9}, {0., std::sqrt(.5), 0.}}, {1., 0.});
  const auto out = SplitOperator(h, {.02, 4}).evolve(x, 80);
  const auto bands = h.band(out.state, 0, 1);
  s.require("exact intersection remains unassigned", bands.unresolved > 1e-5);
  s.check("adiabatic population closure", bands.selected + bands.other + bands.unresolved - out.remaining_probability,
          2e-13);
  s.check("entire degenerate doublet remains meaningful", h.band(out.state, 0, 2).selected - out.remaining_probability,
          2e-13);
  double node = 0, odd = 0;
  for (std::size_t i = 0; i < 32; ++i) {
    node += std::norm(out.state[1][i * 32 + 16]);
    for (std::size_t j = 1; j < 32; ++j)
      odd = std::max(odd, std::abs(out.state[1][i * 32 + j] + out.state[1][i * 32 + 32 - j]));
  }
  s.require("substantial transfer between diabatic channels", observe(h, out.state).electronic_density(1, 1).real() > .1);
  s.check("symmetry-protected nodal line", node, 1.e-15);
  s.check("odd transferred amplitude", odd, 1.e-8);
  const Hamiltonian lifted(grid, 2, [](const auto& q) { return vibronic(q[0], q[1], .25); });
  const auto broken = SplitOperator(lifted, {.02, 4}).evolve(x, 80);
  node = 0;
  for (std::size_t i = 0; i < 32; ++i)
    node += std::norm(broken.state[1][i * 32 + 16]);
  s.require("symmetry breaking lifts the node", node > 1.e-4);
  s.check("gapped bands leave no unresolved weight", lifted.band(broken.state, 0, 1).unresolved, 0.);
}

void absorption(Suite& s) {
  namespace spec = molecular_science::spectra;
  constexpr double omega = .008, mass = 1000, origin = .08, displacement = 1.2;
  const double scale = std::sqrt(mass * omega);
  const Grid g({{128, -6, 12. / 128, mass}});
  const Hamiltonian final(g, 1, [&](const auto& q) {
    Matrix v(1);
    v(0, 0) = origin + .5 * omega * std::pow(scale * q[0] - displacement, 2);
    return v;
  });
  const auto ground = gaussian(g, {{0., std::sqrt(.5) / scale, 0.}});
  const auto dipole = excite(g, ground[0], 1, [&](const auto& q) { return Channel{.7 + .28 * scale * q[0]}; });
  // One vibrational period with the final duplicate endpoint omitted.
  constexpr std::size_t length = 1024;
  const double dt = 2 * pi / (length * omega);
  const SplitOperator step(final, {dt, 4});
  const DipoleCorrelation c(step, dipole, .5 * omega, length - 1);
  s.check("preserve the vertical transition strength", c.strength() - (.7 * .7 + .28 * .28 / 2), 1e-14);
  s.require("correlation starts at zero time", c.values().size() == length && c.sample_interval_au() == dt);
  const double nu = omega * 219474.631363;
  const spec::FranckCondon model(
      {{nu}, {nu}, calx::linalg::Matrix::identity(1), {-displacement / spec::oscillator_scale(nu)}});
  const spec::TransitionDipole mu{{.7, 0., 0.}, {{.28, 0., 0.}}};
  const auto independent = model.absorption(nu * origin / omega, mu, {0, 10});
  s.check("transition moment sum rule", c.strength() - independent.exact_dipole_square, 1.e-14);
  double error = 0;
  for (std::size_t n = 0; n < 8; ++n) {
    const double strength = std::pow(independent.at(0, n).transition[0], 2);
    const double actual = omega * c.density(origin + n * omega);
    error = std::max(error, std::abs(actual - strength));
  }
  s.check("first eight vibronic strengths including linear dipole", error, 5.e-9);
  const auto sharp = c.profile(2048), broad = c.profile(2401, .0015);
  const auto sum = [](const auto& band) {
    return band.spacing_hartree * std::accumulate(band.strength_density.begin(), band.strength_density.end(), 0.);
  };
  s.check("discrete full-period spectral sum", sum(sharp) - c.strength(), 2e-13);
  s.check("Gaussian broadening preserves strength on odd FFT grid", sum(broad) - c.strength(), 2e-13);
  s.require("Fejer window gives a nonnegative finite-time profile",
            *std::min_element(sharp.strength_density.begin(), sharp.strength_density.end()) >= -2.e-10 &&
                *std::min_element(broad.strength_density.begin(), broad.strength_density.end()) >= -2.e-10);
  double diff = 0;
  for (std::size_t i = 5; i < broad.strength_density.size(); i += 71)
    diff = std::max(diff, std::abs(c.density(broad.energy_hartree[i], .0015) - broad.strength_density[i]));
  s.check("FFT versus selected frequencies", diff, 1e-11);
  s.require("line broadening reduces zero-phonon peak", c.density(origin, .0015) < c.density(origin));
  s.require("bad dipole dimension rejected",
            rejected([&] { excite(g, ground[0], 2, [](const auto&) { return Channel{1.}; }); }));
  s.require("dipole input with zero signal rejected",
            rejected([&] { DipoleCorrelation dark(step, State(1, Channel(g.size())), 0, 8); }));
  s.require("insufficient spectral bins rejected", rejected([&] { c.profile(2046); }));
  s.require("negative line width rejected", rejected([&] { c.density(origin, -1.e-4); }));
  s.require("aliased target frequency rejected", rejected([&] { c.density(1.03 * pi / dt); }));
  s.require("nonuniform correlation samples rejected", rejected([&] { DipoleCorrelation bad(step, dipole, 0, 15, 2); }));
  s.require("absorption requires unitary evolution", rejected([&] {
              DipoleCorrelation bad(SplitOperator(final, {dt, 2, Absorber{0, 1., 1., .01}}), dipole, 0, 16);
            }));
}

void eckart(Suite& s) {
  // The packet-average value differs from T at the mean momentum.
  constexpr double integrated = .5756449511653732;
  double previous = 1;
  for (double dt : {.08, .04, .02}) {
    const auto run = barrier(512, dt);
    const auto& e = run.evolution();
    s.check("absorbed and remaining probability balance", e.balance_error, 6.e-12);
    s.check("both plane currents agree", run.left_current()[0] - run.right_current()[0], 3.e-8);
    s.check("transmitted capture vs current", run.right_current()[0] - e.upper_loss[0], 1.e-8);
    const double error = std::abs(integrated - e.upper_loss[0]);
    if (dt < .08) s.require("Eckart packet error decays quadratically", error < .27 * previous && error > .23 * previous);
    previous = error;
    const auto peak = run.column(2, 0, .01);
    s.check("flux-normalized incident energy density", peak.incident_density - 2.5 * std::sqrt(2. / pi) / 2, 2.e-6);
    if (dt == .02) {
      s.check("transmitted total vs Gaussian-weighted exact quadrature", error, 1.4e-5);
      s.require("detectors silent at both endpoints",
                run.endpoint_density()[0] < 1e-16 && run.endpoint_density()[1] < 1e-15);
      s.check("small remaining packet", e.remaining_probability, 5e-10);
      s.require("uniform detector time grid", run.samples() == 1801 && run.sample_interval_au() == .08);
      for (double energy : {1.6, 2., 2.5}) {
        const auto column = run.column(energy, 0, 1.e-4);
        s.check("analytic energy-resolved barrier transmission", column.transmission - exact_barrier(energy), 2.3e-5);
        s.check("energy-resolved scattering balance", column.closure_error, 2.e-7);
        s.check("unwanted incident beam diagnostic", column.other_incident_ratio, 1.e-11);
      }
      s.require("tunneling below barrier", run.column(1.6, 0, .01).transmission > .25);
      s.require("finite bandwidth matters", std::abs(e.upper_loss[0] - peak.transmission) > .02);
      s.require("weak spectral tails rejected", rejected([&] { run.column(.1, 0, .1); }));
      s.require("spectral floor cannot be zero", rejected([&] { run.column(2., 0, 0.); }));
      s.require("channel threshold rejected", rejected([&] { run.column(0, 0, .01); }));
      s.require("temporal alias rejected", rejected([&] { run.column(40., 0, .01); }));
      s.require("absent incident channel rejected", rejected([&] { run.column(2., 1, .01); }));
    }
  }
  const auto early = barrier(512, .04, 24.);
  s.require("early termination reports residual probability and detector activity",
            early.evolution().remaining_probability > .9 && early.endpoint_density()[1] > .01);
  s.require("incomplete scattering does not force unit closure", std::abs(early.column(2., 0, .001).closure_error) > .05);
}

void nonadiabatic(Suite& s) {
  // Independent matching of the stationary fundamental matrix to incoming and
  // outgoing modes normalized to unit flux. See fixtures/wavepackets.py.
  const auto run = crossing(2048, 2.);
  const auto& e = run.evolution();
  s.check("two-channel absorption ledger", e.balance_error, 6.e-12);
  s.check("small residual survival", e.remaining_probability, 2e-6);
  s.check("channel zero current vs captured plus residual", run.right_current()[0] - e.upper_loss[0], 2e-6);
  s.check("channel one current vs capture", run.right_current()[1] - e.upper_loss[1], 5.e-8);
  s.require("endpoint density diagnostic", run.endpoint_density()[0] < 1e-12 && run.endpoint_density()[1] < 1.e-11);
  const std::array<double, 3> energies{.022, .026, .030};
  const std::array<Channel, 3> exact{{{{-.0006366313572873314, -.000939813774748241},
                                       {.0011644538010964023, .0005854583890786785},
                                       {.40459567631458815, .18085057841392962},
                                       {-.32623978049952146, .8349610921173212}},
                                      {{-.0004127837883884504, -.0007539724594042538},
                                       {.0008161593277449359, .00029810238699736434},
                                       {.44413401493442, .14557539808657413},
                                       {-.4288157249570276, .7730901373271459}},
                                      {{-.00027163883402237557, -.0006173954160857644},
                                       {.0005883488030823013, .00016699812082309325},
                                       {.4746407981254821, .12152207349790455},
                                       {-.5077832919168013, .7085928293801548}}}};
  double reflected = 0;
  for (std::size_t k = 0; k < 3; ++k) {
    const auto column = run.column(energies[k], 0, 1.);
    s.check("avoided crossing spectral closure", column.closure_error, 1.e-7);
    s.check("no incident second beam", column.other_incident_ratio, 2.e-10);
    for (std::size_t j = 0; j < 2; ++j) {
      const auto error = std::abs(column.reflected[j] - exact[k][j]);
      reflected = std::max(reflected, error);
      s.check("Tully I complex reflection", error, 2.2e-6);
      s.check("Tully I complex transmission", std::abs(column.transmitted[j] - exact[k][j + 2]), 2.5e-5);
      s.check("Tully I transmission probability", std::norm(column.transmitted[j]) - std::norm(exact[k][j + 2]), 3.1e-6);
    }
  }
  const auto coarse = crossing(1024, 2.);
  const auto at = coarse.column(.026, 0, 1.);
  s.require("spatial refinement resolves weak reflection", reflected < .1 * std::abs(at.reflected[0] - exact[1][0]));
  s.require("packet-integrated and single-energy probabilities differ",
            std::abs(e.upper_loss[0] - std::norm(run.column(.026, 0, 1.).transmitted[0])) > 1.e-4);
}

void controls(Suite& s) {
  const Grid grid({{32, -8., .5, 1.}});
  const auto free = [](const auto&) { return Matrix(1); };
  const Hamiltonian flat(grid, 1, free);
  const Hamiltonian oscillator(grid, 1, [](const auto& x) {
    Matrix v(1);
    v(0, 0) = .5 * x[0] * x[0];
    return v;
  });
  const auto packet = gaussian(grid, {{-2., .8, .51}});
  const auto refined = refine_time(oscillator, packet, {.2, 4}, 5, 1.e-5, 6);
  s.require("refinement accepts two small phase-sensitive differences",
            refined.converged && refined.history.size() >= 2 && refined.history.back().state_change < 1.e-5 &&
                refined.history[refined.history.size() - 2].state_change < 1.e-5);
  s.check("refinement keeps the final time", refined.finest.time_au - 1., 1e-15);
  s.require("refinement returns a usable unconverged state on budget exhaustion",
            !refine_time(oscillator, packet, {.2}, 5, 1.e-14, 2).converged);
  const Step damped{.2, 2, Absorber{0, 0., 3., .8}};
  const auto moving = gaussian(grid, {{2., .8, 1.4}});
  const auto absorbed = refine_time(flat, moving, damped, 20, 1.e-4, 7);
  s.require("absorbing time refinement compares the ledger",
            absorbed.converged && absorbed.history.front().loss_change > 1.e-5);
  s.require("one-sided absorber reports loss on the chosen side only",
            absorbed.finest.upper_loss[0] > .1 && absorbed.finest.lower_loss[0] == 0);
  const auto conditional = observe(flat, absorbed.finest.state);
  s.check("conditional electronic trace under loss", conditional.electronic_density(0, 0).real() - 1, 1e-13);
  s.check("raw band probability equals survival", flat.band(absorbed.finest.state, 0, 1).selected - conditional.survival,
          1e-13);
  auto scaled = moving;
  for (auto& v : scaled[0])
    v *= 2.;
  const auto unnormalized = SplitOperator(flat, damped).evolve(scaled, 20);
  const auto normalized = SplitOperator(flat, damped).evolve(moving, 20);
  s.check("unnormalized initial state keeps its weight", unnormalized.initial_probability - 4, 2e-14);
  s.check("absolute detector loss scales quadratically", unnormalized.upper_loss[0] - 4 * normalized.upper_loss[0], 1e-14);
  s.check("no implicit renormalization", unnormalized.remaining_probability - 4 * normalized.remaining_probability, 1e-14);

  // A periodic plane wave probes sign, phase, speed and time weights directly.
  // This short test uses exact monochromatic samples, not an isolated collision.
  const Hamiltonian two(grid, 2, [](const auto&) {
    Matrix v(2);
    v(1, 1) = 5.;
    return v;
  });
  State plane(2, Channel(grid.size()));
  const double k = 2 * pi * 4 / 16;
  for (std::size_t i = 0; i < grid.size(); ++i)
    plane[0][i] = std::polar(1 / std::sqrt(double(grid.size())), k * grid.coordinate(0, i));
  const auto run = Scattering(two, plane, {.01}, 21, {6, 24, {0., 5.}, {0., 5.}});
  const auto column = run.column(.5 * k * k, 0, 1.e-6);
  s.require("closed channels carry no outgoing flux", !column.right[1].open && !column.left[1].open &&
                                                          column.transmitted[1] == Complex{} &&
                                                          column.reflected[1] == Complex{});
  s.check("reference plane phase removed", std::abs(column.transmitted[0] - 1.), 2.e-13);
  s.check("plane-wave directional separation", std::abs(column.reflected[0]), 2.e-13);
  s.check("plane-wave temporal normalization", column.incident_density - (k / (2 * pi)) * .21 * .21 / 16, 4.e-15);
  s.check("odd number of quadrature intervals", run.left_current()[0] - .21 * k / 16, 2.e-14);
  s.check("equal rightward current at output", run.right_current()[0] - .21 * k / 16, 2.e-14);
  s.require("spatial Nyquist alias rejected", rejected([&] { run.column(30., 0, 1.e-6); }));
}

void failures(Suite& s) {
  const double inf = std::numeric_limits<double>::infinity();
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const Grid grid({{32, -8., .5, 1.}});
  const auto free = [](const auto&) { return Matrix(1); };
  const Hamiltonian h(grid, 1, free);
  const auto packet = gaussian(grid, {{-2., .8, .51}});
  s.require("empty grid rejected", rejected([] { Grid g({}); }));
  s.require("one-point axis rejected", rejected([] { Grid g({{1, 0, 1, 1}}); }));
  s.require("zero spacing rejected", rejected([] { Grid g({{2, 0, 0, 1}}); }));
  s.require("nonpositive mass rejected", rejected([] { Grid g({{2, 0, 1, -3}}); }));
  s.require("nonfinite mass rejected", rejected([&] { Grid g({{2, 0, 1, inf}}); }));
  s.require("unresolved coordinates rejected", rejected([] { Grid g({{2, 1.e30, 1, 1}}); }));
  s.require("shape overflow rejected before allocation",
            rejected([] { Grid g({{1u << 30, 0, 1, 1}, {1u << 30, 0, 1, 1}, {64, 0, 1, 1}}); }));
  s.require("invalid point or axis refused",
            rejected([&] { grid.coordinate(0, 32); }) && rejected([&] { grid.momentum(2, 0); }));
  s.require("bad FFT shape rejected", rejected([&] {
              Channel line(3);
              grid.transform(line);
            }));
  s.require("zero norm rejected", rejected([&] {
              State z(1, Channel(grid.size()));
              normalize(z);
            }));
  s.require("nonfinite amplitude rejected", rejected([&] { probability({{nan}}); }));
  s.require("unequal channel dimensions rejected", rejected([&] { probability({{1., 2.}, {3.}}); }));
  s.require("unequal overlap dimensions rejected", rejected([&] { overlap(packet, {{0.}}); }));
  s.require("missing Gaussian coordinate rejected", rejected([&] { gaussian(grid, {}); }));
  s.require("bad Gaussian width rejected", rejected([&] { gaussian(grid, {{0., 0., 1.}}); }));
  s.require("central frequency at Nyquist rejected", rejected([&] { gaussian(grid, {{0., 1., 2 * pi}}); }));
  s.require("zero electronic preparation rejected", rejected([&] { gaussian(grid, {{0., 1., 0.}}, {0., 0.}); }));
  s.require("non-Hermitian input rejected before diagonalization", rejected([&] {
              Hamiltonian invalid(grid, 2, [](const auto&) {
                Matrix v(2);
                v(0, 1) = 1.e-25;
                return v;
              });
            }));
  s.require("nonfinite potential rejected", rejected([&] {
              Hamiltonian invalid(grid, 1, [&](const auto&) {
                Matrix v(1);
                v(0, 0) = inf;
                return v;
              });
            }));
  s.require("potential channel mismatch rejected", rejected([&] { Hamiltonian invalid(grid, 2, free); }));
  s.require("potential storage mismatch rejected", rejected([&] {
              Hamiltonian invalid(grid, 2, [](const auto&) {
                Matrix v(2);
                v.a.pop_back();
                return v;
              });
            }));
  s.require("bad band rejected", rejected([&] { h.band(packet, 1, 2); }));
  s.require("invalid diagnostic bounds rejected", rejected([&] { observe(h, packet, .6); }));
  s.require("zero output cannot define conditional statistics",
            rejected([&] { observe(h, State(1, Channel(grid.size()))); }));
  s.require("incorrect prepared state dimensions rejected", rejected([&] { SplitOperator(h, {.1}).evolve({{1.}}, 1); }));
  s.require("zero step refused", rejected([&] { SplitOperator bad(h, {0}); }));
  s.require("unresolved phase refused", rejected([&] { SplitOperator bad(h, {1.e13}); }));
  s.require("unsupported order refused", rejected([&] { SplitOperator bad(h, {.1, 3}); }));
  const Absorber mask{0, 2., 2., .4, 3};
  s.require("no backward evolution with absorption", rejected([&] { SplitOperator bad(h, {-.1, 2, mask}); }));
  s.require("no negative stages with absorption", rejected([&] { SplitOperator bad(h, {.1, 4, mask}); }));
  s.require("absorber overlap refused", rejected([&] { SplitOperator bad(h, {.1, 2, Absorber{0, 9, 8, 1}}); }));
  s.require("negative absorption refused", rejected([&] { SplitOperator bad(h, {.1, 2, Absorber{0, 2, 2, -1}}); }));
  s.require("wrong absorber axis refused", rejected([&] { SplitOperator bad(h, {.1, 2, Absorber{1, 2, 2, 1}}); }));
  s.require("invalid convergence controls rejected", rejected([&] { refine_time(h, packet, {.1}, 5, 1e-3, 1); }));
  s.require("nonfinite tolerance rejected", rejected([&] { refine_time(h, packet, {.1}, 5, nan, 4); }));
  s.require("bad detector order rejected", rejected([&] { Scattering bad(h, packet, {.1}, 4, {26, 3, {0.}, {0.}}); }));
  s.require("exterior at wrong threshold rejected",
            rejected([&] { Scattering bad(h, packet, {.1}, 4, {6, 26, {1.}, {0.}}); }));
  s.require("nonfinite threshold rejected", rejected([&] { Scattering bad(h, packet, {.1}, 4, {6, 26, {nan}, {0.}}); }));
  s.require("detector inside absorber rejected",
            rejected([&] { Scattering bad(h, packet, {.1, 2, mask}, 4, {2, 26, {0.}, {0.}}); }));
  s.require("nonuniform sampling rejected", rejected([&] { Scattering bad(h, packet, {.1}, 5, {6, 26, {0.}, {0.}}, 2); }));
  s.require("surface scattering requires one dimension", rejected([&] {
              const Hamiltonian two(Grid({{4, -1, .5, 1}, {4, -1, .5, 1}}), 1, free);
              Scattering bad(two, State(1, Channel(16, 1.)), {.1}, 4, {3, 12, {0.}, {0.}});
            }));
}

} // namespace
int main() {
  Suite s;
  free_motion(s);
  dense_reference(s);
  intersection(s);
  absorption(s);
  eckart(s);
  nonadiabatic(s);
  controls(s);
  failures(s);
  return s.done();
}
