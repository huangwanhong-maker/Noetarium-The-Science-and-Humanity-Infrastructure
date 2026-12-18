#include <astrochemistry/lines/observing.hpp>
#include <calx/verification/check.hpp>
#include <calx/optimisation/minimise.hpp>

#include <array>
#include <filesystem>
#include <iostream>

using namespace astrochemistry::lines;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}
int main() {
  calx::verification::Suite s;
  const auto model = cosmos::planck_2018();
  s.check("CMB at z=3", std::abs(cmb(3) - 10.902), 1e-13);
  s.require("nonphysical CMB inputs", rejects([] { cmb(-.2); }) && rejects([] { cmb(1, 0, 0); }));
  const auto omega = solid_angle(model, 2, 300);
  s.require("300 pc radius at z=2 in steradians", omega > 8.9e-14 && omega < 9.7e-14);
  s.check("projected disk scales with area", std::abs(solid_angle(model, 2, 600) / omega - 4), 1e-14);
  s.require("reject disk at observer", rejects([&] { solid_angle(model, 0, 1); }));
  Line l{115.27, 5, 30, escape_probability(5, Geometry::sphere), 100, 2, Geometry::sphere};
  // Integrate over independent chords rather than using beta analytically.
  const auto q = calx::quadrature::gauss_legendre(90);
  const auto direct = q.on(0, 1, [&](double x) { return -2 * x * l.thin_peak * std::expm1(-l.tau * x) / l.tau; });
  s.check("resolved brightness integral", std::abs(disk_mean(l) - direct), 1e-11);
  const auto nearby = observe(l, 0, omega), far = observe(l, 2, omega);
  s.check("redshifted frequency", std::abs(far.ghz * 3 / l.ghz - 1), 1e-14);
  s.check("observer frame temperature", std::abs(far.mean_kelvin * 3 / direct - 1), 1e-12);
  s.check("specific intensity over frequency cubed invariant", std::abs(nearby.peak_jy / far.peak_jy - 27), 1e-12);
  s.check("velocity integral uses same velocity scale", std::abs(nearby.integrated_jy_km_s / far.integrated_jy_km_s - 27),
          1e-11);
  l.geometry = Geometry::lvg_slab;
  auto slab = observe(l, 2, omega);
  s.check("uniform slab", std::abs(slab.central_kelvin - slab.mean_kelvin), 0);
  s.check("rectangular profile", std::abs(slab.integrated_jy_km_s / slab.peak_jy - 2), 1e-13);
  s.require("bad solid angle", rejects([&] { observe(l, 2, -1); }));

  std::ifstream f(std::string(LINE_FIXTURES) + "/co-temperatures.csv");
  std::string row;
  std::getline(f, row);
  std::vector<Thermometer> data;
  while (std::getline(f, row)) {
    std::replace(row.begin(), row.end(), ',', ' ');
    std::istringstream in(row);
    std::string id;
    Thermometer t;
    if (!(in >> id >> t.redshift >> t.temperature >> t.minus >> t.plus)) throw std::runtime_error("invalid thermometer");
    data.push_back(t);
  }
  s.require("five CO systems", data.size() == 5);
  const auto fit = fit_cooling(data);
  s.check("CO-only slope vs SciPy", std::abs(fit.beta + .0199549274406), 2e-8);
  s.check("profile lower vs SciPy", std::abs(fit.lower + .05149380221724), 1e-8);
  s.check("profile upper vs SciPy", std::abs(fit.upper - .01111847641884), 1e-8);
  s.check("chi squared vs SciPy", std::abs(fit.chi_squared - .45339743220017), 1e-10);
  s.require("unbracketed interval", rejects([&] { fit_cooling(data, 2.7255, -.03, .03); }));
  for (auto& t : data)
    t.temperature = cmb(t.redshift, .06);
  s.check("inject nonadiabatic slope", std::abs(fit_cooling(data).beta - .06), 2e-8);
  data.front().plus = 0;
  s.require("zero uncertainty", rejects([&] { fit_cooling(data); }));

  const auto narrow = fit_cooling(std::array{Thermometer{2.3, cmb(2.3, .123456789), 1e-10, 1e-10}});
  s.check("narrow cooling profile", narrow.chi_squared, 1e-7);
  s.require("resolved narrow profile", narrow.lower < narrow.beta && narrow.beta < narrow.upper);
  calx::linalg::Matrix singular(2);
  singular.a = {.01, .01, .01, .01};
  s.require("reject rank-one covariance despite roundoff", rejects([&] { Absorption bad({0, 1}, {13, 13.1}, singular); }));
  calx::linalg::Matrix cov(3);
  cov.a = {.01, .002, .002, .002, .01, .002, .002, .002, .01};
  Absorption sample({0, 1, 2}, {13, 13, 13}, cov);
  std::array<double, 3> p{.1, .1, .1};
  auto result = sample.profile(p);
  s.check("profile out total log column", std::abs(result.log10_column - 14), 1e-11);
  s.check("common variance survives averaging", std::abs(result.conditional_error - std::sqrt(.002 + .008 / 3)), 1e-13);
  auto test = Absorption({0, 1, 2}, {13, 13.1, 12.9}, cov).profile(p);
  s.check("orthogonal deviations use uncorrelated errors", std::abs(test.chi_squared - 2.5), 1e-12);
  cov(1, 0) = 0;
  s.require("reject asymmetric covariance", rejects([&] { Absorption bad({0, 1, 2}, {1, 2, 3}, cov); }));
  cov(1, 0) = .002;
  cov(1, 1) = 1e-5;
  s.require("reject indefinite covariance", rejects([&] { Absorption bad({0, 1, 2}, {1, 2, 3}, cov); }));

  const std::string path = std::string(SCIENCE_DATA) + "/lamda-co/co.dat";
  if (std::filesystem::exists(path)) {
    auto co = load_lamda(path);
    Cloud gas{60, {{2, 50}, {3, 20}}, 0, 2, cmb(2.3)};
    auto mock = solve(co, gas);
    auto y = mock.population;
    y.resize(4);
    for (double& v : y)
      v = 14.3 + std::log10(v);
    calx::linalg::Matrix errors(4);
    for (std::size_t i = 0; i < 4; ++i)
      errors(i, i) = 1e-4;
    Absorption data({0, 1, 2, 3}, y, errors);
    auto fitted = [&](Cloud c) {
      return calx::optimisation::brent_minimise([&](double t) { return data.at(co, c, t).chi_squared; }, 3., 15.).x;
    };
    s.check("recover collision-corrected radiation temperature", std::abs(fitted(gas) - gas.background), 1e-6);
    s.check("recover absolute log CO column", std::abs(data.at(co, gas, gas.background).log10_column - 14.3), 1e-10);
    auto dilute = gas;
    dilute.density.clear();
    const double bias = fitted(dilute) - gas.background;
    std::cout << "temperature bias neglecting collisions: " << bias << " K\n";
    s.require("omitting warm gas biases inferred radiation high", bias > .02);
  } else
    std::cout << "skipped: fetch lamda-co for absorption recovery\n";
  return s.done();
}
