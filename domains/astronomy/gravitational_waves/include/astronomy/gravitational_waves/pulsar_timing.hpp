// Pulsar timing arrays. SI seconds and Hz, dimensionless strain at 1/yr.
// Two products: projected timing likelihoods and compressed spectrum fits.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <astronomy/gravitational_waves/detectors.hpp>
#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/qr.hpp>

namespace astronomy::gravitational_waves::pta {

inline constexpr double year=31557600.;
inline constexpr double pi=std::numbers::pi;

// h_c = amplitude*(f yr)^((3-gamma)/2). For a one-sided residual PSD,
// each sine and cosine coefficient has variance P(f)*delta_f.
struct PowerLaw {
  double amplitude=0;
  double gamma=13./3;

  double log10_rms(double hz, double delta_hz) const {
    if (!(amplitude>=0 && std::isfinite(amplitude) && std::isfinite(gamma) &&
          hz>0 && std::isfinite(hz) && delta_hz>0 && std::isfinite(delta_hz)))
      throw std::domain_error("PTA: invalid spectrum");
    if (amplitude==0) return -std::numeric_limits<double>::infinity();
    const double log_rho=std::log10(amplitude)+.5*(std::log10(delta_hz)+3*std::log10(year)
                        -std::log10(12*pi*pi)-gamma*(std::log10(hz)+std::log10(year)));
    if (!std::isfinite(log_rho)) throw std::overflow_error("PTA: nonfinite log amplitude");
    return log_rho;
  }
  double residual_rms(double hz, double delta_hz) const {
    const double rms=std::pow(10.,log10_rms(hz,delta_hz));
    if (!std::isfinite(rms)) throw std::overflow_error("PTA: residual amplitude overflow");
    return rms;
  }
};

enum class Correlation { tensor, independent, clock, dipole };
struct Process {
  PowerLaw spectrum;
  Correlation correlation=Correlation::tensor;
};
struct Arrival {
  double time, residual, sigma;  // barycentric seconds at a common epoch, residual and white-noise error
};
struct Pulsar {
  Direction direction;
  std::vector<Arrival> arrivals;
  PowerLaw intrinsic{};  // independent red residuals
};

namespace detail {
using Vector=std::vector<double>;
inline double overlap(Correlation model, const Direction& a, const Direction& b, bool same) {
  const double cosine=std::clamp(a[0]*b[0]+a[1]*b[1]+a[2]*b[2],-1.,1.);
  switch (model) {
    case Correlation::tensor: return same ? 1. : hellings_downs(std::acos(cosine));
    case Correlation::independent: return same ? 1. : 0.;
    case Correlation::clock: return 1.;
    case Correlation::dipole: return same ? 1. : cosine;
  }
  throw std::invalid_argument("PTA: invalid correlation");
}
inline void increasing(std::span<const double> x) {
  if (x.empty()) throw std::invalid_argument("PTA: empty grid");
  for (std::size_t i=0; i<x.size(); ++i)
    if (!std::isfinite(x[i]) || (i && !(x[i]>x[i-1]))) throw std::invalid_argument("PTA: invalid grid");
}
}  // namespace detail

// Dense likelihood on the orthogonal complement of per-pulsar spin
// polynomials after whitening by known diagonal white errors. The common
// reference time and span are essential for cross-pulsar phase coherence.
class TimingArray {
  using Vector=detail::Vector;
  struct Block {
    Direction direction;
    std::size_t start;
    Vector intrinsic;
    std::vector<Vector> sine, cosine;
  };
  std::vector<Block> blocks_;
  Vector residual_;
  double spacing_;
  std::size_t modes_;

  Vector variance(PowerLaw law) const {
    Vector v(modes_);
    for (std::size_t k=0; k<modes_; ++k) {
      const double rms=law.residual_rms((k+1)*spacing_,spacing_);
      v[k]=rms*rms;
      if (!std::isfinite(v[k])) throw std::overflow_error("PTA: variance overflow");
    }
    return v;
  }

 public:
  TimingArray(std::span<const Pulsar> pulsars, double span_seconds, std::size_t modes)
      : spacing_(0), modes_(modes) {
    if (pulsars.empty() || !(span_seconds>0 && std::isfinite(span_seconds)) || !modes)
      throw std::invalid_argument("PTA: expected pulsars, positive span and Fourier count");
    spacing_=1/span_seconds;
    if (!std::isfinite(spacing_*modes_)) throw std::invalid_argument("PTA: invalid harmonic frequency");
    double epoch=std::numeric_limits<double>::infinity(), last=-epoch;
    for (const auto& p : pulsars) {
      const auto& n=p.direction;
      if (!(std::abs(std::hypot(n[0],n[1],n[2])-1)<1e-10) || p.arrivals.size()<4)
        throw std::invalid_argument("PTA: unit direction and at least four arrivals per pulsar required");
      for (auto a : p.arrivals) {
        if (!(std::isfinite(a.time) && a.sigma>0 && std::isfinite(a.sigma) &&
              std::isfinite(1/a.sigma) && std::isfinite(a.residual/a.sigma)))
          throw std::invalid_argument("PTA: invalid arrival");
        epoch=std::min(epoch,a.time);
        last=std::max(last,a.time);
      }
    }
    if (last-epoch>span_seconds) throw std::invalid_argument("PTA: span does not cover arrivals");
    for (const auto& p : pulsars) {
      const auto& data=p.arrivals;
      const auto [lo,hi]=std::minmax_element(data.begin(),data.end(),[](auto a, auto b){ return a.time<b.time; });
      const double duration=hi->time-lo->time;
      if (!(duration>0)) throw std::domain_error("PTA: zero pulsar baseline");
      std::vector<Vector> design(3);
      Vector residual;
      for (auto a : data) {
        const double x=2*((a.time-lo->time)/duration)-1;
        design[0].push_back(1/a.sigma);
        design[1].push_back(x/a.sigma);
        design[2].push_back(x*x/a.sigma);
        residual.push_back(a.residual/a.sigma);
      }
      const auto qr=calx::linalg::qr(calx::linalg::Rectangular::from_columns(design));
      if (qr.rank!=3) throw std::domain_error("PTA: degenerate spin fit");
      auto project=[&](const Vector& x){
        const auto u=calx::linalg::apply_qt(qr,x);
        return Vector(u.begin()+3,u.end());
      };
      Block block{p.direction,residual_.size(),variance(p.intrinsic),{},{}};
      const auto y=project(residual);
      residual_.insert(residual_.end(),y.begin(),y.end());
      for (std::size_t k=1; k<=modes_; ++k) {
        Vector sine, cosine;
        for (auto a : data) {
          const double phase=(2*pi*k)*((a.time-epoch)/span_seconds);
          sine.push_back(std::sin(phase)/a.sigma);
          cosine.push_back(std::cos(phase)/a.sigma);
        }
        block.sine.push_back(project(sine));
        block.cosine.push_back(project(cosine));
      }
      blocks_.push_back(std::move(block));
    }
  }

  std::size_t dof() const { return residual_.size(); }
  std::span<const double> projected() const { return residual_; }

  calx::linalg::Matrix covariance(std::span<const Process> processes) const {
    if (dof()>std::numeric_limits<std::size_t>::max()/dof()) throw std::length_error("PTA: covariance too large");
    calx::linalg::Matrix c(dof());
    std::vector<Vector> power;
    for (auto process : processes) power.push_back(variance(process.spectrum));
    for (std::size_t a=0; a<blocks_.size(); ++a) for (std::size_t b=0; b<=a; ++b) {
      const auto &x=blocks_[a], &y=blocks_[b];
      Vector v(modes_);
      if (a==b) v=x.intrinsic;
      for (std::size_t h=0; h<processes.size(); ++h) {
        const double gamma=detail::overlap(processes[h].correlation,x.direction,y.direction,a==b);
        for (std::size_t k=0; k<modes_; ++k) v[k]+=gamma*power[h][k];
      }
      for (std::size_t i=0; i<x.sine.front().size(); ++i)
        for (std::size_t j=0; j<(a==b ? i+1 : y.sine.front().size()); ++j) {
          long double sum=(a==b && i==j) ? 1. : 0.;
          for (std::size_t k=0; k<modes_; ++k) {
            const auto trig=static_cast<long double>(x.sine[k][i])*y.sine[k][j]
                            +static_cast<long double>(x.cosine[k][i])*y.cosine[k][j];
            sum+=v[k]*trig;
          }
          if (!(std::abs(sum)<=std::numeric_limits<double>::max())) throw std::overflow_error("PTA: covariance overflow");
          c(x.start+i,y.start+j)=c(y.start+j,x.start+i)=static_cast<double>(sum);
        }
    }
    return c;
  }

  // Log density of projected(), normalized in those fixed coordinates.
  double log_likelihood(std::span<const Process> processes) const {
    const auto factor=calx::linalg::cholesky(covariance(processes));
    if (!factor.positive_definite) throw std::domain_error("PTA: ill-conditioned covariance");
    auto y=residual_;
    double value=-.5*dof()*std::log(2*pi);
    for (std::size_t i=0; i<dof(); ++i) {
      for (std::size_t j=0; j<i; ++j) y[i]-=factor.l(i,j)*y[j];
      y[i]/=factor.l(i,i);
      value-=std::log(factor.l(i,i))+.5*y[i]*y[i];
    }
    if (!std::isfinite(value)) throw std::overflow_error("PTA: nonfinite log likelihood");
    return value;
  }
  double log_likelihood(PowerLaw law, Correlation model=Correlation::tensor) const {
    return log_likelihood(std::array{Process{law,model}});
  }
};

// Independent-bin approximation using marginal densities in log10(rms/s)
// and a uniform prior in that same variable. No extrapolation beyond the
// grid. An unsupported model is reported as -infinity, so inspect support.
class FreeSpectrum {
  using Vector=detail::Vector;
  Vector hz_, grid_;
  std::vector<Vector> log_density_;
  double width_;

  void check(std::size_t bins) const {
    if (!bins || bins>hz_.size()) throw std::invalid_argument("PTA: bad bin count");
  }
  double interpolate(std::size_t i,double x) const {
    if (!(x>=grid_.front() && x<=grid_.back())) return -std::numeric_limits<double>::infinity();
    const auto upper=std::upper_bound(grid_.begin(),grid_.end(),x);
    if (upper==grid_.end()) return log_density_[i].back();
    const auto k=static_cast<std::size_t>(upper-grid_.begin());
    return std::lerp(log_density_[i][k-1],log_density_[i][k],(x-grid_[k-1])/(grid_[k]-grid_[k-1]));
  }

 public:
  FreeSpectrum(Vector hz, double width_hz, Vector grid, std::vector<Vector> log_density)
      : hz_(std::move(hz)), grid_(std::move(grid)), log_density_(std::move(log_density)), width_(width_hz) {
    detail::increasing(hz_);
    detail::increasing(grid_);
    if (!(hz_.front()>0 && width_>0 && std::isfinite(width_) && grid_.size()>=2 && log_density_.size()==hz_.size()))
      throw std::invalid_argument("PTA: invalid free spectrum");
    for (const auto& row : log_density_)
      if (row.size()!=grid_.size() || !std::all_of(row.begin(),row.end(),[](double x){return std::isfinite(x);}))
        throw std::invalid_argument("PTA: invalid log densities");
  }

  static FreeSpectrum read(const std::string& file) {
    std::ifstream in(file);
    std::size_t n=0, m=0;
    double width=0;
    if (!(in>>n>>m>>width) || !n || m<2 || m>10000000 || n>10000000/m)
      throw std::invalid_argument("PTA: invalid free-spectrum header or oversized table");
    Vector hz(n), grid(m);
    std::vector<Vector> rows(n,Vector(m));
    for (auto& f : hz) in>>f;
    for (auto& x : grid) in>>x;
    for (auto& row : rows) for (auto& x : row) in>>x;
    std::string extra;
    if (!in || (in>>extra)) throw std::invalid_argument("PTA: malformed density table");
    return {std::move(hz),width,std::move(grid),std::move(rows)};
  }

  std::span<const double> frequencies() const { return hz_; }
  double width() const { return width_; }

  std::pair<double,double> supported_log10_amplitude(double gamma, std::size_t bins) const {
    check(bins);
    double lo=-std::numeric_limits<double>::infinity(), hi=-lo;
    for (std::size_t i=0; i<bins; ++i) {
      const double unit=PowerLaw{1.,gamma}.log10_rms(hz_[i],width_);
      lo=std::max(lo,grid_.front()-unit);
      hi=std::min(hi,grid_.back()-unit);
    }
    return {lo,hi};  // empty if lo > hi
  }

  // Arbitrary spectral shape, supplied as one log10 RMS per included bin.
  double log_likelihood(std::span<const double> log10_rms) const {
    check(log10_rms.size());
    double logp=0;
    for (std::size_t i=0; i<log10_rms.size(); ++i) {
      if (!std::isfinite(log10_rms[i])) throw std::domain_error("PTA: invalid model spectrum");
      logp+=interpolate(i,log10_rms[i]);
    }
    return logp;
  }
  double log_likelihood(PowerLaw law,std::size_t bins) const {
    check(bins);
    double logp=0;
    for (std::size_t i=0; i<bins; ++i) logp+=interpolate(i,law.log10_rms(hz_[i],width_));
    return logp;
  }
};

struct GridFit {
  // Joint normalized cell mass, indexed by gamma then log10 amplitude.
  std::vector<std::vector<double>> mass;
  std::vector<double> amplitude_mass, gamma_mass;
  double mean_log10_amplitude=0, mean_gamma=0;
  double maximum_log_likelihood=-std::numeric_limits<double>::infinity();
  PowerLaw mode;
  std::vector<double> log10_a, gamma;

  // Interpolate only between adjacent positive-mass centers. An inferred
  // parameter needs resolution on both sides of the requested quantile.
  double quantile_log10_amplitude(double p) const { return quantile(log10_a,amplitude_mass,p); }
  double quantile_gamma(double p) const { return quantile(gamma,gamma_mass,p); }

 private:
  static double quantile(std::span<const double> x, std::span<const double> mass, double p) {
    if (!(p>=0 && p<=1) || x.empty() || mass.size()!=x.size())
      throw std::invalid_argument("PTA: invalid marginal or quantile");
    detail::increasing(x);
    std::size_t first=x.size(), last=0;
    long double total=0;
    for (std::size_t i=0; i<x.size(); ++i) {
      if (!(mass[i]>=0 && std::isfinite(mass[i]))) throw std::invalid_argument("PTA: invalid cell mass");
      if (mass[i]>0) {
        first=std::min(first,i);
        last=i;
        total+=mass[i];
      }
    }
    if (!(total>0 && std::isfinite(total))) throw std::invalid_argument("PTA: invalid marginal mass");
    if (x.size()==1) return x.front();  // fixed parameter
    if (first==last) throw std::domain_error("PTA: one populated cell, refine the grid");
    if (p==0) return x[first];
    if (p==1) return x[last];
    const long double target=p*total;
    long double previous=0, sum=0;
    for (std::size_t i=first; i<=last; ++i) {
      if (mass[i]==0) continue;
      const long double center=sum+.5L*mass[i];
      if (target==center) return x[i];
      if (target<center) {
        if (i==first || mass[i-1]==0) break;
        return std::lerp(x[i-1],x[i],static_cast<double>((target-previous)/(center-previous)));
      }
      previous=center;
      sum+=mass[i];
    }
    throw std::domain_error("PTA: quantile not bracketed by supported cells, refine or extend the grid");
  }
};

// Uniform priors on equally spaced, increasing cell centers. Pass one
// gamma to fix the slope. Inspect spectral and prior edges before use.
inline GridFit power_law_grid(const FreeSpectrum& data, std::span<const double> log10_a,
                              std::span<const double> gamma, std::size_t bins) {
  for (auto axis : {log10_a,gamma}) {
    detail::increasing(axis);
    for (std::size_t i=2; i<axis.size(); ++i)
      if (std::abs((axis[i]-axis[i-1])/(axis[1]-axis[0])-1)>1e-8)
        throw std::invalid_argument("PTA: expected equally spaced centers");
  }
  GridFit fit;
  fit.log10_a.assign(log10_a.begin(),log10_a.end());
  fit.gamma.assign(gamma.begin(),gamma.end());
  fit.mass.resize(gamma.size(),detail::Vector(log10_a.size()));
  fit.amplitude_mass.resize(log10_a.size());
  fit.gamma_mass.resize(gamma.size());
  for (std::size_t i=0; i<gamma.size(); ++i) for (std::size_t j=0; j<log10_a.size(); ++j) {
    const PowerLaw law{std::pow(10.,log10_a[j]),gamma[i]};
    const auto logp=data.log_likelihood(law,bins);
    fit.mass[i][j]=logp;
    if (logp>fit.maximum_log_likelihood) {
      fit.maximum_log_likelihood=logp;
      fit.mode=law;
    }
  }
  if (!std::isfinite(fit.maximum_log_likelihood)) throw std::domain_error("PTA: no grid support");
  double sum=0;
  for (auto& row : fit.mass) for (double& cell : row) {
    cell=std::exp(cell-fit.maximum_log_likelihood);
    sum+=cell;
  }
  for (std::size_t i=0; i<gamma.size(); ++i) for (std::size_t j=0; j<log10_a.size(); ++j) {
    const double w=(fit.mass[i][j]/=sum);
    fit.amplitude_mass[j]+=w;
    fit.gamma_mass[i]+=w;
    fit.mean_log10_amplitude+=w*log10_a[j];
    fit.mean_gamma+=w*gamma[i];
  }
  return fit;
}
}  // namespace astronomy::gravitational_waves::pta
