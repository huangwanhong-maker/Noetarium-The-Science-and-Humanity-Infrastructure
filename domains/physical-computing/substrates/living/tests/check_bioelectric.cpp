// Checks of bioelectric memory (bioelectric.hpp).
//
// - The GHK current of each species vanishes at its own Nernst potential and is continuous across V = 0, and
//   the closed-form resting voltage is the root of the total current, found independently by bisection.
// - The sensitivity ∂V_rest/∂ln P_K is the printed expression, held to a numerical derivative, and the
//   Mullins–Noda pump shift is below the passive rest, as ch49's inequality says.
// - The Kir current's peak satisfies z_peak − z_K = 1 + e^{−z_peak}, and negative differential conductance
//   follows it for every z_K, including z_K = −0.2, where ch49's printed condition V_½ − E_K > (1 + e⁻¹)k
//   says there is none: the printed condition is not necessary. What |z_K| does set is κ_max, and bistability
//   needs ρ < κ_max, which at z_K = −0.2 and ρ = 0.05 holds — a bistable membrane the printed condition forbids.
// - The saddle-node boundaries z_L^±(ρ) bracket exactly the leak reversals with three equilibria, counted by a
//   scan of the nullcline.
// - The cubic cable is a gradient flow: its field is minus the numerical gradient of H, and H falls along every
//   run. The continuum kink solves the travelling-wave equation at the Maxwell speed, which vanishes exactly
//   when the threshold is centred.
// - ch49's pinning bound as printed takes the cubic's maximum over [0, α] and its minimum over [α, 1], and both
//   are zero for every α, so the sufficient condition admits no coupling at all. With each extremum taken on
//   the interval it lies in — the reading the bound's own u_±* require — it is positive, and 0.0519 at α = 0.54.
// - EC8's ring (α = 0.54, Γ = 0.3, ε = 4/15) is above that bound and above the depinning threshold measured
//   here (between 0.10 and 0.11): its pattern creeps at the continuum speed, is gone by 400 time units, and
//   leaves every cell at the hyperpolarised root. The suite stops at 40, where 0.6 of a cell has been lost.
//
// Nothing is held to this simulator's own earlier output.
#include <physical_computing/living/bioelectric.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace living = physical_computing::living;

int main() {
  calx::verification::Suite s;

  // ---- the resting voltage ----
  {
    const living::GhkMembrane m;
    const double gas = 8.31446261815324, faraday = 96485.33212331001;
    s.check("RT/F in millivolts", std::fabs(m.thermal_voltage() - 1e3 * gas * m.temperature / faraday), 1e-12, "mV");
    s.check("the potassium current vanishes at E_K",
            std::fabs(m.current(m.permeability_k, 1, m.inside_k, m.outside_k, m.nernst_k())), 1e-12);
    s.check("the sodium current vanishes at E_Na",
            std::fabs(m.current(m.permeability_na, 1, m.inside_na, m.outside_na, m.nernst_na())), 1e-12);
    s.check("the chloride current vanishes at E_Cl",
            std::fabs(m.current(m.permeability_cl, -1, m.inside_cl, m.outside_cl, m.nernst_cl())), 1e-12);
    const double at_zero = m.current(m.permeability_k, 1, m.inside_k, m.outside_k, 0.0);
    const double limit = m.permeability_k * (m.inside_k - m.outside_k);
    s.check("and at V = 0 it takes its removable-singularity limit", std::fabs(at_zero - limit), 1e-9);
    // Continuity through the removable singularity: the symmetric second difference kills the current's own
    // slope there, which is P(c_in + c_out)/(2 V_T) per millivolt and is itself checked.
    double worst_jump = 0;
    for (double delta : {1e-2, 1e-1, 1.0}) {
      const double up = m.current(m.permeability_k, 1, m.inside_k, m.outside_k, delta);
      const double down = m.current(m.permeability_k, 1, m.inside_k, m.outside_k, -delta);
      const double curvature = m.permeability_k * (m.inside_k - m.outside_k) / (6 * m.thermal_voltage() * m.thermal_voltage());
      worst_jump = std::max(worst_jump, std::fabs((up + down - 2 * limit) / (delta * delta) - curvature));
    }
    s.check("the current is smooth through zero, its curvature P(c_in − c_out)/(6 (RT/F)²)", worst_jump, 1e-3, "per mV²");
    const double slope = (m.current(m.permeability_k, 1, m.inside_k, m.outside_k, 1e-3) -
                          m.current(m.permeability_k, 1, m.inside_k, m.outside_k, -1e-3)) / 2e-3;
    s.check("and its slope there is P(c_in + c_out)/(2 RT/F)",
            std::fabs(slope - m.permeability_k * (m.inside_k + m.outside_k) / (2 * m.thermal_voltage())), 1e-6, "per mV");
    s.check("the closed-form rest is the root of the total current", std::fabs(m.resting() - m.resting_by_balance()), 1e-9, "mV");
    s.check("the total current vanishes there", std::fabs(m.total_current(m.resting())), 1e-9);
    s.require("the rest lies between the extreme Nernst potentials", m.resting() > m.nernst_k() && m.resting() < m.nernst_na());
    // The printed sensitivity against a numerical derivative in ln P_K.
    const double h = 1e-6;
    living::GhkMembrane up = m, down = m;
    up.permeability_k = m.permeability_k * std::exp(h);
    down.permeability_k = m.permeability_k * std::exp(-h);
    s.check("∂V_rest/∂ln P_K is ch49's expression",
            std::fabs((up.resting() - down.resting()) / (2 * h) - m.sensitivity_to_k()), 1e-6, "mV");
    s.require("more potassium permeability hyperpolarises and more sodium permeability depolarises",
              up.resting() < m.resting() && [&] { living::GhkMembrane n = m; n.permeability_na *= 2; return n.resting() > m.resting(); }());
    living::GhkMembrane without_chloride = m;
    without_chloride.permeability_cl = 0;
    s.require("the Mullins–Noda rest is below the passive rest, and equals it at r = 1",
              m.mullins_noda(1.5) < without_chloride.resting() &&
                  std::fabs(m.mullins_noda(1.0) - without_chloride.resting()) < 1e-9);
  }

  // ---- the bistable cell ----
  {
    double worst_peak = 0, worst_slope = 0;
    bool negative_beyond = true, rises_with_separation = true;
    double previous_kappa = 0;
    for (double reversal : {-0.2, -0.5, -1.0, -1.3679, -2.0, -5.0}) {
      const living::KirLeak k{reversal, 6.0, 0.05};
      const double peak = k.peak();
      worst_peak = std::max(worst_peak, std::fabs(peak - reversal - 1 - std::exp(-peak)));
      worst_slope = std::max(worst_slope, std::fabs(k.kir_slope(peak)));
      if (!(k.kir_slope(peak + 0.5) < 0)) negative_beyond = false;
      if (!(k.steepest_slope() > previous_kappa)) rises_with_separation = false;
      previous_kappa = k.steepest_slope();
    }
    s.check("the Kir peak solves z_peak − z_K = 1 + e^{−z_peak}", worst_peak, 1e-12);
    s.check("and the slope vanishes there", worst_slope, 1e-12);
    s.require("beyond the peak the conductance is negative for every separation, the smallest tried included", negative_beyond);
    s.require("κ_max rises with the separation", rises_with_separation);
    // ch49's printed condition is not necessary: at a separation a seventh of its threshold the membrane is bistable.
    const living::KirLeak shallow{-0.2, 6.6, 0.05};
    s.require("a separation below ch49's printed threshold still gives negative conductance",
              0.2 < living::KirLeak::printed_ndc_threshold() && shallow.steepest_slope() > 0);
    s.require("and with ρ < κ_max a bistable membrane the printed condition forbids",
              shallow.ratio < shallow.steepest_slope() && shallow.bistable());
    // The tangencies and the cusp.
    bool two_tangencies = true, none_above = true, cusp_brackets = true;
    for (double reversal : {-0.2, -1.0, -5.0}) {
      const living::KirLeak k{reversal, 0.0, 0.05};
      const auto tangencies = k.tangencies();
      if (tangencies.size() != 2) two_tangencies = false;
      living::KirLeak steep = k;
      steep.ratio = 2 * k.steepest_slope();
      if (!steep.tangencies().empty()) none_above = false;
      const auto edges = k.cusp_boundaries();
      if (edges.size() != 2) { cusp_brackets = false; continue; }
      for (double share : {-0.2, 0.1, 0.5, 0.9, 1.2}) {
        living::KirLeak at = k;
        at.reversal_leak = edges[0] + share * (edges[1] - edges[0]);
        const std::size_t roots = at.equilibria().size();
        if (share > 0 && share < 1 ? roots != 3 : roots != 1) cusp_brackets = false;
      }
    }
    s.require("there are two tangencies below κ_max and none above it", two_tangencies && none_above);
    s.require("the closed-form cusp boundaries bracket exactly the leak reversals with three equilibria", cusp_brackets);
    const living::KirLeak k{-5.0, 6.0, 0.05};
    const auto tangencies = k.tangencies();
    double worst_tangency = 0;
    for (double z : tangencies) worst_tangency = std::max(worst_tangency, std::fabs(k.kir_slope(z) + k.ratio));
    s.check("at a tangency the load line's slope matches the curve's", worst_tangency, 1e-12);
  }

  // ---- the sheet as a gradient flow ----
  {
    const living::CubicCable cable;
    s.check("EC8's ring has α = 0.54", std::fabs(cable.alpha() - 0.54), 1e-15);
    s.check("Γ = 0.3", std::fabs(cable.gamma() - 0.3), 1e-15);
    s.check("and ε = 4/15", std::fabs(cable.epsilon() - 4.0 / 15), 1e-15);
    double worst_rest = 0;
    for (double v : {cable.hyperpolarised, cable.threshold, cable.depolarised})
      worst_rest = std::max(worst_rest, std::fabs(cable.ion_rate(v)));
    s.check("the three roots are at rest in one cell", worst_rest, 1e-18, "mV per unit time");
    const double h = 1e-4;
    s.require("the outer roots are stable and the middle one is not",
              cable.ion_rate(cable.hyperpolarised + h) < 0 && cable.ion_rate(cable.depolarised - h) > 0 &&
                  cable.ion_rate(cable.threshold + h) > 0);
    // The field is minus the gradient of H.
    std::vector<double> state = cable.step_pattern(7);
    for (std::size_t i = 0; i < state.size(); i++) state[i] += 0.3 * static_cast<double>(i % 5) - 0.6;  // break the symmetry
    physis::dynamics::State x(state.begin(), state.end()), dx(state.size());
    cable(0.0, x, dx);
    double worst_gradient = 0;
    for (std::size_t i = 0; i < state.size(); i++) {
      std::vector<double> up = state, down = state;
      up[i] += h, down[i] -= h;
      worst_gradient = std::max(worst_gradient, std::fabs(dx[i] + (cable.energy(up) - cable.energy(down)) / (2 * h)));
    }
    s.check("the field is minus the gradient of H", worst_gradient, 1e-6, "mV per unit time");
    double previous = cable.energy(state);
    bool falls = true;
    std::vector<double> running = state;
    for (int step = 0; step < 40; step++) {
      running = cable.run(running, 5.0, 0.05);
      const double now = cable.energy(running);
      if (!(now <= previous + 1e-9)) falls = false;
      previous = now;
    }
    s.require("H falls along every run", falls);
    const std::vector<double> settled = cable.run(state, 2000.0, 0.25);
    s.require("and stops falling once the sheet is uniform",
              std::fabs(cable.energy(cable.run(settled, 1000.0, 0.25)) - cable.energy(settled)) < 1e-9 &&
                  cable.contrast_of(settled) < 1e-6);
  }

  // ---- the continuum wall ----
  {
    const living::CubicCable cable;
    const double diffusion = cable.diffusion(), speed = cable.continuum_speed();
    double worst_wave = 0;
    for (double zeta : {-3.0, -1.0, -0.2, 0.0, 0.5, 2.0, 4.0}) {
      const double h = 1e-4;
      const double centre = cable.kink(zeta), up = cable.kink(zeta + h), down = cable.kink(zeta - h);
      const double first = (up - down) / (2 * h), second = (up - 2 * centre + down) / (h * h);
      worst_wave = std::max(worst_wave, std::fabs(-speed * first - (diffusion * second + cable.ion_rate(centre))));
    }
    s.check("the tanh kink solves the travelling-wave equation at the Maxwell speed", worst_wave, 1e-6, "mV per unit time");
    s.require("the kink runs from the depolarised root to the hyperpolarised one",
              std::fabs(cable.kink(-200) - cable.depolarised) < 1e-9 && std::fabs(cable.kink(200) - cable.hyperpolarised) < 1e-9);
    s.check("its slope at the centre is −ΔV₀/(2√2 ℓ_wall)",
            std::fabs((cable.kink(1e-5) - cable.kink(-1e-5)) / 2e-5 + cable.contrast() / (2 * std::sqrt(2.0) * cable.wall_width())), 1e-6, "mV per cell");
    living::CubicCable centred = cable;
    centred.threshold = 0.5 * (cable.hyperpolarised + cable.depolarised);
    s.check("the speed vanishes exactly when the threshold is centred", std::fabs(centred.continuum_speed()), 1e-18, "cells per unit time");
    living::CubicCable low = cable;
    low.threshold = -50;
    s.require("a threshold below the midpoint expands the depolarised domain, above it the hyperpolarised one",
              low.continuum_speed() > 0 && cable.continuum_speed() < 0);
  }

  // ---- the discrete wall: pinning, creep and what EC8 saw ----
  {
    const living::CubicCable cable;
    // The printed reading of the bound is empty for every α.
    double worst_printed = 0, least_swapped = INFINITY;
    for (double alpha : {0.2, 0.35, 0.5, 0.54, 0.7, 0.85}) {
      worst_printed = std::max(worst_printed, living::CubicCable::printed_pinning_bound(alpha));
      least_swapped = std::min(least_swapped, living::CubicCable::pinning_bound(alpha));
    }
    s.check("ch49's pinning bound as printed is zero for every α", worst_printed, 1e-8);
    s.require("with each extremum on its own interval the bound is positive", least_swapped > 0);
    s.check("and at EC8's α = 0.54 it is 0.0519", std::fabs(living::CubicCable::pinning_bound(0.54) - 0.051856), 1e-6);
    s.require("a centred well is pinned up to the largest coupling, an asymmetric one less",
              living::CubicCable::pinning_bound(0.5) > living::CubicCable::pinning_bound(0.54) &&
                  living::CubicCable::pinning_bound(0.54) > living::CubicCable::pinning_bound(0.7));
    s.require("EC8's coupling is five times that bound, so nothing assures its pattern", !cable.pinning_assured() &&
                                                                                            cable.epsilon() > 5 * living::CubicCable::pinning_bound(cable.alpha()));

    // EC8's own run: 800 steps of 0.05, as the suite makes it.
    const std::vector<double> start = cable.step_pattern(10);
    const std::vector<double> after = cable.euler_run(start, 40.0, 0.05);
    s.require("after EC8's 800 steps the contrast is still about 49.7 mV and 0.6 of a cell has gone",
              std::fabs(cable.contrast_of(after) - 49.70) < 0.05 &&
                  cable.domain_width(start) - cable.domain_width(after) > 0.5 &&
                  cable.domain_width(start) - cable.domain_width(after) < 0.7);
    s.check("the suite's Euler map agrees with Runge–Kutta over that run",
            std::fabs(cable.domain_width(after) - cable.domain_width(cable.run(start, 40.0, 0.05))), 1e-3, "cells");

    // The creep, measured between two times, against the continuum speed.
    const double early = cable.domain_width(cable.run(start, 50.0, 0.05));
    const double later = cable.domain_width(cable.run(start, 150.0, 0.05));
    const double measured = (early - later) / 200.0;  // two walls, a hundred time units
    s.check("the measured creep is the continuum speed", std::fabs(measured / -cable.continuum_speed() - 1), 0.1);

    // The pattern is lost, and the well that α > 1/2 favours wins.
    double lost_at = INFINITY;
    for (double t : {300.0, 350.0, 380.0, 400.0, 450.0})
      if (std::isinf(lost_at) && cable.domain_width(cable.run(start, t, 0.05)) <= 0) lost_at = t;
    s.require("the depolarised domain is gone by 400 time units and not by 350", lost_at == 400.0);
    const std::vector<double> end = cable.run(start, 1200.0, 0.25);
    s.require("and every cell ends at the hyperpolarised root",
              cable.contrast_of(end) < 1e-6 && std::fabs(end[0] - cable.hyperpolarised) < 1e-6);
    s.require("ch49's retention horizon is within a third of the measured loss",
              cable.retention_horizon(cable.domain_width(start)) > lost_at &&
                  cable.retention_horizon(cable.domain_width(start)) < 1.33 * lost_at);

    // Where the wall really stops: between ε = 0.10 and ε = 0.11, about twice the sufficient bound.
    living::CubicCable pinned = cable, depinned = cable;
    pinned.coupling = 0.10 * cable.gamma();
    depinned.coupling = 0.11 * cable.gamma();
    const std::vector<double> held = pinned.run(pinned.step_pattern(10), 20000.0, 0.25);
    const std::vector<double> swept = depinned.run(depinned.step_pattern(10), 20000.0, 0.25);
    s.require("at ε = 0.10 the pattern stands for twenty thousand time units", pinned.domain_width(held) > 9 &&
                                                                                  std::fabs(pinned.contrast_of(held) - 50) < 0.1);
    s.require("at ε = 0.11 it is swept away", depinned.domain_width(swept) <= 0);
    s.require("so the true threshold is about twice the sufficient bound",
              0.10 / living::CubicCable::pinning_bound(cable.alpha()) > 1.8 &&
                  0.11 / living::CubicCable::pinning_bound(cable.alpha()) < 2.2);
  }

  // ---- the description ----
  {
    const auto d = living::CubicCable{}.describe();
    s.require("the description names the family, the substrate, two kinds and the material marks",
              d.family == "living" && !d.substrate.empty() && d.accepts.size() == 2 &&
                  d.materials.reuse == physical_computing::computer::Reuse::reusable &&
                  d.materials.materials.size() == 3 && d.limits.size() >= 5);
  }

  return s.done();
}
