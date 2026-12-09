// Latching valves of the author's manuscript "Programming geography: fluid computing materials" (its §6 on the
// wall-plug controller illusion and zero-standby latching, its §9 on thermal, magnetic, capacitive and ionic
// materials): a wax pixel melted by sunlight, a capillary stop valve opened by electrowetting, an electropermanent
// magnet latching a magnetite elastomer, and an ionic hydrogel. Each is a physical model whose write energy, hold
// power and switching time are derived from declared material figures, so that the manuscript's tabulated figures
// can be held to them, and each is put on the wall-plug account of computer/wallplug.hpp.
//
// - Phase change (the manuscript's M03). A slab of beeswax with biochar, melted from its upper face, solved by the
//   enthalpy method (one-dimensional, explicit, conservative: the heat entering equals the change of the stored
//   enthalpy to rounding). The upper face is held at a temperature (for the check against Neumann's closed form of
//   the one-phase Stefan problem, the solid at its melting point: front s = 2λ√(αt), λ e^{λ²} erf λ = Ste/√π,
//   Ste = c (T_s − T_m)/L; Carslaw and Jaeger 1959, §11.2), or receives sunlight through a mask,
//   q = α_bc 𝒯_mask I − h (T₀ − T_∞) (the manuscript's eq. for the photothermal boundary flux). Conservation alone
//   bounds the switching time from below: melting a depth Δh needs at least ρ L_eff Δh of absorbed heat, so
//   τ_sw ≥ ρ L_eff Δh/(α_bc 𝒯 I), whatever the conduction. The explicit step's error is first order in time and
//   in the cell size; the step is limited to ρ c Δz²/(3k).
// - Electrowetting (M05). A channel of width w and height h whose walls carry a dielectric stack (anodised oxide
//   under a wax top coat, series capacitance per area c = ε₀/(d_ox/κ_ox + d_c/κ_c)). Young–Lippmann:
//   cos θ(V) = cos θ₀ + c V²/(2γ) (Lippmann 1875; Berge 1993; Mugele and Baret 2005, J. Phys.: Condens. Matter 17),
//   without its saturation. A hydrophobic channel holds water back up to the capillary burst pressure
//   p_b = −2γ cos θ (1/w + 1/h) (Laplace's pressure across the meniscus) and opens when cos θ(V) = 0. Charging the
//   electrode area A to V from a supply draws c A V² (half stored, half dissipated in the charging resistance; the
//   stored half is dissipated on discharge), and so the energy per switch is 2γ A Δ(cos θ) for any stack: a high
//   permittivity lowers the voltage, never the energy. Holding draws the leakage current times V.
// - Electropermanent magnet (M04). A switchable AlNiCo rod and a fixed ferrite rod in parallel between soft-iron
//   pole pieces (ideal iron), and the working gap (Knaian 2010, MIT thesis, for the device; written from memory).
//   Each magnet is a flux source B_r A in parallel with its recoil permeance μ₀ μ_rec A/ℓ (a linear recoil line);
//   the gap is a permeance μ₀ A_g/g. The gap flux is Φ_g = P_g (s₁ B_r1 A₁ + s₂ B_r2 A₂)/(P₁ + P₂ + P_g), solved
//   also as a Kirchhoff network (physis's kirchhoff.hpp): with B_r1 A₁ = B_r2 A₂ and the AlNiCo reversed the gap
//   flux is exactly zero and both magnets sit at their remanence (H = 0), the flux circulating through them. Held
//   at zero power. A switch drives the AlNiCo to H_sw (declared, a multiple of its coercivity) by a coil of N turns
//   filling a window of area A_w at fill factor f: NI = H_sw ℓ (the rest of the path's reluctance neglected, so an
//   underestimate), Joule heat (NI)² ρ_Cu ℓ_turn τ/(f A_w), independent of N, plus the magnet's hysteresis, estimated
//   as 2 B_r H_c V for a square loop (AlNiCo's loop is rounder: an estimate). A solenoid holding the same gap flux
//   with no magnet needs NI = Φ_g/P_g and draws (NI)² ρ_Cu ℓ_turn/(f A_w) continuously.
// - Ionic hydrogel (M06). A gel with fixed charge c_f in a bath of monovalent salt c_s: the ideal Donnan osmotic
//   pressure Π = RT (√(c_f² + 4c_s²) − 2c_s) (Donnan 1911; Flory 1953, ch. XIII), and the poroelastic swelling of a
//   slab of half-thickness L with cooperative diffusivity D, whose slowest mode decays at the rate π² D/(4L²)
//   (Tanaka and Fillmore 1979, J. Chem. Phys. 70). Flory–Rehner's mixing and elastic terms are not built. A gel
//   follows its bath: it has no memory of its own.
//
// No noise: these are deterministic models of components. Declared values (each a typical figure, written from
// memory, to be checked): beeswax ρ = 960 kg/m³, c = 2400 J/(kg K), L = 170 kJ/kg (the manuscript's range is
// 170–200), melting 62 °C, k = 0.65 W/(m K) with biochar (the manuscript's 0.55–0.75), 8 wt% biochar (its 8–15),
// absorptivity 0.94 and mask transmittance 0.85 (the manuscript's), convection 10 W/(m² K); water's surface tension
// 0.072 N/m; anodic alumina κ = 9 at 100 nm (the manuscript's), carnauba wax κ = 2.5 at 40 nm, θ₀ = 110° (its
// 105–112°), leakage 1 nA ("nanoampere leakage"); AlNiCo 5 B_r = 1.25 T, H_c = 51 kA/m, μ_rec = 3; strontium
// ferrite B_r = 0.39 T, μ_rec = 1.1; copper ρ = 1.68 × 10⁻⁸ Ω m; H_sw = 3 H_c. Limits: one-dimensional melting,
// no convection in the melt, no Lippmann saturation or contact-angle hysteresis, a linear recoil line valid while
// the AlNiCo's working field stays above its knee (reported), no eddy currents or inductance in the switching
// pulse, Donnan's ideal limit. Checks: tests/check_eco_valves.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <calx/solvers/roots.hpp>
#include <physis/discretisation/kirchhoff.hpp>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::fluids {

namespace eco_constants {
inline constexpr double vacuum_permittivity = 8.8541878128e-12;  // F/m (CODATA 2018)
inline constexpr double vacuum_permeability = 1.25663706212e-6;  // N/A² (CODATA 2018)
inline constexpr double gas_constant = 8.314462618;              // J/(mol K) (SI defining constants: N_A k)
inline constexpr double pi = 3.14159265358979323846;
}  // namespace eco_constants

// ---------------------------------------------------------------------------------------------------------------
// A wax pixel melted from above (enthalpy method).

struct PhaseChangeOptions {
  double depth = 2e-3;          // m, the wax layer (insulated beneath)
  std::size_t cells = 80;
  double density = 960;         // kg/m³
  double heat_capacity = 2400;  // J/(kg K), both phases
  double latent = 1.7e5;        // J/kg, pure wax
  double biochar = 0.08;        // mass fraction, which carries no latent heat: L_eff = (1 − φ) L
  double conductivity = 0.65;   // W/(m K), both phases
  double melting = 335.15;      // K (62 °C)
  double ambient = 293.15;      // K
  double absorptivity = 0.94, transmittance = 0.85;
  double irradiance = 900;      // W/m² (the manuscript's upper figure)
  double convection = 10;       // W/(m² K)
};

class PhaseChangeSlab {
 public:
  explicit PhaseChangeSlab(const PhaseChangeOptions& o = {}) : o_(o), H_(o.cells, 0.0) {
    if (o.cells < 2 || !(o.depth > 0) || !(o.density > 0) || !(o.heat_capacity > 0) || !(o.latent > 0) || !(o.conductivity > 0) ||
        !(o.biochar >= 0 && o.biochar < 1))
      throw std::invalid_argument("physical_computing::fluids::PhaseChangeSlab: positive properties, at least two cells");
    dz_ = o.depth / static_cast<double>(o.cells);
  }
  double latent_eff() const { return (1 - o_.biochar) * o_.latent; }
  double diffusivity() const { return o_.conductivity / (o_.density * o_.heat_capacity); }
  double cell_size() const { return dz_; }
  double stable_step() const { return o_.density * o_.heat_capacity * dz_ * dz_ / (3 * o_.conductivity); }

  // Every cell at temperature T (solid below the melting point, liquid above; at T_m exactly, solid).
  void set_uniform(double T) {
    const double rc = o_.density * o_.heat_capacity;
    std::fill(H_.begin(), H_.end(), T <= o_.melting ? rc * (T - o_.melting) : o_.density * latent_eff() + rc * (T - o_.melting));
  }
  double temperature(std::size_t i) const {
    const double rc = o_.density * o_.heat_capacity, rl = o_.density * latent_eff(), H = H_[i];
    return H < 0 ? o_.melting + H / rc : H <= rl ? o_.melting : o_.melting + (H - rl) / rc;
  }
  // The melted depth: the liquid fraction integrated over the slab.
  double melt_depth() const {
    const double rl = o_.density * latent_eff();
    double s = 0;
    for (double H : H_) s += std::clamp(H / rl, 0.0, 1.0) * dz_;
    return s;
  }
  // The stored enthalpy per unit area, J/m² (relative to solid at the melting point).
  double stored() const {
    double e = 0;
    for (double H : H_) e += H * dz_;
    return e;
  }

  // One explicit step with the upper face held at T_top; returns the heat that entered, J/m².
  double step_held(double dt, double T_top) { return advance(dt, o_.conductivity * (T_top - temperature(0)) / (0.5 * dz_)); }
  // One explicit step under sunlight through the mask, losing heat by convection; returns the heat that entered.
  double step_sunlit(double dt) { return advance(dt, absorbed() - o_.convection * (temperature(0) - o_.ambient)); }

  double absorbed() const { return o_.absorptivity * o_.transmittance * o_.irradiance; }
  // Conservation's lower bound on the time to melt a depth Δh: ρ L_eff Δh over the absorbed flux.
  double melt_time_bound(double depth) const { return o_.density * latent_eff() * depth / absorbed(); }

  // Neumann's root: λ e^{λ²} erf λ = Ste/√π.
  static double neumann_root(double stefan) {
    if (!(stefan > 0)) throw std::invalid_argument("physical_computing::fluids::PhaseChangeSlab::neumann_root: a positive Stefan number");
    const double target = stefan / std::sqrt(eco_constants::pi);
    return calx::solvers::brent([&](double l) { return l * std::exp(l * l) * std::erf(l) - target; }, 0.0, 4.0, 1e-15).x;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "phase-change wax pixel melted by sunlight through a bistable mask (a latching bathymetry)";
    d.accepts = {tasks::Kind::function};
    d.inputs = {{"mask transmittance", "1"}, {"irradiance", "W/m²"}};
    d.outputs = {{"melted depth", "m"}};
    d.time_scale = melt_time_bound(o_.depth);
    d.materials.materials = {{"beeswax", "the latching layer"}, {"biochar", "the absorber"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::biodegradable;
    d.materials.operating_temperature = o_.ambient;
    d.model = "one-dimensional Stefan problem by the enthalpy method (Carslaw and Jaeger 1959 for Neumann's solution)";
    d.limits = {"one-dimensional", "no convection in the melt", "one conductivity and heat capacity for both phases"};
    return d;
  }

 private:
  double advance(double dt, double q_top) {
    if (!(dt > 0) || dt > stable_step() * (1 + 1e-12)) throw std::invalid_argument("physical_computing::fluids::PhaseChangeSlab: a step within the explicit limit");
    const std::size_t n = H_.size();
    std::vector<double> T(n);
    for (std::size_t i = 0; i < n; i++) T[i] = temperature(i);
    std::vector<double> F(n + 1, 0.0);  // F[i]: flux into cell i from above; F[n] = 0 (insulated)
    F[0] = q_top;
    for (std::size_t i = 1; i < n; i++) F[i] = o_.conductivity * (T[i - 1] - T[i]) / dz_;
    for (std::size_t i = 0; i < n; i++) H_[i] += dt * (F[i] - F[i + 1]) / dz_;
    return q_top * dt;
  }
  PhaseChangeOptions o_;
  std::vector<double> H_;  // J/m³ per cell
  double dz_ = 0;
};

// ---------------------------------------------------------------------------------------------------------------
// A capillary stop valve opened by electrowetting.

struct ElectrowettingOptions {
  double surface_tension = 0.072;                         // N/m, water
  double contact_angle = 110 * eco_constants::pi / 180;   // rad, with no voltage
  double oxide_permittivity = 9.0, oxide_thickness = 100e-9;
  double coat_permittivity = 2.5, coat_thickness = 40e-9;
  double width = 200e-6, height = 50e-6;                  // m, the channel
  double area = 1e-6;                                     // m², the electrode
  double leakage = 1e-9;                                  // A at the operating voltage
};

class ElectrowettingValve {
 public:
  explicit ElectrowettingValve(const ElectrowettingOptions& o = {}) : o_(o) {
    if (!(o.surface_tension > 0) || !(o.oxide_permittivity > 0) || !(o.coat_permittivity > 0) || !(o.oxide_thickness >= 0) || !(o.coat_thickness >= 0) ||
        !(o.oxide_thickness + o.coat_thickness > 0) || !(o.width > 0) || !(o.height > 0) || !(o.area > 0))
      throw std::invalid_argument("physical_computing::fluids::ElectrowettingValve: positive surface tension, permittivities and sizes");
  }
  // Series capacitance per area of the stack, F/m².
  double capacitance() const {
    return eco_constants::vacuum_permittivity / (o_.oxide_thickness / o_.oxide_permittivity + o_.coat_thickness / o_.coat_permittivity);
  }
  double cos_angle(double V) const { return std::cos(o_.contact_angle) + capacitance() * V * V / (2 * o_.surface_tension); }
  // The voltage that brings cos θ to a target above cos θ₀.
  double voltage_for(double target_cos) const {
    const double d = target_cos - std::cos(o_.contact_angle);
    if (!(d >= 0)) throw std::invalid_argument("physical_computing::fluids::ElectrowettingValve::voltage_for: electrowetting only raises cos θ");
    return std::sqrt(2 * o_.surface_tension * d / capacitance());
  }
  double opening_voltage() const { return voltage_for(0.0); }
  // The pressure the meniscus holds back (positive while the wall is hydrophobic).
  double burst_pressure(double V) const { return -2 * o_.surface_tension * cos_angle(V) * (1 / o_.width + 1 / o_.height); }
  // Energy drawn from the supply to switch the electrode to V and back.
  double switch_energy(double V) const { return capacitance() * o_.area * V * V; }
  double hold_power(double V) const { return o_.leakage * V; }
  const ElectrowettingOptions& options() const { return o_; }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "capillary stop valve opened by electrowetting on a PFAS-free dielectric stack";
    d.accepts = {tasks::Kind::function};
    d.inputs = {{"electrode voltage", "V"}};
    d.outputs = {{"burst pressure", "Pa"}};
    d.time_scale = 0;  // not modelled
    d.materials.materials = {{"aluminium", "the electrodes"}, {"anodic alumina", "the dielectric"}, {"carnauba wax", "the hydrophobic coat"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "Young–Lippmann on a series dielectric stack; Laplace's burst pressure (Mugele and Baret 2005)";
    d.limits = {"no contact-angle saturation", "no contact-angle hysteresis", "no switching dynamics"};
    return d;
  }

 private:
  ElectrowettingOptions o_;
};

// ---------------------------------------------------------------------------------------------------------------
// An electropermanent latch.

struct ElectropermanentOptions {
  double alnico_remanence = 1.25, alnico_coercivity = 51e3, alnico_recoil = 3.0;  // T, A/m, 1
  double alnico_length = 0.01, alnico_area = eco_constants::pi * 2.5e-3 * 2.5e-3;  // m, m²
  double ferrite_remanence = 0.39, ferrite_recoil = 1.1;
  double ferrite_length = 0.01;
  double ferrite_area = 0;  // m²; 0: matched, B_r,f A_f = B_r,a A_a
  double gap = 1e-3, gap_area = 1e-4;  // m, m²
  double switching_multiple = 3;       // H_sw / H_c
  double pulse = 100e-6;               // s
  double copper_resistivity = 1.68e-8; // Ω m
  double window = 2e-5, fill = 0.6, turn_length = 0.022;  // m², 1, m
};

class ElectropermanentLatch {
 public:
  explicit ElectropermanentLatch(const ElectropermanentOptions& o = {}) : o_(o) {
    if (o_.ferrite_area == 0) o_.ferrite_area = o_.alnico_remanence * o_.alnico_area / o_.ferrite_remanence;
    if (!(o_.alnico_area > 0) || !(o_.ferrite_area > 0) || !(o_.gap > 0) || !(o_.gap_area > 0) || !(o_.alnico_length > 0) || !(o_.ferrite_length > 0) ||
        !(o_.window > 0) || !(o_.fill > 0 && o_.fill <= 1) || !(o_.pulse > 0))
      throw std::invalid_argument("physical_computing::fluids::ElectropermanentLatch: positive sizes, a fill factor in (0, 1]");
  }
  double alnico_permeance() const { return eco_constants::vacuum_permeability * o_.alnico_recoil * o_.alnico_area / o_.alnico_length; }
  double ferrite_permeance() const { return eco_constants::vacuum_permeability * o_.ferrite_recoil * o_.ferrite_area / o_.ferrite_length; }
  double gap_permeance() const { return eco_constants::vacuum_permeability * o_.gap_area / o_.gap; }
  double source(bool on) const { return o_.ferrite_remanence * o_.ferrite_area + (on ? 1.0 : -1.0) * o_.alnico_remanence * o_.alnico_area; }

  // The pole pieces' magnetic potential difference ψ and the gap flux, in closed form.
  double potential(bool on) const { return source(on) / (alnico_permeance() + ferrite_permeance() + gap_permeance()); }
  double gap_flux(bool on) const { return gap_permeance() * potential(on); }
  // The same, as a Kirchhoff network (Norton sources at the north pole piece, permeances to the south).
  double gap_flux_network(bool on) const {
    physis::discretisation::ConductanceNetwork net;
    net.vertices = 2;
    net.add(1, 0, alnico_permeance()), net.add(1, 0, ferrite_permeance());
    const std::size_t g = net.add(1, 0, gap_permeance());
    return physis::discretisation::solve_kirchhoff(net, {{0, 0.0}}, {0.0, source(on)}).flow[g];
  }
  // The field in the AlNiCo (A/m, along its own magnetisation): −ψ/ℓ in either state, its working point.
  double alnico_field(bool on) const { return -(on ? 1.0 : -1.0) * potential(on) / o_.alnico_length; }

  // The coil's ampere-turns for a switch, and its Joule heat with N turns of wire filling the window.
  double switch_ampere_turns() const { return o_.switching_multiple * o_.alnico_coercivity * o_.alnico_length; }
  double joule_energy(double turns) const {
    const double wire = o_.fill * o_.window / turns;  // m², each turn's wire
    const double R = o_.copper_resistivity * turns * o_.turn_length / wire, I = switch_ampere_turns() / turns;
    return I * I * R * o_.pulse;
  }
  double hysteresis_energy() const { return 2 * o_.alnico_remanence * o_.alnico_coercivity * o_.alnico_area * o_.alnico_length; }
  double switch_energy() const { return joule_energy(100) + hysteresis_energy(); }
  // A solenoid holding the ON gap flux with no magnet, through ideal iron.
  double solenoid_power() const {
    const double NI = gap_flux(true) / gap_permeance();
    return NI * NI * o_.copper_resistivity * o_.turn_length / (o_.fill * o_.window);
  }
  const ElectropermanentOptions& options() const { return o_; }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "electropermanent magnet latching a magnetite elastomer (a zero-hold bathymetry pixel)";
    d.accepts = {tasks::Kind::function};
    d.inputs = {{"switching pulse", "A turns"}};
    d.outputs = {{"gap flux", "Wb"}};
    d.time_scale = o_.pulse;
    d.materials.materials = {{"AlNiCo 5", "the switchable magnet"}, {"strontium ferrite", "the fixed magnet"}, {"soft iron", "the pole pieces"},
                             {"copper", "the coil"}, {"natural rubber with magnetite", "the membrane"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "lumped magnetic circuit with linear recoil lines (Knaian 2010 for the device); Joule heat of the switching coil";
    d.limits = {"ideal iron", "linear recoil above the AlNiCo's knee", "no eddy currents or inductance", "hysteresis as a square-loop estimate"};
    return d;
  }

 private:
  ElectropermanentOptions o_;
};

// ---------------------------------------------------------------------------------------------------------------
// An ionic hydrogel: Donnan's pressure and the poroelastic time.

// Ideal Donnan osmotic pressure, Pa, of a gel with fixed charge c_f (mol/m³) in monovalent salt c_s, at T.
inline double donnan_pressure(double fixed_charge, double salt, double temperature) {
  if (!(fixed_charge >= 0) || !(salt > 0) || !(temperature > 0)) throw std::invalid_argument("physical_computing::fluids::donnan_pressure: non-negative charge, positive salt and temperature");
  return eco_constants::gas_constant * temperature * (std::sqrt(fixed_charge * fixed_charge + 4 * salt * salt) - 2 * salt);
}
// The slowest swelling mode's time constant of a slab of half-thickness L: 4 L²/(π² D).
inline double swelling_time(double half_thickness, double diffusivity) {
  return 4 * half_thickness * half_thickness / (eco_constants::pi * eco_constants::pi * diffusivity);
}

// ---------------------------------------------------------------------------------------------------------------
// The wall-plug line of a latching state: one write, then holding for T seconds (energy affine in T).
inline computer::Affine hold_line(double write_energy, double hold_power) { return {write_energy, hold_power}; }

}  // namespace physical_computing::fluids
