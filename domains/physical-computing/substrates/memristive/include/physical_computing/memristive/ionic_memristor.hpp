#pragma once
// physical_computing::memristive: a conical nanochannel in salt water, a memristor made of ions.
//
// The substrate. A cone of length L, base radius R_b and tip radius R_t, its wall carrying a fixed charge Σ, joins
// two reservoirs of the same 1:1 salt at concentration c_b (the monograph's ch. 38, the Kamsma mechanism after
// Kamsma et al. 2023). A voltage drives counterions through it; because the cone is more selective at its tip than
// at its base, forward bias accumulates salt inside and reverse bias depletes it, so the conductance depends on the
// history of the voltage over the time salt takes to diffuse along the channel.
//
// The model: Teorell–Meyer–Sievers transport averaged over the cross-section (written out here; the standard
// reduction of Poisson–Nernst–Planck in a long, thin channel with local electroneutrality). With x along the axis,
// A(x) = π R(x)², the fixed charge per volume X(x) = −2Σ/(F R(x)) (mol m⁻³, positive for a negative wall),
// n = c₊ + c₋ and c₊ − c₋ = X, equal diffusivities D and V_T = k_B T/e:
//   - the current is uniform along the channel; with Donnan equilibrium at both mouths,
//       I = F D (V/V_T − E_d) / ∫₀^L dx/(A n),    E_d = ∫₀^L X′ (1/n − 1/n_eq) dx,
//     where n_eq(x) = √(X² + 4c_b²) is the equilibrium (Donnan) concentration and E_d the diffusion potential of
//     the polarised salt (derived by integrating the ions' electrochemical potentials, the Donnan jumps cancelling
//     at equilibrium because d ln c₊,eq/dx = X′/n_eq);
//   - the salt is conserved, ∂(A n)/∂t = −∂_x Φ with Φ = A [−D n′ + (X/n)(I/(F A) + D X′)], n = n_eq at the
//     mouths.
// Consequences, each checked: with X′ = 0 (an uncharged channel, or a uniform charge) n = n_eq stays a solution
// under any drive, so the channel has no memory (exact); an uncharged cone is Ohmic with
// G₀ = 2F² D c_b π R_b R_t/(R T L) (the closed form of ∫dx/A for a cone); a charged cone has memory, and then its
// loop is not exactly pinched: at V = 0 the current is −F D E_d/∫dx/(A n), not zero while the salt is polarised.
// The monograph's slit conductance law states I_diff = 0 at V = 0 for symmetric reservoirs; in this model that holds
// only at equilibrium, a finding the checks quantify.
// Numerics: finite volumes on a uniform grid (cell volumes exact for the frustum, central faces), the linearly
// implicit Euler method in time (the Jacobian of the salt balance tridiagonal, the current lagged one step),
// first order and L-stable; the steady state is cross-checked by shooting on the ODE for n with Brent's method.
// Defaults (declared, illustrative; not Kamsma's values): L = 10 µm, R_b = 200 nm, R_t = 50 nm, D = 1.5e-9 m² s⁻¹,
// c_b = 1 mol m⁻³ (1 mM), Σ = −0.02 C m⁻², T = 298.15 K.
// Limits: no electro-osmosis (the monograph's σ_eo), no pressure, equal diffusivities, Donnan mouths (no access
// resistance or entrance polarisation), electroneutral cross-sections (no overlap correction beyond X), no Stern
// layer or adsorption, isothermal.
// Checks: tests/check_ionic_memristor.cpp.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

#include <calx/quadrature/gauss_kronrod.hpp>
#include <calx/solvers/roots.hpp>
#include <physis/units/constants.hpp>

#include "physical_computing/runtime/backend.hpp"

namespace physical_computing::memristive {

struct ConicalChannelParameters {
  double length = 10e-6;             // L, m (declared)
  double base_radius = 200e-9;       // R_b, m, at x = 0 (declared)
  double tip_radius = 50e-9;         // R_t, m, at x = L (declared)
  double diffusivity = 1.5e-9;       // D, m² s⁻¹, both ions (declared)
  double bulk_concentration = 1.0;   // c_b, mol m⁻³, both reservoirs (declared)
  double surface_charge = -0.02;     // Σ, C m⁻² (declared)
  double temperature = 298.15;       // T, K
  std::size_t cells = 100;           // finite volumes
  bool uniform_charge = false;       // X fixed at its value at the base (X′ = 0): the memoryless control
};

class ConicalChannel final : public runtime::Backend {
 public:
  explicit ConicalChannel(ConicalChannelParameters p = {}) : p_(p) {
    if (!(p_.length > 0 && p_.base_radius > 0 && p_.tip_radius > 0 && p_.diffusivity > 0 && p_.bulk_concentration > 0 && p_.cells >= 4))
      throw std::invalid_argument("physical_computing::memristive::ConicalChannel: positive geometry, diffusivity and concentration, four cells");
    h_ = p_.length / static_cast<double>(p_.cells);
    const std::size_t K = p_.cells;
    xc_.resize(K), vol_.resize(K), inv_area_int_.resize(K), xcen_.resize(K), dxcen_.resize(K), neqcen_.resize(K);
    for (std::size_t k = 0; k < K; k++) {
      const double a = h_ * static_cast<double>(k), b = a + h_, ra = radius(a), rb = radius(b);
      xc_[k] = a + h_ / 2;
      vol_[k] = std::numbers::pi * h_ * (ra * ra + ra * rb + rb * rb) / 3;
      inv_area_int_[k] = std::abs(slope()) < 1e-30 ? h_ / (std::numbers::pi * ra * ra) : (1 / ra - 1 / rb) / (std::numbers::pi * slope());
      xcen_[k] = fixed_charge(xc_[k]), dxcen_[k] = fixed_charge_gradient(xc_[k]), neqcen_[k] = equilibrium(xc_[k]);
    }
    af_.resize(K + 1), xf_.resize(K + 1), dxf_.resize(K + 1);
    for (std::size_t f = 0; f <= K; f++) {
      const double x = h_ * static_cast<double>(f);
      af_[f] = area(x), xf_[f] = fixed_charge(x), dxf_[f] = fixed_charge_gradient(x);
    }
    reset(0);
  }
  const ConicalChannelParameters& parameters() const { return p_; }

  // Geometry and the fixed charge.
  double slope() const { return (p_.tip_radius - p_.base_radius) / p_.length; }
  double radius(double x) const { return p_.base_radius + slope() * x; }
  double area(double x) const { return std::numbers::pi * radius(x) * radius(x); }
  double faraday() const { return physis::units::si::elementary_charge * physis::units::si::avogadro; }
  double thermal_voltage() const { return physis::units::si::boltzmann * p_.temperature / physis::units::si::elementary_charge; }
  double fixed_charge(double x) const { return -2 * p_.surface_charge / (faraday() * (p_.uniform_charge ? p_.base_radius : radius(x))); }
  double fixed_charge_gradient(double x) const {
    return p_.uniform_charge ? 0.0 : 2 * p_.surface_charge * slope() / (faraday() * radius(x) * radius(x));
  }
  double equilibrium(double x) const {
    const double X = fixed_charge(x);
    return std::sqrt(X * X + 4 * p_.bulk_concentration * p_.bulk_concentration);
  }

  double equilibrium_at_mouth(int which) const { return equilibrium(which == 0 ? 0.0 : p_.length); }

  // Closed forms and times.
  // The conductance of the uncharged cone, 2F²D c_b π R_b R_t/(R T L).
  double uncharged_conductance() const {
    return faraday() * p_.diffusivity * 2 * p_.bulk_concentration * std::numbers::pi * p_.base_radius * p_.tip_radius / (thermal_voltage() * p_.length);
  }
  // The instantaneous conductance at equilibrium, F D/(V_T ∫dx/(A n_eq)), by Gauss–Kronrod quadrature.
  double equilibrium_conductance() const {
    const auto est = calx::quadrature::integrate([&](double x) { return 1 / (area(x) * equilibrium(x)); }, 0.0, p_.length, 0.0, 1e-13);
    return faraday() * p_.diffusivity / (thermal_voltage() * est.value);
  }
  double diffusion_time() const { return p_.length * p_.length / p_.diffusivity; }             // L²/D
  double kamsma_time() const { return p_.length * p_.length / (12 * p_.diffusivity); }         // the monograph's τ_diff
  double first_mode_time() const { return diffusion_time() / (std::numbers::pi * std::numbers::pi); }  // uniform channel, Dirichlet

  // State.
  const std::vector<double>& salt() const { return n_; }
  std::vector<double>& salt() { return n_; }
  const std::vector<double>& centres() const { return xc_; }
  void set_equilibrium() { n_ = neqcen_; }
  double mean_salt() const {
    double s = 0, v = 0;
    for (std::size_t k = 0; k < p_.cells; k++) s += n_[k] * vol_[k], v += vol_[k];
    return s / v;
  }
  // The smallest co-ion share (n − |X|)/n over the cells: the model is physical while it stays positive.
  double co_ion_margin() const {
    double m = 1;
    for (std::size_t k = 0; k < p_.cells; k++) m = std::min(m, (n_[k] - std::abs(xcen_[k])) / n_[k]);
    return m;
  }

  // The resistance integral ∫dx/(A n) (exact over each frustum, n per cell) and the diffusion potential E_d.
  double resistance_integral() const {
    double s = 0;
    for (std::size_t k = 0; k < p_.cells; k++) s += inv_area_int_[k] / n_[k];
    return s;
  }
  double diffusion_potential() const {
    double s = 0;
    for (std::size_t k = 0; k < p_.cells; k++) s += dxcen_[k] * (1 / n_[k] - 1 / neqcen_[k]) * h_;
    return s;
  }
  double current(double voltage) const {
    return faraday() * p_.diffusivity * (voltage / thermal_voltage() - diffusion_potential()) / resistance_integral();
  }

  // One step of the linearly implicit Euler method under the voltage V held over dt.
  void step(double voltage, double dt) {
    const std::size_t K = p_.cells;
    const double F = faraday(), D = p_.diffusivity;
    const double c_drive = current(voltage) / F;  // I/F, lagged
    const double n0 = n_mouth_[0], nL = n_mouth_[1];
    // Face k sits between cell k−1 and k (face 0 at x = 0, face K at x = L).
    std::vector<double> phi(K + 1), dleft(K + 1, 0.0), dright(K + 1, 0.0);
    for (std::size_t f = 0; f <= K; f++) {
      const double A = af_[f], X = xf_[f], C = c_drive + A * D * dxf_[f];
      if (f == 0) {
        phi[f] = -A * D * (n_[0] - n0) / (h_ / 2) + (X / n0) * C;
        dright[f] = -A * D / (h_ / 2);
      } else if (f == K) {
        phi[f] = -A * D * (nL - n_[K - 1]) / (h_ / 2) + (X / nL) * C;
        dleft[f] = A * D / (h_ / 2);
      } else {
        const double nf = 0.5 * (n_[f - 1] + n_[f]);
        phi[f] = -A * D * (n_[f] - n_[f - 1]) / h_ + (X / nf) * C;
        dleft[f] = A * D / h_ - 0.5 * X * C / (nf * nf);
        dright[f] = -A * D / h_ - 0.5 * X * C / (nf * nf);
      }
    }
    // f_k = −(Φ_{k+1} − Φ_k)/V_k; (I − dt J) Δ = dt f, tridiagonal.
    std::vector<double> lo(K, 0.0), di(K), up(K, 0.0), rhs(K);
    for (std::size_t k = 0; k < K; k++) {
      rhs[k] = -dt * (phi[k + 1] - phi[k]) / vol_[k];
      const double jkk = -(dleft[k + 1] - dright[k]) / vol_[k];
      di[k] = 1 - dt * jkk;
      if (k + 1 < K) up[k] = dt * dright[k + 1] / vol_[k];  // −dt J_{k,k+1} = dt ∂Φ_{k+1}/∂n_{k+1} / V_k
      if (k > 0) lo[k] = -dt * dleft[k] / vol_[k];          // −dt J_{k,k−1} = −dt ∂Φ_k/∂n_{k−1} / V_k
    }
    for (std::size_t k = 1; k < K; k++) {
      const double w = lo[k] / di[k - 1];
      di[k] -= w * up[k - 1], rhs[k] -= w * rhs[k - 1];
    }
    rhs[K - 1] /= di[K - 1];
    for (std::size_t k = K - 1; k-- > 0;) rhs[k] = (rhs[k] - up[k] * rhs[k + 1]) / di[k];
    for (std::size_t k = 0; k < K; k++) n_[k] += rhs[k];
    t_ += dt;
  }

  // Holds V for a duration in steps no longer than max_step.
  void hold(double voltage, double duration, double max_step) {
    const auto steps = static_cast<std::size_t>(std::ceil(duration / max_step - 1e-12));
    for (std::size_t s = 0; s < steps; s++) step(voltage, duration / static_cast<double>(steps));
  }
  // Relaxes to the steady state under V (until the largest relative change per step falls below tol).
  void relax(double voltage, double dt, double tol = 1e-13, std::size_t max_steps = 200000) {
    for (std::size_t s = 0; s < max_steps; s++) {
      const auto before = n_;
      step(voltage, dt);
      double ch = 0;
      for (std::size_t k = 0; k < p_.cells; k++) ch = std::max(ch, std::abs(n_[k] - before[k]) / n_[k]);
      if (ch < tol) return;
    }
  }

  // The steady current under V by an independent method: shooting on n′ = [(X/n)(I/(F A) + D X′) − Φ/A]/D from the
  // base (RK4, `steps` steps), Φ found by Brent so that n(L) = n_eq(L), and I by Brent so that the voltage of the
  // solution is V.
  double shooting_current(double voltage, int steps = 20000) const {
    const double F = faraday(), D = p_.diffusivity, VT = thermal_voltage(), L = p_.length;
    // Returns n(L) − n_eq(L) and fills the voltage of the solution.
    auto shoot = [&](double I, double flux, double* volt) {
      auto rhs = [&](double x, const std::array<double, 3>& y) {
        const double n = y[0], A = area(x), X = fixed_charge(x), dX = fixed_charge_gradient(x);
        return std::array<double, 3>{((X / n) * (I / (F * A) + D * dX) - flux / A) / D, 1 / (A * n), dX * (1 / n - 1 / equilibrium(x))};
      };
      std::array<double, 3> y{equilibrium(0.0), 0, 0};
      const double dx = L / steps;
      for (int s = 0; s < steps; s++) {
        const double x = dx * s;
        auto add = [](const std::array<double, 3>& a, const std::array<double, 3>& b, double c) {
          return std::array<double, 3>{a[0] + c * b[0], a[1] + c * b[1], a[2] + c * b[2]};
        };
        const auto k1 = rhs(x, y), k2 = rhs(x + dx / 2, add(y, k1, dx / 2)), k3 = rhs(x + dx / 2, add(y, k2, dx / 2)), k4 = rhs(x + dx, add(y, k3, dx));
        for (int i = 0; i < 3; i++) y[i] += dx / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]);
        if (!(y[0] > 1e-9 * p_.bulk_concentration) || !std::isfinite(y[0])) return -1e30;
      }
      if (volt) *volt = VT * (I / (F * D) * y[1] + y[2]);
      return y[0] - equilibrium(L);
    };
    auto voltage_of = [&](double I) {
      // The salt flux is bounded by the current's share and the diffusion across the channel.
      const double bound = 2 * std::abs(I) / F + 10 * area(0.0) * D * equilibrium(p_.length) / L + 1e-30;
      const auto root = calx::solvers::brent([&](double flux) { return shoot(I, flux, nullptr); }, -bound, bound, 1e-30, 300);
      double v = 0;
      shoot(I, root.x, &v);
      return v;
    };
    const double g0 = equilibrium_conductance();
    double lo = -10 * std::abs(voltage) * g0 * 50, hi = 10 * std::abs(voltage) * g0 * 50;
    const auto root = calx::solvers::brent([&](double I) { return voltage_of(I) - voltage; }, std::min(lo, hi), std::max(lo, hi), 1e-30, 300);
    return root.x;
  }

  // Backend.
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "memristive", d.substrate = "conical nanofluidic channel (ionic memristor)";
    d.accepts = {tasks::Kind::filter, tasks::Kind::function};
    d.inputs = {{"voltage", "V"}};
    d.outputs = {{"current", "A"}};
    d.time_scale = kamsma_time();
    d.materials.materials = {{"water", "the solvent"}, {"potassium chloride", "the salt (declared)"},
                             {"polyethylene terephthalate", "a track-etched membrane (declared)"}, {"silver", "Ag/AgCl electrodes"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.model = "cross-section-averaged Teorell–Meyer–Sievers transport in a charged cone with Donnan mouths (Kamsma mechanism)";
    d.limits = {"no electro-osmosis", "equal diffusivities", "no access resistance", "electroneutral cross-sections", "isothermal"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed, t_ = 0;
    n_.assign(p_.cells, 0.0);
    set_equilibrium();
  }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != 1) throw std::invalid_argument("physical_computing::memristive::ConicalChannel::apply: one input, the voltage");
    voltage_ = inputs[0];
    hold(voltage_, duration, kamsma_time() / 50);
  }
  std::vector<double> read() const override { return {current(voltage_)}; }
  double time() const override { return t_; }
  runtime::Provenance provenance() const override {
    runtime::Provenance pr;
    pr.kind = runtime::BackendKind::simulator, pr.family = "memristive", pr.substrate = "conical nanofluidic channel";
    pr.model = "Teorell–Meyer–Sievers transport, finite volumes, linearly implicit Euler", pr.version = "0.1 (ADR 0076)", pr.seed = seed_;
    pr.conditions = {{"bulk concentration (mol/m^3)", p_.bulk_concentration}, {"surface charge (C/m^2)", p_.surface_charge}, {"temperature (K)", p_.temperature}};
    return pr;
  }

 private:
  ConicalChannelParameters p_;
  double h_ = 0, t_ = 0, voltage_ = 0;
  std::vector<double> xc_, vol_, inv_area_int_, n_, xcen_, dxcen_, neqcen_, af_, xf_, dxf_;
  std::array<double, 2> n_mouth_{equilibrium_at_mouth(0), equilibrium_at_mouth(1)};
  std::uint64_t seed_ = 0;
};

}  // namespace physical_computing::memristive
