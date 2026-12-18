#include "common.hpp"
#include <ecology/foodweb/seasonal.hpp>

namespace {
void switching(Suite& s) {
  const Season first{matrix(2, {-1, 4, 0, -1}), 1};
  const Season last{matrix(2, {-1, 0, -4, -1}), 1};
  const auto c = seasonal({first, last});
  s.require("each season stable",
            stability(first.jacobian).regime == Regime::stable && stability(last.jacobian).regime == Regime::stable);
  s.require("time average stable", stability(.5 * (first.jacobian + last.jacobian)).regime == Regime::stable);
  s.require("alternating cycle unstable", c.regime == Regime::unstable);
  s.check("chronological composition", error((std::exp(2.) * c.monodromy).a, {1, 4, -4, -15}), 1e-12);
  s.check("negative dominant eigenvalue counted in modulus", c.multiplier - std::exp(-2) * (7 + std::sqrt(48.)), 1e-13);
  s.check("growth per unit time", c.growth_rate - (std::log(7 + std::sqrt(48.)) / 2 - 1), 1e-13);
  s.require("no attracting forcing response", !c.closure_error && c.periodic.empty());
  const auto reversed = seasonal({last, first});
  s.check("phase independent multiplier", reversed.multiplier - c.multiplier, 1e-13);
  s.require("phase dependent propagator", error(reversed.monodromy.a, c.monodromy.a) > 1);
  const Season half{first.jacobian, .5};
  s.check("subdivision leaves product unchanged", error(c.monodromy.a, seasonal({half, half, last}).monodromy.a), 1e-13);
}

void forcing(Suite& s) {
  const Season first{matrix(1, {-1}), std::log(2.), {2}};
  const Season last{Matrix(1), .5, {.5}};
  const auto c = seasonal({first, last});
  s.check("contraction", c.multiplier - .5, 1e-14);
  s.check("total duration", c.duration - .5 - std::log(2.), 1e-14);
  s.check("one period from zero", c.offset.front() - 1.25, 1e-14);
  s.check("forced periodic start", c.periodic.at(0).at(0) - 2.5, 1e-13);
  s.check("forced periodic midyear", c.periodic.at(1).at(0) - 2.25, 1e-13);
  s.check("periodic closure", *c.closure_error, 1e-13);
  s.check("cyclic shift changes starting state", seasonal({last, first}).periodic.at(0).at(0) - 2.25, 1e-13);
  s.require("unit multiplier unresolved", seasonal({last}).regime == Regime::unresolved);
  const Season constant{matrix(2, {-1, 4, 0, -1}), 1.3, {.5, .2}};
  const auto fixed = seasonal({constant});
  s.check("constant forcing reproduces press",
          error(fixed.periodic[0], calx::linalg::multiply(press(constant.jacobian), constant.forcing)), 1e-12);
  s.check("constant autonomous growth rate", fixed.growth_rate + 1, 1e-11);
}

void invalid(Suite& s) {
  s.require("empty season list", rejects([] { seasonal({}); }));
  s.require("invalid duration", rejects([] { seasonal({{Matrix(1), 0}}); }));
  s.require("changing node count", rejects([] { seasonal({{Matrix(1), 1}, {Matrix(2), 1}}); }));
  s.require("misspecified forcing", rejects([] { seasonal({{Matrix(2), 1, {.1}}}); }));
  s.require("missing tolerance", rejects([] { seasonal({{Matrix(2), 1}}, missing); }));
  s.require("out of range numerical propagator", rejects<std::runtime_error>([] { seasonal({{matrix(1, {-1000}), 1}}); }));
}
} // namespace
int main() {
  Suite s;
  switching(s);
  forcing(s);
  invalid(s);
  return s.done();
}
