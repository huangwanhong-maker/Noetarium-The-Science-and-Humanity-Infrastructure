#include <ecology/distributions/intensity.hpp>
#include <calx/verification/check.hpp>
#include <array>

namespace {
using namespace ecology::distributions;
using calx::verification::Suite;
template <class E = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}
void constants(Suite& s) {
  const std::array panel{Cell{{1}, .5, 2, Survey::count, 0, 5}, Cell{{1}, 1.5, 6, Survey::count, 0, 5},
                         Cell{{1}, 1, 1, Survey::count, 0, 8}, Cell{{1}, 2, 6, Survey::count, 0, 9}};
  auto r = fit(panel, {0});
  s.check("intercept rate", std::exp(r.beta[0]) - 3, 1e-10);
  s.check("observed curvature", r.inverse(0, 0) - 1. / 15, 1e-11);
  s.check("scores by block", r.sandwich->operator()(0, 0) - 8. / 225, 1e-12);
  s.require("absolute data", r.absolute && r.blocks == 3 && !r.requires_penalty);
  auto u = assess(r, panel);
  s.check("total", *u.expected - 15, 1e-10);
  s.check("baseline gain", u.allocation_gain, 1e-13);
  s.check("total prediction", expected_count(r, Vector{1}, 100) - 300, 1e-9);
  std::vector<Cell> binary;
  for (int i = 0; i < 10; ++i)
    binary.push_back({{1}, .4, i < 7 ? 1u : 0u, Survey::presence});
  auto f = fit(binary, {-2});
  s.check("cloglog inverse", expected_count(f, Vector{1}, .4) + std::log(.3), 1e-10);
  s.require("one block has no sandwich", !f.sandwich);
  auto p = likelihood(binary, f.beta);
  s.check("binary expectation", p.expected[2] - .7, 1e-10);
  s.check("binary log likelihood", p.log_likelihood - 7 * std::log(.7) - 3 * std::log(.3), 1e-12);
  s.require("binary not scored as counts", rejects([&] { assess(f, binary); }));
  for (auto b : {-1000., -11., -1., 1., 1000.}) {
    auto pp = likelihood(std::span(binary).first(1), Vector{b});
    s.require("stable positive log probability",
              std::isfinite(pp.log_likelihood) && pp.log_likelihood <= 0 && pp.score[0] >= 0 && pp.curvature(0, 0) >= 0);
  }
}
void campaigns(Suite& s) {
  constexpr auto C = Survey::conditional;
  std::array cells{Cell{{0}, 1, 4, C, 1, 0}, Cell{{1}, 2, 16, C, 1, 1}, Cell{{0}, 2, 3, C, 2, 0},
                   Cell{{1}, 3, 9, C, 2, 1}};
  auto r = fit(cells, {0});
  s.require("relative data", !r.absolute);
  s.check("shared slope", r.beta[0] - std::log(2.), 1e-12);
  s.check("multinomial curvature", 1 / r.inverse(0, 0) - 3.2 - 2.25, 1e-10);
  s.require("conditional no absolute scale", rejects([&] { expected_count(r, Vector{1}, 1); }));
  for (auto& c : cells)
    c.exposure *= c.campaign == 1 ? 1e180 : 1e-140;
  auto other = fit(cells, {0});
  s.check("arbitrary effort scale", other.beta[0] - r.beta[0], 1e-12);
  for (auto& c : cells)
    c.x.insert(c.x.begin(), 1.);
  s.require("intercept not determined", rejects([&] { fit(cells, {0, 0}); }));
  auto prior = fit(cells, {1, 1}, {{1., 0.}});
  s.require("penalty-supported fit", prior.requires_penalty && !prior.absolute);
  s.check("anchored to penalty", prior.beta[0], 1e-12);
  s.check("same fitted slope", prior.beta[1] - r.beta[0], 1e-11);
  // Anchor the scale with an independent count at x=0.
  std::vector<Cell> mix(cells.begin(), cells.end());
  mix.push_back({{1, 0}, 4, 20, Survey::count});
  auto anchored = fit(mix, {0, 0});
  s.check("absolute prediction", expected_count(anchored, Vector{1, 1}, 2) - 20., 1e-10);
  s.check("conditional-only slope unaffected", anchored.beta[1] - r.beta[0], 1e-11);
  s.require("no regularization", !anchored.requires_penalty && anchored.absolute);
  auto c = contrast(anchored, Vector{0, 1});
  s.check("log linear contrast", c.log_ratio - std::log(2.), 1e-10);
  s.check("slope error", c.se - std::sqrt(r.inverse(0, 0)), 1e-11);
  for (auto& a : cells)
    a.y = 0;
  s.require("empty groups", rejects([&] { likelihood(cells, Vector{0, 0}); }));
}
void derivatives(Suite& s) {
  std::vector<Cell> panel;
  for (int i = 0; i < 64; ++i) {
    auto survey = i % 3 == 0 ? Survey::count : i % 3 == 1 ? Survey::presence : Survey::conditional;
    panel.push_back({{1, std::sin(i), std::cos(.2 * i)},
                     .3 + .1 * (i % 13),
                     static_cast<unsigned>(i % (survey == Survey::presence ? 2 : 5)),
                     survey,
                     static_cast<std::size_t>(i % 2),
                     static_cast<std::size_t>(i % 7)});
  }
  for (double offset : {-11., -4., 0., 2.}) {
    Vector beta{offset, .22, -.54};
    auto x = likelihood(panel, beta);
    for (int j = 0; j < 3; ++j) {
      auto b = beta;
      constexpr auto h = 1e-5;
      b[j] += h;
      auto hi = likelihood(panel, b);
      b[j] -= 2 * h;
      auto lo = likelihood(panel, b);
      s.check("joint score", (hi.log_likelihood - lo.log_likelihood) / (2 * h) - x.score[j], 2e-8);
      double score = 0;
      for (auto& [_, z] : x.block_scores)
        score += z[j];
      s.check("profile cluster scores", score - x.score[j], 1e-12);
      for (int k = 0; k < 3; ++k)
        s.check("joint curvature", (hi.score[k] - lo.score[k]) / (2 * h) + x.curvature(k, j), 2e-8);
    }
  }
  auto f = fit(panel, {0., 0., 0.}, {{0, 1, 1}});
  auto l = likelihood(panel, f.beta);
  for (int j = 0; j < 3; ++j)
    s.check("penalized optimum", l.score[j] - (j ? f.beta[j] : 0.), 1e-8);
  s.require("negative precision", rejects([&] { fit(panel, {0, 0, 0}, {{0, 1, -.1}}); }));
  s.require("finite budget", rejects<std::runtime_error>([&] { fit(panel, {0, 0, 0}, {{}, 1}); }));
  s.require("invalid length", rejects([&] { fit(panel, {0, 0}); }));
  panel[0].exposure = 0;
  s.require("invalid exposure", rejects([&] { fit(panel, {0, 0, 0}); }));
  panel[0].exposure = 1;
  panel[1].y = 2;
  s.require("incompatible observation", rejects([&] { fit(panel, {0, 0, 0}); }));
  std::array zero{Cell{{1}, 1, 0}};
  s.require("no finite count optimum", rejects<std::runtime_error>([&] { fit(zero, {0}); }));
}
} // namespace
int main() {
  Suite s;
  constants(s);
  campaigns(s);
  derivatives(s);
  return s.done();
}
