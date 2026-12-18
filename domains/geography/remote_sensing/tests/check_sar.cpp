#include <geography/remote_sensing/remote_sensing.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace geography::remote_sensing::sar;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

// Opt-in paired scene comparison. Each record is a pair of VV powers and masks.
int scene() {
  std::vector<double> first, second;
  for (;;) {
    std::cin >> std::ws;
    if (std::cin.eof()) break;
    double x, y;
    unsigned q, r;
    if (!(std::cin >> x >> q >> y >> r) || q > 2 || r > 2) return 2;
    first.push_back(africa_rtc(x, q));
    second.push_back(africa_rtc(y, r));
  }
  if (first.size() != 512 * 512) return 2;
  std::array<std::vector<DarkeningBlock>, 3> results;
  for (std::size_t k = 0; k < results.size(); ++k) {
    const double looks = double(8 << k);
    results[k] = screen_darkening(first, second, 512, 4, IntensityTest(looks, looks), {-14, -17, 6},
                                  Correction::benjamini_yekutieli);
  }
  std::cout << std::setprecision(17);
  for (std::size_t i = 0; i < results[0].size(); ++i) {
    const auto& cell = results[0][i];
    std::cout << cell.before.valid << ' ' << cell.after.valid << ' '
              << (cell.evidence ? decibels(cell.before.mean) : missing) << ' '
              << (cell.evidence ? decibels(cell.after.mean) : missing);
    for (const auto& run : results)
      std::cout << ' ' << (run[i].evidence ? run[i].evidence->p_joint : missing) << ' ' << run[i].adjusted;
    std::cout << '\n';
  }
  return 0;
}

void basic(Suite& s) {
  s.check("power decibels", decibels(.01) + 20, 1e-14);
  s.check("linear power", linear_power(-10) - .1, 1e-15);
  s.require("do not clip bright targets", africa_rtc(1.7, 1) == 1.7);
  s.require("shadow", std::isnan(africa_rtc(1., 2)));
  s.require("fill", std::isnan(africa_rtc(1., 0)));
  s.require("invalid power", std::isnan(africa_rtc(0., 1)) && std::isnan(africa_rtc(missing, 1)));
  s.require("unknown mask", rejects([] { africa_rtc(1., 3); }));
  s.require("negative power", rejects([] { decibels(-1); }));
  s.require("nonfinite decibels", rejects([] { linear_power(missing); }));
}

void power_filter(Suite& s) {
  const std::array y{1., 1., 2., 1., 10., missing, 3., 1., 2.};
  const auto summary = statistics(y);
  s.require("support despite gap", summary.valid == 8 && summary.total == 9);
  s.check("arithmetic power mean", summary.mean - 2.625, 1e-14);
  s.check("sample power variance", summary.variance - 9.410714285714286, 1e-14);
  s.check("moment ENL", summary.equivalent_looks - 2.625 * 2.625 / 9.410714285714286, 1e-14);
  s.require("no samples", std::isnan(statistics({}).mean));
  s.require("one sample", std::isnan(statistics(std::array{1.}).variance));
  s.require("constant is not an ENL measurement", std::isnan(statistics(std::array{1., 1.}).equivalent_looks));
  s.require("bad sample", rejects([] { statistics(std::array{0., 1.}); }));
  s.require("infinite sample", rejects([] { statistics(std::array{std::numeric_limits<double>::infinity()}); }));
  const auto result = kuan(y, 3, 1, 4);
  s.require("clipped corner support", result[0].neighborhood.valid == 4 && result[8].neighborhood.valid == 3);
  s.check("upper corner filter", result[0].value - 1.684722222222222, 1e-13);
  s.check("center filter", result[4].value - 7.444989326375712, 1e-13);
  s.check("lower corner filter", result[8].value - 2.826788432267884, 1e-13);
  s.check("Kuan gain", result[4].gain - .6535578747628084, 1e-14);
  s.require("missing center", std::isnan(result[5].value));
  s.require("minimum support", std::isnan(kuan(y, 3, 1, 4, 4)[8].value));
  const auto constant = kuan(std::array{1., 1., 1., 1.}, 2, 1, 2);
  s.require("constant fixed point", constant[0].gain == 0 && constant[0].value == 1);
  const auto smooth = kuan(std::array{1., .9, 1.1}, 3, 1, 2);
  s.check("low texture uses mean", smooth[1].value - 1, 1e-14);
  auto scaled = y;
  for (auto& x : scaled)
    x *= 1e-5;
  s.check("power-scale equivariance", kuan(scaled, 3, 1, 4)[4].value * 1e5 - result[4].value, 1e-13);
  s.require("no columns", rejects([&] { kuan(y, 0, 1, 4); }));
  s.require("invalid dimensions", rejects([&] { kuan(y, 4, 1, 4); }));
  s.require("no radius", rejects([&] { kuan(y, 3, 0, 4); }));
  s.require("invalid support", rejects([&] { kuan(y, 3, 1, 4, 1); }));
}

void intensity(Suite& s) {
  const IntensityTest test(4.4, 7);
  const auto change = test.compare(.12, .012);
  s.check("change dB", change.delta_db + 10, 1e-13);
  s.check("fractional look left tail", change.p_decrease - .00010903579535647583, 1e-15);
  s.check("right tail", change.p_increase - .9998909642046435, 1e-13);
  s.check("two sided", change.p_two_sided - 2 * change.p_decrease, 1e-15);
  s.check("unequal look interval low", change.lower_db + 15.86178391531432, 1e-12);
  s.check("unequal look interval high", change.upper_db + 4.917018111364232, 1e-12);
  const auto reversed = IntensityTest(7, 4.4).compare(.012, .12);
  s.check("swap tail", reversed.p_increase - change.p_decrease, 1e-14);
  s.check("swap bound", reversed.upper_db + change.lower_db, 1e-13);
  s.check("common calibration", test.compare(3., .3).p_decrease - change.p_decrease, 1e-14);
  const auto single = IntensityTest(1, 1).compare(.12, .012);
  s.check("single look closed form", single.p_decrease - 1. / 11, 1e-14);
  s.check("single look quantile", single.lower_db + 10 + 10 * std::log10(39.), 1e-13);
  const auto tiny = IntensityTest(200, 100).compare(.12, .012);
  s.check("small gamma-ratio probability", tiny.p_decrease / 1.1199140875399744e-55 - 1, 1e-11);
  const auto steady = IntensityTest(12, 12).compare(.1, .1);
  s.check("steady two sided", steady.p_two_sided - 1, 1e-12);
  s.require("extreme ratio has finite dB representation", std::isfinite(test.compare(1e-290, 1e290).delta_db));
  const auto dark = test.darkening(.12, .012, {-14, -17, 6});
  s.check("bright baseline tail", dark.p_bright_before - .001471218411511319, 1e-14);
  s.check("dark second tail", dark.p_dark_after - .13367853474253938, 1e-13);
  s.check("minimum drop tail", dark.p_drop - .06010630298911392, 1e-13);
  s.check("intersection-union maximum", dark.p_joint - dark.p_dark_after, 1e-15);
  s.require("unchanged water is excluded", test.darkening(.004, .004, {-14, -17, 6}).p_joint > .99);
  s.require("bright despite large drop", test.darkening(10, .1, {-14, -17, 6}).p_joint > .99);
  s.require("invalid equivalent looks", rejects([] { IntensityTest(0, 1); }));
  s.require("nonfinite looks", rejects([] { IntensityTest(2, missing); }));
  s.require("invalid confidence", rejects([] { IntensityTest(2, 4, 1); }));
  s.require("invalid observation", rejects([&] { test.compare(0, .1); }));
  s.require("invalid thresholds", rejects([&] { test.darkening(1, 2, {-18, -14, 6}); }));
  s.require("invalid drop", rejects([&] { test.darkening(1, 2, {-14, -18, 0}); }));
  const std::array raw{.025, missing, .01, .025, .8, .004};
  const auto h = adjust(raw), bh = adjust(raw, Correction::benjamini_hochberg),
             by = adjust(raw, Correction::benjamini_yekutieli);
  const std::array expected_h{.1, missing, .05, .1, 1., .024};
  const std::array expected_bh{.0375, missing, .03, .0375, .96, .024};
  const std::array expected_by{.091875, missing, .0735, .091875, 1., .0588};
  for (std::size_t i = 0; i < raw.size(); ++i) {
    if (std::isnan(raw[i]))
      s.require("retain missing tests", std::isnan(h[i]) && std::isnan(bh[i]) && std::isnan(by[i]));
    else {
      s.check("Holm with ties", h[i] - expected_h[i], 1e-14);
      s.check("BH with ties", bh[i] - expected_bh[i], 1e-14);
      s.check("BY with ties", by[i] - expected_by[i], 1e-14);
    }
  }
  s.require("missing family", std::isnan(adjust(std::array{missing})[0]));
  s.require("invalid probability", rejects([] { adjust(std::array{1.1}); }));
}

void blocks(Suite& s) {
  const std::array a{.1, .2, missing, .1, .05, .13, .2, .1};
  const std::array b{.01, .014, .1, missing, .012, .012, .3, .4};
  const IntensityTest test(4.4, 7);
  const DarkeningThresholds limits{-14, -17, 6};
  const auto result = screen_darkening(a, b, 4, 2, test, limits);
  s.require("two disjoint blocks", result.size() == 2 && result[0].paired == 4 && result[1].paired == 2);
  s.require("independent counts in partial block", result[1].before.valid == 3 && result[1].after.valid == 3);
  s.require("no inference on unmatched support",
            !result[1].change && !result[1].evidence && std::isnan(result[1].adjusted));
  s.check("complete block power mean", result[0].before.mean - .12, 1e-14);
  s.check("complete block ratio", result[0].change->delta_db + 10, 1e-13);
  s.check("complete block p-value", result[0].evidence->p_joint - .13367853474253938, 1e-13);
  s.check("planned family includes missing block", result[0].adjusted - .26735706948507876, 1e-13);
  s.require("incompatible grids", rejects([&] { screen_darkening(a, {}, 4, 2, test, limits); }));
  s.require("incomplete rows", rejects([&] { screen_darkening(a, b, 8, 2, test, limits); }));
  s.require("incomplete columns", rejects([&] { screen_darkening(a, b, 1, 2, test, limits); }));
  s.require("block dimensions", rejects([&] { screen_darkening(a, b, 4, 0, test, limits); }));
}

void coherent(Suite& s) {
  const std::array<Pair, 4> z{{{{1, 2}, {2, -.5}}, {{0, .5}, {-1, -1}}, {{-.4, 1}, {0, 1.8}}, {{0, -.7}, .4}}};
  const auto a = multilook(z);
  s.check("channel one power", a.first - 1.725, 1e-14);
  s.check("channel two power", a.second - 2.4125, 1e-14);
  s.check("complex cross", std::abs(a.cross - Complex(.575, 1.11)), 1e-14);
  const auto pol = polarimetry(a);
  s.check("dominant eigenvalue", pol.dominant_power - 3.365241057624386, 1e-14);
  s.check("minor eigenvalue", pol.minor_power - .772258942375613, 1e-14);
  s.check("span", pol.span - pol.dominant_power - pol.minor_power, 1e-14);
  s.check("degree of polarization", pol.degree - .6267026260419993, 1e-14);
  s.check("entropy", pol.entropy_bits - .6944078912053783, 1e-14);
  s.check("DpRVI", pol.dprvi - .4902705962350312, 1e-14);
  const auto unpolarized = polarimetry({2, 2, {}});
  s.require("fully depolarized", unpolarized.dprvi == 1 && unpolarized.entropy_bits == 1 && unpolarized.degree == 0);
  const auto pure = polarimetry({2, 0, {}});
  s.require("single channel", pure.dprvi == 0 && pure.entropy_bits == 0 && pure.degree == 1);
  const auto coupled = polarimetry({1, 1, {0, 1}});
  s.require("perfect coherence changes entropy at fixed powers", coupled.entropy_bits == 0);
  const auto ig = interferogram(a, 4);
  s.check("normalized coherence", ig.coherence - .6127919750255408, 1e-14);
  s.check("interferometric phase", ig.phase - 1.0928384245909295, 1e-14);
  s.check("zero population coherence tail", ig.p_uncorrelated - .24353877103477145, 1e-14);
  s.check("asymptotic phase uncertainty", ig.phase_sd - .4559353744803522, 1e-14);
  const auto none = interferogram({1, 1, 0}, 4);
  s.require("zero coherence has no phase",
            std::isnan(none.phase) && none.p_uncorrelated == 1 && std::isnan(none.phase_sd));
  const auto perfect = interferogram({1, 1, {0, 1}}, 4);
  s.check("cross-product convention", perfect.phase - std::numbers::pi / 2, 1e-14);
  s.require("noise free", perfect.coherence == 1 && perfect.phase_sd == 0 && perfect.p_uncorrelated == 0);
  s.check("one fringe", range_change(2 * std::numbers::pi, .056) - .028, 1e-15);
  s.check("range toward sensor", range_change(-std::numbers::pi, .056) + .014, 1e-15);
  s.require("invalid wavelength", rejects([] { range_change(1., 0.); }));
  s.require("empty covariance", rejects([] { multilook({}); }));
  s.require("invalid complex sample", rejects([] { multilook(std::array{Pair{missing, 0}}); }));
  s.require("zero span", rejects([] { polarimetry({0, 0, 0}); }));
  s.require("nonphysical off-diagonal", rejects([] { polarimetry({1, 0, .1}); }));
  s.require("indefinite covariance", rejects([] { polarimetry({1, 2, 2}); }));
  s.require("negative power", rejects([] { polarimetry({1, -1, 0}); }));
  s.require("one look", rejects([&] { interferogram(a, 1); }));
  s.require("unpowered pair", rejects([] { interferogram({1, 0, 0}, 4); }));
}

void wishart(Suite& s) {
  const Covariance a{1.725, 2.4125, {.575, 1.11}}, b{.5, 3., {-.2, -.1}};
  const auto same = compare_covariance(a, a, 4);
  s.require("no matrix change", same.deviance == 0 && same.p_equal == 1);
  const std::array looks{2., 4., 7.5, 50.};
  const std::array reference{.8349314032876478, .38190849511125247, .0631858733373369, 1.367208750240059e-13};
  for (std::size_t i = 0; i < looks.size(); ++i) {
    const auto change = compare_covariance(a, b, looks[i]);
    s.check("Wishart likelihood ratio", change.deviance / (2 * looks[i]) - .6750196693362628, 1e-14);
    s.check("independent Jacobi density integral", change.p_equal / reference[i] - 1, 5e-9);
    s.check("symmetric p-value", change.p_equal - compare_covariance(b, a, looks[i]).p_equal, 1e-12);
  }
  const auto original = compare_covariance(a, b, 4);
  auto mix = [](Covariance c) {
    // Congruence with the nonsingular upper triangular matrix [2,i;0,3].
    return Covariance{4 * c.first + c.second + 4 * c.cross.imag(), 9 * c.second, 6. * c.cross + Complex(0, 3 * c.second)};
  };
  const auto mixed = compare_covariance(mix(a), mix(b), 4);
  s.check("common basis change", mixed.p_equal - original.p_equal, 1e-12);
  s.check("power rescaling",
          compare_covariance({1e-100, 1e-100, 0}, {2e-100, 2e-100, 0}, 4).p_equal -
              compare_covariance({1, 1, 0}, {2, 2, 0}, 4).p_equal,
          1e-11);
  s.require("nearby powers", compare_covariance({1, 1, 0}, {1, 1.001, 0}, 4).p_equal > .999999);
  s.require("strong covariance change", compare_covariance({1, 1, .97}, {1, 1, -.97}, 4).p_equal < 1e-5);
  s.check("nearby powers high looks", compare_covariance({1, 1, 0}, {1, 1.0000001, 0}, 10000).p_equal - 1., 1e-12);
  s.require("singular covariance", rejects([&] { compare_covariance(a, {1, 1, 1}, 4); }));
  s.require("insufficient Wishart looks", rejects([&] { compare_covariance(a, b, 1); }));
}
} // namespace
int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--scene") return scene();
  if (argc != 1) return 2;
  Suite s;
  basic(s);
  power_filter(s);
  intensity(s);
  blocks(s);
  coherent(s);
  wishart(s);
  return s.done();
}
