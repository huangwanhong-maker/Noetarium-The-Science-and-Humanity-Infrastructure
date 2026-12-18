// Standard input from observations.py, with explicit units and orientations.
#include <geography/deformation/ambiguity.hpp>
#include <geography/deformation/motion.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace geography::deformation;

void etna(std::size_t n, std::size_t m) {
  Vector years(n);
  std::vector<Pair> pairs(m);
  for (auto& t : years)
    std::cin >> t;
  // A controlled reference sensitivity analysis. With 0.8 mm^2 of
  // independent pixel noise and a common mode, subtracting a four-cell
  // average gives exactly 1 mm^2 for the target contrast.
  Matrix pixel(5);
  for (std::size_t i = 0; i < 5; i++)
    for (std::size_t j = 0; j < 5; j++)
      pixel(i, j) = 1 + .8 * (i == j);
  std::vector<Pair> alternate;
  Vector pair_sd;
  for (auto& e : pairs) {
    std::cin >> e.from >> e.to >> e.change;
    Vector site{e.change, 0., 0., 0., 0.};
    for (std::size_t i = 1; i < 5; i++)
      std::cin >> site[i];
    const auto patch = reference_patch(site, Vector{0., 1., 1., 1., 1.}, pixel);
    if (!patch) throw std::runtime_error("incomplete spatial reference");
    alternate.push_back({e.from, e.to, patch->relative[0]});
    pair_sd.push_back(std::sqrt(patch->covariance(0, 0)));
  }
  const Network other(n, alternate, pair_covariance(alternate, pair_sd, independent(Vector(n, 2.))));
  std::cout << "alternate_trend " << kinematics(other, years, true).coefficients[0] << '\n';
  const auto uncorrelated = independent(Vector(m, 1.));
  const auto correlated = pair_covariance(pairs, Vector(m, 1.), independent(Vector(n, 2.)));
  const Network base(n, pairs, uncorrelated), network(n, pairs, correlated);
  const auto simple = kinematics(base, years, true);
  const auto shared = kinematics(network, years, true);
  auto change = network.difference(0, n - 1);
  if (!change) throw std::runtime_error("endpoint difference is unidentified");
  std::cout << "components " << network.components() << "\nloops " << network.degrees_of_freedom() << "\nclosure_chi "
            << network.chi_square() << "\nchange " << change->value << "\nchange_sd " << change->sd << "\ntrend "
            << shared.coefficients[0] << "\ntrend_sd " << std::sqrt(shared.covariance(0, 0)) << "\ntrend_independent "
            << simple.coefficients[0] << "\ntrend_independent_sd " << std::sqrt(simple.covariance(0, 0)) << "\ntrend_chi "
            << shared.chi_square << '\n';
  std::size_t bridges = 0;
  double worst = 0.;
  for (std::size_t k = 0; k < m; k++) {
    const auto e = network.innovation(k);
    if (e)
      worst = std::max(worst, std::abs(e->standardized));
    else
      ++bridges;
  }
  const auto scan = profile(network, 28.);
  std::cout << "bridges " << bridges << "\nmax_z " << worst << "\nprofile_min " << scan.best.chi_square
            << "\nprofile_count " << scan.evaluated << "\nprofile_ties " << scan.tied << '\n';

  // A deliberate fault, kept separate from the observational analysis.
  pairs[0].change += 28.;
  const auto injected = profile(Network(n, pairs, correlated), 28.);
  std::cout << "injected_recovered " << (injected.unique() && injected.best.excess == std::vector<Slip>{{0, 1}}) << '\n';
  for (std::size_t i = 0; i < n; i++)
    std::cout << "epoch " << network.datum(i) << ' ' << network.supported(i) << ' ' << network.displacements()[i] << '\n';
  for (std::size_t i = 0; i < n; i++) {
    std::cout << "covariance";
    for (std::size_t j = 0; j < n; j++)
      std::cout << ' ' << network.covariance()(i, j);
    std::cout << '\n';
  }
}

void iceland(std::size_t m) {
  std::vector<Match> rows(m);
  for (auto& r : rows)
    std::cin >> r.site >> r.block >> r.radar >> r.ground;
  const auto a = agreement(rows);
  std::cout << "sites " << a.sites << "\nblocks " << a.blocks << "\nrms " << a.rms << "\ncentered " << a.centered_rms
            << "\npair_rms " << a.pair_rms << "\ndelete_min " << a.min_without_block << "\ndelete_max "
            << a.max_without_block << '\n';
}
} // namespace

int main() try {
  std::cin.exceptions(std::ios::failbit | std::ios::badbit);
  std::cout << std::setprecision(17);
  std::string mode;
  std::size_t m;
  std::cin >> mode >> m;
  if (!m || m > 1000) throw std::invalid_argument("expected up to 1000 records");
  if (mode == "iceland")
    iceland(m);
  else if (mode == "etna") {
    std::size_t n;
    std::cin >> n;
    if (!n || n > 500) throw std::invalid_argument("expected up to 500 acquisitions");
    etna(n, m);
  } else
    throw std::invalid_argument("unknown dataset");
} catch (const std::exception& e) {
  std::cerr << e.what() << '\n';
  return 1;
}
