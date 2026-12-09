// Evolutionary escape: how long a population of engineered cells keeps the circuit it was given.
//
// Substrate: a growing culture of cells carrying a synthetic circuit. The circuit costs its host a share of its
// metabolism, so a cell that breaks it grows faster; mutation supplies such cells at every generation. The
// computation therefore has a lifetime in generations, which no amount of tuning inside the circuit changes.
// A safeguard (auxotrophy, toxin–antitoxin, or any addiction module) pays the host back with a rescue advantage
// and moves that lifetime, but only while the rescue exceeds the burden.
//
// Model and source: the deterministic replicator–mutator equation in one frequency,
//
//   dx/dg = (r − s) x (1 − x) − μ x = a x − b x²,   b = r − s,  a = b − μ,
//
// of the monograph's ch48 (theorem thm:ch48_ec8_replicator), on physis's ReplicatorMutator
// (physis/statistical_mechanics/replicator.hpp), where its exact solution, stationary frequency and first
// passage times are proved and checked. The literature the chapter rests on: Eigen 1971 (Naturwissenschaften)
// for the mutation–selection balance, Nowak 2006 (Evolutionary Dynamics) for the replicator–mutator form and
// for the fixation probability of a single advantageous mutant in the Moran process, and Sleight et al. 2010
// (Journal of Biological Engineering) for the measured instability of synthetic circuits under burden. The
// three-state cell chain (OFF, ON, cheater) is EC8's own (validate_eccc_master.py, run_ec8_cellular_bioelectric).
//
// State: x, the share of the population that still carries a working circuit, dimensionless, in (0, 1]; g,
// generations, dimensionless. Parameters in units of inverse generations: the burden s, the rescue r of a
// safeguard, the rate μ at which a working circuit is lost. The declared values of EC8 are r = 0.045,
// μ = 10⁻⁴, x₀ = 0.999 and 250 generations.
//
// Noise and non-idealities: none here — this is the infinite-population limit, and it is the right limit for a
// culture, since a single cheater of advantage s establishes with probability about s (Moran, in `takeover`),
// so at 10⁸ cells and μ = 10⁻⁴ hundreds of lineages establish every generation and their mean is the frequency
// above. What the limit does lose is the variance between parallel cultures, which it reports as zero.
//
// Integrator and error: none. The frequency is the closed form; `euler_fraction` is the explicit Euler map of
// EC8's own loop, kept so that its discretisation error can be measured against the closed form, and it is
// first order in the step (checked).
//
// Limits: one locus, two types, no reverse mutation (a broken circuit is never mended); a burden constant in
// time and in the state, so neither the circuit's own output nor the medium feeds back on growth; no spatial
// structure, so no refuge for the engineered type; the coupling from the ATP ledger to the burden is a declared
// linear closure, not a measurement. Checks: tests/check_escape.cpp.
#pragma once

#include <cmath>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <physis/statistical_mechanics/first_passage.hpp>
#include <physis/statistical_mechanics/replicator.hpp>

#include <physical_computing/living/cell_energy.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::living {

// ---- the engineered fraction under burden ---------------------------------------------------------------------------------------

// The burden of a circuit on its host, the rescue a safeguard pays back, and the rate at which the circuit is
// lost; all per generation.
struct Burden {
  double rescue = 0;         // r, the safeguard's selective rescue (0 with no safeguard)
  double burden = 0;         // s, the metabolic burden of carrying the circuit
  double mutation = 1e-4;    // μ, the rate at which a working circuit is lost

  void validate(const char* where) const {
    if (!(mutation >= 0)) throw std::invalid_argument(std::string(where) + ": a mutation rate μ ≥ 0");
    if (!std::isfinite(rescue) || !std::isfinite(burden)) throw std::invalid_argument(std::string(where) + ": a finite rescue and burden");
  }

  double advantage() const { return rescue - burden; }               // b = r − s
  double growth() const { return advantage() - mutation; }           // a = b − μ, the rate near x = 0

  physis::statistical_mechanics::ReplicatorMutator law() const {
    validate("physical_computing::living::Burden::law");
    return {advantage(), mutation, 0.0};
  }
  double rate(double x) const { return law().rate(x); }

  // x(g) from x₀, exactly (ch48 eq. ec8_exact_sol, by way of physis).
  double fraction(double x0, double generations) const { return law().solve(x0, generations); }

  // The mutation–selection balance x* = 1 − μ/(r − s), and 0 where the engineered type cannot be held.
  double balance() const { return law().stationary(); }
  bool held() const { return growth() > 0; }

  // The transcritical bifurcation: the burden at which the balance leaves zero, s = r − μ.
  static double critical_burden(double rescue, double mutation) { return rescue - mutation; }
  double critical_burden() const { return critical_burden(rescue, mutation); }

  // The generations until only `level` of the population is left (infinite where the level is never reached).
  double generations_to(double x0, double level) const { return law().time_to_level(x0, level); }
  double half_collapse(double x0) const { return law().half_life(x0); }

  // ch48's printed half-collapse horizon g½(σ) = ln((σ + 2μ) x₀ / (σ(1 − x₀) + μ)) / (σ + μ), written for the
  // decline of an unprotected strain of burden σ = s − r. It is the x₀ → 1 limit of `half_collapse`.
  double printed_half_collapse(double x0) const {
    validate("physical_computing::living::Burden::printed_half_collapse");
    const double sigma = -advantage();
    if (!(sigma > 0)) return INFINITY;
    const double num = (sigma + 2 * mutation) * x0, den = sigma * (1 - x0) + mutation;
    if (!(num > 0 && den > 0)) return INFINITY;
    return std::log(num / den) / (sigma + mutation);
  }

  // The same decline read without a safeguard: ch48's shift invariance x(g; r, s) = x(g; 0, s − r), which holds
  // because the equation sees only b = r − s.
  Burden without_rescue() const { return {0.0, burden - rescue, mutation}; }

  // EC8's own loop: the explicit Euler map of the equation, `step` generations at a time, clipped to [0, 1].
  double euler_fraction(double x0, double generations, double step = 1.0) const {
    validate("physical_computing::living::Burden::euler_fraction");
    if (!(step > 0) || !(generations >= 0)) throw std::invalid_argument("physical_computing::living::Burden::euler_fraction: a positive step and generations ≥ 0");
    const double b = advantage();
    double x = x0;
    const long long n = static_cast<long long>(std::llround(generations / step));
    for (long long i = 0; i < n; i++) {
      x += step * (b * x * (1 - x) - mutation * x);
      x = x < 0 ? 0 : (x > 1 ? 1 : x);
    }
    return x;
  }
  // The error the map makes against the closed form, as a share of the closed form.
  double euler_error(double x0, double generations, double step = 1.0) const {
    const double exact = fraction(x0, generations);
    return exact > 0 ? (euler_fraction(x0, generations, step) - exact) / exact : 0.0;
  }

  // The generations between reseedings from a stock that hold the population at or above `level`.
  double reseed_interval(double x0, double level) const { return generations_to(x0, level); }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "living", d.substrate = "a growing culture of cells carrying a synthetic circuit";
    d.accepts = {tasks::Kind::phenomenon};
    d.inputs = {{"the share of the culture that carries a working circuit", "dimensionless, in (0, 1]"},
                {"the generations the computation is to run for", "dimensionless"}};
    d.outputs = {{"the share still working", "dimensionless"},
                 {"the generations until half of it is lost", "dimensionless"},
                 {"the burden at which the safeguard stops holding it", "generations⁻¹"}};
    d.materials.materials = {{"growth medium", "carbon, nitrogen and salts"},
                             {"a selection marker or an addiction module", "the safeguard that pays the rescue back"},
                             {"a frozen stock", "what a reseeding restores the population from"}};
    d.materials.hazards = {"engineered organism: containment, Tier I or II",
                           "an addiction module is a kill switch: its escape mutants are what this computes"};
    d.materials.reuse = computer::Reuse::degrades_with_use;
    d.model = "ch48's replicator–mutator equation in one frequency, with its exact solution and its transcritical bifurcation";
    d.limits = {"one locus and two types", "no reverse mutation: a broken circuit is never mended",
                "a burden constant in time and in the state", "no spatial refuge",
                "the infinite-population limit, so no variance between parallel cultures",
                "the coupling from the ATP ledger to the burden is a declared closure"};
    return d;
  }
};

// The probability that one cheater, growing faster by s, takes over a culture of `population` cells, and the
// number of such lineages that establish in a generation. Nowak 2006, by way of physis's Moran process.
struct Takeover {
  std::size_t population = 1000;
  double burden = 0.015;     // the cheater's growth advantage, per generation
  double mutation = 1e-4;    // the rate at which cheaters arise, per cell per generation

  physis::statistical_mechanics::Moran process() const {
    if (!(burden > -1)) throw std::invalid_argument("physical_computing::living::Takeover::process: an advantage above −1");
    return {population, 1 / (1 - burden)};  // the cheater's fitness relative to the engineered type
  }
  double probability() const { return process().fixation_probability(1); }
  // Lineages that establish per generation: (cells) × (mutations per cell) × (probability each takes over).
  double establishing(double cells) const { return cells * mutation * probability(); }
};

// ---- the first cheater in one cell ----------------------------------------------------------------------------------------------

// EC8's three-state cell: a quorum promoter switching OFF ⇄ ON, and an absorbing cheater state the cell enters
// by mutation from either. The rates are EC8's declared values.
struct CheaterChain {
  double promoter_on = 0.45;    // k_on, per unit time
  double promoter_off = 0.12;   // k_off
  double mutation = 0.008;      // μ, from either state

  // The rate matrix on (OFF, ON, cheater); the cheater state is absorbing.
  calx::linalg::Matrix rates() const {
    if (!(promoter_on >= 0 && promoter_off >= 0 && mutation >= 0)) throw std::invalid_argument("physical_computing::living::CheaterChain::rates: non-negative rates");
    calx::linalg::Matrix k(3);
    k(0, 1) = promoter_on;
    k(1, 0) = promoter_off;
    k(0, 2) = mutation;
    k(1, 2) = mutation;
    return k;
  }
  // The law of the time until the cell is a cheater, started ON with probability `on`.
  physis::statistical_mechanics::PhaseType escape_law(double on = 0.0) const {
    if (!(on >= 0 && on <= 1)) throw std::invalid_argument("physical_computing::living::CheaterChain::escape_law: a probability of starting ON");
    const calx::linalg::Matrix k = rates();
    const std::vector<std::size_t> transient = {0, 1};
    const std::vector<double> alpha = {1 - on, on};
    return physis::statistical_mechanics::phase_type(k, transient, alpha);
  }
  // Both transient states leave at the same rate, so the time is exactly exponential with rate μ, whatever the
  // promoter does: the mean is 1/μ and the law does not depend on k_on or k_off.
  double mean_escape() const { return 1 / mutation; }
  double survival(double t) const { return std::exp(-mutation * t); }
  // The share of time the quorum promoter is ON before the mutation, which is what the promoter does decide.
  double on_share() const { return promoter_on / (promoter_on + promoter_off); }
};

// ---- what the circuit costs, and what that costs the population -----------------------------------------------------------------

// The burden of holding a circuit, priced by the family's ATP ledger (cell_energy.hpp, ch50) and turned into a
// selective burden by a declared linear closure: a circuit that diverts a share φ of the cell's budget is taken
// to slow its growth by `coupling` × φ per generation. The closure is declared, not measured; `coupling` = 1 is
// the balanced-growth guess, and the caller should set it from data when there are data.
struct CircuitCost {
  AtpLedger atp;
  double generation_time = 1800;   // s, a doubling in 30 minutes (declared)
  double coupling = 1.0;           // generations⁻¹ per unit share of the budget (declared)

  // The energy, in joules, to make `copies` proteins of `amino_acids` and `transcripts` messages of
  // `nucleotides` in one generation.
  double energy_per_generation(double copies, double amino_acids, double transcripts, double nucleotides) const {
    if (!(copies >= 0 && amino_acids >= 0 && transcripts >= 0 && nucleotides >= 0)) throw std::invalid_argument("physical_computing::living::CircuitCost::energy_per_generation: non-negative counts");
    return copies * atp.energy_per_protein(amino_acids) + transcripts * atp.energy_per_transcript(nucleotides);
  }
  double power(double copies, double amino_acids, double transcripts, double nucleotides) const {
    if (!(generation_time > 0)) throw std::invalid_argument("physical_computing::living::CircuitCost::power: a positive generation time");
    return energy_per_generation(copies, amino_acids, transcripts, nucleotides) / generation_time;
  }
  // The share of the cell's resting budget the circuit takes.
  double share(double copies, double amino_acids, double transcripts, double nucleotides) const {
    return atp.share_of_maintenance(power(copies, amino_acids, transcripts, nucleotides));
  }
  double burden(double copies, double amino_acids, double transcripts, double nucleotides) const {
    return coupling * share(copies, amino_acids, transcripts, nucleotides);
  }
  // The population's prospects for that circuit, with a safeguard paying `rescue` back.
  Burden against(double rescue, double mutation, double copies, double amino_acids, double transcripts, double nucleotides) const {
    return {rescue, burden(copies, amino_acids, transcripts, nucleotides), mutation};
  }
};

}  // namespace physical_computing::living
