#include "common.hpp"
#include <astronomy/stochastic_gw/spectra.hpp>

namespace {
void stacking(Suite& s) {
  const Spectrum data{{20., 5., 1.}, {10., -4., 2., -1.}, {10., 2., 1.}, {20., 2., 1., 0.}};
  const auto pooled = stack(data);
  s.require("independent frequency count", pooled.bins.size() == 2 && pooled.residual_dof == 2);
  s.check("zero response still tests detector noise", pooled.residual_chi_square - 4.8, 1.e-13);
  s.check("mixed sign averages", pooled.bins[0].value - 2.4, 1.e-13);
  s.check("pooled variance", std::pow(pooled.bins[0].sigma, 2) - .8, 1.e-13);
  const Power law{1., 10.};
  const auto fit = filter(data, law);
  s.check("cross term", fit.score - 13., 1.e-13);
  s.check("information", fit.information - 5.25, 1.e-13);
  s.check("signed SNR", fit.snr() - 13 / std::sqrt(5.25), 1.e-13);
  s.check("half information edge", information_edge(pooled.bins, law, .5) - 20., 0.);
  s.check("early information edge", information_edge(pooled.bins, law, .2) - 10., 0.);
  for (auto alpha : {-4., 0., 2. / 3., 3.}) {
    const auto before = filter(data, Power{alpha}), after = filter(pooled.bins, Power{alpha});
    s.check("stacked amplitude", before.amplitude() - after.amplitude(), 1.e-11);
    s.check("stacked sigma", before.sigma() - after.sigma(), 1.e-11);
  }
  const std::array templates{Values(4, 1.), Values{2., 1., 1., 2.}};
  const auto pair = separate(data, templates);
  s.check("two-component amplitudes", max_error(pair.amplitude, Values{-.2, 2.6}), 1.e-13);
  s.check("off diagonal covariance", max_error(pair.covariance.a, Values{4.2, -2.6, -2.6, 1.8}), 1.e-13);
  s.check("residual decomposition", pair.residual_chi_square - pooled.residual_chi_square, 1.e-13);
  s.check("template overlap", pair.template_correlation(0, 1) - 3.25 / std::sqrt(2.25 * 5.25), 1.e-13);
  s.require("component degrees of freedom", pair.residual_dof == 2);
  const auto simple = separate(data, std::array{templates[1]});
  s.check("joint solver agrees with one template", simple.amplitude[0] - fit.amplitude(), 1.e-13);
  s.check("one component variance", simple.covariance(0, 0) - 1. / fit.information, 1.e-13);
}
void signals(Suite& s) {
  Spectrum data;
  std::array<Values, 3> template_psd;
  const Values amplitudes{3.e-9, 2.e-9, 1.e-9};
  for (auto [a, b] : {std::pair{gw::hanford(), gw::livingston()}, std::pair{gw::livingston(), gw::virgo()},
                      std::pair{gw::hanford(), gw::virgo()}}) {
    const std::array modes{Overlap(a, b), Overlap(a, b, Polarization::vector), Overlap(a, b, Polarization::breathing)};
    for (int f = 20; f < 200; f += 3) {
      double sum = 0;
      for (std::size_t t = 0; t < 3; ++t) {
        const auto col = strain_scale(f, 67.9) * modes[t](f);
        template_psd[t].push_back(col);
        sum += amplitudes[t] * col;
      }
      data.push_back({double(f), sum, cross_sd(1.e-46, 1.e-46, 1.e7, 3.)});
    }
  }
  const auto r = separate(data, template_psd);
  s.check("three-mode noiseless recovery", max_error(amplitudes, r.amplitude), 1.e-21);
  s.check("zero residual", r.residual_chi_square, 1.e-24);
  Matrix fisher(3);
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < 3; ++j)
      for (std::size_t n = 0; n < data.size(); ++n)
        fisher(i, j) += (template_psd[i][n] / data[n].sigma) * (template_psd[j][n] / data[n].sigma);
  s.check("covariance inverts information", max_error((fisher * r.covariance).a, Matrix::identity(3).a), 1.e-11);
  // A single unnormalized cross-PSD input gives the same fit as a
  // transfer in the template, including negative antenna response.
  auto tensor_only = data;
  for (auto& b : tensor_only)
    b.response = 1.;
  for (std::size_t i = 0; i < data.size(); ++i)
    tensor_only[i].response = template_psd[0][i];
  const auto normalized = filter(tensor_only, Power{0});
  const auto design = separate(data, std::array{template_psd[0]});
  s.check("same response once", normalized.amplitude() - design.amplitude[0], 1.e-21);
}
void curves(Suite& s) {
  const Spectrum pair{{1., 0., 1.}, {4., 0., 1.}};
  const Sensitivity pi(pair);
  const auto center = pi.envelope(2., -10., 10.);
  s.check("equal logarithmic distance", center.slope, 1.e-13);
  s.check("center amplitude", center.omega - std::sqrt(.5), 1.e-13);
  for (double p : {.01, .15, .35, .77, .99}) {
    const auto f = std::pow(4., p), a = std::log(p / (1. - p)) / (2 * std::log(4.));
    const auto r = pi.envelope(f, -10., 10., 3.);
    s.check("closed-form touching slope", r.slope - a, 1.e-10);
    s.check("optimal envelope", r.omega - 3 * filter(pair, Power{a, f}).sigma(), 1.e-12);
  }
  s.check("lower edge", pi.envelope(.2, -2., 1.).slope + 2., 0.);
  s.check("upper edge", pi.envelope(10., -1., 3.).slope - 3., 0.);
  s.check("fixed slope", pi.envelope(2., .2, .2).omega - filter(pair, Power{.2, 2.}).sigma(), 1.e-13);
  const Broken turnover{3., -2., 80., 4., 25.};
  s.check("normalized smooth spectrum", turnover(25.) - 1., 1.e-13);
  s.check("low-frequency asymptote", turnover(.002) / turnover(.001) - 8., 1.e-11);
  s.check("high-frequency asymptote", turnover(2.e6) / turnover(1.e6) - .25, 1.e-11);
  s.check("equal sides", Broken{1.5, 1.5, 30., 3., 25.}(100.) - 8., 1.e-12);
}
void errors(Suite& s) {
  const Spectrum blind{{1., 3., 1., 0.}}, data{{1., 1., 1.}, {2., 3., 2.}};
  s.require("no information", refused([&] { filter(blind, Power{1.}); }));
  s.require("empty compression", refused([&] { stack(blind); }));
  s.require("zero noise", refused([] { stack(Spectrum{{1., 0., 0.}}); }));
  s.require("unordered frequencies",
            refused([] { information_edge(Spectrum{{2., 0., 1.}, {1., 0., 1.}}, Power{0.}, .5); }));
  s.require("degenerate components", refused([&] { separate(data, std::array{Values{1., 1.}, Values{3., 3.}}); }));
  s.require("blind template", refused([&] { separate(data, std::array{Values{0., 0.}}); }));
  s.require("missing bins", refused([&] { separate(data, std::array{Values{1.}}); }));
  s.require("unknown slope", refused([] { Power{NAN}(25.); }));
  s.require("invalid turnover", refused([] { Broken{1., 2., 0., 1.}(25.); }));
  s.require("invalid slope range", refused([&] { Sensitivity(data).envelope(1., 2., -2.); }));
  s.require("nonfinite uncertainty", refused([] { Statistic{1., NAN}.sigma(); }));
}
} // namespace
int main() {
  Suite s;
  stacking(s);
  signals(s);
  curves(s);
  errors(s);
  return s.done();
}
