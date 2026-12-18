// Two dynamical experiments and the detector-level fit of a spectrum.
// Build and input conventions in README.md.
#include <astronomy/emission_lines/emission_lines.hpp>
#include <molecular_science/quantum_dynamics/scattering.hpp>
#include <physis/quantum/currents.hpp>

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

std::ofstream table(const char* name, const char* columns) {
  std::ofstream out(name);
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out << std::setprecision(17) << columns << '\n';
  return out;
}

void contacts() {
  using namespace physis::quantum;
  using namespace physis::quantum::open::currents;
  const double a = 1.2, b = 3.1, total = a + b;
  auto dynamics = lindbladian(Operator(2), {std::sqrt(a) * dagger(lowering()), std::sqrt(b) * lowering()});
  auto stats = table("contacts.csv", "efficiency,delay,first_in,first_out,duration,noise");
  for (double p : {1., .85, .5}) {
    Monitor m(dynamics, counters(Vector{p, p}));
    for (int j = 0; j <= 200; ++j) {
      double delay = j / 160., t = std::pow(10., -2. + 4. * j / 200.);
      auto c = m.correlation(delay);
      auto v = m.covariance(t);
      double noise = (v(0, 0) + v(1, 1) - 2 * v(0, 1)) / (t * (m.mean()[0] + m.mean()[1]));
      double expected = 1 - p + p * (-std::expm1(-total * t)) / (total * t);
      if (std::abs(noise - expected) > 1e-10 ||
          std::abs(c(1, 0) - p * p * a * b * b * b * std::exp(-total * delay) / (total * total)) > 1e-10)
        throw std::runtime_error("contact reference");
      stats << p << ',' << delay << ',' << c(1, 0) << ',' << c(0, 1) << ',' << t << ',' << noise << '\n';
    }
  }
}

void collision() {
  using namespace molecular_science::quantum_dynamics::packet;
  constexpr double dx = 80. / 2048;
  Hamiltonian h(Grid({{2048, -40., dx, 2000.}}), 2, [](const Coordinates& x) {
    Matrix v(2);
    v(0, 0) = std::copysign(-.01 * std::expm1(-1.6 * std::abs(x[0])), x[0]);
    v(1, 1) = -v(0, 0);
    v(0, 1) = v(1, 0) = .005 * std::exp(-x[0] * x[0]);
    return v;
  });
  auto input = gaussian(h.grid(), {{-20., 1.2, 12.}}, {1., 0.});
  Step step{2., 2, Absorber{0, 12., 12., .03, 3}};
  auto snapshots = table("packets.csv", "time,x,upper,lower");
  auto state = SplitOperator(h, step).evolve(
      input, 3350,
      [&](auto, double t, const State& s) {
        for (std::size_t j = 0; j < s[0].size(); j += 2)
          snapshots << t << ',' << j * dx - 40 << ',' << std::norm(s[0][j]) / dx << ',' << std::norm(s[1][j]) / dx << '\n';
      },
      25);
  if (std::abs(state.balance_error) > 1e-9) throw std::runtime_error("packet norm");
  const Scattering run(h, input, step, 8400, {768, 1280, {-.01, .01}, {.01, -.01}, 2.e-9}, 2);
  auto flux = table("branching.csv", "energy,incident,upper,lower,closure");
  for (int i = -55; i <= 55; ++i) {
    auto c = run.column(.026 + i * .0001, 0, .1);
    if (std::abs(c.closure_error) > 1e-3 || c.other_incident_ratio > 1e-8) throw std::runtime_error("detector planes");
    flux << c.energy_hartree << ',' << c.incident_density << ',' << std::norm(c.transmitted[0]) << ','
         << std::norm(c.transmitted[1]) << ',' << c.closure_error << '\n';
  }
}

int galaxy() {
  using namespace astronomy::emission_lines;
  std::vector<Arm> arms(18);
  for (auto& arm : arms) {
    arm.degree = 2;
    arm.bins.resize(120);
    for (auto& b : arm.bins)
      if (!(std::cin >> b.lower_nm >> b.upper_nm >> b.density >> b.error >> b.instrument_mps >> b.masked)) return 2;
  }
  Model model(arms, optical_nebular());
  auto result = search(model, Search{0, .13});
  auto peak = result.modes.at(0).profile;
  auto diagnosis = model.diagnose(peak.z, peak.dispersion_mps);
  std::cout << std::setprecision(17) << peak.z << " " << peak.dispersion_mps << '\n';
  for (const auto& arm : diagnosis.arms)
    for (std::size_t k = 0; k < arm.lines.size(); ++k)
      std::cout << arm.continuum[k] << ' ' << arm.lines[k] << '\n';
  return 0;
}

} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--sdss") return galaxy();
  if (argc != 1) return 2;
  contacts();
  collision();
}
