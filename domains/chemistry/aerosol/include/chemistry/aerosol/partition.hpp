// Absorptive partition into a single organic phase. Concentrations are
// micrograms per cubic metre of air, enthalpies are joules per mole.
#pragma once

#include <chemistry/aerosol/base.hpp>

#include <algorithm>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace chemistry::aerosol {

struct Vapour {
  double total_ug_m3;          // gas + particle
  double saturation_ref_ug_m3; // effective C* at the reference temperature
  double enthalpy_J_mol;       // constant effective enthalpy of vaporization
};

inline double saturation_ug_m3(Vapour v, double temperature_K, double reference_K = 298.15) {
  detail::positive(temperature_K, "nonpositive temperature");
  detail::positive(reference_K, "nonpositive reference temperature");
  detail::nonnegative(v.saturation_ref_ug_m3, "negative reference saturation concentration");
  detail::nonnegative(v.enthalpy_J_mol, "negative vaporization enthalpy");
  if (v.saturation_ref_ug_m3 == 0 || temperature_K == reference_K) return v.saturation_ref_ug_m3;
  // Clausius-Clapeyron for vapour pressure and ideal gas conversion to mass.
  const double dT = temperature_K - reference_K;
  double log_star = std::log(v.saturation_ref_ug_m3) + std::log(reference_K) - std::log(temperature_K) +
                    (v.enthalpy_J_mol / R) * (dT / temperature_K) / reference_K;
  return detail::nonzero(std::exp(log_star));
}

struct Sensitivity {
  double d_mass_d_K;
  std::vector<double> d_mass_d_total;
};
struct Partition {
  double mass_ug_m3; // includes nonvolatile absorbing seed
  std::vector<double> particle_ug_m3;
  std::vector<double> gas_ug_m3;
  std::vector<double> saturation_ug_m3;
  std::optional<Sensitivity> sensitivity;
};

namespace detail {

struct EffectiveBin {
  double total;
  double star;
};

// Positive solution of seed/M + sum(T_i/(M+C*_i)) = 1 if one exists.
// Clearing M first avoids locking onto the spurious all-gas root.
// Close to onset, form excess - M sum(T_i/(C*_i(M+C*_i))) to
// avoid losing a small supersaturation to cancellation at each iterate.
struct PhaseMass {
  double mass;
  bool threshold;
};

inline PhaseMass phase_mass(std::span<const EffectiveBin> bins, double seed) {
  long double core = seed, upper = seed;
  long double largest = 0, others = 0;
  EffectiveBin major{};
  bool zero_star = false;
  for (const auto& b : bins) {
    upper += b.total;
    if (b.star == 0) {
      core += b.total;
      zero_star = true;
    } else {
      long double load = static_cast<long double>(b.total) / b.star;
      others += std::min(load, largest);
      if (load > largest) {
        major = b;
        largest = load;
      }
    }
  }
  checked(static_cast<double>(upper));
  long double excess = largest == 0 ? -1.L : (static_cast<long double>(major.total) - major.star) / major.star + others;
  if (core == 0 && excess <= 0) return {0, excess == 0 || zero_star}; // appearance of phase or zero nonvolatile inventory
  if (core == upper) return {static_cast<double>(core), false};
  auto residual = [&](long double mass) {
    bool near = std::abs(excess) < .5L;
    long double r = core / mass + (near ? excess : -1);
    for (const auto& b : bins)
      if (b.star > 0) {
        long double f = b.total / (mass + b.star);
        r += near ? -f * (mass / b.star) : f;
      }
    return r;
  };
  // With no seed, the positive root is >= C*_min times excess.
  long double lo = core, hi = upper;
  if (lo == 0) {
    double smallest = major.star;
    for (const auto& b : bins)
      if (b.star > 0 && b.total > 0) smallest = std::min(smallest, b.star);
    lo = std::min(upper, smallest * excess);
  }
  if (!(lo > 0)) throw std::underflow_error("unrepresentable aerosol mass bracket");
  constexpr long double tol = 2 * std::numeric_limits<double>::epsilon();
  for (int it = 0; it < 100; ++it) {
    if (hi - lo <= tol * hi) return {nonzero(static_cast<double>(std::midpoint(lo, hi))), false};
    long double mid = hi > 4 * lo ? std::sqrt(hi) * std::sqrt(lo) : std::midpoint(lo, hi);
    if (residual(mid) > 0)
      lo = mid;
    else
      hi = mid;
  }
  throw std::runtime_error("absorbing phase mass failed to converge");
}

inline double condensed(EffectiveBin b, double mass) {
  if (b.star == 0) return b.total;
  if (mass > b.star) return b.total / (1 + b.star / mass);
  return b.total * (mass / b.star) / (1 + mass / b.star);
}

} // namespace detail

// Differentiation holds the seed, composition model and reference C* fixed.
// At a phase threshold the two-sided sensitivity is absent.
inline Partition partition(std::span<const Vapour> vapours, double seed_ug_m3, double temperature_K = 298.15,
                           double reference_K = 298.15) {
  detail::nonnegative(seed_ug_m3, "negative absorbing seed mass");
  detail::positive(temperature_K, "nonpositive temperature");
  detail::positive(reference_K, "nonpositive reference temperature");
  std::vector<detail::EffectiveBin> bins;
  for (const auto& v : vapours) {
    detail::nonnegative(v.total_ug_m3, "negative vapour inventory");
    bins.push_back({v.total_ug_m3, saturation_ug_m3(v, temperature_K, reference_K)});
  }
  auto [mass, kink] = detail::phase_mass(bins, seed_ug_m3);
  Partition result{mass, {}, {}, {}, std::nullopt};
  Sensitivity jacobian{0, std::vector<double>(vapours.size(), 0.)};
  long double inv_slope = 0, thermal = 0;
  if (mass > 0) inv_slope = static_cast<long double>(seed_ug_m3) / mass;
  for (std::size_t i = 0; i < bins.size(); ++i) {
    auto b = bins[i];
    double particle = detail::condensed(b, mass);
    double gas = mass > b.star ? b.total * (b.star / mass) / (1 + b.star / mass) : b.total - particle;
    result.particle_ug_m3.push_back(particle);
    result.gas_ug_m3.push_back(gas);
    result.saturation_ug_m3.push_back(b.star);
    if (mass > 0) {
      long double sum = static_cast<long double>(mass) + b.star;
      inv_slope += static_cast<long double>(b.total) / sum * (mass / sum);
      long double dlog = (vapours[i].enthalpy_J_mol / R / temperature_K - 1) / temperature_K;
      thermal += static_cast<long double>(particle) * (b.star / sum) * dlog;
    }
  }
  if (mass > 0) {
    jacobian.d_mass_d_K = detail::checked(static_cast<double>(-thermal / inv_slope));
    for (std::size_t i = 0; i < bins.size(); ++i)
      jacobian.d_mass_d_total[i] =
          detail::checked(static_cast<double>((mass / (static_cast<long double>(mass) + bins[i].star)) / inv_slope));
  }
  if (!kink) result.sensitivity = std::move(jacobian);
  return result;
}

} // namespace chemistry::aerosol
