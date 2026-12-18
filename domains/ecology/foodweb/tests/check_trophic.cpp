#include "common.hpp"
#include <ecology/foodweb/trophic.hpp>
#include <random>

namespace {
void paths(Suite& s) {
  Matrix f(5);
  f(0, 2) = 3;
  f(1, 2) = 1;
  f(1, 3) = 1;
  f(2, 3) = 3;
  f(3, 4) = 1;
  const auto x = trophic(f);
  s.require("two primary sources", x.basal == std::vector<std::size_t>{0, 1});
  s.check("weighted trophic levels", error(x.level, {1, 1, 2, 2.75, 3.75}), 1e-14);
  s.check("one-step omnivory", error(x.omnivory, {0, 0, 0, .1875, 0}), 1e-14);
  s.check("inherited path variance", error(x.path_variance, {0, 0, 0, .1875, .1875}), 1e-14);
  s.check("source zero through shared diet", x.source(4, 0) - .5625, 1e-14);
  s.check("source one via two paths", x.source(4, 1) - .4375, 1e-14);
  s.check("transient has no terminal probability", x.source(4, 4), 0);
  s.check("effective prey", x.effective_prey[3] - std::pow(.75, -.75) * std::pow(.25, -.25), 1e-13);
  s.check("weighted incoherence", *x.incoherence - std::sqrt(.1875 * 4 / 9), 1e-13);
  s.check("fundamental matrix equation",
          calx::linalg::norm1((Matrix::identity(5) - x.diet) * x.visits - Matrix::identity(5)), 1e-13);
  const auto cannibal = trophic(matrix(2, {0, 3, 0, 1}));
  s.check("geometric return mean", cannibal.level[1] - 1 - 4. / 3, 1e-13);
  s.check("geometric return variance", cannibal.path_variance[1] - 4. / 9, 1e-13);
  s.check("cannibal does reach the source", cannibal.source(1, 0) - 1, 1e-13);
  s.require("edgeless web has no incoherence", !trophic(Matrix(3)).incoherence);
  s.check("all basal", error(trophic(Matrix(3)).level, {1, 1, 1}), 0);
  s.require("closed diet component", rejects([] { trophic(matrix(3, {0, 0, 0, 0, 0, 1, 0, 1, 0})); }));
  s.require("negative diet", rejects([] { trophic(matrix(2, {0, -1, 0, 0})); }));
  s.require("missing diet", rejects([] { trophic(matrix(2, {0, missing, 0, 0})); }));
  s.require("empty diet", rejects([] { trophic(Matrix{}); }));
  s.require("malformed matrix", rejects([] { trophic(matrix(2, {1})); }));
}

void sensitivity(Suite& s) {
  const auto f = matrix(4, {0, 1, 2, 1, 0, 0, 4, 3, 0, 0, 1, 1, 0, 0, 2, 0});
  const auto t = trophic(f);
  const auto a = level_sensitivity(t, 3);
  double derivative = 0, neutral = 0;
  constexpr double h = 1.e-5;
  for (std::size_t j = 0; j < f.n; ++j) {
    double sum = 0;
    for (std::size_t i = 0; i < f.n; ++i) {
      auto left = f, right = f;
      left(i, j) *= std::exp(-h);
      right(i, j) *= std::exp(h);
      const double diff = (trophic(right).level[3] - trophic(left).level[3]) / (2 * h);
      derivative = std::max(derivative, std::abs(diff - a(i, j)));
      sum += a(i, j);
    }
    neutral = std::max(neutral, std::abs(sum));
  }
  s.check("all link derivatives through cycles", derivative, 1e-9);
  s.check("consumer-specific diet scaling", neutral, 1e-13);
  s.require("increasing basal share lowers top position", a(0, 3) < 0);
  s.require("self-feeding raises downstream position", a(2, 2) > 0);
  s.require("invalid target", rejects([&] { level_sensitivity(t, 4); }));
  auto corrupted = t;
  corrupted.visits.a.clear();
  s.require("bad visit matrix", rejects([&] { level_sensitivity(corrupted, 1); }));
}

void heights(Suite& s) {
  Matrix f(7);
  f(0, 1) = 2;
  f(1, 2) = 1;
  f(3, 4) = 1;
  f(4, 5) = 1;
  f(5, 3) = 1;
  const auto d = directionality(f);
  s.check("centered chain and equal cycle", error(d.height, {-1, 0, 1, 0, 0, 0, 0}), 1e-13);
  s.require("two connected groups and an isolate", d.component == std::vector<std::size_t>{0, 0, 0, 1, 1, 1, 2});
  s.check("cycle contributes unit cost", *d.incoherence - .5, 1e-13);
  s.check("chain contributes unit distance", *d.mean_step - .5, 1e-13);
  const auto x = directionality(matrix(2, {0, 3, 1, 0}));
  s.check("unbalanced two-cycle", x.height[1] - x.height[0] - .5, 1e-13);
  s.check("two-cycle incoherence", *x.incoherence - .75, 1e-13);
  s.check("loop contributes unit cost", *directionality(matrix(1, {1})).incoherence - 1, 1e-13);
  s.require("no steps", !directionality(Matrix(4)).mean_step);
  std::mt19937 gen(909);
  double gradient = 0, identity = 0;
  for (int trial = 0; trial < 64; ++trial) {
    Matrix w(8);
    for (double& v : w.a)
      v = gen() % 5;
    const auto g = directionality(w);
    identity = std::max(identity, std::abs(*g.incoherence + *g.mean_step - 1));
    for (std::size_t i = 0; i < w.n; ++i) {
      double slope = 0;
      for (std::size_t j = 0; j < w.n; ++j)
        slope += (w(i, j) + w(j, i)) * (g.height[i] - g.height[j]) + w(i, j) - w(j, i);
      gradient = std::max(gradient, std::abs(slope));
    }
  }
  s.check("MacKay energy identity", identity, 1e-12);
  s.check("normal equations", gradient, 1e-11);
}

void losses(Suite& s) {
  Matrix f(6);
  f(0, 2) = 3;
  f(1, 2) = 1;
  f(2, 3) = 9;
  f(1, 3) = 1;
  f(3, 4) = 1;
  f(1, 4) = 2;
  f(4, 5) = 1;
  const auto x = cascade(f, {0}, Vector(6, .5));
  s.require("synchronous losses", x.waves == std::vector<std::vector<std::size_t>>{{0}, {2}, {3}});
  s.require("indirect survival", x.survivors == std::vector<std::size_t>{1, 4, 5});
  s.check("retained share of original diet", x.retained[4] - 2. / 3, 1e-13);
  s.require("equality survives", cascade(f, {0}, Vector(6, .25)).survivors.size() == 5);
  f(5, 4) = 1;
  s.require("unsupported feeding loop collapses", cascade(f, {0, 1}, Vector(6, 0)).survivors.empty());
  s.require("no primary shock", cascade(f, {}, Vector(6, 1)).survivors.size() == 6);
  s.require("impossible threshold", rejects([&] { cascade(f, {1}, Vector(6, 1.1)); }));
  s.require("duplicate primary", rejects([&] { cascade(f, {1, 1}, Vector(6)); }));
  s.require("invalid primary", rejects([&] { cascade(f, {6}, Vector(6)); }));
}
} // namespace
int main() {
  Suite s;
  paths(s);
  sensitivity(s);
  heights(s);
  losses(s);
  return s.done();
}
