// Bright standard sirens with a measured host redshift and a GW distance
// posterior. Velocities in km/s, distances in Mpc, H0 in km/s/Mpc.
// See sirens.md for the conditioning assumptions and release example.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/gravitational_waves/calibration.hpp>
#include <calx/approximation/spline.hpp>
#include <calx/quadrature/gauss.hpp>
#include <physis/gravitation/universe.hpp>

namespace astronomy::gravitational_waves {

namespace siren_detail {
inline constexpr double c = physis::units::si::speed_of_light / 1000;
inline constexpr double minus_inf = -std::numeric_limits<double>::infinity();
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline double probability(double x) {
  if (!(x >= 0 && x <= 1)) throw std::domain_error("sirens: invalid detection probability");
  return x;
}
inline double scale(double h0, double gain) {
  if (!(positive(h0) && positive(gain) && positive(h0*gain))) throw std::invalid_argument("sirens: invalid H0 or gain");
  return h0*gain;
}
}  // namespace siren_detail

// In the nominal GW analysis a shared waveform gain g makes a source of
// true luminosity distance D appear at r = D/g. Hence u = H0 D = H0 g r.
class SirenPopulation {
 public:
  using Function = std::function<double(double)>;
  struct Source {
    double velocity;     // c z
    double density;      // pre-detection density per nominal Mpc, including independent counterpart selection
  };

  // Nearby sources uniform in Euclidean volume up to a fixed Hubble-flow
  // velocity. A deterministic cut on nominal true distance is imposed in
  // BOTH the event integrand and the normalization.
  static SirenPopulation euclidean(double maximum_velocity, double horizon_mpc) {
    if (!(siren_detail::positive(maximum_velocity) && siren_detail::positive(horizon_mpc)))
      throw std::invalid_argument("sirens: invalid velocity or distance limit");
    SirenPopulation p;
    p.maximum_ = maximum_velocity;
    p.horizon_ = horizon_mpc;
    return p;
  }

  // A fixed FLRW shape. detection(r) integrates the detection rule over
  // possible noisy GW data. rate(z) is per comoving volume per source time.
  // counterpart(z) is a further independent probability of identifying a host.
  static SirenPopulation flrw(physis::gravitation::Universe shape, double maximum_z, Function detection,
                               Function rate = {}, Function counterpart = {}, std::size_t intervals = 512) {
    using namespace siren_detail;
    if (!positive(maximum_z) || !detection || intervals < 4 || intervals % 2)
      throw std::invalid_argument("sirens: specify z maximum, GW selection and an even number of intervals");
    SirenPopulation p;
    p.space_ = std::move(shape);
    p.detection_ = std::move(detection);
    p.rate_ = std::move(rate);
    p.counterpart_ = std::move(counterpart);
    std::vector<double> u, z;
    const auto& universe = *p.space_;
    const double d = universe.hubble_distance();
    const double dz = maximum_z / static_cast<double>(intervals);
    for (std::size_t i = 0; i <= intervals; ++i) {
      const double x = i * dz;
      const double chi = i ? universe.comoving_distance(x) : 0.;
      if (universe.omega_curvature() < 0 &&
          std::sqrt(-universe.omega_curvature()) * (chi/d) >= std::numbers::pi/2)
        throw std::domain_error("sirens: outside monotone transverse-distance branch");
      const double dm = universe.transverse(chi) / d;
      const double v = c * (1+x) * dm;
      if (i && (!positive(v) || v <= u.back())) throw std::domain_error("sirens: nonmonotone luminosity distance");
      u.push_back(v);
      z.push_back(x);
      const double w = i == 0 || i == intervals ? 1 : i%2 ? 4 : 2;
      const double density = p.density_z(x, dm, universe.expansion(1/(1+x)));
      const double mass = w * dz / 3 * density;
      p.total_ += mass;
      p.nodes_.push_back({v, mass * p.host_probability(x)});
    }
    if (!positive(p.total_)) throw std::domain_error("sirens: invalid rate normalization");
    p.maximum_ = u.back();
    p.redshift_ = calx::approximation::Spline(std::move(u), std::move(z));
    return p;
  }

  // Detection fraction for a source drawn from the stated population.
  double selection(double h0, double gain = 1) const {
    const double scale = siren_detail::scale(h0, gain);
    if (!space_) return std::pow(std::min(1., horizon_ * scale / maximum_), 3);
    double detected = 0;
    for (const auto& [u, mass] : nodes_) {
      if (mass > 0) detected += mass * siren_detail::probability(detection_(u/scale));
    }
    return std::min(1., detected / total_);
  }

  Source source(double nominal_mpc, double h0, double gain = 1) const {
    using namespace siren_detail;
    if (!positive(nominal_mpc)) throw std::invalid_argument("sirens: invalid nominal distance");
    const double factor = scale(h0, gain), u = factor * nominal_mpc;
    if (u > maximum_ || (!space_ && nominal_mpc > horizon_)) return {};
    if (!space_) {
      const double x = u / maximum_;
      return {u, 3 * x * x * (factor / maximum_)};
    }
    const double z = redshift_(u);
    const double dm = u / (c * (1 + z)), e = space_->expansion(1 / (1 + z));
    // dD_M/dz in c/H0 units is sqrt(1 + Omega_k d_M^2)/E before the turning point.
    const double du = c * (dm + (1 + z) * std::sqrt(1 + space_->omega_curvature()*dm*dm) / e);
    const double density = density_z(z, dm, e) * host_probability(z) / total_ * (factor / du);
    if (!(density >= 0 && std::isfinite(density))) throw std::domain_error("sirens: nonfinite transformed density");
    return {c*z, density};
  }

 private:
  SirenPopulation() = default;
  double density_z(double z, double dm, double expansion) const {
    const double rate = rate_ ? rate_(z) : 1.;
    if (!(rate >= 0 && std::isfinite(rate))) throw std::domain_error("sirens: invalid merger rate");
    return rate * dm * dm / ((1 + z) * expansion);
  }
  double host_probability(double z) const {
    return counterpart_ ? siren_detail::probability(counterpart_(z)) : 1.;
  }

  double maximum_ = 0, horizon_ = 0, total_ = 0;
  std::optional<physis::gravitation::Universe> space_;
  calx::approximation::Spline redshift_;
  Function detection_, rate_, counterpart_;
  std::vector<std::pair<double,double>> nodes_;
};

// A Gaussian measurement of c z after correcting the host for peculiar
// velocity. Include the uncertainty of that correction in sigma.
struct HostVelocity {
  double mean, sigma;

  // Low-redshift additive velocity approximation. A positive peculiar
  // velocity increases the observed recession velocity.
  static HostVelocity corrected(double recession, double recession_sd, double peculiar,
                                double peculiar_sd, double correlation = 0) {
    if (!(std::isfinite(recession - peculiar) && recession_sd >= 0 && peculiar_sd >= 0 &&
          std::abs(correlation) <= 1))
      throw std::invalid_argument("sirens: invalid host velocity inputs");
    const double sigma = std::hypot(recession_sd - correlation*peculiar_sd,
                                    std::sqrt(1 - correlation*correlation)*peculiar_sd);
    if (!siren_detail::positive(sigma)) throw std::invalid_argument("sirens: invalid host uncertainty");
    return {recession - peculiar, sigma};
  }
};

struct DistanceDraw {
  double mpc;
  double log_prior;   // log density per Mpc in the original GW analysis, up to a constant
  double weight = 1;  // posterior probability mass, normalization optional
};

struct ReweightedSiren {
  double log_integral;  // before the catalog selection denominator, up to event constants
  double effective_draws;
};

class SirenEvent {
 public:
  SirenEvent(HostVelocity host, const std::vector<DistanceDraw>& posterior) : host_(host) {
    using namespace siren_detail;
    if (!std::isfinite(host.mean) || !positive(host.sigma)) throw std::invalid_argument("sirens: invalid host measurement");
    for (const auto& draw : posterior) {
      if (!(positive(draw.mpc) && std::isfinite(draw.log_prior) && draw.weight >= 0 && std::isfinite(draw.weight)))
        throw std::invalid_argument("sirens: invalid distance posterior");
      if (draw.weight) samples_.push_back({draw.mpc, std::log(draw.weight) - draw.log_prior});
    }
    if (samples_.empty()) throw std::invalid_argument("sirens: posterior has no mass");
  }

  // Equally weighted draws from a GW analysis with prior proportional to D².
  static SirenEvent volume_prior(HostVelocity host, std::span<const double> mpc) {
    std::vector<DistanceDraw> samples;
    for (double d : mpc) {
      if (!siren_detail::positive(d)) throw std::invalid_argument("sirens: invalid distance");
      samples.push_back({d, 2*std::log(d)});
    }
    return SirenEvent(host, samples);
  }

  // Quadrature for a GW log likelihood, e.g. a function built from
  // Coherent::log_marginal_phase. Integrate nonuniform distance nodes
  // with the trapezoidal rule under a flat interim density per Mpc.
  template<class LogLikelihood>
  static SirenEvent from_log_likelihood(HostVelocity host, std::span<const double> mpc, LogLikelihood&& evaluate) {
    using namespace siren_detail;
    if (mpc.size() < 2) throw std::invalid_argument("sirens: expected at least two distance knots");
    std::vector<DistanceDraw> samples;
    double peak = minus_inf;
    for (double d : mpc) {
      if (!positive(d) || (!samples.empty() && d <= samples.back().mpc))
        throw std::invalid_argument("sirens: distance knots must be positive and increasing");
      const double logp = evaluate(d);
      if (!(std::isfinite(logp) || logp == minus_inf)) throw std::domain_error("sirens: invalid log likelihood");
      peak = std::max(peak, logp);
      samples.push_back({d, 0., logp});
    }
    if (!std::isfinite(peak)) throw std::domain_error("sirens: likelihood has no support");
    for (std::size_t i = 0; i < mpc.size(); ++i) {
      const double width = mpc[std::min(i+1,mpc.size()-1)] - mpc[i ? i-1 : i];
      samples[i].weight = .5 * width * std::exp(samples[i].weight - peak);
    }
    return SirenEvent(host, samples);
  }

  // Synthetic measurement: ln r_obs ~ N(ln r, sigma²). A quadrature of
  // the posterior for a log-flat interim prior. Test convergence for narrow hosts.
  static SirenEvent log_distance(HostVelocity host, double observed_mpc, double sigma, std::size_t nodes = 128) {
    if (!(siren_detail::positive(observed_mpc) && siren_detail::positive(sigma) && nodes >= 2))
      throw std::invalid_argument("sirens: invalid log-distance measurement");
    const auto rule = calx::quadrature::gauss_legendre(nodes);
    std::vector<DistanceDraw> samples;
    for (std::size_t i = 0; i < nodes; ++i) {
      const double x = 8 * rule.x[i], d = observed_mpc * std::exp(sigma*x);
      samples.push_back({d, -std::log(d), rule.w[i]*std::exp(-.5*x*x)});
    }
    return SirenEvent(host, samples);
  }

  ReweightedSiren reweight(const SirenPopulation& population, double h0, double gain = 1) const {
    using namespace siren_detail;
    double peak = minus_inf, sum = 0, squares = 0;
    for (const auto& [r, log_weight] : samples_) {
      const auto [v, density] = population.source(r, h0, gain);
      if (!density) continue;
      const double x = (v-host_.mean)/host_.sigma;
      const double logp = log_weight + std::log(density) - .5*x*x;
      if (logp == minus_inf) continue;
      if (!std::isfinite(logp)) throw std::domain_error("sirens: nonfinite importance weight");
      if (logp > peak) {
        const double ratio = std::exp(peak-logp);
        sum *= ratio;
        squares *= ratio*ratio;
        peak = logp;
      }
      const double w = std::exp(logp-peak);
      sum += w;
      squares += w*w;
    }
    if (!sum) return {minus_inf, 0};
    return {peak + std::log(sum), sum*sum/squares};
  }

 private:
  HostVelocity host_;
  std::vector<std::pair<double,double>> samples_;
};

struct SharedGain {
  double amplitude = 1, weight = 1;
};

enum class HubblePrior { log_uniform, uniform };

struct HubblePosterior {
  std::vector<double> h0, density, minimum_effective_draws;

  double mode() const {
    if (density.empty()) throw std::logic_error("sirens: empty posterior");
    return h0.at(std::max_element(density.begin(), density.end()) - density.begin());
  }

  // Invert the integral of the piecewise-linear density, including on nonuniform grids.
  double quantile(double q) const {
    if (!(q >= 0 && q <= 1 && h0.size() >= 2 && h0.size() == density.size()))
      throw std::invalid_argument("sirens: invalid quantile or posterior");
    if (q == 0) return h0.front();
    if (q == 1) return h0.back();
    for (std::size_t i = 1; i < h0.size(); ++i) {
      const double a = density[i-1], b = density[i], width = h0[i]-h0[i-1];
      const double area = .5*(a+b)*width;
      if (area > 0 && q <= area) {
        const double root = std::sqrt(std::max(0., a*a + 2*(b-a)*(q/width)));
        return h0[i-1] + 2*q/(a+root);
      }
      q -= area;
    }
    return h0.back();
  }
};

// Fixed detected count and one observing population. Marginalize one
// shared gain AFTER forming the complete selection-corrected catalog likelihood.
inline HubblePosterior hubble_posterior(const SirenPopulation& population, std::span<const SirenEvent> events,
                                        std::span<const double> grid, std::span<const SharedGain> gains = {},
                                        HubblePrior prior = HubblePrior::log_uniform) {
  using namespace siren_detail;
  if (events.empty() || grid.size() < 2) throw std::invalid_argument("sirens: empty catalog or too few H0 nodes");
  const std::array<SharedGain,1> nominal{};
  if (gains.empty()) gains = nominal;
  std::vector<double> weights;
  for (const auto& g : gains) {
    if (!positive(g.amplitude)) throw std::invalid_argument("sirens: invalid common gain");
    weights.push_back(g.weight);
  }
  detail::calibration_weight_scale(weights);
  HubblePosterior out;
  std::vector<double> draws(gains.size());
  double peak = minus_inf;
  for (double h : grid) {
    if (!positive(h) || (!out.h0.empty() && h <= out.h0.back()))
      throw std::invalid_argument("sirens: expected positive increasing H0 grid");
    double minimum = std::numeric_limits<double>::infinity();
    for (std::size_t j = 0; j < gains.size(); ++j) {
      if (!weights[j]) continue;
      const double gain = gains[j].amplitude, selection = population.selection(h,gain);
      if (!positive(selection)) throw std::domain_error("sirens: zero selection support");
      double value = -static_cast<double>(events.size()) * std::log(selection);
      for (const auto& event : events) {
        const auto r = event.reweight(population,h,gain);
        value += r.log_integral;
        minimum = std::min(minimum, r.effective_draws);
      }
      draws[j] = value;
    }
    const double lp = calibration_log_marginal(draws,weights) - (prior == HubblePrior::log_uniform ? std::log(h) : 0.);
    peak = std::max(peak, lp);
    out.h0.push_back(h);
    out.density.push_back(lp);
    out.minimum_effective_draws.push_back(minimum);
  }
  if (!std::isfinite(peak)) throw std::domain_error("sirens: grid and posterior samples have no common support");
  double norm = 0;
  for (std::size_t i = 0; i < grid.size(); ++i) {
    out.density[i] = std::exp(out.density[i] - peak);
    if (i) norm += .5*(grid[i]-grid[i-1])*(out.density[i-1]+out.density[i]);
  }
  if (!positive(norm)) throw std::domain_error("sirens: invalid posterior normalization");
  for (double& f : out.density) f /= norm;
  return out;
}

}  // namespace astronomy::gravitational_waves
