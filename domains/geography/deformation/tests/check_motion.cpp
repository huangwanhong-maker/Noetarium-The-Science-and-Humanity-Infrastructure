#include <geography/deformation/motion.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace geography::deformation;
using calx::verification::Suite;
template <class E = std::invalid_argument, class F> void rejects(Suite& s, std::string_view name, F fn) {
  bool ok = false;
  try {
    fn();
  } catch (const E&) {
    ok = true;
  }
  s.require(name, ok);
}

void direct_regression(Suite& s) {
  std::vector<Pair> e{{0, 1, 2}, {0, 2, 3}, {2, 3, -.5}, {3, 0, -1.2}, {1, 2, 2.6}, {1, 3, 0}};
  Matrix c(6);
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 6; j++)
      c(i, j) = (1 + .1 * i) * (1 + .1 * j) * std::pow(.35, std::abs(i - j));
  const Vector t{0, .2, .85, 1.45};
  const auto net = Network(4, e, c);
  const auto fit = kinematics(net, t, false, Vector{.8});
  s.check("full covariance slope", fit.coefficients[0] + 1.22121914169104, 1e-12);
  s.check("full covariance jump", fit.coefficients[1] - 3.01529425171881, 1e-12);
  s.check("slope variance", fit.covariance(0, 0) - 1.20144563305462, 1e-12);
  s.check("slope and jump covariance", fit.covariance(0, 1) + 1.20965959083253, 1e-12);
  s.check("excess misfit above closure", fit.chi_square - 5.107418856454379, 1e-12);
  s.require("parameter count", fit.degrees_of_freedom == 1);
  auto referenced = kinematics(Network(4, e, c, 2), t, false, Vector{.8});
  s.check("reference-invariant jump", referenced.coefficients[1] - fit.coefficients[1], 1e-12);
  s.check("reference-invariant precision", referenced.covariance(0, 0) - fit.covariance(0, 0), 1e-12);

  rejects(s, "unordered dates", [&] { kinematics(net, Vector{0., 1., 1., 2.}); });
  rejects(s, "invalid step", [&] { kinematics(net, t, false, Vector{-1.}); });
  rejects(s, "overfit", [&] { kinematics(net, t, true, Vector{.2}); });
  rejects<std::domain_error>(s, "unidentifiable steps in the same gap",
                             [&] { kinematics(net, t, false, Vector{.5, .75}); });
  rejects<std::domain_error>(s, "baseline aliases velocity", [&] { kinematics(net, t, false, {}, t); });
}

void along_track(Suite& s) {
  // Two time islands with independent, unobservable levels.
  Vector times{0., .11, .3, .43, .59, .76, 1.02, 2.5, 2.77, 2.95, 3.01, 3.24};
  const auto n = times.size();
  Vector baseline(n), motion(n);
  for (std::size_t k = 0; k < n; k++) {
    const auto t = times[k];
    baseline[k] = 200 * std::cos(4.7 * t);
    const auto a = 2 * std::numbers::pi * t;
    motion[k] = 2.5 * t - 1.2 * std::sin(a) + .7 * std::cos(a) + 3.4 * (t >= .43) + .014 * baseline[k] + 1000. * (k >= 7);
  }
  std::vector<Pair> pairs;
  for (std::size_t i = 0; i < n; i++)
    for (std::size_t j = i + 1; j < n; j++)
      if ((i < 7) == (j < 7)) pairs.push_back({i, j, motion[j] - motion[i]});
  Network fit(n, pairs, Matrix::identity(pairs.size()), 9);
  const auto temporal = kinematics(fit, times, true, Vector{.43}, baseline);
  const Vector truth{2.5, -1.2, .7, 3.4, .014};
  for (std::size_t i = 0; i < truth.size(); i++)
    s.check("joint trend, annual terms, jump and baseline", temporal.coefficients[i] - truth[i], 1e-11);
  s.check("no residual after removing nuisance", temporal.chi_square, 1e-20);
  s.require("only within-island contrasts", temporal.degrees_of_freedom == 5 && !fit.difference(6, 7));
  rejects<std::domain_error>(s, "no support across disconnected jump", [&] { kinematics(fit, times, true, Vector{2.}); });
}

void motion(Suite& s) {
  constexpr auto pi = std::numbers::pi;
  const ENU east{1, 0, 0}, north{0, 1, 0}, up{0, 0, 1};
  const auto a = range_direction(pi / 4, pi / 2), b = range_direction(pi / 4, -pi / 2);
  s.check("nadir range positive downward", range_direction(0, 0)[2] + 1., 0.);
  s.check("viewed from east", a[0] + std::sqrt(.5), 1e-14);
  s.check("viewed from west", b[0] - std::sqrt(.5), 1e-14);
  const std::vector<Projection> pair{{a, -5 / std::sqrt(2.)}, {b, -1 / std::sqrt(2.)}};
  Matrix c = independent(Vector{1., 2.});
  c(1, 0) = c(0, 1) = .5;
  const Motion partial(pair, c);
  s.require("two independent looks", partial.rank() == 2 && !partial.contrast(north));
  s.check("east from symmetric looks", partial.contrast(east)->value - 2., 1e-13);
  s.check("up from symmetric looks", partial.contrast(up)->value - 3., 1e-13);
  s.check("positive correlation reduces east SD", partial.contrast(east)->sd - std::sqrt(2.), 1e-13);
  s.check("positive correlation increases up SD", partial.contrast(up)->sd - std::sqrt(3.), 1e-13);
  rejects<std::domain_error>(s, "no full covariance for rank two", [&] { partial.covariance(); });

  // Most oblique ascending/descending pairs do not exactly span vertical.
  const ENU u{.6, .3, -std::sqrt(.55)}, v{-.6, .3, -std::sqrt(.55)};
  const std::vector<Projection> rows{{u, 3.}, {v, 1.}};
  const Motion unresolved(rows, Matrix::identity(2));
  s.require("oblique looks do not identify isolated up", !unresolved.contrast(up) && unresolved.contrast(east));
  s.check("estimable north-up combination", unresolved.contrast({0, .3, -std::sqrt(.55)})->value - 2., 1e-13);
  auto fusion = rows;
  fusion.push_back({north, 1.});
  auto aided = Motion(fusion, independent(Vector{1., 1., 2.}));
  s.require("additional GNSS information", aided.rank() == 3);
  s.check("up adjusted for north", aided.contrast(up)->value + 1.7 / std::sqrt(.55), 1e-13);
  s.check("north uncertainty reaches up", aided.covariance()(2, 2) - (.5 + .09 * 4) / .55, 1e-13);
  fusion.push_back({north, 3.});
  auto repeat = Motion(fusion, independent(Vector{1., 1., 2., 2.}));
  s.require("redundancy counted", repeat.degrees_of_freedom() == 1);
  s.check("repeated external constraints", repeat.chi_square() - .5, 1e-13);
  auto single = Motion(std::array{Projection{a, 3.}}, independent(Vector{.5}));
  // Nearly collinear looks can have full row rank and very poor precision.
  const std::array weak{Projection{north, 0}, Projection{{1.e-7, std::sqrt(1. - 1.e-14), 0}, 1.e-7}};
  const auto imprecise = Motion(weak, Matrix::identity(2));
  s.require("weak looks high uncertainty", imprecise.rank() == 2 && imprecise.contrast(east)->sd > 1.e7);
  const auto reduced = Motion(weak, Matrix::identity(2), 1.e-6);
  s.require("weak direction below rank tolerance", reduced.rank() == 1 && !reduced.contrast(east));
  s.require("one look supports only its span", !single.contrast(up));
  s.check("one identifiable component", single.contrast(a)->value - 3., 1e-14);

  // A shared GNSS reference frame error cancels only to the extent
  // that the look directions at the two sites are equal.
  Matrix errors(6);
  for (std::size_t k = 0; k < 3; k++) {
    errors(k, k) = errors(k + 3, k + 3) = 5;
    errors(k, k + 3) = errors(k + 3, k) = 4;
  }
  const auto projected = relative_range({1, 2, 3}, {1, 2, 1}, a, a, errors);
  s.check("inter-site LOS difference", projected.value + std::sqrt(2.), 1e-14);
  s.check("common uncertainty cancels", projected.sd - std::sqrt(2.), 1e-14);
  s.check("different viewing geometry", relative_range(up, up, a, b, errors).sd - std::sqrt(10.), 1e-14);
  rejects(s, "invalid incidence", [] { range_direction(1.7, 0); });
  rejects(s, "bad direction", [] { Motion(std::array{Projection{{2, 0, 0}, 1}}, Matrix::identity(1)); });
  rejects(s, "indefinite uncertainty", [&] {
    errors(0, 3) = errors(3, 0) = 8;
    relative_range(east, north, a, b, errors);
  });
}

void validation(Suite& s) {
  // First site appears twice. Equal-site errors are 1,3,5,7.
  std::vector<Match> pairs{{0, 0, 4, 4}, {0, 0, 7, 5}, {1, 1, 2, -1}, {2, 2, 8, 3}, {3, 3, 9, 2}};
  auto a = agreement(pairs);
  s.require("collapse repeated sites", a.sites == 4 && a.blocks == 4 && a.records == 5);
  s.check("mean offset", a.bias - 4., 0.);
  s.check("rms", a.rms - std::sqrt(21.), 1e-14);
  s.check("centered rms", a.centered_rms - std::sqrt(5.), 1e-14);
  s.check("pair contrast", a.pair_rms - std::sqrt(80. / 6), 1e-14);
  s.check("minimum block score", a.min_without_block - std::sqrt(8.), 1e-14);
  s.check("maximum block score", a.max_without_block - std::sqrt(56. / 3), 1e-14);
  for (auto& p : pairs)
    p.radar += 1.e12;
  s.check("datum shift invariant", agreement(pairs).pair_rms - a.pair_rms, 1e-14);
  pairs.back().block = 2;
  s.check("whole block removed", agreement(pairs).min_without_block - 2., 1e-14);
  pairs[0].block = 3;
  rejects(s, "site assigned to inconsistent blocks", [&] { agreement(pairs); });
  rejects(s, "insufficient remaining spatial support",
          [] { agreement(std::array{Match{0, 0, 1, 1}, Match{1, 1, 1, 1}}); });
}
} // namespace
int main() {
  Suite s;
  direct_regression(s);
  along_track(s);
  motion(s);
  validation(s);
  return s.done();
}
