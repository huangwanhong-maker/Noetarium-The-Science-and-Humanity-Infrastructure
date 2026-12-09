// Bioelectric memory: a sheet of non-neural cells that holds a pattern in its membrane voltages.
//
// Substrate: somatic cells expressing an inward-rectifying potassium channel against a depolarising leak, so
// that each cell's voltage is bistable, coupled to its neighbours by gap junctions. A pattern of hyperpolarised
// and depolarised domains is the memory; what the lattice computes is whether that pattern stands still.
// The write is a transient change of a cell's conductances or of the extracellular potassium; the read is the
// voltage itself, by a dye or an electrode.
//
// Model and source: the monograph's ch49. The resting voltage is Goldman–Hodgkin–Katz
// (theorem thm:ch49_ghk_exact, with the Mullins–Noda shift of an electrogenic pump); the single cell is the
// Kir/leak membrane whose dimensionless nullcline (z − z_K)/(1 + e^z) = ρ(z_L − z) has a saddle-node cusp
// (theorem thm:ch49_kir_bistability); the sheet is the cubic cable (definition def:ch49_cable_network), a
// gradient flow of the energy H = Σ U(V_i) + ½ Σ g̃(V_i − V_j)², whose continuum wall is an exact tanh kink
// travelling at the Maxwell speed (lemma lem:ch49_maxwell_velocity) and whose discrete wall may be pinned
// (theorem thm:ch49_discrete_pinning). The literature behind them: Goldman 1943 and Hodgkin and Katz 1949 for
// the current law, Mullins and Noda 1963 for the pump shift, FitzHugh 1961 and Nagumo et al. 1962 for the cubic
// reduction, Keener 1987 (SIAM Journal on Applied Mathematics) for propagation failure on a lattice, and
// Levin 2014 and 2021 for the bioelectric reading of it.
//
// State: V_i, the membrane voltage of each cell, in millivolts; or the dimensionless u_i = (V_i − V_hyp)/ΔV₀.
// Parameters: the three roots V_hyp < V_th < V_dep (mV), the cubic conductance scale g̃_eff (mV⁻² per unit
// time), the gap-junction rate g̃_gj (per unit time), and the two dimensionless numbers they make,
// α = (V_th − V_hyp)/ΔV₀ and ε = g̃_gj/Γ with Γ = g̃_eff ΔV₀². EC8's declared ring is N = 20 cells,
// (V_hyp, V_th, V_dep) = (−65, −38, −15) mV, g̃_eff = 1.2 × 10⁻⁴, g̃_gj = 0.08, stepped at dt = 0.05 for 800
// steps (validate_eccc_master.py, run_ec8_cellular_bioelectric), which is α = 0.54, Γ = 0.3, ε = 4/15.
//
// Noise and non-idealities: none. The lattice is deterministic and uniform; what breaks a pattern here is the
// asymmetry of the two wells, not noise. A cell-to-cell spread of thresholds would pin a wall more strongly
// than uniformity does, so the uniform lattice is the pessimistic case for retention.
//
// Integrator and error: the explicit Euler map of EC8's own loop, kept so that its error can be measured, and
// a fourth-order Runge–Kutta step (physis::dynamics::integrate) for everything else. The gradient flow has no
// oscillation to resolve, so the error is controlled by the step against the fastest relaxation Γ/4.
//
// Limits: the cubic reduction keeps the three roots and the local conductances of the real Kir/leak current and
// nothing else, so it is not quantitative away from them; the gap junction is a constant conductance, with
// transjunctional gating only as the residual coupling of the locking condition; one dimension; no calcium, no
// pH, no gene expression downstream, so the memory is electrical alone. Checks: tests/check_bioelectric.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <physis/dynamics/flows.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::living {

// ---- the resting voltage of a membrane ------------------------------------------------------------------------------------------

// A constant-field membrane with potassium, sodium and chloride: ch49's GHK membrane. Concentrations in any one
// unit (only their ratios are used), permeabilities in any one unit, voltages in millivolts.
struct GhkMembrane {
  double temperature = 310;      // K, a mammalian cell
  double permeability_k = 1.0, permeability_na = 0.04, permeability_cl = 0.45;  // Hodgkin and Katz's resting ratios
  double inside_k = 140, outside_k = 5;
  double inside_na = 12, outside_na = 145;
  double inside_cl = 10, outside_cl = 110;

  double thermal_voltage() const {  // RT/F in millivolts
    const double gas = 8.31446261815324, faraday = 96485.33212331001;
    return 1e3 * gas * temperature / faraday;
  }
  // The Nernst potential of each species (mV).
  double nernst_k() const { return thermal_voltage() * std::log(outside_k / inside_k); }
  double nernst_na() const { return thermal_voltage() * std::log(outside_na / inside_na); }
  double nernst_cl() const { return -thermal_voltage() * std::log(outside_cl / inside_cl); }

  // One species' GHK current density, up to the common factor F²/(RT); valence ±1 only. Near V = 0 the formula
  // is 0/0, so the series P z [(c_in − c_out) − x(c_in + c_out)/2 + x²(c_in − c_out)/12] is used instead, whose
  // next term is O(x³) and so below rounding over the window it is used in.
  double current(double permeability, double valence, double inside, double outside, double voltage) const {
    const double vt = thermal_voltage(), x = -valence * voltage / vt;
    if (std::fabs(x) < 1e-3)
      return permeability * valence *
             ((inside - outside) - x * (inside + outside) / 2 + x * x * (inside - outside) / 12);
    const double scale = permeability * valence * valence * voltage / vt;
    return scale * (inside - outside * std::exp(x)) / (1 - std::exp(x));
  }
  double total_current(double voltage) const {
    return current(permeability_k, 1, inside_k, outside_k, voltage) +
           current(permeability_na, 1, inside_na, outside_na, voltage) +
           current(permeability_cl, -1, inside_cl, outside_cl, voltage);
  }
  // ch49 eq. ghk_voltage: the closed-form resting potential.
  double resting() const {
    const double numerator = permeability_k * outside_k + permeability_na * outside_na + permeability_cl * inside_cl;
    const double denominator = permeability_k * inside_k + permeability_na * inside_na + permeability_cl * outside_cl;
    if (!(numerator > 0 && denominator > 0)) throw std::invalid_argument("physical_computing::living::GhkMembrane::resting: positive permeabilities and concentrations");
    return thermal_voltage() * std::log(numerator / denominator);
  }
  // The same voltage found instead by driving the total current to zero, by bisection.
  double resting_by_balance(double low = -200, double high = 100) const {
    if (!(total_current(low) * total_current(high) < 0)) throw std::invalid_argument("physical_computing::living::GhkMembrane::resting_by_balance: the bracket does not straddle the root");
    for (int i = 0; i < 200; i++) {
      const double middle = 0.5 * (low + high);
      (total_current(low) * total_current(middle) <= 0 ? high : low) = middle;
    }
    return 0.5 * (low + high);
  }
  // ch49 eq. ghk_sens: ∂V_rest/∂ln P_k, in millivolts.
  double sensitivity_to_k() const {
    const double vt = thermal_voltage();
    const double numerator = permeability_k * outside_k + permeability_na * outside_na + permeability_cl * inside_cl;
    const double denominator = permeability_k * inside_k + permeability_na * inside_na + permeability_cl * outside_cl;
    return vt * (permeability_k * outside_k / numerator - permeability_k * inside_k / denominator);
  }
  // ch49 eq. mullins_noda: the pump's shift, with the 3:2 stoichiometry as the coupling ratio r.
  double mullins_noda(double ratio = 1.5) const {
    if (!(ratio > 0)) throw std::invalid_argument("physical_computing::living::GhkMembrane::mullins_noda: a positive coupling ratio");
    const double numerator = ratio * permeability_k * outside_k + permeability_na * outside_na;
    const double denominator = ratio * permeability_k * inside_k + permeability_na * inside_na;
    return thermal_voltage() * std::log(numerator / denominator);
  }
};

// ---- the bistable single cell ---------------------------------------------------------------------------------------------------

// ch49's dimensionless Kir/leak membrane: the normalised Kir current Ĩ(z) = (z − z_K)/(1 + e^z) against the
// load line ρ(z_L − z). z = (V − V_½)/k_B^ch, z_K the potassium reversal, z_L the leak reversal, ρ the ratio of
// the leak to the maximal Kir conductance.
struct KirLeak {
  double reversal_k = -5.0;    // z_K < 0
  double reversal_leak = 6.0;  // z_L
  double ratio = 0.05;         // ρ = g_leak / g_Kir

  double kir(double z) const { return (z - reversal_k) / (1 + std::exp(z)); }
  double load(double z) const { return ratio * (reversal_leak - z); }
  double balance(double z) const { return kir(z) - load(z); }  // zero at an equilibrium
  // Ĩ'(z) = [1 + (1 + z_K − z)e^z] / (1 + e^z)².
  double kir_slope(double z) const {
    const double e = std::exp(z);
    return (1 + (1 + reversal_k - z) * e) / ((1 + e) * (1 + e));
  }
  // The unique peak of the Kir current: z_peak − z_K = 1 + e^{−z_peak}.
  double peak() const {
    double low = reversal_k, high = reversal_k + 2;
    const auto residual = [this](double z) { return z - reversal_k - 1 - std::exp(-z); };
    while (residual(high) < 0 && high < reversal_k + 200) high += 1;
    for (int i = 0; i < 200; i++) {
      const double middle = 0.5 * (low + high);
      (residual(middle) > 0 ? high : low) = middle;
    }
    return 0.5 * (low + high);
  }
  // κ_max, the steepest negative slope beyond the peak, by a scan and a golden refinement.
  double steepest_slope(double reach = 40, std::size_t samples = 4000) const {
    const double start = peak();
    double worst = 0, at = start;
    for (std::size_t i = 0; i <= samples; i++) {
      const double z = start + reach * static_cast<double>(i) / static_cast<double>(samples);
      if (kir_slope(z) < worst) worst = kir_slope(z), at = z;
    }
    double low = at - reach / static_cast<double>(samples), high = at + reach / static_cast<double>(samples);
    for (int i = 0; i < 200; i++) {
      const double a = low + (high - low) / 3, b = high - (high - low) / 3;
      (kir_slope(a) < kir_slope(b) ? high : low) = (kir_slope(a) < kir_slope(b) ? b : a);
    }
    return -std::min(worst, kir_slope(0.5 * (low + high)));
  }
  // Every equilibrium lies between z_K and z_L: below z_K the Kir current is negative and the load line
  // positive, above z_L the reverse, so no root can lie outside. The scan takes that window with a margin.
  std::vector<double> equilibria() const { return equilibria(std::min(reversal_k, reversal_leak) - 1, std::max(reversal_k, reversal_leak) + 1); }
  // The equilibria, by a sign scan of the balance over a given window.
  std::vector<double> equilibria(double low, double high, std::size_t samples = 20000) const {
    std::vector<double> roots;
    double previous = low, previous_value = balance(low);
    if (previous_value == 0) roots.push_back(low);
    for (std::size_t i = 1; i <= samples; i++) {
      const double z = low + (high - low) * static_cast<double>(i) / static_cast<double>(samples), value = balance(z);
      if (previous_value * value < 0) {
        double a = previous, b = z;
        for (int j = 0; j < 200; j++) {
          const double middle = 0.5 * (a + b);
          (balance(a) * balance(middle) <= 0 ? b : a) = middle;
        }
        roots.push_back(0.5 * (a + b));
      }
      previous = z, previous_value = value;
    }
    return roots;
  }
  bool bistable() const { return equilibria().size() == 3; }

  // The two tangency points, where Ĩ'(z) = −ρ (ch49 eq. kir_sn_root), between the peak and far beyond it.
  std::vector<double> tangencies(double reach = 40, std::size_t samples = 20000) const {
    std::vector<double> roots;
    const double start = peak();
    const auto residual = [this](double z) { return kir_slope(z) + ratio; };
    double previous = start, previous_value = residual(start);
    for (std::size_t i = 1; i <= samples; i++) {
      const double z = start + reach * static_cast<double>(i) / static_cast<double>(samples), value = residual(z);
      if (previous_value * value < 0) {
        double a = previous, b = z;
        for (int j = 0; j < 200; j++) {
          const double middle = 0.5 * (a + b);
          (residual(a) * residual(middle) <= 0 ? b : a) = middle;
        }
        roots.push_back(0.5 * (a + b));
      }
      previous = z, previous_value = value;
    }
    return roots;
  }
  // ch49 eq. kir_sn_boundaries: the leak reversal at each tangency, z_L^± = z_k + (z_k − z_K)/(ρ(1 + e^{z_k})).
  std::vector<double> cusp_boundaries() const {
    std::vector<double> edges;
    for (double z : tangencies()) edges.push_back(z + (z - reversal_k) / (ratio * (1 + std::exp(z))));
    std::sort(edges.begin(), edges.end());
    return edges;
  }
  // ch49 eq. kir_ndc_cond as printed: negative differential conductance claimed only above (1 + e⁻¹) k_B^ch.
  static double printed_ndc_threshold() { return 1 + std::exp(-1.0); }
};

// ---- the sheet, and whether its pattern stands still ----------------------------------------------------------------------------

// ch49's cubic cable on a line or a ring of cells, in millivolts, with its dimensionless reading.
struct CubicCable {
  double hyperpolarised = -65, threshold = -38, depolarised = -15;  // mV, the three roots (EC8's values)
  double cubic_scale = 1.2e-4;   // g̃_eff, mV⁻² per unit time
  double coupling = 0.08;        // g̃_gj, per unit time
  std::size_t cells = 20;
  bool ring = true;

  void validate(const char* where) const {
    if (!(hyperpolarised < threshold && threshold < depolarised)) throw std::invalid_argument(std::string(where) + ": three ordered roots");
    if (!(cubic_scale > 0) || !(coupling >= 0)) throw std::invalid_argument(std::string(where) + ": a positive cubic scale and a non-negative coupling");
    if (cells < 4) throw std::invalid_argument(std::string(where) + ": at least four cells");
  }
  double contrast() const { return depolarised - hyperpolarised; }                    // ΔV₀
  double alpha() const { return (threshold - hyperpolarised) / contrast(); }          // α
  double gamma() const { return cubic_scale * contrast() * contrast(); }              // Γ
  double epsilon() const { return coupling / gamma(); }                               // ε
  double relaxation() const { return gamma(); }                                       // the scale of the fastest rate

  // The single cell's ionic rate, mV per unit time.
  double ion_rate(double voltage) const {
    return -cubic_scale * (voltage - hyperpolarised) * (voltage - threshold) * (voltage - depolarised);
  }
  // U(V) = ∫_{V_th}^{V} g̃_eff (v − hyp)(v − th)(v − dep) dv, the double well of one cell.
  double well(double voltage) const {
    const auto primitive = [this](double v) {
      const double a = hyperpolarised, b = threshold, c = depolarised;
      // ∫ (v−a)(v−b)(v−c) dv = v⁴/4 − (a+b+c)v³/3 + (ab+ac+bc)v²/2 − abc v
      return cubic_scale * (std::pow(v, 4) / 4 - (a + b + c) * std::pow(v, 3) / 3 + (a * b + a * c + b * c) * v * v / 2 - a * b * c * v);
    };
    return primitive(voltage) - primitive(threshold);
  }
  // H_bio: the energy the flow descends.
  double energy(const std::vector<double>& voltages) const {
    validate("physical_computing::living::CubicCable::energy");
    if (voltages.size() != cells) throw std::invalid_argument("physical_computing::living::CubicCable::energy: one voltage per cell");
    double total = 0;
    for (double v : voltages) total += well(v);
    for (std::size_t i = 0; i + 1 < cells; i++) total += 0.5 * coupling * std::pow(voltages[i] - voltages[i + 1], 2);
    if (ring) total += 0.5 * coupling * std::pow(voltages[cells - 1] - voltages[0], 2);
    return total;
  }
  // The field: V̇ = −∂H/∂V.
  void operator()(double, const physis::dynamics::State& v, physis::dynamics::State& dv) const {
    for (std::size_t i = 0; i < cells; i++) {
      double neighbours = 0;
      if (i + 1 < cells) neighbours += v[i + 1] - v[i];
      else if (ring) neighbours += v[0] - v[i];
      if (i > 0) neighbours += v[i - 1] - v[i];
      else if (ring) neighbours += v[cells - 1] - v[i];
      dv[i] = ion_rate(v[i]) + coupling * neighbours;
    }
  }
  // A step pattern: the first `width` cells depolarised, the rest hyperpolarised.
  std::vector<double> step_pattern(std::size_t width) const {
    validate("physical_computing::living::CubicCable::step_pattern");
    if (width > cells) throw std::invalid_argument("physical_computing::living::CubicCable::step_pattern: a width within the sheet");
    std::vector<double> v(cells, hyperpolarised);
    for (std::size_t i = 0; i < width; i++) v[i] = depolarised;
    return v;
  }
  // EC8's own loop: explicit Euler at a fixed step.
  std::vector<double> euler_run(std::vector<double> v, double duration, double step) const {
    validate("physical_computing::living::CubicCable::euler_run");
    if (!(step > 0) || !(duration >= 0)) throw std::invalid_argument("physical_computing::living::CubicCable::euler_run: a positive step and duration ≥ 0");
    const long long steps = static_cast<long long>(std::llround(duration / step));
    physis::dynamics::State x(v.begin(), v.end()), dx(cells);
    for (long long s = 0; s < steps; s++) {
      (*this)(0.0, x, dx);
      for (std::size_t i = 0; i < cells; i++) x[i] += step * dx[i];
    }
    return {x.begin(), x.end()};
  }
  // The same run by fourth-order Runge–Kutta.
  std::vector<double> run(std::vector<double> v, double duration, double step = 0.05) const {
    validate("physical_computing::living::CubicCable::run");
    physis::dynamics::State x(v.begin(), v.end());
    physis::dynamics::integrate(*this, 0.0, duration, x, step);
    return {x.begin(), x.end()};
  }
  // The width of the depolarised domain, in cells: every cell above the threshold counts for the span between
  // its own two half-edges, and each boundary edge is corrected by where the threshold is crossed within it.
  double domain_width(const std::vector<double>& v) const {
    if (v.size() != cells) throw std::invalid_argument("physical_computing::living::CubicCable::domain_width: one voltage per cell");
    double width = 0;
    for (double x : v)
      if (x > threshold) width += 1;
    for (std::size_t i = 0; i < cells; i++) {
      const std::size_t j = (i + 1) % cells;
      if (!ring && i + 1 == cells) break;
      const bool above = v[i] > threshold, next_above = v[j] > threshold;
      if (above == next_above) continue;
      const double inside = above ? v[i] : v[j], outside = above ? v[j] : v[i];
      width += (inside - threshold) / (inside - outside) - 0.5;  // where the crossing falls within the edge
    }
    return width;
  }
  double contrast_of(const std::vector<double>& v) const {
    return *std::max_element(v.begin(), v.end()) - *std::min_element(v.begin(), v.end());
  }

  // ---- the continuum wall ----

  double diffusion(double spacing = 1.0) const { return coupling * spacing * spacing; }  // D_V = g̃_gj a²
  double wall_width(double spacing = 1.0) const { return 2 * std::sqrt(diffusion(spacing) / gamma()); }  // ℓ_wall
  // ch49 eq. maxwell_speed: positive when the depolarised domain expands.
  double continuum_speed(double spacing = 1.0) const {
    return std::sqrt(2 * diffusion(spacing) * gamma()) * (0.5 - alpha());
  }
  // The exact kink profile through ζ, in millivolts.
  double kink(double zeta, double spacing = 1.0) const {
    return 0.5 * (depolarised + hyperpolarised) - 0.5 * contrast() * std::tanh(zeta / (std::sqrt(2.0) * wall_width(spacing)));
  }

  // ---- the discrete wall ----

  static double cubic(double u, double alpha_value) { return -u * (u - alpha_value) * (u - 1); }
  // The two extrema of the cubic, u_±* = (1 + α ± √(1 − α + α²))/3.
  static double extremum_low(double alpha_value) { return (1 + alpha_value - std::sqrt(1 - alpha_value + alpha_value * alpha_value)) / 3; }
  static double extremum_high(double alpha_value) { return (1 + alpha_value + std::sqrt(1 - alpha_value + alpha_value * alpha_value)) / 3; }

  // ch49 eq. pinning_bound with each extremum taken on the interval it lies in: the trough on [0, α] and the
  // peak on [α, 1]. This is the reading the bound's own u_±* require, and the one that is not empty.
  static double pinning_bound(double alpha_value) {
    const double low = extremum_low(alpha_value), high = extremum_high(alpha_value);
    const double trough = std::fabs(cubic(low, alpha_value)), peak = cubic(high, alpha_value);
    return std::min(trough / (1 - low), peak / high);
  }
  // The same bound with the intervals as the chapter prints them: the maximum of the cubic over [0, α] and its
  // minimum over [α, 1]. Both are zero for every α, so the printed condition ε < ε_pin admits no coupling.
  static double printed_pinning_bound(double alpha_value, std::size_t samples = 20000) {
    double peak = -INFINITY, trough = INFINITY;
    for (std::size_t i = 0; i <= samples; i++) {
      const double s = static_cast<double>(i) / static_cast<double>(samples);
      peak = std::max(peak, cubic(alpha_value * s, alpha_value));
      trough = std::min(trough, cubic(alpha_value + (1 - alpha_value) * s, alpha_value));
    }
    return std::min(std::fabs(trough) / (1 - extremum_low(alpha_value)), peak / extremum_high(alpha_value));
  }
  bool pinning_assured() const { return epsilon() < pinning_bound(alpha()); }
  // ch49 eq. metastable_horizon: the time a domain of `width` cells lasts once the wall creeps, with both of
  // its walls moving, in the same units as the rates.
  double retention_horizon(double width, double spacing = 1.0) const {
    const double speed = std::fabs(continuum_speed(spacing));
    if (!(speed > 0)) return INFINITY;
    return std::max(0.0, width - 2 * wall_width(spacing) / spacing) * spacing / (2 * speed);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "living", d.substrate = "a gap-junction-coupled sheet of bistable non-neural cells";
    d.accepts = {tasks::Kind::phenomenon, tasks::Kind::function};
    d.inputs = {{"a pattern of hyperpolarised and depolarised domains", "mV per cell"},
                {"the gap-junction conductance", "per unit time"}};
    d.outputs = {{"the pattern after a run", "mV per cell"},
                 {"the contrast between the domains", "mV"},
                 {"the time the pattern lasts", "in units of the relaxation time"}};
    d.materials.materials = {{"a Kir channel and an opposing leak", "the bistability of one cell"},
                             {"connexin or innexin plaques", "the coupling between cells"},
                             {"a voltage-sensitive dye or an electrode array", "the read"}};
    d.materials.hazards = {"engineered organism where the channels are transfected: containment, Tier I"};
    d.materials.reuse = computer::Reuse::reusable;
    d.model = "ch49's cubic cable, a gradient flow with an exact tanh kink and a Peierls–Nabarro pinning bound";
    d.limits = {"the cubic reduction keeps only the roots and the local conductances",
                "a constant gap-junction conductance", "one dimension", "no calcium, pH or gene expression",
                "deterministic: a spread of thresholds would pin a wall more strongly"};
    return d;
  }
};

}  // namespace physical_computing::living
