// The genetic toggle switch: two genes whose repressors repress each other, a one-bit latch held by a living
// cell (Gardner, Cantor and Collins 2000, Nature 403, 339) (substrates/living/README.md, simulator 2;
// substrates/living/_additions-cellular.md).
//
// The model is the dimensionless pair of the construction's paper, with identical decay rates scaled to one:
//
//   du/dτ = α₀ + α̃₁/(1 + (v/ι_u)^n₂) − u,   dv/dτ = α₀ + α̃₂/(1 + (u/ι_v)^n₁) − v,
//
// u and v the repressors in units of their repression thresholds K₁ and K₂, τ the time in units of 1/γ (the
// decay and dilution rate), α̃ᵢ = βᵢ/(γKᵢ) the synthesis drives, nᵢ the cooperativities, α₀ the basal leak, and
// ιᵢ = (1 + [inducer]/K_I)^η ≥ 1 the factor by which an inducer takes a repressor out of play (Gardner et al.'s
// eq. 3; a pulse of inducer sets or resets the latch). Bistability is the latch: two stable states separated by
// the stable manifold of a saddle. The closed forms are those of the monograph's ch46 (Theorem
// thm:ch46_toggle_bistability): the symmetric threshold α̃_crit(n) from the pitchfork, the loop gain whose
// vanishing determinant parametrises the asymmetric cusp, and u_min of that branch.
//
// Counts. At the volume of a cell the same reactions in molecule counts are a Markov jump process, whose
// propensities are the drives times the volume Ω (in molecules per unit of u), and whose latch flips by
// chance. The mean time to flip is the exact mean exit time of the master equation from the half where the
// first repressor leads (physis::statistical_mechanics::phase_type), and a simulated run is its sample.
//
// Energy. Holding the bit is the work of replacing the repressors as they dilute, from the ATP ledger of the
// monograph's ch50 (Table tab:ch50_atp_primitives, declared, not measured here): the free energy of one
// hydrolysis, the ATP per amino acid and per nucleotide, and the copy number, all the caller's parameters.
//
// Limits (declared): concentrations in units of K, so the dynamic range is not modelled; one species per gene
// (no mRNA stage: for that see bursting.hpp); the inducer enters as a fixed factor, not as a bound species;
// the leak is additive, not the dynamic-range contraction of ch46's remark; the counts' volume is uniform and
// the cell does not divide. Checks: tests/check_toggle_switch.cpp.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/random/stream.hpp>

#include <physis/dynamics/flows.hpp>
#include <physis/statistical_mechanics/first_passage.hpp>
#include <physis/statistical_mechanics/fluctuations.hpp>

#include <physical_computing/living/cell_energy.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::living {

// The two-gene latch in dimensionless form.
struct Toggle {
  double drive_u = 3;        // α̃₁, the drive of the gene whose repressor is u
  double drive_v = 3;        // α̃₂
  double hill_on_u = 2;      // n₂, the cooperativity with which v represses u's promoter
  double hill_on_v = 2;      // n₁, with which u represses v's
  double leak = 0;           // α₀, the same basal term on both promoters
  double inducer_u = 1;      // ι_u ≥ 1, the inducer's relief of the repression of u (1 for none)
  double inducer_v = 1;      // ι_v ≥ 1

  // dx/dτ for x = (u, v), the form physis::dynamics::integrate takes.
  void operator()(double, const physis::dynamics::State& x, physis::dynamics::State& dx) const {
    dx[0] = leak + production_u(x[1]) - x[0];
    dx[1] = leak + production_v(x[0]) - x[1];
  }
  double production_u(double v) const { return drive_u / (1 + std::pow(std::max(v, 0.0) / inducer_u, hill_on_u)); }
  double production_v(double u) const { return drive_v / (1 + std::pow(std::max(u, 0.0) / inducer_v, hill_on_v)); }
  // The slopes of the two nullclines, exactly.
  double slope_u(double v) const {
    const double w = std::pow(std::max(v, 0.0) / inducer_u, hill_on_u);
    return v <= 0 ? 0.0 : -drive_u * hill_on_u * w / (v * (1 + w) * (1 + w));
  }
  double slope_v(double u) const {
    const double w = std::pow(std::max(u, 0.0) / inducer_v, hill_on_v);
    return u <= 0 ? 0.0 : -drive_v * hill_on_v * w / (u * (1 + w) * (1 + w));
  }
  // det J = 1 − g₁'(v) g₂'(u), the trace being −2 everywhere (Bendixson: no periodic orbit).
  double jacobian_determinant(double u, double v) const { return 1 - slope_u(v) * slope_v(u); }
  // λ± = −1 ± √(g₁'g₂') at a fixed point; the product is positive there, so both are real.
  std::array<double, 2> eigenvalues_at(double u, double v) const {
    const double p = slope_u(v) * slope_v(u);
    const double r = std::sqrt(std::max(p, 0.0));
    return {-1 - r, -1 + r};
  }
  // n₁n₂ (u^{n₁}/(1+u^{n₁})) (v^{n₂}/(1+v^{n₂})), ch46's eq. (toggle_cusp): the loop gain H'(u), which equals
  // 1 − det J only at a fixed point. Written with the inducers' factors, which the chapter has at one.
  double loop_gain(double u, double v) const {
    const double a = std::pow(std::max(u, 0.0) / inducer_v, hill_on_v), b = std::pow(std::max(v, 0.0) / inducer_u, hill_on_u);
    return hill_on_u * hill_on_v * (a / (1 + a)) * (b / (1 + b));
  }

  // The fixed-point map F(u) = g₁(g₂(u)) − u, whose roots are the equilibria.
  double residual(double u) const { return leak + production_u(leak + production_v(u)) - u; }
  // Every equilibrium, in increasing u, found by scanning and bisecting: no closed form is used.
  std::vector<std::array<double, 2>> equilibria(std::size_t samples = 6000) const {
    const double top = leak + drive_u + 1;
    std::vector<std::array<double, 2>> out;
    double a = 0, fa = residual(0);
    for (std::size_t i = 1; i <= samples; i++) {
      const double b = top * static_cast<double>(i) / static_cast<double>(samples), fb = residual(b);
      if (fa == 0) out.push_back({a, leak + production_v(a)});
      else if ((fa < 0) != (fb < 0)) {
        double lo = a, hi = b;
        for (int k = 0; k < 200; k++) {
          const double m = 0.5 * (lo + hi);
          ((residual(m) < 0) == (fb < 0) ? hi : lo) = m;
        }
        const double u = 0.5 * (lo + hi);
        out.push_back({u, leak + production_v(u)});
      }
      a = b, fa = fb;
    }
    return out;
  }
  bool bistable() const { return equilibria().size() >= 3; }

  // The symmetric threshold of ch46's Theorem thm:ch46_toggle_bistability, from its own derivation:
  // u_s = (n−1)^{−1/n} with 1 + u_sⁿ = n/(n−1), so α̃_crit = u_s(1 + u_sⁿ) = n (n−1)^{−(n+1)/n}.
  // (The chapter prints n/(n−1)^{(n−1)/n}, which is this only at n = 2; see the checks and the additions file.)
  static double critical_drive(double n) {
    if (!(n > 1)) throw std::invalid_argument("physical_computing::living::Toggle::critical_drive: n > 1");
    return n * std::pow(n - 1, -(n + 1) / n);
  }
  static double symmetric_saddle(double n) {
    if (!(n > 1)) throw std::invalid_argument("physical_computing::living::Toggle::symmetric_saddle: n > 1");
    return std::pow(n - 1, -1 / n);
  }
  // ch46's eq. (toggle_crit) as printed, kept only so that a check can compare it with the derivation.
  static double critical_drive_as_printed(double n) { return n * std::pow(n - 1, -(n - 1) / n); }

  // The least u on the saddle-node branch, (n₁n₂ − 1)^{−1/n₁}, below which the branch's v² is negative.
  static double cusp_least_u(double hill_on_u, double hill_on_v) {
    const double g = hill_on_u * hill_on_v;
    if (!(g > 1)) throw std::invalid_argument("physical_computing::living::Toggle::cusp_least_u: n₁n₂ > 1");
    return std::pow(g - 1, -1 / hill_on_v);
  }
  // A point of the saddle-node boundary at the saddle's coordinate u: v from the vanishing determinant, then
  // the two drives from the nullclines (ch46's Part 3). The toggle it returns is at that bifurcation.
  static Toggle on_cusp(double u, double hill_on_u, double hill_on_v) {
    const double a = std::pow(u, hill_on_v);
    const double den = (hill_on_u * hill_on_v - 1) * a - 1;
    if (!(u > 0) || !(den > 0)) throw std::invalid_argument("physical_computing::living::Toggle::on_cusp: u above cusp_least_u");
    const double v = std::pow((1 + a) / den, 1 / hill_on_u);
    Toggle t;
    t.hill_on_u = hill_on_u, t.hill_on_v = hill_on_v;
    t.drive_u = u * (1 + std::pow(v, hill_on_u)), t.drive_v = v * (1 + a);
    return t;
  }

  // The tip of the cusp: the u along the branch at which the drives turn, found by ternary search on α̃₁(u).
  // ch46's Part 3 has both dα̃₁/du and dα̃₂/du vanishing there; the checks hold it to that.
  static double cusp_tip_u(double hill_on_u, double hill_on_v) {
    double lo = cusp_least_u(hill_on_u, hill_on_v) * (1 + 1e-9), hi = lo * 1e4;
    for (int k = 0; k < 200; k++) {
      const double a = lo + (hi - lo) / 3, b = hi - (hi - lo) / 3;
      if (on_cusp(a, hill_on_u, hill_on_v).drive_u < on_cusp(b, hill_on_u, hill_on_v).drive_u) hi = b;
      else lo = a;
    }
    return 0.5 * (lo + hi);
  }

  // The state after `duration` of relaxation, by Runge–Kutta (fourth order, step h: error O(h⁴)).
  std::array<double, 2> relax(std::array<double, 2> state, double duration, double step = 0.005) const {
    physis::dynamics::State x{state[0], state[1]};
    physis::dynamics::integrate(*this, 0.0, duration, x, step);
    return {x[0], x[1]};
  }
  // A pulse: the inducers held at (iu, iv) for `pulse` of time, then released and left to settle for `settle`.
  std::array<double, 2> pulse(std::array<double, 2> state, double iu, double iv, double pulse_time, double settle = 40,
                              double step = 0.005) const {
    Toggle during = *this;
    during.inducer_u = iu, during.inducer_v = iv;
    return relax(during.relax(state, pulse_time, step), settle, step);
  }
  // Which way the latch is set: true when the first repressor leads.
  static bool set_high(std::array<double, 2> state) { return state[0] > state[1]; }
  // The least pulse of an inducer that flips the latch, by bisection to `tolerance` in units of 1/γ.
  double flip_time(std::array<double, 2> from, double iu, double iv, double longest = 20, double tolerance = 1e-3) const {
    const bool was = set_high(from);
    if (set_high(pulse(from, iu, iv, longest)) == was) return std::numeric_limits<double>::infinity();
    double lo = 0, hi = longest;
    while (hi - lo > tolerance) {
      const double m = 0.5 * (lo + hi);
      (set_high(pulse(from, iu, iv, m)) == was ? lo : hi) = m;
    }
    return 0.5 * (lo + hi);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "living", d.substrate = "genetic toggle switch in a bacterium";
    d.accepts = {tasks::Kind::phenomenon, tasks::Kind::function};
    d.inputs = {{"inducer pulse (set)", "dimensionless, [inducer]/K_I"}, {"inducer pulse (reset)", "dimensionless"}};
    d.outputs = {{"the latch's state (which repressor leads)", "bit"}, {"repressors u and v", "dimensionless, in units of K"}};
    d.materials.materials = {{"plasmid or chromosomal DNA", "the two repressor genes and their promoters"},
                             {"growth medium", "carbon, nitrogen and salts"},
                             {"inducer", "IPTG or an analyte, to set and reset"}};
    d.materials.hazards = {"engineered organism: containment, Tier I or II", "antibiotic selection where a plasmid carries the circuit"};
    d.materials.reuse = computer::Reuse::degrades_with_use;  // the circuit erodes as the culture grows (see escape.hpp)
    d.model = "Gardner, Cantor and Collins's (2000) dimensionless mutual repression; the bifurcations of the monograph's ch46";
    d.limits = {"one species per gene, no mRNA stage", "concentrations in units of K", "additive leak",
                "the inducer as a fixed factor", "no division or growth dilution beyond the decay rate"};
    return d;
  }
};

// The same circuit in molecule counts, a Markov jump process at the volume Ω (molecules per unit of u).
struct ToggleCounts {
  Toggle law;
  double volume = 6;   // Ω
  long long cap = 36;  // the truncation of each count, above which birth is refused

  double birth_u(long long u, long long v) const {
    (void)u;
    return volume * (law.leak + law.production_u(static_cast<double>(v) / volume));
  }
  double birth_v(long long u, long long v) const {
    (void)v;
    return volume * (law.leak + law.production_v(static_cast<double>(u) / volume));
  }
  std::size_t index(long long u, long long v) const {
    return static_cast<std::size_t>(u) * static_cast<std::size_t>(cap + 1) + static_cast<std::size_t>(v);
  }
  std::size_t states() const { return static_cast<std::size_t>(cap + 1) * static_cast<std::size_t>(cap + 1); }

  // The generator in the form physis::statistical_mechanics takes: k(i, j) the rate from i to j.
  calx::linalg::Matrix generator() const {
    calx::linalg::Matrix k(states());
    for (long long u = 0; u <= cap; u++)
      for (long long v = 0; v <= cap; v++) {
        const std::size_t i = index(u, v);
        if (u < cap) k(i, index(u + 1, v)) = birth_u(u, v);
        if (v < cap) k(i, index(u, v + 1)) = birth_v(u, v);
        if (u > 0) k(i, index(u - 1, v)) = static_cast<double>(u);
        if (v > 0) k(i, index(u, v - 1)) = static_cast<double>(v);
      }
    return k;
  }
  // The states in which the first repressor leads: the latch set high.
  std::vector<std::size_t> set_high_states() const {
    std::vector<std::size_t> s;
    for (long long u = 0; u <= cap; u++)
      for (long long v = 0; v <= cap; v++)
        if (u > v) s.push_back(index(u, v));
    return s;
  }
  // The exact law of the time to flip from (u₀, v₀), as a phase-type law on that half.
  physis::statistical_mechanics::PhaseType flip_law(long long u0, long long v0) const {
    if (!(u0 > v0)) throw std::invalid_argument("physical_computing::living::ToggleCounts::flip_law: start with u₀ > v₀");
    const auto k = generator();
    const auto half = set_high_states();
    std::vector<double> alpha(half.size(), 0.0);
    const std::size_t start = index(u0, v0);
    for (std::size_t a = 0; a < half.size(); a++)
      if (half[a] == start) alpha[a] = 1;
    return physis::statistical_mechanics::phase_type(k, half, alpha);
  }
  // The counts at the latch's high state, from the deterministic equilibrium.
  std::array<long long, 2> high_state() const {
    const auto e = law.equilibria();
    if (e.empty()) throw std::runtime_error("physical_computing::living::ToggleCounts::high_state: no equilibrium");
    const auto& top = e.back();
    return {std::llround(volume * top[0]), std::llround(volume * top[1])};
  }
  // One simulated time to flip, by the direct method (Gillespie 1977) on a keyed stream.
  double simulate_flip(std::uint64_t seed, std::uint64_t run, long long u0, long long v0, double longest = 1e5) const {
    calx::random::Stream s(seed, 1, run, 0);
    long long u = u0, v = v0;
    double t = 0;
    while (u > v && t < longest) {
      const double a1 = birth_u(u, v), a2 = birth_v(u, v), a3 = static_cast<double>(u), a4 = static_cast<double>(v);
      const double total = a1 + a2 + a3 + a4;
      t += s.exponential() / total;
      const double x = s.uniform() * total;
      if (x < a1) u += (u < cap ? 1 : 0);
      else if (x < a1 + a2) v += (v < cap ? 1 : 0);
      else if (x < a1 + a2 + a3) u--;
      else v--;
    }
    return t;
  }
  std::vector<double> simulate_flips(std::uint64_t seed, std::size_t runs, long long u0, long long v0) const {
    std::vector<double> t(runs);
    for (std::size_t r = 0; r < runs; r++) t[r] = simulate_flip(seed, r, u0, v0);
    return t;
  }
};

// What it costs to hold the bit, on the family's declared ATP ledger (cell_energy.hpp).
struct HoldingCost {
  AtpLedger atp;
  double protein_length = 300;   // amino acids of the repressor, a transcription factor (ch50's row)
  double transcript_length = 1000;  // nucleotides, 1 kb (ch50's row)
  double copies = 1000;          // repressor molecules held per cell (declared)
  double dilution_rate = 0.693147180559945 / 1800;  // 1/s, ln2 over a 30 min doubling (ch50: 20–40 min)

  double energy_per_protein() const { return atp.energy_per_protein(protein_length); }
  double energy_per_transcript() const { return atp.energy_per_transcript(transcript_length); }
  // The power to replace what dilutes: copies × rate × the energy of one molecule.
  double holding_power() const { return copies * dilution_rate * energy_per_protein(); }
  double share_of_maintenance() const { return atp.share_of_maintenance(holding_power()); }
  // Holding the bit for a second, in Landauer's minima for one bit at this temperature.
  double landauer_multiple_per_second() const { return atp.landauer_multiple(holding_power()); }
  double landauer_multiple_per_hydrolysis() const { return atp.landauer_multiple(atp.free_energy); }
  // Seconds per unit of the model's time, 1/γ.
  double seconds_per_time_unit() const { return 1 / dilution_rate; }
};

}  // namespace physical_computing::living
