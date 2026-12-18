#include <ecology/forest/deadwood.hpp>
#include <calx/linalg/expm.hpp>
#include "common.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>

namespace {
using namespace ecology::forest::dynamics;

std::array<double, 8> unpack(const Turnover& t) {
  auto p = t.remaining;
  return {p.snag, p.down, p.roots, p.durable, p.short_lived, t.respiration, t.oxidation, t.fallen};
}

void analytic(Suite& s) {
  const Pools initial{100, 10, 20, 30, 40};
  const Decay k{.03, .07, .1, .2, rate_from_half_life(10), rate_from_half_life(2), 2};
  const auto t = decompose(initial, k, 10);
  s.check("snag", t.remaining.snag - 100 / std::exp(1.), 1e-13);
  s.check("coincident rates", t.remaining.down - 80 / std::exp(1.), 1e-13);
  s.check("gross transfers", t.fallen - 70 * (1 - std::exp(-1.)), 1e-13);
  s.check("roots", t.remaining.roots - 20 * std::exp(-2.), 1e-13);
  s.check("durable", t.remaining.durable - 15, 1e-13);
  s.check("short lived", t.remaining.short_lived - 1.25, 1e-13);
  s.check("products retired", t.oxidation - 53.75, 1e-13);
  const auto warm = decompose(initial, k, 10, 10);
  s.check("Q10 only biological", warm.remaining.snag - 100 * std::exp(-1.3), 1e-13);
  s.check("products unaffected", warm.oxidation - t.oxidation, 0);
  auto near = k;
  near.down = std::nextafter(.1, .2);
  s.check("near coincident rates", decompose(initial, near, 10).remaining.down - t.remaining.down, 2e-13);
  const auto only = decompose(initial, {0, 1}, 500);
  s.check("only fall", only.remaining.down - 110, 1e-13);
  s.check("no oxidation or decay", only.released(), 1e-13);
  s.check("zero rates", decompose(initial, {}, 500).remaining.total() - initial.total(), 0);
  s.check("zero years", decompose(initial, k, 0).remaining.total() - initial.total(), 0);
  s.check("tiny rate", decompose({10}, {1e-19}, 1).respiration - 1e-18, 1e-33);
}

void independent(Suite& s) {
  // Augmented exponential: five stocks, two emission channels, one flow meter.
  using calx::linalg::Matrix;
  std::mt19937 rng(20417);
  std::uniform_real_distribution<double> u(0., 1.);
  for (int j = 0; j < 18; ++j) {
    const Pools p{u(rng), u(rng), u(rng), u(rng), u(rng)};
    const Decay k{u(rng), u(rng), u(rng), u(rng), u(rng), u(rng)};
    const double years = 20 * u(rng), split = years * u(rng);
    Matrix a(8);
    a(0, 0) = -k.snag - k.fall;
    a(1, 1) = -k.down;
    a(1, 0) = a(7, 0) = k.fall;
    a(2, 2) = -k.roots;
    a(3, 3) = -k.durable;
    a(4, 4) = -k.short_lived;
    a(5, 0) = k.snag;
    a(5, 1) = k.down;
    a(5, 2) = k.roots;
    a(6, 3) = k.durable;
    a(6, 4) = k.short_lived;
    const auto exact = calx::linalg::expm(years * a);
    const auto whole = decompose(p, k, years);
    const auto first = decompose(p, k, split);
    auto second = decompose(first.remaining, k, years - split);
    second.respiration += first.respiration;
    second.oxidation += first.oxidation;
    second.fallen += first.fallen;
    double d = 0, e = 0;
    for (std::size_t i = 0; i < 8; ++i) {
      const auto x = unpack({p});
      double v = 0;
      for (std::size_t a = 0; a < 5; ++a)
        v += exact(i, a) * x[a];
      d = std::max(d, std::abs(v - unpack(whole)[i]));
      e = std::max(e, std::abs(unpack(whole)[i] - unpack(second)[i]));
    }
    s.check("matrix exponential", d, 4e-14);
    s.check("semigroup and cumulative fluxes", e, 5e-15);
    s.check("mass closure", whole.remaining.total() + whole.released() - p.total(), 5e-15);
  }
}
void invalid(Suite& s) {
  s.require("bad duration", rejected([] { decompose({}, {}, -1); }));
  s.require("bad temperature", rejected([] { decompose({}, {}, 1, NAN); }));
  s.require("bad snag", rejected([] { decompose({-1}, {}, 1); }));
  s.require("bad half life", rejected([] { rate_from_half_life(0); }));
  s.require("bad rate", rejected([] { decompose({}, {0, NAN}, 1); }));
  s.require("bad q10", rejected([] { decompose({}, {0, 0, 0, 0, 0, 0, -1}, 1); }));
}
} // namespace
int main() {
  Suite s;
  analytic(s);
  independent(s);
  invalid(s);
  return s.done();
}
