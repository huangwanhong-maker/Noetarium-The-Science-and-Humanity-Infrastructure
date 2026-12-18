#include <evolution/phylogeny/quartet_algebra.hpp>
#include <calx/verification/check.hpp>
using namespace evolution::phylogeny::quartet;
namespace {
// Independent sum over both hidden states, in the original probability coordinates.
Distribution enumerate(size_t split, const Parameters& edge) {
  auto [a, b, c, d] = splits.at(split);
  auto factor = [&](size_t i, bool x, bool y) { return (1 + (x == y ? 1 : -1) * edge[i]) / 2; };
  Distribution p{};
  for (unsigned m = 0; m < 16; m++)
    for (bool x : {false, true})
      for (bool y : {false, true})
        p[m] += factor(4, x, y) * factor(a, m & bit(a), x) * factor(b, m & bit(b), x) * factor(c, m & bit(c), y) *
                factor(d, m & bit(d), y) / 2;
  return p;
}
} // namespace
int main() {
  calx::verification::Suite s;
  Parameters edge{Q(2, 3), Q(3, 5), Q(4, 5), Q(4, 7), Q(1, 3)}, squared = edge;
  for (auto& x : squared)
    x = x * x;
  for (size_t k = 0; k < 3; k++) {
    auto p = cfn(k, edge);
    s.require("Fourier parametrization vs hidden state sum", p == enumerate(k, edge));
    auto w = walsh(walsh(p));
    for (auto& x : w)
      x /= 16;
    s.require("Walsh inversion", w == p);
    for (size_t j = 0; j < 3; j++) {
      auto r = score(j, p);
      s.require("rank, all minors and Fourier quadrics", r.rank == (j == k ? 2u : 4u) &&
                                                             r.sum_squared_minors.is_zero() == (j == k) &&
                                                             r.fourier_residual.is_zero() == (j == k));
      auto inferred = recover_positive(j, p);
      s.require("edge recovery", j == k ? inferred == squared : !inferred);
    }
    s.require("unique exact minimum", best_split(p) == k);
  }
  auto p = cfn(1, {1, 1, 1, 1, 1});
  s.require("star contracts internal branch", !best_split(p));
  auto uninformative = cfn(0, {0, 0, 0, 0, 0});
  s.require("boundary unidentifiable", !recover_positive(0, uninformative) && score(0, uninformative).rank == 1);
  // A signed substitution on one leaf preserves rank. It is outside
  // the nonnegative-fidelity model, even when all Fourier equations vanish.
  p = cfn(1, edge);
  for (size_t i = 0; i < 8; i++)
    std::swap(p[i], p[i + 8]);
  s.require("equality constraints alone do not imply stochastic feasibility",
            score(1, p).fourier_residual == 0 && score(1, p).rank == 2 && !recover_positive(1, p));
  Counts c{};
  c[0] = c[15] = 390;
  c[3] = c[12] = 110;
  std::mt19937_64 rng(150);
  auto bs = bootstrap(c, 40, rng);
  s.require("well separated bootstrap", bs.votes[0] == 40 && !bs.tied);
  c[3] = c[12] = 0;
  s.require("ties are recorded", bootstrap(c, 7, rng).tied == 7);
  auto rejects = [](auto f) {
    try {
      f();
      return false;
    } catch (const std::exception&) {
      return true;
    }
  };
  s.require("empty observations", rejects([] { frequencies({}); }));
  s.require("invalid parameters", rejects([] { cfn(0, {1, 1, 1, 1, 2}); }));
  s.require("invalid distribution", rejects([] { score(0, {}); }));
  c[0] = 7199999999999998ULL;
  c[3] = c[12] = 1;
  c[15] = 0;
  s.require("refuse unresolved bootstrap tails", rejects([&] { bootstrap(c, 1, rng); }));
  c[3] = c[12] = 0;
  c[15] = 390;
  c[0] = UINT64_MAX;
  s.require("exact normalization of large counts", frequencies(c)[0] + frequencies(c)[15] == 1);
  s.require("bootstrap guard", rejects([&] { bootstrap(c, 30, rng); }));
  return s.done();
}
