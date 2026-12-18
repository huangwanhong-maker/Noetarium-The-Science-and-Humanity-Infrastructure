// Equilibrium estimates and synchronized block uncertainties for many states.
#pragma once

#include <molecular_science/geometry/geometry.hpp>
#include <molecular_science/sampling/free_energy.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace molecular_science::exchange {

using sampling::Series;
using sampling::Values;

struct Estimate {
  double value;
  double standard_error;
};

namespace detail {

inline void temperatures(Series kelvin) {
  if (kelvin.size() < 2) throw std::invalid_argument("exchange: need at least two temperatures");
  double previous = 0;
  for (double t : kelvin) {
    if (!(t > previous && std::isfinite(t) && std::isfinite(1/(geometry::gas_constant*t))))
      throw std::invalid_argument("exchange: temperatures must be positive, finite and strictly increasing");
    previous = t;
  }
}

struct Scatter {
  double mean = 0, m2 = 0;
  std::size_t count = 0;
  void add(double x) {
    const double delta = x-mean;
    mean += delta/++count;
    m2 += delta*(x-mean);
    if (!(std::isfinite(mean) && std::isfinite(m2) && m2 >= 0))
      throw std::range_error("exchange: unresolved block statistics");
  }
  Estimate jackknife(double value) const {
    return {value,std::sqrt(m2*((count-1.)/count))};
  }
};

inline std::size_t blocks(std::size_t n, std::size_t width) {
  if (!width || n%width || n/width < 2)
    throw std::invalid_argument("exchange: need two or more complete, equal-length blocks");
  return n/width;
}

} // namespace detail

// Single time series. Compare several block widths to check for a plateau.
inline Estimate blocked_mean(Series samples, std::size_t width) {
  const auto groups = detail::blocks(samples.size(),width);
  detail::Scatter means;
  for (std::size_t b = 0; b < groups; ++b) {
    double mean = 0;
    for (std::size_t i = 0; i < width; ++i) mean += (samples[b*width+i]-mean)/(i+1);
    means.add(mean);
  }
  return {means.mean,std::sqrt(means.m2/groups/(groups-1))};
}

struct Multistate {
  Estimate free_energy;       // reduced target f relative to state zero
  Estimate mean, variance;    // target observable mean and population variance
  std::vector<Estimate> states; // sampled-state reduced free energies
  double overlap_gap, weakest_gap, weight_effective_count;
  std::size_t blocks;
};

struct MbarOptions {
  double tolerance = 1e-10;
  int maximum_iterations = 10000;
  double minimum_gap = 0;  // optional stricter threshold for every fit
};

namespace detail {

struct Moments {
  double free_energy, mean, variance;
  Values states;
  double gap, effective;
};

inline Moments fit(const std::vector<Values>& u, Series target, Series observable, MbarOptions options) {
  const std::vector<std::size_t> counts(u.size(),target.size()/u.size());
  const auto model = sampling::mbar(u,counts,options.tolerance,options.maximum_iterations);
  if (model.gap < options.minimum_gap) throw std::domain_error("exchange: insufficient multistate overlap");
  const auto weights = model.reweight(target);
  const double mean = weights.mean(observable);
  double variance = 0;
  for (std::size_t i = 0; i < target.size(); ++i) {
    const auto d = observable[i]-mean;
    variance += weights.probability[i]*d*d;
  }
  if (!(std::isfinite(variance) && std::isfinite(weights.free_energy)))
    throw std::range_error("exchange: nonfinite target statistics");
  return {weights.free_energy,mean,variance,model.free_energy,model.gap,weights.effective_count};
}

} // namespace detail

// K sampled states and one sample per state at each saved sweep.
// Column t*K+i belongs to state i at sweep t. Each row holds one reduced
// potential evaluated on *every* column. Drop entire time blocks from all
// states together and re-solve MBAR, including the target normalization.
inline Multistate block_mbar(const std::vector<Values>& u, Series target, Series observable,
                             std::size_t sweeps_per_block, MbarOptions options = {}) {
  const auto k = u.size(), n = target.size();
  if (k < 2 || n%k || n != observable.size() ||
      !(options.minimum_gap >= 0 && options.minimum_gap <= 1))
    throw std::invalid_argument("exchange: invalid synchronized multistate samples or overlap threshold");
  const auto blocks = detail::blocks(n/k,sweeps_per_block);
  const auto width = k*sweeps_per_block;
  const auto full = detail::fit(u,target,observable,options);
  std::vector<Values> reduced(k,Values(n-width));
  Values t(n-width), y(n-width);
  detail::Scatter free_energy, mean, variance;
  std::vector<detail::Scatter> states(k);
  double weakest = full.gap;
  for (std::size_t b = 0; b < blocks; ++b) {
    const auto start = b*width;
    const auto omit = [&](Series input, Values& output) {
      std::copy_n(input.begin(),start,output.begin());
      std::copy(input.begin()+start+width,input.end(),output.begin()+start);
    };
    for (std::size_t i = 0; i < k; ++i) omit(u[i],reduced[i]);
    omit(target,t);
    omit(observable,y);
    const auto sample = detail::fit(reduced,t,y,options);
    free_energy.add(sample.free_energy);
    mean.add(sample.mean);
    variance.add(sample.variance);
    weakest = std::min(weakest,sample.gap);
    for (std::size_t i = 0; i < k; ++i) states[i].add(sample.states[i]);
  }
  Multistate result{free_energy.jackknife(full.free_energy),mean.jackknife(full.mean),
                    variance.jackknife(full.variance),{},full.gap,weakest,full.effective,blocks};
  for (std::size_t i = 0; i < k; ++i) result.states.push_back(states[i].jackknife(full.states[i]));
  return result;
}

// One temperature-independent potential in kJ/mol, with the same time-major
// layout as block_mbar. Integrate over configurations, excluding momenta.
inline Multistate temperature_mbar(Series kelvin, Series potential, Series observable, double target_kelvin,
                                  std::size_t sweeps_per_block, MbarOptions options = {}) {
  detail::temperatures(kelvin);
  if (!(target_kelvin > 0 && std::isfinite(target_kelvin) &&
        std::isfinite(1/(geometry::gas_constant*target_kelvin))) || potential.size() != observable.size())
    throw std::invalid_argument("exchange: invalid target temperature or observable length");
  const auto reduced = [&](double temperature) {
    Values row;
    row.reserve(potential.size());
    for (auto u : potential) row.push_back(u/(geometry::gas_constant*temperature));
    return row;
  };
  std::vector<Values> u;
  u.reserve(kelvin.size());
  for (double temperature : kelvin) u.push_back(reduced(temperature));
  return block_mbar(u,reduced(target_kelvin),observable,sweeps_per_block,options);
}

} // namespace molecular_science::exchange
