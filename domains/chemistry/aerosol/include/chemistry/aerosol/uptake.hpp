// Size-dependent condensation and evaporation in a closed parcel.
// One ideal, well-mixed, dry absorbing mode with fixed particle number.
#pragma once

#include <chemistry/aerosol/kohler.hpp>
#include <chemistry/aerosol/partition.hpp>

#include <cstddef>
#include <utility>
#include <vector>

namespace chemistry::aerosol {

struct GasTransport {
  double molar_mass_kg_mol;
  double diffusivity_m2_s;
  double accommodation;
};

inline double fuchs_sutugin(double knudsen, double accommodation) {
  detail::nonnegative(knudsen, "negative Knudsen number");
  if (!(accommodation >= 0 && accommodation <= 1)) throw std::invalid_argument("accommodation outside [0,1]");
  if (accommodation == 0) return 0;
  // Divide numerator and denominator by 1+Kn. This avoids Kn squared.
  return accommodation / (accommodation * ((1 + .377 * knudsen) / (1 + knudsen)) + (4. / 3) * knudsen);
}

inline double condensation_sink_s(double diameter_nm, double number_cm3, double temperature_K, GasTransport g) {
  detail::positive(diameter_nm, "diameter must be positive");
  detail::nonnegative(number_cm3, "negative particle number");
  detail::positive(temperature_K, "nonpositive temperature");
  detail::positive(g.molar_mass_kg_mol, "nonpositive molar mass");
  detail::positive(g.diffusivity_m2_s, "nonpositive diffusivity");
  double speed = std::sqrt(8 * R * temperature_K / (std::numbers::pi * g.molar_mass_kg_mol));
  double kn = 6e9 * g.diffusivity_m2_s / (diameter_nm * speed);
  double beta = fuchs_sutugin(kn, g.accommodation);
  return detail::checked(2e-3 * std::numbers::pi * g.diffusivity_m2_s * diameter_nm * number_cm3 * beta);
}

struct Condensable {
  Vapour inventory;
  double density_kg_m3;
  double kappa;
  GasTransport gas;
};

struct Parcel {
  double number_cm3;
  Constituent seed; // nonvolatile absorbing material
  std::vector<Condensable> compounds;
  std::vector<double> particle_ug_m3;

  DryMixture dry() const {
    detail::positive(seed.mass_ug_m3, "kinetic growth needs a positive absorbing seed");
    if (particle_ug_m3.size() != compounds.size()) throw std::invalid_argument("particle inventory size mismatch");
    std::vector<Constituent> solids{seed};
    for (std::size_t i = 0; i < compounds.size(); ++i) {
      const auto& c = compounds[i];
      detail::nonnegative(c.inventory.total_ug_m3, "negative compound inventory");
      if (particle_ug_m3[i] > c.inventory.total_ug_m3) throw std::invalid_argument("particle mass exceeds inventory");
      solids.push_back({particle_ug_m3[i], c.density_kg_m3, c.kappa});
    }
    return dry_mixture(solids, number_cm3);
  }
  // Thermodynamic limit, assuming all species can exchange.
  Partition equilibrium(double temperature_K = 298.15, double reference_K = 298.15) const {
    dry();
    std::vector<Vapour> vapours;
    for (const auto& c : compounds)
      vapours.push_back(c.inventory);
    return partition(vapours, seed.mass_ug_m3, temperature_K, reference_K);
  }
  // Instantaneous mixing with particle-free and vapour-free air.
  Parcel diluted(double retained_fraction) const {
    dry();
    if (!(retained_fraction > 0 && retained_fraction <= 1)) throw std::invalid_argument("dilution outside (0,1]");
    Parcel p = *this;
    p.number_cm3 *= retained_fraction;
    p.seed.mass_ug_m3 *= retained_fraction;
    for (auto& c : p.compounds)
      c.inventory.total_ug_m3 *= retained_fraction;
    for (auto& x : p.particle_ug_m3)
      x *= retained_fraction;
    p.dry();
    return p;
  }
};

struct UptakeControls {
  double atol_ug_m3 = 1e-8;
  double rtol = 1e-5;
  std::size_t max_attempts = 100000;
  bool extrapolate = true; // Richardson correction if admissible for every species
};

template <class State> struct Evolution {
  State parcel;
  std::size_t accepted = 0;
  std::size_t rejected = 0;
  std::size_t extrapolated = 0;
};

using Uptake = Evolution<Parcel>;

namespace detail {

class UptakeStepper {
  const Parcel& p;
  double temperature;
  std::vector<double> stars;
  std::vector<EffectiveBin> bins;

public:
  UptakeStepper(const Parcel& parcel, double temperature_K, double reference_K)
      : p(parcel), temperature(temperature_K), bins(p.compounds.size()) {
    double diameter = p.dry().diameter_nm;
    positive(temperature_K, "nonpositive temperature");
    positive(reference_K, "nonpositive reference temperature");
    for (const auto& c : p.compounds) {
      stars.push_back(saturation_ug_m3(c.inventory, temperature_K, reference_K));
      condensation_sink_s(diameter, p.number_cm3, temperature_K, c.gas);
    }
  }

  // Freeze only the collision rate during this substep. Backward Euler
  // leaves a coupled scalar equation in the new absorbing mass.
  void step(std::span<const double> old, double seconds, std::span<double> next) {
    double volume = p.seed.mass_ug_m3 / p.seed.density_kg_m3;
    for (std::size_t i = 0; i < old.size(); ++i)
      volume += old[i] / p.compounds[i].density_kg_m3;
    double diameter = nonzero(1e4 * std::cbrt((6 / std::numbers::pi) * volume / p.number_cm3));
    for (std::size_t i = 0; i < old.size(); ++i) {
      const auto& c = p.compounds[i];
      double tau = checked(seconds * condensation_sink_s(diameter, p.number_cm3, temperature, c.gas));
      double weight = tau / (1 + tau);
      bins[i] = {std::lerp(old[i], c.inventory.total_ug_m3, weight), weight * stars[i]};
    }
    double mass = phase_mass(bins, p.seed.mass_ug_m3).mass;
    for (std::size_t i = 0; i < old.size(); ++i)
      next[i] = condensed(bins[i], mass);
  }
  // Each coordinate stores particle mass only. Also control the error in its complement.
  static double scale_mass(double x, double y, double total) { return std::min(std::max(x, y), total - std::min(x, y)); }
  static void close(std::span<double>) {}
};

template <class Solver>
void integrate(Solver& solver, std::vector<double>& p, std::span<const double> totals, double seconds,
               UptakeControls control, auto& out) {
  detail::nonnegative(seconds, "negative simulation duration");
  detail::positive(control.atol_ug_m3, "absolute tolerance must be positive");
  detail::nonnegative(control.rtol, "negative relative tolerance");
  if (control.max_attempts == 0) throw std::invalid_argument("no integration budget");
  if (p.empty() || seconds == 0) return;
  std::vector<double> coarse(p.size()), half(p.size()), fine(p.size());
  double t = 0, h = seconds;
  while (t < seconds) {
    if (out.accepted + out.rejected >= control.max_attempts) throw std::runtime_error("uptake step budget exceeded");
    h = std::min(h, seconds - t);
    if (h * .5 == 0 || t + h == t) throw std::underflow_error("uptake time step underflow");
    solver.step(p, h, coarse);
    solver.step(p, h * .5, half);
    solver.step(half, h * .5, fine);
    double error = 0;
    bool extrapolate = control.extrapolate;
    for (std::size_t i = 0; i < p.size(); ++i) {
      double total = totals[i];
      double small = solver.scale_mass(p[i], fine[i], total);
      double scale = detail::checked(control.atol_ug_m3 + control.rtol * small);
      double delta = fine[i] - coarse[i];
      error = std::max(error, std::abs(delta) / scale);
      double corrected = fine[i] + delta;
      if (!(corrected >= 0 && corrected <= total)) extrapolate = false;
    }
    if (error <= 1) {
      for (std::size_t i = 0; i < p.size(); ++i)
        p[i] = extrapolate ? fine[i] + (fine[i] - coarse[i]) : fine[i];
      solver.close(p);
      t += h;
      ++out.accepted;
      if (extrapolate) ++out.extrapolated;
    } else
      ++out.rejected;
    h *= error == 0 ? 4 : std::clamp(.9 / std::sqrt(error), .1, 4.);
  }
}
} // namespace detail

// Fixed temperature and transport coefficients throughout one call.
// Use successive calls for piecewise-constant forcing.
inline Uptake evolve(Parcel initial, double seconds, double temperature_K = 298.15, UptakeControls control = {},
                     double reference_K = 298.15) {
  Uptake out{std::move(initial)};
  detail::UptakeStepper solver(out.parcel, temperature_K, reference_K);
  auto& p = out.parcel.particle_ug_m3;
  std::vector<double> totals;
  for (const auto& c : out.parcel.compounds)
    totals.push_back(c.inventory.total_ug_m3);
  detail::integrate(solver, p, totals, seconds, control, out);
  return out;
}

} // namespace chemistry::aerosol
