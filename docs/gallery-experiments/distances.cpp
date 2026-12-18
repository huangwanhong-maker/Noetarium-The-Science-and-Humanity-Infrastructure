#include <astronomy/cosmology/distance_likelihood.hpp>
#include <astronomy/gravitational_waves/sirens.hpp>
#include <array>
#include <iomanip>
#include <fstream>

int main(int argc, char** argv) {
  if (argc != 2) return 2;
  const std::string dir = std::string(argv[1]) + "/";
  namespace gw = astronomy::gravitational_waves;
  namespace cosmo = astronomy::cosmology;
  const auto b = cosmo::BaoLikelihood::read(dir + "desi-dr2-bao/mean.txt", dir + "desi-dr2-bao/covariance.txt");
  const auto c = cosmo::CandleLikelihood::pantheon_plus(dir + "pantheon-plus/pantheon-plus.dat",
                                                        dir + "pantheon-plus/pantheon-plus-stat-sys.cov");
  std::ofstream curves("distances.csv");
  curves << std::setprecision(14) << "matter,bao,candles,joint,drift\n";
  for (int k = 0; k <= 160; ++k) {
    const cosmo::LateUniverse x{.24 + .001 * k};
    const double bao = b.profile(x).chi_squared, sn = c.profile(x).chi_squared;
    curves << x.matter << ',' << bao << ',' << sn << ',' << bao + sn << ',' << bao + c.profile(x, true).chi_squared
           << '\n';
  }
  std::ifstream in(dir + "gw170817-low-spin/distances.txt");
  std::vector<double> d, grid;
  double x;
  while (in >> x)
    d.push_back(x);
  if (d.size() != 3952) throw std::runtime_error("expected 3952 GW170817 distance samples");
  for (int i = 0; i <= 1400; ++i)
    grid.push_back(20 + .1 * i);
  const std::array events{gw::SirenEvent::volume_prior({3017, 166}, d)};
  auto p = gw::hubble_posterior(gw::SirenPopulation::euclidean(30000., 150.), events, grid);
  std::ofstream posterior("siren.csv");
  posterior << std::setprecision(13) << "h0,density\n";
  for (std::size_t i = 0; i < grid.size(); ++i)
    posterior << grid[i] << ',' << p.density[i] << '\n';
  return !(curves && posterior);
}
