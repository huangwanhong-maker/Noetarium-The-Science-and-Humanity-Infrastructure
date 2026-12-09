// The wall-plug account of a workload, and when a substrate beats a matched digital baseline (theory note §1.5).
//
// Energy reported for a substrate's core alone (the picojoules in a waveguide, a junction or a reaction vessel)
// leaves out what the core cannot run without: converters, memory traffic, pump lasers and syringes, refrigerators,
// calibration, and the synthesis of what a run consumes. The account here encloses a workload W on a substrate S
// in a control volume that reaches the electrical wall plug and the gate through which consumables enter, after
// the seven-term equation of *Emerging Computing for Climate Changes* (Huang 2026, ch. 5, the definition of the
// complete wall-plug boundary energy):
//
//   E_wall(W, S) = PUE · (E_core + E_conversion + E_memory/IO + E_drive + E_cooling + E_control) + E_consumables / N_reuse,
//
// with PUE ≥ 1 the facility's power usage effectiveness (the energy a facility draws per unit its equipment draws)
// and N_reuse the verified number of runs over which consumables (reagents, cells, feedstock) are spread (1 for a
// single-use batch). Each term is a BoundaryTerm with how it is known (measured, derived from a model, declared)
// and its source, as the domain's CostAccount keeps them (cost.hpp); a boundary with no term is reported missing,
// never taken as zero.
//
// The advantage ratio R = E_wall(W, matched baseline) / E_wall(W, S) (the same chapter's ratio): a substrate is
// superior on W only when R > 1 *and* it meets the workload's latency ceiling; R = 1 is a tie, not a win.
//
// The crossover. Write each side's energy as affine in the number N of operations of a batch,
// E(N) = E_setup + N · e_op. The monograph's proposition on the crossover treats a substrate with the higher setup
// and the lower marginal energy: it wins exactly for N > N_crit = (E_setup,S − E_setup,B)/(e_op,B − e_op,S), and
// never when its marginal energy is not lower and its setup not lower either. crossover() answers all four cases of
// the signs, the fourth outside the proposition's hypothesis: a substrate with the lower setup and the higher
// marginal energy wins only for N < N_crit and loses beyond it (a reverse crossover), which the proposition's last
// sentence, "crossover holds immediately at N = 1", leaves out. Ties: equal energies are not a win, so at N = N_crit
// neither side wins.
//
// Cooling. Removing heat Q at T_cold into a room at T_hot needs at least the Carnot work Q (T_hot − T_cold)/T_cold
// (Carnot 1824; the second law), and a real refrigerator a declared fraction of Carnot's coefficient more:
// lift_work() gives W = Q (T_hot − T_cold) / (T_cold · fraction). The fraction is the caller's, declared with its
// source; at millikelvin it is far below one, which is why cryogenic computers are dominated by this term.
//
// Limits: energies are per workload and additive; the account does not model how terms depend on each other (a
// faster core that needs more cooling): a caller computes each term from its own model. Checks:
// tests/check_wallplug.cpp.
#pragma once

#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <physical_computing/computer/cost.hpp>

namespace physical_computing::computer {

enum class Boundary { core, conversion, memory_io, drive, cooling, control, consumables };

inline constexpr std::array<Boundary, 7> all_boundaries{Boundary::core,    Boundary::conversion, Boundary::memory_io,  Boundary::drive,
                                                        Boundary::cooling, Boundary::control,    Boundary::consumables};

inline std::string_view name(Boundary b) {
  switch (b) {
    case Boundary::core: return "core";
    case Boundary::conversion: return "conversion (ADC/DAC)";
    case Boundary::memory_io: return "memory and I/O";
    case Boundary::drive: return "drive (lasers, pumps, fields, heaters)";
    case Boundary::cooling: return "cooling";
    case Boundary::control: return "calibration and control";
    case Boundary::consumables: return "consumables";
  }
  return "unknown";
}

struct BoundaryTerm {
  std::string name;
  Boundary boundary = Boundary::core;
  double joules = 0;  // per workload; for consumables, the energy embodied in what one run consumes, before reuse
  Basis basis = Basis::declared;
  std::string source;
};

class WallPlugAccount {
 public:
  explicit WallPlugAccount(double pue = 1.0, double reuse_runs = 1.0) : pue_(pue), reuse_(reuse_runs) {
    if (!(pue >= 1) || !std::isfinite(pue)) throw std::invalid_argument("physical_computing::computer::WallPlugAccount: a finite PUE of at least 1");
    if (!(reuse_runs >= 1) || !std::isfinite(reuse_runs)) throw std::invalid_argument("physical_computing::computer::WallPlugAccount: at least one run of reuse");
  }
  void add(BoundaryTerm term) {
    if (!(term.joules >= 0) || !std::isfinite(term.joules)) throw std::invalid_argument("physical_computing::computer::WallPlugAccount: a finite, non-negative energy");
    terms_.push_back(std::move(term));
  }
  const std::vector<BoundaryTerm>& terms() const { return terms_; }
  double pue() const { return pue_; }
  double reuse_runs() const { return reuse_; }

  // The energy at one boundary as it enters the wall-plug total (PUE applied, consumables spread over reuse).
  double at(Boundary b) const {
    double sum = 0;
    for (const auto& t : terms_)
      if (t.boundary == b) sum += t.joules;
    return b == Boundary::consumables ? sum / reuse_ : pue_ * sum;
  }
  double total() const {
    double sum = 0;
    for (Boundary b : all_boundaries) sum += at(b);
    return sum;
  }
  // The core's share of the wall-plug total: what a core-only report shows of the whole.
  double core_share() const {
    const double t = total();
    return t > 0 ? at(Boundary::core) / t : 0.0;
  }
  // The boundary that costs most.
  Boundary dominant() const {
    Boundary best = Boundary::core;
    for (Boundary b : all_boundaries)
      if (at(b) > at(best)) best = b;
    return best;
  }
  // Boundaries with no term: an account with one missing is incomplete, not cheap.
  std::vector<Boundary> missing() const {
    std::vector<Boundary> out;
    for (Boundary b : all_boundaries) {
      bool found = false;
      for (const auto& t : terms_) found = found || t.boundary == b;
      if (!found) out.push_back(b);
    }
    return out;
  }
  // The share of the total that rests on declared figures rather than measurement or a model.
  double declared_share() const {
    WallPlugAccount d(pue_, reuse_);
    for (const auto& t : terms_)
      if (t.basis == Basis::declared) d.terms_.push_back(t);
    const double tot = total();
    return tot > 0 ? d.total() / tot : 0.0;
  }

 private:
  double pue_, reuse_;
  std::vector<BoundaryTerm> terms_;
};

// The verdict of a substrate against a matched baseline on one workload.
struct Advantage {
  double ratio = 0;           // E_wall(baseline) / E_wall(substrate)
  bool latency_met = false;   // the substrate's latency within the workload's ceiling
  bool superior() const { return ratio > 1 && latency_met; }
};

inline Advantage advantage(const WallPlugAccount& substrate, const WallPlugAccount& baseline, double latency, double latency_ceiling) {
  const double es = substrate.total(), eb = baseline.total();
  if (!(es > 0) || !(eb > 0)) throw std::invalid_argument("physical_computing::computer::advantage: two accounts with positive totals");
  return {eb / es, latency <= latency_ceiling};
}

// A batch's energy as affine in its number of operations.
struct Affine {
  double setup = 0, per_operation = 0;  // J, J per operation
  double at(double operations) const { return setup + operations * per_operation; }
};

enum class CrossoverKind {
  always,  // the substrate wins at every batch size (a lower setup, a marginal energy no higher)
  never,   // it wins at none (higher or equal on both)
  beyond,  // it wins for N > threshold (higher setup, lower marginal energy: the monograph's proposition)
  below,   // it wins for N < threshold (lower setup, higher marginal energy: a reverse crossover)
};

struct Crossover {
  CrossoverKind kind = CrossoverKind::never;
  double threshold = std::numeric_limits<double>::infinity();  // N_crit where it exists
  bool wins_at(double operations) const {
    switch (kind) {
      case CrossoverKind::always: return true;
      case CrossoverKind::never: return false;
      case CrossoverKind::beyond: return operations > threshold;
      case CrossoverKind::below: return operations < threshold;
    }
    return false;
  }
};

inline Crossover crossover(const Affine& substrate, const Affine& baseline) {
  const double ds = substrate.setup - baseline.setup;                  // the substrate's extra setup
  const double dm = baseline.per_operation - substrate.per_operation;  // what it saves per operation
  Crossover c;
  if (ds < 0 && dm >= 0) {
    c.kind = CrossoverKind::always;
    c.threshold = 0.0;
  } else if (ds == 0 && dm > 0) {  // equal setups: a tie at N = 0, a win at every N > 0
    c.kind = CrossoverKind::beyond;
    c.threshold = 0.0;
  } else if (ds >= 0 && dm <= 0) {  // identical lines included: a tie throughout is not a win
    c.kind = CrossoverKind::never;
  } else if (ds > 0 && dm > 0) {
    c.kind = CrossoverKind::beyond;
    c.threshold = ds / dm;
  } else {  // ds < 0, dm < 0
    c.kind = CrossoverKind::below;
    c.threshold = ds / dm;
  }
  return c;
}

// The work a refrigerator draws to lift heat Q from T_cold to T_hot at a declared fraction of Carnot's coefficient.
inline double lift_work(double heat, double t_cold, double t_hot, double fraction_of_carnot = 1.0) {
  if (!(t_cold > 0) || !(t_hot > t_cold)) throw std::invalid_argument("physical_computing::computer::lift_work: 0 < T_cold < T_hot");
  if (!(fraction_of_carnot > 0) || fraction_of_carnot > 1) throw std::invalid_argument("physical_computing::computer::lift_work: a fraction of Carnot in (0, 1]");
  if (!(heat >= 0)) throw std::invalid_argument("physical_computing::computer::lift_work: a non-negative heat");
  return heat * (t_hot - t_cold) / (t_cold * fraction_of_carnot);
}

}  // namespace physical_computing::computer
