#include <developmental_biology/growth/trajectory.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace developmental_biology::growth;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}
Shape triangle(Complex z) {
  auto u = 1 / std::sqrt(2.);
  auto v = z / std::sqrt(6.);
  return Shape({u + v, -u + v, -2. * v});
}
} // namespace
int main() {
  calx::verification::Suite s;
  const Shape base({1., -1., 0., 0.});
  const Landmarks axis = Shape({0., 0., 1., -1.}).unit(), orthogonal = Shape({1., 1., -1., -1.}).unit();
  const std::vector<double> times{0., 1., 1., 2., 5.};
  std::vector<Shape> shapes;
  for (auto t : times) {
    auto p = exp_map(base, detail::scale(.21 * t, axis)).unit();
    for (auto& z : p)
      z = Complex(9., -3.) + std::polar(t + 1., 2. * t) * z;
    shapes.emplace_back(p);
  }
  auto fit = geodesic_regression(times, shapes);
  s.require("exact track converges", fit.converged);
  s.check("speed", std::abs(fit.speed() - .21), 1e-10);
  s.check("prediction", distance(fit.predict(3.4), exp_map(base, detail::scale(.21 * 3.4, axis))), 1e-10);
  s.check("initial shape", distance(fit.predict(0), base), 1e-10);
  s.check("training loss", fit.mean_squared_distance, 1e-19);
  auto same = geodesic_regression(times, std::vector<Shape>(5, base));
  s.require("stationary shape", same.converged && same.arc_length() < 1e-13);
  auto stop = geodesic_regression(times, shapes, 0);
  s.require("iteration budget reported", !stop.converged && stop.iterations == 0 && stop.residual > 0.);
  auto epochs = times;
  for (auto& t : epochs)
    t = 1.e16 + 2 * t;
  auto epoch = geodesic_regression(epochs, shapes);
  s.check("large timestamps", std::abs(epoch.speed() - .105), 1e-10);
  s.check("large epoch training origin", distance(epoch.predict(1.e16), base), 1e-10);
  auto distant = geodesic_regression({-1.5e308, -1e308}, {base, exp_map(base, detail::scale(.1, axis))});
  s.check("finite distant prediction", distance(distant.predict(1.e308), exp_map(base, detail::scale(.5, axis))), 2e-10);
  auto rounded = geodesic_regression({1.e16, 1.e16 + 2.}, {base, exp_map(base, detail::scale(.1, axis))});
  s.check("unrepresentable mean epoch", distance(rounded.center, exp_map(base, detail::scale(.05, axis))), 2e-10);
  auto reversed = times;
  for (auto& t : reversed)
    t = 3. - t;
  auto reverse = geodesic_regression(reversed, shapes);
  s.check("time reversal", distance(reverse.predict(-.4), fit.predict(3.4)), 1e-10);

  // The triangle shape sphere is the ordinary unit sphere scaled by 1/2.
  // Independent SciPy great circle least squares, see trajectory.md.
  std::vector<double> ages{0, 1, 2, 3, 4};
  std::vector<Shape> data;
  for (auto z : Landmarks{{-.36, .12}, {-.12, .02}, {.02, .04}, {.21, .23}, {.54, .17}})
    data.push_back(triangle(z));
  auto noisy = geodesic_regression(ages, data);
  s.require("off-track observations converge", noisy.converged);
  s.check("sphere optimum", std::abs(noisy.mean_squared_distance - .00527700104442659), 1e-12);
  s.check("sphere arc length", std::abs(noisy.arc_length() - .7999964374390494), 2e-9);
  s.check("sphere midpoint",
          distance(noisy.center, triangle(Complex(.097796378167212, .2297945099809424) / 1.9683131474889691)), 2e-9);
  auto last = noisy.predict(3.2);
  std::reverse(ages.begin(), ages.end());
  std::reverse(data.begin(), data.end());
  s.check("observation order", distance(last, geodesic_regression(ages, data).predict(3.2)), 1.e-9);

  // Move the base while holding velocity parallel, then vary velocity alone.
  Shape target({{.7, .12}, {-.5, .3}, {.1, .21}, {.32, -.11}});
  auto dot = [](const Landmarks& a, const Landmarks& b) { return detail::inner(a, b).real(); };
  for (double speed : {0., .8, 1.4})
    for (double u : {-.45, .62}) {
      auto v = detail::scale(speed, axis);
      auto grad = detail::trajectory_pullback(base, v, u, target);
      for (auto d : {axis, detail::scale(Complex(0., 1.), axis), orthogonal, detail::scale(Complex(0., 1.), orthogonal)}) {
        auto loss = [&](double p, double q) {
          auto moved = exp_map(base, detail::scale(p, d));
          auto w = v;
          detail::add(w, q, d);
          auto out = exp_map(moved, detail::scale(u, transport(base, moved, w)));
          double e = distance(out, target);
          return .5 * e * e;
        };
        double h = 2e-6;
        s.check("position adjoint", std::abs(dot(d, grad.position) + (loss(h, 0) - loss(-h, 0)) / (2 * h)), 1e-9);
        s.check("velocity adjoint", std::abs(dot(d, grad.velocity) + (loss(0, h) - loss(0, -h)) / (2 * h)), 1e-9);
      }
    }
  s.require("cut locus prediction", rejects([&] { fit.predict(12.); }));
  s.require("ambiguous alignment", rejects([&] { geodesic_regression({0, 1}, {base, Shape(axis)}); }));
  s.require("mismatched labels", rejects([&] { geodesic_regression({0, 1}, {base, triangle(.1)}); }));
  s.require("unequal samples", rejects([&] { geodesic_regression(times, {base}); }));
  s.require("constant time", rejects([&] { geodesic_regression({1., 1.}, {base, base}); }));
  s.require("no observations", rejects([] { geodesic_regression({}, {}); }));
  s.require("nonfinite time", rejects([&] { geodesic_regression({0., NAN}, {base, base}); }));
  s.require("nonfinite prediction", rejects([&] { fit.predict(INFINITY); }));
  s.require("tolerance", rejects([&] { geodesic_regression(times, shapes, 4, 0.); }));
  return s.done();
}
