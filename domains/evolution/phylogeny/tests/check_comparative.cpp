#include <evolution/phylogeny/comparative.hpp>
#include <calx/linalg/cholesky.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <numeric>

using namespace evolution::phylogeny;
using namespace evolution::phylogeny::comparative;
using calx::linalg::Matrix;
using calx::verification::Suite;

namespace {
template <class F> bool rejects(F f) {
  try {
    f();
    return false;
  } catch (const std::exception&) {
    return true;
  }
}

Tree example() {
  Tree t;
  t.rooted = true;
  t.add(-1);
  t.add(0, .4);
  t.add(0, .9);
  t.add(1, .15);
  t.add(1, .7);
  t.add(2, .5);
  t.add(2, .31);
  t.add(2, .4);
  return t;
}

// Independent dense Gaussian conditioning using pairwise divergence times.
void compare(Suite& s, Diffusion d, Normal prior) {
  auto tree = example();
  const auto n = tree.size();
  Observations observations(n);
  observations[1] = Normal{-.13, .025};
  observations[3] = Normal{1.03, 0};
  observations[4] = Normal{.31, .35};
  observations[5] = Normal{.24, .01};
  observations[7] = Normal{.87, 0};
  Posterior post(tree, observations, d, prior);
  std::vector<double> times(n), means(n);
  Matrix cov(n);
  for (std::size_t i = 0; i < n; ++i) {
    if (i) times[i] = times[tree[int(i)].parent] + tree[int(i)].length;
    means[i] = d.optimum + (prior.mean - d.optimum) * std::exp(-d.attraction * times[i]);
    for (std::size_t j = 0; j <= i; ++j) {
      int u = int(i), v = int(j);
      while (u != v) {
        if (u > v)
          u = tree[u].parent;
        else
          v = tree[v].parent;
      }
      const auto k = d.attraction;
      const double a = std::exp(-2 * k * times[u]);
      const double variance = prior.variance * a + (k ? d.rate * (1 - a) / (2 * k) : d.rate * times[u]);
      cov(i, j) = cov(j, i) = variance * std::exp(-k * (times[i] + times[j] - 2 * times[u]));
    }
  }
  const std::vector<int> observed{1, 3, 4, 5, 7};
  const auto m = observed.size();
  Matrix a(m);
  std::vector<double> innovation(m);
  for (std::size_t i = 0; i < m; ++i) {
    const auto k = observed[i];
    innovation[i] = observations[k]->mean - means[k];
    for (std::size_t j = 0; j < m; ++j)
      a(i, j) = cov(k, observed[j]);
    a(i, i) += observations[k]->variance;
  }
  auto f = calx::linalg::cholesky(a);
  auto alpha = calx::linalg::cholesky_solve(f, innovation);
  double ll = -.5 * m * std::log(2 * std::numbers::pi);
  for (std::size_t i = 0; i < m; ++i)
    ll -= std::log(f.l(i, i)) + .5 * alpha[i] * innovation[i];
  s.check("dense covariance log likelihood", post.log_likelihood() - ll, 5e-13);
  Matrix draws(n);
  for (std::size_t i = 0; i < n; ++i) {
    std::vector<double> z(n);
    z[i] = 1;
    auto sample = post.draw(z);
    for (std::size_t j = 0; j < n; ++j)
      draws(j, i) = sample[j] - post.at(j).mean;
  }
  double mean_error = 0, cov_error = 0, draw_error = 0;
  for (std::size_t i = 0; i < n; ++i) {
    std::vector<double> cross(m);
    double mean = means[i];
    for (std::size_t j = 0; j < m; ++j) {
      cross[j] = cov(i, observed[j]);
      mean += cross[j] * alpha[j];
    }
    mean_error = std::max(mean_error, std::abs(post.at(i).mean - mean));
    auto gain = calx::linalg::cholesky_solve(f, cross);
    for (std::size_t j = 0; j < n; ++j) {
      double value = cov(i, j), draw = 0;
      for (std::size_t k = 0; k < m; ++k)
        value -= gain[k] * cov(j, observed[k]);
      for (std::size_t k = 0; k < n; ++k)
        draw += draws(i, k) * draws(j, k);
      draw_error = std::max(draw_error, std::abs(draw - value));
      if (i == j) cov_error = std::max(cov_error, std::abs(post.at(i).variance - value));
      if (tree[int(i)].parent == int(j)) cov_error = std::max(cov_error, std::abs(post.parent_covariance(i) - value));
    }
  }
  s.check("conditional means against dense", mean_error, 2e-13);
  s.check("vertex variances and edge covariances", cov_error, 2e-13);
  s.check("joint draw covariance against Schur complement", draw_error, 2e-13);
  auto inside = post.along(4, .2);
  tree[1].children.pop_back();
  int k = tree.add(1, .2);
  tree[4].parent = k;
  tree[k].children.push_back(4);
  tree[4].length = .5;
  observations.push_back({});
  auto inserted = Posterior(tree, observations, d, prior).at(k);
  s.check("bridge mean via latent node", inside.mean - inserted.mean, 2e-14);
  s.check("bridge variance via latent node", inside.variance - inserted.variance, 2e-14);
}
} // namespace

int main() {
  Suite s;
  compare(s, {.8, 0, 0}, {.2, .5});
  compare(s, {.8, 0, 0}, {.2, 0});
  compare(s, {.8, .75, -.1}, {.2, .5});
  compare(s, {.8, .75, -.1}, {.2, 0});
  auto t = example();
  Observations y(t.size());
  Diffusion ou{.7, .3, 2};
  Posterior unobserved(t, y, ou, ou.stationary());
  s.check("unit likelihood without data", unobserved.log_likelihood(), 0);
  s.check("stationary prior mean", unobserved.at(4).mean - 2, 1e-15);
  s.check("stationary prior variance", unobserved.at(4).variance - .7 / .6, 1e-15);
  y[3] = Normal{4, 0};
  Posterior exact(t, y, {1}, {0, 0});
  s.check("fixed observation", exact.at(3).variance, 0);
  s.check("Brownian bridge mean", exact.at(1).mean - 4 * .4 / .55, 1e-14);
  s.check("Brownian bridge variance", exact.at(1).variance - .4 * .15 / .55, 1e-14);
  s.check("descendant missing", exact.at(4).variance - exact.at(1).variance - .7, 2e-15);
  y[3]->variance = 1e-180;
  Posterior precise(t, y, {1}, {0, 0});
  s.check("tiny measurement error keeps finite evidence", precise.log_likelihood() - exact.log_likelihood(), 1e-13);
  s.check("tiny positive conditional variance", precise.at(3).variance / 1e-180 - 1, 1e-14);
  y[3]->variance = 0;
  Posterior limit(t, y, {1, 1e-15, 1}, {0, 0});
  s.check("OU approaches Brownian", limit.at(1).mean - exact.at(1).mean, 1e-13);
  auto long_tree = t;
  long_tree[3].length = 1e6;
  Posterior decorrelated(long_tree, y, ou, ou.stationary());
  s.check("memory lost on long branch", decorrelated.at(1).mean - 2, 1e-15);
  auto zero = t;
  zero[3].length = 0;
  Posterior instant(zero, y, {1}, {0, 1});
  s.check("zero time exact propagation", instant.at(1).mean - 4, 1e-15);
  s.check("zero time bridge", instant.along(3, 0).variance, 0);
  y[1] = Normal{4, 0};
  s.require("singular duplicated observations", rejects([&] { Posterior bad(zero, y, {1}, {0, 1}); }));
  s.require("negative observation variance", rejects([&] {
              auto data = y;
              data[3]->variance = -1;
              Posterior bad(t, data, {1}, {0, 1});
            }));
  s.require("stationarity needs attraction", rejects([] { Diffusion{}.stationary(); }));
  s.require("draw dimension", rejects([&] { instant.draw({}); }));
  s.require("outside edge", rejects([&] { instant.along(3, 1); }));
  auto invalid = [&](auto change) {
    auto tree = t;
    change(tree);
    return rejects([&] { Posterior bad(tree, y, ou, ou.stationary()); });
  };
  s.require("unrooted", invalid([](Tree& a) { a.rooted = false; }));
  s.require("missing time", invalid([](Tree& a) { a[2].length = ABSENT; }));
  s.require("negative branch length", invalid([](Tree& a) { a[2].length = -1; }));
  s.require("duplicate child", invalid([](Tree& a) { a[0].children.push_back(1); }));
  s.require("bad index", invalid([](Tree& a) { a[0].children.push_back(500); }));
  s.require("disconnected", invalid([](Tree& a) { a[1].children.clear(); }));

  s.require("inconsistent parent pointer", invalid([](Tree& a) { a[2].parent = 1; }));
  s.require("cycle through root", invalid([](Tree& a) { a[3].children.push_back(0); }));
  // Node numbering need not follow either traversal. Here the root
  // follows both tips in storage order.
  Tree shifted;
  shifted.rooted = true;
  shifted.root = 2;
  shifted.nodes.resize(3);
  shifted[2].children = {0, 1};
  shifted[0].parent = shifted[1].parent = 2;
  shifted[0].length = shifted[1].length = 1.;
  Observations one{Normal{1., 0}, {}, {}};
  Posterior far(shifted, one, {1.}, {1e25, 0});
  s.check("exact observation far from fixed root", far.at(0).mean - 1., 0.);
  one[0]->variance = 1e-40;
  Posterior near_exact(shifted, one, {1.}, {1e25, 0});
  s.check("positive variance far from fixed root", near_exact.at(0).mean - (1. + 1e-15), 3e-16);
  shifted[0].length = shifted[1].length = 1e-40;
  Observations pair{Normal{1., 0}, Normal{2., 0}, {}};
  Posterior tight(shifted, pair, {1.}, {1e25, 1e50});
  s.check("nonpreorder tree under diffuse distant prior", tight.at(2).mean - 1.5, 1e-15);
  // Difference of the two measured tips has variance 2e-40.
  s.check("short branches retain the measured contrast", tight.log_likelihood() / -2.5e39 - 1., 1e-15);
  shifted[0].length = 1e30;
  shifted[1].length = 1.;
  const Trait extreme{1e30, 1., {}};
  s.check("highly unequal tip precision", contrasts(shifted, extreme).root_mean - 2., 1e-15);
  std::reverse(shifted[2].children.begin(), shifted[2].children.end());
  s.check("highly unequal precision in reverse order", contrasts(shifted, extreme).root_mean - 2., 1e-15);
  shifted[0].length = 1.;
  Posterior draw(shifted, Observations(3), {1., std::log(2.), -1e25}, {1e25, 1.});
  const auto sample = draw.draw(std::array{0., 0., 1.});
  s.check("retain parent innovation despite rounding of large mean", sample[0] - draw.at(0).mean - .5, 5e-7);
  Tree star;
  star.rooted = true;
  star.add(-1);
  for (int j = 0; j < 5; ++j)
    star.add(0, 2.);
  Trait x{{}, 1., 2., 3., 4., 5.}, z{{}, 3., 5., 6., 10., {}};
  auto computed = contrasts(star, x);
  s.check("star GLS mean", computed.root_mean - 3, 1e-14);
  s.check("star root variance", computed.root_variance_factor - .4, 1e-15);
  s.check("Brownian ML rate", computed.rate_ml - 1, 1e-14);
  s.check("Brownian REML rate", computed.rate_reml - 1.25, 1e-14);
  auto fit = brownian_regression(star, x, z);
  s.require("pairwise complete cases", fit.observations == 4);
  s.check("star gives OLS slope", fit.slope - 2.2, 1e-14);
  s.check("star gives OLS offset", fit.intercept - .5, 1e-14);
  s.check("residual rate", fit.residual_rate - .45, 1e-14);
  s.check("slope error", fit.slope_se - std::sqrt(.18), 1e-14);
  // Direct GLS on C = diag(.15,.7,.5,.31,.4) plus .4 and .9 on
  // the two diagonal blocks of sizes two and three, respectively.
  auto correlated = brownian_regression(t, Trait{{}, {}, {}, 2., 1., 3., 4., 6.}, Trait{{}, {}, {}, 1., 2., 7., 3., 9.});
  s.check("nonstar dense regression slope", correlated.slope - 1.2199346834679083, 3e-14);
  s.check("nonstar dense regression intercept", correlated.intercept + .484559113408384, 3e-14);
  s.check("nonstar dense regression residual", correlated.residual_rate - 15.121426126288364, 3e-13);
  s.check("nonstar dense regression uncertainty", correlated.slope_se - .9647278849439074, 3e-14);
  auto permuted = star;
  std::reverse(permuted[0].children.begin(), permuted[0].children.end());
  s.check("order-independent slope", brownian_regression(permuted, x, z).slope - fit.slope, 1e-14);
  s.require("constant predictor", rejects([&] { brownian_regression(star, Trait{{}, 1., 1., 1., 1., 1.}, z); }));
  s.require("no measured tips", rejects([&] { contrasts(star, Trait(star.size())); }));
  Tree deep;
  deep.rooted = true;
  deep.add(-1);
  for (int j = 0; j < 15000; ++j)
    deep.add(j, .001);
  Observations last(deep.size());
  last.back() = Normal{1, 0};
  Posterior path(deep, last, {1}, {0, 0});
  s.check("iterative long chain bridge", path.at(7500).mean - .5, 2e-12);
  return s.done();
}
