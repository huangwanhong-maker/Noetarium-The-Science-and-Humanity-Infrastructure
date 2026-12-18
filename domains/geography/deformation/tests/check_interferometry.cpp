#include <geography/deformation/ambiguity.hpp>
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

void spatial(Suite& s) {
  const Vector pixels{3., 4., 1., NAN, 6.};
  const Vector w{0., 0., 1., 0., 1.};
  Matrix c = Matrix::identity(5);
  auto patch = reference_patch(pixels, w, c);
  s.require("fixed spatial support", patch && patch->indices == std::vector<std::size_t>{0, 1, 2, 4});
  s.check("target relative to reference mean", patch->relative[0] + .5, 1e-14);
  s.check("covariance across targets", patch->covariance(0, 1) - .5, 1e-14);
  s.check("variance within reference", patch->covariance(2, 2) - .5, 1e-14);
  s.check("reference cells anticorrelate", patch->covariance(2, 3) + .5, 1e-14);
  for (auto& v : c.a)
    v += 13.;
  auto shifted = reference_patch(pixels, w, c);
  s.check("shared offset noise cancels", shifted->covariance(0, 0) - 1.5, 1e-14);
  s.require("missing reference explicitly drops pair", !reference_patch(pixels, Vector(5, 1), c));
  rejects(s, "all masked reference", [&] { reference_patch(pixels, Vector(5), c); });
  rejects(s, "invalid weights", [&] { reference_patch(pixels, Vector(5, -1.), c); });
}

void triangle(Suite& s) {
  // Weighted orthogonal residual V * (1,1,-1)^T * (-4/14).
  const std::vector<Pair> e{{0, 1, 2}, {1, 2, 3}, {0, 2, 9}};
  const auto sd = Vector{1., 2., 3.};
  Network net(3, e, independent(sd));
  s.require("triangle support",
            net.components() == 1 && net.epochs() == 3 && net.pairs() == 3 && net.degrees_of_freedom() == 1);
  s.check("first displacement", net.displacements()[1] - 16. / 7, 1e-13);
  s.check("endpoint", net.displacements()[2] - 45. / 7, 1e-13);
  s.check("variance at first", net.covariance()(1, 1) - 13. / 14, 1e-13);
  s.check("shared covariance", net.covariance()(1, 2) - 9. / 14, 1e-13);
  s.check("endpoint variance", net.covariance()(2, 2) - 45. / 14, 1e-13);
  s.check("contrast SD", net.difference(1, 2)->sd - std::sqrt(40. / 14), 1e-13);
  s.check("known self contrast", net.difference(1, 1)->sd, 0.);
  s.check("oriented circuit", net.cycles()[0].closure + 4, 0.);
  s.check("circuit SD", net.cycles()[0].sd - std::sqrt(14.), 1e-14);
  s.check("global misfit", net.chi_square() - 16. / 14, 1e-14);
  for (std::size_t k = 0; k < 3; k++) {
    const auto err = net.innovation(k);
    s.check("leave-one-out prediction", err->difference - (k == 2 ? 4 : -4), 1e-13);
    s.check("prediction error", err->sd - std::sqrt(14.), 1e-13);
  }
  auto shared = pair_covariance(e, sd, independent(Vector(3, 2.)));
  s.check("opposite epoch signs", shared(0, 1) + 4, 0.);
  s.check("same epoch signs", shared(0, 2) - 4, 0.);
  Network gls(3, e, shared);
  s.check("epoch effects leave fit unchanged", gls.displacements()[1] - net.displacements()[1], 1e-13);
  s.check("epoch effects leave closure unchanged", gls.chi_square() - net.chi_square(), 1e-13);
  s.check("epoch effects add uncertainty", gls.covariance()(1, 1) - net.covariance()(1, 1) - 8, 1e-13);
  s.check("reference correlated across dates", gls.covariance()(1, 2) - net.covariance()(1, 2) - 4, 1e-13);
  Matrix common(3);
  std::fill(common.a.begin(), common.a.end(), 1.);
  auto cancelled = pair_covariance(e, sd, common);
  s.require("pure common mode cancels", cancelled.a == independent(sd).a);
}

void correlation(Suite& s) {
  // Independent NumPy inverse-covariance calculation given in the guide.
  std::vector<Pair> e{{0, 1, 2}, {0, 2, 3}, {2, 3, -.5}, {3, 0, -1.2}, {1, 2, 2.6}, {1, 3, 0}};
  Matrix c(6);
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 6; j++)
      c(i, j) = (1 + .1 * i) * (1 + .1 * j) * std::pow(.35, std::abs(i - j));
  Network net(4, e, c), rebased(4, e, c, 3);
  const Vector reference{0., 1.6689956411378, 3.00362908405339, 1.8635041609015};
  const Vector z{.63206879053953, -.48659756001963, .78802654279864, .12649833501665, 1.06717141215381, -.54740210243267};
  s.check("dense correlated closure", net.chi_square() - 1.3968543244015172, 1e-12);
  s.check("dense correlated off-diagonal", net.covariance()(1, 3) - .33835639292932, 1e-12);
  for (std::size_t i = 0; i < 4; i++) {
    s.check("dense reference estimate", net.displacements()[i] - reference[i], 1e-12);
    s.check("re-referenced state", rebased.displacements()[i] - (reference[i] - reference[3]), 1e-12);
    s.check("reference-invariant uncertainty", rebased.difference(1, i)->sd - net.difference(1, i)->sd, 1e-12);
  }
  for (std::size_t k = 0; k < 6; k++) {
    s.check("correlated innovation", net.innovation(k)->standardized - z[k], 1e-12);
    s.check("reference-invariant innovation", rebased.innovation(k)->standardized - z[k], 1e-12);
  }
  const auto& d = net.closure_map();
  for (std::size_t i = 0; i < d.rows; i++)
    for (std::size_t j = 0; j < d.rows; j++) {
      double gram = 0;
      for (std::size_t a = 0; a < c.n; a++)
        for (std::size_t b = 0; b < c.n; b++)
          gram += d(i, a) * c(a, b) * d(j, b);
      s.check("whitened loop covariance", gram - (i == j), 1e-12);
    }
  for (const auto& cycle : net.cycles()) {
    Vector v(4);
    double variance = 0;
    for (const auto& [i, s1] : cycle.edges) {
      v[e[i].from] -= s1;
      v[e[i].to] += s1;
      for (const auto& [j, s2] : cycle.edges)
        variance += s1 * s2 * c(i, j);
    }
    s.check("cycle annihilates potentials", detail::norm(v), 0.);
    s.check("fundamental cycle uncertainty", cycle.sd - std::sqrt(variance), 1e-13);
  }
  // Changing the sign of an observation changes the sign of its
  // covariances with all remaining observations as well.
  std::swap(e[2].from, e[2].to);
  e[2].change *= -1;
  for (int k = 0; k < 6; k++)
    if (k != 2) {
      c(2, k) *= -1;
      c(k, 2) *= -1;
    }
  auto reversed = Network(4, e, c);
  s.check("directed pair reversal", reversed.displacements()[2] - reference[2], 1e-12);
  s.check("innovation sign reversal", reversed.innovation(2)->standardized + z[2], 1e-12);
}

void islands(Suite& s) {
  const std::vector<Pair> e{{2, 0, 4}, {1, 3, 3}, {3, 1, -5}};
  Network fit(5, e, Matrix::identity(3), 2);
  s.require("disconnected including isolated date", fit.components() == 3 && fit.datum(0) == 2 && fit.datum(3) == 1 &&
                                                        fit.datum(4) == 4 && !fit.supported(4) && !fit.difference(4, 4) &&
                                                        !fit.difference(0, 3));
  s.check("supported island", fit.difference(2, 0)->value - 4, 1e-14);
  s.check("parallel pairs", fit.difference(1, 3)->value - 4, 1e-14);
  s.check("two-edge closure", fit.chi_square() - 2, 1e-13);
  s.require("bridge has no cross-check", !fit.innovation(0) && fit.innovation(1));
  Network tree(3, std::vector<Pair>{{0, 2, 50}, {1, 2, 12}}, Matrix::identity(2));
  auto ambiguity = profile(tree, 28.);
  s.require("tree cannot distinguish any single slip",
            ambiguity.tied == 5 && ambiguity.aliases == 5 && ambiguity.best.excess.empty() && !ambiguity.alternative);
  s.check("tree zero redundancy", tree.chi_square(), 0.);
}

void integer_errors(Suite& s) {
  std::vector<Pair> e;
  for (std::size_t i = 0; i < 6; i++)
    for (std::size_t j = i + 1; j < 6; j++)
      e.push_back({i, j, 1.3 * (j - i)});
  e[4].change -= 12.;
  e[11].change += 6.;
  Network damaged(6, e, Matrix::identity(e.size()));
  auto best = profile(damaged, 6., {}, {2, 2, 1741});
  s.require("all bounded hypotheses", best.evaluated == 1741 && best.unique());
  s.require("signed multiple ambiguity recovery", best.best.excess == std::vector<Slip>{{4, -2}, {11, 1}});
  s.check("recovered exact closure", best.best.chi_square, 1e-22);
  s.require("different runner-up", best.alternative && best.alternative->chi_square > 1.);
  rejects<std::length_error>(s, "no partial answer at search limit", [&] { profile(damaged, 6., {}, {2, 2, 1740}); });
  // One wrong cycle in a triangle can be placed on any of its edges.
  std::vector<Pair> triangle{{0, 1, 0}, {1, 2, 0}, {0, 2, 6}};
  Network net(3, triangle, Matrix::identity(3));
  auto aliases = profile(net, 6.);
  s.require("indistinguishable positions", aliases.aliases == 3 && aliases.tied == 3 && !aliases.unique());
  auto one = profile(net, 6., std::array<std::size_t, 1>{2});
  s.require("external candidate list", one.unique() && one.best.excess == std::vector<Slip>{{2, 1}});
  triangle[2].change = 3;
  auto half = profile(Network(3, triangle, Matrix::identity(3)), 6.);
  s.require("half-cycle ties differ from aliases", half.aliases == 1 && half.tied == 4 && half.best.excess.empty());
  s.check("zero score separation", half.alternative->chi_square - half.best.chi_square, 1e-13);
  triangle[0].change = 6;
  triangle[2].change = 6;
  auto invisible = Network(3, triangle, Matrix::identity(3));
  s.check("integer epoch shift invisible to all closures", invisible.chi_square(), 1e-25);
  s.check("unobservable shift absorbed as motion", invisible.displacements()[2] - 6., 1e-13);
}

void direct_profile(Suite& s) {
  // Exhaustively refit each alternative under non-diagonal errors.
  std::vector<Pair> edges{{0, 1, 2}, {2, 0, -3}, {2, 3, 26.5}, {0, 3, 1.2}, {1, 2, 2.6}, {3, 1, 0}};
  Matrix c(6);
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 6; j++)
      c(i, j) = (1 + .1 * i) * (1 + .1 * j) * std::pow(.35, std::abs(i - j));
  const auto fit = Network(4, edges, c);
  const auto scan = profile(fit, 28.);
  Vector scores{fit.chi_square()};
  for (std::size_t k = 0; k < edges.size(); k++)
    for (int shift : {-1, 1}) {
      auto candidate = edges;
      candidate[k].change -= shift * 28.;
      scores.push_back(Network(4, candidate, c, 2).chi_square());
    }
  std::sort(scores.begin(), scores.end());
  s.require("profile identifies signed fault", scan.best.excess == std::vector<Slip>{{2, 1}});
  s.check("profile equals best explicit refit", scan.best.chi_square - scores[0], 1e-11);
  s.check("profile alternative agrees with refit", scan.alternative->chi_square - scores[1], 1e-10);

  // Vary date permutation, root, observation sign and pair order.
  double error = 0, misfit = 0;
  std::size_t trials = 0;
  std::array<std::size_t, 4> perm{0, 1, 2, 3};
  do {
    auto a = edges;
    Matrix v(6);
    for (int i = 0; i < 6; i++) {
      a[i].from = perm[edges[i].from];
      a[i].to = perm[edges[i].to];
      if (i % 2) {
        std::swap(a[i].from, a[i].to);
        a[i].change *= -1;
      }
      for (int j = 0; j < 6; j++)
        v(5 - i, 5 - j) = ((i + j) % 2 ? -1 : 1) * c(i, j);
    }
    std::reverse(a.begin(), a.end());
    Network changed(4, a, v);
    for (std::size_t i = 0; i < 4; i++)
      for (std::size_t j = 0; j < i; j++) {
        const auto x = fit.difference(i, j), y = changed.difference(perm[i], perm[j]);
        error = std::max({error, std::abs(x->value - y->value), std::abs(x->sd - y->sd)});
        ++trials;
      }
    misfit = std::max(misfit, std::abs(fit.chi_square() - changed.chi_square()));
  } while (std::next_permutation(perm.begin(), perm.end()));
  s.require("every permutation tested", trials == 144);
  s.check("differences invariant across representations", error, 3e-13);
  s.check("chi-square invariant across representations", misfit, 1e-11);
}

void invalid(Suite& s) {
  const std::vector<Pair> p{{0, 1, 5}, {0, 2, -2}};
  auto i = Matrix::identity(2);
  rejects(s, "empty stack", [&] { Network(3, {}, i); });
  rejects(s, "bad datum", [&] { Network(3, p, i, 3); });
  rejects(s, "bad index", [&] { Network(2, p, i); });
  rejects(s, "self pair", [&] { Network(2, std::vector<Pair>{{0, 0, 0}}, i); });
  rejects(s, "unfiltered missing", [&] { Network(2, std::vector<Pair>{{0, 1, NAN}}, i); });
  rejects(s, "bad dimensions", [&] { Network(3, p, Matrix(3)); });
  rejects(s, "malformed storage", [&] {
    auto bad = i;
    bad.a.pop_back();
    Network(3, p, bad);
  });
  rejects(s, "singular edge errors", [&] { Network(3, p, Matrix(2)); });
  rejects(s, "asymmetric errors", [&] {
    auto bad = i;
    bad(1, 0) = .01;
    Network(3, p, bad);
  });
  rejects(s, "indefinite epoch model", [&] {
    auto bad = Matrix::identity(3);
    bad(1, 0) = bad(0, 1) = 2;
    pair_covariance(p, Vector{1., 2.}, bad);
  });
  rejects(s, "zero standard deviation", [] { independent(Vector{0}); });
  rejects(s, "duplicate candidate", [&] { profile(Network(3, p, i), 1., std::array<std::size_t, 2>{1, 1}); });
  rejects(s, "nonpositive fringe", [&] { profile(Network(3, p, i), 0.); });
}
} // namespace
int main() {
  Suite s;
  spatial(s);
  triangle(s);
  correlation(s);
  islands(s);
  integer_errors(s);
  direct_profile(s);
  invalid(s);
  return s.done();
}
