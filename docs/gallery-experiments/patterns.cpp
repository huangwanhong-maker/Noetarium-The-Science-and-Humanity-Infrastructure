// Plates 20–25. Each table is produced by the corresponding tested library.
#include <developmental_biology/botany/packing.hpp>
#include <physis/geometry/periods.hpp>
#include <chemistry/solutions/confinement.hpp>
#include <astronomy/stellar_dynamics/distribution.hpp>
#include <physis/quantum/gaussian.hpp>
#include <morphe/algebra/rewriting.hpp>

#include <fstream>
#include <iomanip>
#include <numbers>
#include <set>

namespace {
using std::numbers::pi;
auto csv(const char* path, const char* labels) {
  std::ofstream out(path);
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out << std::setprecision(16) << labels << '\n';
  return out;
}
void check(bool test) {
  if (!test) throw std::runtime_error("pattern consistency check failed");
}

void flower() {
  using namespace developmental_biology::botany;
  auto out = csv("flower.csv", "model,angle,index,x,y,z,nearest,spacing");
  auto head = Receptacle::cap(1., 1.15);
  for (int model = 0; model < 2; ++model) {
    const auto angle = model ? golden_angle : 2 * pi * 5 / 13;
    const auto sites = head.spiral(377, angle);
    auto x = positions(sites);
    auto distances = spacing(x);
    check(std::abs(fit_divergence(x).divergence - angle) < 1e-11);
    for (size_t i = 0; i < x.size(); ++i) {
      out << model << ',' << angle << ',' << i << ',' << x[i][0] << ',' << x[i][1] << ',' << x[i][2] << ','
          << distances.nearest[i] << ',' << distances.distance[i] << '\n';
    }
  }
}

void ring() {
  using namespace physis::geometry;
  auto out = csv("ring.csv", "face,x,y,z,u,v,ratio");
  constexpr size_t n = 44, m = 24;
  SurfaceGeometry::Mesh mesh;
  auto id = [](size_t i, size_t j) { return (i % n) * m + j % m; };
  for (size_t i = 0; i < n; ++i)
    for (size_t j = 0; j < m; ++j) {
      const double u = 2 * pi * i / n, v = 2 * pi * j / m;
      const double radius = 2.4 + std::cos(v), x = radius * std::cos(u), y = radius * std::sin(u), z = std::sin(v);
      mesh.points.push_back({1.2 * x, y, .85 * z + .22 * x});
      mesh.triangles.push_back({id(i, j), id(i + 1, j), id(i + 1, j + 1)});
      mesh.triangles.push_back({id(i, j), id(i + 1, j + 1), id(i, j + 1)});
    }
  SurfacePeriods::Path a, b;
  for (size_t i = 0; i <= n; ++i)
    a.push_back(id(i, 0));
  for (size_t j = 0; j <= m; ++j)
    b.push_back(id(0, j));
  SurfacePeriods p{SurfaceGeometry(mesh)};
  const auto t = p.torus(a, b);
  check(t.min_area_ratio > 0 && std::abs(p.wedge(t.du, t.dv) - 1.) < 1e-10);
  double area = 0;
  for (auto& f : p.surface().faces())
    area += f.area;
  long double sum = 0;
  for (size_t i = 0; i < mesh.triangles.size(); ++i) {
    auto f = mesh.triangles[i];
    const auto origin = t.uv[f[0]];
    const std::array<size_t, 2> ab{f[0], f[1]}, ac{f[0], f[2]};
    const double u1 = p.integrate(t.du, ab), u2 = p.integrate(t.du, ac);
    const double v1 = p.integrate(t.dv, ab), v2 = p.integrate(t.dv, ac);
    const auto delta = .5 * (u1 * v2 - u2 * v1);
    sum += delta;
    const double ratio = delta * area / p.surface().faces()[i].area;
    const double u[]{origin[0], origin[0] + u1, origin[0] + u2};
    const double v[]{origin[1], origin[1] + v1, origin[1] + v2};
    for (int k = 0; k < 3; ++k) {
      auto [x, y, z] = mesh.points[f[k]];
      out << i << ',' << x << ',' << y << ',' << z << ',' << u[k] << ',' << v[k] << ',' << ratio << '\n';
    }
  }
  check(std::abs(sum - 1) < 1e-10);
}

void slit_forces() {
  using namespace chemistry::solutions::surface;
  auto potential = csv("slit.csv", "x,equal,opposite");
  auto forces = csv("force.csv", "width,equal,opposite");
  Electrolyte bath(7., {{.01, 1}, {.01, -1}});
  Boundary positive{{}, Control::potential, .040}, negative{{}, Control::potential, -.040};
  for (int i = 0; i <= 140; ++i) {
    const auto width = 2. + i * .1;
    auto a = slit(bath, width * 1e-9, positive, positive, {256});
    auto b = slit(bath, width * 1e-9, positive, negative, {256});
    check(a.disjoining_pressure > 0 && b.disjoining_pressure < 0);
    check(std::max(std::abs(a.charge_residual), std::abs(b.charge_residual)) < 1e-9);
    forces << width << ',' << a.disjoining_pressure * 1e-3 << ',' << b.disjoining_pressure * 1e-3 << '\n';
    if (i == 60)
      for (size_t j = 0; j < a.potential.size(); ++j) {
        potential << j * width / (a.potential.size() - 1) << ',' << 1e3 * a.potential[j] << ',' << 1e3 * b.potential[j]
                  << '\n';
      }
  }
}

void velocity() {
  using namespace astronomy::stellar_dynamics;
  auto out = csv("velocities.csv", "q,isotropic,radial,invalid,v,los,r,t");
  auto iso = SphericalDF::plummer_model(1, 1);
  auto model = SphericalDF::plummer_model(1, 1, 1, 1.3);
  auto invalid = SphericalDF::plummer_model(1, 1, 1, .65);
  std::array<double, 3> sums{};
  constexpr double step = 2.6 / 300;
  for (int i = 0; i <= 300; ++i) {
    const auto q = i / 300., v = (i - 150) * step;
    out << q << ',' << iso.distribution(q) << ',' << model.distribution(q) << ',' << invalid.distribution(q) << ',' << v;
    for (int j = 0; j < 3; ++j) {
      auto profile = model.projected(.8, v, static_cast<VelocityChannel>(j));
      sums[j] += step * profile.density;
      out << ',' << profile.density;
    }
    out << '\n';
  }
  for (auto sum : sums)
    check(std::abs(sum - 1) < 1e-6);
  check(invalid.distribution(.99) < 0);
}

void squeezing() {
  using namespace physis::quantum::gaussian;
  auto out = csv("squeezing.csv", "t,r,excitation,entanglement");
  const auto rate = .5;
  Matrix h(4);
  h(0, 2) = h(2, 0) = h(1, 3) = h(3, 1) = .7;
  for (double r : {.09, .17, .32}) {
    auto u = std::sqrt(rate) * std::cosh(r), v = std::sqrt(rate) * std::sinh(r);
    auto model = lindblad(h, {ladder(2, 0, u, v), ladder(2, 1, u, v)});
    auto start = State::thermal({0., 0.});
    for (int i = 0; i <= 300; ++i) {
      double t = i / 25.;
      auto state = model.channel(t)(start);
      check(std::abs(state.photons(0) - std::sinh(r) * std::sinh(r) * (-std::expm1(-rate * t))) < 1e-10);
      out << t << ',' << r << ',' << state.photons(0) << ',' << state.log_negativity({1}) << '\n';
    }
  }
}

void words() {
  using namespace morphe::algebra;
  auto nodes = csv("lattice.csv", "x,y,length");
  auto counts = csv("words.csv", "length,free,lattice");
  auto presentation = rewriting::group({2, {{1, 2, -1, -2}}, {}});
  rewriting::System grid(presentation), free(rewriting::group({2, {}, {}}));
  check(rewriting::verify(presentation, grid.certificate()));
  auto a = free.growth(12), b = grid.growth(12);
  for (int i = 0; i <= 12; ++i)
    counts << i << ',' << a[i].str() << ',' << b[i].str() << '\n';
  std::set<Word> unique;
  for (int x = -5; x <= 5; ++x)
    for (int y = -5; y <= 5; ++y) {
      Word w(std::abs(y), y < 0 ? -2 : 2);
      w.insert(w.end(), std::abs(x), x < 0 ? -1 : 1);
      auto normal = grid.normal(w);
      if (normal.size() > 5) continue;
      unique.insert(normal);
      nodes << x << ',' << y << ',' << normal.size() << '\n';
    }
  check(unique.size() == 61);
}
} // namespace
int main() {
  flower();
  ring();
  slit_forces();
  velocity();
  squeezing();
  words();
}
