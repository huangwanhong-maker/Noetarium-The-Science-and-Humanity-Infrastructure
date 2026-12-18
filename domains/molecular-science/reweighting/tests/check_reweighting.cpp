#include "common.hpp"

#include <molecular_science/sampling/free_energy.hpp>
#include <random>

namespace {
void binary(Suite& s) {
  const Binary b;
  const Ensemble fit(b.energy(), b.runs, Options{1.e-13});
  const auto sampled = fit.state(1);
  s.check("analytic partition ratio", sampled.value - std::log(1.5), 1.e-12);
  s.check("normalization residual", fit.error(), 1.e-11);
  s.require("unequal state counts", fit.origin().size() == 20 && fit.origin()[7] == 0 && fit.origin()[8] == 1);
  for (const auto& r : fit.overlap())
    s.check("overlap row sum", sum(r) - 1., 1.e-11);
  s.check("count balance", 8 * fit.overlap()[0][1] - 12 * fit.overlap()[1][0], 1.e-12);
  s.check("analytic overlap gap", fit.gap() - (fit.overlap()[0][1] + fit.overlap()[1][0]), 1.e-11);
  const auto target = fit.target(b.potential(2));
  s.check("analytic target free energy", target.free_energy.value - std::log(4. / 3.), 1.e-12);
  s.check("probabilities sum", sum(target.probability) - 1., 1.e-12);
  s.check("first source mass", target.support.fraction[0] - 4. * (2. / 39. + 1. / 21.), 1.e-12);
  s.check("effective count", target.support.effective_count - 1. / (4. / 117. + 1. / 63.), 1.e-11);
  s.check("peak probability", target.support.largest_weight - 2. / 39., 1.e-13);
  const auto mean = fit.mean(b.potential(2), b.y);
  s.check("mean in unsampled ensemble", mean.value - 1. / 3., 1.e-12);
  const auto same = fit.target(b.potential(3));
  s.check("sampled target identity", same.free_energy.value - sampled.value, 1.e-12);
  s.check("sampled target influence", max_error(same.free_energy.influence, sampled.influence), 1.e-12);
  const auto plus = b.exact(1.e-4), minus = b.exact(-1.e-4);
  std::size_t j = 0;
  for (const auto* r : {&sampled, &target.free_energy, &mean}) {
    const auto fd = (plus[j] - minus[j]) / 2.e-4;
    s.check("perturbing a pair of masses", (r->influence[2] - r->influence[0]) - fd, 1.e-10);
    s.check("same direction in a different run", (r->influence[9] - r->influence[8]) - fd, 1.e-10);
    ++j;
  }
  const auto zero = fit.state(0);
  s.check("reference energy", zero.value, 0.);
  s.check("reference influence", dot(zero.influence, zero.influence), 0.);
  const auto d = difference(sampled, target.free_energy);
  s.check("orientation", d.value - std::log(9. / 8.), 1.e-12);
}

void large(Suite& s) {
  // States A, B and C admit 2, 3 and 2 equal-volume sites. A is
  // nearly impossible at the third site, so u_A cannot serve as a
  // stable baseline for the differences between the other two.
  const std::vector<int> sites{0, 0, 1, 1, 0, 0, 1, 1, 2, 2, 1, 1, 2, 2};
  Rows u(3, Values(sites.size()));
  for (std::size_t j = 0; j < sites.size(); ++j) {
    if (sites[j] == 2) u[0][j] = 1.e23;
    if (sites[j] == 0) u[2][j] = 1.e23;
  }
  const std::vector<Trajectory> runs{{4, {0}}, {6, {1}}, {4, {2}}};
  const Ensemble fit(u, runs);
  s.check("repulsive endpoints", max_error(fit.free_energies(), Values{0., std::log(2. / 3.), 0.}), 1.e-11);
  s.check("fully accessible reference", fit.target(u[1]).free_energy.value - std::log(2. / 3.), 1.e-11);
  const Values shift{1.e6, -3.e6, 2.e6};
  for (std::size_t i = 0; i < u.size(); ++i)
    for (std::size_t j = 0; j < sites.size(); ++j)
      u[i][j] += shift[i] + j * 10000.;
  const Ensemble changed(u, runs);
  for (std::size_t i = 0; i < 3; ++i) {
    s.check("known energy shifts restored", changed.free_energies()[i] - fit.free_energies()[i] - (shift[i] - shift[0]),
            1.e-9);
    s.check("sensitivities invariant", max_error(changed.state(i).influence, fit.state(i).influence), 1.e-12);
  }
  s.check("target shift restored", changed.target(u[1]).free_energy.value - changed.state(1).value, 1.e-10);
  const Ensemble identical({{1, 2, 3, 4}, {10, 11, 12, 13}}, {{1, {0}}, {3, {1}}});
  s.check("identical distributions gap", identical.gap() - 1., 1.e-13);
  s.check("constant difference", identical.state(1).value - 9., 1.e-13);
  const Ensemble single({{0, 1, 2, 3}}, {{4, {0}}});
  s.check("single ensemble", single.gap() - 1., 0.);
  s.check("single-state perturbation", single.target(Values{3, 4, 5, 6}).free_energy.value - 3., 1.e-14);
}

void crosscheck(Suite& s) {
  std::mt19937 rng(1906);
  for (int i = 0; i < 20; ++i) {
    Rows u(3, Values(40));
    for (auto& row : u)
      for (auto& x : row)
        x = double(rng() % 500) / 100.;
    const std::array<std::size_t, 3> counts{7, 13, 20};
    const Ensemble fit(u, {{7, {0}}, {13, {1}}, {20, {2}}});
    const auto ref = molecular_science::sampling::mbar(u, counts, 1.e-12);
    s.check("fixed-point cross-check", max_error(fit.free_energies(), ref.free_energy), 1.e-10);
    s.check("overlap spectrum", fit.gap() - ref.gap, 1.e-10);
    const auto target = Values(40, 0.);
    s.check("unsampled weights", max_error(fit.target(target).probability, ref.reweight(target).probability), 1.e-11);
    std::swap(u[0], u[2]);
    const Ensemble reverse(u, {{7, {2}}, {13, {1}}, {20, {0}}});
    s.check("anchor change", fit.state(2).value + reverse.state(2).value, 1.e-10);
  }
}
void invalid(Suite& s) {
  const Binary b;
  s.require("empty fit", refused([] { Ensemble fit({}, {}); }));
  s.require("incomplete coverage", refused([&] { Ensemble fit(b.energy(), {{6, {0, 1}}}); }));
  s.require("oversized run", refused([&] { Ensemble fit(b.energy(), {{11, {0, 1}}}); }));
  s.require("unknown state", refused([&] { Ensemble fit(b.energy(), {{10, {0, 2}}}); }));
  s.require("zero count", refused([&] { Ensemble fit(b.energy(), {{20, {0}}}); }));
  s.require("zero slots", refused([&] { Ensemble fit(b.energy(), {{20, {}}}); }));
  s.require("nonfinite energies", refused([] { Ensemble fit({{1., INFINITY}}, {{2, {0}}}); }));
  s.require("disconnected states", refused([] { Ensemble fit({{0., 1.e4}, {1.e4, 0.}}, {{1, {0, 1}}}); }));
  s.require("weak overlap", refused([&] { Ensemble fit(b.energy(), b.runs, Options{1.e-10, .99}); }));
  s.require("insufficient iterations", refused([&] { Ensemble fit(b.energy(), b.runs, Options{1.e-11, 0., 1}); }));
  s.require("invalid controls", refused([&] { Ensemble fit(b.energy(), b.runs, Options{NAN}); }));
  const Ensemble fit(b.energy(), b.runs);
  s.require("absent sample state", refused([&] { fit.state(2); }));
  s.require("target length", refused([&] { fit.target(Values{1., 2.}); }));
  s.require("invalid target weights", refused([&] { fit.support(b.y); }));
  s.require("observable length", refused([&] { fit.mean(b.y, Values{1., 2.}); }));
}
} // namespace
int main() {
  Suite s;
  binary(s);
  large(s);
  crosscheck(s);
  invalid(s);
  return s.done();
}
