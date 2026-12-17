// Coherent likelihood for the two quadratures of a common non-precessing
// signal. See coherent.md. Frequencies are Hz, relative times are seconds.
#pragma once
#include <astronomy/gravitational_waves/calibration.hpp>
#include <astronomy/gravitational_waves/network.hpp>
#include <calx/special_functions/bessel.hpp>
#include <tyche/time_series/matched_filter.hpp>
#include <numeric>

namespace astronomy::gravitational_waves {

struct FilteredChannel {
  Detector detector;
  double epoch, rate, norm;   // template SNR at unit response and 1 Mpc
  std::vector<std::complex<double>> snr;

  std::complex<double> at(double t) const {
    const double x = (t-epoch)*rate;
    if (!(x>=0 && rate>0 && x<double(snr.size()) && std::isfinite(rate)))
      throw std::out_of_range("coherent: requested time outside the strain interval");
    const std::size_t j = static_cast<std::size_t>(x);
    if (x==double(j)) return snr[j];
    // A Blackman window suppresses truncation of the cardinal interpolation.
    // Refuse to wrap the FFT across a boundary of the observation.
    constexpr int radius = 16;
    if (j<radius-1 || snr.size()-j<=radius)
      throw std::out_of_range("coherent: insufficient data around the interpolation time");
    std::complex<double> sum{};
    double weight=0;
    for (int k=1-radius;k<=radius;++k) {
      const double a=std::numbers::pi*((x-double(j))-k);
      const double c=std::cos(a/radius);
      const double w=std::sin(a)/a*(0.34+0.5*c+0.16*c*c);
      sum+=w*snr[j+k];
      weight+=w;
    }
    return sum/weight;
  }
};

// The waveform is normalized at 1 Mpc. Keep the nominal PSD unchanged
// when propagating a response uncertainty into the expected strain.
inline FilteredChannel filter_channel(Detector detector, std::span<const double> strain, double epoch, double rate,
                                      const tyche::time_series::NoiseSpectrum& noise, double low, double high,
                                      const tyche::time_series::Shape& waveform, const Calibration& cal={},
                                      double taper=0.5) {
  if (!(strain.size()>=32 && low>0 && high>low && high<0.5*rate && std::isfinite(rate) &&
        std::isfinite(epoch) && taper>=0 && 2*taper*rate<strain.size() &&
        noise.step>0 && std::isfinite(noise.step) && noise.density.size()>=2 &&
        high/noise.step<noise.density.size()-1 && waveform))
    throw std::invalid_argument("coherent: invalid band, spectrum, length or taper");
  for (double x:strain) if (!std::isfinite(x))
    throw std::invalid_argument("coherent: invalid strain");
  const double df=rate/strain.size();
  const auto first=static_cast<std::size_t>(std::ceil(low/df)), last=static_cast<std::size_t>(std::floor(high/df));
  if (first>last) throw std::invalid_argument("coherent: empty frequency band");
  for (auto k=first;k<=last;++k) {
    const double s=noise(k*df);
    if (!(s>0 && std::isfinite(s))) throw std::invalid_argument("coherent: invalid noise power");
  }
  const tyche::time_series::MatchedFilter filter(strain,rate,noise,low,high,taper);
  const auto corrected=[&](double f){return cal(f)*waveform(f);};
  const double sigma=filter.optimal(corrected);
  if (!(sigma>0 && std::isfinite(sigma))) throw std::invalid_argument("coherent: empty or invalid template");
  return {detector,epoch,rate,sigma,filter.series(corrected)};
}

struct View {
  Direction direction;          // unit vector towards the source, Earth-fixed
  double time, cos_i, psi;       // geocentric arrival, inclination cosine, polarization
};

struct Coherent {
  double snr, independent_snr, residual_energy;
  double distance, phase;       // fitted Mpc, phase multiplying the complex waveform
  double amplitude_norm;        // predicted coherent SNR at 1 Mpc

  // Integrate out a uniform wave phase. A supplied distance prior belongs
  // outside this function and need not be uniform in distance.
  double log_marginal_phase(double distance_mpc) const {
    if (!(distance_mpc>0 && std::isfinite(distance_mpc)))
      throw std::invalid_argument("coherent: expected a positive finite distance");
    const double a=amplitude_norm/distance_mpc, z=snr*a;
    if (!(std::isfinite(z) && std::isfinite(a*a))) throw std::range_error("coherent: singular amplitude");
    // log I_0(z) = z + log(exp(-z) I_0(z)). For large z use its asymptotic
    // series through fourth order to avoid an increasingly fine angular grid.
    if (z>100) {
      const double t=1/(8*z);
      const double correction=t*(1+t*(4.5+t*(37.5+t*459.375)));
      return z-0.5*a*a-0.5*(std::log(2*std::numbers::pi)+std::log(z))+std::log1p(correction);
    }
    return z-0.5*a*a+std::log(calx::special_functions::bessel_i(0,z,true));
  }
};

// Sum the detectors before taking the magnitude. The residual measures
// incoherence for this polarization and inclination, not a model-free null.
inline Coherent coherent(std::span<const FilteredChannel> channels,View v) {
  detail::check_direction(v.direction);
  if (channels.size()<2 || !(std::abs(v.cos_i)<=1 && std::isfinite(v.time) && std::isfinite(v.psi)))
    throw std::invalid_argument("coherent: need a network and a physical orientation");
  std::complex<double> sum{};
  double n2=0, energy=0;
  for (const auto& ch:channels) {
    if (!(ch.norm>0 && std::isfinite(ch.norm))) throw std::invalid_argument("coherent: invalid SNR normalization");
    const auto f=pattern(ch.detector,v.direction,v.psi);
    const auto w=ch.norm*std::complex<double>(0.5*(1+v.cos_i*v.cos_i)*f.plus,v.cos_i*f.cross);
    const auto z=ch.at(v.time+lateness(ch.detector,v.direction));
    sum+=std::conj(w)*z;
    n2+=std::norm(w);
    energy+=std::norm(z);
  }
  if (!std::isfinite(energy+n2) || !std::isfinite(std::abs(sum)))
    throw std::invalid_argument("coherent: non-finite response");
  // At a joint antenna null the likelihood equals the noise likelihood.
  const double norm=std::sqrt(n2), rho=norm>0?std::abs(sum)/norm:0;
  return {rho,std::sqrt(energy),std::max(0.,energy-rho*rho),
          rho>0?norm/rho:std::numeric_limits<double>::infinity(),std::arg(sum),norm};
}

struct WeightedView { View view; double mass=1; };
struct DistanceBin { double mpc, mass=1; };
struct TimedCounterpart {
  // The observed companion signal lags the geocentric wave by a Gaussian
  // delay. The uncertainty includes measurement error and intrinsic spread.
  double arrival, mean_lag, sigma;
  double log_density(double time) const {
    if (!(sigma>0 && std::isfinite(sigma) && std::isfinite(arrival) && std::isfinite(mean_lag) && std::isfinite(time)))
      throw std::invalid_argument("coherent: invalid counterpart time model");
    const double y=((arrival-time)-mean_lag)/sigma;
    return -0.5*y*y-std::log(sigma)-0.5*std::log(2*std::numbers::pi);
  }
};
struct Posterior {
  std::vector<double> probability;  // normalized mass for each supplied view
  std::size_t maximum;
  double log_evidence;              // relative to noise, conditional on supplied counterpart
};

// Prior masses include quadrature weights. An independent counterpart time
// conditions the view prior, so the returned evidence stays a likelihood ratio.
inline Posterior coherent_posterior(std::span<const FilteredChannel> channels,
                                    std::span<const WeightedView> views,
                                    std::span<const DistanceBin> distances,
                                    std::optional<TimedCounterpart> clock={}) {
  if (views.empty() || distances.empty()) throw std::invalid_argument("coherent: empty prior grid");
  auto logmass=[](double m){
    if (!(m>=0 && std::isfinite(m))) throw std::invalid_argument("coherent: invalid prior mass");
    return std::log(m);
  };
  auto logsum=[](const std::vector<double>& values) {
    const double largest=*std::max_element(values.begin(),values.end());
    if (!std::isfinite(largest)) throw std::domain_error("coherent: no finite prior or posterior support");
    double s=0;
    for (double x:values) s+=std::exp(x-largest);
    return largest+std::log(s);
  };
  std::vector<double> prior, dist, logp;
  for (const auto& point:views)
    prior.push_back(logmass(point.mass)+(clock ? clock->log_density(point.view.time) : 0.));
  for (const auto& d:distances) {
    if (!(d.mpc>0 && std::isfinite(d.mpc))) throw std::invalid_argument("coherent: invalid distance bin");
    dist.push_back(logmass(d.mass));
  }
  const double base=logsum(prior)+logsum(dist);
  std::vector<double> tmp(dist.size());
  for (std::size_t i=0;i<views.size();++i) {
    if (!std::isfinite(prior[i])) {logp.push_back(prior[i]);continue;}
    const auto fit=coherent(channels,views[i].view);
    for (std::size_t j=0;j<dist.size();++j) tmp[j]=dist[j]+fit.log_marginal_phase(distances[j].mpc);
    logp.push_back(prior[i]+logsum(tmp));
  }
  const auto maximum=std::max_element(logp.begin(),logp.end())-logp.begin();
  const double total=logsum(logp);
  for (double& x:logp) x=std::exp(x-total);
  return {std::move(logp),std::size_t(maximum),total-base};
}

}  // namespace astronomy::gravitational_waves
