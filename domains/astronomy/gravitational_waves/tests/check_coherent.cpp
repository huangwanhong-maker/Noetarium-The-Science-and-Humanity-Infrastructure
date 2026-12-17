#include "event.hpp"
#include <astronomy/gravitational_waves/tides.hpp>
#include <calx/verification/check.hpp>
#include <cstdio>

using namespace event;
template<class F> bool refuses(F f) {
  try {f();} catch (const std::logic_error&) {return true;} return false;
}

int main() {
  calx::verification::Suite s;
  // Phase marginalization against independent quadrature including SNR
  // large enough to overflow an unscaled I_0.
  for (double x:{0.,4.,100.,101.,1200.,10000.}) {
    const auto a=std::sqrt(x);
    const gw::Coherent m{a,a,0,1,0,a};
    double sum=0;
    for (int i=0;i<8192;++i) sum+=std::exp(x*(std::cos(2*pi*i/8192)-1));
    s.check("uniform phase integral",m.log_marginal_phase(1)-(0.5*x+std::log(sum/8192)),1e-10);
  }
  // Fractional delay interpolation on a sampled complex sinusoid.
  gw::FilteredChannel tone{gw::hanford(),-1,1024,1,{}};
  for (int i=0;i<2048;++i) tone.snr.push_back(std::polar(1.,2*pi*160*i/1024));
  double worst=0;
  for (int i=0;i<100;++i) {
    const double t=i/100000.;
    worst=std::max(worst,std::abs(tone.at(t)-std::polar(1.,2*pi*160*t)));
  }
  s.check("fractional arrival, complex strain",worst,6e-5);
  s.require("reject wrapped times",refuses([&]{tone.at(-0.99998);}) && refuses([&]{tone.at(1.);}));
  std::vector<double> zero(2048);
  ts::NoiseSpectrum white{1,std::vector<double>(513,1e-44)};
  const auto inspiral=gw::TaylorF2(1.4,1.4,0.,0.,410.,410.);
  auto filtered=[&](gw::Detector site,const gw::Calibration& c={}) {
    return gw::filter_channel(site,zero,-1.,1024,white,80,250,
                              [&](double f){return inspiral(f);},c,0.);
  };
  std::array quiet{filtered(gw::hanford()),filtered(gw::livingston())};
  const gw::View v{{1,0,0},0,0.7,0.15};
  s.require("empty strain has no finite amplitude distance",std::isinf(gw::coherent(quiet,v).distance));
  const auto louder=filtered(gw::hanford(),gw::Calibration({80,250},{0.15,0.15},{0.2,0.2}));
  s.check("response amplitude affects template norm",louder.norm/quiet[0].norm-1.15,1e-12);
  const auto t=gw::coherent(quiet,v);
  const std::array views{gw::WeightedView{v,3},gw::WeightedView{v,1}};
  const std::array distances{gw::DistanceBin{20,1},gw::DistanceBin{100,3}};
  const auto posterior=gw::coherent_posterior(quiet,views,distances);
  s.check("duplicate views preserve prior odds",posterior.probability[0]-0.75,1e-13);
  const double a=t.log_marginal_phase(20), b=t.log_marginal_phase(100);
  s.check("marginalization over distance",posterior.log_evidence-b-std::log((3+std::exp(a-b))/4),1e-12);
  const auto clock=gw::TimedCounterpart{0.1,0.1,0.01};
  s.check("clock conditioning preserves ratio for identical times",
          gw::coherent_posterior(quiet,views,distances,clock).log_evidence-posterior.log_evidence,1e-12);
  s.require("invalid grid weight",refuses([&]{auto wrong=views;wrong[1].mass=-1;gw::coherent_posterior(quiet,wrong,distances);}));
  s.require("invalid PSD",refuses([&]{white.density[89]=0;filtered(gw::hanford());}));
  s.require("invalid observer orientation",refuses([&]{gw::coherent(quiet,{{0,0,0},0,1,0});}));
  s.require("invalid time scatter",refuses([&]{gw::TimedCounterpart{2,1,0}.log_density(1);}));

  if (!std::filesystem::exists(cache()/"h1.txt") || !std::filesystem::exists(cache()/"l1.txt")) {
    std::puts("skip  GW150914 and recorded-background injections need gwosc-gw150914");
    return s.done();
  }
  Data data;
  const auto original=data.filter();
  const auto series=profile(original);
  const auto& best=*std::max_element(series.begin(),series.end(),[](auto& x,auto& y){return x.snr<y.snr;});
  const auto fit=gw::coherent(original,best.view);
  s.check("GW150914 coherent SNR against published network SNR",fit.snr-24,1.0);
  s.check("GW150914 Hanford minus Livingston",best.lag*1000-6.9,0.7,"ms");
  s.check("GW150914 geocentric GPS time",best.view.time-15.4,0.15,"s");
  s.check("geometry recovers requested delay",gw::lateness(data.sites[0],best.view.direction)-
          gw::lateness(data.sites[1],best.view.direction)-best.lag,1e-14);
  s.require("common response fits within independent power",fit.residual_energy<6 && fit.snr<=fit.independent_snr+1e-10);
  std::printf("network SNR %.5f, delay %.5f ms, geocentric %.7f s after GPS 1126259447\n",fit.snr,1000*best.lag,best.view.time);
  // Add four known signals in the off-event stretches, keeping the PSD
  // fixed. Synthesize real samples by inverse transform, including antenna,
  // phase, a relative clock shift and an amplitude calibration error.
  const gw::View injection{{0.36,-0.48,0.8},0,0.66,0.4};
  const auto sky=injection.direction;
  const std::array epochs{3.4,8.8,20.5,26.2};
  const std::array gains{0.95,1.07};
  const std::array clocks{-0.0004,0.0006};
  std::vector<gw::FilteredChannel> injected;
  constexpr double phase=0.67,distance=120.;
  for (std::size_t i=0;i<2;++i) {
    auto& x=data.strain[i];
    std::vector<C> addition(x.size());
    const auto f=gw::pattern(data.sites[i],sky,injection.psi);
    const auto response=C{0.5*(1+std::pow(injection.cos_i,2))*f.plus,injection.cos_i*f.cross};
    const auto dt=gw::lateness(data.sites[i],sky)+clocks[i];
    for (std::size_t k=1;k<x.size()/2;++k) {
      const double hz=rate*k/x.size();
      if (hz<low || hz>high) continue;
      for (double epoch:epochs) addition[k]+=std::polar(1.,phase-2*pi*hz*(epoch+dt));
      addition[k]*=gains[i]*rate/distance*response*wave(hz);
      addition[x.size()-k]=std::conj(addition[k]);
    }
    calx::transforms::fft(addition,true);
    for (std::size_t k=0;k<x.size();++k) x[k]+=addition[k].real();
    const gw::Calibration calibration({low,high},{gains[i]-1,gains[i]-1},{0,0},clocks[i]);
    injected.push_back(gw::filter_channel(data.sites[i],x,0,rate,data.psd[i],low,high,wave,calibration));
  }
  for (double epoch:epochs) {
    auto view=injection; view.time=epoch;
    const auto m=gw::coherent(injected,view);
    s.check("recorded noise injection, SNR residual",m.snr-m.amplitude_norm/distance,4.5);
    s.check("recorded noise injection, recovered distance",m.distance/distance-1,0.18);
    s.check("recorded noise injection, wave phase",std::remainder(m.phase-phase,2*pi),0.2);
    s.require("exceeds off-event background at fixed view",m.snr>4*gw::coherent(original,view).snr);
  }
  return s.done();
}
