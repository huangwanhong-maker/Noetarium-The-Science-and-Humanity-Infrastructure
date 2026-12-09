// The liquid-crystal cell as an analogue light valve: a planar nematic layer between electrodes, tilted by a
// voltage past the Fréedericksz threshold, read between crossed polarisers (the family plan's liquid-crystal cell;
// the device behind the monograph's soft-matter class).
//
// The director. physis::continuum::FreederickszCell holds the model: one elastic constant K, the dielectric
// anisotropy ε_a = ε₀Δε, the rotational viscosity γ₁, strong planar anchoring, the tilt θ(z) obeying
// γ₁θ_t = Kθ_zz + ε_a E² sin θ cos θ under a uniform field E = V/d, without backflow (de Gennes and Prost 1993).
//
// The optics. Light of wavelength λ crosses the cell along z between crossed polarisers at 45° to the director's
// plane. Its extraordinary ray sees n_eff(θ) = n_e n_o / √(n_o² cos²θ + n_e² sin²θ), so the retardation is
// δ = (2π/λ) ∫₀^d (n_eff(θ(z)) − n_o) dz (trapezoidal rule on the cell's grid, θ = 0 on the walls) and the
// transmission T = sin²(δ/2) (Jones calculus with the layer as a stack of thin retarders of one axis, the
// polarisation's rotation by the twist being absent in a planar cell; Yeh and Gu, Optics of Liquid Crystal
// Displays). In the planar state δ₀ = 2πΔn d/λ.
//
// The steady state, independently. Above threshold, the first integral of the torque balance and the substitution
// sin θ = sin θ_m sin ψ give the steady retardation as one smooth quadrature,
//   δ = (4π/λ) (1/κ) ∫₀^{π/2} (n_eff(θ(ψ)) − n_o) / √(1 − sin²θ_m sin²ψ) dψ,   κ = E √(ε_a/K),
// with θ_m from (2/π)K(sin θ_m) = E/E_c; it is the reference the simulated cell is held to.
//
// Parameters: declared of the order of 5CB at room temperature, from memory, to be checked: K = 6.4 pN,
// Δε = 11.5, n_o = 1.53, n_e = 1.71, γ₁ = 0.08 Pa s; a 5 μm cell read at 633 nm.
//
// Limits: one elastic constant; the field taken uniform (at fixed voltage the field in a tilted cell is not, since
// ε_zz depends on θ); no backflow, no flexoelectricity, no ions; strong anchoring; monochromatic light at normal
// incidence. Checks: tests/check_liquid_crystal_cell.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <physis/continuum/nematic.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::soft_matter {

inline constexpr double vacuum_permittivity = 8.8541878128e-12;  // F/m (CODATA 2018)

struct NematicMaterial {
  double K = 6.4e-12;        // N
  double delta_eps = 11.5;   // Δε, dimensionless
  double n_o = 1.53, n_e = 1.71;
  double gamma1 = 0.08;      // Pa s
  double eps_a() const { return vacuum_permittivity * delta_eps; }
  double n_eff(double theta) const {
    const double c = std::cos(theta), s = std::sin(theta);
    return n_e * n_o / std::sqrt(n_o * n_o * c * c + n_e * n_e * s * s);
  }
};

class LiquidCrystalCell {
 public:
  LiquidCrystalCell(NematicMaterial mat = {}, double thickness = 5e-6, double wavelength = 633e-9, std::size_t interior = 199)
      : m_(mat), lambda_(wavelength), cell_(mat.K, mat.eps_a(), mat.gamma1, thickness, interior) {}

  double thickness() const { return cell_.thickness(); }
  double threshold_voltage() const { return physis::continuum::freedericksz_voltage(m_.K, m_.eps_a()); }
  double off_time() const { return physis::continuum::switch_off_time(m_.K, m_.gamma1, thickness()); }
  double on_time(double V) const { return physis::continuum::switch_on_time(m_.K, m_.eps_a(), m_.gamma1, thickness(), V / thickness()); }
  std::vector<double>& tilt() { return cell_.tilt(); }

  // Hold a voltage for a duration.
  void apply(double V, double duration) { cell_.run(duration, V / thickness()); }

  double planar_retardation() const { return 2 * std::numbers::pi * (m_.n_e - m_.n_o) * thickness() / lambda_; }
  double retardation() const {
    const auto& th = cell_.tilt();
    const double h = cell_.spacing();
    double s = 0;  // the walls contribute (n_e − n_o)/2 each
    s += m_.n_e - m_.n_o;
    for (double t : th) s += m_.n_eff(t) - m_.n_o;
    return 2 * std::numbers::pi / lambda_ * s * h;
  }
  double transmission() const {
    const double d = retardation();
    return std::sin(d / 2) * std::sin(d / 2);
  }

  // The steady retardation at voltage V from the first integral (the quadrature above), Simpson's rule on ψ.
  double steady_retardation(double V, std::size_t panels = 2000) const {
    const double E = V / thickness(), ratio = V / threshold_voltage();
    if (ratio <= 1) return planar_retardation();
    const double tm = physis::continuum::midplane_tilt(ratio), k = std::sin(tm), kappa = E * std::sqrt(m_.eps_a() / m_.K);
    auto f = [&](double psi) {
      const double s = k * std::sin(psi), theta = std::asin(s);
      return (m_.n_eff(theta) - m_.n_o) / std::sqrt(1 - s * s);
    };
    const double a = 0, b = std::numbers::pi / 2, h = (b - a) / panels;
    double sum = f(a) + f(b);
    for (std::size_t i = 1; i < panels; i++) sum += (i % 2 ? 4 : 2) * f(a + i * h);
    return 4 * std::numbers::pi / lambda_ / kappa * sum * h / 3;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "soft-matter", d.substrate = "planar nematic cell between crossed polarisers";
    d.accepts = {tasks::Kind::filter, tasks::Kind::phenomenon};
    d.inputs = {{"voltage across the cell", "V"}};
    d.outputs = {{"optical retardation", "rad"}, {"transmission", "1"}};
    d.time_scale = off_time();
    d.materials.materials = {{"cyanobiphenyl liquid crystal (5CB-like)", "the nematic layer"},
                             {"indium tin oxide", "transparent electrodes"},
                             {"polyimide", "alignment layers"},
                             {"glass", "substrates"}};
    d.materials.hazards = {"liquid-crystal monomers are persistent and toxic (Su et al. 2019)"};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::neither;
    d.model = "Freedericksz cell in one elastic constant without backflow (physis nematic), Jones optics";
    d.limits = {"uniform field", "one elastic constant", "no backflow", "strong anchoring", "normal incidence"};
    return d;
  }

 private:
  NematicMaterial m_;
  double lambda_;
  physis::continuum::FreederickszCell cell_;
};

}  // namespace physical_computing::soft_matter
