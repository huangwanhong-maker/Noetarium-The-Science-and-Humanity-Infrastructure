#include <astronomy/spectroscopy/velocity.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <limits>
#include <numbers>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace sp = astronomy::spectroscopy;
using calx::verification::Suite;
using Vec = std::vector<double>;

namespace {
constexpr double light = 299792458.;
constexpr double rest_nm = 500.;
double wavelength(double x) { return rest_nm * std::exp(x / light); }

struct Line { double depth, centre, sigma; };
constexpr Line lines[] = {{.28,-21320,1340}, {.47,-12700,2540}, {.23,-9970,1050}, {.60,-1650,1580},
                          {.34, 8290,1850}, {.25,10630,1260}, {.17,17800,1840}, {.53,23170,1930}};

// Independent injection model. Convolving an intrinsic Gaussian with the
// instrument adds variances and conserves area. Integrate the broadened
// Gaussian exactly over a detector pixel using the normal CDF.
double signal(double x, double width, double resolution = 0) {
  double value = 1;
  for (auto line : lines) {
    const double instrumental = resolution > 0 ? light / (2.3548200450309493 * resolution) : 0;
    const double sigma = std::hypot(line.sigma, instrumental), t = (x - line.centre) / sigma;
    if (width == 0) value -= line.depth * line.sigma / sigma * std::exp(-.5 * t*t);
    else {
      const double half = width / (2 * sigma);
      value -= line.depth * line.sigma * std::sqrt(std::numbers::pi / 2) / width *
          (std::erf((t+half) / std::sqrt(2.)) - std::erf((t-half) / std::sqrt(2.)));
    }
  }
  return value;
}

sp::SpectralTemplate make_template(double resolution) {
  Vec wave, flux;
  for (int x = -80000; x <= 80000; x += 100) {
    wave.push_back(wavelength(x));
    flux.push_back(signal(x,0));
  }
  return {wave, flux, resolution};
}

void spectrum(Suite& s) {
  s.check("longitudinal redshift", sp::wavelength_factor(.6 * light) - 2, 1e-14);
  s.check("inverse redshift", sp::wavelength_factor(-.6 * light) - .5, 1e-14);
  double worst = 0;
  for (double r : {42000.,115000.}) {
    const auto model = make_template(r);
    for (double v : {-14735.,17029.}) {
      const double factor = std::sqrt((light+v)/(light-v));
      for (double x = -30000; x < 30000; x += 257.3)
        for (double width : {0.,715.,1675.}) {
          const double predicted = model(wavelength(x)*factor, v, width);
          worst = std::max(worst, std::abs(predicted - signal(x,width,r)));
        }
    }
  }
  s.check("broadened, shifted, integrated blend vs normal CDF", worst, 2e-7, "relative flux");
  // Analytic cubic in x/scale. Test one-ulp half widths straddling a
  // knot late in the template, ordinary detector widths and many spans.
  constexpr double scale = 6e6;
  const auto cubic = [](double u) { return .7 + .04*u + .3*u*u*u; };
  Vec wave, flux;
  for (int i = 0; i <= 100; ++i) {
    wave.push_back(500 + .1*i);
    flux.push_back(cubic(light*std::log1p((wave.back()-500.)/500.)/scale));
  }
  const sp::SpectralTemplate polynomial(wave, flux);
  double integration = 0;
  for (double offset : {0., 1250.}) {
    const double x = polynomial.coordinate(wave[80]) + offset, u = x/scale;
    for (double width : {1e-9, 1e-8, .001, 10., 500., 1e6}) {
      const double expected = cubic(u) + .075*u*std::pow(width/scale,2);
      integration = std::max(integration, std::abs(polynomial.sample(x,width)-expected));
    }
  }
  s.check("local cubic pixel integrals across knots", integration, 2e-14);
  // Three independent bins. Only the central bin has absorption.
  const sp::NormalizedBin bins[] = {{499,500,1,.01}, {500,502,.5,.01}, {502,503,1,.01}};
  const auto m = sp::measure_line(bins);
  s.check("equivalent width", m.equivalent_width_nm - 1, 1e-14, "nm");
  s.check("first moment", m.centroid_nm - 501, 1e-14, "nm");
  s.check("integrated width error", m.width_sigma_nm - std::sqrt(.0006), 1e-14, "nm");
  s.check("centroid uncertainty", m.centroid_sigma_nm - .015 * std::sqrt(2.), 1e-14, "nm");
}

struct Noise {
  std::mt19937_64 generator{292619};
  double uniform() { return (double(generator() >> 12) + .5) * 0x1p-52; }
  double normal() { return std::sqrt(-2*std::log(uniform())) * std::cos(2*std::numbers::pi*uniform()); }
};

void inject(sp::Order& order, double r, double v, double snr, Noise* rng = nullptr) {
  order.pixels.clear();
  // Nonuniform, heteroscedastic samples with a permanently excluded blend.
  const double shift = light * .5 * std::log((light + v) / (light - v));
  for (int i = -32; i <= 32; ++i) {
    const double x = 950*i + 40*std::sin(std::numbers::pi * i / 4), t = x / 30400;
    const double width = 850 + 25 * std::cos(i), error = (1 + .25*t) / snr;
    const double continuum = 1.07 + .14*t - .07*(2*t*t - 1);
    const double flux = continuum * signal(x-shift, width, r) + (rng ? error*rng->normal() : 0.);
    const bool masked = i >= 11 && i <= 13;
    order.pixels.push_back({wavelength(x), masked ? std::numeric_limits<double>::quiet_NaN() : flux,
                           error, width, masked});
  }
}

void coverage(Suite& s, double r, double snr, Noise& rng, int trials = 512) {
  std::array<sp::Order,1> orders{{{make_template(r), {}, 2}}};
  inject(orders[0], r, -2531.18, snr);
  const sp::Search search{-10000,10000,1000,3.841458820694124};
  const auto best = sp::fit_velocity(orders, search);
  s.check("subpixel offset, independent noiseless model", best.velocity + 2531.18, .001, "m/s");
  s.require("fixed mask and parameter count", best.pixels == 62 && best.dof == 58 && best.orders[0].model.size() == 62);
  s.check("multiplicative continuum slope", best.orders[0].continuum.at(1) - .14, 5e-8);
  s.check("multiplicative curvature", best.orders[0].continuum.at(2) + .07, 5e-8);
  int covered = 0;
  double zsum = 0, z2sum = 0, chi2 = 0;
  for (int i = 0; i < trials; ++i) {
    const double truth = (2*rng.uniform() - 1) * 4500;
    inject(orders[0], r, truth, snr, &rng);
    const auto fit = sp::fit_velocity(orders, search);
    const auto& limits = fit.intervals.at(0);
    if (fit.intervals.size() != 1 || limits.low_clipped || limits.high_clipped)
      throw std::runtime_error("unexpected alias or clipped interval on resolved injection");
    covered += limits.low <= truth && truth <= limits.high;
    const double z = (fit.velocity - truth) * 3.919927969 / (limits.high - limits.low);
    zsum += z;
    z2sum += z*z;
    chi2 += fit.chi2 / double(fit.dof);
  }
  s.check("95% coverage count deviation in binomial SDs",
          (covered - trials*.95)/std::sqrt(trials*.95*.05), 4);
  s.check("standardized velocity bias", zsum/trials, .20);
  s.check("standardized velocity RMS", std::sqrt(z2sum/trials) - 1, .15);
  s.check("mean reduced chi-square", chi2/trials - 1, .05);
}

void aliases(Suite& s) {
  Vec wave, flux;
  const auto comb = [](double x) { return .8 + .16 * std::cos(x * std::numbers::pi / 10000); };
  for (int i = -80000; i <= 80000; i += 100) {
    wave.push_back(wavelength(i));
    flux.push_back(comb(i));
  }
  std::array<sp::Order,1> orders{{{{wave,flux}, {}, 0}}};
  for (int i = -30000; i <= 30000; i += 1000)
    orders[0].pixels.push_back({wavelength(i), comb(i-367), .003});
  const auto a = sp::fit_velocity(orders, {-25000,25000,1320});
  s.require("all three disjoint profile components retained", a.intervals.size() == 3);
  for (int i = -1; i <= 1; ++i) {
    const auto interval = a.intervals.at(static_cast<std::size_t>(i+1));
    const double v = light * std::tanh((367 + i*20000)/light);
    s.require("resolved alias contains its true velocity", interval.low < v && v < interval.high);
  }
  const auto b = sp::fit_velocity(orders, {-5000,200,1000});
  s.require("boundary optimum and censored interval", b.velocity == 200 && b.intervals.at(0).high_clipped);
  const auto d = sp::fit_velocity(orders, {-5000,420,1000});
  s.check("interior solution next to edge", d.velocity - 367, .001, "m/s");
}

void harps(Suite& s) {
  std::ifstream in(std::string(SPECTROSCOPY_FIXTURES) + "/harps.txt");
  std::string line;
  for (int i = 0; i < 3; ++i) std::getline(in, line);
  double ref = 0, august = 0, july = 0, scipy_a = 0, scipy_b = 0;
  in >> ref >> august >> july >> scipy_a >> scipy_b;
  std::array<std::vector<sp::Order>, 2> epochs;
  for (double origin : {500.,510.}) {
    Vec wave;
    std::array<Vec,3> flux;
    for (int i = -12; i < 3012; ++i) {
      wave.push_back(origin + .001 * i);
      for (auto& f : flux) {
        double adu = 0;
        if (!(in >> adu)) throw std::runtime_error("missing or invalid HARPS window");
        f.push_back(adu);
      }
    }
    for (std::size_t j = 0; j < epochs.size(); ++j) {
      sp::Order order{{wave,flux[0]}, {}, 2};
      auto sorted = flux[j+1];
      std::sort(sorted.begin(), sorted.end());
      const auto mid = sorted.size()/2;
      const double scale = .5*(sorted[mid]+sorted[(sorted.size()-1)/2]); // NumPy median of the padded window
      for (std::size_t i = 12; i < 3012; ++i)
        order.pixels.push_back({wave[i],flux[j+1][i]/scale,1});
      epochs[j].push_back(std::move(order));
    }
  }
  const auto a = sp::fit_velocity(epochs[0], {-1000,1000,100});
  const auto b = sp::fit_velocity(epochs[1], {-1000,1000,100});
  s.require("HARPS multi-window fit", a.orders.size() == 2 && b.pixels == 6000 && b.dof == 5993);
  s.check("HD 189733 Aug minus Sep vs HARPS mask", a.velocity - (august-ref), 25, "m/s");
  s.check("HD 189733 Jul minus Sep vs HARPS mask", b.velocity - (july-ref), 25, "m/s");
  s.check("HARPS August relative velocity vs SciPy", a.velocity - scipy_a, .002, "m/s");
  s.check("HARPS July relative velocity vs SciPy", b.velocity - scipy_b, .002, "m/s");
}

bool rejects(auto f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

void validation(Suite& s) {
  const Vec flat{1,1,1,1};
  s.require("invalid wavelengths", rejects([&]{ sp::SpectralTemplate t({1,2,2,3},flat); }));
  s.require("negative resolution", rejects([&]{ sp::SpectralTemplate t({1,2,3,4},flat,-1); }));
  s.require("subluminal velocity required", rejects([&]{ sp::wavelength_factor(light); }));
  std::array<sp::Order,1> o{{{{{499,500,501,502},flat}, {}, 2}}};
  inject(o[0], 42000, 0, 100);
  s.require("zero Doppler information", rejects([&]{ sp::fit_velocity(o, {-20000,20000,1000}); }));
  s.require("insufficient template margin", rejects([&]{ sp::fit_velocity(o, {-2e6,2e6,1e5}); }));
  s.require("zero velocity step", rejects([&]{ sp::fit_velocity(o, {-1,1,0}); }));
  o[0].pixels[0].sigma = 0;
  s.require("nonpositive active uncertainty", rejects([&]{ sp::fit_velocity(o, {-1,1,.2}); }));
  Vec w;
  for (int i = 0; i <= 100; ++i) w.push_back(500 + .1*i);
  for (double resolving_power : {0., 115000.}) {
    std::array<sp::Order,1> featureless{{{{w, Vec(w.size(),.73),resolving_power}, {}, 0}}};
    auto& order = featureless.front();
    for (int i = 1; i <= 95; ++i) order.pixels.push_back({w[i],.73+.001*std::sin(i),.001,500.});
    s.check("constant template over a narrow pixel at a knot", order.spectrum(w[80],0.,1e-9)-.73, 0.);
    s.require("no Doppler information in a nonunit constant template with noisy pixels",
              rejects([&] { sp::fit_velocity(featureless, {-1000,1000,100}); }));
    s.require("constant template still enforces pixel support",
              rejects([&] { order.spectrum(w.front(),0.,500.); }));
  }
}
}  // namespace

int main(int argc, char** argv) {
  Suite s;
  spectrum(s);
  Noise rng;
  if (argc == 2 && std::string(argv[1]) == "--extended") {
    coverage(s, 42000, 50, rng, 8192);
    return s.done();
  }
  for (double r : {42000.,115000.})
    for (double snr : {50.,200.}) coverage(s, r, snr, rng);
  aliases(s);
  harps(s);
  validation(s);
  return s.done();
}
