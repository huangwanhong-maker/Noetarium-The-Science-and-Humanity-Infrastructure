// Reads ThermoML rows normalized by vanillin.py. No network IO here.
#include <chemistry/thermonet/prediction.hpp>

#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
using namespace chemistry::thermonet;
const Vector sublimation{-1, 0, 1}, vaporization{0, -1, 1}, fusion{-1, 1, 0};
struct Datum {
  int series;
  double t, value, expanded95;
};

void run(const std::vector<Datum>& data, unsigned degree, double rho, bool pressures_only) {
  const ThermalModel model({{"crystal", {8, 8, 3}}, {"liquid", {8, 8, 3}}, {"gas", {8, 8, 3}}}, 340, 290, 390, degree);
  std::vector<Observation> records, training, effusion;
  double melting = 0, latent = 0;
  for (const auto& d : data) {
    if (d.series == 1) {
      melting = d.value;
      continue;
    }
    if (d.series == 2) {
      latent = 1000 * d.value;
      continue;
    }
    const bool pressure = d.series >= 5;
    if (pressures_only && !pressure) continue;
    const auto& nu = (d.series == 4 || d.series == 6) ? vaporization : sublimation;
    const auto prop = pressure ? Property::log_equilibrium : Property::enthalpy;
    // Gas standard pressure 100 kPa. Calorimetry in kJ/mol.
    const double value = pressure ? std::log(d.value / 100) : 1000 * d.value;
    const double sigma = (d.expanded95 / 1.959963984540054) * (pressure ? 1 / d.value : 1000);
    Vector shared(2);
    if (pressure) shared[d.series == 7 ? 1 : 0] = std::sqrt(rho) * sigma;
    const double independent = pressure ? std::sqrt(1 - rho) * sigma : sigma;
    Observation obs{{model.reaction(nu, prop, d.t), independent, shared}, value};
    records.push_back(obs);
    (d.series == 7 ? effusion : training).push_back(obs);
  }
  const Fit fit(records);
  const auto x = crossing(model, fit, fusion, 345, 365);
  const auto& t = x.temperature;
  const auto& h = x.enthalpy;
  const auto score = audit(Fit(training), effusion);
  const auto possible = model.reaction(vaporization, Property::log_equilibrium, 355);
  const auto plan = design(fit, x.temperature_gradient, std::array{Instrument{possible, 0.01}});
  // Each row reports one scenario. See COLUMNS in vanillin.py.
  std::cout << degree << ' ' << rho << ' ' << pressures_only << ' ' << fit.measurements() << ' ' << fit.rank() << ' '
            << fit.degrees_of_freedom() << ' ' << fit.chi_square() << ' ' << t.value << ' ' << t.standard_error << ' '
            << h.value << ' ' << h.standard_error << ' ' << x.covariance_T_H << ' ' << t.shared[0] << ' ' << t.shared[1]
            << ' ' << score.chi_square << ' ' << score.negative_log_likelihood << ' ' << plan.posterior_sd << ' '
            << melting << ' ' << latent << '\n';
}
} // namespace

int main() {
  try {
    std::array<int, 8> counts{};
    std::vector<Datum> data;
    for (Datum d{}; std::cin >> d.series >> d.t >> d.value >> d.expanded95;) {
      if (d.series < 1 || d.series > 7 || !(d.value > 0 && d.expanded95 > 0))
        throw std::invalid_argument("unexpected ThermoML row");
      data.push_back(d);
      ++counts[d.series];
    }
    if (!std::cin.eof() || counts != std::array<int, 8>{0, 1, 1, 1, 1, 16, 30, 35})
      throw std::invalid_argument("expected vanillin ThermoML rows from vanillin.py");
    std::cout << std::setprecision(17);
    run(data, 0, 0, false);
    run(data, 0, 0, true);
    run(data, 0, 0.25, false);
    run(data, 1, 0, false);
    run(data, 2, 0, false);
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
