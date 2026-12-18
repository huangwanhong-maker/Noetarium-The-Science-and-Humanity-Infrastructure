#include "common.hpp"
#include <ecology/foodweb/uncertainty.hpp>
#include <ecology/foodweb/trophic.hpp>

namespace {
DietBounds range() {
  const auto p = matrix(4, {0, 0, 0, 0, 1, 0, 0, 0, .2, .45, 0, .35, .05, .15, .6, .2});
  auto high = 1.2 * p;
  high(1, 0) = 1;
  return {.8 * p, high};
}
void reference(Suite& s) {
  const auto b = range();
  const auto x = trophic_envelope(b);
  s.check("linear program minimum", error(x.minimum.level, {1, 2, 3.3416666666667, 4.077380952381}), 1e-12);
  s.check("linear program maximum", error(x.maximum.level, {1, 2, 4.0503937007874, 4.8818897637795}), 1e-12);
  s.check("minimum residual", x.minimum.residual, 1e-13);
  s.check("maximum residual", x.maximum.residual, 1e-13);
  s.require("policy improvement", std::max(x.maximum.iterations, x.minimum.iterations) > 1);
  double violation = 0, realized = 0;
  for (const auto* v : {&x.minimum, &x.maximum}) {
    for (std::size_t i = 0; i < v->diet.a.size(); ++i)
      violation = std::max({violation, b.lower.a[i] - v->diet.a[i], v->diet.a[i] - b.upper.a[i]});
    const auto t = trophic(calx::linalg::transpose(v->diet));
    realized = std::max(realized, error(v->level, t.level));
  }
  s.check("witness box constraints", violation, 1e-13);
  s.check("attainment by a single diet per extremum", realized, 1e-12);
  const auto exact = trophic_envelope({x.minimum.diet, x.minimum.diet});
  s.check("fixed diet bounds", error(exact.minimum.level, exact.maximum.level), 1e-14);
  s.check("all basal rows", error(trophic_envelope({Matrix(3), Matrix(3)}).minimum.level, {1, 1, 1}), 0);
  const auto self = trophic_envelope({Matrix(2), matrix(2, {0, 0, 1, .8})});
  s.check("forced escape via upper bounds", self.maximum.level[1] - 6, 1e-12);
  s.check("direct basal escape", self.minimum.level[1] - 2, 1e-13);
}

void enumeration(Suite& s) {
  // Three consumers, each with an independently bounded share of a
  // single basal source and a share of the next consumer in a cycle.
  DietBounds box{Matrix(4), Matrix(4)};
  const Vector low{0, .2, .05, .1}, high{0, .5, .7, .3};
  const auto fill = [](Matrix& m, std::size_t i, double f) {
    m(i, 0) = f;
    m(i, i % 3 + 1) = 1 - f;
  };
  for (std::size_t i = 1; i < 4; ++i) {
    box.lower(i, 0) = low[i];
    box.upper(i, 0) = high[i];
    box.lower(i, i % 3 + 1) = 1 - high[i];
    box.upper(i, i % 3 + 1) = 1 - low[i];
  }
  const auto x = trophic_envelope(box);
  Vector small(4, inf), large(4);
  for (unsigned mask = 0; mask < 8; ++mask) {
    Matrix p(4);
    for (std::size_t i = 1; i < 4; ++i)
      fill(p, i, (mask & (1u << (i - 1))) ? low[i] : high[i]);
    const auto t = trophic(calx::linalg::transpose(p));
    for (std::size_t i = 0; i < 4; ++i) {
      small[i] = std::min(small[i], t.level[i]);
      large[i] = std::max(large[i], t.level[i]);
    }
  }
  s.check("minimum over all corners", error(x.minimum.level, small), 1e-12);
  s.check("maximum over all corners", error(x.maximum.level, large), 1e-12);
}

void invalid(Suite& s) {
  const auto bad = [](auto edit) {
    auto b = range();
    edit(b);
    return rejects([&] { trophic_envelope(b); });
  };
  s.require("reversed bounds", bad([](auto& b) { b.lower(2, 0) = .6; }));
  s.require("invalid upper endpoint", bad([](auto& b) { b.upper(2, 0) = 1.1; }));
  s.require("negative lower", bad([](auto& b) { b.lower(1, 0) = -.1; }));
  s.require("nonfinite bounds", bad([](auto& b) { b.lower(1, 0) = missing; }));
  s.require("inconsistent row minimum", bad([](auto& b) { b.lower(2, 2) = b.upper(2, 2) = .3; }));
  s.require("inconsistent row maximum", bad([](auto& b) { b.upper(1, 0) = .95; }));
  s.require("wrong dimensions", bad([](auto& b) { b.upper = Matrix(3); }));
  s.require("closed diet allowed by intervals", rejects([] { trophic_envelope({Matrix(2), matrix(2, {0, 0, 1, 1})}); }));
  s.require("no basal source in cycle", rejects([] { trophic_envelope({Matrix(2), matrix(2, {0, 1, 1, 0})}); }));
  s.require("invalid error tolerance", rejects([] { trophic_envelope(range(), 0); }));
  s.require("iteration limit", rejects<std::runtime_error>([] { trophic_envelope(range(), 1e-11, 1); }));
}
} // namespace

int main() {
  Suite s;
  reference(s);
  enumeration(s);
  invalid(s);
  return s.done();
}
