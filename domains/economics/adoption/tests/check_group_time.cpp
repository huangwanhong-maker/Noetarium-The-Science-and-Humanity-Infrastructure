#include "fixture.hpp"

namespace {
// Vary both model-fitting weights and outcome changes. Differences through
// the entire estimator check the two nuisance-fit corrections separately.
void perturbations(Suite& checks, Method method, double oracle) {
  auto p = fixture();
  auto cell = group_time(p, 3, 5, {method});
  const auto& r = cell.effect;
  checks.check("SciPy point estimate", r.value - oracle, 2e-13);
  checks.check("log-weight scale invariance", sum(r.score), 2e-14);
  checks.check("unit treated mass", sum(cell.treated_weights) - 1, 2e-15);
  checks.check("unit comparison mass", sum(cell.control_weights) - 1, 2e-15);
  checks.require("comparison contamination removed",
                 cell.support.controls == 16 && cell.control_weights[44] == 0 && r.score[44] == 0);
  checks.require("cluster counts", cell.support.treated_clusters == 5 && cell.support.control_clusters == 8);
  checks.require("effective sizes", cell.support.effective_treated <= 10 && cell.support.effective_controls <= 16);
  checks.require("cluster exposure",
                 cell.support.largest_treated_cluster >= .2 && cell.support.largest_control_cluster >= .125);
  double derivative = 0, loading = 0, value = 0;
  double h = 1e-5;
  for (std::size_t j = 0; j < p.size(); ++j) {
    auto plus = p, minus = p;
    plus[j].weight *= std::exp(h);
    minus[j].weight *= std::exp(-h);
    auto refit = [&]() {
      return (group_time(plus, 3, 5, {method}).effect.value - group_time(minus, 3, 5, {method}).effect.value) / (2 * h);
    };
    derivative = std::max(derivative, std::abs(r.score[j] - refit()));
    plus[j] = minus[j] = p[j];
    plus[j].outcome[5] += h;
    minus[j].outcome[5] -= h;
    loading = std::max(loading, std::abs(cell.outcome_loading[j] - refit()));
    value += cell.outcome_loading[j] * (p[j].outcome[5] - p[j].outcome[2]);
  }
  checks.check("all log-weight derivatives", derivative, 3e-10);
  checks.check("all outcome derivatives", loading, 3e-10);
  checks.check("linear representation recovers effect", value - r.value, 2e-14);
  for (auto& u : p) {
    u.weight *= 13.2;
    u.covariates[0] = 100 + 3 * u.covariates[0];
    u.covariates[1] *= -.01;
    for (std::size_t j = 0; j < u.outcome.size(); ++j)
      u.outcome[j] += u.cluster + .7 * j;
  }
  auto shifted = group_time(p, 3, 5, {method});
  checks.check("unit and time offsets, common weight scaling and covariate recoding", shifted.effect.value - r.value,
               7e-14);
  checks.check("recoded log-weight derivatives", error(shifted.effect.score, r.score), 3e-14);
}

void robustness(Suite& checks) {
  // Across strata x=0,1,2 there are 1,2,4 adopters and two controls each.
  // The true odds are proportional to exp(log(2)*x), but the untreated
  // change is nonlinear. The effect varies by x too.
  Panel p;
  for (int x = 0; x < 3; ++x)
    for (int i = -2; i < (1 << x); ++i) {
      Unit u;
      u.cluster = static_cast<Cluster>(p.size());
      if (i >= 0) u.first = 1;
      u.outcome = {double(i), double(i + x * x + (i >= 0 ? 1 + x : 0))};
      u.covariates = {double(x)};
      p.push_back(u);
    }
  auto estimate = [&](Method m) { return group_time(p, 1, 1, {m}).effect.value; };
  double target = 17. / 7;
  checks.check("correct odds despite nonlinear outcome", estimate(Method::odds) - target, 1e-13);
  checks.check("DR with correct odds alone", estimate(Method::doubly_robust) - target, 1e-13);
  checks.require("misspecified regression has bias", std::abs(estimate(Method::regression) - target) > .04);
  auto balanced = group_time(p, 1, 1);
  checks.check("propensity covariate balance", balanced.support.imbalance_after[0], 2e-14);
  checks.require("initial imbalance visible", balanced.support.imbalance_before[0] > .4);
  // Change the stratum frequencies to violate the linear log-odds model.
  for (auto& u : p) {
    double x = u.covariates[0];
    u.outcome[1] += 3 * x - x * x;
    if (u.first && x == 1) u.weight = 5;
  }
  target = (1 + 20 + 12) / 15.;
  checks.check("regression with nonlinear log-odds", estimate(Method::regression) - target, 2e-14);
  checks.check("DR with correct change model alone", estimate(Method::doubly_robust) - target, 2e-14);
  checks.require("odds model alone has bias", std::abs(estimate(Method::odds) - target) > .03);
  for (auto& u : p)
    u.covariates.clear();
  for (auto m : methods)
    checks.check("intercept-only collapses to unadjusted", estimate(m) - estimate(Method::unadjusted), 2e-14);
}
} // namespace

int main() {
  Suite checks;
  constexpr std::array truth{.0725311480037866, .08053797130046927, .07146542089057586, .08065372758519718};
  for (std::size_t i = 0; i < methods.size(); ++i)
    perturbations(checks, methods[i], truth[i]);
  robustness(checks);
  auto p = fixture();
  checks.require("invalid threshold rejected",
                 rejects([&] { group_time(p, 3, 5, {Method::odds, Controls::never, 0, .5}); }));
  checks.require("inadequate overlap rejected",
                 rejects<std::domain_error>([&] { group_time(p, 3, 5, {Method::odds, Controls::never, 0, .45}); }));
  checks.require("nonexistent cohort rejected", rejects<std::domain_error>([&] { group_time(p, 4, 4); }));
  checks.require("normalized reference excluded", rejects([&] { group_time(p, 3, 2); }));
  checks.require("anticipation needs a clean baseline",
                 rejects([&] { group_time(p, 5, 4, {Method::regression, Controls::never, 3}); }));
  checks.require("period range checked", rejects([&] { group_time(p, 3, -1); }));
  for (auto action :
       std::array<void (*)(Unit&), 6>{[](Unit& u) { u.weight = 0; }, [](Unit& u) { u.first = 0; },
                                      [](Unit& u) { u.outcome.pop_back(); }, [](Unit& u) { u.covariates.pop_back(); },
                                      [](Unit& u) { u.outcome[0] = NAN; }, [](Unit& u) { u.donor_stop = -1; }}) {
    auto bad = p;
    action(bad.front());
    checks.require("invalid row rejected", rejects([&] { group_time(bad, 3, 5); }));
  }
  for (auto& u : p)
    u.covariates = {u.first ? 1. : 0.};
  checks.require("complete separation rejected", rejects<std::exception>([&] { group_time(p, 3, 5, {Method::odds}); }));
  checks.require("rank-deficient comparison model rejected",
                 rejects<std::exception>([&] { group_time(p, 3, 5, {Method::regression}); }));
  for (auto& u : p)
    u.donor_stop = 1;
  checks.require("no comparison after contamination", rejects<std::domain_error>([&] { group_time(p, 3, 5); }));
  return checks.done();
}
