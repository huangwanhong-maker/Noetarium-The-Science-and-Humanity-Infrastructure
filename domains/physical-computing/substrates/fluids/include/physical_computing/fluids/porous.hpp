// A porous medium as a network of pore throats, and the capillary memory of its ink-bottle pores
// (substrates/fluids/README.md; _additions-monograph-fluids.md).
//
// The monograph's chapter 22 (porous, Darcy, granular and watershed metric memory) treats a porous medium as a
// computer in two ways: its steady flow as a conductance computed by the medium (Darcy's law as the homogenised
// Stokes flow), and its unsaturated pores as a non-volatile memory (capillary hysteresis as a Preisach operator).
// Both are written here at the least fidelity that shows the mechanism; the adaptive law by which conduits grow with
// their flow (Physarum, Tero et al. 2007) is physis's (discretisation/adaptive_networks.hpp) and is not repeated.
//
// The pore network. Throats on the bonds of a square lattice, each a tube of radius r and length ℓ carrying a slow
// flow with Hagen–Poiseuille's conductance g = π r⁴/(8 μ ℓ); the flow between two bus bars at a pressure difference
// Δp is Q = G Δp, G from Kirchhoff's laws (physis's solve_kirchhoff), which is Darcy's law for the network. Radii are
// lognormal (ln r with standard deviation s, so ln g with 4s), and a fraction 1 − p of throats may be closed. The
// lattice is the self-dual one: n columns and n + 1 rows of nodes with a bus bar joined to each end of every row, so
// that its planar dual, with the dual's terminals at the top and the bottom, is the same lattice turned through a
// right angle (SelfDualLattice::dual maps each bond to the bond its dual becomes). Three exact consequences follow on
// every finite lattice, not only in the limit: G(g) G(g*) = 1 for the dual conductances g*_{e*} = 1/g_e (the
// two-terminal duality of planar networks); hence for any law of ln g symmetric about ln g₀ the median of G is g₀ and
// the mean of ln G is ln g₀ (Matheron's geometric mean, the Keller–Dykhne theorem for two phases); and of an open
// S–T path and a closed top–bottom dual path exactly one exists, so at p = 1/2 the medium crosses with probability
// exactly 1/2 (bond percolation's threshold on the square lattice, Kesten 1980). Rayleigh's monotonicity bounds each
// configuration between its rows in parallel (vertical bonds cut) and its columns in series (vertical bonds shorted);
// the effective-medium approximation (Kirkpatrick 1973) is given for comparison.
//
// Capillary memory. An ink-bottle pore, a body of radius r_b behind a throat of radius r_t < r_b, fills when the
// matric head ψ rises to the body's Young–Laplace head α = −2γ cos ϑ_a/(ρ g r_b) and drains when it falls to the
// throat's β = −2γ cos ϑ_r/(ρ g r_t) < α (advancing and receding contact angles ϑ_a ≥ ϑ_r); between the two it holds.
// The water held is a Preisach operator of the head's history (Mayergoyz 1991; the monograph's definition of the
// capillary Preisach functional): it keeps the alternating extrema that have not been wiped out, returns to the same
// state when a sub-loop returns to its start, and a steady loop between ψ_lo and ψ_hi dissipates
// ρ g ∮ ψ dV = ρ g Σ (α − β) V over the pores with ψ_lo ≤ β < α ≤ ψ_hi (Haines jumps). The first traversal of a loop
// from an arbitrary state is not closed: the pores with β < ψ_lo ≤ α ≤ ψ_hi that were empty fill and stay full.
//
// Limits: quasi-static flow and switching (no dynamics of the meniscus, no film flow, no trapping of air); pores do
// not interact (a body drains only through its own throat, not through its neighbours: no pore-network invasion
// percolation); two dimensions for the flow network; lognormal radii.
//
// Provisional (to move to physis): SelfDualLattice and the Preisach operator of relays (PreisachRelays) are general
// and name no porous medium; the effective-medium formula likewise.
//
// Checks: substrates/fluids/tests/check_porous.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <calx/random/stream.hpp>

#include <physis/discretisation/kirchhoff.hpp>

#include <physical_computing/fluids/fluid.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::fluids {

// ---- geometry: the self-dual square lattice (provisional: to move to physis) ---------------------------------------------
// Nodes: S = 0, T = 1, and v(i, j) = 2 + (j − 1) n + (i − 1) for columns i = 1..n and rows j = 1..n + 1.
// Bonds: H(c, j), c = 0..n, j = 1..n + 1, joining column c to c + 1 in row j (column 0 is S, column n + 1 is T), at
// index (j − 1)(n + 1) + c; then V(i, j), i = 1..n, j = 1..n, joining rows j and j + 1 in column i, at index
// (n + 1)² + (j − 1) n + (i − 1).
class SelfDualLattice {
 public:
  explicit SelfDualLattice(std::size_t n) : n_(n) {
    if (n < 1) throw std::invalid_argument("physical_computing::fluids::SelfDualLattice: at least one column");
  }
  std::size_t n() const { return n_; }
  std::size_t nodes() const { return 2 + n_ * (n_ + 1); }
  std::size_t bonds() const { return (n_ + 1) * (n_ + 1) + n_ * n_; }
  std::size_t horizontal(std::size_t c, std::size_t j) const { return (j - 1) * (n_ + 1) + c; }
  std::size_t vertical(std::size_t i, std::size_t j) const { return (n_ + 1) * (n_ + 1) + (j - 1) * n_ + (i - 1); }
  bool is_horizontal(std::size_t e) const { return e < (n_ + 1) * (n_ + 1); }
  std::size_t node(std::size_t i, std::size_t j) const {  // i = 0 is S, i = n + 1 is T
    if (i == 0) return 0;
    if (i == n_ + 1) return 1;
    return 2 + (j - 1) * n_ + (i - 1);
  }
  std::pair<std::size_t, std::size_t> ends(std::size_t e) const {
    if (is_horizontal(e)) {
      const std::size_t c = e % (n_ + 1), j = e / (n_ + 1) + 1;
      return {node(c, j), node(c + 1, j)};
    }
    const std::size_t f = e - (n_ + 1) * (n_ + 1), i = f % n_ + 1, j = f / n_ + 1;
    return {node(i, j), node(i, j + 1)};
  }
  // The bond that e's dual becomes when the dual (its terminals at the top and the bottom) is turned onto this lattice:
  // H(c, j) ↦ H(n + 1 − j, c + 1), V(i, j) ↦ V(n + 1 − j, i).
  std::size_t dual(std::size_t e) const {
    if (is_horizontal(e)) {
      const std::size_t c = e % (n_ + 1), j = e / (n_ + 1) + 1;
      return horizontal(n_ + 1 - j, c + 1);
    }
    const std::size_t f = e - (n_ + 1) * (n_ + 1), i = f % n_ + 1, j = f / n_ + 1;
    return vertical(n_ + 1 - j, i);
  }
  // The dual conductances g*_{e*} = scale / g_e, and the dual of a set of open bonds (open* = closed).
  std::vector<double> dual_conductances(const std::vector<double>& g, double scale = 1) const {
    check(g.size());
    std::vector<double> d(g.size());
    for (std::size_t e = 0; e < g.size(); e++) d[dual(e)] = scale / g[e];
    return d;
  }
  std::vector<char> dual_open(const std::vector<char>& open) const {
    check(open.size());
    std::vector<char> d(open.size());
    for (std::size_t e = 0; e < open.size(); e++) d[dual(e)] = open[e] ? 0 : 1;
    return d;
  }

  // The conductance between S and T (physis's Kirchhoff solution); a uniform lattice of g gives g.
  double conductance(const std::vector<double>& g) const {
    check(g.size());
    physis::discretisation::ConductanceNetwork net;
    net.vertices = nodes();
    for (std::size_t e = 0; e < g.size(); e++) {
      if (!(g[e] > 0)) throw std::invalid_argument("physical_computing::fluids::SelfDualLattice::conductance: positive conductances (use the open set for closed bonds)");
      const auto [a, b] = ends(e);
      net.add(a, b, g[e]);
    }
    return physis::discretisation::effective_conductance(net, 0, 1);
  }
  // With closed bonds: the cluster of S, solved alone; zero when it does not reach T.
  double conductance(const std::vector<double>& g, const std::vector<char>& open) const {
    check(g.size()), check(open.size());
    const auto cluster = reach(open);
    if (!cluster[1]) return 0;
    std::vector<std::size_t> index(nodes(), 0);
    std::size_t m = 0;
    for (std::size_t v = 0; v < nodes(); v++)
      if (cluster[v]) index[v] = m++;
    physis::discretisation::ConductanceNetwork net;
    net.vertices = m;
    for (std::size_t e = 0; e < g.size(); e++) {
      const auto [a, b] = ends(e);
      if (open[e] && cluster[a]) net.add(index[a], index[b], g[e]);
    }
    return physis::discretisation::effective_conductance(net, index[0], index[1]);
  }
  // Whether the open bonds join S to T.
  bool crosses(const std::vector<char>& open) const { return reach(open)[1] != 0; }

  // Rayleigh's bounds for one configuration: vertical bonds cut (rows in parallel, each a series of its n + 1 bonds)
  // and vertical bonds shorted (columns of bonds in parallel, the n + 1 columns in series).
  std::pair<double, double> rayleigh_bounds(const std::vector<double>& g) const {
    check(g.size());
    double lower = 0, inverse_upper = 0;
    for (std::size_t j = 1; j <= n_ + 1; j++) {
      double resistance = 0;
      for (std::size_t c = 0; c <= n_; c++) resistance += 1 / g[horizontal(c, j)];
      lower += 1 / resistance;
    }
    for (std::size_t c = 0; c <= n_; c++) {
      double column = 0;
      for (std::size_t j = 1; j <= n_ + 1; j++) column += g[horizontal(c, j)];
      inverse_upper += 1 / column;
    }
    return {lower, 1 / inverse_upper};
  }

 private:
  void check(std::size_t size) const {
    if (size != bonds()) throw std::invalid_argument("physical_computing::fluids::SelfDualLattice: one value per bond");
  }
  std::vector<char> reach(const std::vector<char>& open) const {  // a breadth-first search from S over open bonds
    std::vector<std::vector<std::size_t>> adjacent(nodes());
    for (std::size_t e = 0; e < bonds(); e++)
      if (open[e]) {
        const auto [a, b] = ends(e);
        adjacent[a].push_back(b), adjacent[b].push_back(a);
      }
    std::vector<char> seen(nodes(), 0);
    std::vector<std::size_t> queue{0};
    seen[0] = 1;
    for (std::size_t k = 0; k < queue.size(); k++)
      for (auto w : adjacent[queue[k]])
        if (!seen[w]) seen[w] = 1, queue.push_back(w);
    return seen;
  }

  std::size_t n_;
};

// The effective-medium conductance of a square bond lattice whose bonds are g1 with probability p and g2 otherwise
// (Kirkpatrick 1973): the positive root of σ² − (2p − 1)(g1 − g2) σ − g1 g2 = 0; (2p − 1) g1 above p = 1/2 when g2 = 0,
// √(g1 g2) at p = 1/2. Provisional: to move to physis.
inline double effective_medium_conductance(double p, double g1, double g2) {
  if (!(p >= 0 && p <= 1) || !(g1 >= 0) || !(g2 >= 0)) throw std::invalid_argument("physical_computing::fluids::effective_medium_conductance: p in [0, 1], non-negative conductances");
  const double b = (2 * p - 1) * (g1 - g2);
  return 0.5 * (b + std::sqrt(b * b + 4 * g1 * g2));
}

// Hagen–Poiseuille: the conductance of a tube, m³ s⁻¹ Pa⁻¹.
inline double hagen_poiseuille(double radius, double length, double viscosity) {
  if (!(radius > 0) || !(length > 0) || !(viscosity > 0)) throw std::invalid_argument("physical_computing::fluids::hagen_poiseuille: positive radius, length and viscosity");
  return std::numbers::pi * std::pow(radius, 4) / (8 * viscosity * length);
}

// Young–Laplace: the matric head (m of water, negative) at which a meniscus of radius r stands.
inline double young_laplace_head(double radius, double surface_tension, double cos_contact, double density, double gravity) {
  if (!(radius > 0)) throw std::invalid_argument("physical_computing::fluids::young_laplace_head: a positive radius");
  return -2 * surface_tension * cos_contact / (density * gravity * radius);
}

// ---- the pore network --------------------------------------------------------------------------------------------------
class PoreNetwork {
 public:
  struct Parameters {
    std::size_t columns = 16;        // n: n columns and n + 1 rows of nodes
    double median_radius = 10e-6;    // m
    double radius_spread = 0.25;     // s, the standard deviation of ln r
    double throat_length = 100e-6;   // m
    double viscosity = 1.0e-3;       // Pa s (water near 20 °C)
    double open_fraction = 1;        // p
    std::uint64_t seed = 0;
  };

  PoreNetwork() : PoreNetwork(Parameters{}) {}
  explicit PoreNetwork(Parameters p) : p_(p), lattice_(p.columns) {
    if (!(p_.radius_spread >= 0) || !(p_.open_fraction >= 0 && p_.open_fraction <= 1)) throw std::invalid_argument("physical_computing::fluids::PoreNetwork: s ≥ 0 and p in [0, 1]");
    calx::random::Stream rng(p_.seed, 0x9055u, 0, 0);
    radius_.resize(lattice_.bonds()), open_.resize(lattice_.bonds());
    for (std::size_t e = 0; e < radius_.size(); e++) {
      radius_[e] = p_.median_radius * std::exp(p_.radius_spread * rng.normal());
      open_[e] = rng.uniform() < p_.open_fraction ? 1 : 0;
    }
  }

  const Parameters& parameters() const { return p_; }
  const SelfDualLattice& lattice() const { return lattice_; }
  const std::vector<double>& radii() const { return radius_; }
  const std::vector<char>& open() const { return open_; }
  std::vector<double> conductances() const {
    std::vector<double> g(radius_.size());
    for (std::size_t e = 0; e < g.size(); e++) g[e] = hagen_poiseuille(radius_[e], p_.throat_length, p_.viscosity);
    return g;
  }
  // The geometric mean of the throats' conductances, the median of G by duality when every throat is open.
  double geometric_conductance() const { return hagen_poiseuille(p_.median_radius, p_.throat_length, p_.viscosity); }
  // G, m³ s⁻¹ Pa⁻¹ between the bus bars (Darcy's law for the network: Q = G Δp).
  double conductance() const { return lattice_.conductance(conductances(), open_); }
  double flow(double pressure_difference) const { return conductance() * pressure_difference; }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "pore network";
    d.accepts = {tasks::Kind::function};
    d.inputs = {{"pressure difference between the bus bars", "Pa"}};
    d.outputs = {{"volume flow", "m^3 s^-1"}};
    d.time_scale = 0;  // steady flow
    d.materials.materials = {{"water", "the fluid"}, {"a porous solid", "the throats' walls (unspecified)"}};
    d.model = "Hagen-Poiseuille throats on the self-dual square lattice, solved by Kirchhoff's laws (physis); lognormal radii, a fraction of throats closed";
    d.limits = {"steady Stokes flow in each throat", "two dimensions", "throats independent of one another"};
    return d;
  }

 private:
  Parameters p_;
  SelfDualLattice lattice_;
  std::vector<double> radius_;
  std::vector<char> open_;
};

// ---- the Preisach operator (provisional: to move to physis) -----------------------------------------------------------
class PreisachRelays {
 public:
  struct Relay {
    double up = 0, down = 0;  // on when the input reaches up, off when it falls to down; up > down
    double weight = 0;        // ≥ 0
  };
  explicit PreisachRelays(std::vector<Relay> relays) : relays_(std::move(relays)), on_(relays_.size(), 0) {
    for (const auto& r : relays_)
      if (!(r.up > r.down) || !(r.weight >= 0)) throw std::invalid_argument("physical_computing::fluids::PreisachRelays: up > down and non-negative weights");
  }
  const std::vector<Relay>& relays() const { return relays_; }
  const std::vector<char>& state() const { return on_; }
  void set_all(bool on) { std::fill(on_.begin(), on_.end(), on ? 1 : 0); }
  // Move the input to x monotonically from where it stands (the operator is rate-independent: only the end matters).
  void apply(double x) {
    for (std::size_t k = 0; k < relays_.size(); k++) {
      if (x >= relays_[k].up) on_[k] = 1;
      else if (x <= relays_[k].down) on_[k] = 0;
    }
  }
  double output() const {
    double s = 0;
    for (std::size_t k = 0; k < relays_.size(); k++)
      if (on_[k]) s += relays_[k].weight;
    return s;
  }
  // ∮ x d(output) around the steady loop lo → hi → lo: Σ (up − down) w over the relays with lo ≤ down < up ≤ hi.
  double loop_work(double lo, double hi) const {
    double s = 0;
    for (const auto& r : relays_)
      if (r.down >= lo && r.up <= hi) s += (r.up - r.down) * r.weight;
    return s;
  }

 private:
  std::vector<Relay> relays_;
  std::vector<char> on_;
};

// ---- ink-bottle pores --------------------------------------------------------------------------------------------------
class InkBottlePores {
 public:
  struct Parameters {
    std::size_t pores = 2000;
    double median_throat = 1.0e-6;   // m
    double throat_spread = 0.5;      // the standard deviation of ln r_t
    double body_ratio_min = 1.5;     // r_b / r_t, uniform in [min, max]
    double body_ratio_max = 3.0;
    double surface_tension = 0.072;  // N/m, water and air near 20 °C
    double advancing_angle = 0.0;    // rad
    double receding_angle = 0.0;     // rad
    double density = 998.0;          // kg/m³
    std::uint64_t seed = 0;
  };

  InkBottlePores() : InkBottlePores(Parameters{}) {}
  explicit InkBottlePores(Parameters p) : p_(p), relays_(build(p)) {}

  const Parameters& parameters() const { return p_; }
  PreisachRelays& relays() { return relays_; }
  const PreisachRelays& relays() const { return relays_; }
  double gravity() const { return standard_gravity; }
  void drain() { relays_.set_all(false); }
  void apply(double head) { relays_.apply(head); }  // matric head, m (negative)
  double water() const { return relays_.output(); }  // m³ held
  double pore_volume() const {
    double s = 0;
    for (const auto& r : relays_.relays()) s += r.weight;
    return s;
  }
  // The heat of Haines jumps in a steady loop between two heads, J: ρ g ∮ ψ dV.
  double loop_dissipation(double lo, double hi) const { return p_.density * gravity() * relays_.loop_work(lo, hi); }
  // An estimate of the interfacial barrier that holds a meniscus at a throat, γ π (r_b² − r_t²), for comparison with kT.
  static double neck_barrier(double body, double throat, double surface_tension) { return surface_tension * std::numbers::pi * (body * body - throat * throat); }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "ink-bottle pores";
    d.accepts = {tasks::Kind::phenomenon};
    d.inputs = {{"matric head", "m of water"}};
    d.outputs = {{"water held", "m^3"}};
    d.time_scale = 0;  // quasi-static
    d.materials.materials = {{"water", "the wetting fluid"}, {"air", "the non-wetting fluid"}, {"a porous solid", "the pores' walls (unspecified)"}};
    d.model = "independent ink-bottle pores switching at Young-Laplace heads, a Preisach operator (Mayergoyz 1991)";
    d.limits = {"quasi-static", "pores independent (no invasion through neighbours)", "no trapped air, no films"};
    return d;
  }

 private:
  static PreisachRelays build(const Parameters& p) {
    if (p.pores == 0 || !(p.median_throat > 0) || !(p.body_ratio_min > 1) || !(p.body_ratio_max >= p.body_ratio_min) || !(p.advancing_angle >= p.receding_angle))
      throw std::invalid_argument("physical_computing::fluids::InkBottlePores: pores, a positive throat, bodies wider than throats, ϑ_a ≥ ϑ_r");
    calx::random::Stream rng(p.seed, 0x1B07u, 0, 0);
    const double g = standard_gravity;
    std::vector<PreisachRelays::Relay> r(p.pores);
    for (auto& x : r) {
      const double rt = p.median_throat * std::exp(p.throat_spread * rng.normal()), rb = rt * rng.uniform(p.body_ratio_min, p.body_ratio_max);
      x.up = young_laplace_head(rb, p.surface_tension, std::cos(p.advancing_angle), p.density, g);
      x.down = young_laplace_head(rt, p.surface_tension, std::cos(p.receding_angle), p.density, g);
      x.weight = 4.0 / 3.0 * std::numbers::pi * rb * rb * rb;
    }
    return PreisachRelays(std::move(r));
  }

  Parameters p_;
  PreisachRelays relays_;
};

}  // namespace physical_computing::fluids
