#include <klimax/criticality/relaxation.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <bit>
#include <iomanip>
#include <string>
using namespace klimax::criticality::relaxation;

// Orthogonal columns of a Hadamard matrix provide exact sample covariance.
// The latent AR(1) variance is one. A second independent measurement has
// variance three, attenuating every positive-lag coefficient by four.
std::vector<Trial> design(double rho, double shared = 0, double noise = std::sqrt(3.)) {
  constexpr unsigned n = 27;
  std::vector<Trial> trials;
  for (unsigned i = 0; i < 64; ++i) {
    auto z = [&](unsigned j) { return (std::popcount(i & j) % 2) ? 1. : -1.; };
    double x = z(1);
    Trial record;
    for (unsigned t = 0; t < n; ++t) {
      if (t) x = rho * x + std::sqrt(1 - rho * rho) * z(t + 1);
      record.push_back(x + noise * z(n + t + 1) + shared * std::cos(.15 * t));
    }
    trials.push_back(record);
  }
  return trials;
}
static int reference() {
  std::size_t n, t, k;
  double dt;
  if (!(std::cin >> n >> t >> k >> dt) || n > 512 || t > 100000 || k >= t) return 2;
  std::vector<Trial> trials(n, Trial(t));
  for (auto& trial : trials)
    for (auto& value : trial)
      if (!(std::cin >> value)) return 2;
  std::cout << std::setprecision(17);
  for (auto mode : {Centering::pooled, Centering::trial, Centering::time}) {
    auto slopes = regress(trials, k, mode);
    auto u = jackknife(trials, k, mode, {dt});
    const auto& d = u.estimate;
    std::cout << d.multiplier << " " << d.amplitude << " " << d.weighted_rms << " " << u.multiplier_error.value_or(-1);
    for (auto p : slopes.lags)
      std::cout << " " << p.slope;
    std::cout << "\n";
  }
  return 0;
}

int main(int argc, char** argv) {
  if (argc == 2 && std::string(argv[1]) == "--reference") return reference();
  calx::verification::Suite s;
  auto rejects = [&](std::string name, auto f) {
    try {
      f();
      s.require(name, false);
    } catch (const std::logic_error&) {
      s.require(name, true);
    }
  };
  for (double rho : {.25, .73, .95, .999}) {
    auto trials = design(rho, 4);
    const auto stats = regress(trials, 12, Centering::time);
    const auto d = fit(stats.lags, {.25});
    s.require("shared origin counts", stats.origins == 64 * 15 && stats.groups == 15);
    s.check("predictor variance", stats.predictor_variance - 4. * 64 / 63, 1e-12);
    double error = 0;
    for (auto p : stats.lags)
      error = std::max(error, std::abs(p.slope - .25 * std::pow(rho, p.steps)));
    s.check("time centering removes an arbitrary common signal", error, 1e-14);
    s.check("first-lag attenuation", d.amplitude - rho * .25, 1e-9);
    s.check("multi-step recovery", d.multiplier - rho, 1e-9);
    s.check("physical time units", *d.time_constant / (-.25 / std::log(rho)) - 1, 1e-7);
    s.check("prediction beyond fitted lags", d.predict(13) - .25 * std::pow(rho, 13), 1e-9);
    s.require("interior", d.location == Location::interior);
    s.check("RMS", d.weighted_rms, 1e-10);
    s.require("constant descriptor", d.constant_rms > d.weighted_rms);
    const auto clean = fit(regress(design(rho), 12).lags);
    s.check("stationary ensemble", clean.multiplier - rho, 1e-9);
    const auto full = fit(regress(design(rho, 0, 0), 12).lags);
    s.check("unattenuated amplitude", full.amplitude - rho, 1e-9);
    const auto pooled = regress(trials, 12);
    s.require("unremoved drive changes the first lag", std::abs(pooled.lags[0].slope - stats.lags[0].slope) > .2);
  }

  const std::vector<Trial> tiny{{1, 2, 3, 4}, {11, 12, 13, 14}};
  auto within = regress(tiny, 2, Centering::trial);
  s.check("trial intercepts", within.predictor_variance - .5, 1e-15);
  s.check("two complete pairs per trial", within.lags[1].slope - 1, 1e-15);
  auto gappy = tiny;
  gappy[0][0] = NAN;
  auto gap = regress(gappy, 2, Centering::pooled);
  s.require("complete windows", gap.origins == 3 && gap.groups == 1);
  s.check("slope with gaps", gap.lags[1].slope - 1, 1e-15);
  auto skip = regress(gappy, 2, Centering::time);
  s.require("singleton group drops out", skip.origins == 2 && skip.groups == 1);
  s.check("remaining paired origins", skip.predictor_variance - 50, 1e-14);

  std::vector<Lag> sparse;
  for (std::size_t k : {2, 4, 9, 11, 23, 49})
    sparse.push_back({k, .6 * std::pow(.87, k - 2) - .05, static_cast<double>(k)});
  Options offset{2, 0, .999, true};
  auto with = fit(sparse, offset);
  s.check("nuisance offset", with.offset + .05, 1e-9);
  s.check("selected lags", with.multiplier - .87, 1e-9);
  s.check("negative long-lag response", with.predict(49) - sparse.back().slope, 1e-9);
  s.require("offset changes the fit", fit(sparse).weighted_rms > with.weighted_rms + .01);
  for (auto& p : sparse) {
    p.slope *= 1e100;
    p.weight *= 1e200;
  }
  s.check("rescaling", fit(sparse, offset).multiplier - with.multiplier, 1e-9);
  std::vector<Lag> long_lags{{1, 1}, {250000, .8}, {500000, .6}, {1000000, .45}};
  for (auto& p : long_lags)
    p.slope = std::pow(.999999, static_cast<double>(p.steps - 1));
  s.check("near-unit decay, irregular lags", fit(long_lags).multiplier - .999999, 1e-12);
  const std::array increasing{Lag{1, .2}, Lag{2, .4}, Lag{3, .8}};
  auto boundary = fit(increasing);
  s.require("unit boundary diagnosed", boundary.location == Location::upper && !boundary.time_constant);
  const std::array decoupled{Lag{1, .5}, Lag{2, 0}, Lag{3, 0}};
  auto lower = fit(decoupled);
  s.require("zero boundary diagnosed", lower.location == Location::lower && !lower.time_constant);
  s.check("zero boundary prediction", lower.predict(1) - .5, 1e-15);
  s.check("zero boundary long lag", lower.predict(2), 1e-15);

  auto trials = design(.8, 1);
  auto u = jackknife(trials, 8, Centering::time);
  s.require("deletion uncertainty",
            u.deletions.size() == 64 && u.multiplier_error.value() > 0 && u.time_error.value() > 0);
  for (std::size_t i : {0, 7, 63}) {
    auto leave = trials;
    leave.erase(leave.begin() + i);
    s.check("trial deletion refits centering",
            u.deletions[i].multiplier - fit(regress(leave, 8, Centering::time).lags).multiplier, 1e-12);
  }
  std::array<Trial, 3> deterministic{Trial{1, 2, 4, 8, 16}, Trial{2, 4, 8, 16, 32}, Trial{3, 6, 12, 24, 48}};
  auto divergent = jackknife(deterministic, 3, Centering::time);
  s.require("censored slope flags uncertainty", !divergent.multiplier_error && !divergent.time_error);
  rejects("lag zero", [&] { regress(tiny, 0); });
  rejects("empty record", [] { regress({}, 3); });
  rejects("lag too long", [&] { regress(tiny, 4); });
  rejects("inconsistent trials", [] { regress(std::vector<Trial>{{1, 2, 3}, {1, 2}}, 1); });
  rejects("zero variance", [] { regress(std::vector<Trial>{{1, 1, 1, 1}}, 1); });
  rejects("no replicate at fixed times", [] { regress(std::vector<Trial>{{1, 2, 3, 4}}, 1, Centering::time); });
  rejects("infinite measurement", [] { regress(std::vector<Trial>{{1, INFINITY, 2, 3}}, 1); });
  rejects("no complete window", [] { regress(std::vector<Trial>{{1, NAN, 2, 3}}, 2); });
  rejects("flat offset fit", [&] { fit(std::vector<Lag>{{1, .3, 1}, {2, .3, 2}, {3, .3, 8}, {4, .3, 23}}, offset); });
  rejects("zero duration", [&] { fit(sparse, {0}); });
  rejects("offset unidentified", [&] { fit(sparse, {1, 0, 1, true}); });
  rejects("too few points", [&] { fit(std::span(sparse).first(2)); });
  rejects("no signal", [] { fit(std::vector<Lag>{{1, 0}, {2, 0}, {3, 0}}); });
  rejects("no positive decay", [] { fit(std::vector<Lag>{{1, -1}, {2, -2}, {3, -3}}); });
  rejects("unsorted lags", [] { fit(std::vector<Lag>{{1, 1}, {3, 2}, {2, 3}}); });
  rejects("infinite weight", [] { fit(std::vector<Lag>{{1, 1}, {2, 2, INFINITY}, {3, 3}}); });
  rejects("predict beyond support toward zero", [&] { with.predict(1); });
  rejects("too few trials", [&] { jackknife(tiny, 2, Centering::pooled); });
  return s.done();
}
