#include "metabolism_case.hpp"
#include <hydrology/metabolism_fit.hpp>

namespace {
constexpr std::array grid{0., 1., 2., 3., 4., 5., 7., 10., 15.};

void dense_reference(Suite& s) {
  const std::array windows{example()};
  const auto p = profile(windows, grid, noise);
  const std::array expected{-3.39272413701514,  -5.60697149909245, -5.580032010360879,
                            -3.551958077242208, .1280823287757693, 5.063043267886513,
                            17.16955798975579,  36.57238915764081, 63.15074042310605};
  s.require("public grid", p.trials.size() == 9 && p.minimum == 1 && p.best().k600 == 1);
  s.require("close exchange alternatives", p.support(.03) == std::vector<std::size_t>{1, 2});
  s.require("strict support", p.support(0) == std::vector<std::size_t>{1});
  for (std::size_t i = 0; i < grid.size(); ++i) {
    const auto& result = p.trials[i];
    s.check("NNLS profile", result.negative_log_likelihood - expected[i], 3e-10);
    const auto& fit = result.fits.at(0);
    const auto y = filter(windows[0], fit.rates, noise);
    s.check("replay likelihood", y.negative_log_likelihood - fit.negative_log_likelihood, 1e-11);
    s.require("interior solution", fit.observations == 7 && fit.separation > 0 && fit.separation <= 1 &&
                                       fit.rates.production > 0 && fit.rates.respiration > 0 && fit.conditional);
  }
  const auto& f = p.trials[3].fits[0];
  s.check("fixed exchange production", f.rates.production - 1.71314638013964, 1e-11);
  s.check("fixed exchange respiration", f.rates.respiration - 2.25035101681939, 1e-11);
  s.check("conditional GPP variance", f.conditional->production_variance - .03648351609283, 1e-13);
  s.check("conditional ER variance", f.conditional->respiration_variance - .08633323039268, 1e-13);
  s.check("conditional covariance", f.conditional->covariance - .04423662457089, 1e-13);
  s.check("profile optimum GPP", p.best().fits[0].rates.production - 1.33370692166222, 1e-11);
  s.check("profile optimum ER", p.best().fits[0].rates.respiration - 1.56982599698563, 1e-11);
}

Window exact(Metabolism rates) {
  auto w = example();
  const auto y = forecast(w, rates, noise);
  for (std::size_t i = 0; i < w.intervals.size(); ++i)
    w.intervals[i].observed_mg_l = y.states[i].predicted.mean;
  return w;
}

void pooling(Suite& s) {
  // Two independent records, different metabolism, common gas exchange.
  const std::array windows{exact(parameters), exact({1., 1.6, 3})};
  constexpr Noise noiseless_process{.05, 0, 0};
  const auto split = profile(windows, grid, noiseless_process, Pooling::per_window);
  const auto shared = profile(windows, std::array{3.}, noiseless_process);
  s.check("recover exchange", split.best().k600 - 3, 0);
  s.require("one pair per window", split.best().fits.size() == 2);
  const auto& first = split.best().fits[0];
  const auto& second = split.best().fits[1];
  s.check("first day GPP", first.rates.production - 2.5, 1e-12);
  s.check("first day respiration", first.rates.respiration - 2.8, 1e-12);
  s.check("second day GPP", second.rates.production - 1, 1e-12);
  s.check("second day respiration", second.rates.respiration - 1.6, 1e-12);
  s.check("summed likelihood",
          split.best().negative_log_likelihood - first.negative_log_likelihood - second.negative_log_likelihood, 1e-12);
  const auto& common = shared.best().fits[0];
  s.check("pooled GPP", common.rates.production - 1.75, 1e-12);
  s.check("pooled respiration", common.rates.respiration - 2.2, 1e-12);
  s.require("fewer constraints improve training fit",
            common.negative_log_likelihood > split.best().negative_log_likelihood);
  s.check("replication halves variance",
          common.conditional->production_variance / first.conditional->production_variance - .5, 1e-13);
  auto scaled = example();
  for (auto& x : scaled.intervals)
    x.light *= 37;
  const auto x = profile(std::array{scaled}, grid, noise);
  s.check("relative light invariant", x.best().negative_log_likelihood + 5.60697149909245, 3e-10);
}

void constrained(Suite& s) {
  // Two half-day intervals, zero exchange and no process error.
  // Endpoint concentrations are 8-r/2 and 8+p-r. Nonnegative rates
  // constrain the projection when one direction is unsupported by data.
  auto project = [](double a, double b) {
    Window w{8, {{.5, 1, 0, 20, a}, {.5, 1, 1, 20, b}}};
    return profile(std::array{w}, std::array{0.}, Noise{.1, 0}).best().fits[0];
  };
  const auto growth = project(9, 10), loss = project(7, 4), zero = project(9, 8);
  s.check("respiration at boundary", growth.rates.respiration, 0);
  s.check("positive production", growth.rates.production - 2, 1e-13);
  s.check("production at boundary", loss.rates.production, 0);
  s.check("constrained respiration", loss.rates.respiration - 3.6, 1e-13);
  s.require("constrained corner", zero.rates.production == 0 && zero.rates.respiration == 0);
  s.require("no interior covariance at boundary", !growth.conditional && !loss.conditional && !zero.conditional);

  auto w = example();
  for (auto& d : w.intervals)
    d.light = 1;
  s.require("constant light aliased", rejects<std::domain_error>([&] { profile(std::array{w}, grid, noise); }));
  for (auto& d : w.intervals)
    d.light = 0;
  s.require("dark window unidentifiable", rejects<std::domain_error>([&] { profile(std::array{w}, grid, noise); }));
  auto m = example();
  for (auto& d : m.intervals)
    d.observed_mg_l.reset();
  s.require("no data", rejects<std::domain_error>([&] { profile(std::array{m}, grid, noise); }));
  s.require("no windows", rejects([] { profile({}, grid, noise); }));
  s.require("no grid", rejects([] { profile(std::array{example()}, {}, noise); }));
  s.require("reversed grid", rejects([] { profile(std::array{example()}, std::array{1., 0.}, noise); }));
  s.require("negative exchange", rejects([] { profile(std::array{example()}, std::array{-1.}, noise); }));
  s.require("invalid support", rejects([] { profile(std::array{example()}, grid, noise).support(-1); }));
}
} // namespace

int main() {
  Suite s;
  dense_reference(s);
  pooling(s);
  constrained(s);
  return s.done();
}
