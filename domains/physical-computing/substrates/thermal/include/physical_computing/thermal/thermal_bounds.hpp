// The floors and ceilings of computing with heat: the Fourier bandwidth wall and the capacity of a diffusive
// channel, the Carnot-bounded entropy of a heat packet with the thermodynamic uncertainty relation (TUR) and the bits
// it leaves resolvable, the thermal Landauer bound, a heat conveyor whose current obeys the TUR, and the wall-plug
// account of a passive building skin against a digital zone controller (the monograph's ch16 §§"Carnot-Bounded
// Entropy Production", "Thermodynamic Uncertainty Relations", "The Exact Fourier Diffusive Bandwidth Wall", and
// ch17 §§"The Thermoelectric and Analog-to-Digital Readout Conversion Wall", "Wall-Plug CMOS Crossover").
//
// The Fourier wall. A wall at x = 0 held at T₀ + a cos ωt over a half-space with Fourier's law (diffusivity α) leaves
// at depth d the amplitude a e^{−d/δ}, δ = √(α/(πf)), lagging by d/δ radians (Carslaw and Jaeger 1959, Conduction of
// Heat in Solids, §2.6). |H| = e^{−1} at f_max = α/(πd²), the monograph's ceiling. With white noise and SNR₀ at zero
// frequency, the Gaussian channel's capacity is ∫ log₂(1 + SNR₀|H|²) df = (f_max/(2 ln 2))(−Li₃(−SNR₀)) (the
// monograph's theorem; ∫₀^∞ u ln(1 + S e^{−u}) du = −Li₃(−S)). With Cattaneo's law (relaxation time τ) the decay
// rate is Re √((iω − τω²)/α) = δ⁻¹(1 − f/(2f_Cat) + O((f/f_Cat)²)), f_Cat = 1/(2πτ): a little slower than Fourier's.
//
// The packet. Heat Q crossing from T_H to T_C produces ΔS = Q(1/T_C − 1/T_H). The TUR (Barato and Seifert 2015;
// Gingrich et al. 2016; physis's fluctuations.hpp) bounds the relative variance of the heat delivered,
// ε² ≥ 2k_B/ΔS. At a 3σ margin the bits resolvable are B = log₂(1/(3ε)); inverting, Q ≥ 18 k_B T_H T_C 4^B/(T_H − T_C).
// Erasing a bit with heat at Carnot efficiency η_C = 1 − T_C/T_H costs at least k_B T_C ln 2/η_C.
//
// The conveyor. A three-state ring 0 → 1 → 2 → 0 with energies 0, E, E/2: the step 0 ↔ 1 exchanges E with the hot
// bath, the steps 1 ↔ 2 and 2 ↔ 0 exchange E/2 each with the cold bath, all with Arrhenius-free rates obeying local
// detailed balance (k_up/k_down = e^{−ΔE/(k_B T)}). Each cycle carries E from hot to cold; its heat current's mean,
// variance rate and entropy production come from physis's current_statistics (the tilted generator), so that its
// TUR ratio is a computed number, not an assumed one.
//
// The wall plug (computer/wallplug.hpp). A day of a building zone's control: the digital baseline draws P_CMOS; the
// passive skin draws nothing in its core and its supervisor P_sleep + f_poll E_read. The monograph's ADC break-even
// lemma, f_break = (P_CMOS/A − P_sleep)/E_read, is the polling rate at which the ratio of the two accounts is A.
// Boundaries the monograph gives no figure for are left out of the accounts and reported missing. The skin's embodied
// carbon (ch17's 6.2 kg CO₂e per m², EC15) may be carried onto the ledger as the grid energy that emits as much, spread
// over the days of its life.
//
// No noise in the formulas; the conveyor's check draws its jumps from calx's keyed streams. Limits: one-dimensional
// diffusion in a half-space (a finite slab reflects), white noise, a Gaussian channel; the conveyor is a minimal
// model of a heat current, not a device; the wall-plug figures are the monograph's declarations. Checks:
// tests/check_thermal_bounds.cpp.
#pragma once

#include <cmath>
#include <complex>
#include <numbers>
#include <stdexcept>
#include <string>

#include <calx/linalg/dense.hpp>

#include <physis/statistical_mechanics/fluctuations.hpp>
#include <physis/units/constants.hpp>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::thermal {

inline constexpr double boltzmann = physis::units::si::boltzmann;

// ---- The Fourier wall -------------------------------------------------------------------------------------------

// f_max = α/(πd²), Hz.
inline double fourier_bandwidth(double diffusivity, double d) { return diffusivity / (std::numbers::pi * d * d); }
// |H(f, d)| = e^{−d√(πf/α)}.
inline double fourier_gain(double diffusivity, double d, double f) { return std::exp(-d * std::sqrt(std::numbers::pi * f / diffusivity)); }
// The spatial decay rate of a driven periodic temperature under Cattaneo's law, Re √((iω − τω²)/α) (1/m); τ = 0 is
// Fourier's √(πf/α).
inline double cattaneo_decay_rate(double diffusivity, double relaxation_time, double f) {
  const double w = 2 * std::numbers::pi * f;
  return std::sqrt(std::complex<double>(-relaxation_time * w * w, w) / diffusivity).real();
}

// Li₃(z) for real z ≤ 0: the series Σ zⁿ/n³ on [−1, 0] (alternating; summed until a term is below 1e−17, at most
// 4·10⁵ terms, whose remainder is below 2e−17 at z = −1), and the inversion Li₃(z) = Li₃(1/z) − (π²/6)L − L³/6,
// L = ln(−z), below −1 (Lewin 1981, Polylogarithms and Associated Functions, eq. 6.6).
inline double trilogarithm(double z) {
  if (z > 0) throw std::domain_error("physical_computing::thermal::trilogarithm: z ≤ 0 (the capacity needs no more)");
  if (z < -1) {
    const double L = std::log(-z);
    return trilogarithm(1 / z) - std::numbers::pi * std::numbers::pi / 6 * L - L * L * L / 6;
  }
  double sum = 0, power = 1;
  for (int n = 1; n <= 400000; n++) {
    power *= z;
    const double term = power / (static_cast<double>(n) * n * n);
    sum += term;
    if (std::fabs(term) < 1e-17) break;
  }
  return sum;
}
// The capacity of the diffusive channel, (f_max/(2 ln 2))(−Li₃(−SNR₀)), bits/s.
inline double fourier_capacity(double diffusivity, double d, double snr) { return fourier_bandwidth(diffusivity, d) / (2 * std::numbers::ln2) * -trilogarithm(-snr); }
// The monograph's elementary bound for SNR₀ ≥ 1: (f_max/(2 ln 2))[(ln S)³/6 + (ln 2/2)(ln S)² + ln S + 1].
inline double fourier_capacity_bound(double diffusivity, double d, double snr) {
  if (snr < 1) throw std::domain_error("physical_computing::thermal::fourier_capacity_bound: SNR₀ ≥ 1");
  const double L = std::log(snr);
  return fourier_bandwidth(diffusivity, d) / (2 * std::numbers::ln2) * (L * L * L / 6 + std::numbers::ln2 / 2 * L * L + L + 1);
}

// ---- The packet -------------------------------------------------------------------------------------------------

// ΔS = Q(1/T_C − 1/T_H), J/K.
inline double packet_entropy(double heat, double T_hot, double T_cold) {
  if (!(T_hot > T_cold && T_cold > 0 && heat > 0)) throw std::invalid_argument("physical_computing::thermal::packet_entropy: T_H > T_C > 0, Q > 0");
  return heat * (1 / T_cold - 1 / T_hot);
}
// The TUR floor on the relative variance of the heat delivered, 2k_B/ΔS.
inline double tur_floor(double heat, double T_hot, double T_cold) { return 2 * boltzmann / packet_entropy(heat, T_hot, T_cold); }
// B = log₂(1/(m ε_min)) at a margin of m standard deviations (3 in the monograph).
inline double resolvable_bits(double heat, double T_hot, double T_cold, double margin = 3) { return std::log2(1 / (margin * std::sqrt(tur_floor(heat, T_hot, T_cold)))); }
// The least packet for B bits at the margin m: 2m² k_B T_H T_C 4^B/(T_H − T_C) (18 at m = 3).
inline double packet_for_bits(double bits, double T_hot, double T_cold, double margin = 3) {
  return 2 * margin * margin * boltzmann * T_hot * T_cold * std::pow(4.0, bits) / (T_hot - T_cold);
}
// k_B T_C ln 2/η_C, η_C = 1 − T_C/T_H.
inline double thermal_landauer(double T_hot, double T_cold) { return boltzmann * T_cold * std::numbers::ln2 / (1 - T_cold / T_hot); }

// ---- The conveyor -----------------------------------------------------------------------------------------------

struct HeatConveyor {
  double gap = 0;                     // E, J
  double T_hot = 350, T_cold = 300;   // K
  double rate_hot = 1, rate_cold = 1; // attempt rates of the hot and cold steps, 1/s

  // k_ij: 0 → 1 = r_H e^{−E/(k_B T_H)}, 1 → 0 = r_H; 1 → 2 = r_C, 2 → 1 = r_C e^{−E/(2k_B T_C)}; 2 → 0 = r_C,
  // 0 → 2 = r_C e^{−E/(2k_B T_C)}.
  calx::linalg::Matrix rates() const {
    if (!(gap > 0 && T_hot > T_cold && T_cold > 0 && rate_hot > 0 && rate_cold > 0)) throw std::invalid_argument("HeatConveyor: E > 0, T_H > T_C > 0, positive rates");
    calx::linalg::Matrix k(3);
    k(0, 1) = rate_hot * std::exp(-gap / (boltzmann * T_hot)), k(1, 0) = rate_hot;
    k(1, 2) = rate_cold, k(2, 1) = rate_cold * std::exp(-gap / (2 * boltzmann * T_cold));
    k(2, 0) = rate_cold, k(0, 2) = rate_cold * std::exp(-gap / (2 * boltzmann * T_cold));
    return k;
  }
  // The heat drawn from the hot bath, counted in units of E (each 0 → 1 jump +1, each 1 → 0 jump −1).
  physis::statistical_mechanics::CurrentStatistics heat_current() const {
    calx::linalg::Matrix d(3);
    d(0, 1) = 1, d(1, 0) = -1;
    return physis::statistical_mechanics::current_statistics(rates(), d);
  }
  // The relative variance of the heat delivered once its mean is Q (J): D₂ E/(J̄ Q).
  double relative_variance(double heat) const {
    const auto c = heat_current();
    return c.variance_rate * gap / (c.mean_rate * heat);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "thermal", d.substrate = "three-state heat conveyor between two baths";
    d.accepts = {tasks::Kind::phenomenon};
    d.inputs = {{"bath temperatures", "K"}};
    d.outputs = {{"heat delivered", "J"}};
    d.time_scale = 1 / std::fmin(rate_hot, rate_cold);
    d.model = "Markov jump ring with local detailed balance; current statistics from the tilted generator (physis fluctuations.hpp)";
    d.limits = {"a minimal model of a heat current, not a device", "Markovian, weak coupling to the baths"};
    return d;
  }
};

// ---- The wall plug ----------------------------------------------------------------------------------------------

// The monograph's ADC break-even polling rate: (P_CMOS/A − P_sleep)/E_read (Hz); negative when the sleep power alone
// forbids the advantage A.
inline double break_even_polling(double P_cmos, double advantage, double P_sleep, double E_read) { return (P_cmos / advantage - P_sleep) / E_read; }

// The energy (J) whose generation on a grid of intensity γ (kg CO₂e per kWh) emits the carbon C (kg CO₂e): C/γ kWh.
// A declared conversion, so that embodied carbon can stand on the wall-plug ledger beside electricity; it counts
// carbon, not the embodied energy itself.
inline double carbon_as_grid_energy(double kg_co2e, double kg_per_kWh) { return kg_co2e / kg_per_kWh * 3.6e6; }
// The monograph's operational carbon payback, C_emb/(24 γ ΔP_avoid) days with ΔP_avoid in kW (ch17's proposition).
inline double carbon_payback_days(double kg_co2e, double kg_per_kWh, double avoided_kW) { return kg_co2e / (24 * kg_per_kWh * avoided_kW); }

// A building zone's control over `seconds` by a digital controller of mean power P_CMOS (one declared term at the
// core: the monograph gives no split into sensing, compute, telemetry and dampers).
inline computer::WallPlugAccount digital_zone_account(double seconds, double P_cmos) {
  computer::WallPlugAccount a;
  a.add({"zone controller, sensors, BACnet telemetry and motorised dampers", computer::Boundary::core, P_cmos * seconds, computer::Basis::declared, "the monograph's W8 zone, 12.0 W (ch17)"});
  return a;
}
// The same zone run by a passive skin: no electricity in its core or its actuation (a wax piston), a supervisor of
// sleep power P_sleep polled at f_poll with E_read a sample, and, when given, the energy embodied in the skin spread
// over the number of such workloads in its life (consumables over reuse). Boundaries without a figure are left
// missing.
inline computer::WallPlugAccount passive_zone_account(double seconds, double P_sleep, double f_poll, double E_read, double embodied = -1, double life_runs = 1) {
  computer::WallPlugAccount a(1.0, embodied >= 0 ? life_runs : 1.0);
  a.add({"radiative VO2 and PCM skin", computer::Boundary::core, 0.0, computer::Basis::declared, "passive: driven by sun and sky (ch15, ch17)"});
  a.add({"wax-piston louver", computer::Boundary::drive, 0.0, computer::Basis::declared, "Tier I direct actuation (ch17)"});
  a.add({"supervisor's sleep", computer::Boundary::control, P_sleep * seconds, computer::Basis::declared, "the monograph's supervisor (ch17)"});
  a.add({"supervisory polls", computer::Boundary::conversion, f_poll * E_read * seconds, computer::Basis::declared, "the monograph's E_read a frame (ch17)"});
  if (embodied >= 0) a.add({"skin's embodied energy", computer::Boundary::consumables, embodied, computer::Basis::declared, "a caller's figure; the monograph gives none"});
  return a;
}

}  // namespace physical_computing::thermal
