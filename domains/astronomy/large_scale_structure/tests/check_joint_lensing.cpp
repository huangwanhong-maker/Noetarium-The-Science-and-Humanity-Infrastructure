// Against external CCL spectra and an independently generated ensemble of
// Wishart skies. The amplitude fit has no access to labels until all fits end.
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

#include "reference_survey.hpp"
#include <astronomy/large_scale_structure/redshift_space.hpp>
#include <calx/verification/check.hpp>

namespace ls = astronomy::large_scale_structure;
namespace ref = reference_survey;
using calx::verification::relative;
using calx::linalg::Matrix;
using Type = ls::ProjectedField::Type;

namespace {
template <class F> bool rejects(F f) {
  try { f(); } catch (const std::invalid_argument&) { return true; }
  return false;
}

void sky_checks(calx::verification::Suite& s, const ls::JointLensing& sky, const ls::MatterHistory& power) {
  auto ref_power = ref::fixture("ccl-nonlinear.txt");
  double worst = 0, monopole = 0;
  int rows = 0;
  for (double z, k, expected; ref_power >> z >> k >> expected;) {
    worst = std::max(worst, relative(power(k, z), expected));
    // Interface check only. The Kaiser formula is not calibrated at high k.
    const auto snapshot = [&](double wave) { return power(wave, z); };
    const double b = 1.6, f = .7;
    const auto p = ls::power_multipoles(snapshot, k, {b, f});
    monopole = std::max(monopole, relative(p[0], expected * (b*b + 2*b*f/3 + f*f/5)));
    ++rows;
  }
  s.require("all external nonlinear reference points", rows == 24);
  s.check("growth and Halofit vs CCL to k = 8/Mpc, maximum relative error", worst, .003);
  s.check("W10 Kaiser monopole vs rescaled CCL spectra", monopole, .003);
  auto reference = ref::fixture("ccl-joint.txt");
  rows = 0;
  std::array<double, 5> error{};
  int ell;
  for (double gg, ge, ee, gw, ww; reference >> ell >> gg >> ge >> ee >> gw >> ww;) {
    const auto c = sky.spectrum(ell, power);
    const std::array residual{relative(c(0, 0), gg), relative(c(0, 2), ge), relative(c(2, 2), ee),
                              relative(c(0, 1), gw), relative(c(1, 1), ww)};
    for (std::size_t i = 0; i < 5; ++i) error[i] = std::max(error[i], residual[i]);
    ++rows;
  }
  s.require("all external angular spectra, ℓ = 60 to 1200", rows == 6);
  s.check("galaxy angular clustering including magnification vs CCL", error[0], .001);
  s.check("galaxy–shape cross-power with IA vs CCL", error[1], .001);
  s.check("observed ellipticity power with IA vs CCL", error[2], .001);
  s.check("galaxy–shear cross-power vs CCL", error[3], .001);
  s.check("gravitational shear power vs CCL", error[4], .001);
  const auto c = sky.spectrum(600, power);
  const auto fine = ref::sky(192).spectrum(600, power);
  const auto refined = sky.spectrum(600, ref::history(64));
  s.check("double histogram resolution, galaxy count power", relative(fine(0, 0), c(0, 0)), .001);
  s.check("double histogram resolution, galaxy–shape cross", relative(fine(0, 2), c(0, 2)), .001);
  s.check("double epoch resolution, shape auto", relative(refined(2, 2), c(2, 2)), .001);
  const auto linear = sky.spectrum(600, ref::history(16, astronomy::cosmology::Clumping::none));
  s.require("nonlinear power enhances small-scale clustering", c(0, 0) > 1.3 * linear(0, 0));
  s.require("alignment changes cross and auto power for overlapping samples", c(0, 2) < c(0, 1) && c(2, 2) < c(1, 1));
  const auto truncated = sky.spectrum(600, power, .001, 1.);
  s.require("a physical k cut reduces the small-distance contribution", truncated(2, 2) < c(2, 2));
}

void ideal_checks(calx::verification::Suite& s) {
  const ls::SourceBin n({.2, .6, .8}, {1, 3});
  s.check("histogram density integrates to unity", .4 * n.density(.3) + .2 * n.density(.7) - 1, 1e-14);
  const auto power = [](double k, double) { return 1 / (k * k); };
  const auto counts = ls::JointLensing(ref::contents(), {{n, Type::counts}, {n, Type::counts, 2},
                                                          {n, Type::counts, 1, .6}, {n, Type::shape}});
  const auto p = counts.spectrum(200, power);
  s.check("count power follows bias squared when slope cancels magnification", relative(p(1, 1), 4 * p(0, 0)), 1e-13);
  s.check("count–shear cross follows bias", relative(p(1, 3), 2 * p(0, 3)), 1e-13);
  const double ratio = std::sqrt(200. * 201 / (199 * 202));
  s.check("unit magnification term has the convergence spin factor",
          relative(p(2, 3) - p(0, 3), ratio * p(3, 3)), 1e-12);
  const ls::Alignment positive{1}, negative{-1};
  const auto fields = ls::JointLensing(ref::contents(), {{n, Type::shape}, {n, Type::shape, 1, .4, positive},
                                                         {n, Type::shape, 1, .4, negative}, {n, Type::shape, 1, .4, {}, .1}});
  const auto a = fields.spectrum(200, power);
  const auto shear = ls::ShearTomography(ref::contents(), {n}).spectrum(200, power);
  s.check("zero IA recovers W11", relative(a(0, 0), shear(0, 0)), 1e-14);
  s.check("opposite IA amplitudes cancel every linear alignment term", relative(a(1, 1) + a(2, 2) + 2 * a(1, 2), 4 * a(0, 0)), 1e-13);
  s.check("multiplicative shape calibration", relative(a(3, 3), 1.21 * a(0, 0)), 1e-13);
  s.check("NLA normalization at its pivot", positive.factor(.62, .3, .75) + .0134 * .3 / .75, 1e-14);
  s.require("reject zero-width galaxy density", rejects([] { ls::JointLensing bad(ref::contents(), {{ls::SourceBin(1), Type::counts}}); }));
  s.require("reject zero-width aligned shapes", rejects([&] { ls::JointLensing bad(ref::contents(), {{ls::SourceBin(1), Type::shape, 1, .4, positive}}); }));
  s.require("massive-neutrino HMcode needs a clustering spectrum", rejects([] {
    const astronomy::cosmology::MatterPower smooth({.1, .5, 1.}, {10., 3., 1.});
    ls::nonlinear_history(astronomy::cosmology::planck_2018(), {0., 1.}, {{smooth, smooth}, {}},
                          {.1, .5, 1.}, astronomy::cosmology::Clumping::haloes);
  }));
}

void mock_checks(calx::verification::Suite& s, const Matrix& all) {
  Matrix model(2);
  model(0, 0) = all(0, 0);
  model(0, 1) = model(1, 0) = all(0, 2);
  model(1, 1) = all(2, 2);
  const auto cov = ls::gaussian_band_covariance(model, 256);
  s.check("Gaussian count variance", relative(cov(0, 0), 2 * std::pow(model(0, 0), 2) / 256), 1e-14);
  s.check("Gaussian cross-probe covariance", relative(cov(0, 2), 2 * std::pow(model(0, 1), 2) / 256), 1e-14);
  s.check("doubling independent sky modes halves covariance",
          relative(ls::gaussian_band_covariance(model, 512)(1, 1), cov(1, 1) / 2), 1e-14);
  std::vector<ls::BandAmplitude> fits;
  auto spectra = ref::fixture("mock-spectra.txt");
  Matrix data(2);
  while (spectra >> data(0, 0) >> data(1, 0) >> data(1, 1)) {
    data(0, 1) = data(1, 0);
    fits.push_back(ls::fit_band_amplitude(model, data, 256));
  }
  s.require("512 blinded count and shape sky spectra", fits.size() == 512);
  auto labels = ref::fixture("mock-reveal.txt");
  int covered = 0;
  double mean = 0, squared = 0;
  for (const auto& fit : fits) {
    double true_amplitude;
    if (!(labels >> true_amplitude)) throw std::runtime_error("missing mock label");
    if (fit.lower <= true_amplitude && true_amplitude <= fit.upper) ++covered;
    const double delta = fit.estimate / true_amplitude - 1;
    mean += delta;
    squared += delta * delta;
  }
  s.check("empirical 95% interval coverage minus nominal", covered / 512. - .95, .03);
  s.check("mean fractional amplitude bias", mean / 512, .012);
  s.check("amplitude rms vs 1/√256", std::sqrt(squared / 512) - 1. / 16, .008);
  s.require("reject a zero mode count", rejects([&] { ls::fit_band_amplitude(model, data, 0); }));
  s.require("reject a singular model", rejects([&] { ls::fit_band_amplitude(Matrix(2), data, 256); }));
  data(0, 1) = 1;
  s.require("reject an asymmetric cross spectrum", rejects([&] { ls::fit_band_amplitude(model, data, 256); }));
  data(1, 0) = 1;
  s.require("reject cross-power exceeding the auto-power bound", rejects([&] { ls::gaussian_band_covariance(data, 256); }));
}
}  // namespace

int main() {
  calx::verification::Suite s;
  const auto power = ref::history();
  const auto sky = ref::sky();
  sky_checks(s, sky, power);
  ideal_checks(s);
  mock_checks(s, sky.spectrum(300, power));
  return s.done();
}
