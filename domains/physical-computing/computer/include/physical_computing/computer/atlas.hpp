// A crossover atlas: substrates against workloads, each cell a wall-plug verdict with how it is known.
//
// *Emerging Computing for Climate Changes* (Huang 2026, ch. 70) sets fourteen substrate classes against twelve
// climate workloads in a table of advantage ratios R_{k,m} = E_wall(W_m, matched digital baseline) / E_wall(W_m, S_k)
// and draws from it a theorem (no single substrate replaces digital hardware), a covering proposition (the fewest
// substrates that together win every workload), a Pareto partition and a precision lemma. The atlas here holds such
// a table as data and answers those questions for any table, so that what is a property of one table and what holds
// of every table can be told apart.
//
// A cell. Its ratio is known in one of two ways: from two wall-plug accounts (wallplug.hpp: the substrate's and
// the matched baseline's, each term with its basis and source), or as a reported ratio with its basis, its source and
// its scope: the whole boundary, or the substrate's core alone. A cell may also carry affine batch energies
// (wallplug.hpp's Affine) and the batch size at which it is read, and a latency with the workload's ceiling. A cell
// may be declared inapplicable (the substrate cannot run the workload at all): it is then no win, and enters the
// margins below with ratio 0.
//
// The verdict of a cell. win (R > 1 within the latency ceiling), tie (R = 1, not a win), loss (R < 1),
// latency_missed (R > 1 but over the ceiling), unsettled (R > 1 reported for the core alone, the rest of the
// substrate's boundary not accounted), inapplicable, unknown (no ratio, or a finite ceiling with no latency).
// A core-only ratio bounds the whole-boundary ratio from above: adding the substrate's other boundaries can only
// raise its energy, so a core-only loss stays a loss, while a core-only win R_core survives the whole boundary
// exactly when the substrate's core share s satisfies R_core · s > 1, i.e. s > 1/R_core (whole_boundary_ratio()).
// When the substrate's account is present beside a core-only ratio, that share is read from it.
//
// What survives. For each cell: whether its ratio comes from two complete accounts (no boundary missing on either
// side), whether every figure behind it is declared, and its margin, the factor u by which its ratio may err in
// either direction before the verdict changes (a win R survives every factor u < R; a loss every u < 1/R; a tie
// none). For the table: the winners of each workload, the substrates that win every workload (the theorem asserts
// there are none), and the theorem's margin u* = 1 / max_k min_m R_{k,m}: were every ratio larger by a factor
// u ≤ u*, still no substrate would win every workload; just beyond u*, one would. The theorem holds of a table
// exactly when the sets of winners of the workloads have an empty intersection; it is a property of the table and
// holds of every table in the box of factor u* about it, and of no wider box. loss_margin(k, j) gives the same for
// "substrate k loses at least j workloads": 1 over the j-th smallest ratio of its row.
//
// Covers and champions. A cover is a set of substrates whose best ratio exceeds 1 on every workload (ch. 70's
// "universal covering portfolio"); minimum_covers() finds every cover of the least size by exhaustive search over
// subsets in increasing size (2^n subsets at most, so n is bounded; 14 substrates need at most 16,384). The
// champions of a workload are the substrates of greatest ratio there (all of them, in a tie).
//
// Pareto. Points in any number of minimised objectives (energy, error, latency, ...), compared exactly: a dominates
// b when a ≤ b in every objective and a < b in at least one. non_dominated() returns the frontier by pairwise
// comparison. axis_minimisers() returns, for each objective, the point that alone attains its minimum, if one does:
// such a point is non-dominated (no other point is as good on that axis), and there are at most d of them in d
// objectives, so an argument by unique minima certifies at most d vertices of a frontier.
//
// The precision crossover (ch. 70's lemma on the analogue-versus-digital precision ceiling). At b effective bits an
// analogue amplitude costs E_a(b) = A·4^b + B·2^b (A = c_th k_B T_eff from equipartition and the signal-to-noise
// ratio needed to separate 2^b levels; B an ADC's energy per conversion step, Walden's figure of merit) and a
// digital multiply-accumulate E_d(b) = C·b² + M·b (C the adder array's energy per gate times its count, M the
// memory energy per operand bit). h(b) = ln E_a(b) − ln E_d(b) is convex on b > 0 for any non-negative
// coefficients with E_a, E_d > 0 (ln of a sum of exponentials of affine functions is convex; −ln b and
// −ln(C b + M) are convex), so the set where the analogue side is cheaper (h < 0) is one interval, found exactly by
// minimising h and bracketing its roots (precision_crossover()). The lemma's claim h'(b) > 0 for every b ≥ 2 is not
// needed for uniqueness and does not hold for every admissible coefficient (with A = M = 0, h'(2) = ln 2 − 1 < 0);
// convexity gives the unique crossover whenever h(b_lo) < 0.
//
// Limits: a cell's ratio is the caller's; the atlas does not model how a substrate's terms depend on the workload,
// nor errors that are correlated across cells (the margins are per cell or per uniform factor). Checks:
// tests/check_atlas.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/optimisation/minimise.hpp>
#include <calx/solvers/roots.hpp>
#include <physical_computing/computer/wallplug.hpp>

namespace physical_computing::computer {

enum class Verdict { win, tie, loss, latency_missed, unsettled, inapplicable, unknown };

inline std::string_view name(Verdict v) {
  switch (v) {
    case Verdict::win: return "win";
    case Verdict::tie: return "tie";
    case Verdict::loss: return "loss";
    case Verdict::latency_missed: return "latency missed";
    case Verdict::unsettled: return "unsettled (core-only win)";
    case Verdict::inapplicable: return "inapplicable";
    case Verdict::unknown: return "unknown";
  }
  return "unknown";
}

enum class RatioScope { whole_boundary, core_only };

struct ReportedRatio {
  double value = 0;  // E_wall(baseline) / E(substrate), dimensionless
  Basis basis = Basis::declared;
  std::string source;
  RatioScope scope = RatioScope::whole_boundary;
};

struct AtlasCell {
  bool applicable = true;
  std::optional<WallPlugAccount> substrate, baseline;  // two accounts decide the ratio when both are present
  std::optional<ReportedRatio> reported;
  std::optional<Affine> substrate_batch, baseline_batch;
  double batch_size = std::numeric_limits<double>::quiet_NaN();  // operations at which the batch verdict is read
  double latency = std::numeric_limits<double>::quiet_NaN();     // s
  double latency_ceiling = std::numeric_limits<double>::infinity();  // s; infinite: no ceiling
};

struct CellAssessment {
  Verdict verdict = Verdict::unknown;
  double ratio = std::numeric_limits<double>::quiet_NaN();  // at the whole boundary where known, else as reported
  bool from_accounts = false;      // the ratio is two accounts' totals
  bool boundary_complete = false;  // from two accounts with no boundary missing on either side
  bool declared_only = false;      // every figure behind the ratio is declared
  std::vector<Boundary> missing_substrate, missing_baseline;
  double core_share = std::numeric_limits<double>::quiet_NaN();         // the substrate's, from its account
  double core_share_needed = std::numeric_limits<double>::quiet_NaN();  // for a core-only ratio R > 1: 1/R
  double margin = std::numeric_limits<double>::quiet_NaN();             // the factor the verdict survives (see above)
  std::optional<Crossover> crossover;
  bool batch_wins = false;  // the substrate wins at the cell's batch size (when batches are given)
};

// The whole-boundary ratio from a ratio reported for the substrate's core alone, given the substrate's core share
// (and the baseline's, when its figure was core-only too).
inline double whole_boundary_ratio(double core_ratio, double substrate_core_share, double baseline_core_share = 1.0) {
  if (!(core_ratio > 0) || !(substrate_core_share > 0 && substrate_core_share <= 1) || !(baseline_core_share > 0 && baseline_core_share <= 1))
    throw std::invalid_argument("physical_computing::computer::whole_boundary_ratio: a positive ratio and shares in (0, 1]");
  return core_ratio * substrate_core_share / baseline_core_share;
}

inline CellAssessment assess(const AtlasCell& c) {
  CellAssessment a;
  if (c.substrate_batch && c.baseline_batch) {
    a.crossover = crossover(*c.substrate_batch, *c.baseline_batch);
    if (std::isfinite(c.batch_size)) a.batch_wins = a.crossover->wins_at(c.batch_size);
  }
  if (!c.applicable) {
    a.verdict = Verdict::inapplicable;
    a.ratio = 0;
    return a;
  }
  if (c.substrate) {
    a.missing_substrate = c.substrate->missing();
    if (c.substrate->total() > 0) a.core_share = c.substrate->core_share();
  }
  if (c.baseline) a.missing_baseline = c.baseline->missing();
  bool core_only_unsettled = false;
  if (c.substrate && c.baseline && c.substrate->total() > 0 && c.baseline->total() > 0) {
    a.ratio = c.baseline->total() / c.substrate->total();
    a.from_accounts = true;
    a.boundary_complete = a.missing_substrate.empty() && a.missing_baseline.empty();
    a.declared_only = c.substrate->declared_share() == 1.0 && c.baseline->declared_share() == 1.0;
  } else if (c.reported) {
    if (!(c.reported->value > 0) || !std::isfinite(c.reported->value)) throw std::invalid_argument("physical_computing::computer::assess: a positive, finite reported ratio");
    a.declared_only = c.reported->basis == Basis::declared;
    if (c.reported->scope == RatioScope::whole_boundary) {
      a.ratio = c.reported->value;
    } else {
      a.core_share_needed = c.reported->value > 1 ? 1.0 / c.reported->value : std::numeric_limits<double>::quiet_NaN();
      if (c.substrate && std::isfinite(a.core_share) && a.core_share > 0) {
        a.ratio = whole_boundary_ratio(c.reported->value, a.core_share);
      } else {
        a.ratio = c.reported->value;  // an upper bound on the whole-boundary ratio
        core_only_unsettled = c.reported->value > 1;
      }
    }
  } else {
    return a;  // unknown
  }
  const bool has_ceiling = std::isfinite(c.latency_ceiling);
  const bool latency_known = !has_ceiling || std::isfinite(c.latency);
  if (a.ratio > 1) {
    if (core_only_unsettled) a.verdict = Verdict::unsettled;
    else if (!latency_known) a.verdict = Verdict::unknown;
    else if (has_ceiling && !(c.latency <= c.latency_ceiling)) a.verdict = Verdict::latency_missed;
    else a.verdict = Verdict::win;
  } else if (a.ratio == 1) {
    a.verdict = Verdict::tie;
  } else {
    a.verdict = Verdict::loss;
  }
  if (a.verdict == Verdict::win) a.margin = a.ratio;
  else if (a.verdict == Verdict::loss) a.margin = 1.0 / a.ratio;
  else if (a.verdict == Verdict::tie) a.margin = 1.0;
  return a;
}

class Atlas {
 public:
  Atlas(std::vector<std::string> substrate_names, std::vector<std::string> workload_names)
      : sub_(std::move(substrate_names)), work_(std::move(workload_names)), cells_(sub_.size() * work_.size()) {
    if (sub_.empty() || work_.empty()) throw std::invalid_argument("physical_computing::computer::Atlas: at least one substrate and one workload");
  }
  std::size_t substrates() const { return sub_.size(); }
  std::size_t workloads() const { return work_.size(); }
  const std::string& substrate(std::size_t k) const { return sub_.at(k); }
  const std::string& workload(std::size_t m) const { return work_.at(m); }
  AtlasCell& at(std::size_t k, std::size_t m) { return cells_.at(index(k, m)); }
  const AtlasCell& at(std::size_t k, std::size_t m) const { return cells_.at(index(k, m)); }
  CellAssessment assess(std::size_t k, std::size_t m) const { return computer::assess(at(k, m)); }

  struct Tally {
    int win = 0, tie = 0, loss = 0, latency_missed = 0, unsettled = 0, inapplicable = 0, unknown = 0;
    int from_accounts = 0, boundary_complete = 0, declared_only = 0;
  };
  Tally tally() const {
    Tally t;
    for (std::size_t k = 0; k < substrates(); k++)
      for (std::size_t m = 0; m < workloads(); m++) {
        const auto a = assess(k, m);
        switch (a.verdict) {
          case Verdict::win: t.win++; break;
          case Verdict::tie: t.tie++; break;
          case Verdict::loss: t.loss++; break;
          case Verdict::latency_missed: t.latency_missed++; break;
          case Verdict::unsettled: t.unsettled++; break;
          case Verdict::inapplicable: t.inapplicable++; break;
          case Verdict::unknown: t.unknown++; break;
        }
        t.from_accounts += a.from_accounts;
        t.boundary_complete += a.boundary_complete;
        t.declared_only += a.declared_only;
      }
    return t;
  }

  // The substrates that win workload m, and the workloads substrate k wins.
  std::vector<std::size_t> winners(std::size_t m) const {
    std::vector<std::size_t> out;
    for (std::size_t k = 0; k < substrates(); k++)
      if (assess(k, m).verdict == Verdict::win) out.push_back(k);
    return out;
  }
  std::vector<std::size_t> wins_of(std::size_t k) const {
    std::vector<std::size_t> out;
    for (std::size_t m = 0; m < workloads(); m++)
      if (assess(k, m).verdict == Verdict::win) out.push_back(m);
    return out;
  }
  // The substrates that win every workload: a universal replacement of the baseline.
  std::vector<std::size_t> universal() const {
    std::vector<std::size_t> out;
    for (std::size_t k = 0; k < substrates(); k++)
      if (wins_of(k).size() == workloads()) out.push_back(k);
    return out;
  }

  // The ratio a margin reads: inapplicable cells 0; a cell with no ratio stops the computation.
  double ratio(std::size_t k, std::size_t m) const {
    const auto a = assess(k, m);
    if (!std::isfinite(a.ratio)) throw std::domain_error("physical_computing::computer::Atlas: a cell whose ratio is unknown");
    return a.ratio;
  }
  // u* = 1 / max_k min_m R_{k,m}: the largest uniform factor in the substrates' favour under which no substrate
  // wins every workload (at u = u* the best row's least ratio reaches a tie, not a win). Ignores latency.
  double no_universal_margin() const {
    double best = 0;
    for (std::size_t k = 0; k < substrates(); k++) {
      double least = std::numeric_limits<double>::infinity();
      for (std::size_t m = 0; m < workloads(); m++) least = std::min(least, ratio(k, m));
      best = std::max(best, least);
    }
    return best > 0 ? 1.0 / best : std::numeric_limits<double>::infinity();
  }
  // 1 over the j-th smallest ratio of row k: the largest factor in k's favour under which k still loses strictly on
  // at least j workloads (j counted from 1).
  double loss_margin(std::size_t k, std::size_t j) const {
    if (j < 1 || j > workloads()) throw std::invalid_argument("physical_computing::computer::Atlas::loss_margin: 1 ≤ j ≤ workloads");
    std::vector<double> row;
    for (std::size_t m = 0; m < workloads(); m++) row.push_back(ratio(k, m));
    std::sort(row.begin(), row.end());
    return row[j - 1] > 0 ? 1.0 / row[j - 1] : std::numeric_limits<double>::infinity();
  }

  // The substrates of greatest ratio on workload m (all, in a tie), and the distinct champions of all workloads.
  std::vector<std::size_t> champions(std::size_t m) const {
    double best = -1;
    for (std::size_t k = 0; k < substrates(); k++) best = std::max(best, ratio(k, m));
    std::vector<std::size_t> out;
    for (std::size_t k = 0; k < substrates(); k++)
      if (ratio(k, m) == best) out.push_back(k);
    return out;
  }
  std::vector<std::size_t> champion_set() const {
    std::vector<std::size_t> out;
    for (std::size_t m = 0; m < workloads(); m++)
      for (std::size_t k : champions(m))
        if (std::find(out.begin(), out.end(), k) == out.end()) out.push_back(k);
    std::sort(out.begin(), out.end());
    return out;
  }

  // Whether a set of substrates covers every workload (some member wins each).
  bool covers(const std::vector<std::size_t>& set) const {
    for (std::size_t m = 0; m < workloads(); m++) {
      bool won = false;
      for (std::size_t k : set) won = won || assess(k, m).verdict == Verdict::win;
      if (!won) return false;
    }
    return true;
  }
  // Every cover of the least size, by exhaustive search in increasing size up to max_size; none found: empty.
  std::vector<std::vector<std::size_t>> minimum_covers(std::size_t max_size) const {
    if (substrates() > 24) throw std::invalid_argument("physical_computing::computer::Atlas::minimum_covers: exhaustive search over at most 24 substrates");
    std::vector<std::uint32_t> wins(substrates(), 0);  // bit m set when k wins m
    if (workloads() > 32) throw std::invalid_argument("physical_computing::computer::Atlas::minimum_covers: at most 32 workloads");
    for (std::size_t k = 0; k < substrates(); k++)
      for (std::size_t m : wins_of(k)) wins[k] |= std::uint32_t{1} << m;
    const std::uint32_t all = workloads() == 32 ? ~std::uint32_t{0} : (std::uint32_t{1} << workloads()) - 1;
    std::vector<std::vector<std::size_t>> found;
    for (std::size_t size = 1; size <= std::min(max_size, substrates()) && found.empty(); size++) {
      std::vector<std::size_t> pick(size);
      for (std::size_t i = 0; i < size; i++) pick[i] = i;
      while (true) {
        std::uint32_t u = 0;
        for (std::size_t k : pick) u |= wins[k];
        if (u == all) found.push_back(pick);
        // the next combination in lexicographic order
        std::size_t i = size;
        while (i > 0 && pick[i - 1] == substrates() - size + i - 1) i--;
        if (i == 0) break;
        pick[i - 1]++;
        for (std::size_t j = i; j < size; j++) pick[j] = pick[j - 1] + 1;
      }
    }
    return found;
  }

 private:
  std::size_t index(std::size_t k, std::size_t m) const {
    if (k >= sub_.size() || m >= work_.size()) throw std::out_of_range("physical_computing::computer::Atlas: no such cell");
    return k * work_.size() + m;
  }
  std::vector<std::string> sub_, work_;
  std::vector<AtlasCell> cells_;
};

// ---- Pareto frontiers over minimised objectives ----

inline bool dominates(const std::vector<double>& a, const std::vector<double>& b) {
  if (a.size() != b.size() || a.empty()) throw std::invalid_argument("physical_computing::computer::dominates: points of one positive dimension");
  bool strictly = false;
  for (std::size_t i = 0; i < a.size(); i++) {
    if (std::isnan(a[i]) || std::isnan(b[i])) throw std::invalid_argument("physical_computing::computer::dominates: no NaN objective");
    if (a[i] > b[i]) return false;
    strictly = strictly || a[i] < b[i];
  }
  return strictly;
}

// The indices of the points no other point dominates (duplicates are all kept: neither dominates the other).
inline std::vector<std::size_t> non_dominated(const std::vector<std::vector<double>>& points) {
  std::vector<std::size_t> out;
  for (std::size_t i = 0; i < points.size(); i++) {
    bool dominated = false;
    for (std::size_t j = 0; j < points.size() && !dominated; j++) dominated = j != i && dominates(points[j], points[i]);
    if (!dominated) out.push_back(i);
  }
  return out;
}

// For each objective, the index of the point that alone attains its minimum, if one does (sorted, distinct).
inline std::vector<std::size_t> axis_minimisers(const std::vector<std::vector<double>>& points) {
  std::vector<std::size_t> out;
  if (points.empty()) return out;
  const std::size_t d = points.front().size();
  for (std::size_t axis = 0; axis < d; axis++) {
    double least = std::numeric_limits<double>::infinity();
    std::size_t who = 0, count = 0;
    for (std::size_t i = 0; i < points.size(); i++) {
      if (points[i].size() != d) throw std::invalid_argument("physical_computing::computer::axis_minimisers: points of one dimension");
      if (points[i][axis] < least) { least = points[i][axis]; who = i; count = 1; }
      else if (points[i][axis] == least) count++;
    }
    if (count == 1 && std::find(out.begin(), out.end(), who) == out.end()) out.push_back(who);
  }
  std::sort(out.begin(), out.end());
  return out;
}

// ---- The precision crossover of an analogue amplitude and a digital multiply-accumulate ----

struct PrecisionCosts {
  double thermal = 0;     // A = c_th k_B T_eff, J, multiplying 4^b
  double conversion = 0;  // B, J per conversion step, multiplying 2^b
  double alu = 0;         // C, J, multiplying b²
  double memory = 0;      // M, J per operand bit, multiplying b
};

inline double analogue_energy(const PrecisionCosts& c, double bits) { return c.thermal * std::pow(4.0, bits) + c.conversion * std::pow(2.0, bits); }
inline double digital_energy(const PrecisionCosts& c, double bits) { return c.alu * bits * bits + c.memory * bits; }

// The interval of effective bits [cheaper_from, cheaper_until] within [b_lo, b_hi] where the analogue side costs
// less (h < 0); empty when it never does there. cheaper_until is the lemma's b_cross when the interval starts at b_lo.
struct PrecisionCrossover {
  bool analogue_ever_cheaper = false;
  double cheaper_from = std::numeric_limits<double>::quiet_NaN(), cheaper_until = std::numeric_limits<double>::quiet_NaN();
  double h_minimiser = 0, h_minimum = 0;  // where h = ln E_a − ln E_d is least on [b_lo, b_hi], and its value
};

inline PrecisionCrossover precision_crossover(const PrecisionCosts& c, double b_lo = 1.0, double b_hi = 128.0) {
  if (!(c.thermal >= 0 && c.conversion >= 0 && c.alu >= 0 && c.memory >= 0) || !(c.thermal + c.conversion > 0) || !(c.alu + c.memory > 0))
    throw std::invalid_argument("physical_computing::computer::precision_crossover: non-negative coefficients, each side positive");
  if (!(0 < b_lo && b_lo < b_hi)) throw std::invalid_argument("physical_computing::computer::precision_crossover: 0 < b_lo < b_hi");
  auto h = [&](double b) { return std::log(analogue_energy(c, b)) - std::log(digital_energy(c, b)); };
  PrecisionCrossover r;
  const auto mn = calx::optimisation::brent_minimise(h, b_lo, b_hi, 1e-12);
  // the endpoints too: a convex h on a closed interval may be least at an end
  r.h_minimiser = mn.x;
  r.h_minimum = mn.f;
  if (h(b_lo) < r.h_minimum) { r.h_minimiser = b_lo; r.h_minimum = h(b_lo); }
  if (h(b_hi) < r.h_minimum) { r.h_minimiser = b_hi; r.h_minimum = h(b_hi); }
  if (!(r.h_minimum < 0)) return r;
  r.analogue_ever_cheaper = true;
  r.cheaper_from = h(b_lo) < 0 ? b_lo : calx::solvers::brent(h, b_lo, r.h_minimiser, 1e-13).x;
  r.cheaper_until = h(b_hi) < 0 ? b_hi : calx::solvers::brent(h, r.h_minimiser, b_hi, 1e-13).x;
  return r;
}

}  // namespace physical_computing::computer
