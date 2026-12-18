// Moving dry particle populations sharing one gas reservoir per compound.
// No redistribution across fixed size bins or particle-number sources.
#pragma once

#include <chemistry/aerosol/activation.hpp>
#include <chemistry/aerosol/uptake.hpp>

namespace chemistry::aerosol {

struct Section {
  double number_cm3;
  Constituent seed;
  std::vector<double> particle_ug_m3;
};

struct SectionalParcel {
  std::vector<Condensable> compounds; // total inventory includes all sections and gas
  std::vector<Section> sections;
  double organic_tension_N_m = 0; // zero selects a flat organic interface

  std::vector<double> gas_ug_m3() const {
    if (sections.empty()) throw std::invalid_argument("need a particle section");
    std::vector<long double> remaining;
    for (const auto& c : compounds)
      remaining.push_back(detail::nonnegative(c.inventory.total_ug_m3, "negative compound inventory"));
    for (const auto& b : sections) {
      if (b.particle_ug_m3.size() != compounds.size()) throw std::invalid_argument("section inventory size mismatch");
      for (std::size_t j = 0; j < compounds.size(); ++j)
        remaining[j] -= detail::nonnegative(b.particle_ug_m3[j], "negative section mass");
    }
    std::vector<double> gas;
    for (std::size_t j = 0; j < compounds.size(); ++j) {
      double tol = 8 * std::numeric_limits<double>::epsilon() * compounds[j].inventory.total_ug_m3;
      if (remaining[j] < -tol) throw std::invalid_argument("particle masses exceed shared inventory");
      gas.push_back(std::max(0., static_cast<double>(remaining[j])));
    }
    return gas;
  }

  std::vector<Mode> dry_modes() const {
    gas_ug_m3();
    std::vector<Mode> modes;
    for (const auto& b : sections) {
      detail::positive(b.seed.mass_ug_m3, "each section requires absorbing seed");
      std::vector<Constituent> solids{b.seed};
      for (std::size_t j = 0; j < compounds.size(); ++j)
        solids.push_back({b.particle_ug_m3[j], compounds[j].density_kg_m3, compounds[j].kappa});
      auto d = dry_mixture(solids, b.number_cm3);
      modes.push_back({b.number_cm3, d.diameter_nm, 1, d.kappa});
    }
    return modes;
  }
};

using SectionalUptake = Evolution<SectionalParcel>;

namespace detail {

class SectionalStepper {
  const SectionalParcel& parcel;
  const std::size_t n;
  const double temperature;
  std::vector<double> stars, kelvin, diameter, mass;
  std::vector<long double> retained, uptake;

public:
  SectionalStepper(const SectionalParcel& system, double temperature_K, double reference_K)
      : parcel(system), n(system.compounds.size()), temperature(temperature_K), diameter(system.sections.size()),
        mass(diameter.size()), retained(diameter.size()), uptake(diameter.size()) {
    positive(temperature, "nonpositive temperature");
    positive(reference_K, "nonpositive reference temperature");
    nonnegative(system.organic_tension_N_m, "negative organic surface tension");
    auto modes = system.dry_modes();
    for (const auto& c : system.compounds) {
      stars.push_back(saturation_ug_m3(c.inventory, temperature, reference_K));
      condensation_sink_s(modes.front().median_nm, modes.front().number_cm3, temperature, c.gas);
      kelvin.push_back(
          checked(4e9 * system.organic_tension_N_m * c.gas.molar_mass_kg_mol / (R * temperature * c.density_kg_m3)));
    }
  }

  // Layout is gas row, then one row per section. Lag mass, diameter
  // and curvature, and solve the arrowhead linear exchange system exactly.
  void step(std::span<const double> old, double h, std::span<double> next) {
    for (std::size_t i = 0; i < diameter.size(); ++i) {
      const auto& b = parcel.sections[i];
      mass[i] = b.seed.mass_ug_m3;
      double volume = b.seed.mass_ug_m3 / b.seed.density_kg_m3;
      for (std::size_t j = 0; j < n; ++j) {
        double p = old[(i + 1) * n + j];
        mass[i] += p;
        volume += p / parcel.compounds[j].density_kg_m3;
      }
      checked(mass[i]);
      diameter[i] = nonzero(1e4 * std::cbrt((6 / std::numbers::pi) * volume / b.number_cm3));
    }
    for (std::size_t j = 0; j < n; ++j) {
      const auto& c = parcel.compounds[j];
      long double source = old[j], den = 1;
      for (std::size_t i = 0; i < diameter.size(); ++i) {
        long double tau = checked(h * condensation_sink_s(diameter[i], parcel.sections[i].number_cm3, temperature, c.gas));
        double star = stars[j];
        if (star > 0 && kelvin[j] > 0 && tau > 0) star = nonzero(std::exp(std::log(star) + kelvin[j] / diameter[i]));
        long double z = tau * star / mass[i];
        if (!std::isfinite(z)) throw std::overflow_error("sectional volatility outside numeric range");
        retained[i] = 1 / (1 + z);
        uptake[i] = tau / (1 + z);
        source += old[(i + 1) * n + j] * (z / (1 + z));
        den += uptake[i];
      }
      long double gas = source / den;
      next[j] = checked(static_cast<double>(gas));
      for (std::size_t i = 0; i < diameter.size(); ++i) {
        std::size_t k = (i + 1) * n + j;
        next[k] = checked(static_cast<double>(retained[i] * old[k] + uptake[i] * gas));
      }
    }
  }

  // Gas is explicit and gets its own error control.
  static double scale_mass(double x, double y, double) { return std::max(x, y); }

  // Remove floating point drift in the largest reservoir, preserving small traces.
  void close(std::span<double> state) const {
    for (std::size_t j = 0; j < n; ++j) {
      std::size_t largest = j;
      for (std::size_t i = j + n; i < state.size(); i += n)
        if (state[i] > state[largest]) largest = i;
      long double remainder = parcel.compounds[j].inventory.total_ug_m3;
      for (std::size_t i = j; i < state.size(); i += n)
        if (i != largest) remainder -= state[i];
      if (!(remainder >= 0)) throw std::runtime_error("sectional mass closure failed");
      state[largest] = static_cast<double>(remainder);
    }
  }
};
} // namespace detail

inline SectionalUptake evolve(SectionalParcel initial, double seconds, double temperature_K = 298.15,
                              UptakeControls control = {}, double reference_K = 298.15) {
  SectionalUptake out{std::move(initial)};
  auto& p = out.parcel;
  detail::SectionalStepper solver(p, temperature_K, reference_K);
  auto state = p.gas_ug_m3();
  for (const auto& b : p.sections)
    state.insert(state.end(), b.particle_ug_m3.begin(), b.particle_ug_m3.end());
  std::vector<double> totals;
  for (std::size_t i = 0; i < state.size(); ++i)
    totals.push_back(p.compounds[i % p.compounds.size()].inventory.total_ug_m3);
  detail::integrate(solver, state, totals, seconds, control, out);
  auto it = state.begin() + p.compounds.size();
  for (auto& b : p.sections) {
    std::copy_n(it, p.compounds.size(), b.particle_ug_m3.begin());
    it += p.compounds.size();
  }
  return out;
}

} // namespace chemistry::aerosol
