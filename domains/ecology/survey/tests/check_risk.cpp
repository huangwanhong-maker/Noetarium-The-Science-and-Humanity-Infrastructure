#include "common.hpp"
#include <array>

namespace {
void enumerate(Suite& s) {
  // Enumerate plot choices and every combination of shared visit
  // status and independent taxon detections. No subset recurrence.
  Frame f{{{{.1, .2, .3}, .7}, {{.6, .4, .5}, .5}, {{0, 1, 0}, .3}}, {{{.3, .4, .9}, .8}, {{.7, .2, .1}, .6}}};
  std::vector<Feature> features{{{0, 1}, 3}, {{1, 2}, 1.5}, {{2}, 2}};
  Plan plan{{1, 2}, {1}};
  auto result = assess(f, features, plan);
  auto law = recovery(f, features, plan);
  double missing[8]{}, counts[4]{}, prob[3]{}, joint[3][3]{};
  double mean = 0, second = 0, conditional = 0;
  for (const auto& a : f[0])
    for (const auto& b : f[1]) {
      const std::array plots{a, a, b};
      double fixed = 0;
      const auto visit = [&](auto& self, int i, int seen, double weight) -> void {
        if (i < 3) {
          const auto& p = plots[i];
          self(self, i + 1, seen, weight * (1 - p.availability));
          for (int bits = 0; bits < 8; ++bits) {
            double x = p.availability;
            for (int j = 0; j < 3; ++j)
              x *= bits & (1 << j) ? p.detection[j] : 1 - p.detection[j];
            self(self, i + 1, seen | bits, x * weight);
          }
          return;
        }
        bool present[3]{bool(seen & 3), bool(seen & 6), bool(seen & 4)};
        int mask = 0;
        double score = 0;
        for (int j = 0; j < 3; ++j)
          if (present[j]) {
            mask |= 1 << j;
            score += features[j].weight;
            prob[j] += weight / 6;
            for (int k = 0; k < 3; ++k)
              if (present[k]) joint[j][k] += weight / 6;
          }
        missing[7 - mask] += weight / 6;
        counts[std::popcount(unsigned(mask))] += weight / 6;
        fixed += weight * score;
        second += weight * score * score / 6;
      };
      visit(visit, 0, 0, 1);
      mean += fixed / 6;
      conditional += fixed * fixed / 6;
    }
  close(s, "weighted richness", result.mean, mean);
  close(s, "site variance", result.site_variance, conditional - mean * mean);
  close(s, "observation variance", result.observation_variance, second - conditional);
  close(s, "total variance", result.variance(), second - mean * mean);
  for (int j = 0; j < 3; ++j) {
    close(s, "marginals", result.probability[j], prob[j]);
    for (int k = 0; k < 3; ++k)
      close(s, "covariance", result.covariance[j][k], joint[j][k] - prob[j] * prob[k]);
  }
  for (int j = 0; j < 8; ++j)
    close(s, "missing pattern", law.missing_mask[j], missing[j]);
  for (int j = 0; j < 4; ++j)
    close(s, "count distribution", law.detected_count[j], counts[j]);
}
void limits(Suite& s) {
  const Frame f{{{{1, 0}}, {{0, 1}}}};
  close(s, "structural zero", recovery(f, species(2), {{1}}).all(), 0., 0.);
  close(s, "joint census", recovery(f, species(2), {{2}}).all(), 1.);
  close(s, "empty sample", recovery(f, species(2), {{0}}).missing_mask[3], 1.);
  close(s, "duplicate groups", recovery(f, {{{0}}, {{0}}}, {{1}}).all(), .5);
  close(s, "tiny product", recovery({{{{1e-12, 1e-12}}}}, species(2), {{1}}).all(), 1e-24, 1e-34);
  close(s, "many repeats", recovery({{{{.01}}}}, species(1), {{1, 1000}}).all(), 1 - std::pow(.99, 1000));
  rejects<std::length_error>(s, "mask cap", [] { recovery({{{std::vector<double>(9, .1)}}}, species(9), {{1}}); });
}
} // namespace
int main() {
  Suite s;
  enumerate(s);
  limits(s);
  return s.done();
}
