// Build the bank before generating follow-up light. A uniform star lets us
// inject through independent analytic circle overlap and a finer time integral.
#include <astronomy/astrometry/followup.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <cstdio>
#include <numbers>
#include <random>

namespace aa = astronomy::astrometry;
namespace tr = astronomy::transits;
using std::numbers::pi;
using Light = std::vector<aa::Photometry>;
using Bank = std::vector<aa::Companion>;
using Suite = calx::verification::Suite;

namespace {
const auto star = tr::Star::from_solar(.55, .5);
constexpr double period = 2.2 * tr::DAY, freq = 2 * pi / period;
constexpr double q = .001, radius = .038, impact = .4, node = .75, step = 900;
const double axis = std::cbrt(star.gm * (1 + q) / (freq * freq));
const double cosine = impact * star.radius / axis;
const aa::Companion orbit{period, pi / 2, 0, 0, cosine, node, q, radius};
const aa::FollowupOptions options{star, {0, 0}, 20, true};

bool rejects(auto f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

// Noiseless pre-epoch scans and RVs, with specified errors. Period, circularity,
// stellar parameters and a template radius are supplied independently.
Bank prior_bank(Suite& s) {
  const double parallax = 5e-7, reflex = axis * q / (1 + q);
  std::vector<aa::Scan> scans;
  for (int j = 0; j < 80; ++j) {
    const double t = -(j + 1) * 6.251 * tr::DAY, alpha = 1.37 * j;
    const double year = 2 * pi * t / (365.25 * tr::DAY);
    const aa::Tangent p{std::cos(year), .5 * std::sin(year)};
    const double x = -std::sin(freq * t), y = cosine * std::cos(freq * t);
    const double east = p.east - reflex / aa::au_m * (x * std::sin(node) + y * std::cos(node));
    const double north = p.north - reflex / aa::au_m * (x * std::cos(node) - y * std::sin(node));
    scans.push_back({t, alpha, p, parallax * (east * std::sin(alpha) + north * std::cos(alpha)), 2e-13});
  }
  const auto solution = aa::fit_scans(scans, aa::OrbitTrial{period, 0, 0});
  const auto& sky = *solution.orbit;
  const double c = std::cos(sky.inclination());
  const double astar = sky.semimajor_axis() / solution.parallax * aa::au_m;
  const double speed = freq * reflex * std::sqrt(1 - cosine * cosine);
  std::vector<aa::Velocity> rv;
  for (int i = 0; i < 32; ++i) {
    const double t = -period * (2 + i / 32.);
    rv.push_back({t, 113 - speed * std::sin(freq * t), 4 * step * freq * speed});
  }
  calx::linalg::Rectangular A(rv.size(), 3);
  std::vector<double> b;
  for (std::size_t i = 0; i < rv.size(); ++i) {
    const auto [t, v, sigma, group] = rv[i];
    A(i, 0) = 1 / sigma;
    A(i, 1) = std::cos(freq * t) / sigma;
    A(i, 2) = std::sin(freq * t) / sigma;
    b.push_back(v / sigma);
  }
  const auto fit = aa::detail::solve(A, b);
  const double lon = std::atan2(-fit.values[2], fit.values[1]);
  const double dl = std::sqrt(fit.covariance(1, 1)) / std::hypot(fit.values[1], fit.values[2]);
  const double omega = std::atan2(sky.G * std::sin(lon) - sky.B * std::cos(lon),
                                  sky.F * std::sin(lon) - sky.A * std::cos(lon));
  double lo = 0, hi = 1;
  for (int j = 0; j < 70; ++j) {
    const double mass = (lo + hi) / 2;
    const double a = std::cbrt(star.gm * (1 + mass) / (freq * freq));
    if (a * mass / (1 + mass) < astar) lo = mass;
    else hi = mass;
  }
  s.check("independent scan inclination cosine", c - cosine, 1e-9);
  s.check("independent scan mass ratio", lo - q, 1e-12);
  s.check("node from scans and RV", omega - node, 1e-10);
  s.check("RV prior timing error", dl / freq - step, 1e-8, "s");
  Bank trials;
  for (int i = -3; i <= 3; ++i) trials.push_back({period, lon - i * dl, 0, 0, c, omega, lo, radius});
  return trials;
}

void reference_cases(Suite& s) {
  const Light light{{-period / 4, 1.1, .003}, {0, 1.09, .002}, {period / 4, 1.1, .001}, {period / 2, 1.1, .003}};
  auto half = orbit, face_on = orbit;
  half.longitude -= pi;
  face_on.cos_i = 1;
  const aa::FollowupOptions flat{star, {0, 0}, 30, false};
  aa::TransitFollowup pair(light, Bank{orbit, half, face_on}, flat);
  const auto fit = pair.fit(light, 0);
  const double wa = 1 / (.002 * .002), wb = 1 / (.003 * .003), wt = wa + 2 * wb + 1e6;
  const double rho = -std::sqrt(wa * wb / ((wt - wa) * (wt - wb)));
  s.check("one in-transit datum against weighted baseline", fit.depth - .01, 1e-11);
  s.check("depth uncertainty includes fitted baseline", fit.sigma - std::sqrt(1 / wa + 1 / (wt - wa)), 1e-11);
  s.check("known trial correlation from a shared intercept", pair.correlation(0, 1) - rho, 1e-11);
  s.check("signed depth likelihood improvement", fit.null_chi_squared - fit.chi_squared - fit.z * fit.z, 1e-11);
  s.require("unobservable orbit skipped with index retained", pair.usable_trials() == 2 && !pair.observable(2) &&
            rejects([&] { pair.fit(light, 2); }));
  s.require("calibration required for a search", rejects([&] { pair.search(light); }));
  pair.calibrate(19999, 917);
  s.check("bivariate Gaussian probability of a positive maximum", pair.global_p(0) - (.75 - std::asin(rho) / (2 * pi)), .014);
  aa::TransitFollowup repeated(light, Bank{orbit, orbit, half}, flat);
  repeated.calibrate(19999, 917);
  s.check("duplicating a trial leaves the calibration unchanged", pair.global_p(.75) - repeated.global_p(.75), 0);
  s.check("Monte Carlo tail probability has a finite floor", pair.global_p(30) - .00005, 1e-16);
  s.require("negative depth remains a measurement", pair.fit(light, 1).depth < 0);
  s.require("no observable signal rejects the bank", rejects([&] { aa::TransitFollowup(light, Bank{face_on}, flat); }));
  auto altered = light;
  altered[0].exposure = 600;
  s.require("changed cadence cannot reuse calibration", rejects([&] { pair.search(altered); }));
  altered[0].sigma = 0;
  s.require("invalid errors rejected", rejects([&] { aa::TransitFollowup(altered, Bank{orbit}, flat); }));
  altered = light;
  altered[0].exposure = -2;
  s.require("negative exposure rejected", rejects([&] { aa::TransitFollowup(altered, Bank{orbit}, flat); }));
  s.require("insufficient null draws reported", rejects([&] { pair.simultaneous_radius(1e-6); }));
}

// Exact overlap of circles of radii 1 and radius on the near side of the orbit.
double blocked(double dt) {
  const double phase = freq * dt;
  const double z = std::hypot(axis / star.radius * std::sin(phase), impact * std::cos(phase));
  if (std::cos(phase) <= 0 || z >= 1 + radius) return 0;
  if (z <= 1 - radius) return radius * radius;
  const double a = (z * z + 1 - radius * radius) / (2 * z);
  return (std::acos(std::clamp(a, -1., 1.)) + radius * radius * std::acos(std::clamp((z - a) / radius, -1., 1.))
          - z * std::sqrt(std::max(0., 1 - a * a))) / pi;
}

double reference_loss(double t, double exposure) {
  const int n = static_cast<int>(exposure);  // one-second midpoint integration
  double loss = 0;
  for (int i = 0; i < n; ++i) loss += blocked(t + i + .5 - exposure / 2);
  return loss / n;
}

Light schedule(int cadence, double mag) {
  Light light;
  const double rate = 20000 * std::pow(10., -.4 * (mag - 10));
  for (std::size_t g = 0; g < 2; ++g) {
    const double centre = (g == 0 ? 17 : 49) * period;
    for (int i = 0; i < 21600 / cadence; ++i) {
      const double dt = (i + .5) * cadence - 10800;
      const double level = (g ? .998 : 1.003) + dt * (g ? -6e-8 : 8e-8);
      const double sky = g ? 280 : 200;
      const double sigma = std::sqrt((rate + sky) * cadence + 15 * 15) / (rate * cadence);
      light.push_back({centre + dt, level, sigma, static_cast<double>(cadence), g});
    }
  }
  return light;
}

void experiment(Suite& s, const Bank& trials, int cadence, int mag) {
  constexpr int repetitions = 1600;
  const auto blank = schedule(cadence, mag);
  aa::TransitFollowup bank(blank, trials, options);
  const std::uint64_t seed = static_cast<std::uint64_t>(cadence * 100 + mag);
  bank.calibrate(8191, 900000 + seed);
  const double simultaneous = bank.simultaneous_radius(.05);
  s.require("neighboring ephemerides correlated", bank.correlation(2, 3) > .5 && bank.correlation(2, 3) < .99);
  std::vector<Light> signals;
  std::vector<std::vector<double>> projections;
  for (int j = -3; j <= 3; ++j) {
    auto injected = blank;
    for (auto& p : injected) p.flux -= reference_loss(std::remainder(p.t, period) - j * step, p.exposure);
    signals.push_back(injected);
    projections.emplace_back();
    for (std::size_t k = 0; k < trials.size(); ++k) projections.back().push_back(bank.fit(injected, k).depth);
  }
  if (mag == 10 && cadence == 1800) {
    const auto perfect = bank.fit(signals[3], 3);
    s.check("integrated depth against analytic circle overlap", perfect.depth - radius * radius, 1e-7);
    s.check("fitted group intercept", perfect.baselines[1].flux - .998, 1e-7);
    s.check("fitted slope per second", perfect.baselines[0].slope - 8e-8, 1e-11);
    auto instant = signals[3];
    for (auto& p : instant) p.exposure = 0;
    const aa::TransitFollowup no_smear(instant, Bank{trials[3]}, options);
    s.require("ignoring the long exposure biases depth", std::abs(no_smear.fit(instant, 0).depth - radius * radius) > 2e-5);
  }

  std::mt19937_64 rng(seed);
  std::normal_distribution<double> gauss;
  std::uniform_int_distribution<std::size_t> hidden(0, trials.size() - 1);
  int fp = 0, naive = 0, covered = 0, selected = 0, detected = 0, recovered = 0;
  for (int r = 0; r < repetitions; ++r) {
    const auto truth = hidden(rng);
    auto null = blank, light = signals[truth];
    for (auto& p : null) p.flux += p.sigma * gauss(rng);
    for (auto& p : light) p.flux += p.sigma * gauss(rng);
    const auto test = bank.search(null);
    fp += test.global_p <= .05;
    naive += test.local_p <= .05;
    const auto search = bank.search(light);
    const auto fixed = bank.fit(light, truth);
    const auto& best = search.best;
    covered += std::abs(fixed.depth - radius * radius) <= 1.959964 * fixed.sigma;
    selected += std::abs(best.depth - projections[truth][best.trial]) <= simultaneous * best.sigma;
    detected += search.global_p <= .05;
    recovered += search.global_p <= .05 && best.trial == truth;
  }
  const auto fraction = [](int n) { return static_cast<double>(n) / repetitions; };
  std::printf("m=%d cadence=%d s, n=%d, naive=%d fp=%d coverage=%d selected=%d detected=%d recovered=%d\n",
              mag, cadence, repetitions, naive, fp, covered, selected, detected, recovered);
  s.check("global false alarm probability", fraction(fp) - .05, .025);
  s.require("local p alone overstates significance", naive > fp + 60);
  s.check("95 percent depth coverage at injected ephemeris", fraction(covered) - .95, .025);
  s.require("simultaneous interval covers winner's population projection", fraction(selected) > .93);
  if (mag == 10) s.require("bright transit recovered at the injected time", fraction(recovered) > .98);
  if (mag == 13) s.require("transition in photometric sensitivity", fraction(recovered) > .2 && fraction(recovered) < .98);
  if (mag == 15) s.require("faint transit often missed", fraction(recovered) < .2);
}
}  // namespace

int main() {
  Suite s;
  reference_cases(s);
  const auto trials = prior_bank(s);
  for (int cadence : {180, 1800})
    for (int mag : {10, 13, 15}) experiment(s, trials, cadence, mag);
  return s.done();
}
