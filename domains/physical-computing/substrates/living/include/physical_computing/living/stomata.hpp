// Stomata as distributed optimisers of carbon gain against water loss (substrates/living/README.md; the monograph's
// ch. 53 and its suite EC9).
//
// A stoma is a pore whose two guard cells open and close it. Through it CO₂ diffuses in and water vapour out, so that
// opening it buys carbon at the price of water. Cowan and Farquhar (1977, Symp. Soc. Exp. Biol. 31, 471–505) showed
// that a leaf losing the least water for a given carbon gain keeps the marginal gain ∂A/∂E equal to a constant λ;
// this header computes that optimum for one patch of leaf and for a leaf of many patches joined by its veins, and the
// local rule by which guard cells can reach it.
//
// What is here:
// - the monograph's patch, A(g) = A_max g/(g + K_m) with E = 1.6 g D (g the conductance to CO₂, D the leaf-to-air
//   vapour deficit as a mole fraction). It is not only phenomenological: a linear demand A = k (c_i − Γ*) supplied by
//   diffusion A = g (c_a − c_i) gives exactly this form, with K_m = k and A_max = k (c_a − Γ*); so EC9's A_max = 25 µmol
//   m⁻² s⁻¹ and K_m = 0.12 mol m⁻² s⁻¹ imply c_a − Γ* = A_max/K_m = 208 µmol mol⁻¹ (implied_drawdown_range()). Its
//   Cowan–Farquhar optimum in closed form, g* = √(A_max K_m/(1.6 λ D)) − K_m, the deficit at which transpiration
//   peaks, A_max/(6.4 λ K_m), the peak A_max/(4λ), and the deficit at which the optimum closes, A_max/(1.6 λ K_m);
//   EC9's guard-cell rule (forward Euler of ġ = η (∂A/∂g − 1.6 λ D)) reproduced;
// - the electron-transport-limited leaf of Farquhar, von Caemmerer and Berry (1980, Planta 149, 78–90),
//   A = (J/4)(c_i − Γ*)/(c_i + 2Γ*), with supply by diffusion, its optimum found by root finding, and Medlyn et al.'s
//   approximation c_i/c_a = ξ/(ξ + √D), ξ = √(3Γ*/(1.6 λ)) (2011, Glob. Change Biol. 17, 2134–2144), whose error is
//   measured against the exact optimum;
// - a leaf of many areoles on a network of veins (physis's Kirchhoff networks): each areole transpires 1.6 g_i D_i a_i
//   (a_i its area), the veins carry the water from the petiole held at ψ_s, and the areoles' water potentials ψ_i follow
//   from Kirchhoff's laws. The leaf maximises Φ(g) = Σ a_i A_i − λ Σ a_i E_i − (κ/2) Σ_veins Q²/K, the last term the
//   power dissipated in the veins (equal to Eᵀ R E, R the veins' transfer resistance), a quadratic stand-in for the
//   hydraulic cost of drawing water at low potential (after the gain–risk reasoning of Sperry et al. 2017, Plant Cell
//   Environ. 40, 816–830). Its gradient is local: ∂Φ/∂g_i = a_i [A_i'(g_i) − 1.6 D_i (λ + κ (ψ_s − ψ_i))], each guard cell
//   needing only its own carbon gain, deficit and water potential, the veins computing the coupling. Φ is strictly
//   concave, so the optimum is unique, the guard cells' gradient flow reaches it from any start, and Φ never falls on
//   the way. It is held to a centralised Newton solution.
// - the monograph's asymmetric opening and closing kinetics under fast sunflecks, simulated and held to its plateau.
//
// The computation done: the allocation of a leaf's water among its patches at a price, a concave programme of as many
// variables as areoles, solved by local rules and physical coupling.
//
// State and parameters (SI, molar): g in mol m⁻² s⁻¹ (conductance to CO₂, as the monograph), A in mol CO₂ m⁻² s⁻¹, D and
// c in mol mol⁻¹, λ = ∂A/∂E in mol CO₂ (mol H₂O)⁻¹ (the monograph's 0.0018; its inverse is Cowan and Farquhar's λ), areas
// in m², vein conductances in mol s⁻¹ Pa⁻¹, water potentials in Pa, κ in mol CO₂ (mol H₂O)⁻¹ Pa⁻¹. Γ* = 42.75 µmol mol⁻¹
// at 25 °C (Bernacchi et al. 2001, Plant Cell Environ. 24, 253–259). The response time of guard cells, 600 s, is within
// the 5–15 min of the monograph's table for its EC9 leaf.
//
// Noise: a guard cell's sensing of the deficit may be perturbed by a keyed stream (switchable), for the monograph's
// Jensen penalty. Integrator: forward Euler with projection at g_min (as EC9), stable while h η |∂²Φ/∂g²| < 2;
// the optimum is found to the Newton tolerance.
//
// Limits: steady photosynthesis (no light response, no temperature); boundary-layer conductance infinite; the veins'
// conductances fixed (no cavitation, no capacitance); κ is a declared price, not a measured one; patchy stomatal
// conductance is not produced: Φ is concave and its optimum unique, so the patchiness of real leaves (which the
// monograph models by lateral Mexican-hat coupling) needs dynamics that are not gradient ascent, and none is built here.
// Checks: tests/check_stomata.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/optimisation/minimise.hpp>
#include <calx/random/stream.hpp>
#include <calx/solvers/roots.hpp>
#include <physis/discretisation/kirchhoff.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::living {

// ---- One patch: the monograph's assimilation curve -----------------------------------------------------------------

inline constexpr double water_to_carbon_diffusivity = 1.6;  // ratio of the diffusivities of H₂O and CO₂ in air (Graham's law)

struct LinearDemandPatch {
  double a_max = 25e-6;  // mol CO₂ m⁻² s⁻¹ (EC9)
  double k_m = 0.12;     // mol m⁻² s⁻¹ (EC9)
  double assimilation(double g) const { return a_max * g / (g + k_m); }
  double slope(double g) const { return a_max * k_m / ((g + k_m) * (g + k_m)); }
  double curvature(double g) const { return -2 * a_max * k_m / ((g + k_m) * (g + k_m) * (g + k_m)); }
  // c_a − Γ* implied by reading A(g) as a linear demand supplied by diffusion, mol mol⁻¹.
  double implied_drawdown_range() const { return a_max / k_m; }
};

inline double transpiration(double g, double deficit) { return water_to_carbon_diffusivity * g * deficit; }

// The Cowan–Farquhar optimum of one patch, ∂A/∂g = 1.6 λ D, closed at zero where the optimum would be negative.
inline double optimal_conductance(const LinearDemandPatch& p, double lambda, double deficit) {
  return std::max(0.0, std::sqrt(p.a_max * p.k_m / (water_to_carbon_diffusivity * lambda * deficit)) - p.k_m);
}
// The transpiration at the optimum as a function of D, E*(D) = √(1.6 A_max K_m D/λ) − 1.6 K_m D: its peak's deficit and
// value, and the deficit beyond which the optimum is closed.
inline double peak_deficit(const LinearDemandPatch& p, double lambda) { return p.a_max / (4 * water_to_carbon_diffusivity * lambda * p.k_m); }
inline double peak_transpiration(const LinearDemandPatch& p, double lambda) { return p.a_max / (4 * lambda); }
inline double closing_deficit(const LinearDemandPatch& p, double lambda) { return p.a_max / (water_to_carbon_diffusivity * lambda * p.k_m); }

// EC9's guard-cell rule: `steps` forward-Euler steps of ġ = η (∂A/∂g − 1.6 λ D), clipped below at g_min. In molar
// units EC9's step of 0.0004 on µmol is η h = 400.
inline double guard_cell_rule(const LinearDemandPatch& p, double lambda, double deficit, double g0, double eta_h, int steps, double g_min) {
  double g = g0;
  for (int k = 0; k < steps; k++) g = std::max(g_min, g + eta_h * (p.slope(g) - water_to_carbon_diffusivity * lambda * deficit));
  return g;
}

// ---- The electron-transport-limited leaf (Farquhar, von Caemmerer and Berry 1980) --------------------------------

struct ElectronTransportLeaf {
  double j_over_4 = 30e-6;       // J/4, mol m⁻² s⁻¹ (declared)
  double gamma_star = 42.75e-6;  // mol mol⁻¹ at 25 °C (Bernacchi et al. 2001)
  double c_a = 400e-6;           // mol mol⁻¹ (declared)

  double demand(double ci) const { return j_over_4 * (ci - gamma_star) / (ci + 2 * gamma_star); }
  double demand_slope(double ci) const { return j_over_4 * 3 * gamma_star / ((ci + 2 * gamma_star) * (ci + 2 * gamma_star)); }
  // c_i where supply g (c_a − c_i) meets demand: the positive root of g c² + (a − g(c_a − 2Γ*)) c − Γ*(2 g c_a + a) = 0.
  double intercellular(double g) const {
    const double a = j_over_4, G = gamma_star;
    const double b = a - g * (c_a - 2 * G), c = -G * (2 * g * c_a + a);
    const double disc = std::sqrt(b * b - 4 * g * c);
    return b > 0 ? -2 * c / (b + disc) : (-b + disc) / (2 * g);
  }
  double assimilation(double g) const { return demand(intercellular(g)); }
  // dA/dg = f'(c_a − c_i)² / (f'(c_a − c_i) + f), from differentiating supply = demand.
  double slope(double g) const {
    const double ci = intercellular(g), x = c_a - ci, f = demand(ci), fp = demand_slope(ci);
    return fp * x * x / (fp * x + f);
  }
  // The Cowan–Farquhar optimum, dA/dg = 1.6 λ D, by Brent's method on [1e−6, 10] mol m⁻² s⁻¹ (0 if closed).
  double optimal_conductance(double lambda, double deficit) const {
    const double price = water_to_carbon_diffusivity * lambda * deficit;
    auto h = [&](double g) { return slope(g) - price; };
    if (h(1e-6) <= 0) return 0.0;
    if (h(10.0) >= 0) return 10.0;
    return calx::solvers::brent(h, 1e-6, 10.0, 1e-15).x;
  }
};

// Medlyn et al. (2011): c_i/c_a ≈ ξ/(ξ + √D) with ξ = √(3Γ*/(1.6 λ)), λ = ∂A/∂E as here; the conductance to water is
// then 1.6 (1 + ξ/√D) A/c_a, ξ being their g₁ in (mol mol⁻¹)^½.
inline double medlyn_ratio(double gamma_star, double lambda, double deficit) {
  const double xi = std::sqrt(3 * gamma_star / (water_to_carbon_diffusivity * lambda));
  return xi / (xi + std::sqrt(deficit));
}

// ---- Asymmetric kinetics under sunflecks (the monograph's ch. 53 model) --------------------------------------------

// ġ = (g*(t) − g)/τ_open when g*(t) > g, (g*(t) − g)/τ_close otherwise, with g*(t) = g_high for the first `duty` of
// every period and g_low for the rest; stepped exactly (each piece is an exponential relaxation) and averaged over the
// last half of `periods` periods. The monograph's plateau is (d τ_c g_h + (1 − d) τ_o g_l)/(d τ_c + (1 − d) τ_o) in the
// limit of short periods.
inline double sunfleck_mean_conductance(double g_high, double g_low, double duty, double period, double tau_open, double tau_close, int periods,
                                        int substeps = 20) {
  double g = 0.5 * (g_high + g_low), sum = 0, time = 0;
  for (int p = 0; p < periods; p++)
    for (int phase = 0; phase < 2; phase++) {
      const double target = phase == 0 ? g_high : g_low, length = (phase == 0 ? duty : 1 - duty) * period, dt = length / substeps;
      for (int k = 0; k < substeps; k++) {
        const double tau = target > g ? tau_open : tau_close, decay = std::exp(-dt / tau);
        // the mean of g over the substep of an exact relaxation
        const double mean = target + (g - target) * tau * (1 - decay) / dt;
        if (p >= periods / 2) sum += mean * dt, time += dt;
        g = target + (g - target) * decay;
      }
    }
  return sum / time;
}
inline double sunfleck_plateau(double g_high, double g_low, double duty, double tau_open, double tau_close) {
  return (duty * tau_close * g_high + (1 - duty) * tau_open * g_low) / (duty * tau_close + (1 - duty) * tau_open);
}

// ---- A leaf of areoles on its veins --------------------------------------------------------------------------------

struct Areole {
  LinearDemandPatch patch{};
  double deficit = 0.015;  // mol mol⁻¹
  double area = 1e-6;      // m² (one areole of a square millimetre; 0 for a vertex without stomata, such as the petiole)
};

class HydraulicLeaf {
 public:
  // veins: the network of the leaf's veins, conductances in mol s⁻¹ Pa⁻¹; supply: the vertices held at ψ_s (the
  // petiole); areoles: one per vertex.
  HydraulicLeaf(physis::discretisation::ConductanceNetwork veins, std::vector<std::size_t> supply, std::vector<Areole> areoles, double lambda, double kappa,
                double psi_supply = 0)
      : veins_(std::move(veins)), supply_(std::move(supply)), areoles_(std::move(areoles)), lambda_(lambda), kappa_(kappa), psi_s_(psi_supply) {
    if (areoles_.size() != veins_.vertices) throw std::invalid_argument("HydraulicLeaf: one areole per vertex");
    if (supply_.empty()) throw std::invalid_argument("HydraulicLeaf: the leaf needs a supply");
    for (std::size_t v = 0; v < areoles_.size(); v++)
      if (areoles_[v].area > 0) variables_.push_back(v);
    set_response_time(600.0);
  }

  std::size_t vertices() const { return veins_.vertices; }
  const std::vector<std::size_t>& variables() const { return variables_; }
  const std::vector<Areole>& areoles() const { return areoles_; }
  std::vector<Areole>& areoles() { return areoles_; }
  double lambda() const { return lambda_; }
  double kappa() const { return kappa_; }
  void set_kappa(double k) { kappa_ = k; }

  // Each areole's guard cells move at η_i = 1/(τ |A_i''(g_i⁰)|), g_i⁰ its uncoupled optimum: a linear response time τ
  // about the optimum when κ = 0 (declared calibration).
  void set_response_time(double tau) {
    tau_ = tau;
    eta_.assign(vertices(), 0.0);
    for (std::size_t v : variables_) {
      const auto& a = areoles_[v];
      eta_[v] = 1.0 / (tau * std::fabs(a.patch.curvature(optimal_conductance(a.patch, lambda_, a.deficit))));
    }
  }
  double response_time() const { return tau_; }

  // Transpiration of each vertex, mol s⁻¹.
  std::vector<double> transpiration(const std::vector<double>& g) const {
    std::vector<double> e(vertices(), 0.0);
    for (std::size_t v : variables_) e[v] = areoles_[v].area * physical_computing::living::transpiration(g[v], areoles_[v].deficit);
    return e;
  }
  // Water potentials, Pa, and the dissipation in the veins, by Kirchhoff with the transpiration drawn as outflow.
  physis::discretisation::KirchhoffSolution hydraulics(const std::vector<double>& g) const {
    const auto e = transpiration(g);
    std::vector<double> injection(vertices());
    for (std::size_t v = 0; v < vertices(); v++) injection[v] = -e[v];
    std::vector<std::pair<std::size_t, double>> fixed;
    for (std::size_t s : supply_) fixed.push_back({s, psi_s_});
    return physis::discretisation::solve_kirchhoff(veins_, fixed, injection);
  }
  std::vector<double> drawdown(const std::vector<double>& g) const {
    const auto h = hydraulics(g);
    std::vector<double> d(vertices());
    for (std::size_t v = 0; v < vertices(); v++) d[v] = psi_s_ - h.potential[v];
    return d;
  }

  // Φ(g), mol CO₂ s⁻¹.
  double objective(const std::vector<double>& g) const {
    double phi = 0;
    for (std::size_t v : variables_) {
      const auto& a = areoles_[v];
      phi += a.area * (a.patch.assimilation(g[v]) - lambda_ * physical_computing::living::transpiration(g[v], a.deficit));
    }
    return phi - 0.5 * kappa_ * hydraulics(g).dissipation;
  }
  // ∂Φ/∂g_i, each from the areole's own quantities and its water potential.
  std::vector<double> gradient(const std::vector<double>& g) const {
    const auto d = drawdown(g);
    std::vector<double> out(vertices(), 0.0);
    for (std::size_t v : variables_) {
      const auto& a = areoles_[v];
      out[v] = a.area * (a.patch.slope(g[v]) - water_to_carbon_diffusivity * a.deficit * (lambda_ + kappa_ * d[v]));
    }
    return out;
  }
  // The guard cells' rule, ġ_i = η_i [A_i' − 1.6 D_i (λ + κ Δψ_i)]: the gradient per unit area, scaled by η_i.
  // `sensed` (optional) replaces each areole's deficit as its guard cells sense it.
  std::vector<double> local_rule(const std::vector<double>& g, const std::vector<double>* sensed = nullptr) const {
    const auto d = drawdown(g);
    std::vector<double> out(vertices(), 0.0);
    for (std::size_t v : variables_) {
      const auto& a = areoles_[v];
      const double D = sensed ? (*sensed)[v] : a.deficit;
      out[v] = eta_[v] * (a.patch.slope(g[v]) - water_to_carbon_diffusivity * D * (lambda_ + kappa_ * d[v]));
    }
    return out;
  }
  // Forward Euler of the local rule for `duration` seconds at step h, clipped below at g_min.
  std::vector<double> run(std::vector<double> g, double duration, double h, double g_min = 1e-3, const std::vector<double>* sensed = nullptr,
                          std::vector<double>* objective_trace = nullptr) const {
    const auto steps = static_cast<std::size_t>(std::llround(duration / h));
    for (std::size_t k = 0; k < steps; k++) {
      const auto r = local_rule(g, sensed);
      for (std::size_t v : variables_) g[v] = std::max(g_min, g[v] + h * r[v]);
      if (objective_trace) objective_trace->push_back(objective(g));
    }
    return g;
  }

  // Each areole's Cowan–Farquhar optimum, ignoring the veins (the optimum when κ = 0).
  std::vector<double> uncoupled_optimum() const {
    std::vector<double> g(vertices(), 0.0);
    for (std::size_t v : variables_) g[v] = optimal_conductance(areoles_[v].patch, lambda_, areoles_[v].deficit);
    return g;
  }

  // The veins' transfer resistance between areoles, R_ij = ∂Δψ_i/∂E_j (Pa s mol⁻¹), one Kirchhoff solve per areole.
  calx::linalg::Matrix transfer_resistance() const {
    const std::size_t m = variables_.size();
    calx::linalg::Matrix R(m);
    std::vector<std::pair<std::size_t, double>> fixed;
    for (std::size_t s : supply_) fixed.push_back({s, 0.0});
    for (std::size_t j = 0; j < m; j++) {
      std::vector<double> injection(vertices(), 0.0);
      injection[variables_[j]] = -1.0;
      const auto h = physis::discretisation::solve_kirchhoff(veins_, fixed, injection);
      for (std::size_t i = 0; i < m; i++) R(i, j) = -h.potential[variables_[i]];
    }
    return R;
  }

  // The optimum by Newton's method on Φ with its exact Hessian, H_ij = a_i A_i'' δ_ij − κ (1.6 a_i D_i) R_ij (1.6 a_j D_j),
  // with backtracking; interior optima only (refused if a conductance would fall below g_min).
  std::vector<double> centralised_optimum(std::vector<double> g, double tolerance = 1e-14, int max_iterations = 100, double g_min = 1e-6) const {
    const std::size_t m = variables_.size();
    const auto R = transfer_resistance();
    for (int it = 0; it < max_iterations; it++) {
      const auto grad = gradient(g);
      calx::linalg::Matrix negH(m), rhs(m);
      double norm = 0;
      for (std::size_t i = 0; i < m; i++) {
        const auto& ai = areoles_[variables_[i]];
        for (std::size_t j = 0; j < m; j++) {
          const auto& aj = areoles_[variables_[j]];
          negH(i, j) = kappa_ * water_to_carbon_diffusivity * ai.area * ai.deficit * R(i, j) * water_to_carbon_diffusivity * aj.area * aj.deficit;
        }
        negH(i, i) -= ai.area * ai.patch.curvature(g[variables_[i]]);
        rhs(i, 0) = grad[variables_[i]];
        norm = std::max(norm, std::fabs(grad[variables_[i]] / ai.area));
      }
      if (norm < tolerance) return g;
      const auto step = calx::linalg::solve(negH, rhs);
      const double phi0 = objective(g);
      double t = 1;
      std::vector<double> trial = g;
      for (int back = 0; back < 60; back++, t *= 0.5) {
        bool ok = true;
        for (std::size_t i = 0; i < m; i++) {
          trial[variables_[i]] = g[variables_[i]] + t * step(i, 0);
          ok = ok && trial[variables_[i]] > g_min;
        }
        if (ok && objective(trial) >= phi0 - 1e-30) break;
      }
      g = trial;
    }
    throw std::runtime_error("HydraulicLeaf::centralised_optimum: Newton did not converge");
  }

  // The best single conductance shared by every areole (a central controller that cannot tell areoles apart), by
  // Brent's minimiser on [g_lo, g_hi]; returns Φ at it.
  double best_uniform_objective(double g_lo = 1e-3, double g_hi = 1.0) const {
    auto f = [&](double x) {
      std::vector<double> g(vertices(), 0.0);
      for (std::size_t v : variables_) g[v] = x;
      return -objective(g);
    };
    return -calx::optimisation::brent_minimise(f, g_lo, g_hi, 1e-12).f;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "living", d.substrate = "leaf stomata on a network of veins";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"vapour deficit at each areole", "mol/mol"}, {"assimilation capacity at each areole (light)", "mol/(m^2 s)"}, {"supply water potential", "Pa"}};
    d.outputs = {{"stomatal conductance of each areole", "mol/(m^2 s)"}, {"leaf temperature or transpiration (read by thermal imaging)", "mol/(m^2 s)"}};
    d.time_scale = tau_;
    d.power = 0;  // the guard cells' metabolic power is not modelled
    d.materials.materials = {{"living leaf", "the computer"}, {"water", "the transpired medium"}};
    d.materials.hazards = {"none"};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::biodegradable;
    d.model = "Cowan and Farquhar (1977) optimum with the monograph's assimilation curve (a linear demand with diffusion), coupled through the "
              "veins by physis's Kirchhoff networks; guard cells by gradient ascent of the leaf's carbon gain less water and hydraulic costs";
    d.limits = {"steady photosynthesis, no light or temperature response", "infinite boundary-layer conductance", "fixed vein conductances (no cavitation, no capacitance)",
                "declared price of water potential κ", "no patchy stomatal dynamics"};
    return d;
  }

 private:
  physis::discretisation::ConductanceNetwork veins_;
  std::vector<std::size_t> supply_;
  std::vector<Areole> areoles_;
  double lambda_, kappa_, psi_s_;
  std::vector<std::size_t> variables_;
  std::vector<double> eta_;
  double tau_ = 600;
};

// A rectangular leaf: rows × cols areoles of `area` on a square lattice of veins of conductance `vein`, and a petiole
// (the last vertex, no stomata) joined to the middle of the bottom row by `petiole` (mol s⁻¹ Pa⁻¹).
inline std::pair<physis::discretisation::ConductanceNetwork, std::vector<std::size_t>> leaf_lattice(std::size_t rows, std::size_t cols, double vein,
                                                                                                    double petiole) {
  physis::discretisation::ConductanceNetwork net;
  net.vertices = rows * cols + 1;
  for (std::size_t r = 0; r < rows; r++)
    for (std::size_t c = 0; c < cols; c++) {
      const std::size_t v = r * cols + c;
      if (c + 1 < cols) net.add(v, v + 1, vein);
      if (r + 1 < rows) net.add(v, v + cols, vein);
    }
  net.add(rows * cols, cols / 2, petiole);
  return {net, {rows * cols}};
}

}  // namespace physical_computing::living
