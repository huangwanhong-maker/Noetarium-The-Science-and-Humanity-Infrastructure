#include <ecology/flux/gaps.hpp>
#include <ecology/flux/bounds.hpp>
#include <calx/verification/check.hpp>
#include <random>
#include <string_view>
namespace {
using namespace ecology::flux;
using namespace std::chrono;
using calx::verification::Suite;
const Time start = sys_days{year{2020} / 1 / 1};
const Partition flat{10., {{2., 2., 2., 2.}, 150.}, {{10., 10., 10., 10.}, 400.}};
template <class F> void rejects(Suite& s, std::string_view name, F f) {
  bool rejected = false;
  try {
    f();
  } catch (const std::exception&) {
    rejected = true;
  }
  s.require(name, rejected);
}
void mechanics(Suite& s) {
  s.check("January 1 phase", phase(start), 0);
  s.check("July 2 leap-year midpoint", phase(start + days{183}) - .5, 0);
  s.check("July 2 nonleap noon midpoint", phase(sys_days{year{2019} / 7 / 2} + hours(12)) - .5, 1.e-12);
  s.check("unit conversion", carbon_per_interval(30) - .0216198, 1.e-14);
  s.check("one unit continuous day", 24 * carbon_per_interval(60) - 1.0377504, 1.e-12);
  auto dark = predict(flat, start, 10., 5.);
  s.check("reference temperature respiration", dark.respiration - 2., 0);
  s.check("dark uptake", dark.uptake, 0);
  s.check("reference half light", predict(flat, start, 10., 410.).uptake - 5., 0);
  s.check("uptake has negative NEE", predict(flat, start, 10., 410.).net() + 3., 0);
  auto warm = predict(flat, start, 15., 0.);
  s.check("Lloyd-Taylor response", warm.net() - 2. * std::exp(150. * 5. / (56.02 * 61.02)), 1.e-13);
  auto wave = flat;
  wave.respiration.amplitudes = {1., 3., 5., 7.};
  s.check("periodic interpolation", predict(wave, start + hours{366 * 21}, 10., 0.).net() - 4., 1.e-13);
  Record x{start, -2., 13., 200., .3};
  s.require("inclusive turbulence threshold", screen(x, .3) == Screen::kept);
  s.require("weak turbulence", screen(x, .31) == Screen::weak_turbulence);
  x.friction = {};
  s.require("missing friction", screen(x, 0.) == Screen::unknown_turbulence);
  x.accepted = false;
  s.require("quality screen", screen(x, .2) == Screen::rejected);
  x.exchange = {};
  s.require("absent observation", screen(x, .2) == Screen::missing);
}
void recovery(Suite& s) {
  std::vector<Record> obs;
  for (int i = 0; i < 366; ++i) {
    double t = 5. + (i * 7) % 19;
    double r = 3.5 * std::exp(175. * (1. / 56.02 - 1. / (t + 46.02)));
    double q = 40 + (i * 151) % 1300;
    obs.push_back({start + days(i), r, t, 0., .6});
    obs.push_back({start + days(i) + hours(12), r - 12. * q / (q + 500.), t, q + 10, .6});
    obs.push_back({start + days(i) + hours(13), 1.e5, t, 150., .12});
    obs.push_back({start + days(i) + hours(14), -1.e5, t, 0., .6, false});
    obs.push_back({start + days(i) + hours(15), 40., {}, 500., .6});
  }
  Options o{12, 2., 10., {100., 175., 225.}, {250., 500., 650.}};
  auto trained = fit(obs, .25, o);
  s.require("observed dark input count", trained.dark.observations == 366);
  s.require("observed day input count", trained.lit.observations == 366);
  s.require("night shape profile minimum", trained.dark.best == 1 && trained.model.respiration.shape == 175.);
  s.require("day shape profile minimum", trained.lit.best == 1 && trained.model.photosynthesis.shape == 500.);
  double dark_sum = 0, lit_sum = 0;
  for (auto x : trained.dark.knot_mass)
    dark_sum += x;
  for (auto x : trained.lit.knot_mass)
    lit_sum += x;
  s.check("all dark support accounted for", dark_sum - trained.dark.observations, 1.e-10);
  s.check("all light support accounted for", lit_sum - trained.lit.observations, 1.e-10);
  s.check("dark residuals", trained.dark.sse, 1.e-20);
  s.check("light residuals", trained.lit.sse, 1.e-20);
  for (auto x : trained.model.respiration.amplitudes)
    s.check("flat fitted respiration", x - 3.5, 1.e-11);
  for (auto x : trained.model.photosynthesis.amplitudes)
    s.check("flat fitted capacity", x - 12., 1.e-11);
  for (auto& x : obs)
    x.exchange = x.light.value() <= 10 ? -1. : 8.;
  auto constrained = fit(obs, .25, o);
  s.check("negative night respiration excluded", constrained.model.respiration.amplitudes[2], 0);
  s.check("negative photosynthesis excluded", constrained.model.photosynthesis.amplitudes[4], 0);
  s.check("boundary fits retain residual", constrained.lit.sse - 366 * 64, 1.e-10);
  s.require("tied profile chooses first grid entry", constrained.dark.best == 0);
  rejects(s, "no low turbulence donors", [&] { fit(obs, .7, o); });
  std::swap(obs[0], obs[1]);
  rejects(s, "unordered training data", [&] { fit(obs, .2, o); });
}
std::vector<Record> grid(int n) {
  std::vector<Record> series;
  for (int i = 0; i < n; ++i)
    series.push_back({start + hours(i), {}, 10., 0., .6});
  return series;
}
void gaps(Suite& s) {
  auto v = grid(96);
  // Residuals +1,+1 on the first day, +4 on the second. Mean +2.
  v[0].exchange = 3.;
  v[1].exchange = 3.;
  v[25].exchange = 6.;
  v[26].exchange = 1.e4;
  v[26].accepted = false;
  v[27].exchange = 1.e5;
  v[27].friction = .15;
  v[28].exchange = 1.e5;
  v[28].light = 11.;
  v[29].exchange = 1.e4;
  v[29].temperature = 12.6;
  const Match rule{2.5, 50., {1, 2}, 3, 2};
  auto result = reconstruct(v, 60, flat, .2, rule);
  auto x = result.slots[48];
  s.require("window grows once and includes both endpoints", x.source == Source::matched && x.radius == 2);
  s.require("donor day and row counts", x.days == 2 && x.count == 3);
  s.check("donor correction", x.net.value() - 4., 0);
  s.check("day cluster correction error", x.cluster_se.value() - 4. / 3, 1.e-13);
  s.check("one retained direct measurement", result.slots[1].net.value() - 3., 0);
  s.require("correction can replace a flagged donor", result.slots[26].source == Source::matched);
  s.require("weak turbulence excluded", result.slots[27].status == Screen::weak_turbulence);
  s.require("no chaining of imputations", result.slots[95].source == Source::model);
  auto y = v;
  y[48].temperature = 12.;
  auto warmer = reconstruct(y, 60, flat, .2, rule).slots[48];
  // The changed temperature admits the warm +10000 donor. Remove it
  // before comparing the direct and model-adjusted rates.
  s.require("matching actually uses temperature", warmer.count == 4);
  y[29].exchange = {};
  warmer = reconstruct(y, 60, flat, .2, rule).slots[48];
  s.check("uncorrected analog mean", warmer.direct.value() - 4, 1.e-12);
  s.check("transfer residual to a different driver", warmer.net.value() - 2. - predict(flat, start, 12., 0.).net(),
          1.e-12);
  y[48].exchange = 1.e4;
  y[48].accepted = false;
  auto masked = reconstruct(y, 60, flat, .2, rule).slots[48];
  s.check("withheld truth cannot influence itself", masked.net.value() - warmer.net.value(), 1.e-13);
  auto none = grid(24);
  auto b = budget(reconstruct(none, 60, flat, .25));
  s.require("model-only provenance", b.modeled == 24 && b.longest_gap == 24);
  s.check("one day model carbon", b.net.value() - 2.0755008, 1.e-12);
  s.check("uniform gap shift", b.shift_per_unit - 1.0377504, 1.e-12);
  none[0].exchange = -5.;
  auto complete = budget(reconstruct(none, 60, flat, .25));
  s.check("retained negative rate", complete.observed_carbon + 5 * carbon_per_interval(60), 1.e-12);
  s.check("explicit disagreement with the partition", complete.correction.value() + 7 * carbon_per_interval(60), 1.e-12);
  s.check("integrated closure",
          complete.respiration.value() - complete.uptake.value() + complete.correction.value() - complete.net.value(),
          1.e-12);
  none[0].light = {};
  auto patch = budget(reconstruct(none, 60, flat, .25));
  s.require("retain NEE despite absent driver", patch.net && !patch.respiration && !patch.correction);
  none[1].temperature = {};
  auto partial = budget(reconstruct(none, 60, flat, .25));
  s.require("unresolved prevents a period total", partial.unresolved == 1 && !partial.net && !partial.direct);
}

void partial(Suite& s) {
  // Night pins both ends. Interior net exchange is fixed at -1.
  std::vector<Constraints> boxes{{2, 2, {1, 2}, {0, 0}},
                                 {-1, 2, {0, 2}, {0, 3}},
                                 {-1, 2, {0, 2}, {0, 3}},
                                 {-1, 2, {0, 2}, {0, 3}},
                                 {2, 2, {1, 2}, {0, 0}}};
  const auto envelope = bounds(boxes, 60, .5).value();
  s.check("nocturnal anchor", envelope.lower[0].respiration - 2, 0);
  s.check("forward correction constraint", envelope.lower[1].respiration - 1.5, 0);
  s.check("middle joint minimum", envelope.lower[2].respiration - 1, 0);
  s.check("backward correction constraint", envelope.lower[3].respiration - 1.5, 0);
  s.check("lower uptake at fixed net", envelope.lower[1].uptake - 2.5, 0);
  s.check("upper uptake allowed", envelope.upper[1].uptake - 3., 0);
  s.check("component carbon closure",
          envelope.respiration_carbon.lower - envelope.uptake_carbon.lower - envelope.net_carbon, 1.e-14);
  s.check("cumulative clearance",
          envelope.uptake_carbon.upper - envelope.uptake_carbon.lower - 2. * carbon_per_interval(60), 1.e-12);
  s.check("no continuity restriction", bounds(boxes, 60).value().lower[1].respiration, 0);
  s.check("constant correction", bounds(boxes, 60, 0.).value().lower[1].respiration - 2, 0);
  boxes.back().baseline = 4.;
  s.require("time-linked infeasible", !bounds(boxes, 60, .2));
  boxes[0].uptake = {10., 11.};
  s.require("infeasible physical box", !bounds(boxes, 60));
  s.require("loose upper bound cannot hide incompatible net",
            !bounds(std::vector<Constraints>{{-1., 1., {0., 1.e30}, {0., 0.}}}, 60));

  // Independent integer enumeration. Endpoint values of the LP with
  // integer boxes and unit difference constraints are integral.
  std::mt19937 random(326);
  double largest = 0;
  unsigned mismatch = 0, valid = 0;
  for (int trial = 0; trial < 300; ++trial) {
    std::vector<Constraints> b;
    for (int i = 0; i < 4; ++i) {
      const double low = random() % 4;
      b.push_back({double(int(random() % 3) - 1), double(random() % 2), {low, 4.}, {0., double(2 + random() % 4)}});
    }
    const auto fit = bounds(b, 60, 1.);
    double minimum = 1.e6, maximum = -1.;
    for (int choice = 0; choice < 625; ++choice) {
      int value = choice;
      bool feasible = true;
      double previous = 0, total = 0;
      for (int i = 0; i < 4; ++i) {
        const double r = value % 5, g = r - b[i].net, diff = r - b[i].baseline;
        value /= 5;
        feasible &= r >= b[i].respiration.lower && g >= 0 && g <= b[i].uptake.upper;
        if (i > 0) feasible &= std::abs(diff - previous) <= 1.;
        previous = diff;
        total += r;
      }
      if (feasible) {
        minimum = std::min(minimum, total);
        maximum = std::max(maximum, total);
      }
    }
    if ((maximum >= 0) != fit.has_value()) ++mismatch;
    if (fit) {
      ++valid;
      const auto q = fit->respiration_carbon;
      largest = std::max({largest, std::abs(minimum - q.lower / carbon_per_interval(60)),
                          std::abs(maximum - q.upper / carbon_per_interval(60))});
    }
  }
  s.require("300 enumerated boxes include feasible and infeasible", valid > 0 && valid < 300);
  s.require("enumerated admissibility", mismatch == 0);
  s.check("enumerated trajectory extrema", largest, 1.e-11);
}
void repeatability(Suite& s) {
  auto a = grid(96);
  a[0].exchange = 0.;
  a[24].exchange = 1.;
  a[48].exchange = 5.;
  a[72].exchange = 10.;
  auto paired = paired_days(a, 60, flat, .2);
  s.require("no shared endpoints", paired.dark.pairs == 2);
  s.require("no spread from zero pairs", !paired.lit.mean_change && !paired.lit.sigma);
  s.check("difference sign", paired.dark.mean_change.value() - 3., 0);
  s.check("single-observation scale", paired.dark.sigma.value() - 2., 1.e-12);
  s.check("equal weather residual scale", paired.dark.residual_sigma.value() - 2., 1.e-12);
  a[72].temperature = 16.;
  paired = paired_days(a, 60, flat, .2);
  s.require("insufficient close pairs", paired.dark.pairs == 1 && !paired.dark.sigma);
  for (auto i : {0, 24, 48, 72}) {
    a[i].temperature = 10. + (i == 48);
    a[i].light = 410.;
    a[i].exchange = predict(flat, a[i].start, *a[i].temperature, 410.).net();
  }
  const auto fitted = paired_days(a, 60, flat, .2);
  s.require("separate daylight pairs", !fitted.dark.pairs && fitted.lit.pairs == 2);
  s.require("temperature explains apparent variation", fitted.lit.sigma.value() > 0);
  s.check("residual difference", fitted.lit.residual_sigma.value(), 1.e-12);
}
void validation(Suite& s) {
  std::vector<Block> blocks;
  for (int i = 1; i <= 9; ++i)
    blocks.push_back(score(Vector{1, 2}, Vector{1., 2. + 2 * i}));
  s.check("mean rate error", blocks[4].error() - 5., 0);
  s.check("hourly squared error", blocks[4].sum_squares - 100, 0);
  const auto c = calibrate(blocks, .8);
  s.require("finite sample rank", c.rank == 8 && c.radius.value() == 8.);
  const auto [a, b] = c.carbon_interval(40, 4, 60);
  s.check("lower integrated carbon", a - 8. * carbon_per_interval(60), 1.e-14);
  s.check("upper integrated carbon", b - 72. * carbon_per_interval(60), 1.e-14);
  s.require("insufficient calibration blocks", !calibrate(blocks, .95).radius);
  rejects(s, "refuse fabricated finite interval", [&] { calibrate(blocks, .95).carbon_interval(10, 2, 60); });
}
void invalid(Suite& s) {
  auto data = grid(7);
  rejects(s, "irregular slots", [&] { reconstruct(data, 30, flat, .2); });
  rejects(s, "inconsistent day division", [] { carbon_per_interval(7); });
  rejects(s, "zero cadence", [] { carbon_per_interval(0); });
  rejects(s, "missing grid", [] { reconstruct({}, 60, flat, .2); });
  rejects(s, "negative turbulence threshold", [&] { reconstruct(data, 60, flat, -.1); });
  rejects(s, "out-of-order windows", [&] { reconstruct(data, 60, flat, .2, {2., 50., {14, 7}}); });
  rejects(s, "negative temperature tolerance", [&] { reconstruct(data, 60, flat, .2, {-1., 50., {7}}); });
  rejects(s, "missingness sentinel", [&] {
    data[0].exchange = NAN;
    screen(data[0], .25);
  });
  rejects(s, "singular temperature", [] { predict(flat, start, -46.02, 0.); });
  rejects(s, "negative radiation", [] { predict(flat, start, 0., -1.); });
  rejects(s, "bad curve", [] {
    auto bad = flat;
    bad.photosynthesis.shape = 0.;
    predict(bad, start, 2., 1.);
  });
  rejects(s, "bad incidence", [] {
    auto bad = flat;
    bad.respiration.amplitudes[1] = -1.;
    predict(bad, start, 2., 1.);
  });
  rejects(s, "empty coverage", [] { calibrate({}, .95); });
  rejects(s, "invalid coverage", [] { calibrate(std::vector<Block>{{1, 0, 1, 1}}, 1.); });
  rejects(s, "mismatched block", [] { score(Vector{1., 3.}, Vector{2.}); });
  rejects(s, "empty budget", [] { budget({60, {}}); });
  rejects(s, "invalid change", [] { bounds(std::vector<Constraints>{{0, 0, {0, 0}, {0, 0}}}, 60, -1.); });
  rejects(s, "negative respiration bound", [] { bounds(std::vector<Constraints>{{0, 0, {-1, 0}, {0, 0}}}, 60); });
}
} // namespace
int main() {
  Suite s;
  mechanics(s);
  recovery(s);
  gaps(s);
  partial(s);
  repeatability(s);
  validation(s);
  invalid(s);
  return s.done();
}
