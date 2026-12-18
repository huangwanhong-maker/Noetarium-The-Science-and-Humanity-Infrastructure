#include "common.hpp"

#include <molecular_science/reweighting/profiles.hpp>
#include <molecular_science/reweighting/uncertainty.hpp>

namespace {
void analytic(Suite& s) {
  const Binary b;
  const Ensemble fit(b.energy(), b.runs);
  const auto p = histogram(b.y, Values{-.5, .5, 1.5});
  const auto bins = profile(fit, b.potential(2), p, 0);
  const auto& first = bins[0].value();
  const auto& last = bins[1].value();
  s.require("count support", first.count == 13 && last.count == 7);
  s.check("first mass", std::exp(first.log_probability.value) - 2. / 3., 1.e-12);
  s.check("second mass", std::exp(last.log_probability.value) - 1. / 3., 1.e-12);
  s.check("gap", last.relative.value - std::log(2.), 1.e-12);
  s.check("free energy zero at reference", first.relative.value, 0.);
  s.check("conditional counts", last.support.effective_count - 7., 1.e-12);
  s.check("largest contribution", last.support.largest_weight - 1. / 7, 1.e-12);
  s.check("mass by source", max_error(last.support.fraction, Values{4. / 7., 3. / 7.}), 1.e-12);
  const auto high = b.exact(1.e-4), low = b.exact(-1.e-4);
  const auto fd = (high[3] - low[3]) / 2.e-4;
  s.check("gap influence from refitted likelihood", last.relative.influence[2] - last.relative.influence[0] - fd, 1.e-10);
  const auto flipped = profile(fit, b.potential(2), p, 1);
  s.check("reference reversal", flipped[0]->relative.value + last.relative.value, 1.e-13);
  const std::array stats{last.relative, flipped[0]->relative, first.relative};
  const auto c = covariance(fit, stats, 2);
  s.check("joint uncertainty in contrasts", c.covariance(0, 0) + c.covariance(0, 1), 1.e-13);
  s.check("anchored cell uncertainty", c.standard_error(2), 0.);
}
void support(Suite& s) {
  const Values x{0., .5, 1., 1.2, 2., 4.};
  const auto p = histogram(x, Values{0., 1., 3., 3.5, 4.});
  s.require("boundaries and final closed edge", p.bin == std::vector<std::size_t>{0, 0, 1, 1, 1, 3});
  const Ensemble fit({Values(6)}, {{6, {0}}});
  const auto bins = profile(fit, Values(6), p, 0);
  s.check("unequal measure", bins[1]->relative.value - std::log(4. / 3.), 1.e-13);
  s.require("empty cell missing", !bins[2]);
  s.check("one frame limited support", bins[3]->support.effective_count - 1., 0.);
  // A constant-volume density has counts in ratio 1:7 in the two
  // concentric shells of radii 0, 1, 2.
  const Ensemble uniform({Values(8)}, {{8, {0}}});
  Partition shells{{0, 1, 1, 1, 1, 1, 1, 1}, {1., 7.}};
  const auto radial = profile(uniform, Values(8), shells, 0);
  s.check("constant spatial density", radial[1]->relative.value, 1.e-14);
  shells.measure = {1., 1.};
  const auto count = profile(uniform, Values(8), shells, 0);
  s.check("different radial marginal", count[1]->relative.value + std::log(7.), 1.e-14);
  s.check("fixed measure contributes no uncertainty",
          max_error(count[1]->relative.influence, radial[1]->relative.influence), 0.);
  const Values tail{0., 1000., 1000., 1000., 1000., 1000., 1000., 1000.};
  s.check("ordinary probability underflows", uniform.target(tail).probability[1], 0.);
  const auto rare = profile(uniform, tail, shells, 0);
  s.check("log probability retained", rare[1]->log_probability.value + 1000. - std::log(7.), 1.e-12);
  s.check("within-tail weights preserved", rare[1]->support.effective_count - 7., 1.e-12);
  s.require("finite derivative in tail", std::isfinite(rare[1]->relative.influence.back()));
  const auto whole = profile(fit, x, histogram(x, Values{0., 4.}), 0);
  s.check("full domain probability", whole[0]->log_probability.value, 1.e-15);
}
void errors(Suite& s) {
  const Ensemble fit({Values(4)}, {{4, {0}}});
  const auto bad = [&](Partition p, std::size_t r = 0) { return refused([&] { profile(fit, Values(4), p, r); }); };
  s.require("empty reference", bad({{0, 0, 0, 0}, {1., 1.}}, 1));
  s.require("unknown cell", bad({{0, 0, 1, 0}, {1.}}));
  s.require("invalid measures", bad({{0, 0, 1, 0}, {0., 1.}}));
  s.require("incomplete partition", bad({{0, 1}, {1., 1.}}));
  s.require("invalid anchor", bad({{0, 0, 0, 0}, {1.}}, 1));
  s.require("repeated boundaries", refused([] { histogram(Values{1.}, Values{0., 1., 1., 2.}); }));
  s.require("outside range", refused([] { histogram(Values{1.}, Values{0., .5}); }));
  s.require("missing coordinate", refused([] { histogram(Values{NAN}, Values{0., 1.}); }));
}
} // namespace
int main() {
  Suite s;
  analytic(s);
  support(s);
  errors(s);
  return s.done();
}
