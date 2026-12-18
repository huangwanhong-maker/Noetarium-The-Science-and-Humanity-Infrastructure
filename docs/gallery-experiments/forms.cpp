// Six numerical experiments. Run in an ignored build directory via forms.py.
#include <morphe/algebra/finite_schemes.hpp>
#include <molecular_science/thermochemistry/examples.hpp>
#include <molecular_science/thermochemistry/sensitivity.hpp>
#include <physis/quantum/matrix_product.hpp>
#include <physis/geometry/hyperbolic.hpp>
#include <developmental_biology/tissues/vertex.hpp>
#include <evolution/phylogeny/comparative.hpp>
#include <array>
#include <fstream>
#include <iomanip>
#include <numbers>
#include <numeric>

namespace {
auto csv(const char* name, const char* labels) {
  std::ofstream file(name);
  file.exceptions(std::ios::failbit | std::ios::badbit);
  file << std::setprecision(16) << labels << '\n';
  return file;
}
void check(bool ok) {
  if (!ok) throw std::runtime_error("gallery consistency check failed");
}

void intersections() {
  using namespace morphe::algebra::ideals;
  Ring r{2};
  const auto x = Polynomial::variable(r, 0), y = Polynomial::variable(r, 1);
  auto out = csv("intersections.csv", "p,length,points,real");
  auto solutions = csv("solutions.csv", "p,x,y");
  for (int j = -61; j <= 51; ++j) {
    Q p(j, 40);
    Polys input{x * x + y * y - Polynomial(r, 1), y - x * x - Polynomial(r, p)};
    auto basis = groebner(r, input);
    FiniteScheme scheme(basis);
    auto counts = scheme.counts();
    check(counts.length == 4);
    out << p.to_double() << ',' << counts.length << ',' << counts.complex_points << ',' << counts.real_points << '\n';
    if (j == -45 || j == -50) {
      auto rep = scheme.parameterize({1, 0});
      const auto roots = isolate(rep.equation, Q(1, 100000));
      check(roots.size() == counts.real_points);
      for (const auto& interval : roots) {
        Q t = (interval.lower + interval.upper) / Q(2);
        solutions << p.to_double() << ',' << t.to_double() << ',' << rep.coordinates[1].evaluate({t}).to_double() << '\n';
      }
    }
  }
}

void heat_capacity() {
  using namespace molecular_science::thermochemistry;
  auto out = csv("capacity.csv", "temperature,co,h2o,co2,h2,ch4,frozen,equilibrium");
  for (int t = 475; t <= 1475; t += 5) {
    const std::array gases{GasSpecies{{1, 0, 1}, gri30::co.at(t)}, GasSpecies{{0, 2, 1}, gri30::h2o.at(t)},
                           GasSpecies{{1, 0, 2}, gri30::co2.at(t)}, GasSpecies{{0, 2, 0}, gri30::h2.at(t)},
                           GasSpecies{{1, 4, 0}, gri30::ch4.at(t)}};
    auto r = thermal_response(gases, std::array{1., 1., 0., 0., 0.}, 2.4e5);
    check(r.equilibrium_cp >= r.frozen_cp && r.equilibrium.max_relative_imbalance < 1e-10);
    out << t;
    for (auto n : r.equilibrium.moles)
      out << ',' << n;
    out << ',' << r.frozen_cp << ',' << r.equilibrium_cp << '\n';
  }
}

void tissue() {
  using namespace developmental_biology::tissues;
  Sheet patch{{{-.24, 0}, {.24, 0}, {-1, 1}, {1, 1}, {1, -1}, {-1, -1}},
              {{{0, 1, 3, 2}, 1, 4}, {{1, 0, 5, 4}, 1, 4}, {{0, 2, 5}, 1, 4}, {{1, 4, 3}, 1, 4}}};
  auto out = csv("cells.csv", "step,cell,vertex,x,y,area");
  for (int step = 0; step < 2; ++step) {
    if (step) patch = exchange(patch, 0, 1, .48);
    auto info = evaluate(patch);
    check(std::abs(std::accumulate(info.area.begin(), info.area.end(), 0.) - 4) < 1e-13);
    for (std::size_t c = 0; c < patch.cells.size(); ++c)
      for (auto v : patch.cells[c].vertices) {
        auto [x, y] = patch.positions[v];
        out << step << ',' << c << ',' << v << ',' << x << ',' << y << ',' << info.area[c] << '\n';
      }
  }
}

void spin() {
  using namespace physis::quantum;
  constexpr std::size_t n = 31;
  auto h = xxz_chain(n, .5, 0., false);
  auto bonds = bond_hamiltonians(h);
  std::string bits(n, '0');
  bits[n / 2] = '1';
  MatrixProductState psi(bits);
  auto out = csv("transport.csv", "time,site,probability");
  auto entropy = csv("entropy.csv", "time,centre,outer,tail");
  for (int row = 0; row <= 180; ++row) {
    if (row) tebd(psi, bonds, .05, 5, BondLimit{4, 1e-14});
    double total = 0, left = 0;
    for (std::size_t i = 0; i < n; ++i) {
      auto basis = std::string(n, '0');
      basis[i] = '1';
      const auto probability = std::norm(psi.amplitude(basis));
      total += probability;
      if (i < n / 2) left += probability;
      out << row * .05 << ',' << int(i) - int(n / 2) << ',' << probability << '\n';
    }
    double mid = psi.entropy(n / 2);
    check(std::abs(total - 1) < 1e-9);
    if (left > 0 && left < 1) check(std::abs(mid + left * std::log(left) + (1 - left) * std::log1p(-left)) < 1e-9);
    entropy << row * .05 << ',' << mid << ',' << psi.entropy(9) << ',' << psi.entropy(4) << '\n';
  }
}

void triangles() {
  using namespace physis::geometry;
  const PoincareBall<2> plane(1.);
  auto edges = csv("edges.csv", "radius,side,x,y");
  auto area = csv("hyperbolic.csv", "radius,area,angle,length");
  constexpr auto pi = std::numbers::pi;
  for (int i = 1; i <= 198; ++i) {
    const double r = i / 200.;
    std::array<Point<2>, 3> v{};
    for (int k = 0; k < 3; ++k)
      v[k] = {r * std::cos(pi / 2 + 2 * k * pi / 3), r * std::sin(pi / 2 + 2 * k * pi / 3)};
    double a = plane.triangle_area(v[0], v[1], v[2]);
    auto u = plane.log_map(v[0], v[1]), w = plane.log_map(v[0], v[2]);
    const double angle = std::acos((u[0] * w[0] + u[1] * w[1]) / (std::hypot(u[0], u[1]) * std::hypot(w[0], w[1])));
    check(std::abs(pi - a - 3 * angle) < 1e-11);
    area << r << ',' << a << ',' << angle << ',' << plane.distance(v[0], v[1]) << '\n';
    if (i == 60 || i == 122 || i == 178)
      for (int j = 0; j < 3; ++j)
        for (int k = 0; k <= 100; ++k) {
          auto p = plane.interpolate(v[j], v[(j + 1) % 3], k / 100.);
          edges << r << ',' << j << ',' << p[0] << ',' << p[1] << '\n';
        }
  }
}

void branches() {
  using namespace evolution::phylogeny;
  using namespace evolution::phylogeny::comparative;
  Tree tree;
  tree.rooted = true;
  tree.add(-1);
  tree.add(0, 1.1);
  tree.add(1, .9);
  tree.add(1, .9);
  tree.add(0, 2);
  Observations observations(5);
  observations[2] = Normal{1., .015};
  observations[3] = Normal{.45, .015};
  observations[4] = Normal{-.85, .015};
  auto out = csv("branches.csv", "model,branch,time,mean,sd");
  for (int i = 0; i < 2; ++i) {
    Posterior posterior(tree, observations, Diffusion{.4, double(i), 0}, Normal{0, .25});
    for (int j = 1; j < 5; ++j)
      for (int k = 0; k <= 80; ++k) {
        const auto time = tree[j].length * (k / 80.);
        const auto point = posterior.along(j, time);
        check(point.variance >= 0);
        out << i << ',' << j << ',' << time + ((j == 2 || j == 3) ? 1.1 : 0) << ',' << point.mean << ','
            << std::sqrt(point.variance) << '\n';
      }
  }
}
} // namespace

int main() {
  intersections();
  heat_capacity();
  tissue();
  spin();
  triangles();
  branches();
}
