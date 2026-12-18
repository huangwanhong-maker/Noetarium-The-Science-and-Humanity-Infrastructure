#include "common.hpp"
namespace {
void frame(Suite& s) {
  Frame together{{{{1, 1}}, {{0, 0}}}};
  Frame separate{{{{1, 0}}, {{0, 1}}}};
  auto labels = species(2);
  const auto a = assess(together, labels, {{1}});
  const auto b = assess(separate, labels, {{1}});
  close(s, "incidence richness", a.mean, 1.);
  close(s, "identical incidence margins", a.mean, b.mean);
  close(s, "co-occurrence matters", a.site_variance, 1.);
  close(s, "negative association removes variance", b.variance(), 0.);
  close(s, "positive covariance", a.covariance[1][0], .25);
  close(s, "negative covariance", b.covariance[0][1], -.25);
  close(s, "no observation error", b.observation_variance, 0.);
  close(s, "no plot selected", assess(together, labels, {{0}}).mean, 0.);
  close(s, "complete census", assess(together, labels, {{2}}).mean, 2.);
  const auto inside = assess(separate, {{{0}, 2}, {{1}, 3}}, {{1}});
  close(s, "weighted average", inside.mean, 2.5);
  close(s, "weighted spread", inside.variance(), .25);
  Frame large{Stratum(200, Plot{{0.}})};
  for (int i = 0; i < 20; ++i)
    large[0][i].detection[0] = 1;
  double miss = 1;
  for (int j = 0; j < 60; ++j)
    miss *= (180. - j) / (200. - j);
  close(s, "hypergeometric limit", assess(large, species(1), {{60}}).mean, 1 - miss);
}
void observation(Suite& s) {
  Frame common{{{{1, 1}, .5}}};
  const auto z = assess(common, species(2), {{1}});
  close(s, "one availability draw per visit", z.observation_variance, 1.);
  close(s, "shared outage", z.covariance[0][1], .25);
  close(s, "fixed sites", z.site_variance, 0.);
  close(s, "recover on repeat", assess(common, species(2), {{1, 2}}).mean, 1.5);
  Frame varying{{{{0.}}, {{1.}, .5}}};
  auto x = assess(varying, species(1), {{1}});
  close(s, "probability .25", x.probability.at(0), .25);
  close(s, "total variance", x.variance(), .25 * .75);
  close(s, "observation variance", x.observation_variance, .125);
  close(s, "site variance", x.site_variance, .0625);
  close(s, "unavailable", assess({{{{.8}, 0}}}, species(1), {{1, 10}}).mean, 0);
  close(s, "tiny detections", assess({{{{1e-20}}}}, species(1), {{1, 1000}}).mean, 1e-17, 1e-30);
  const auto multi = assess({{{{.5}}}, {{{.75}}}}, species(1), {{1, 2}, {1}});
  close(s, "different strata", multi.mean, 1 - .25 * .25);
  close(s, "unselected stratum", assess({{{{1}}}, {{{.75}}}}, species(1), {{0}, {1}}).mean, .75);
}
void errors(Suite& s) {
  const Frame f{{{{1}}}};
  const auto test = [&](Frame a) { assess(a, species(1), {{1}}); };
  rejects(s, "empty frame", [&] { test({}); });
  rejects(s, "empty stratum", [&] { test({{}}); });
  rejects(s, "ragged frame", [&] { test({{{{.5}}, {{1., 0.}}}}); });
  rejects(s, "negative p", [&] { test({{{{-.3}}}}); });
  rejects(s, "unbounded p", [&] { test({{{{1.1}}}}); });
  rejects(s, "availability", [&] { test({{{{1}, NAN}}}); });
  rejects(s, "missing feature", [&] { assess(f, {}, {{1}}); });
  rejects(s, "empty group", [&] { assess(f, {{{}}}, {{1}}); });
  rejects(s, "bad label", [&] { assess(f, {{{1}}}, {{1}}); });
  rejects(s, "duplicate label", [&] { assess(f, {{{0, 0}}}, {{1}}); });
  rejects(s, "invalid weight", [&] { assess(f, {{{0}, 0}}, {{1}}); });
  rejects(s, "no efforts", [&] { assess(f, species(1), {}); });
  rejects(s, "excess plots", [&] { assess(f, species(1), {{2}}); });
  rejects(s, "no visits", [&] { assess(f, species(1), {{0, 0}}); });
  rejects<std::overflow_error>(s, "sum overflow", [&] { assess(f, {{{0}, 1e308}, {{0}, 1e308}}, {{1}}); });
}
} // namespace
int main() {
  Suite s;
  frame(s);
  observation(s);
  errors(s);
  return s.done();
}
