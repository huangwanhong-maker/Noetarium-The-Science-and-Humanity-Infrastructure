#include <array>
#include <cmath>
#include <complex>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <astronomy/gravitational_waves/calibration.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace astronomy::gravitational_waves;
using Complex = std::complex<double>;
using calx::verification::Suite;
using std::numbers::pi;
constexpr auto inf = std::numeric_limits<double>::infinity();

template<class F> bool rejects(F run) {
  try { run(); } catch (const std::logic_error&) { return true; }
  return false;
}

void response_checks(Suite& s) {
  const Calibration nominal;
  s.check("nominal unity including DC", std::abs(nominal(0) - 1.) + std::abs(nominal(1200) - 1.), 0);
  const Calibration shifted(1. / 4096);
  s.check("late by one sample at a four-sample period", std::abs(shifted(1024) - Complex(0, -1)), 2e-15);
  const Calibration curved({25, 100, 400}, {-.1, .1, .3}, {pi / 2, 3 * pi / 2, 5 * pi / 2});
  s.check("low knot", std::abs(curved(25) - Complex(0, .9)), 2e-15);
  s.check("interior knot", std::abs(curved(100) - Complex(0, -1.1)), 2e-15);
  s.check("high knot", std::abs(curved(400) - Complex(0, 1.3)), 2e-15);
  s.check("gain and unwrapped phase at geometric midpoint", std::abs(curved(50) + 1.), 2e-15);
  s.check("phase winds through two pi", std::abs(curved(200) - 1.2), 3e-15);
  const Calibration delayed({25., 400.}, {0, 0}, {0, 0}, 1. / 4096);
  s.check("clock slope uses physical frequency", std::abs(delayed(100) - shifted(100)), 1e-15);
  const Calibration boost({25., 400.}, {-.1, .3}, {.2, .6});
  const auto data = Calibration::from_data_correction({25., 400.}, {.9, 1.3}, {.2, .6}, 1. / 4096);
  s.check("invert after interpolation and add an independent delay",
          std::abs(data(100) * boost(100) - shifted(100)), 2e-15);

  // GWTC-1, GW170817, Hanford. Three adjacent median data correction nodes
  // from P1900040-v1. Reference complex numbers computed separately with cmath.
  const auto h1 = Calibration::from_data_correction({93.690871, 100.46165, 107.72173},
          {.99929038, .99940184, .99951671}, {-.0012601278, -.00066056089, -.000035201754});
  s.check("GW170817 H1 response at a reported frequency",
          std::abs(h1(100.46165) - Complex(1.0005982997086171, .0006609561995220417)), 1e-15);
  s.check("GW170817 H1 interpolated inverse at 100 Hz",
          std::abs(h1(100) - Complex(1.0006056391166969, .0007005625220670293)), 1e-15);
}

// Approximate a known single-pole low-pass transfer function across three
// decades, independently checking both magnitude and phase between knots.
double pole_error(int intervals) {
  std::vector<double> knots, amplitude, phase;
  for (int i = 0; i <= intervals; ++i) {
    const double f = 10 * std::pow(1000., double(i) / intervals);
    knots.push_back(f);
    amplitude.push_back(1 / std::hypot(1., f / 300) - 1);
    phase.push_back(-std::atan(f / 300));
  }
  const Calibration response(knots, amplitude, phase);
  double worst = 0;
  for (int i = 1; i < 1024; ++i) {
    const double f = 10 * std::pow(1000., i / 1024.);
    worst = std::max(worst, std::abs(response(f) * Complex(1, f / 300) - 1.));
  }
  return worst;
}

void likelihood_checks(Suite& s) {
  const Calibration low({20, 400}, {-.1, -.1}, {0, 0}), high({20, 400}, {.1, .1}, {0, 0});
  const CalibrationEnsemble draws({low, Calibration{}, high}, {2, 5, 3});
  s.check("normalized prior weights", draws.weights()[0] - .2, 1e-15);
  s.check("uniform probability by default", CalibrationEnsemble({low, high}).weights()[0] - .5, 0);
  // Whitened unit templates, a gain of 1.1, two independent bins, sigma 0.05.
  const auto evaluate = [](const Calibration& c) {
    const std::array<double, 2> f{60, 170};
    const std::array<Complex, 2> h{Complex(0, 1), Complex(.6, -.8)};
    double chi2 = 0;
    for (std::size_t i = 0; i < f.size(); ++i)
      chi2 += std::norm((1.1 * h[i] - c(f[i]) * h[i]) / .05);
    return -.5 * chi2;
  };
  s.check("injected detector gain maximizes the likelihood", evaluate(draws.curves()[2]), 0);
  const double exact = std::log(.2 * std::exp(-16.) + .5 * std::exp(-4.) + .3);
  s.check("marginalize one gain for the entire event", draws.log_marginal(evaluate) - exact, 1e-14);
  const auto independent = 2 * draws.log_marginal(evaluate);
  const auto common = draws.log_marginal([&](const Calibration& c) { return 2 * evaluate(c); });
  s.require("common and independent gains give distinct evidence", common > independent);
  s.check("precomputed, correlated network draws", calibration_log_marginal(
      std::array{-32., -8., 0.}, std::array{2., 5., 3.}) - common, 1e-14);
  s.check("large common log likelihood", calibration_log_marginal(std::array{1e4, 1e4}) - 1e4, 0);
  s.check("finite weights whose sum overflows", calibration_log_marginal(
      std::array{0., -inf}, std::array{1.e308, 1.e308}) + std::log(2.), 1e-14);
  s.check("rare but strongly favored response", calibration_log_marginal(
      std::array{1400., -inf}, std::array{1.e-300, 1.e300}) - (1400 - 600 * std::log(10.)), 5e-13);
  s.require("zero total likelihood remains impossible", calibration_log_marginal(std::array{-inf, -inf}) == -inf);
  const CalibrationEnsemble zero({low, Calibration{}}, {0, 1});
  s.check("a zero-weight curve is not queried outside its band",
          zero.log_marginal([](const Calibration& c) { return std::log(std::abs(c(1000))); }), 0);
}

void invalid_checks(Suite& s) {
  const Calibration c({20., 30.}, {0, 0}, {0, 0});
  s.require("no extrapolation", rejects([&]{ c(19); }) && rejects([&]{ c(31); }));
  s.require("invalid query frequency", rejects([]{ Calibration{}(-1); }) && rejects([]{ Calibration{}(inf); }));
  s.require("finite clock", rejects([]{ Calibration delay(inf); }));
  s.require("matched arrays", rejects([]{ Calibration bad({10, 20}, {0}, {0, 0}); }));
  s.require("strictly increasing frequency", rejects([]{ Calibration bad({10, 10}, {0, 0}, {0, 0}); }));
  s.require("positive frequency", rejects([]{ Calibration bad({0, 10}, {0, 0}, {0, 0}); }));
  s.require("positive gain", rejects([]{ Calibration bad({10, 20}, {-1., 0}, {0, 0}); }));
  s.require("finite phase", rejects([]{ Calibration bad({10, 20}, {0, 0}, {0, inf}); }));
  s.require("nonempty calibration prior", rejects([]{ CalibrationEnsemble bad({}); }));
  s.require("reject negative weight", rejects([&]{ CalibrationEnsemble bad({c, c}, {1, -1}); }));
  s.require("reject zero mass", rejects([]{ calibration_log_marginal(std::array{1.}, std::array{0.}); }));
  s.require("reject mismatched weights", rejects([]{ calibration_log_marginal(std::array{1., 2.}, std::array{1.}); }));
  s.require("reject divergent log likelihood", rejects([]{ calibration_log_marginal(std::array{inf}); }));
}
}  // namespace

int main() {
  Suite s;
  response_checks(s);
  const double coarse = pole_error(64), fine = pole_error(128);
  s.check("single-pole complex response relative error", fine, 4e-4);
  s.check("quadratic convergence in log-frequency spacing", coarse / fine - 4, .08);
  likelihood_checks(s);
  invalid_checks(s);
  return s.done();
}
