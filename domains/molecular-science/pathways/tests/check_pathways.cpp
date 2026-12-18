#include <molecular_science/pathways/neb.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <cstdio>

namespace path = molecular_science::pathways;
using namespace molecular_science::geometry;
using calx::verification::Suite;

namespace {
// Müller–Brown in reduced coordinates. A positive z spring lifts it into 3D.
Evaluation surface(std::span<const Vec3> x) {
  constexpr double A[] = {-200, -100, -170, 15};
  constexpr double a[] = {-1, -1, -6.5, .7};
  constexpr double b[] = {0, 0, 11, .6};
  constexpr double c[] = {-10, -10, -6.5, .7};
  constexpr double x0[] = {1, 0, -.5, -1}, y0[] = {0, .5, 1.5, 1};
  double energy = 50 * x[0].z * x[0].z;
  Vec3 force{0, 0, -100 * x[0].z};
  for (int i = 0; i < 4; ++i) {
    const double u = x[0].x - x0[i], v = x[0].y - y0[i];
    const double term = A[i]*std::exp(a[i]*u*u + b[i]*u*v + c[i]*v*v);
    energy += term;
    force.x -= term * (2*a[i]*u + b[i]*v);
    force.y -= term * (2*c[i]*v + b[i]*u);
  }
  return {energy, {force}, dot(x[0],force)};
}

// Independent references in tests/fixtures/muller_brown.py.
const Positions left{{-.558223634633024277, 1.44172584180466866, 0}};
const Positions middle{{-.0500108229982060578, .466694104871972088, 0}};
const Positions right{{.62349940493087651, .0280377585286856657, 0}};
constexpr double ea = -146.699517209954014, eb = -80.7678181296590282, ec = -108.166724116852355;
constexpr Vec3 ab{-.822001558732732097, .624312802814871361, 0};
constexpr Vec3 bc{.212486582000662007, .292988325107367765, 0};
constexpr double eab = -40.6648435086574043, ebc = -72.2489401123252115;
constexpr std::array unit_mass{1.};
constexpr path::SaddleOptions external{.remove_rigid = false};

void benchmark(Suite& s, const Positions& start, const Positions& end, Vec3 peak, double height,
               double e0, double e1, double curvature, std::size_t count) {
  path::Options o;
  o.spring = 500;
  o.tolerance = 1e-6;
  o.initial_step = .002;
  o.maximum_step = .015;
  o.max_displacement = .025;
  auto images = path::interpolate(start, end, count);
  const auto b = path::neb(surface, images, o);
  std::printf("%zu images, %d iterations, maximum force %.8g, peak %.10g %.10g\n",
              count,b.iterations,b.max_force,b.images[b.peak][0].x,b.images[b.peak][0].y);
  s.require("climbing band converged", b.converged() && b.climbing == b.peak && b.max_force <= o.tolerance);
  s.require("both endpoints remain fixed", b.images.front() == start && b.images.back() == end);
  s.check("saddle coordinates", norm(b.images[b.peak][0] - peak), 5e-8);
  s.check("forward barrier", b.forward_barrier() - (height - e0), 1e-9);
  s.check("reverse barrier", b.reverse_barrier() - (height - e1), 1e-9);
  const auto saddle = path::verify_saddle(surface, b.images[b.peak], unit_mass, external);
  s.require("unprojected force and one negative Hessian mode", saddle.verified);
  const double omega = 2 * std::numbers::pi * .0299792458 * saddle.spectrum.modes.front().wavenumber;
  s.check("negative curvature from independently differentiated benchmark", -omega*omega - curvature, .0001);
  s.require("relaxation bends the path", b.distance.back() > norm(end[0] - start[0]) + .01);
  double spacing_error = 0;
  for (std::size_t i = 1; i + 1 < count; ++i) if (i != b.peak)
    spacing_error = std::max(spacing_error, std::abs(b.distance[i+1] - 2*b.distance[i] + b.distance[i-1]));
  s.check("ordinary images relax spring imbalance", spacing_error, 3e-9);

  Positions minus = b.images[b.peak], plus = minus;
  const auto d = saddle.spectrum.modes.front().displacement[0];
  minus[0] -= .02 * d;
  plus[0] += .02 * d;
  const auto low = minimise(surface, minus, 1e-5, 500, .02);
  const auto high = minimise(surface, plus, 1e-5, 500, .02);
  const double mismatch = std::min(norm(low.positions[0] - start[0]) + norm(high.positions[0] - end[0]),
                                   norm(high.positions[0] - start[0]) + norm(low.positions[0] - end[0]));
  s.check("opposite unstable-mode displacements quench to the two endpoint minima", mismatch, 2e-6);
}

// Translation- and rotation-invariant pair with minima at 0.10 and 0.20 nm.
Evaluation double_well(std::span<const Vec3> x) {
  const Vec3 d = x[1] - x[0];
  const double r = norm(d), t = (r - .15) / .05;
  const double e = 6 * std::pow(t*t - 1, 2);
  const Vec3 f = (-24 * t * (t*t - 1) / .05) * unit(d);
  return {e, {-f, f}, dot(d, f)};
}

bool rejects(auto f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

void pair(Suite& s) {
  const Positions a{{-.05,0,0},{.05,0,0}}, b{{-.1,0,0},{.1,0,0}};
  auto images = path::interpolate(a, b, 8);
  path::Options o;
  o.maximum_step = .003;
  o.tolerance = 1e-6;
  o.climb = false;
  const auto ordinary = path::neb(double_well, images, o);
  s.require("straight equal-spacing ordinary NEB has zero projected force",
            ordinary.converged() && !ordinary.climbing && ordinary.iterations == 0);
  s.require("ordinary discrete peak underestimates barrier", ordinary.forward_barrier() < 5.9);
  o.climb = true;
  const auto result = path::neb(double_well, images, o);
  s.require("early ordinary convergence still triggers climbing", result.converged() && result.iterations > 0);
  s.check("analytic pair barrier", result.forward_barrier() - 6, 1e-10, "kJ/mol");
  const auto& saddle = result.images[result.peak];
  s.check("analytic saddle separation", norm(saddle[1] - saddle[0]) - .15, 1e-9, "nm");
  const std::array masses{12., 16.};
  const auto projected = path::verify_saddle(double_well, saddle, masses);
  s.require("five external modes removed for linear pair", projected.verified &&
            projected.spectrum.modes.size() == 1 && projected.negative == 1);
  s.require("minimum fails saddle test", !path::verify_saddle(double_well, a, masses).verified);
  s.require("large raw force fails saddle test despite negative curvature",
            !path::verify_saddle(double_well, images[ordinary.peak], masses).verified);
  o.limit = 1;
  const auto short_run = path::neb(double_well, images, o);
  s.require("iteration limit returns the last fully evaluated band", !short_run.converged() &&
            short_run.stop == path::Stop::iteration_limit && short_run.iterations == 1 &&
            short_run.energies[short_run.peak] == double_well(short_run.images[short_run.peak]).energy);
  s.require("reject missing images", rejects([&] { path::interpolate(a, b, 2); }));
  images[3] = images[2];
  s.require("reject coincident images", rejects([&] { path::neb(double_well, images); }));
  images[3].clear();
  s.require("reject mismatched atom count", rejects([&] { path::neb(double_well, images); }));
}

void failure_modes(Suite& s) {
  const auto downhill = [](std::span<const Vec3> x) { return Evaluation{-x[0].x, {{1,0,0}}, 0}; };
  const auto line = path::interpolate(Positions{{0,0,0}}, Positions{{1,0,0}}, 5);
  const auto result = path::neb(downhill, line);
  s.require("monotone path has no climbing saddle", result.stop == path::Stop::no_interior_peak && !result.converged());
  const auto ridge = [](std::span<const Vec3> x) {
    const auto [u,v,w] = x[0];
    return Evaluation{w*w - u*u - v*v, {{2*u, 2*v, -2*w}}, 0};
  };
  const auto invalid = path::verify_saddle(ridge, Positions{{}}, unit_mass, external);
  s.require("reject second-order saddle", invalid.negative == 2 && !invalid.verified);
  const auto degenerate = [](std::span<const Vec3> x) {
    const auto [u,v,w] = x[0];
    return Evaluation{w*w - u*u, {{2*u, 0, -2*w}}, 0};
  };
  const auto flat = path::verify_saddle(degenerate, Positions{{}}, unit_mass, external);
  s.require("one negative and one unresolved mode fail verification", flat.negative == 1 && flat.flat == 1 && !flat.verified);
  const auto curl = [](std::span<const Vec3> x) {
    const auto [u,v,w] = x[0];
    return Evaluation{w*w - u*u + v*v, {{2*u + v, -2*v - u, -2*w}}, 0};
  };
  const auto asymmetric = path::verify_saddle(curl, Positions{{}}, unit_mass, external);
  s.require("large force Jacobian asymmetry fails verification",
            asymmetric.spectrum.hessian_asymmetry > 1 && !asymmetric.verified);
  auto bad = [](std::span<const Vec3>) { return Evaluation{}; };
  s.require("potential must provide every force", rejects([&] { path::neb(bad, line); }));
  path::Options o;
  o.initial_step = 0;
  s.require("reject invalid FIRE options", rejects([&] { path::neb(downhill, line, o); }));
}

void projection(Suite& s) {
  // The two raw tangent segments are (1,0,0) and (0,2,0).
  path::Band band;
  band.images = {{{-1,0,0}}, {{0,0,0}}, {{0,2,0}}};
  const auto tangent = [&](double a, double b, double c) {
    band.energies = {a,b,c};
    Positions t(1);
    path::detail::tangent(band, 1, t);
    return t.front();
  };
  s.check("monotone rising tangent points to next image", norm(tangent(0,1,2) - Vec3{0,1,0}), 1e-14);
  s.check("monotone falling tangent follows previous segment", norm(tangent(2,1,0) - Vec3{1,0,0}), 1e-14);
  s.check("maximum weights the higher right neighbour", norm(tangent(1,5,4) - unit({1,8,0})), 1e-14);
  s.check("minimum weights the higher left neighbour", norm(tangent(5,1,2) - unit({4,2,0})), 1e-14);
  s.check("flat profile uses centred tangent", norm(tangent(1,1,1) - unit({1,2,0})), 1e-14);
}
}  // namespace

int main() {
  Suite s;
  benchmark(s, left, middle, ab, eab, ea, eb, -750.862662839277373, 11);
  benchmark(s, left, middle, ab, eab, ea, eb, -750.862662839277373, 21);
  benchmark(s, middle, right, bc, ebc, eb, ec, -735.247262111364515, 13);
  pair(s);
  projection(s);
  failure_modes(s);
  return s.done();
}
