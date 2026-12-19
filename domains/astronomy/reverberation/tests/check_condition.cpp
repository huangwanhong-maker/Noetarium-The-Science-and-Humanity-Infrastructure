#include "common.hpp"

int main() {
  Suite s;
  const auto base = example();
  const Driver d = echo();
  auto data = base;
  // Block log densities telescope even with calibration groups across the split.
  for (int n = 3; n <= 8; ++n) {
    Conditional fit(d, std::span(data).first(n));
    std::vector<Epoch> x;
    Vector y;
    for (auto r : std::span(data).subspan(n)) {
      x.push_back(r.epoch);
      y.push_back(r.value);
    }
    auto f = fit.predict(x);
    s.check("joint density identity", fit.log_density() + log_score(f, y) - Conditional(d, data).log_density(), 1e-11);
    s.require("positive", calx::linalg::cholesky(f.covariance).positive_definite);
    for (std::size_t i = 0; i < x.size(); ++i) {
      auto a = x[i];
      a.noise = 0.;
      auto p = fit.predict(std::array{a});
      s.check("same mean", p.mean.front() - f.mean[i], 1e-13);
      s.check("extra error", f.covariance(i, i) - p.covariance(0, 0) - x[i].noise * x[i].noise, 1e-13);
    }
  }
  Conditional ref(d, data);
  for (auto& r : data)
    r.value += r.epoch.band ? -555 : 1000;
  std::ranges::reverse(data);
  Conditional shifted(d, data);
  s.check("units preserved", ref.log_density() - shifted.log_density(), 1e-11);
  for (int i = 0; i < 2; ++i)
    s.check("band level", shifted.levels()[i] - ref.levels()[i] - (i ? -555 : 1000), 1e-12);
  // A single anchor determines the offset only. Differences include anchor noise.
  Driver unit{3., 2., {{Box{}}}};
  Conditional anchor(unit, std::array{Reading{{2., 0, .3, 1, .2}, 12.}});
  s.check("no contrasts", anchor.log_density(), 1e-14);
  auto f = anchor.predict(std::array{Epoch{2, 0, 0}, Epoch{2, 0, 0, 1, .2}, Epoch{5, 0, .1}});
  s.check("variance with calibration", f.covariance(0, 0) - .13, 1e-13);
  s.check("canceled loading", f.covariance(1, 1) - .09, 1e-13);
  s.check("shared anchor", f.covariance(0, 1) - .09, 1e-13);
  s.check("variogram", f.covariance(2, 2) - .14 - 8 * (1 - std::exp(-1.)), 1e-13);
  s.require("empty", rejects<std::length_error>([&] { Conditional empty(d, {}); }));
  s.require("unseen output", rejects([&] { Conditional missing(d, std::span(data).first(2)); }));
  s.require("zero noise", rejects([&] {
              data[0].epoch.noise = 0;
              Conditional bad(d, data);
            }));
  s.require("missing group", rejects([&] { ref.predict(std::array{Epoch{1, 0, 0, 0, 1}}); }));
  s.require("missing band", rejects([&] { ref.predict(std::array{Epoch{1, 2, 0}}); }));
  s.require("length", rejects([&] { log_score(f, Vector{1}); }));
  auto invalid = f;
  invalid.covariance(0, 1) += .01;
  s.require("asymmetry", rejects([&] { log_score(invalid, f.mean); }));
  auto duplicated = ref.predict(std::array{Epoch{2, 0, 0}, Epoch{2, 0, 0}});
  duplicated.covariance.a.assign(4, 1.);
  s.require("singular density", rejects<std::domain_error>([&] { log_score(duplicated, duplicated.mean); }));
  return s.done();
}
