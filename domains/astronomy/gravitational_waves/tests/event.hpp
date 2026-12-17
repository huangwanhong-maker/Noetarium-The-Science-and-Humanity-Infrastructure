// Shared GW150914 experiment for the test and the gallery. t=0 at GPS 1126259447.
#pragma once
#include <astronomy/gravitational_waves/coherent.hpp>
#include <astronomy/gravitational_waves/coalescence.hpp>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace event {
namespace gw=astronomy::gravitational_waves;
namespace ts=tyche::time_series;
using C=std::complex<double>;
using std::numbers::pi;
constexpr double rate=4096, low=20, high=600;

inline std::filesystem::path cache() {
  const char* root=std::getenv("SCIENCE_CACHE");
  return std::filesystem::path(root ? root : SCIENCE_DATA)/"gwosc-gw150914";
}

inline std::vector<double> read(std::string name) {
  std::ifstream stream(cache()/name);
  if (!stream) throw std::runtime_error("missing GW150914 data product");
  std::vector<double> x;
  for (std::string l;std::getline(stream,l);) if (!l.empty() && l[0]!='#') x.push_back(std::stod(l));
  if (x.size()!=131072) throw std::runtime_error("wrong GW150914 record length");
  return x;
}

inline gw::Coalescence binary() {
  const double q=0.8, chirp=30.5, total=chirp*std::pow(q/((1+q)*(1+q)),-0.6);
  return {total/(1+q),total*q/(1+q)};
}
inline const ts::Shape wave=[](double f){ static const auto model=binary();return model(f); };

struct Data {
  std::array<std::vector<double>,2> strain{read("h1.txt"),read("l1.txt")};
  std::array<gw::Detector,2> sites{gw::hanford(),gw::livingston()};
  std::array<ts::NoiseSpectrum,2> psd{ts::median_spectrum(strain[0],rate,16384),ts::median_spectrum(strain[1],rate,16384)};
  std::vector<gw::FilteredChannel> filter() const {
    std::vector<gw::FilteredChannel> result;
    for (int i=0;i<2;++i) result.push_back(gw::filter_channel(sites[i],strain[i],0,rate,psd[i],low,high,wave));
    return result;
  }
};

inline double peak(const gw::FilteredChannel& x) {
  const auto it=std::max_element(x.snr.begin()+14*4096,x.snr.begin()+17*4096,
                            [](auto a,auto b){return std::norm(a)<std::norm(b);});
  const double centre=double(it-x.snr.begin())/rate;
  double t=centre;
  for (int k=-20;k<=20;++k) {
    const double trial=centre+k/(20*rate);
    if (std::norm(x.at(trial))>std::norm(x.at(t))) t=trial;
  }
  return t;
}

// Each delay selects a circle on the sky. Sample its azimuth, binary
// orientation and a narrow common time window around the two strong peaks.
struct Delay { double lag, snr, residual; gw::View view; };
inline std::vector<Delay> profile(std::span<const gw::FilteredChannel> channels) {
  const auto h=channels[0].detector, l=channels[1].detector;
  const double scale=gw::light_between(h,l), mid=0.5*(peak(channels[0])+peak(channels[1]));
  const auto& x=h.place;const auto& y=l.place;
  gw::Direction axis{};
  for (int i=0;i<3;++i) axis[i]=(y[i]-x[i])/(scale*299792458.);
  const double r=std::hypot(axis[0],axis[1]);
  const gw::Direction u{-axis[1]/r,axis[0]/r,0}, v{-axis[2]*u[1],axis[2]*u[0],r};
  std::vector<Delay> series;
  for (int j=-50;j<=50;++j) {
    const double cosine=j/50., sine=std::sqrt(std::max(0.,1-cosine*cosine));
    Delay best{scale*cosine,0,0,{}};
    for (int m=0;m<20;++m) {
      const double phi=2*pi*m/20;
      gw::Direction n{};
      for (int i=0;i<3;++i) n[i]=cosine*axis[i]+sine*(u[i]*std::cos(phi)+v[i]*std::sin(phi));
      const double t=mid-0.5*(gw::lateness(h,n)+gw::lateness(l,n));
      for (double ci:{-1.,-0.45,0.,0.45,1.}) for (int k=0;k<4;++k)
        for (int offset=-2;offset<=2;++offset) {
          const gw::View view{n,t+offset*0.00035,ci,k*pi/8};
          const auto fit=gw::coherent(channels,view);
          if (fit.snr>best.snr) best={scale*cosine,fit.snr,fit.residual_energy,view};
        }
    }
    series.push_back(best);
  }
  return series;
}
}  // namespace event
