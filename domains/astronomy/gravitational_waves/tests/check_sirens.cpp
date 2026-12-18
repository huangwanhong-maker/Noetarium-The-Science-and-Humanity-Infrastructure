#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <vector>

#include <astronomy/gravitational_waves/sirens.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace astronomy::gravitational_waves;
using namespace physis::gravitation;
using calx::verification::Suite;
constexpr double c = 299792.458;

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

std::vector<double> grid(double lower, double step, int intervals) {
  std::vector<double> values;
  for (int i = 0; i <= intervals; ++i) values.push_back(lower + step*i);
  return values;
}

void elementary(Suite& s) {
  const auto population = SirenPopulation::euclidean(30000, 150);
  s.check("volume-limited fraction", population.selection(100) - .125, 1e-15);
  s.check("complete Euclidean sample", population.selection(300) - 1., 0);
  s.check("intrinsic horizon excludes source from numerator", population.source(160,70).density, 0);
  const std::array events{SirenEvent::volume_prior({3000, 160}, std::array{40., 46.})};
  const auto h = grid(30, .25, 280);
  const auto p = hubble_posterior(population, events, h, {}, HubblePrior::uniform);
  double worst = 0;
  auto exact = [](double x) {
    return std::exp(-.5*std::pow((40*x-3000)/160, 2)) + std::exp(-.5*std::pow((46*x-3000)/160, 2));
  };
  for (std::size_t i = 0; i < h.size(); ++i)
    worst = std::max(worst, std::abs(p.density[i]/p.density[180] - exact(h[i])/exact(h[180])));
  s.check("distance prior, Jacobian and selection cancel in the Euclidean limit", worst, 2e-13);
  const std::array weighted{SirenEvent({3000,160}, {{40.,0.,1./1600}, {46.,0.,1./2116}})};
  const auto alternate = hubble_posterior(population, weighted, h, {}, HubblePrior::uniform);
  s.check("equivalent PE prior after importance weighting", alternate.quantile(.7)-p.quantile(.7), 1e-10);
  const auto flow = HostVelocity::corrected(3327,72,310,150);
  s.check("additive host flow", flow.mean-3017., 0);
  s.check("independent velocity errors", flow.sigma-std::hypot(72.,150.), 1e-12);
  const auto measured = SirenEvent::log_distance(flow, 39., .14, 256);
  const auto sampled = SirenEvent::from_log_likelihood(flow,grid(1.,.025,4400),[](double d) {
    return 12000. - .5*std::pow(std::log(d/39.)/.14,2);
  });
  const auto ratio = [&](const SirenEvent& event) {
    return event.reweight(population,75.).log_integral - event.reweight(population,62.).log_integral;
  };
  s.check("direct GW log likelihood vs log-distance posterior", ratio(sampled)-ratio(measured), 1e-9);
  const std::array one{SirenEvent::volume_prior({3000,160}, std::array{40.})};
  const auto shifted = hubble_posterior(population, one, h, std::array{SharedGain{1.2}}, HubblePrior::uniform);
  s.check("a common 20 percent gain shifts modal H0 by its reciprocal", shifted.mode() - 62.5, 1e-12);
  s.check("one posterior draw is flagged by effective size", shifted.minimum_effective_draws.front() - 1., 0);
  const HubblePosterior triangular{{20.,25.,40.},{0.,.1,0.},{}};
  s.check("inverse of integrated rising density", triangular.quantile(.0625)-22.5, 1e-13);
  s.check("inverse of integrated falling density", triangular.quantile(.8125)-32.5, 1e-13);

  const auto dust = Universe(hubble_rate(73.), {matter(1.)});
  const auto complete = SirenPopulation::flrw(dust, .25, [](double) { return 1.; });
  const double z = .1234, r = 2*c*(1+z-std::sqrt(1+z))/70.;
  s.check("EdS redshift inversion and independence of reference H0", complete.source(r,70).velocity - c*z, 1e-7);
  s.check("complete FLRW population", complete.selection(70.)-1., 1e-14);
  const auto half = SirenPopulation::flrw(dust, .25, [](double) { return 1.; }, {}, [](double) {return .5;});
  s.check("independent counterpart selection in denominator", half.selection(70.)-.5, 1e-14);
  s.check("independent counterpart selection in numerator", half.source(r,70).density/complete.source(r,70).density-.5, 1e-14);
  s.require("bad distance rejected", rejects([] { SirenEvent::volume_prior({3000,160}, std::array{0.}); }));
  s.require("empty posterior rejected", rejects([] { SirenEvent({3000,160}, {}); }));
  s.require("zero uncertainty rejected", rejects([] { SirenEvent({3000,0}, {{30., 1.}}); }));
  s.require("zero calibration mass rejected", rejects([&] {
    hubble_posterior(population, events, h, std::array{SharedGain{1.,0.}});
  }));
  s.require("bad Hubble grid rejected", rejects([&] { hubble_posterior(population, events, std::array{70., 70.}); }));
  s.require("outside support rejected", rejects([&] {
    hubble_posterior(SirenPopulation::euclidean(30000, 1), events, h);
  }));
  s.require("bad selection rejected", rejects([&] {
    SirenPopulation::flrw(dust,.3,[](double) {return 1.1;}).selection(70);
  }));
}

void reference(Suite& s) {
#ifdef GW_FIXTURES
  const std::filesystem::path fixtures = GW_FIXTURES;
#else
  const auto fixtures = std::filesystem::path(__FILE__).parent_path() / "fixtures";
#endif
  std::ifstream f(fixtures/"siren_reference.txt");
  std::vector<double> h, pdf, first, second;
  double x,y,a,b;
  while (f >> x >> y >> a >> b) {
    h.push_back(x); pdf.push_back(y); first.push_back(a); second.push_back(b);
  }
  if (h.size() != 10) throw std::runtime_error("invalid siren reference file");
  auto survey = [](std::size_t n) {
    return SirenPopulation::flrw(
        Universe(hubble_rate(67.), {matter(.31), cosmological_constant(.61)}), .45,
        [](double d) { return .5*std::erfc(std::log(d/850.)/(.2*std::sqrt(2.))); },
        [](double z) { return std::pow(1 + z, 1.7); }, [](double z) { return std::exp(-1.5*z); }, n);
  };
  const auto population = survey(512);
  const std::array gains{SharedGain{.965,.35}, SharedGain{1.04,.65}};
  auto observations = [](std::size_t n) {
    return std::array{SirenEvent::log_distance({30200.,2100.},410.,.2,n),
                      SirenEvent::log_distance({49200.,2400.},790.,.2,n)};
  };
  const auto fit = hubble_posterior(population, observations(256), h, gains);
  const auto finer = hubble_posterior(survey(1024), observations(512), h, gains);
  double selection = 0, worst = 0, change = 0;
  for (std::size_t i = 0; i < h.size(); ++i) {
    selection = std::max({selection, std::abs(population.selection(h[i], .965) / first[i] - 1.),
                          std::abs(population.selection(h[i], 1.04) / second[i] - 1.)});
    worst = std::max(worst, std::abs(fit.density[i]/pdf[i] - 1.));
    change = std::max(change, std::abs(fit.density[i]/finer.density[i] - 1.));
  }
  s.check("Astropy curved FLRW detection fractions, relative", selection, 1e-7);
  s.check("SciPy direct redshift integrals with shared gain, relative", worst, 1e-6);
  s.check("doubling selection and event quadrature orders, relative", change, 1e-6);
}

void coverage(Suite& s) {
  // Prior-predictive experiment at fixed detected count. Generate the observed
  // log distance and select on that same noisy datum. Use analytic EdS distances.
  constexpr int trials = 256;
  const Universe dust(hubble_rate(70), {matter(1.)});
  constexpr double sigma = .16, maximum_z = .07, threshold = 130;
  const auto pop = SirenPopulation::flrw(dust, maximum_z, [](double d) {
    return .5*std::erfc(std::log(d/threshold)/(sigma*std::sqrt(2.)));
  }, {}, {}, 128);
  const auto h = grid(50.,1.,40);
  const std::array gains{SharedGain{.97,.6}, SharedGain{1.06,.4}};
  int inner = 0, outer = 0;
  double bias = 0;
  for (int i = 0; i < trials; ++i) {
    calx::random::Stream random(41172,i,0,0);
    const double truth = random.uniform(50.,90.);
    const double gain = random.uniform() < .6 ? .97 : 1.06;
    std::vector<SirenEvent> catalog;
    while (catalog.size() < 6) {
      // Proposal p(z) proportional to z². Accept with the observer-frame volume weight.
      const double z = maximum_z * std::cbrt(random.uniform());
      const double dm = 2*(1-1/std::sqrt(1+z));
      if (random.uniform() > (dm/z)*(dm/z)/std::pow(1+z,2.5)) continue;
      const double nominal = c * (1+z)*dm/(truth*gain);
      const double observation = nominal*std::exp(sigma*random.normal());
      if (observation > threshold) continue;
      catalog.push_back(SirenEvent::log_distance({c*z + 550*random.normal(),550}, observation, sigma, 96));
    }
    const auto posterior = hubble_posterior(pop, catalog, h, gains, HubblePrior::uniform);
    inner += truth >= posterior.quantile(.16) && truth <= posterior.quantile(.84);
    outer += truth >= posterior.quantile(.025) && truth <= posterior.quantile(.975);
    double mean = 0;
    for (std::size_t j = 1; j < h.size(); ++j)
      mean += .5*(h[j]*posterior.density[j] + h[j-1]*posterior.density[j-1]);
    bias += mean-truth;
  }
  s.check("selected-catalog 68 percent coverage minus nominal", double(inner)/trials - .68, .095);
  s.check("selected-catalog 95 percent coverage minus nominal", double(outer)/trials - .95, .047);
  s.check("prior predictive posterior-mean error", bias/trials, 1.25, "km/s/Mpc");
}

void gw170817(Suite& s) {
  std::filesystem::path path;
#ifdef SCIENCE_DATA
  path = std::filesystem::path(SCIENCE_DATA) / "gw170817-low-spin" / "distances.txt";
#endif
  if (const char* override_path = std::getenv("GW170817_LOW_SPIN")) path = override_path;
  if (path.empty() || !exists(path)) {
    std::puts("skipped GW170817 posterior, fetch gw170817-low-spin and run extract_gw170817.py");
    return;
  }
  std::ifstream f(path);
  std::vector<double> distances;
  double x;
  while (f >> x) distances.push_back(x);
  s.require("published low-spin posterior draws", f.eof() && distances.size()==3952);
  const auto population = SirenPopulation::euclidean(30000,150);
  const std::array events{SirenEvent::volume_prior({3017,166}, distances)};
  const auto p = hubble_posterior(population, events, grid(20.,.1,1400));
  s.check("GW170817 MAP vs Abbott et al. 2019", p.mode()-70., .6, "km/s/Mpc");
  s.check("GW170817 median vs Euclidean distance convolution", p.quantile(.5)-77.85224, .001, "km/s/Mpc");
  s.require("effective posterior draws near mode", p.minimum_effective_draws[502] > 1700);
  // Independent of the equal-tailed summaries. Find the highest-density sets
  // by sorting equal-width grid cells and accumulating their probability.
  std::vector<std::pair<double,double>> cells;
  for (std::size_t j = 1; j < p.h0.size(); ++j)
    cells.emplace_back(.05*(p.density[j]+p.density[j-1]), .5*(p.h0[j]+p.h0[j-1]));
  std::sort(cells.rbegin(),cells.rend());
  double total = 0, low = 160, high = 20;
  for (auto [mass,h] : cells) {
    low = std::min(low,h);
    high = std::max(high,h);
    total += mass;
    if (total >= .683) break;
  }
  s.check("published 68.3 percent highest-density lower edge", low-62, 1.1, "km/s/Mpc");
  s.check("published 68.3 percent highest-density upper edge", high-89, 1.1, "km/s/Mpc");
}
}  // namespace

int main() {
  Suite s;
  elementary(s);
  reference(s);
  coverage(s);
  gw170817(s);
  return s.done();
}
