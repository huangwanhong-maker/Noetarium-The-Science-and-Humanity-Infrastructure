// Read aligned dry spectra and CCN counts from tests/ace.py.
// The held-out observations never enter the fit.
#include <chemistry/aerosol/activation.hpp>

#include <iomanip>
#include <iostream>
#include <vector>

using namespace chemistry::aerosol;

int main() {
  std::size_t bins = 0;
  if (!(std::cin >> bins) || bins == 0 || bins > 10000) return 1;
  std::vector<double> edges(bins + 1), counts(bins), grid;
  for (double& d : edges)
    if (!(std::cin >> d)) return 1;
  for (int i = 1; i <= 75; ++i)
    grid.push_back(i / 50.);
  std::vector<Observation> train, test;
  int training = 0;
  while (std::cin >> training) {
    double temperature, ss, ccn;
    if (!(std::cin >> temperature >> ss >> ccn) || (training != 0 && training != 1)) return 1;
    for (double& n : counts)
      if (!(std::cin >> n)) return 1;
    Water water{temperature, 997., water_surface_tension(temperature)};
    (training ? train : test).push_back({Spectrum(edges, counts), ss, ccn, water});
  }
  if (!std::cin.eof() || train.empty() || test.empty()) return 1;
  auto fit = fit_mixing(train, grid);
  std::cout << std::setprecision(17) << fit.single_kappa << ' ' << fit.single_rmse_cm3 << ' ' << fit.external.lower_kappa
            << ' ' << fit.external.upper_kappa << ' ' << fit.external.upper_share << ' ' << fit.external_rmse_cm3 << '\n';
  for (const auto& o : test) {
    for (double k : {.3, .6, fit.single_kappa})
      std::cout << o.dry.activated_cm3(o.supersaturation, k, o.water) << ' ';
    std::cout << fit.external.predict_cm3(o.dry, o.supersaturation, o.water) << '\n';
  }
}
