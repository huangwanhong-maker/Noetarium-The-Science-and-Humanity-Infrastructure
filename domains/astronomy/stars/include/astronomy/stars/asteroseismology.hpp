// Two-cavity asymptotics for dipole mixed modes. All cyclic frequencies in Hz.
// See stars/asteroseismology.md for the phase convention and inference limits.
#pragma once

#include <astronomy/stars/pulsations.hpp>
#include <calx/linalg/qr.hpp>
#include <calx/solvers/roots.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace astronomy::stars::asteroseismology {

// Pure dipole acoustic frequencies at relative integer order x are
// reference_hz + separation_hz * (x + curvature*x*x/2).
struct AcousticComb {
  double reference_hz, separation_hz;
  double curvature = 0;
};

struct DipolePattern {
  AcousticComb acoustic;
  double period_spacing_s;   // asymptotic dipole gravity-mode spacing
  double coupling;           // 0 < q <= 1
  double gravity_phase;      // theta_g / pi = 1/(nu * period_spacing_s) - gravity_phase
};

struct Phase {
  double order;              // integer at a mixed-mode frequency, increasing with frequency
  double stretched_period_s;
  double zeta;               // asymptotic gravity-cavity inertia fraction at a root
  double local_spacing_hz;   // d nu / d order
  double coupling_derivative; // partial derivative of order with respect to q
};

struct MixedMode {
  std::int64_t order;
  double frequency_hz, stretched_period_s, zeta, local_spacing_hz;
};

namespace detail {

inline bool positive(double x) { return x > 0 && std::isfinite(x); }

inline double resolved(long double x) {
  if (!(std::abs(x) <= std::numeric_limits<double>::max()))
    throw std::range_error("asteroseismology: unresolved numerical scale");
  return static_cast<double>(x);
}

inline void check(const AcousticComb& comb) {
  if (!positive(comb.reference_hz) || !positive(comb.separation_hz) || !std::isfinite(comb.curvature))
    throw std::invalid_argument("asteroseismology: invalid acoustic comb");
}

inline void check(const DipolePattern& model) {
  check(model.acoustic);
  if (!positive(model.period_spacing_s) || !(model.coupling > 0 && model.coupling <= 1) ||
      !std::isfinite(model.gravity_phase))
    throw std::invalid_argument("asteroseismology: invalid period, coupling or gravity phase");
}

struct AcousticPhase {
  double winding, derivative_hz_inv, coupling_derivative;
};

// Unwrap atan2(sin(theta_p), q*cos(theta_p)) by restoring the acoustic
// order. No tangent evaluation, even where both tangent functions diverge.
inline AcousticPhase acoustic(const AcousticComb& comb, double q, double frequency) {
  if (!positive(frequency)) throw std::invalid_argument("asteroseismology: expected a positive frequency");
  const auto offset = (static_cast<long double>(frequency)-comb.reference_hz)/comb.separation_hz;
  const auto slope = std::sqrt(1+2*comb.curvature*offset);
  if (!(slope > 0 && std::isfinite(slope)))
    throw std::domain_error("asteroseismology: outside the increasing acoustic branch");
  const auto x = 2*offset/(1+slope);
  if (!(std::abs(x) < 1e10L)) throw std::range_error("asteroseismology: unresolved acoustic order");
  const auto whole = std::round(x);
  const auto angle = std::numbers::pi_v<long double>*(x-whole);
  const auto s = std::sin(angle), c = std::cos(angle);
  const auto d = s*s+(q*c)*(q*c);
  const auto derivative = resolved((q/d)/slope/comb.separation_hz);
  if (!(derivative > 0)) throw std::range_error("asteroseismology: unresolved acoustic derivative");
  return {resolved(whole+std::atan2(s,q*c)/std::numbers::pi_v<long double>),derivative,
          resolved(-s*c/(std::numbers::pi_v<long double>*d))};
}

inline Phase evaluate(const DipolePattern& model, double frequency) {
  const auto p = acoustic(model.acoustic,model.coupling,frequency);
  const long double period = 1.L/frequency;
  const long double g = period/model.period_spacing_s;
  if (!(g > 0 && g < 1e10L && std::abs(model.gravity_phase) < 1e10))
    throw std::range_error("asteroseismology: unresolved gravity order");
  const auto zeta = resolved(1/(1+p.derivative_hz_inv*static_cast<long double>(frequency)/g));
  const auto spacing = resolved(zeta*static_cast<long double>(frequency)/g);
  if (!positive(spacing) || !(zeta > 0 && zeta <= 1))
    throw std::range_error("asteroseismology: unresolved mixed-mode spacing");
  return {resolved(p.winding-g+model.gravity_phase),resolved(period-model.period_spacing_s*p.winding),
          zeta,spacing,p.coupling_derivative};
}

// A numerically computed root used as a window endpoint can be a few
// roundoff units to either side of its integer order.
inline double boundary_slack(double frequency, const Phase& p) {
  const double scale = std::max({1.,std::abs(p.order),frequency/p.local_spacing_hz});
  return std::min(1e-7,4*std::numeric_limits<double>::epsilon()*scale);
}

inline MixedMode root(const DipolePattern& model, std::int64_t k, double lower, double upper) {
  auto residual = [&](double f) { return evaluate(model,f).order-k; };
  const double left = residual(lower), right = residual(upper);
  double frequency;
  if (left > 0 && left <= boundary_slack(lower,evaluate(model,lower))) frequency = lower;
  else if (right < 0 && -right <= boundary_slack(upper,evaluate(model,upper))) frequency = upper;
  else {
    if (left > 0 || right < 0) throw std::domain_error("asteroseismology: root outside bracket");
    const auto r = calx::solvers::brent(residual,lower,upper,0.);
    if (!r.converged) throw std::runtime_error("asteroseismology: root iteration failed");
    frequency = r.x;
  }
  const auto p = evaluate(model,frequency);
  if (std::abs(p.order-k) > 1e-7 || frequency+p.local_spacing_hz == frequency)
    throw std::range_error("asteroseismology: mixed mode below frequency resolution");
  return {k,frequency,p.stretched_period_s,p.zeta,p.local_spacing_hz};
}

} // namespace detail

// An acoustic anchor, phase and coupling still require a model or observations.
inline DipolePattern from_scales(const SeismicScales& scales, double reference_hz, double coupling,
                                 double gravity_phase, double curvature = 0, double inner_m = 0,
                                 double outer_m = std::numeric_limits<double>::infinity()) {
  const auto spacing = scales.gravity_period_spacing(1,inner_m,outer_m);
  if (!spacing) throw std::domain_error("asteroseismology: no resolved gravity cavity");
  DipolePattern model{{reference_hz,scales.large_separation_hz(),curvature},*spacing,coupling,gravity_phase};
  detail::check(model);
  return model;
}

inline Phase phase(const DipolePattern& model, double frequency_hz) {
  detail::check(model);
  return detail::evaluate(model,frequency_hz);
}

// Monotone order counts the roots in a closed frequency window. Compute
// each by its integer label, avoiding a resolution-dependent frequency scan.
inline std::vector<MixedMode> mixed_modes(const DipolePattern& model, double lower_hz, double upper_hz,
                                          std::size_t maximum_modes = 100000) {
  detail::check(model);
  if (!(lower_hz < upper_hz) || !maximum_modes)
    throw std::invalid_argument("asteroseismology: invalid spectral window or budget");
  const auto low = detail::evaluate(model,lower_hz), high = detail::evaluate(model,upper_hz);
  const auto first = static_cast<std::int64_t>(std::ceil(low.order-detail::boundary_slack(lower_hz,low)));
  const auto last = static_cast<std::int64_t>(std::floor(high.order+detail::boundary_slack(upper_hz,high)));
  if (last < first) return {};
  const auto count = static_cast<std::uint64_t>(last-first)+1;
  if (count > maximum_modes) throw std::length_error("asteroseismology: too many mixed modes");
  std::vector<MixedMode> result;
  result.reserve(static_cast<std::size_t>(count));
  for (auto k = first; k <= last; ++k) {
    const auto mode = detail::root(model,k,lower_hz,upper_hz);
    if (!result.empty() && !(mode.frequency_hz > result.back().frequency_hz))
      throw std::range_error("asteroseismology: unresolved adjacent mixed modes");
    result.push_back(mode);
  }
  return result;
}

struct Rotation {
  double core_hz, envelope_hz;  // signed Omega/(2*pi)
};

struct Component {
  int m;
  double frequency_hz, relative_power;
};

inline double splitting(double zeta, Rotation rotation) {
  if (!(zeta >= 0 && zeta <= 1 && std::isfinite(rotation.core_hz) && std::isfinite(rotation.envelope_hz)))
    throw std::invalid_argument("asteroseismology: invalid trapping or rotation");
  return detail::resolved(.5L*zeta*rotation.core_hz+(1.L-zeta)*rotation.envelope_hz);
}

// First-order, aligned, slow rotation. Inclination is relative to the line of sight.
inline std::array<Component,3> triplet(const MixedMode& mode, Rotation rotation, double inclination_rad) {
  const auto delta = splitting(mode.zeta,rotation);
  if (!(inclination_rad >= 0 && inclination_rad <= std::numbers::pi &&
        mode.frequency_hz > std::abs(delta) && std::isfinite(mode.frequency_hz+std::abs(delta))))
    throw std::invalid_argument("asteroseismology: invalid inclination or triplet frequency");
  const double c = std::cos(inclination_rad), s = std::sin(inclination_rad);
  return {{{-1,mode.frequency_hz-delta,.5*s*s},{0,mode.frequency_hz,c*c},{1,mode.frequency_hz+delta,.5*s*s}}};
}

struct Splitting {
  double zeta, splitting_hz, sigma_hz;
};

struct RotationFit {
  Rotation rotation;
  calx::linalg::Matrix covariance; // core then envelope, Hz^2
  double chi_square;
  std::size_t degrees_of_freedom;
};

namespace detail {

// Whitened least squares with column scaling and an explicit numerical rank test.
struct LinearFit {
  std::vector<double> solution;
  calx::linalg::Matrix covariance;
};
inline LinearFit linear(calx::linalg::Rectangular a, std::span<const double> b) {
  std::vector<double> scale(a.cols);
  for (std::size_t j = 0; j < a.cols; ++j) {
    for (std::size_t i = 0; i < a.rows; ++i)
      scale[j] = std::max(scale[j],std::abs(resolved(a(i,j))));
    if (!(scale[j] > 0)) throw std::domain_error("asteroseismology: unconstrained parameter");
    for (std::size_t i = 0; i < a.rows; ++i) a(i,j) /= scale[j];
  }
  const auto qr = calx::linalg::qr(std::move(a),true,1e-11);
  if (qr.rank != scale.size()) throw std::domain_error("asteroseismology: rank-deficient fit");
  auto x = calx::linalg::least_squares(qr,b);
  auto covariance = calx::linalg::normal_inverse(qr);
  for (std::size_t i = 0; i < scale.size(); ++i) {
    x[i] = resolved(x[i]/scale[i]);
    for (std::size_t j = 0; j < scale.size(); ++j)
      covariance(i,j) = resolved(static_cast<long double>(covariance(i,j))/scale[i]/scale[j]);
    if (!(covariance(i,i) > 0)) throw std::range_error("asteroseismology: unresolved uncertainty");
  }
  return {std::move(x),std::move(covariance)};
}

} // namespace detail

// Independent Gaussian errors on one splitting per multiplet, fixed zeta.
inline RotationFit fit_rotation(std::span<const Splitting> data) {
  if (data.size() < 2) throw std::invalid_argument("asteroseismology: need at least two splittings");
  calx::linalg::Rectangular design(data.size(),2);
  std::vector<double> y;
  for (std::size_t i = 0; i < data.size(); ++i) {
    const auto [z,delta,sigma] = data[i];
    if (!(z >= 0 && z <= 1 && detail::positive(sigma) && std::isfinite(delta)))
      throw std::invalid_argument("asteroseismology: invalid splitting observation");
    design(i,0) = .5*z/sigma;
    design(i,1) = (1-z)/sigma;
    y.push_back(detail::resolved(delta/sigma));
  }
  auto fit = detail::linear(std::move(design),y);
  const Rotation r{fit.solution[0],fit.solution[1]};
  long double chi = 0;
  for (const auto& point : data) {
    const long double residual = (point.splitting_hz-splitting(point.zeta,r))/point.sigma_hz;
    chi += residual*residual;
  }
  return {r,std::move(fit.covariance),detail::resolved(chi),data.size()-2};
}


struct Centroid {
  double frequency_hz, sigma_hz;  // unsplit dipole centroid and known independent error
};

struct SearchOptions {
  double minimum_period_s, maximum_period_s;
  double minimum_coupling = .04, maximum_coupling = .8;
  std::size_t period_samples = 0;  // zero chooses a grid from the observed period span
  std::size_t coupling_samples = 20, alias_limit = 12, iteration_limit = 40;
};

struct PatternFit {
  DipolePattern model;
  std::vector<MixedMode> matched;       // same order as the supplied centroids
  std::vector<double> residual_sigma;   // (prediction-observation)/sigma
  calx::linalg::Matrix covariance;      // period spacing, coupling, gravity phase
  double chi_square;
  std::size_t degrees_of_freedom, iterations;
  bool at_boundary;
};

struct PatternSearch {
  std::vector<PatternFit> solutions;  // distinct order gaps, lowest chi-square first
  std::size_t period_samples, attempted, failed;
};

namespace detail {

inline void check_data(const AcousticComb& comb, std::span<const Centroid> data, const SearchOptions& options) {
  check(comb);
  if (data.size() < 4 || !(positive(options.minimum_period_s) && positive(options.maximum_period_s) &&
        positive(1/options.minimum_period_s) && positive(1/options.maximum_period_s) &&
        1/options.minimum_period_s > 1/options.maximum_period_s && options.minimum_coupling > 0 &&
        options.minimum_coupling < options.maximum_coupling && options.maximum_coupling <= 1) ||
      options.period_samples == 1 || options.coupling_samples < 2 || !options.alias_limit ||
      options.alias_limit > 128 || !options.iteration_limit)
    throw std::invalid_argument("asteroseismology: invalid inference bounds, data count or budget");
  double previous = 0;
  for (auto [nu,sigma] : data) {
    if (!(nu > previous && positive(nu) && positive(sigma) &&
          sigma > 16*std::numeric_limits<double>::epsilon()*nu))
      throw std::invalid_argument("asteroseismology: need ordered distinct centroids with resolved errors");
    previous = nu;
  }
  evaluate({comb,options.minimum_period_s,options.minimum_coupling,0},data.front().frequency_hz);
  evaluate({comb,options.maximum_period_s,options.maximum_coupling,0},data.back().frequency_hz);
}

struct Seed {
  DipolePattern model;
  std::vector<std::int64_t> labels;
  double score;
};

inline bool same_gaps(const Seed& a, const Seed& b) {
  for (std::size_t i = 1; i < a.labels.size(); ++i)
    if (a.labels[i]-a.labels.front() != b.labels[i]-b.labels.front()) return false;
  return true;
}

// Profile the cyclic phase on a coarse inverse-period by log-coupling grid.
// The score here is a first-order frequency residual only for initialization.
// Retain at most one starting point per distinct vector of order gaps.
inline std::vector<Seed> seeds(const AcousticComb& comb, std::span<const Centroid> data,
                               const SearchOptions& bounds, std::size_t steps) {
  const auto n = data.size();
  std::vector<Seed> starts;
  std::vector<AcousticPhase> p(n);
  std::vector<double> order(n), weight(n);
  const auto less = [](const Seed& a, const Seed& b) { return a.score < b.score; };
  const double turn = 2*std::numbers::pi;
  Seed seed{{comb,0,0,0},std::vector<std::int64_t>(n),0};
  for (std::size_t h = 0; h < bounds.coupling_samples; ++h) {
    const double t = static_cast<double>(h)/(bounds.coupling_samples-1);
    const auto q = std::clamp(std::exp(std::lerp(std::log(bounds.minimum_coupling),
        std::log(bounds.maximum_coupling),t)),bounds.minimum_coupling,bounds.maximum_coupling);
    for (std::size_t i = 0; i < n; ++i) p[i] = acoustic(comb,q,data[i].frequency_hz);
    for (std::size_t m = 0; m < steps; ++m) {
      const double u = std::lerp(1/bounds.maximum_period_s,1/bounds.minimum_period_s,
                                 static_cast<double>(m)/(steps-1));
      double cosine = 0, sine = 0;
      for (std::size_t i = 0; i < n; ++i) {
        const auto [nu,sigma] = data[i];
        order[i] = p[i].winding-u/nu;
        const double angle = turn*std::remainder(order[i],1.);
        cosine += std::cos(angle);
        sine += std::sin(angle);
        weight[i] = 1/((p[i].derivative_hz_inv+u/nu/nu)*sigma);
      }
      const double offset = std::atan2(-sine,cosine)/turn;
      long double w = 0, total = 0;
      bool valid = true;
      for (std::size_t i = 0; i < n; ++i) {
        const auto k = std::llround(order[i]+offset);
        if (i && k <= seed.labels[i-1]) { valid = false; break; }
        seed.labels[i] = k;
        const long double wi = static_cast<long double>(weight[i])*weight[i];
        total += wi*(k-order[i]);
        w += wi;
      }
      if (!valid || !(w > 0 && std::isfinite(w))) continue;
      const auto e = resolved(total/w);
      long double score = 0;
      for (std::size_t i = 0; i < n; ++i) {
        const long double r = (order[i]-seed.labels[i]+e)*weight[i];
        score += r*r;
      }
      if (starts.size() == bounds.alias_limit && score >= starts.back().score) continue;
      seed.model = {comb,std::clamp(1/u,bounds.minimum_period_s,bounds.maximum_period_s),q,e};
      seed.score = resolved(score);
      const auto equal = std::find_if(starts.begin(),starts.end(),[&](const Seed& s) { return same_gaps(s,seed); });
      if (equal != starts.end()) {
        if (equal->score <= seed.score) continue;
        starts.erase(equal);
      }
      starts.insert(std::lower_bound(starts.begin(),starts.end(),seed,less),seed);
      if (starts.size() > bounds.alias_limit) starts.pop_back();
    }
  }
  return starts;
}

// Find the assigned root close to a measured centroid without crossing
// the turning point of the adopted quadratic acoustic comb.
inline MixedMode near_peak(const DipolePattern& model, double nu, std::int64_t k) {
  const auto start = evaluate(model,nu);
  const auto residual = start.order-k;
  if (residual == 0) return {k,nu,start.stretched_period_s,start.zeta,start.local_spacing_hz};
  const double sign = residual > 0 ? -1 : 1;
  double limit = sign < 0 ? nu : std::numeric_limits<double>::infinity();
  const auto& comb = model.acoustic;
  if (comb.curvature*sign < 0) {
    const auto turn = comb.reference_hz-.5*comb.separation_hz/comb.curvature;
    limit = std::min(limit,std::abs(nu-turn));
  }
  double previous = 0, step = std::max(1.25*std::abs(residual)*start.local_spacing_hz,
                                     8*std::numeric_limits<double>::epsilon()*nu);
  for (int iteration = 0; iteration < 64; ++iteration) {
    if (step >= limit) step = std::midpoint(previous,limit);
    const double other = nu+sign*step;
    if (!(step > previous && step < limit && positive(other))) break;
    if (sign*(evaluate(model,other).order-k) >= 0)
      return root(model,k,std::min(nu,other),std::max(nu,other));
    previous = step;
    step *= 2;
  }
  throw std::domain_error("asteroseismology: order lies outside the acoustic branch");
}

struct Evaluation {
  std::vector<MixedMode> modes;
  std::vector<double> residuals;
  calx::linalg::Rectangular design;
  double chi_square;
};

inline Evaluation frequencies(const DipolePattern& model, std::span<const Centroid> data,
                              std::span<const std::int64_t> labels) {
  Evaluation f{{},{},calx::linalg::Rectangular(data.size(),3),0};
  long double score = 0;
  for (std::size_t i = 0; i < data.size(); ++i) {
    const auto mode = near_peak(model,data[i].frequency_hz,labels[i]);
    const auto [nu,sigma] = data[i];
    const auto residual = resolved((mode.frequency_hz-nu)/sigma);
    score += static_cast<long double>(residual)*residual;
    f.modes.push_back(mode);
    f.residuals.push_back(residual);
    // Negative frequency Jacobian, obtained by implicit differentiation.
    const auto scale = mode.local_spacing_hz/sigma;
    f.design(i,0) = scale/mode.frequency_hz/model.period_spacing_s/model.period_spacing_s;
    f.design(i,1) = scale*acoustic(model.acoustic,model.coupling,mode.frequency_hz).coupling_derivative;
    f.design(i,2) = scale;
  }
  f.chi_square = resolved(score);
  return f;
}

// Solve each possible active set of the two bounded variables. The
// intercept is free because changing it by an integer just renumbers modes.
inline std::array<double,3> step(const DipolePattern& m, const Evaluation& f, const SearchOptions& bounds) {
  const std::array<double,2> low{bounds.minimum_period_s-m.period_spacing_s,bounds.minimum_coupling-m.coupling};
  const std::array<double,2> high{bounds.maximum_period_s-m.period_spacing_s,bounds.maximum_coupling-m.coupling};
  std::array<double,3> best{};
  double minimum = f.chi_square;
  for (unsigned code = 0; code < 9; ++code) {
    std::array<double,3> change{};
    std::vector<std::size_t> free;
    auto rhs = f.residuals;
    for (std::size_t j = 0; j < 3; ++j) {
      const unsigned choice = j == 0 ? code%3 : j == 1 ? code/3 : 0;
      if (!choice) free.push_back(j);
      else {
        change[j] = choice == 1 ? low[j] : high[j];
        for (std::size_t i = 0; i < rhs.size(); ++i) rhs[i] -= change[j]*f.design(i,j);
      }
    }
    calx::linalg::Rectangular design(rhs.size(),free.size());
    for (std::size_t i = 0; i < rhs.size(); ++i)
      for (std::size_t j = 0; j < free.size(); ++j) design(i,j) = f.design(i,free[j]);
    const auto fit = linear(std::move(design),rhs);
    for (std::size_t j = 0; j < free.size(); ++j) change[free[j]] = fit.solution[j];
    if (change[0] < low[0] || change[0] > high[0] || change[1] < low[1] || change[1] > high[1]) continue;
    if (!code) return change;
    long double value = 0;
    for (std::size_t i = 0; i < rhs.size(); ++i) {
      long double residual = f.residuals[i];
      for (std::size_t j = 0; j < 3; ++j) residual -= f.design(i,j)*change[j];
      value += residual*residual;
    }
    if (value < minimum) { best = change; minimum = static_cast<double>(value); }
  }
  return best;
}

inline PatternFit refine(const Seed& seed, std::span<const Centroid> data, const SearchOptions& bounds) {
  auto model = seed.model;
  auto current = frequencies(model,data,seed.labels);
  std::size_t iterations = 0;
  for (;;) {
    const auto delta = step(model,current,bounds);
    long double move = 0;
    for (std::size_t i = 0; i < data.size(); ++i) {
      long double d = 0;
      for (std::size_t j = 0; j < 3; ++j) d += current.design(i,j)*delta[j];
      move += d*d;
    }
    if (move <= 1e-14*(1+current.chi_square)) break;
    if (iterations == bounds.iteration_limit) throw std::runtime_error("asteroseismology: fit iteration limit");
    bool improved = false;
    for (double fraction = 1; fraction > 1e-8; fraction *= .5) {
      auto trial = model;
      trial.period_spacing_s = std::clamp(model.period_spacing_s+fraction*delta[0],
                                          bounds.minimum_period_s,bounds.maximum_period_s);
      trial.coupling = std::clamp(model.coupling+fraction*delta[1],
                                  bounds.minimum_coupling,bounds.maximum_coupling);
      trial.gravity_phase = model.gravity_phase+fraction*delta[2];
      try {
        auto next = frequencies(trial,data,seed.labels);
        if (next.chi_square < current.chi_square) {
          model = trial;
          current = std::move(next);
          improved = true;
          break;
        }
      } catch (const std::domain_error&) {
        // A smaller update can keep all roots within the acoustic branch.
      }
    }
    if (!improved) throw std::runtime_error("asteroseismology: no improving frequency step");
    ++iterations;
  }
  auto covariance = linear(current.design,current.residuals).covariance;
  auto cycles = std::floor(model.gravity_phase);
  model.gravity_phase -= cycles;
  // A tiny negative phase can round to exactly one after reduction.
  if (model.gravity_phase == 1) {
    ++cycles;
    model.gravity_phase = 0;
  }
  for (auto& mode : current.modes) mode.order -= static_cast<std::int64_t>(cycles);
  const bool edge = model.period_spacing_s == bounds.minimum_period_s || model.period_spacing_s == bounds.maximum_period_s ||
                    model.coupling == bounds.minimum_coupling || model.coupling == bounds.maximum_coupling;
  return {model,std::move(current.modes),std::move(current.residuals),std::move(covariance),current.chi_square,
          data.size()-3,iterations,edge};
}

} // namespace detail

// Blind to radial orders, conditional on a specified pure acoustic comb.
// Centroids must be sorted by increasing frequency. Missing modes are allowed.
inline PatternSearch infer_pattern(const AcousticComb& comb, std::span<const Centroid> observations,
                                    SearchOptions bounds) {
  detail::check_data(comb,observations,bounds);
  const auto span = 1/observations.front().frequency_hz-1/observations.back().frequency_hz;
  constexpr std::size_t budget = 20000000;
  auto samples = bounds.period_samples;
  if (!samples) {
    const double intervals = std::ceil(10*span*(1/bounds.minimum_period_s-1/bounds.maximum_period_s));
    if (!(intervals >= 0 && intervals < budget))
      throw std::length_error("asteroseismology: unresolved inverse-period grid");
    samples = std::max<std::size_t>(11,1+static_cast<std::size_t>(intervals));
  }
  if (samples > budget/bounds.coupling_samples/observations.size())
    throw std::length_error("asteroseismology: narrow the search or reduce grid density");
  const auto starts = detail::seeds(comb,observations,bounds,samples);
  PatternSearch result{{},samples,starts.size(),0};
  for (const auto& seed : starts) {
    try {
      result.solutions.push_back(detail::refine(seed,observations,bounds));
    } catch (const std::domain_error&) {
      ++result.failed; // singular local fit or incompatible mode assignment
    } catch (const std::runtime_error&) {
      ++result.failed; // unresolved frequency or exhausted iterations
    }
  }
  if (result.solutions.empty()) throw std::runtime_error("asteroseismology: no resolvable mixed-mode fit");
  std::sort(result.solutions.begin(),result.solutions.end(),
            [](const PatternFit& a, const PatternFit& b) { return a.chi_square < b.chi_square; });
  return result;
}

} // namespace astronomy::stars::asteroseismology
