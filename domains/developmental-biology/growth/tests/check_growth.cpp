#include <developmental_biology/growth/landmarks.hpp>
#include <calx/verification/check.hpp>
using namespace developmental_biology::growth;

int main() {
  calx::verification::Suite s;
  auto rejects = [&](auto f) {
    try {
      f();
      return false;
    } catch (const std::exception&) {
      return true;
    }
  };
  Shape square({{1, 0}, {0, 1}, {-1, 0}, {0, -1}});
  Shape mirror({{1, 0}, {0, -1}, {-1, 0}, {0, 1}});
  s.check("square centroid size", square.centroid_size() - 2, 1e-15);
  s.check("preserve reflection information", distance(square, mirror) - std::numbers::pi / 2, 1e-15);
  s.require("ambiguous phase", rejects([&] { align(square, mirror); }));
  Shape leaf({{0, 0}, {1, 2}, {.3, 3}, {-.7, 1}});
  auto move = [](const Shape& x, double size, double angle) {
    auto y = x.unit();
    for (auto& v : y)
      v = std::polar(size, angle) * v + Complex(1.5, -2);
    return Shape(y);
  };
  auto copy = move(leaf, 3, 1.3);
  // ../../tests/reference.py fits the optimal proper rotation via a real 2-by-2 SVD.
  s.check("real Procrustes reference", distance(square, leaf) - .3691606954155494, 2e-15);
  s.check("centroid under rigid motion", std::abs(copy.centroid() - Complex(1.5, -2)), 2e-15);
  s.check("rotated scaled translated", distance(leaf, copy), 2e-15);
  auto log = log_map(square, copy);
  s.check("logarithm length", detail::norm(log) - distance(square, copy), 2e-15);
  s.check("horizontal lift", std::abs(detail::inner(square.unit(), log)), 2e-15);
  s.check("exponential recovers endpoint", distance(exp_map(square, log), copy), 2e-15);
  auto mid = geodesic(square, copy, .5);
  s.check("constant speed", distance(mid, copy) - .5 * distance(square, copy), 2e-15);
  auto w = horizontal(square, {{1, .4}, {-.2, 1}, {.2, -.3}, {.8, .2}});
  auto h = transport(square, copy, w);
  s.check("transport preserves length", detail::norm(h) - detail::norm(w), 2e-15);
  s.check("target gauge", std::abs(detail::inner(copy.unit(), h)), 2e-15);
  auto reverse = transport(copy, square, h);
  detail::add(reverse, -1, w);
  s.check("reverse transport", detail::norm(reverse), 2e-15);
  auto velocity = transport(square, copy, log);
  detail::add(velocity, 1, log_map(copy, square));
  s.check("geodesic tangent", detail::norm(velocity), 3e-15);
  auto mean = intrinsic_mean({copy, square});
  s.require("pair mean converges", mean.converged);
  s.check("intrinsic midpoint", distance(mean.shape, mid), 2e-14);
  s.require("iterations exhausted", !intrinsic_mean({copy, square}, 0).converged);
  s.require("constant shapes have no components", tangent_pca({leaf, copy, leaf}).components.empty());
  for (int m : {2, 6}) {
    // A geodesic of unit preshapes. Shape angle is linear in log centroid size.
    auto make = [&](double t) { return exp_map(square, detail::scale(.2 * t, mirror.unit())); };
    std::vector<Shape> sample;
    double variance = 0;
    for (int j = -m; j <= m; ++j) {
      double t = double(j) / m;
      sample.push_back(move(make(t), std::exp(t), .5 * j));
      variance += .04 * t * t / (2 * m);
    }
    auto pca = tangent_pca(sample);
    s.require("one nonzero mode", pca.components.size() == 1);
    s.check("exact tangent variance", pca.components.at(0).variance - variance, 3e-14);
    s.check("shape mean", distance(square, pca.base), 2e-13);
    const auto unseen = move(make(.65), 8, -2);
    auto scores = pca.project(unseen);
    s.check("out of sample component magnitude", std::abs(scores.at(0)) - .13, 3e-13);
    s.check("decode scores", distance(pca.reconstruct(scores), unseen), 3e-13);
    auto fit = allometry(sample);
    s.check("allometric slope", detail::norm(fit.slope) - .2, 2e-13);
    s.check("regression residuals", fit.residual_sum_squares, 1e-24);
    s.check("predict shape at held out size", distance(fit.predict(std::exp(.65)), unseen), 3e-13);
    s.require("prevent prediction past cut locus", rejects([&] { fit.predict(1e8); }));
    s.require("nonpositive size", rejects([&] { fit.predict(0); }));
  }
  auto e2 = horizontal(square, {1, -1, 1, -1});
  auto A = detail::scale(.15, mirror.unit()), B = detail::scale(.025, e2);
  std::vector<Shape> sample{exp_map(square, A), exp_map(square, detail::scale(-1, A)), exp_map(square, B),
                            exp_map(square, detail::scale(-1, B)), square};
  auto modes = tangent_pca(sample);
  s.require("tangent rank two", modes.components.size() == 2);
  s.check("second mode variance", modes.components.at(1).variance - .00125, 1e-13);
  s.check("orthogonal axes", detail::inner(modes.components[0].axis, modes.components[1].axis).real(), 1e-13);
  // The centered size is representable despite an overflowing raw span.
  const double large = 9e307;
  Shape line({-large, 0., large});
  s.check("wide landmark range", line.centroid_size() / large - std::sqrt(2.), 5e-16);
  const double tiny = 2 * std::numeric_limits<double>::denorm_min();
  Shape miniature({-tiny, 0., tiny});
  s.check("subnormal input still gives unit preshape", detail::norm(miniature.unit()) - 1, 5e-16);
  s.check("subnormal self distance", distance(miniature, miniature), 5e-16);
  s.check("invariance across extreme units", distance(line, miniature), 5e-16);
  s.require("repeated large sizes do not create a regression", rejects([&] {
              allometry(std::vector<Shape>(30, Shape({-1e200, 0., 1e200})));
            }));
  s.require("reject coincident", rejects([] { Shape bad({1, 1, 1}); }));
  s.require("reject nonfinite", rejects([] { Shape bad({1, NAN, 2}); }));
  s.require("different landmarks", rejects([&] { distance(square, Shape({1, 2, 3})); }));
  s.require("vertical vector", rejects([&] { exp_map(square, square.unit()); }));
  s.require("constant size", rejects([&] { allometry({leaf, leaf}); }));
  s.require("empty", rejects([] { intrinsic_mean({}); }));
  s.require("insufficient sample", rejects([&] { tangent_pca({leaf}); }));
  return s.done();
}
