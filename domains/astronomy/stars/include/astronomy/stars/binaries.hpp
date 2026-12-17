// Circular, synchronous binary recipes. Masses and lengths in nominal solar units,
// returned periods in seconds, angular momenta and energies in SI. No spin reservoir.
#pragma once

#include <cmath>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>

#include <astronomy/stars/pulsations.hpp>
#include <astronomy/stars/tracks.hpp>

namespace astronomy::stars {

namespace detail {
inline void binary_positive(double value) {
  if (!(value > 0 && std::isfinite(value))) throw std::invalid_argument("stellar binary: finite positive input required");
}
}  // namespace detail

// Eggleton (1983), radius of the volume-equivalent Roche lobe divided by separation.
inline double roche_fraction(double mass_ratio) {
  detail::binary_positive(mass_ratio);
  const double x = std::cbrt(mass_ratio);
  return 0.49 * x * x / (0.6 * x * x + std::log1p(x));
}

struct CircularBinary {
  double donor, accretor, separation;

  void validate() const {
    for (double x : {donor, accretor, separation}) detail::binary_positive(x);
  }
  double donor_lobe() const { validate(); return separation * roche_fraction(donor / accretor); }
  double accretor_lobe() const { validate(); return separation * roche_fraction(accretor / donor); }
  double period_seconds() const {
    validate();
    const double a = separation * solar_radius;
    return 2 * std::numbers::pi * a * std::sqrt(a / (nominal_solar_mass_parameter * (donor + accretor)));
  }
  double angular_momentum() const {
    validate();
    return solar_mass * donor * accretor * std::sqrt(nominal_solar_mass_parameter * separation * solar_radius / (donor + accretor));
  }
  double orbital_energy() const {
    validate();
    return -nominal_solar_mass_parameter * solar_mass * donor * accretor / (2 * separation * solar_radius);
  }
};

// With masses and separation held fixed until contact, the first crossing of
// the donor lobe can be located exactly in the log-linear radius interpolant.
inline std::optional<double> first_overflow_age(const CircularBinary& binary, const EvolutionTrack& track) {
  const double lobe = binary.donor_lobe();
  if (std::abs(binary.donor / track.initial_mass() - 1) > 1e-12)
    throw std::invalid_argument("first_overflow_age: inconsistent donor mass");
  const auto& points = track.points();
  if (points.front().radius >= lobe) return points.front().age;
  for (std::size_t i = 1; i < points.size(); ++i) {
    const auto& a = points[i-1];
    const auto& b = points[i];
    if (b.radius >= lobe)
      return std::lerp(a.age, b.age, std::log(lobe / a.radius) / std::log(b.radius / a.radius));
  }
  return std::nullopt;
}

struct TransferLaw {
  double retained = 1;             // beta, accreted fraction of donor loss
  double specific_loss = 0;        // gamma, escaping specific angular momentum in units J/M
  void validate() const {
    if (!(retained >= 0 && retained <= 1 && specific_loss >= 0 && std::isfinite(specific_loss)))
      throw std::invalid_argument("TransferLaw: invalid retention or loss");
  }
};

// Constant beta and gamma over one episode. Integrate d ln J = gamma d ln M
// and recover a from J² = G a (M1 M2)² / M.
inline CircularBinary transfer_mass(const CircularBinary& initial, double lost_by_donor, TransferLaw law = {}) {
  initial.validate();
  law.validate();
  if (!(lost_by_donor >= 0 && lost_by_donor < initial.donor))
    throw std::invalid_argument("transfer_mass: donor must retain positive mass");
  const double d = initial.donor - lost_by_donor, a = initial.accretor + law.retained * lost_by_donor;
  const double log_change = (2 * law.specific_loss + 1) *
      std::log1p(-(1 - law.retained) * lost_by_donor / (initial.donor + initial.accretor)) -
      2 * (std::log1p(-lost_by_donor / initial.donor) + std::log1p(law.retained * lost_by_donor / initial.accretor));
  const CircularBinary next{d, a, initial.separation * std::exp(log_change)};
  next.validate();
  return next;
}

// d ln R_L / d ln M_donor. Self-limiting overflow requires a donor response
// d ln R_donor/d ln M_donor larger than this value on the timescale of interest.
inline double lobe_response(const CircularBinary& binary, TransferLaw law = {}) {
  binary.validate();
  law.validate();
  const double q = binary.donor / binary.accretor, x = std::cbrt(q);
  const double dlog_fraction = (2 - (1.2 * x * x + x / (1 + x)) / (0.6 * x * x + std::log1p(x))) / 3;
  const double dlog_a = (2 * law.specific_loss + 1) * (1 - law.retained) * q / (1 + q) - 2 + 2 * law.retained * q;
  return dlog_a + (1 + law.retained * q) * dlog_fraction;
}

struct EnvelopeBinding {
  double core_mass, core_radius;
  double energy;  // positive gravitational binding energy, J
};

// Gravitational term only. Integrate G m/r dm outward from a specified core
// boundary, linearly interpolating the radius across the first partial shell.
inline EnvelopeBinding envelope_binding(std::span<const PulsationPoint> star, double core_mass) {
  detail::check_pulsation_profile(star);
  const double boundary = core_mass * solar_mass;
  if (!(boundary > 0 && boundary < star.back().mass)) throw std::invalid_argument("envelope_binding: invalid core mass");
  double energy = 0, core_radius = 0;
  for (std::size_t i = 1; i < star.size(); ++i) {
    const auto& a = star[i-1];
    const auto& b = star[i];
    if (b.mass <= boundary || b.mass == a.mass) continue;
    const double lower = std::max(a.mass, boundary);
    const double r = std::lerp(a.radius, b.radius, (lower - a.mass) / (b.mass - a.mass));
    if (core_radius == 0) core_radius = r / solar_radius;
    energy += 0.5 * physis::spacetime::gravitational_constant * (lower / r + b.mass / b.radius) * (b.mass - lower);
  }
  return {core_mass, core_radius, energy};
}

// Alternative alpha-lambda prescription with caller-selected structure parameter.
inline EnvelopeBinding parameterized_envelope(double donor, double donor_radius, double core_mass,
                                              double core_radius, double lambda) {
  for (double x : {donor, donor_radius, core_mass, core_radius, lambda}) detail::binary_positive(x);
  if (!(core_mass < donor && core_radius < donor_radius)) throw std::invalid_argument("envelope: core must be inside donor");
  return {core_mass, core_radius, nominal_solar_mass_parameter * solar_mass *
          donor * (donor - core_mass) / (lambda * donor_radius * solar_radius)};
}

struct EnvelopeOutcome {
  CircularBinary candidate;   // formal energy solution even if the two components do not fit
  bool detached;
};

// The accretor retains its mass. Alpha is the fraction of released orbital
// binding energy used for ejection. No energy beyond the orbit is supplied.
inline EnvelopeOutcome common_envelope(const CircularBinary& initial, EnvelopeBinding envelope,
                                       double accretor_radius, double alpha) {
  initial.validate();
  for (double x : {envelope.core_mass, envelope.core_radius, envelope.energy, accretor_radius, alpha}) detail::binary_positive(x);
  if (!(envelope.core_mass < initial.donor && alpha <= 1))
    throw std::invalid_argument("common_envelope: invalid core mass or ejection efficiency");
  const double binding = envelope.energy / alpha - initial.orbital_energy();
  const double separation = nominal_solar_mass_parameter * solar_mass * envelope.core_mass *
                            initial.accretor / (2 * binding * solar_radius);
  CircularBinary next{envelope.core_mass, initial.accretor, separation};
  return {next, envelope.core_radius < next.donor_lobe() && accretor_radius < next.accretor_lobe()};
}

}  // namespace astronomy::stars
