// A phase-change latch: a slab of phase-change material whose melted depth is its state, written by holding one
// face above the melting point and erased by holding it below (substrates/thermal/README.md, simulator 3; the
// monograph's ch. 14, the Stefan moving-boundary automaton, its scaling table and retention theorem).
//
// The model (Stefan 1891; Carslaw and Jaeger 1959, §11.2; physis::continuum stefan.hpp). A slab 0 < x < d with its
// write face at x = 0 and its far face insulated, of density ρ, latent heat L, specific heats c_l, c_s and
// conductivities k_l, k_s, melting at T_m. Writing holds x = 0 at T_m + ΔT; erasing holds it at T_m − ΔT. The state
// is the enthalpy profile, advanced by the explicit, conservative enthalpy method (first order in Δx); the melted
// fraction φ = melted depth/d is the analogue state, and φ > ½ the bit. While the front has not reached the far
// face and the other phase is at T_m, Neumann's similarity solution is exact: the front reaches d at
// t_exact = d²/(4λ²α_n), λ the root of λe^{λ²}erf λ = Ste/√π, Ste = c_n ΔT/L, against the quasi-steady
// t_qs = ρLd²/(2k_nΔT); t_exact/t_qs = Ste/(2λ²) = 1 + Ste/3 − 2Ste²/45 + O(Ste³).
//
// The monograph's material (EC1 in its engine, with the liquid's volumetric heat capacity of its ch. 14 figure):
// paraffin, ρ = 850 kg/m³, L = 2.0 × 10⁵ J/kg (ρL = 170 J/cm³), k_l = 0.22 W/(m K), ρc_l = 2.1 J/(cm³ K), T_m = 315 K,
// a 2 mm cell driven 15 K over its melting point. The solid's k_s = 0.24 W/(m K) and c_s = c_l are assumptions of
// this simulator (the monograph gives the liquid's only), used only when erasing.
//
// Energies. The heat drawn from the write reservoir is read from the slab (the latent ρLd per area and the
// liquid's sensible heat). The latent entropy of a write–erase cycle between reservoirs at T_H and T_C is
// ρLV(1/T_C − 1/T_H) (the sensible heat adds to it), set beside Landauer's k_B T ln 2 per bit (physis). A cell whose
// melt is held at T_m in an enclosure of overall coefficient U at ambient T_amb loses its latent state in
// τ_hold = ρLd/(U|T_m − T_amb|) (the lumped balance of the monograph's retention theorem, Bi ≪ 1).
//
// Noise: none (deterministic conduction). Non-idealities not modelled: supercooling (freezing then needs a
// nucleation threshold below T_m), a mushy melting range, the change of volume on melting, convection in the melt.
//
// Limits: one dimension; constant properties in each phase; the far face perfectly insulated; Neumann's solution
// exact only until the front meets the far face, and only for a cell starting at T_m.
//
// Checks: tests/check_phase_change_cell.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>

#include <physis/continuum/stefan.hpp>
#include <physis/statistical_mechanics/fluctuations.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::thermal {

class PhaseChangeCell {
 public:
  // A cell of thickness d in `cells` volumes, starting solid at `initial_temperature` (or, with `liquid`, melted at
  // it; a liquid at T_m is taken an infinitesimal above).
  PhaseChangeCell(const physis::continuum::PhaseChangeMaterial& m, double thickness, std::size_t cells, double initial_temperature, bool liquid = false)
      : m_(m), d_(thickness), slab_(m, thickness, cells, liquid && initial_temperature <= m.melting_temperature ? m.melting_temperature * (1 + 1e-12) : initial_temperature, m.melting_temperature) {
    if (!(thickness > 0)) throw std::invalid_argument("physical_computing::thermal::PhaseChangeCell: a positive thickness");
  }

  // The monograph's paraffin, with the solid's properties assumed (see the opening comment).
  static physis::continuum::PhaseChangeMaterial monograph_paraffin() { return {850, 2.0e5, 2.1e6 / 850, 2.1e6 / 850, 0.22, 0.24, 315}; }

  const physis::continuum::PhaseChangeMaterial& material() const { return m_; }
  double thickness() const { return d_; }
  double time() const { return slab_.time(); }
  double melted_fraction() const { return slab_.melted_depth() / d_; }
  bool bit() const { return melted_fraction() > 0.5; }
  double heat_through_face() const { return slab_.heat_through_wall(); }  // J/m² since the start
  double enthalpy_per_area() const { return slab_.enthalpy_per_area(); }  // J/m²

  // Hold the face at T for a duration.
  void hold(double T, double duration) {
    slab_.set_wall_temperature(T);
    slab_.run(duration);
  }
  // Hold the face at T until the melted (or, with `frozen`, the frozen) fraction reaches `fraction`; returns the
  // time taken (the limit if it is not reached).
  double hold_until(double T, double fraction, double limit, bool frozen = false) {
    slab_.set_wall_temperature(T);
    const double start = slab_.time();
    return slab_.run_until_depth(fraction * d_, start + limit, frozen) - start;
  }

  // ρL (J/m³), the latent state's energy density.
  double latent_energy_density() const { return m_.density * m_.latent_heat; }
  // The quasi-steady and exact (Neumann) times to carry the front across the cell from T_m, with the face at T.
  double quasi_steady_time(double T) const { return physis::continuum::NeumannSolution(m_, T, m_.melting_temperature).quasi_steady_time(d_); }
  double exact_time(double T) const { return physis::continuum::NeumannSolution(m_, T, m_.melting_temperature).time_to_reach(d_); }
  double stefan_number(double T) const { return physis::continuum::NeumannSolution(m_, T, m_.melting_temperature).stefan_number(); }
  // τ_hold = ρLd/(U|T_m − T_amb|), s.
  double retention_time(double U, double T_ambient) const { return latent_energy_density() * d_ / (U * std::fabs(m_.melting_temperature - T_ambient)); }
  // The latent entropy produced by one write at T_H and erase at T_C of a cell of the given area, J/K, and its ratio
  // to Landauer's bound k_B ln 2 per bit (one bit).
  double cycle_entropy(double T_H, double T_C, double area) const { return latent_energy_density() * area * d_ * (1 / T_C - 1 / T_H); }
  double landauer_ratio(double T_H, double T_C, double area) const {
    return cycle_entropy(T_H, T_C, area) * T_C / physis::statistical_mechanics::landauer_bound(T_C);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "thermal", d.substrate = "phase-change latch (Stefan cell)";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"write-face temperature", "K"}};
    d.outputs = {{"melted fraction", "1"}, {"heat drawn through the face", "J/m^2"}};
    d.time_scale = exact_time(m_.melting_temperature + 15);
    d.materials.materials = {{"paraffin wax", "the phase-change material"}, {"aluminium", "the cell's walls and spreaders"}};
    d.materials.hazards = {"paraffin is combustible (its flash point lies far above the operating range)"};
    d.materials.operating_temperature = m_.melting_temperature;
    d.model = "one-dimensional Stefan problem by the enthalpy method, held to Neumann's solution (physis::continuum)";
    d.limits = {"one dimension", "no supercooling, mushy range or convection in the melt", "the far face perfectly insulated"};
    return d;
  }

 private:
  physis::continuum::PhaseChangeMaterial m_;
  double d_;
  physis::continuum::EnthalpySlab slab_;
};

}  // namespace physical_computing::thermal
