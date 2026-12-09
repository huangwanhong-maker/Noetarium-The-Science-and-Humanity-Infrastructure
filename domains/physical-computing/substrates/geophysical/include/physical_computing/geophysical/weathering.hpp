// Enhanced rock weathering: crushed silicate spread on soil dissolves and its cations carry carbon dioxide away as
// bicarbonate, while grinding the rock costs electricity (*Emerging Computing for Climate Changes*, ch. 58, suite
// EC10). The chapter itself calls this a medium, not a computer; it is kept here as the geochemical medium of its
// class, small, so that the monograph's sweep of grain sizes can be held to physical laws.
//
// The model.
// - A surface rate law of the transition-state form far from equilibrium (Palandri and Kharaka 2004, USGS
//   Open-File Report 2004-1068, the compilation's form):
//     r(T, pH) = k_H e^{−E_H/R (1/T − 1/T₀)} a_H^{n_H} + k_N e^{−E_N/R (1/T − 1/T₀)}  (mol m⁻² s⁻¹),
//   with T₀ = 298.15 K and a_H = 10^{−pH}. forsterite() gives that compilation's parameters for forsterite olivine,
//   from memory, to be checked: log k_H = −6.85, E_H = 67.2 kJ/mol, n_H = 0.470; log k_N = −10.64, E_N = 79.0 kJ/mol;
//   molar mass 140.69 g/mol, molar volume 43.79 cm³/mol, and four moles of CO₂ taken up as bicarbonate per mole
//   dissolved (Mg₂SiO₄ + 4 CO₂ + 4 H₂O → 2 Mg²⁺ + 4 HCO₃⁻ + H₄SiO₄).
// - The shrinking core (Levenspiel 1999, Chemical Reaction Engineering, ch. 25, the reaction-limited case): a
//   sphere dissolving at a constant rate per area loses mass as dn/dt = −r 4πR², n = 4πR³/(3V_m), so its radius
//   recedes at v = r V_m and the fraction dissolved by time t from diameter d is X = 1 − (1 − 2vt/d)³ until
//   t = d/(2v), then 1.
// - Bond's law of comminution (Bond 1952, Trans. AIME 193, 484–494): grinding a tonne from 80%-passing size F to P
//   (μm) takes W = 10 W_i (P^{−1/2} − F^{−1/2}) kWh, W_i the work index (declared; about 20 kWh/t for basalt,
//   from memory, to be checked).
// - The account per hectare: an application M (t/ha) of a rock yielding γ t CO₂ per tonne dissolved draws down
//   M γ X(t; d) and its grinding emits M W(d) I_grid, I_grid the grid's intensity (t CO₂ per kWh).
// The monograph's own closure, X₁₀ = min(0.95, 1 − e^{−d_c/d}) with d_c = 32 μm, and its Charles–Bond law
// W = 15 (100/d)^{0.65} kWh/t are kept beside the physical laws as monograph_dissolution() and monograph_grinding(),
// so that the two can be compared; they agree with the shrinking core and Bond's law to leading order in d_c/d
// (d_c = 6vt) and differ at fine grains.
//
// Noise: none; the medium's variability (grain-size distributions, soil pH and temperature) enters as parameters.
//
// Limits: far from equilibrium (no saturation, no secondary minerals, no carbonate precipitation or bicarbonate
// loss downstream); monodisperse spheres; reaction-limited (no transport limitation in the pore water); a lab rate
// law (field rates are commonly one to three orders of magnitude slower); Bond's law below about 75 μm is an
// extrapolation. Checks: tests/check_weathering.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::geophysical {

inline constexpr double gas_constant = 8.314462618;  // J mol⁻¹ K⁻¹ (CODATA 2018)
inline constexpr double co2_molar_mass = 44.009e-3;  // kg/mol
inline constexpr double seconds_per_year = 365.25 * 86400.0;

struct Mineral {
  std::string name;
  double log_k_acid = 0, activation_acid = 0, order_acid = 0;  // log₁₀(mol m⁻² s⁻¹), J/mol, 1
  double log_k_neutral = 0, activation_neutral = 0;
  double molar_mass = 0;    // kg/mol
  double molar_volume = 0;  // m³/mol
  double co2_per_mole = 0;  // mol CO₂ per mol dissolved

  // r(T, pH) in mol m⁻² s⁻¹.
  double rate(double T, double pH) const {
    const double T0 = 298.15;
    const double acid = std::pow(10.0, log_k_acid) * std::exp(-activation_acid / gas_constant * (1 / T - 1 / T0)) * std::pow(10.0, -order_acid * pH);
    const double neutral = std::pow(10.0, log_k_neutral) * std::exp(-activation_neutral / gas_constant * (1 / T - 1 / T0));
    return acid + neutral;
  }
  double recession_speed(double T, double pH) const { return rate(T, pH) * molar_volume; }  // m/s
  double co2_yield() const { return co2_per_mole * co2_molar_mass / molar_mass; }           // t CO₂ per t
};

inline Mineral forsterite() {
  return Mineral{"forsterite", -6.85, 67.2e3, 0.470, -10.64, 79.0e3, 140.69e-3, 43.79e-6, 4.0};
}

// The shrinking core: the fraction dissolved by time t (s) from diameter d (m) at recession speed v (m/s).
inline double shrinking_core(double d, double v, double t) {
  const double s = 2 * v * t / d;
  return s >= 1 ? 1.0 : 1 - (1 - s) * (1 - s) * (1 - s);
}

// Bond's law: kWh per tonne from F to P (both μm), work index W_i (kWh/t).
inline double bond_energy(double P_um, double F_um, double work_index) {
  if (!(P_um > 0 && F_um >= P_um)) throw std::invalid_argument("bond_energy: 0 < P ≤ F");
  return 10 * work_index * (1 / std::sqrt(P_um) - 1 / std::sqrt(F_um));
}

// The monograph's closures (EC10), kept for comparison.
inline double monograph_dissolution(double d_um, double dc_um = 32.0, double cap = 0.95) { return std::min(cap, 1 - std::exp(-dc_um / d_um)); }
inline double monograph_grinding(double d_um) { return 15.0 * std::pow(100.0 / d_um, 0.65); }

// A field's account per hectare after `years`, with the physical laws.
struct Drawdown {
  double dissolved = 0;       // fraction
  double gross = 0;           // t CO₂ / ha
  double grinding = 0;        // t CO₂ / ha
  double net = 0;             // t CO₂ / ha
  double energy_kwh_per_t = 0;
};

class Weathering {
 public:
  // v: recession speed (m/s); yield: t CO₂ per t; application: t/ha; work_index: kWh/t; feed: F80 (μm);
  // grid: t CO₂ per kWh.
  Weathering(double v, double yield, double application = 40.0, double work_index = 20.0, double feed_um = 2000.0, double grid = 0.35e-3)
      : v_(v), yield_(yield), application_(application), wi_(work_index), feed_(feed_um), grid_(grid) {}

  Drawdown account(double d_um, double years) const {
    Drawdown a;
    a.dissolved = shrinking_core(d_um * 1e-6, v_, years * seconds_per_year);
    a.gross = application_ * yield_ * a.dissolved;
    a.energy_kwh_per_t = bond_energy(d_um, std::max(feed_, d_um), wi_);
    a.grinding = application_ * a.energy_kwh_per_t * grid_;
    a.net = a.gross - a.grinding;
    return a;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "geophysical", d.substrate = "crushed silicate weathering in soil (a medium, not a computer)";
    d.accepts = {tasks::Kind::phenomenon};
    d.inputs = {{"grain diameter", "m"}, {"soil temperature", "K"}, {"soil pH", "1"}};
    d.outputs = {{"fraction dissolved", "1"}, {"net CO2 drawdown", "t/ha"}};
    d.time_scale = 10 * seconds_per_year;
    d.materials.materials = {{"forsterite or basalt (crushed rock)", "the reacting mineral"}, {"nickel (battery grade)", "trace nickel in olivine, a contaminant of soil, not a resource here"}};
    d.materials.hazards = {"nickel and chromium in olivine and ultramafic rock accumulate in soil", "fine dust: respiratory hazard while spreading"};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.model = "transition-state rate law (Palandri and Kharaka 2004), shrinking core, Bond's comminution law";
    d.limits = {"far from equilibrium", "monodisperse spheres", "reaction-limited", "lab rates", "Bond's law extrapolated below 75 μm"};
    return d;
  }

 private:
  double v_, yield_, application_, wi_, feed_, grid_;
};

}  // namespace physical_computing::geophysical
