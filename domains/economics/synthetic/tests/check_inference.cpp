#include "common.hpp"
#include <economics/synthetic/inference.hpp>

namespace {
void deletion(Suite& s) {
  auto p = sample();
  const std::array<Cluster, 7> labels{1, 1, 2, 3, 4, 5, 6};
  for (auto mode : {JackknifeWeights::fixed, JackknifeWeights::refit}) {
    const auto j = jackknife(p, labels, mode);
    const bool fixed = mode == JackknifeWeights::fixed;
    s.check("SciPy cluster SE", j.se - (fixed ? 1.5910106652088822 : 1.9298190744270265), 2e-6);
    s.require("clusters kept together", j.deleted == std::vector<Cluster>({1, 2, 3, 4, 5, 6}));
    s.check("period covariance", j.covariance(0, 2) - (fixed ? .877758041279 : 2.03574678003), 2e-5);
    s.check("period variance", j.covariance(1, 1) - (fixed ? 8.396284203902 : 10.01945414377), 2e-5);
    s.check("mean variance from period covariance",
            std::accumulate(j.covariance.a.begin(), j.covariance.a.end(), 0.) / 9 - j.se * j.se, 1e-12);
    s.require("all replicates returned", j.estimates.size() == 6 && j.effects.size() == 6);
    for (std::size_t i = 0; i < j.effects.size(); ++i)
      s.check("replicate averaging", std::accumulate(j.effects[i].begin(), j.effects[i].end(), 0.) / 3 - j.estimates[i],
              1e-12);
  }
  s.require("unit clusters", jackknife(p).deleted.size() == 7);
  s.require("bad labels", rejected([&] { jackknife(p, std::array<Cluster, 2>{0, 1}); }));
  s.require("no donor cluster left", rejected([&] { jackknife(p, std::array<Cluster, 7>{1, 1, 1, 1, 1, 2, 3}); }));
  s.require("no treated cluster left", rejected([&] { jackknife(p, std::array<Cluster, 7>{1, 2, 3, 4, 5, 6, 6}); }));
  s.require("single representative", rejected([&] { jackknife(p, std::array<Cluster, 7>{1, 1, 1, 1, 1, 1, 1}); }));
  Panel vertex{{{1, 1, 1}, {1, 3, 1}}, {{1, 4, 1}, {1, 4, 1}}, 2};
  s.require("deleted all positive donor mass", rejected([&] { jackknife(vertex, {}, JackknifeWeights::fixed, {0, 1}); }));
  s.require("refit when vertex deleted", jackknife(vertex, {}, JackknifeWeights::refit, {0, 1}).deleted.size() == 4);
  p.treated.resize(1);
  s.require("single treated unit", rejected([&] { jackknife(p); }));
}
void randomization(Suite& s) {
  const auto p = sample();
  auto control = assignments(p);
  s.require("ten donor-only assignments", control.estimates.size() == 10 && !control.p_value.has_value());
  s.check("placebo center", control.mean + .9702539922182648, 1e-5);
  s.check("placebo spread", control.sd - 3.163230765740066, 1e-5);
  const auto full = assignments(p, Assignments::complete_randomization);
  s.require("complete design", full.estimates.size() == 21);
  s.check("includes observed assignment", full.estimates.back() - full.observed, 0);
  s.check("assignment center", full.mean + .5362755714000789, 1e-5);
  s.check("assignment spread", full.sd - 2.5637562028336385, 1e-5);
  s.check("exact sharp-null rank", full.p_value.value() - 6. / 21, 1e-14);
  auto shifted = p;
  shifted.treated[0][6] += 30;
  s.check("no treated leakage into donor placebos", worst(assignments(shifted).estimates, control.estimates), 0);
  s.check("donor sensitivity",
          worst(omit_donors(p), {3.037435983664, 3.494984346388, 4.756381475792, 3.628273152502, 2.640823984261}), 1e-5);
  Panel tie{Rows(5, Series(5, 1)), Rows(2, Series(5, 1)), 3};
  const auto null = assignments(tie, Assignments::complete_randomization);
  s.check("ties included", null.p_value.value() - 1, 0);
  s.check("null spread", null.sd, 0);
  s.require("insufficient exact budget", rejected([&] { assignments(p, Assignments::controls_only, {}, 9); }));
  s.require("budget equality", assignments(p, Assignments::controls_only, {}, 10).estimates.size() == 10);
  tie.controls.resize(2);
  s.require("no pseudo-donor", rejected([&] { assignments(tie); }));
  tie.controls.resize(1);
  s.require("no deletion pool", rejected([&] { omit_donors(tie); }));
}
} // namespace
int main() {
  Suite s;
  deletion(s);
  randomization(s);
  return s.done();
}
