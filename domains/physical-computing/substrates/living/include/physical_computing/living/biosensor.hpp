// A contained cellular biosensor: cells in a hydrogel capsule that report an analyte in the water or the soil.
//
// Substrate: a permselective hydrogel microcapsule holding engineered cells, their reporter read by
// fluorescence or electrochemically. What the substrate computes is an estimate of a concentration; what limits
// it is diffusion through the shell, the cells' own consumption of the analyte, the shot noise of molecular
// arrivals, the free energy its sensing circuit dissipates, and the bursty expression of its reporter.
//
// Model and source: the monograph's ch51 (theorem thm:ch51_biosensor_bound, on the capsule of definition
// def:ch51_biosensor_channel): the diffusion delay R²/(π²D) and the response time τ₉₀; the spherical Thiele
// effectiveness η = 3(Φ coth Φ − 1)/Φ² with Φ = R√(k/D); and the joint detection-limit bound whose three terms
// are a Berg–Purcell arrival term, a thermodynamic-uncertainty term in the ATP the circuit spends, and a
// reporter term carrying ch47's burst factor. The literature behind them: Thiele 1939 (Industrial and
// Engineering Chemistry) for the effectiveness factor, Berg and Purcell 1977 (Biophysical Journal) for the
// precision of a diffusion-limited sensor, Smoluchowski 1917 for the absorbing-sphere flux, Barato and Seifert
// 2015 (Physical Review Letters) for the thermodynamic uncertainty relation, and Levin's and Tabor's groups for
// the engineered reporters. The wall-plug account follows the domain's own boundary equation (computer/wallplug)
// and prices the cells' metabolism with the family's ATP ledger (cell_energy.hpp, ch50).
//
// State and units, all SI: a capsule radius in metres, a diffusivity in m² s⁻¹, a consumption rate in s⁻¹, a
// reporter decay in s⁻¹, concentrations in molecules per cubic metre unless a caller works in moles per cubic
// metre throughout (only ratios enter the bound), times in seconds, energies in joules, powers in watts.
//
// Noise and non-idealities: the three terms of the bound are the non-idealities, and they are added as the
// theorem adds them, taking the sources independent. The capsule itself is noiseless here.
//
// Integrator and error: none. Everything is closed form; the only numerical work is the quadrature a check uses
// to hold the Thiele factor to the exact radial profile, and the bisection that inverts η.
//
// Limits: one analyte, a step exposure, a baseline far below the receptor's K_d, so the response is linear; a
// spherical capsule with a uniform cell density and first-order consumption, so neither saturation nor a cell
// gradient is modelled; the bound is a bound, not a prediction of what a device achieves; the wall-plug account
// counts only the boundaries a caller declares, and reports the rest as missing, never as zero.
// Checks: tests/check_biosensor.cpp.
#pragma once

#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/living/cell_energy.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::living {

// ---- the capsule ----------------------------------------------------------------------------------------------------------------

struct Capsule {
  double radius = 200e-6;        // m, ch51's 100–500 µm capsule
  double diffusivity = 1.0e-9;   // m² s⁻¹, a small molecule in the gel
  double consumption = 0;        // s⁻¹, first-order loss of the analyte inside
  double maturation = 1.0 / 600; // s⁻¹, the reporter's decay (and so its maturation rate)

  void validate(const char* where) const {
    if (!(radius > 0) || !(diffusivity > 0)) throw std::invalid_argument(std::string(where) + ": a positive radius and diffusivity");
    if (!(consumption >= 0)) throw std::invalid_argument(std::string(where) + ": a non-negative consumption");
    if (!(maturation > 0)) throw std::invalid_argument(std::string(where) + ": a positive reporter decay");
  }
  // ch51: the shell's equilibration time R²/(π²D), the first eigenvalue of the sphere.
  double diffusion_time() const {
    validate("physical_computing::living::Capsule::diffusion_time");
    return radius * radius / (std::numbers::pi_v<double> * std::numbers::pi_v<double> * diffusivity);
  }
  // ch51 eq. resp_time: the floor under the time to reach nine tenths of the response.
  double response_time() const { return std::log(10.0) * (diffusion_time() + 1 / maturation); }

  double thiele() const {  // Φ = R √(k/D)
    validate("physical_computing::living::Capsule::thiele");
    return radius * std::sqrt(consumption / diffusivity);
  }
  // ch51 eq. thiele_eff: η = 3(Φ coth Φ − 1)/Φ², with its Φ → 0 limit 1 − Φ²/15.
  static double effectiveness_at(double modulus) {
    if (!(modulus >= 0)) throw std::invalid_argument("physical_computing::living::Capsule::effectiveness_at: a non-negative modulus");
    if (modulus < 1e-4) return 1 - modulus * modulus / 15;
    return 3 * (modulus / std::tanh(modulus) - 1) / (modulus * modulus);
  }
  double effectiveness() const { return effectiveness_at(thiele()); }
  // The exact radial profile c(r)/c₀ = (R/r) sinh(λr)/sinh(λR), λ = √(k/D); 1 everywhere with no consumption.
  double profile(double r) const {
    validate("physical_computing::living::Capsule::profile");
    if (!(r >= 0 && r <= radius)) throw std::invalid_argument("physical_computing::living::Capsule::profile: a radius within the capsule");
    const double lambda = std::sqrt(consumption / diffusivity);
    if (lambda * radius < 1e-8) return 1;
    if (r < 1e-12 * radius) return lambda * radius / std::sinh(lambda * radius);
    return (radius / r) * std::sinh(lambda * r) / std::sinh(lambda * radius);
  }
  // The largest modulus at which the capsule still passes a declared share of the outside concentration.
  static double modulus_for(double share, double most = 100) {
    if (!(share > 0 && share < 1)) throw std::invalid_argument("physical_computing::living::Capsule::modulus_for: a share in (0, 1)");
    double low = 0, high = most;
    for (int i = 0; i < 200; i++) {
      const double middle = 0.5 * (low + high);
      (effectiveness_at(middle) > share ? low : high) = middle;
    }
    return 0.5 * (low + high);
  }
};

// The flux onto a perfectly absorbing sphere of radius a in a bath at concentration c (Smoluchowski 1917),
// and the arrivals it counts in a window: the standard against which ch51's first term is read.
inline double smoluchowski_rate(double diffusivity, double cell_radius, double concentration) {
  if (!(diffusivity > 0) || !(cell_radius > 0) || !(concentration >= 0)) throw std::invalid_argument("physical_computing::living::smoluchowski_rate: positive transport and a non-negative concentration");
  return 4 * std::numbers::pi_v<double> * diffusivity * cell_radius * concentration;
}

// ---- the detection limit of an ensemble -----------------------------------------------------------------------------------------

// ch51's three noise terms and the bound they make. Each is returned on its own, so that which one binds can be
// read off, and the thermodynamic term can be inverted for the ATP a declared precision needs.
struct Ensemble {
  Capsule capsule;
  double capsules = 1e4;         // M_cap
  double cells_per_capsule = 1e3;  // N_c
  double cell_radius = 1e-6;     // a_cell, m
  double sensitivity = 1.0;      // χ_c, the reporter's relative response per relative concentration
  double burst = 1.0;            // B_burst ≥ 1 (ch47)
  double steady_reporter = 100;  // y_ss(c₀), copies
  double confidence = 1.96;      // z_α
  double temperature = 300;      // K
  double atp_rate = 1e3;         // r_ATP, hydrolyses per second per cell
  double atp_free_energy = AtpLedger{}.free_energy;  // Δμ_ATP, J

  double cells() const { return capsules * cells_per_capsule; }
  void validate(const char* where) const {
    capsule.validate(where);
    if (!(capsules >= 1) || !(cells_per_capsule >= 1)) throw std::invalid_argument(std::string(where) + ": at least one capsule and one cell");
    if (!(cell_radius > 0) || !(sensitivity > 0) || !(burst >= 1)) throw std::invalid_argument(std::string(where) + ": a positive cell, a positive sensitivity and a burst factor of at least one");
    if (!(steady_reporter > 0) || !(confidence > 0) || !(temperature > 0)) throw std::invalid_argument(std::string(where) + ": a positive reporter level, confidence and temperature");
    if (!(atp_rate > 0) || !(atp_free_energy > 0)) throw std::invalid_argument(std::string(where) + ": a positive ATP rate and free energy");
  }
  void require_window(double window, const char* where) const {
    if (!(window > capsule.response_time())) throw std::invalid_argument(std::string(where) + ": a window longer than the response time τ₉₀");
  }

  // ch51's first term as printed: 1/(4 D a η c₀ τ).
  double arrival_term(double concentration, double window) const {
    validate("physical_computing::living::Ensemble::arrival_term");
    require_window(window, "physical_computing::living::Ensemble::arrival_term");
    return 1 / (4 * capsule.diffusivity * cell_radius * capsule.effectiveness() * concentration * window);
  }
  // The same term from the arrivals a perfect absorber counts: 1/(4π D a η c₀ τ), which is the printed one over π.
  double arrival_term_by_count(double concentration, double window) const {
    validate("physical_computing::living::Ensemble::arrival_term_by_count");
    require_window(window, "physical_computing::living::Ensemble::arrival_term_by_count");
    const double counted = smoluchowski_rate(capsule.diffusivity, cell_radius, capsule.effectiveness() * concentration) * window;
    return 1 / counted;
  }
  // ch51's second term: 2 k_B T / (χ² r_ATP Δμ τ), the thermodynamic uncertainty relation.
  double thermodynamic_term(double window) const {
    validate("physical_computing::living::Ensemble::thermodynamic_term");
    require_window(window, "physical_computing::living::Ensemble::thermodynamic_term");
    const double boltzmann = 1.380649e-23;
    return 2 * boltzmann * temperature / (sensitivity * sensitivity * atp_rate * atp_free_energy * window);
  }
  // ch51's third term: (1 + B)/(χ² γ_p τ y_ss).
  double reporter_term(double window) const {
    validate("physical_computing::living::Ensemble::reporter_term");
    require_window(window, "physical_computing::living::Ensemble::reporter_term");
    return (1 + burst) / (sensitivity * sensitivity * capsule.maturation * window * steady_reporter);
  }
  // ch51 eq. lod_bound: the least relative variance of an estimate of c₀ over the window.
  double relative_variance(double concentration, double window) const {
    return confidence * confidence / cells() *
           (arrival_term(concentration, window) + thermodynamic_term(window) + reporter_term(window));
  }
  double relative_error(double concentration, double window) const { return std::sqrt(relative_variance(concentration, window)); }
  // The concentration the ensemble can just resolve: where the relative error reaches one. Since every term is
  // either independent of c₀ or falls as 1/c₀, the variance is a + b/c₀ and the limit is in closed form.
  double detection_limit(double window) const {
    validate("physical_computing::living::Ensemble::detection_limit");
    require_window(window, "physical_computing::living::Ensemble::detection_limit");
    const double scale = confidence * confidence / cells();
    const double flat = scale * (thermodynamic_term(window) + reporter_term(window));
    const double over_c = scale * arrival_term(1.0, window);  // the arrival term at unit concentration
    if (!(flat < 1)) return INFINITY;                         // the flat terms alone exceed the signal
    return over_c / (1 - flat);
  }
  // The molecules a perfect absorber of the cell's size counts in the window at this concentration (in
  // molecules per cubic metre). Below one the bound above is an extrapolation of a Gaussian variance past the
  // last molecule, and says nothing.
  double arrivals_per_cell(double concentration, double window) const {
    validate("physical_computing::living::Ensemble::arrivals_per_cell");
    return smoluchowski_rate(capsule.diffusivity, cell_radius, capsule.effectiveness() * concentration) * window;
  }
  // The concentration at which one molecule reaches a cell in the window: the floor the bound does not carry.
  double one_molecule_floor(double window) const {
    validate("physical_computing::living::Ensemble::one_molecule_floor");
    if (!(window > 0)) throw std::invalid_argument("physical_computing::living::Ensemble::one_molecule_floor: a positive window");
    return 1 / (4 * std::numbers::pi_v<double> * capsule.diffusivity * cell_radius * capsule.effectiveness() * window);
  }
  // The ATP a cell must spend for the thermodynamic term alone to allow a declared relative error.
  double atp_rate_for(double relative, double window) const {
    validate("physical_computing::living::Ensemble::atp_rate_for");
    require_window(window, "physical_computing::living::Ensemble::atp_rate_for");
    if (!(relative > 0)) throw std::invalid_argument("physical_computing::living::Ensemble::atp_rate_for: a positive relative error");
    const double boltzmann = 1.380649e-23;
    const double allowed = relative * relative * cells() / (confidence * confidence);
    return 2 * boltzmann * temperature / (sensitivity * sensitivity * atp_free_energy * window * allowed);
  }
};

// ---- the wall-plug account of a deployed array ----------------------------------------------------------------------------------

// What the wall pays for a sensing array over one observation window: the cells' metabolism, and the read-out
// chain that cannot be left out of it. Both are declared; the account says which boundaries have no term.
struct SensingArray {
  AtpLedger atp;
  double cells = 1e7;            // the array's cells
  double read_power = 1e-3;      // W, the read-out chain while it runs (optics, amplifier, converter, radio)
  double duty = 1.0;             // the share of the window it runs for
  double window = 600;           // s, one observation
  double pue = 1.0;              // a field node draws no facility overhead

  double core_power() const { return cells * atp.maintenance_power; }
  double support_power() const { return read_power * duty; }
  computer::WallPlugAccount account() const {
    if (!(cells >= 1) || !(read_power >= 0) || !(duty >= 0 && duty <= 1) || !(window > 0)) throw std::invalid_argument("physical_computing::living::SensingArray::account: at least one cell, a non-negative read-out, a duty in [0, 1] and a positive window");
    computer::WallPlugAccount a(pue, 1.0);
    a.add({"the cells' maintenance metabolism", computer::Boundary::core, core_power() * window, computer::Basis::declared,
           "ch50's ATP ledger: 2 × 10⁷ hydrolyses a second at 50 kJ/mol"});
    a.add({"the read-out chain", computer::Boundary::conversion, support_power() * window, computer::Basis::declared,
           "a declared field node: the caller's figure, not a measurement"});
    return a;
  }
  double wall_energy() const { return account().total(); }
  double wall_power() const { return wall_energy() / window; }
  // The ratio a declared digital baseline would have to show for a claimed advantage to hold.
  double advantage_against(double baseline_power) const {
    if (!(baseline_power > 0)) throw std::invalid_argument("physical_computing::living::SensingArray::advantage_against: a positive baseline power");
    return baseline_power / wall_power();
  }
  // The read-out power a claimed advantage leaves, given a declared baseline: negative where the claim cannot
  // be met however frugal the read-out, since the cells' own metabolism already exceeds the allowance.
  double allowed_read_power(double baseline_power, double claimed_ratio) const {
    if (!(claimed_ratio > 0)) throw std::invalid_argument("physical_computing::living::SensingArray::allowed_read_power: a positive ratio");
    return baseline_power / (claimed_ratio * pue) - core_power();
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "living", d.substrate = "engineered cells in a permselective hydrogel capsule";
    d.accepts = {tasks::Kind::filter, tasks::Kind::phenomenon};
    d.inputs = {{"the analyte's concentration outside the capsule", "mol m⁻³"},
                {"the observation window", "s"}};
    d.outputs = {{"an estimate of the concentration", "mol m⁻³"},
                 {"its least relative error", "dimensionless"},
                 {"the time to nine tenths of the response", "s"}};
    d.materials.materials = {{"a cross-linked hydrogel", "the capsule and its containment"},
                             {"engineered cells", "the receptor and the reporter"},
                             {"an optical or electrochemical read-out", "what the wall plug pays for"}};
    d.materials.hazards = {"engineered organism in the field: containment, BSL-1 to 2, and a release is irreversible",
                           "the capsule is the containment: its failure is the hazard"};
    d.materials.reuse = computer::Reuse::degrades_with_use;
    d.model = "ch51's capsule with its Thiele factor and the joint Berg–Purcell, thermodynamic and reporter bound";
    d.limits = {"one analyte and a step exposure", "a baseline far below K_d, so the response is linear",
                "first-order consumption and a uniform cell density", "a bound, not a prediction",
                "the wall-plug account counts only declared boundaries and reports the rest missing"};
    return d;
  }
};

}  // namespace physical_computing::living
