#include <developmental_biology/growth/bilateral.hpp>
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
Shape transformed(const Shape& s, double phase) {
  auto x = s.unit();
  for (auto& z : x)
    z = std::polar(2.3, phase) * z + Complex(6., -2.);
  return Shape(x);
}
double gap(Landmarks a, const Landmarks& b) {
  detail::add(a, -1., b);
  return detail::norm(a);
}
} // namespace
int main() {
  calx::verification::Suite s;
  // A pair of axial labels and a pair swapped by reflection.
  Reflection j({0, 2, 1, 3});
  Shape base({-1., Complex(0, 1), Complex(0, -1), 1.});
  BilateralFrame frame(j, base);
  Landmarks e{.5, -.5, -.5, .5};
  auto make = [&](double symmetric, double asymmetric) {
    return exp_map(base, detail::scale(Complex(symmetric, asymmetric), e));
  };
  Shape odd = make(0, .27);
  s.check("exact distance to fixed set", std::abs(j.distance_to_symmetry(odd) - .27), 1e-14);
  s.check("nearest point", distance(j.nearest(odd), base), 1e-14);
  s.check("double reflection", distance(j.mirror(j.mirror(odd)), odd), 1e-14);
  s.check("signed reversal", distance(make(.1, -.2), j.mirror(make(.1, .2))), 1e-14);
  for (double t : {-.5, 0., 1.34, 3.1}) {
    auto observed = transformed(make(-.15, .24), t);
    auto nearest = j.nearest(observed);
    s.check("symmetric projection", distance(nearest, j.mirror(nearest)), 1e-13);
    s.check("midpoint attains lower bound", std::abs(distance(observed, nearest) - j.distance_to_symmetry(observed)),
            1e-13);
    auto p = frame.project(observed);
    s.check("recovered even coordinate", gap(p.symmetric, detail::scale(-.15, e)), 1e-14);
    s.check("recovered odd coordinate", gap(p.asymmetric, detail::scale(Complex(0, .24), e)), 1e-14);
  }
  const Shape natural({{-1, .1}, {.2, 1.}, {-.4, -.75}, {1.4, .3}});
  BilateralFrame tilted(j, transformed(base, .73));
  auto parts = tilted.project(natural), swapped = tilted.project(j.mirror(natural));
  auto v = parts.symmetric;
  detail::add(v, 1., parts.asymmetric);
  s.check("reconstruct in rotated frame", distance(exp_map(tilted.center(), v), natural), 1e-13);
  s.check("orthogonal over real scalars", std::abs(detail::inner(parts.symmetric, parts.asymmetric).real()), 1e-13);
  s.check("mirror preserves even", gap(parts.symmetric, swapped.symmetric), 1e-13);
  s.check("mirror reverses odd", gap(parts.asymmetric, detail::scale(-1., swapped.asymmetric)), 1e-13);
  // Independent scalar table: even mean .05, odd mean .125. Replicate offsets
  // +/- .02 even and +/- .01 odd on each of four specimens.
  std::vector<std::vector<Shape>> sample;
  double direct = 0;
  for (int k = 1; k <= 4; ++k) {
    std::vector<Shape> pair;
    for (double sign : {1., -1.}) {
      double a = .1 * k - .2 + .02 * sign, b = .05 * k + .01 * sign;
      pair.push_back(transformed(make(a, b), 1.3 * k + sign));
      direct += (a - .05) * (a - .05) + b * b;
    }
    sample.push_back(pair);
  }
  auto out = bilateral_variation(tilted, sample);
  s.check("sum of squares", std::abs(out.total - direct), 1e-13);
  s.check("symmetric specimens", std::abs(out.symmetric.between - .10), 1e-13);
  s.check("symmetric replicate error", std::abs(out.symmetric.within - .0032), 1e-13);
  s.check("directional asymmetry", std::abs(out.directional - .125), 1e-13);
  s.check("fluctuating asymmetry", std::abs(out.asymmetric.between - .025), 1e-13);
  s.check("asymmetric replicate error", std::abs(out.asymmetric.within - .0008), 1e-13);
  s.check("individual variance", std::abs(out.asymmetric.individual_variance - (.025 / 3 - .0002) / 2), 1.e-13);
  s.check("measurement variance", std::abs(out.asymmetric.measurement_variance - .0002), 1.e-13);
  s.check("coherent sign", std::abs(directional_test(out).probability() - .125), 1e-14);
  for (auto& o : sample[0])
    o = j.mirror(o);
  auto mixed = directional_test(bilateral_variation(tilted, sample));
  s.require("exact sign ties", mixed.extreme == 2 && mixed.configurations == 8);
  auto reverse = sample;
  for (auto& pair : reverse)
    for (auto& o : pair)
      o = j.mirror(o);
  s.check("global reversal",
          std::abs(mixed.probability() - directional_test(bilateral_variation(tilted, reverse)).probability()), 1e-14);
  auto none = bilateral_variation(tilted, {{base, base}, {base, base}});
  s.check("tied null", std::abs(directional_test(none).probability() - 1.), 1e-14);
  auto small = bilateral_variation(frame, {{odd, j.mirror(odd)}, {odd, j.mirror(odd)}});
  s.require("retain negative estimate", small.asymmetric.individual_variance < 0);
  auto orthogonal = make(0., std::numbers::pi / 4);
  s.check("cut-locus distance", std::abs(j.distance_to_symmetry(orthogonal) - std::numbers::pi / 4), 1e-13);
  s.require("ambiguous midpoint", rejects([&] { j.nearest(orthogonal); }));
  s.require("reference is not fixed", rejects([&] { BilateralFrame invalid(j, odd); }));
  s.require("cycle of order three", rejects([] { Reflection invalid({1, 2, 0}); }));
  s.require("index out of bounds", rejects([] { Reflection invalid({0, 1, 3}); }));
  s.require("label mismatch", rejects([&] { j.mirror(Shape({1., 2., 3.})); }));
  s.require("not replicated", rejects([&] { bilateral_variation(frame, {{base}, {odd}}); }));
  s.require("unbalanced", rejects([&] { bilateral_variation(frame, {{base, odd}, {odd}}); }));
  s.require("no observations", rejects([&] { bilateral_variation(frame, {}); }));
  s.require("enumeration cap", rejects([&] {
              out.individuals.resize(21);
              directional_test(out);
            }));
  // Independent unreduced sign enumeration on non-collinear responses.
  std::vector<std::vector<Shape>> patch;
  for (int i = 0; i < 7; ++i) {
    auto d = Landmarks{{.1 * i, -.03}, {-.3, .12 * i}, {.4, -.25}, {-.14 * i, .14}};
    auto t = detail::scale(.18, horizontal(base, d));
    patch.push_back({exp_map(base, t), exp_map(base, detail::scale(.93, t))});
  }
  auto result = bilateral_variation(frame, patch);
  auto reference = detail::norm(result.mean.asymmetric) * patch.size();
  int extreme = 0;
  for (int mask = 0; mask < 128; ++mask) {
    Landmarks value(base.count());
    for (int i = 0; i < 7; ++i)
      detail::add(value, (mask >> i) & 1 ? -1 : 1, result.individuals[i].asymmetric);
    if (detail::norm(value) >= reference - 1e-12) ++extreme;
  }
  s.check("full sign enumeration", std::abs(directional_test(result).probability() - extreme / 128.), 1e-15);
  s.require("reject empty distribution", rejects([] { SignTest{}.probability(); }));
  return s.done();
}
