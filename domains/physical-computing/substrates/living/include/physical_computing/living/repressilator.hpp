// The repressilator: three genes in a ring, each repressing the next, a clock in a living cell (Elowitz and
// Leibler 2000, Nature 403, 335) (substrates/living/README.md, simulator 1;
// substrates/living/_additions-cellular.md).
//
// The model is the dimensionless six-variable form of the paper, as the monograph's ch46 writes it
// (eq. ch46_repressilator), with i − 1 taken modulo three:
//
//   dm_i/dτ = α/(1 + p_{i−1}ⁿ) + α₀ − m_i,   dp_i/dτ = β (m_i − p_i),
//
// m and p the messengers and the proteins in units of the repression threshold, τ = γ_m t the time in units of
// the messenger's decay, β = γ_p/γ_m the ratio of the decay rates, α the drive and α₀ the leak. The ring has a
// single symmetric steady state; it loses stability at a Hopf bifurcation when the loop gain
// χ = |d/dp (α/(1+pⁿ))| at that state passes χ_Hopf(β), and a limit cycle follows. The closed forms are ch46's
// Proposition prop:ch46_repressilator_hopf: χ_Hopf(β), the onset frequency ω_c(β), the minimum 4/3 at β = 1,
// and the bound χ < n, which makes n > 4/3 the sharp cooperativity for the ring with messengers and n > 2 for
// the protein-only ring (ProteinRing below), the ring in its adiabatic limit.
//
// Energy. A clock pays for every transcript and every protein it makes, priced on the family's declared ATP
// ledger (cell_energy.hpp): the cost of one period and its share of a resting cell's power.
//
// Limits (declared): deterministic, so the phase diffusion that loses Elowitz and Leibler's cells their
// synchrony within a few generations is not modelled (for the noise of one gene see bursting.hpp); the three
// genes are identical; translation is a first-order step with no ribosome pool; no dilution by division beyond
// the decay rates; concentrations in units of the threshold. Checks: tests/check_repressilator.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigenvalues.hpp>

#include <physis/dynamics/flows.hpp>

#include <physical_computing/living/cell_energy.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::living {

// What a run of the clock shows.
struct Oscillation {
  double period = 0;     // in units of 1/γ_m, the mean spacing of the maxima of p₁
  double amplitude = 0;  // half the range of p₁ over the window
  std::size_t peaks = 0;
  double mean = 0;
};

namespace detail {
// The maxima of a sampled series by three-point comparison, each refined by a parabola through its neighbours.
inline std::vector<double> maxima(const std::vector<double>& value, double step) {
  std::vector<double> at;
  for (std::size_t i = 1; i + 1 < value.size(); i++)
    if (value[i] > value[i - 1] && value[i] >= value[i + 1]) {
      const double a = value[i - 1], b = value[i], c = value[i + 1];
      const double shift = (a == c) ? 0.0 : 0.5 * (a - c) / (a - 2 * b + c);
      at.push_back((static_cast<double>(i) + shift) * step);
    }
  return at;
}
}  // namespace detail

// The three-gene ring with its messengers: the six-variable circuit.
struct Repressilator {
  double drive = 20;  // α
  double leak = 0;    // α₀
  double hill = 2;    // n
  double ratio = 1;   // β = γ_p/γ_m

  // x = (m₁, m₂, m₃, p₁, p₂, p₃); gene i is repressed by p_{i−1 mod 3}.
  void operator()(double, const physis::dynamics::State& x, physis::dynamics::State& dx) const {
    for (std::size_t i = 0; i < 3; i++) {
      const double upstream = std::max(x[3 + (i + 2) % 3], 0.0);
      dx[i] = drive / (1 + std::pow(upstream, hill)) + leak - x[i];
      dx[3 + i] = ratio * (x[i] - x[3 + i]);
    }
  }
  double production(double p) const { return drive / (1 + std::pow(std::max(p, 0.0), hill)) + leak; }
  // χ = α n p^{n−1}/(1 + pⁿ)², the magnitude of the slope of the production at p.
  double gain_at(double p) const {
    if (p <= 0) return 0;
    const double w = std::pow(p, hill);
    return drive * hill * w / (p * (1 + w) * (1 + w));
  }
  // The symmetric steady state m* = p* = α/(1 + p*ⁿ) + α₀, by bisection on the decreasing p ↦ production(p) − p.
  double steady_state() const {
    double lo = 0, hi = drive + leak + 1;
    for (int k = 0; k < 200; k++) {
      const double m = 0.5 * (lo + hi);
      (production(m) - m > 0 ? lo : hi) = m;
    }
    return 0.5 * (lo + hi);
  }
  double loop_gain() const { return gain_at(steady_state()); }

  // ch46's exact Hopf boundary and onset frequency.
  static double hopf_gain(double beta) {
    if (!(beta > 0)) throw std::invalid_argument("physical_computing::living::Repressilator::hopf_gain: β > 0");
    return (1 + beta) * (std::sqrt(beta * beta + 14 * beta + 1) - (1 + beta)) / (3 * beta);
  }
  static double onset_frequency(double beta) {
    if (!(beta > 0)) throw std::invalid_argument("physical_computing::living::Repressilator::onset_frequency: β > 0");
    return (std::sqrt(beta * beta + 14 * beta + 1) - (1 + beta)) / (2 * std::sqrt(3.0));
  }
  static double onset_period(double beta) { return 2 * std::numbers::pi / onset_frequency(beta); }
  // The same boundary as ch46's rational form: 3χ²/(4 − 2χ) = (1 + β)²/β.
  static double rational_boundary(double chi) { return 3 * chi * chi / (4 - 2 * chi); }

  bool oscillates() const { return loop_gain() > hopf_gain(ratio); }
  double gain_margin() const { return loop_gain() - hopf_gain(ratio); }

  // The Jacobian at the steady state, analytically: −1 on the messengers, −χ onto them from p_{i−1}, and
  // β(m_i − p_i) on the proteins.
  calx::linalg::Matrix jacobian() const {
    const double chi = loop_gain();
    calx::linalg::Matrix J(6);
    for (std::size_t i = 0; i < 3; i++) {
      J(i, i) = -1;
      J(i, 3 + (i + 2) % 3) = -chi;
      J(3 + i, i) = ratio;
      J(3 + i, 3 + i) = -ratio;
    }
    return J;
  }
  std::vector<std::complex<double>> spectrum() const { return calx::linalg::eigenvalues(jacobian()); }
  // The largest real part of the spectrum, and the frequency of whichever pair attains it.
  double leading_real_part() const {
    double best = -1e300;
    for (const auto& z : spectrum()) best = std::max(best, z.real());
    return best;
  }
  double leading_frequency() const {
    double best = -1e300, omega = 0;
    for (const auto& z : spectrum())
      if (z.real() > best) best = z.real(), omega = std::fabs(z.imag());
    return omega;
  }
  // The drive at which this ring sits on its Hopf boundary, by bisection: χ(α) is increasing in α.
  double onset_drive() const {
    Repressilator r = *this;
    double lo = 1e-6, hi = 1e6;
    for (int k = 0; k < 200; k++) {
      const double m = 0.5 * (lo + hi);
      r.drive = m;
      (r.loop_gain() < hopf_gain(ratio) ? lo : hi) = m;
    }
    return 0.5 * (lo + hi);
  }

  // A run from an asymmetric start, the first `discard` of time thrown away, measured on p₁.
  Oscillation measure(double duration = 400, double discard = 200, double step = 0.002) const {
    physis::dynamics::State x{1.0, 0.5, 0.2, 0.9, 0.4, 0.1};
    physis::dynamics::integrate(*this, 0.0, discard, x, step);
    std::vector<double> p1;
    p1.reserve(static_cast<std::size_t>(duration / step) + 2);
    p1.push_back(x[3]);
    physis::dynamics::integrate(*this, 0.0, duration, x, step,
                                [&](double, const physis::dynamics::State& y) { p1.push_back(y[3]); });
    Oscillation o;
    const auto peaks = detail::maxima(p1, step);
    o.peaks = peaks.size();
    if (peaks.size() >= 2) o.period = (peaks.back() - peaks.front()) / static_cast<double>(peaks.size() - 1);
    const double hi = *std::max_element(p1.begin(), p1.end()), lo = *std::min_element(p1.begin(), p1.end());
    o.amplitude = 0.5 * (hi - lo);
    for (double v : p1) o.mean += v;
    o.mean /= static_cast<double>(p1.size());
    return o;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "living", d.substrate = "repressilator in a bacterium";
    d.accepts = {tasks::Kind::phenomenon, tasks::Kind::flow};
    d.inputs = {{"drive α", "dimensionless, β_transcription/(γ_m K)"}, {"decay ratio β", "dimensionless"}};
    d.outputs = {{"the three proteins", "dimensionless, in units of K"}, {"period", "1/γ_m"}};
    d.materials.materials = {{"plasmid or chromosomal DNA", "the three repressor genes and a reporter"},
                             {"growth medium", "carbon, nitrogen and salts"}};
    d.materials.hazards = {"engineered organism: containment, Tier I or II"};
    d.materials.reuse = computer::Reuse::degrades_with_use;  // the ring erodes as the culture grows (escape.hpp)
    d.model = "Elowitz and Leibler's (2000) six-variable ring; the Hopf boundary of the monograph's ch46";
    d.limits = {"deterministic, so no phase diffusion", "three identical genes", "no ribosome pool",
                "concentrations in units of K"};
    return d;
  }
};

// The ring without its messengers: the adiabatic limit, three variables, whose Hopf boundary is χ = 2.
struct ProteinRing {
  double drive = 20;
  double leak = 0;
  double hill = 3;

  void operator()(double, const physis::dynamics::State& x, physis::dynamics::State& dx) const {
    for (std::size_t i = 0; i < 3; i++) {
      const double upstream = std::max(x[(i + 2) % 3], 0.0);
      dx[i] = drive / (1 + std::pow(upstream, hill)) + leak - x[i];
    }
  }
  double production(double p) const { return drive / (1 + std::pow(std::max(p, 0.0), hill)) + leak; }
  double gain_at(double p) const {
    if (p <= 0) return 0;
    const double w = std::pow(p, hill);
    return drive * hill * w / (p * (1 + w) * (1 + w));
  }
  double steady_state() const {
    double lo = 0, hi = drive + leak + 1;
    for (int k = 0; k < 200; k++) {
      const double m = 0.5 * (lo + hi);
      (production(m) - m > 0 ? lo : hi) = m;
    }
    return 0.5 * (lo + hi);
  }
  double loop_gain() const { return gain_at(steady_state()); }
  static double hopf_gain() { return 2; }
  static double onset_frequency() { return std::sqrt(3.0); }
  bool oscillates() const { return loop_gain() > hopf_gain(); }
  calx::linalg::Matrix jacobian() const {
    const double chi = loop_gain();
    calx::linalg::Matrix J(3);
    for (std::size_t i = 0; i < 3; i++) J(i, i) = -1, J(i, (i + 2) % 3) = -chi;
    return J;
  }
  std::vector<std::complex<double>> spectrum() const { return calx::linalg::eigenvalues(jacobian()); }
  double leading_real_part() const {
    double best = -1e300;
    for (const auto& z : spectrum()) best = std::max(best, z.real());
    return best;
  }
  double onset_drive() const {
    ProteinRing r = *this;
    double lo = 1e-6, hi = 1e6;
    for (int k = 0; k < 200; k++) {
      const double m = 0.5 * (lo + hi);
      r.drive = m;
      (r.loop_gain() < hopf_gain() ? lo : hi) = m;
    }
    return 0.5 * (lo + hi);
  }
};

// What a period of the clock costs, on the family's declared ledger.
struct ClockCost {
  AtpLedger atp;
  double protein_length = 300;      // amino acids of each repressor (ch50's row)
  double transcript_length = 1000;  // nucleotides of each messenger (ch50's row)
  double messenger_decay = 0.693147180559945 / 120;  // 1/s, γ_m, ln2 over a 2 min messenger half-life (declared)
  double proteins_per_messenger = 20;  // translations before the messenger decays (declared)
  double copies = 1000;                // the amplitude of each protein in molecules (declared)

  double seconds_per_time_unit() const { return 1 / messenger_decay; }
  double period_seconds(double period_in_decays) const { return period_in_decays * seconds_per_time_unit(); }
  // Over one period each of the three genes makes about `copies` proteins and the transcripts that carry them.
  double energy_per_period() const {
    const double proteins = 3 * copies;
    const double messengers = proteins / proteins_per_messenger;
    return proteins * atp.energy_per_protein(protein_length) + messengers * atp.energy_per_transcript(transcript_length);
  }
  double power(double period_in_decays) const { return energy_per_period() / period_seconds(period_in_decays); }
  double share_of_maintenance(double period_in_decays) const { return atp.share_of_maintenance(power(period_in_decays)); }
};

}  // namespace physical_computing::living
