// Prior-predictive calibration for a finite sky and epoch model. The injections
// are explicit real Fourier sums plus time-domain Gaussian samples. Neither
// filtering nor the network likelihood is used to construct the signals.
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdio>
#include <numbers>
#include <numeric>
#include <random>
#include <vector>

#include <astronomy/gravitational_waves/coherent.hpp>
#include <calx/verification/check.hpp>

namespace {
namespace gw = astronomy::gravitational_waves;
using Complex = std::complex<double>;
using calx::verification::Suite;
using std::numbers::pi;

constexpr int samples = 512, trials = 384, side = 9, pixels = side * side;
constexpr double rate = 8192, epoch = -.5 * samples / rate, df = rate / samples;
constexpr double unit = 1e-22, cos_i = .55, psi = .43;
constexpr double step = .015, area_deg2 = step * step * (180 / pi) * (180 / pi);
constexpr std::array times{-.001, 0., .001};
constexpr std::array rms{1.1 * unit, unit, 1.4 * unit};
const std::array sites{gw::hanford(), gw::livingston(), gw::virgo()};

// Specify the normal variates as well as the engine for reproducible draws.
struct Draws {
  std::mt19937_64 engine{8120659};
  double uniform() { return (double(engine() >> 12) + .5) * 0x1p-52; }
  std::array<double, 2> normal_pair() {
    const double angle = 2 * pi * uniform();
    const auto pair = std::polar(std::sqrt(-2 * std::log(uniform())), angle);
    return {pair.real(), pair.imag()};
  }
};

// Equal steps in Earth-fixed longitude and sine of latitude give equal
// solid angles. The truth is drawn on the same *discrete* prior as the fit.
std::vector<gw::WeightedView> grid() {
  std::vector<gw::WeightedView> points;
  for (int i = 0; i < pixels; ++i) {
    const double phi = 4 + (i % side - side / 2) * step;
    const double z = -.2 + (i / side - side / 2) * step, r = std::sqrt(1 - z * z);
    const gw::Direction n{r * std::cos(phi), r * std::sin(phi), z};
    for (double t : times) points.push_back({{n, t, cos_i, psi}});
  }
  return points;
}

// Compute F+ + i Fx directly by contracting D with the complex polarization
// tensor (north + i east) ⊗ (north + i east) rotated through twice psi.
Complex response(const gw::Detector& detector, const gw::Direction& n) {
  const double phi = std::atan2(n[1], n[0]), c = std::cos(phi), s = std::sin(phi);
  const std::array basis{Complex(-n[2] * c, -s), Complex(-n[2] * s, c), Complex(std::hypot(n[0], n[1]))};
  Complex f{};
  for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j)
    f += detector.response[i][j] * basis[i] * basis[j];
  f *= std::polar(1., -2 * psi);
  return {(.5 + .5 * cos_i * cos_i) * f.real(), cos_i * f.imag()};
}

// Sixteen positive frequencies 48,64,...,288 Hz. The duration is exactly
// one Fourier period. The amplitude at one Mpc is constant in this band.
Complex waveform(double f) { return std::polar(unit, -.00012 * (f - 160) * (f - 160)); }
double norm_at_one(const gw::Direction& n) {
  double sum = 0;
  for (std::size_t i = 0; i < sites.size(); ++i)
    sum += std::norm(response(sites[i], n) * unit) / (2 * rms[i] * rms[i] / rate);
  return std::sqrt(4 * df * 16 * sum);
}

std::vector<gw::FilteredChannel> inject(gw::View truth, Complex amplitude, Draws* noise,
                                        bool first_site_only = false) {
  std::vector<gw::FilteredChannel> channels;
  for (std::size_t i = 0; i < sites.size(); ++i) {
    const auto& d = sites[i];
    const double delay = -std::inner_product(d.place.begin(), d.place.end(), truth.direction.begin(), 0.) / 299792458.;
    const auto gain = response(d, truth.direction) * amplitude;
    std::array<double, samples> strain{};
    if (noise) for (int j = 0; j < samples; j += 2) {
      const auto z = noise->normal_pair();
      strain[j] = rms[i] * z[0];
      strain[j+1] = rms[i] * z[1];
    }
    if (gain != Complex{} && (!first_site_only || i == 0)) for (int k = 3; k <= 18; ++k) {
      const double f = df * k;
      // Add both signs of frequency in a real inverse Fourier series.
      Complex phasor = 2 * df * gain * waveform(f) * std::polar(1., 2 * pi * f * (epoch - truth.time - delay));
      const auto advance = std::polar(1., 2 * pi * f / rate);
      for (double& x : strain) {
        x += phasor.real();
        phasor *= advance;
      }
    }
    const tyche::time_series::NoiseSpectrum psd{df, std::vector<double>(20, 2 * rms[i] * rms[i] / rate)};
    channels.push_back(gw::filter_channel(d, strain, epoch, rate, psd, 48, 288, waveform, {}, 0));
  }
  return channels;
}

// A finite region generally encloses more than the requested probability.
// Compare inclusion to the posterior mass actually covered by the whole pixels.
struct Region { double mass, area; bool includes; };
Region region(const gw::Posterior& posterior, int pixel, double level) {
  std::array<double, pixels> sky{};
  for (std::size_t j = 0; j < posterior.probability.size(); ++j)
    sky.at(j / times.size()) += posterior.probability[j];
  std::array<int, pixels> order{};
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(), [&](int a, int b){ return sky[a] > sky[b]; });
  Region result{};
  for (int i : order) {
    result.includes |= i == pixel;
    result.mass += sky[i];
    result.area += area_deg2;
    if (result.mass >= level) break;
  }
  return result;
}

void controls(Suite& s, const std::vector<gw::WeightedView>& prior, Draws& rng) {
  const auto centre = prior[prior.size() / 2].view;
  const double distance = norm_at_one(centre.direction) / 24;
  const auto source = std::polar(1 / distance, .8);
  const auto channels = inject(centre, source, nullptr);
  const auto clean = gw::coherent(channels, centre);
  s.check("noiseless HLV signal, expected coherent SNR", clean.snr / 24 - 1, 1e-4);
  s.check("noiseless distance", clean.distance / distance - 1, 1e-4);
  s.check("noiseless phase", clean.phase - .8, 1e-4);
  s.check("coherent signal leaves negligible residual", clean.residual_energy, 1e-5);
  const auto sky = gw::coherent_posterior(channels, prior, std::array{gw::DistanceBin{distance}});
  s.require("noiseless sky and geocentric epoch", sky.maximum == prior.size() / 2);
  const auto glitch = gw::coherent(inject(centre, source, nullptr, true), centre);
  s.require("one-site transient leaves a large network residual", glitch.residual_energy > 50);

  double power = 0, residual = 0;
  int exceed = 0;
  for (int i = 0; i < trials; ++i) {
    const auto null = gw::coherent(inject(centre, {}, &rng), centre);
    power += null.snr * null.snr;
    residual += null.residual_energy;
    if (null.snr * null.snr > -2 * std::log(.05)) ++exceed;
  }
  s.check("noise-only coherent energy, two degrees of freedom", power / trials - 2, .45);
  s.check("noise-only residual energy, four degrees of freedom", residual / trials - 4, .65);
  s.check("noise-only fixed-view 5% tail", double(exceed) / trials - .05, .045);
}

double coverage(Suite& s, const std::vector<gw::WeightedView>& prior, Draws& rng, double target) {
  // Fixed distance per ensemble. SNR is specified at the patch centre and
  // varies slightly across the patch with the antenna pattern.
  const double distance = norm_at_one(prior[prior.size()/2].view.direction) / target;
  const std::array distances{gw::DistanceBin{distance}};
  double area = 0, unconditioned = 0, mass50 = 0, mass90 = 0, residual = 0;
  int hits50 = 0, hits90 = 0, epoch_hits = 0;
  for (int i = 0; i < trials; ++i) {
    const auto j = static_cast<std::size_t>(rng.uniform() * prior.size());
    const int pixel = static_cast<int>(j / times.size());
    const auto truth = prior[j].view;
    const auto channels = inject(truth, std::polar(1 / distance, 2 * pi * rng.uniform()), &rng);
    residual += gw::coherent(channels, truth).residual_energy;
    constexpr double lag = .017, sigma = .00045;
    const gw::TimedCounterpart clock{truth.time + lag + sigma * rng.normal_pair()[0], lag, sigma};
    const auto post = gw::coherent_posterior(channels, prior, distances, clock);
    const auto inner = region(post, pixel, .5), outer = region(post, pixel, .9);
    hits50 += inner.includes;
    hits90 += outer.includes;
    mass50 += inner.mass;
    mass90 += outer.mass;
    area += outer.area;
    epoch_hits += (post.maximum % times.size() == j % times.size());
    if (target == 3)
      unconditioned += region(gw::coherent_posterior(channels, prior, distances), pixel, .9).area;
  }
  std::printf("SNR %.0f, %d draws, sky hits %d/%.1f and %d/%.1f expected, mean 90%% area %.3f deg², correct epoch %d\n",
              target, trials, hits50, mass50, hits90, mass90, area / trials, epoch_hits);
  s.check("50% sky inclusion minus enclosed mass", (hits50 - mass50) / trials, .11);
  s.check("90% sky inclusion minus enclosed mass", (hits90 - mass90) / trials, .067);
  s.check("residual at injected sky and time retains four noise degrees of freedom", residual / trials - 4, .65);
  s.require("timed posterior maximum recovers the injected epoch", epoch_hits > .68 * trials);
  if (target == 3) {
    std::printf("Weak signals without counterpart timing, mean 90%% area %.3f deg²\n", unconditioned / trials);
    s.require("independent timing reduces mean sky area at weak SNR", area < unconditioned);
  }
  return area / trials;
}
}  // namespace

int main() {
  Suite s;
  Draws rng;
  const auto prior = grid();
  controls(s, prior, rng);
  const double low = coverage(s, prior, rng, 3);
  const double medium = coverage(s, prior, rng, 8);
  const double high = coverage(s, prior, rng, 18);
  s.require("90% sky areas decrease with signal strength", low > medium && medium > high);
  return s.done();
}
