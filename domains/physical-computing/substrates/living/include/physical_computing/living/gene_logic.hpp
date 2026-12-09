// Logic in one cell: promoters as gates, cascades that restore their signal, CRISPR interference sharing one
// pool of dCas9, and a chromosomal tape written by integrases (substrates/living/_additions-cellular.md).
//
// Four objects, all of the monograph's ch46:
//
//   HillGate       the Hill transfer functions (eqs. ch46_hill_activ, ch46_hill_nor): an activated promoter,
//                  a repressed one, and the two-input NOR whose form is the factorised partition sum over the
//                  states of the operator, with ω₁₂ = exp(−ΔG₁₂/k_BT) the cooperativity between the two
//                  repressors (1 independent, 0 mutually exclusive). Steady states in units of K.
//   InverterCascade the stage map Φ(x) = y_LO + (y_HI − y_LO)/(1 + (x/K)^n) of Lemma ch46_signal_restoration,
//                  with K at the arithmetic midpoint, where x = K is an exact unstable fixed point and
//                  |Φ'(K)| = n(R − 1)/(2(R + 1)) for the fold range R = y_HI/y_LO. Restoration asks
//                  |Φ'(K)| > 1, that is n > 2(R + 1)/(R − 1).
//   CrisprPool     the competitive loading of a shared pool (eq. ch46_crispri_comp):
//                  c_k = C_tot (g_k/K_k)/(1 + Σ_j g_j/K_j). Another guide switched on sequesters dCas9 and
//                  derepresses gate k: the hidden edge of a shared resource.
//   IntegraseTape  a chromosomal tape of oriented letters rewritten by serine integrases
//                  (Theorem ch46_integrase_nonabelian): antiparallel sites invert the segment between them,
//                  parallel sites excise it, and the sites are spent afterwards, so a repeated pulse writes
//                  nothing more. Disjoint intervals commute; strictly interleaved antiparallel ones do not,
//                  which is how a tape records the order of events and not only their set.
//
// Energy. Priced on the family's declared ledger (cell_energy.hpp): the ATP of the transcript and the protein
// one gate emits. ch46's table gives about 10⁵ k_BT a gate, which the checks read as the cost of one output
// molecule with its messenger, not of a gate for a generation.
//
// Limits (declared): steady states only, so no gate delay (the table's 15–60 min is the protein's turnover,
// not modelled here); the NOR's partition sum assumes independent operators with one cooperativity; the
// CRISPRi pool is at equilibrium with guides in excess; the tape is symbolic, with no rate for a recombination
// and no excisionase; concentrations in units of each promoter's threshold. Checks: tests/check_gene_logic.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <physical_computing/living/cell_energy.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::living {

// A promoter read as a gate: its transfer functions in units of its own threshold.
struct HillGate {
  double leak = 0.01;     // α₀
  double amplitude = 1;   // α
  double threshold = 1;   // K
  double hill = 2;        // n_H

  double activated(double x) const {
    const double w = std::pow(std::max(x, 0.0) / threshold, hill);
    return leak + amplitude * w / (1 + w);
  }
  double repressed(double x) const {
    const double w = std::pow(std::max(x, 0.0) / threshold, hill);
    return leak + amplitude / (1 + w);
  }
  // The two-input NOR of eq. ch46_hill_nor, with its own thresholds and cooperativities for the two inputs.
  double nor(double x1, double x2, double threshold1, double hill1, double threshold2, double hill2,
             double omega = 1) const {
    const double a = std::pow(std::max(x1, 0.0) / threshold1, hill1);
    const double b = std::pow(std::max(x2, 0.0) / threshold2, hill2);
    return leak + amplitude / (1 + a + b + omega * a * b);
  }
  // |∂ln f_rep/∂ln x| at x = K, which ch46 gives as (n/2) α/(2α₀ + α).
  double log_gain_at_threshold() const { return 0.5 * hill * amplitude / (2 * leak + amplitude); }
};

// A chain of identical inverters, and whether it restores its own signal.
struct InverterCascade {
  double low = 1;        // y_LO = α₀/γ_p
  double high = 25;      // y_HI = (α₀ + α)/γ_p
  double hill = 2.5;     // n_H

  double range() const { return high / low; }                   // R
  double midpoint() const { return 0.5 * (low + high); }        // K, the arithmetic midpoint of the lemma
  double stage(double x) const {
    const double w = std::pow(std::max(x, 0.0) / midpoint(), hill);
    return low + (high - low) / (1 + w);
  }
  double buffer(double x) const { return stage(stage(x)); }      // Ψ = Φ∘Φ
  // Φ'(K) in closed form: −n(R − 1)/(2(R + 1)).
  double slope_at_midpoint() const {
    const double r = range();
    return -hill * (r - 1) / (2 * (r + 1));
  }
  // The restoration bound of Lemma ch46_signal_restoration, in either of its two forms.
  static double least_hill(double range) { return 2 * (range + 1) / (range - 1); }
  static double least_range(double hill) {
    if (!(hill > 2)) throw std::invalid_argument("physical_computing::living::InverterCascade::least_range: n > 2");
    return (hill + 2) / (hill - 2);
  }
  bool restores() const { return std::fabs(slope_at_midpoint()) > 1; }
  // The noise margin in decades: min{log₁₀(K/y_LO), log₁₀(y_HI/K)}.
  double noise_margin() const {
    return std::min(std::log10(midpoint() / low), std::log10(high / midpoint()));
  }
  // The state after `depth` stages, started at x.
  double after(double x, std::size_t depth) const {
    for (std::size_t i = 0; i < depth; i++) x = stage(x);
    return x;
  }
  // The two logical levels: the fixed points of Ψ that the even and odd stages run to, by iteration.
  std::pair<double, double> logical_levels(std::size_t depth = 400) const {
    return {after(low, 2 * depth), after(high, 2 * depth)};
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "living", d.substrate = "promoter NOR and NOT cascade in a bacterium";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"input repressors or analytes", "dimensionless, in units of K"}};
    d.outputs = {{"the output protein", "dimensionless, in units of K"}, {"noise margin", "decades"}};
    d.materials.materials = {{"plasmid or chromosomal DNA", "the gates' promoters and repressor genes"},
                             {"growth medium", "carbon, nitrogen and salts"}};
    d.materials.hazards = {"engineered organism: containment, Tier I or II"};
    d.materials.reuse = computer::Reuse::degrades_with_use;
    d.model = "Hill gates and the cascade of ch46's Lemma lem:ch46_signal_restoration";
    d.limits = {"steady states only, no gate delay", "identical stages", "one cooperativity per operator"};
    return d;
  }
};

// Gates that share one pool of dCas9: eq. ch46_crispri_comp.
struct CrisprPool {
  double total = 1;                 // C_tot, the pool in units of its own scale
  std::vector<double> loads;        // g_k/K_{g,k} for each guide

  double occupancy() const {
    double sum = 0;
    for (double x : loads) sum += std::max(x, 0.0);
    return sum;
  }
  // The dCas9 bound to guide k.
  double bound(std::size_t k) const {
    if (k >= loads.size()) throw std::out_of_range("physical_computing::living::CrisprPool::bound: k < M");
    return total * std::max(loads[k], 0.0) / (1 + occupancy());
  }
  double free_pool() const { return total / (1 + occupancy()); }
  double all_bound() const {
    double sum = 0;
    for (std::size_t k = 0; k < loads.size(); k++) sum += bound(k);
    return sum;
  }
  // The budget ch46's protocol asks for: Σ g/K below a declared bound (0.2 in its Step 2).
  bool within_budget(double bound_on_occupancy = 0.2) const { return occupancy() < bound_on_occupancy; }
  // How far gate k is derepressed when every other guide is switched off: bound(k) with and without them.
  double crosstalk(std::size_t k) const {
    CrisprPool alone;
    alone.total = total, alone.loads = {loads.at(k)};
    return alone.bound(0) / bound(k);
  }
};

// A chromosomal tape of oriented letters, rewritten by integrases.
struct IntegraseTape {
  // A letter: cargo (integrase 0) or a recognition site of integrase i > 0; a spent site carries −i.
  struct Letter {
    int symbol = 0;     // a cargo letter's identity; 0 for a site
    int integrase = 0;  // i for a site of integrase i, −i once spent, 0 for cargo
    int sign = 1;       // the letter's orientation along the tape
    bool operator==(const Letter&) const = default;
    auto operator<=>(const Letter&) const = default;
  };
  std::vector<Letter> letters;

  static Letter cargo(int symbol, int sign = 1) { return {symbol, 0, sign}; }
  static Letter site(int integrase, int sign) { return {0, integrase, sign}; }

  // The two unspent sites of integrase i, or {npos, npos}.
  std::pair<std::size_t, std::size_t> sites(int i) const {
    std::size_t a = std::string::npos, b = std::string::npos;
    for (std::size_t k = 0; k < letters.size(); k++)
      if (letters[k].integrase == i) {
        if (a == std::string::npos) a = k;
        else if (b == std::string::npos) b = k;
      }
    return {a, b};
  }
  // τ_i: antiparallel sites invert what lies between them, parallel sites excise it; both spend the sites, so
  // a second pulse of the same integrase changes nothing.
  IntegraseTape act(int i) const {
    IntegraseTape out = *this;
    const auto [a, b] = sites(i);
    if (a == std::string::npos || b == std::string::npos) return out;
    if (out.letters[a].sign == -out.letters[b].sign) {  // inversion
      std::reverse(out.letters.begin() + static_cast<long>(a) + 1, out.letters.begin() + static_cast<long>(b));
      for (std::size_t k = a + 1; k < b; k++) out.letters[k].sign = -out.letters[k].sign;
      out.letters[a].integrase = -i, out.letters[b].integrase = -i;
      out.letters[b].sign = -out.letters[b].sign;  // the hybrid sites attL and attR
    } else {                                       // excision: the segment and the second site go
      out.letters.erase(out.letters.begin() + static_cast<long>(a) + 1, out.letters.begin() + static_cast<long>(b) + 1);
      out.letters[a].integrase = -i;
    }
    return out;
  }
  IntegraseTape act_on_word(const std::vector<int>& word) const {
    IntegraseTape out = *this;
    for (int i : word) out = out.act(i);
    return out;
  }
  bool operator==(const IntegraseTape& other) const { return letters == other.letters; }
  auto operator<=>(const IntegraseTape& other) const { return letters <=> other.letters; }

  // Two prototype tapes of k integrases: the sites of each pair either nested apart or strictly interleaved.
  // Each pair is antiparallel, so every act is an inversion.
  static IntegraseTape disjoint(int k) {
    IntegraseTape t;
    for (int i = 1; i <= k; i++) {
      t.letters.push_back(site(i, +1));
      t.letters.push_back(cargo(i));
      t.letters.push_back(site(i, -1));
    }
    return t;
  }
  static IntegraseTape interleaved(int k) {
    IntegraseTape t;
    for (int i = 1; i <= k; i++) t.letters.push_back(site(i, +1)), t.letters.push_back(cargo(i));
    for (int i = 1; i <= k; i++) t.letters.push_back(site(i, -1)), t.letters.push_back(cargo(k + i));
    return t;
  }
  // Every tape reachable by words over k integrases of length at most `longest`.
  std::set<IntegraseTape> reachable(int k, std::size_t longest) const {
    std::set<IntegraseTape> seen{*this};
    std::vector<IntegraseTape> front{*this};
    for (std::size_t step = 0; step < longest; step++) {
      std::vector<IntegraseTape> next;
      for (const auto& t : front)
        for (int i = 1; i <= k; i++) {
          const IntegraseTape u = t.act(i);
          if (seen.insert(u).second) next.push_back(u);
        }
      front = next;
      if (front.empty()) break;
    }
    return seen;
  }
  // The ordered subsets of k integrases: Σ_{j≤k} k!/(k−j)!, which ch46 writes ⌊e·k!⌋.
  static unsigned long long ordered_subsets(int k) {
    if (k < 0 || k > 20) throw std::invalid_argument("physical_computing::living::IntegraseTape::ordered_subsets: 0 ≤ k ≤ 20");
    unsigned long long total = 1, term = 1;  // j = 0 contributes k!/k! = 1
    for (int j = 1; j <= k; j++) {  // k!/(k−j)! = k (k−1) … (k−j+1)
      term *= static_cast<unsigned long long>(k - j + 1);
      total += term;
    }
    return total;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "living", d.substrate = "serine-integrase DNA tape in a bacterium";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"pulses of the analytes that drive each integrase", "dimensionless, present or absent"}};
    d.outputs = {{"the tape's state", "an ordered subset of the integrases"}};
    d.materials.materials = {{"chromosomal DNA", "the tape of recognition sites and reporters"},
                             {"growth medium", "carbon, nitrogen and salts"}};
    d.materials.hazards = {"engineered organism: containment, Tier I or II"};
    d.materials.reuse = computer::Reuse::consumed_per_run;  // written once: no excisionase is modelled
    d.model = "the symbolic rewriting of ch46's Theorem thm:ch46_integrase_nonabelian";
    d.limits = {"symbolic, with no rate for a recombination", "no excisionase, so no erasure",
                "one cognate pair per integrase"};
    return d;
  }
};

// What a gate's output costs, on the family's declared ledger.
struct GateCost {
  AtpLedger atp;
  double protein_length = 300;      // amino acids of the output protein (ch50's row)
  double transcript_length = 1000;  // nucleotides of its messenger (ch50's row)

  double energy_per_output_molecule() const {
    return atp.energy_per_protein(protein_length) + atp.energy_per_transcript(transcript_length);
  }
  double landauer_multiple_per_output_molecule() const { return atp.landauer_multiple(energy_per_output_molecule()); }
  double boltzmann_multiple_per_output_molecule() const {  // in k_BT, as ch46's table counts
    return energy_per_output_molecule() / (1.380649e-23 * atp.temperature);
  }
};

}  // namespace physical_computing::living
