#include "fixture.hpp"
#include <economics/adoption/inference.hpp>

int main() {
  Suite checks;
  auto p = fixture();
  Window w{-3, 1};
  auto study = event_study(p, w);
  auto bands = simultaneous(study);
  constexpr std::array cov{.0013467348250579, .0008977240739059, .0010162974987587, .0009805112252741,
                           .0008977240739059, .0013504232865411, .0008908293222247, .0010444422671014,
                           .0010162974987587, .0008908293222247, .0013113968809435, .0010244906745735,
                           .0009805112252741, .0010444422671014, .0010244906745735, .0013626848908914};
  constexpr std::array jk{.0385503133338608, .0381727516824277, .037517963274103, .040147238172353};
  checks.check("SciPy full cluster derivative covariance", error(bands.covariance.a, cov), 5e-11);
  checks.require("active cluster counts",
                 bands.labels.size() == 24 && bands.min_control_clusters == 8 && bands.min_treated_clusters == 4);
  checks.require("calendar in event order", bands.times == std::vector<int>{-3, -2, 0, 1});
  checks.require("joint pretest and magnitude", bands.pre_pvalue && *bands.pre_pvalue > 0 && *bands.pre_pvalue <= 1 &&
                                                    bands.pre_upper_bound && *bands.pre_upper_bound > 0);
  double maxpre = 0;
  for (std::size_t j = 0; j < 4; ++j) {
    auto effect = study.events[j].effect.value;
    auto se = std::sqrt(cov[4 * j + j]);
    checks.check("cluster SE", bands.se[j] - se, 6e-10);
    checks.check("pointwise Gaussian interval", bands.pointwise[j].lower - (effect - 1.959963984540054 * se), 2e-9);
    checks.check("upper simultaneous interval", bands.simultaneous[j].upper - (effect + bands.critical * se), 2e-9);
    checks.require("cluster score concentration", bands.effective_clusters[j] >= 1 && bands.effective_clusters[j] <= 24);
    if (j < 2) maxpre = std::max(maxpre, std::abs(effect) + bands.critical * se);
  }
  checks.check("largest compatible absolute pretrend", *bands.pre_upper_bound - maxpre, 2e-9);
  auto refit = omit_clusters(p, w);
  checks.require("all deletion fits present", refit.deleted.size() == 24 && refit.jackknife_se.has_value());
  if (refit.jackknife_se) checks.check("independent leave-cluster-out SE", error(*refit.jackknife_se, jk), 2e-12);
  std::array c{-.1, -.2, .7, .6};
  auto v = contrast_interval(bands, c);
  double variance = 0;
  for (std::size_t j = 0; j < 4; ++j)
    for (std::size_t k = 0; k < 4; ++k)
      variance += c[j] * c[k] * cov[4 * j + k];
  checks.check("contrast accounting for cross-date dependence", v.se - std::sqrt(variance), 2e-9);
  checks.check("same contrast estimate", v.estimate - contrast(study, c).value, 2e-16);
  auto repeated = simultaneous(study);
  checks.require("same seed repeats multiplier distribution",
                 bands.critical == repeated.critical && bands.pre_pvalue == repeated.pre_pvalue);
  auto wild = simultaneous(study, {.95, 9999, 112, Multiplier::rademacher});
  checks.require("distinct Rademacher reference",
                 wild.critical != bands.critical && wild.critical > 1.5 && wild.critical < 3);
  checks.check("multiplier choice leaves covariance unchanged", error(wild.covariance.a, bands.covariance.a), 0);
  auto one = simultaneous(event_study(p, {0, 0}), {.95, 39999});
  checks.check("one-coordinate Gaussian max approaches normal critical value", one.critical - 1.95996398454, .04);
  checks.require("no pretest without leads", !one.pre_pvalue && !one.pre_upper_bound);
  std::reverse(p.begin(), p.end());
  auto permuted = simultaneous(event_study(p, w));
  checks.check("ordered labels make bands row-permutation invariant", permuted.critical - bands.critical, 1e-12);
  checks.check("permuted covariance", error(permuted.covariance.a, bands.covariance.a), 1e-15);

  // Repeated units in a common cluster are equivalent to splitting a record's weight.
  Panel split;
  for (auto u : p) {
    u.weight *= .5;
    split.push_back(u);
    split.push_back(u);
  }
  auto same = simultaneous(event_study(split, w));
  checks.check("replicating within a cluster leaves covariance unchanged", error(same.covariance.a, bands.covariance.a),
               1e-14);
  auto independent = p;
  for (std::size_t i = 0; i < independent.size(); ++i)
    independent[i].cluster = static_cast<Cluster>(i);
  auto single = simultaneous(event_study(independent, w));
  checks.require("new assignment clusters change inference", error(single.covariance.a, bands.covariance.a) > 1e-6);
  checks.require("higher cluster floor honored",
                 rejects<std::domain_error>([&] { simultaneous(study, {.95, 500, 17, Multiplier::gaussian, 5}); }));
  for (auto& u : p)
    if (u.first == 3) u.cluster = 999;
  auto sparse = event_study(p, w);
  checks.require("one treated cluster blocks inference", rejects<std::domain_error>([&] { simultaneous(sparse); }));
  auto audit = omit_clusters(p, w);
  checks.require("changed support blocks jackknife", !audit.jackknife_se && audit.deleted.back().cluster == 999 &&
                                                         audit.deleted.back().estimates.empty() &&
                                                         !audit.deleted.back().failure.empty());
  checks.require("bad confidence level", rejects([&] { simultaneous(study, {1}); }));
  checks.require("not enough draws", rejects([&] { simultaneous(study, {.99, 12}); }));
  checks.require("contrast length", rejects([&] { contrast_interval(bands, Series{1}); }));
  auto constant = fixture();
  for (auto& u : constant)
    std::fill(u.outcome.begin(), u.outcome.end(), 0.);
  auto flat = event_study(constant, w, {Method::unadjusted});
  checks.require("zero variance cannot be studentized", rejects<std::domain_error>([&] { simultaneous(flat); }));
  return checks.done();
}
