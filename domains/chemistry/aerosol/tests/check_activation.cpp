#include <chemistry/aerosol/activation.hpp>
#include "test.hpp"

using namespace chemistry::aerosol;

int main() {
  Suite s;
  Mode m{500, 120, 1.7, .4};
  auto all = lognormal_above(m, 0);
  auto median = lognormal_above(m, 120);
  s.check("number median", median.number_cm3 - 250, 1e-12);
  s.require("upper number half holds most dry volume", median.volume_fraction > .9 * all.volume_fraction);
  double sigma = std::log(m.geometric_sd);
  double median3 = m.median_nm * std::exp(3 * sigma * sigma);
  s.check("volume median shift", lognormal_above(m, median3).volume_fraction / all.volume_fraction - .5, 2e-15);
  Mode mono{1000, 100, 1, .6};
  s.check("point mass at inclusive threshold", lognormal_above(mono, 100).number_cm3 - 1000, 0);
  s.check("monodisperse dry volume", lognormal_above(mono, 0).volume_fraction - std::numbers::pi / 6 * 1e-12, 1e-26);
  s.check("point mass below threshold", lognormal_above(mono, 101).number_cm3, 0);
  double threshold = critical_point(100, .6).supersaturation;
  s.check("activation at the point threshold", activated(std::array{mono}, threshold).number_cm3 - 1000, 0);
  s.check("one ulp below point threshold", activated(std::array{mono}, std::nextafter(threshold, 0.)).number_cm3, 0);
  // Independently integrate both moments on a fine grid in log D.
  constexpr double step = 1e-4;
  double ss = .003;
  double cutoff = critical_dry_nm(ss, m.kappa), n = 0, v = 0;
  for (double z = std::log(cutoff / m.median_nm) / sigma + step / 2; z < 11; z += step) {
    double d = m.median_nm * std::exp(z * sigma);
    double dn = m.number_cm3 * std::exp(-z * z / 2) / std::sqrt(2 * std::numbers::pi) * step;
    n += dn;
    v += dn * std::numbers::pi / 6 * d * d * d * 1e-21;
  }
  auto active = activated(std::array{m, mono}, ss);
  s.check("two external modes, integrated count", relative(active.number_cm3, n + 1000), 1e-9);
  s.check("two external modes, integrated volume", relative(active.volume_fraction, v + std::numbers::pi / 6 * 1e-12),
          1e-9);

  auto log = Spectrum::from_dndlog10({10, 100, 10000}, std::array{50., 20.});
  s.check("unequal log10 bin integration", log.total_cm3() - 90, 2e-14);
  s.check("partial logarithmic bin", log.above_cm3(1000) - 20, 1e-13);
  s.check("closed lower edge", log.above_cm3(10) - 90, 2e-14);
  s.check("empty tail above final edge", log.above_cm3(10000), 0);
  Spectrum spectrum({30, 60, 120, 240}, std::array{12., 0., 30.});
  auto interval = compatible_kappa(spectrum, .002, 30, 30).value();
  s.check("empty bin lower kappa", interval.lower - activation_kappa(120, .002).value(), 1e-12);
  s.check("empty bin upper kappa", interval.upper - activation_kappa(60, .002).value(), 1e-12);
  auto wider = compatible_kappa(spectrum, .002, 29, 31).value();
  s.require("count uncertainty expands interval", wider.lower < interval.lower && wider.upper > interval.upper);
  auto lower = compatible_kappa(spectrum, .002, 0, 0).value();
  s.require("unactivated spectrum interval", lower.lower == 0 && lower.upper > 0);
  auto upper = compatible_kappa(spectrum, .01, 42, 42).value();
  s.require("fully activated spectrum interval", upper.lower > 0 && upper.upper == max_kappa);
  auto scalar = compatible_kappa(spectrum, .002, 20, 20).value();
  s.check("count without plateau identifies kappa", scalar.upper - scalar.lower, 1e-12);
  s.check("count inversion", spectrum.activated_cm3(.002, scalar.lower) - 20, 1e-12);
  s.require("excess observations incompatible with count", !compatible_kappa(spectrum, .002, 43, 48));
  s.require("wettable insoluble lower bound", !compatible_kappa(spectrum, .2, 0, 1));

  ExternalMix mix{.1, .8, .7};
  std::array<double, 6> grid{0., .1, .3, .4, .8, 1.3};
  std::vector<Observation> train;
  Spectrum broad({20, 40, 90, 110, 125, 260}, std::array{120., 180., 220., 80., 20.});
  for (double level : {.001, .0015, .002, .003, .004, .006, .009}) {
    Water water{293 + 1000 * level, 997., .072};
    train.push_back({broad, level, mix.predict_cm3(broad, level, water), water, 1 / level});
  }
  auto fit = fit_mixing(train, grid);
  s.require("recover both kappa classes", fit.external.lower_kappa == .1 && fit.external.upper_kappa == .8);
  s.check("continuous mixture share", fit.external.upper_share - .7, 2e-14);
  s.check("exact two-class residual", fit.external_rmse_cm3, 1e-12);
  s.require("single kappa misses synthetic mixing state", fit.single_rmse_cm3 > 1.);
  // Identical predictor contrasts produce the weighted mean fraction.
  std::array<double, 2> pair{.1, .8};
  auto measured = [&](double fraction) { return ExternalMix{.1, .8, fraction}.predict_cm3(broad, .002); };
  std::vector<Observation> two{{broad, .002, measured(.1), {}, 1}, {broad, .002, measured(.7), {}, 3}};
  auto weighted = fit_mixing(two, pair);
  s.check("weighted fraction", weighted.external.upper_share - .55, 1e-14);
  for (auto& o : two)
    o.observed_cm3 = 1000;
  auto high = fit_mixing(two, pair);
  s.require("above-range counts give single endpoint", high.external.upper_kappa == .8 && high.external.lower_kappa == .8);
  auto flat = fit_mixing(std::array{Observation{spectrum, 1., 42.}}, pair);
  s.require("indistinguishable spectra keep first single",
            flat.external.lower_kappa == .1 && flat.external.upper_kappa == .1);
  s.require("reject reversed bounds", rejects([&] { compatible_kappa(spectrum, .002, 10, 0); }));
  s.require("reject unordered edges", rejects([] { Spectrum({12, 12, 20}, std::array{1., 2.}); }));
  s.require("reject nonpositive lower edge", rejects([] { Spectrum({0, 100}, std::array{1.}); }));
  s.require("reject missing edges", rejects([] { Spectrum({1, 2}, std::array{3., 4.}); }));
  s.require("reject negative counts", rejects([] { Spectrum({1, 2}, std::array{-1.}); }));
  s.require("reject invalid width", rejects([] { lognormal_above({30, 40, .8, .3}, 10); }));
  s.require("reject nonfinite supersaturation", rejects([&] { activated(std::array{m}, nan_input); }));
  s.require("reject reversed endmembers", rejects([&] { ExternalMix{2, 1, .5}.predict_cm3(spectrum, .002); }));
  s.require("reject empty calibration", rejects([&] { fit_mixing({}, grid); }));
  s.require("reject nonpositive weight", rejects([&] {
              two[0].weight = 0;
              fit_mixing(two, grid);
            }));
  s.require("reject duplicate kappa", rejects([&] { fit_mixing(train, std::array{.1, .1}); }));
  return s.done();
}
