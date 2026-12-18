#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <numeric>
#include <stdexcept>
#include <vector>

#include <astronomy/gravitational_waves/pulsar_timing.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace astronomy::gravitational_waves::pta;
using calx::verification::Suite;
using Vec=std::vector<double>;

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

void reference(Suite& s) {
  std::array<Pulsar,2> data{};
  data[0].direction={1,0,0};
  data[1].direction={0,1,0};
  data[0].intrinsic={9e-16,3};
  for (int i=0; i<2; ++i) for (int j=0; j<7; ++j) {
    data[i].arrivals.push_back({year*(.98*j+.012*j*j+.07*i),
        1.8e-7*std::sin(1.3*j+i),1e-7*(1+.024*(j+2*i))});
  }
  const std::array processes{Process{{2.3e-15}},Process{{1.8e-15,2},Correlation::clock}};
  const TimingArray timing(data,8*year,4);
  s.require("three spin parameters removed per pulsar",timing.dof()==8);
  const double logp=timing.log_likelihood(processes);
  s.check("direct time-domain covariance and SciPy SVD reference",logp+11.875024272548423,1e-11);
  const auto mono=timing.covariance(std::array{Process{{1e-14},Correlation::clock}});
  const auto dipole=timing.covariance(std::array{Process{{1e-14},Correlation::dipole}});
  s.require("orthogonal directions isolate clock and ephemeris",dipole(1,6)==0 && mono(1,6)!=0);
  for (int i=0; i<2; ++i) for (auto& a : data[i].arrivals) {
    const double x=a.time/year;
    a.residual+=1e-6*(.4*x*x-(2+i)*x-3.);
    a.time+=1.2e9;
  }
  std::reverse(data[1].arrivals.begin(),data[1].arrivals.end());
  s.check("invariance to spin offsets, global epoch and ordering",
          TimingArray(data,8*year,4).log_likelihood(processes)-logp,1e-10);
  s.require("span must cover array",rejects([&]{TimingArray(data,year,4);}));
  for (auto& a : data[0].arrivals) a.time=data[0].arrivals.front().time;
  s.require("rank-deficient timing model",rejects([&]{TimingArray(data,8*year,4);}));
  s.require("invalid amplitude",rejects([]{PowerLaw{-1}.residual_rms(1.,1.);}));
}

void injections(Suite& s) {
  // Two distinct pulsars in the same direction. Their tensor correlation
  // is exactly 1/2. Generate independent sine/cosine draws before any fit.
  constexpr int draws=384;
  constexpr double amp=5e-15, baseline=12*year;
  double d_tensor=0, d_null=0, reduced=0;
  for (int kind=0; kind<2; ++kind) for (int run=0; run<draws; ++run) {
    calx::random::Stream rng(3968,kind,run,0);
    std::array<Pulsar,2> data{};
    for (int i=0; i<2; ++i) {
      data[i].direction={1,0,0};
      for (int j=0; j<16; ++j) {
        const double t=(j+.2*i+.02*(j%3))*baseline/16;
        data[i].arrivals.push_back({t,3e-8*rng.normal(),3e-8});
      }
    }
    const double corr=kind ? .5 : 0;
    for (int j=1; j<=4; ++j) {
      const double h=amp*std::pow(j*year/baseline,-2./3);
      const double stddev=h/std::sqrt(12*pi*pi*std::pow(j/baseline,3)*baseline);
      for (int m=0; m<2; ++m) {
        const double u=rng.normal(), v=rng.normal();
        const double coeff[2]{u,corr*u+std::sqrt(1-corr*corr)*v};
        for (int i=0; i<2; ++i) for (auto& a : data[i].arrivals) {
          const double x=2*pi*j*a.time/baseline;
          a.residual+=stddev*coeff[i]*(m ? std::sin(x) : std::cos(x));
        }
      }
    }
    const TimingArray timing(data,baseline,4);
    const double diff=timing.log_likelihood(PowerLaw{amp})-timing.log_likelihood(PowerLaw{amp},Correlation::independent);
    (kind ? d_tensor : d_null)+=diff;
    const auto c=timing.covariance(std::array{Process{{amp},kind ? Correlation::tensor : Correlation::independent}});
    const auto y=timing.projected();
    const auto x=calx::linalg::cholesky_solve(calx::linalg::cholesky(c),y);
    reduced+=std::inner_product(x.begin(),x.end(),y.begin(),0.)/timing.dof();
  }
  s.check("injected reduced chi-square under the generating model",reduced/(2*draws)-1,.05);
  s.require("tensor injections prefer HD on average",d_tensor/draws>.25);
  s.require("independent injections reverse the average preference",d_null/draws<-.25);
}

void compressed(Suite& s) {
  const FreeSpectrum spectrum({1e-8,2e-8},1e-8,{-9,-8,-6},{{-3,0,-2},{-2,-1,-3}});
  s.check("interpolate in log RMS",spectrum.log_likelihood(std::array{-8.25,-7.})+2.75,1e-12);
  s.check("closed upper support endpoint",spectrum.log_likelihood(std::array{-6.})+2,1e-12);
  s.require("no unsupported extrapolation",std::isinf(spectrum.log_likelihood(std::array{-9.1})));
  const auto [low,high]=spectrum.supported_log10_amplitude(2.,2);
  s.check("intersection of frequency support",high-low-3+std::log10(2.),1e-12);
  s.require("no posterior without grid support",rejects([&]{power_law_grid(spectrum,std::array{1.},std::array{2.},2);}));
  s.require("malformed bin count",rejects([&]{spectrum.log_likelihood(PowerLaw{1e-14},3);}));

  // A narrow but continuous likelihood. Coarse grid posterior mass alone
  // cannot distinguish any of the requested quantiles around the peak.
  const double f=1e-8, a=PowerLaw{1e-15}.log10_rms(f,f);
  const FreeSpectrum narrow({f},f,{a-.01,a+.01},{{0.,0.}});
  const auto fixed=std::array{13./3};
  const auto coarse=power_law_grid(narrow,std::array{-16.,-15.,-14.},fixed,1);
  s.require("unresolved posterior with one populated amplitude cell",
            coarse.amplitude_mass==Vec{0.,1.,0.} &&
            rejects([&]{coarse.quantile_log10_amplitude(.05);}) &&
            rejects([&]{coarse.quantile_log10_amplitude(.5);}) &&
            rejects([&]{coarse.quantile_log10_amplitude(.95);}));
  s.check("deliberately fixed slope remains fixed",coarse.quantile_gamma(.05)-fixed[0],0.);
  s.require("continuous likelihood inside and outside narrow support",
            narrow.log_likelihood(PowerLaw{std::pow(10.,-14.995)},1)==0. &&
            std::isinf(narrow.log_likelihood(PowerLaw{std::pow(10.,-14.98)},1)));
  Vec centers;
  for (int i=-110; i<110; ++i) centers.push_back(-15.+(i+.5)*.0001);
  const auto fine=power_law_grid(narrow,centers,fixed,1);
  s.check("refined uniform lower quantile",fine.quantile_log10_amplitude(.05)+15.009,1e-12);
  s.check("refined uniform upper quantile",fine.quantile_log10_amplitude(.95)+14.991,1e-12);
  s.require("quantile endpoints omit empty margins",
            fine.quantile_log10_amplitude(0.)==centers[10] &&
            fine.quantile_log10_amplitude(1.)==centers[209]);
  s.require("unbracketed tails require refinement",
            rejects([&]{fine.quantile_log10_amplitude(.001);}) &&
            rejects([&]{fine.quantile_log10_amplitude(.999);}));
  auto gap=coarse;
  gap.amplitude_mass={.5,0.,.5};
  s.require("no interpolation across a zero-mass gap",rejects([&]{gap.quantile_log10_amplitude(.5);}));
}

void nanograv(Suite& s) {
#ifdef SCIENCE_DATA
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto path=std::filesystem::path(override_cache ? override_cache : SCIENCE_DATA)/"nanograv-15yr"/"hd.txt";
#else
  const std::filesystem::path path;
#endif
  if (path.empty() || !std::filesystem::exists(path)) {
    std::puts("skipped optional NANOGrav 15-year data, run extract_nanograv.py after acquisition");
    return;
  }
  const auto data=FreeSpectrum::read(path.string());
  s.require("corrected 30-mode NANOGrav product",data.frequencies().size()==30);
  s.check("NANOGrav Fourier span",1/data.width()/year-16.029777268872294,1e-10,"yr");
  Vec a(601), g(351);
  for (int j=0; j<=600; ++j) a[j]=-16+.005*j;
  for (int j=0; j<=350; ++j) g[j]=.02*j;
  constexpr double slope=13./3;
  const auto fixed=power_law_grid(data,a,std::array{slope},14);
  s.check("14-bin log density at best grid point",fixed.maximum_log_likelihood+3.547123641125,1e-9);
  s.check("fixed slope mean log10 A vs independent NumPy",fixed.mean_log10_amplitude+14.635968127169,1e-9);
  s.check("median amplitude vs 2023 direct timing analysis",std::pow(10.,15+fixed.quantile_log10_amplitude(.5))-2.4,.25,"1e-15");
  s.check("fixed slope lower 5th percentile",fixed.quantile_log10_amplitude(.05)+14.73952353,1e-7);
  s.check("fixed slope upper 95th percentile",fixed.quantile_log10_amplitude(.95)+14.53383508,1e-7);
  const auto fit=power_law_grid(data,a,g,14);
  s.check("free slope mean log10 A vs independent NumPy",fit.mean_log10_amplitude+14.204531677683,1e-9);
  s.check("mean residual spectral slope",fit.mean_gamma-3.256334075768,1e-9);
  s.check("free slope median",fit.quantile_gamma(.5)-3.25016693,1e-7);
  s.check("normalized posterior",std::accumulate(fit.gamma_mass.begin(),fit.gamma_mass.end(),0.)-1.,1e-10);
  s.require("30-mode support cuts through fixed-slope posterior",
            data.supported_log10_amplitude(slope,30).first>fixed.mean_log10_amplitude);
  const auto coarse=power_law_grid(data,a,std::array{slope},5);
  s.check("five-bin sensitivity check",coarse.mean_log10_amplitude+14.669479363226,1e-9);
}
}  // namespace

int main() {
  Suite s;
  reference(s);
  injections(s);
  compressed(s);
  nanograv(s);
  return s.done();
}
