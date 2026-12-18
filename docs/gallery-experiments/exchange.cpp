#include <molecular_science/exchange/replicas.hpp>
#include <calx/quadrature/gauss.hpp>
#include <fstream>
#include <iomanip>

int main() {
  using namespace molecular_science::exchange;
  namespace geo = molecular_science::geometry;
  std::mt19937_64 rng(78578);
  const std::vector<double> t{200, 320, 500, 800, 1250};
  auto ladder = Ladder::from_positions(t, {{-.2, 0, 0}}, {1}, rng);
  auto energy = [](double q) { return 14 * std::pow(q * q - 1, 2) + 1.6 * q; };
  auto well = [&](const geo::Positions& x) {
    auto p = x[0];
    const double q = p.x / .2;
    return geo::Evaluation{energy(q) + 300 * (p.y * p.y + p.z * p.z),
                           {{-(56 * q * (q * q - 1) + 1.6) / .2, -600 * p.y, -600 * p.z}}};
  };
  std::ofstream walk("walk.csv"), est("reweight.csv");
  walk << "sweep,temperature,position\n";
  est << std::setprecision(12) << "temperature,exact,estimate,se\n";
  std::vector<double> u, y;
  for (int i = -1000; i < 10000; ++i) {
    auto frame = ladder.sweep(well, .0015, 20, 25, rng);
    if (i < 0) continue;
    for (std::size_t j = 0; j < t.size(); ++j) {
      const double x = ladder.at(j).x[0].x;
      if (i < 250 && !frame.walker[j]) walk << i << ',' << t[j] << ',' << x << '\n';
      if (i % 5 == 0) {
        u.push_back(frame.potential[j]);
        y.push_back(x > 0);
      }
    }
  }
  auto quadrature = calx::quadrature::gauss_legendre(128);
  for (double temp : {200., 250., 300., 400., 500., 650., 800., 1000., 1250.}) {
    auto w = [&](double q) { return std::exp(-energy(q) / (geo::gas_constant * temp)); };
    double right = quadrature.on(0., 4., w), left = quadrature.on(-4., 0., w);
    auto m = temperature_mbar(t, u, y, temp, 200);
    est << temp << ',' << right / (left + right) << ',' << m.mean.value << ',' << m.mean.standard_error << '\n';
  }
  return !(walk && est);
}
