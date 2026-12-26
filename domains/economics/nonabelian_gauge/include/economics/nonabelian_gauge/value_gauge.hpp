// Non-Abelian Multi-Commodity Value Gauge Theory & Hodge-Schnakenberg Value Circulation
// (`economics::nonabelian_gauge`, completing `domains/economics/theory/value-in-space-and-time.md` §2
// and `report-multiscale-global-value-circulation`).
//
// Pure header-only C++20; zero file, console, or network I/O.
//
// Lifts economics::transfer from Abelian R_{>0} scalar transport to GL^+(k, R) multi-commodity /
// multi-currency matrix transport U_e on a transfer 2-complex:
//   - Basepoint-conjugation-invariant Wilson loops Tr(W(gamma)) & det(W(gamma)),
//   - Order-dependent conversion commutator ||U_b U_a - U_a U_b||_F (nonzero even when det W = 1),
//   - Exact k = 1 reduction to Abelian loop deficits delta(gamma) = -ln lambda(gamma),
//   - Discrete Yang-Mills arbitrage action S_YM and Rung-4 cycle-holonomy fault localization,
//   - Hodge-Schnakenberg non-equilibrium value circulation & TUR precision lower bound,
//   - Direct semantic lift into phainein::rosetta 17-fiber IndProMCFState.

#pragma once

#include <economics/circulation/flows.hpp>
#include <economics/transfer/network.hpp>
#include <klimax/stochastic_thermo.hpp>
#include <phainein/rosetta/generativity_four.hpp>
#include <ploke/sheaf_gauge.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace economics::nonabelian_gauge {

using Matrix = ploke::sheaf_gauge::DenseMat;

struct CommodityLeg {
  std::size_t from = 0;
  std::size_t to = 0;
  Matrix transport;      // k x k positive conversion / exchange matrix U_e in GL(k, R)
  double flow = 0.0;     // gross value flow along leg
  double conductance = 1.0;
};

struct ArbitrageFace {
  std::vector<ploke::sheaf_gauge::OrientedStep> boundary;
  double weight = 1.0;
};

struct MultiCommodityNetwork {
  std::vector<std::string> positions;
  std::size_t n_commodities = 2;
  std::vector<CommodityLeg> legs;
  std::vector<ArbitrageFace> faces;

  ploke::sheaf_gauge::NonAbelianGaugeField to_gauge_field() const {
    ploke::sheaf_gauge::NonAbelianGaugeField G;
    G.vertices = positions.size();
    G.rank = n_commodities;
    for (const auto& l : legs) {
      if (l.from >= positions.size() || l.to >= positions.size()) {
        throw std::invalid_argument("MultiCommodityNetwork: leg endpoint out of range");
      }
      if (l.transport.size() != n_commodities) {
        throw std::invalid_argument("MultiCommodityNetwork: transport matrix size != n_commodities");
      }
      G.edges.push_back({l.from, l.to, l.transport});
    }
    for (const auto& f : faces) {
      G.faces.push_back({f.boundary, f.weight});
    }
    return G;
  }

  // Collapse to Abelian R_{>0} transfer network via scalar determinant det(U_e)^{1/k}.
  economics::TransferNetwork abelianized() const {
    economics::TransferNetwork N;
    N.positions = positions;
    for (const auto& l : legs) {
      const double det = std::fabs(ploke::sheaf_gauge::detail::det_and_inv(l.transport).first);
      const double scalar_ratio = std::pow(det, 1.0 / static_cast<double>(n_commodities));
      N.legs.push_back({l.from, l.to, scalar_ratio, l.flow, "abelianized"});
    }
    for (const auto& f : faces) {
      morphe::topology::Path p;
      for (const auto& s : f.boundary) p.push_back({s.edge, s.sign});
      N.faces.push_back(std::move(p));
    }
    return N;
  }
};

struct NonAbelianArbitrageReport {
  double yang_mills_trace_action = 0.0;
  double yang_mills_frob_action = 0.0;
  double max_abelian_deficit = 0.0;
  double max_nonabelian_curvature = 0.0;
  double max_pair_commutator = 0.0;  // detects order-dependent slippage even when det W == 1
  bool arbitrage_free = true;
  std::vector<ploke::sheaf_gauge::WilsonLoopInvariant> plaquettes;
  std::vector<std::size_t> frustrated_faces;
  std::vector<std::size_t> suspect_arbitrage_legs;
  double gauge_invariance_error = 0.0;  // verified under explicit non-trivial GL(k) regauging
};

inline NonAbelianArbitrageReport audit_arbitrage(const MultiCommodityNetwork& net,
                                                 double beta = 1.0,
                                                 double flat_tol = 1e-7) {
  const auto G = net.to_gauge_field();
  const auto ym = ploke::sheaf_gauge::audit_yang_mills(G, beta, flat_tol);

  NonAbelianArbitrageReport rep;
  rep.yang_mills_trace_action = ym.trace_action;
  rep.yang_mills_frob_action = ym.frob_action;
  rep.plaquettes = ym.plaquettes;
  rep.frustrated_faces = ym.frustrated_faces;
  rep.suspect_arbitrage_legs = ym.fault_suspect_edges;
  for (const auto& wl : ym.plaquettes) {
    rep.max_abelian_deficit = std::max(rep.max_abelian_deficit, std::fabs(wl.abelian_log_deficit));
    rep.max_nonabelian_curvature = std::max(rep.max_nonabelian_curvature, wl.frob_curvature);
  }
  rep.arbitrage_free = (rep.max_nonabelian_curvature <= flat_tol);

  // Compute maximum pairwise non-commutativity ||U_a U_b - U_b U_a||_F across consecutive legs.
  for (std::size_t i = 0; i < net.legs.size(); ++i) {
    for (std::size_t j = i + 1; j < net.legs.size(); ++j) {
      const auto ab = ploke::sheaf_gauge::detail::matmul(net.legs[i].transport, net.legs[j].transport);
      const auto ba = ploke::sheaf_gauge::detail::matmul(net.legs[j].transport, net.legs[i].transport);
      rep.max_pair_commutator =
          std::max(rep.max_pair_commutator, ploke::sheaf_gauge::detail::frob_diff(ab, ba));
    }
  }

  // Built-in GL(k) gauge-invariance self-verification using deterministic invertible vertex gauges.
  std::vector<Matrix> g(net.positions.size());
  for (std::size_t v = 0; v < net.positions.size(); ++v) {
    Matrix M = ploke::sheaf_gauge::detail::eye(net.n_commodities);
    for (std::size_t r = 0; r < net.n_commodities; ++r) {
      M[r][r] = 1.0 + 0.17 * static_cast<double>((v + r + 1) % 5);
      if (r + 1 < net.n_commodities) {
        M[r][r + 1] = 0.09 * static_cast<double>((v + 1) % 3) - 0.05;
      }
    }
    g[v] = std::move(M);
  }
  const auto Gp = G.regauged(g);
  double max_err = 0.0;
  for (std::size_t f = 0; f < G.faces.size(); ++f) {
    const auto wl_p = ploke::sheaf_gauge::wilson_loop(Gp, Gp.faces[f].boundary);
    max_err = std::max(max_err, std::fabs(wl_p.trace - ym.plaquettes[f].trace));
    max_err = std::max(max_err, std::fabs(wl_p.determinant - ym.plaquettes[f].determinant));
  }
  rep.gauge_invariance_error = max_err;
  return rep;
}

// Hodge-Schnakenberg Non-Equilibrium Value Circulation & TUR Precision Bound.
struct ValueThermoCirculationReport {
  economics::FlowCirculation hodge;
  economics::Pairing pairing;
  double schnakenberg_sigma = 0.0;
  double tur_Q_ring_bound = 2.0;
  double tur_min_dissipation = 0.0;
  bool circulation_drives_arbitrage = false;
};

inline ValueThermoCirculationReport analyze_value_thermo_circulation(
    const MultiCommodityNetwork& net,
    const std::vector<std::vector<double>>& payment_rate_matrix) {
  const auto ab = net.abelianized();
  economics::Cochain cond;
  for (const auto& l : net.legs) cond.push_back(l.conductance);

  ValueThermoCirculationReport rep;
  rep.hodge = economics::circulation(ab, cond);
  rep.pairing = economics::pairing(ab, cond);

  const auto sch = klimax::stochastic_thermo::analyze_markov_network(payment_rate_matrix);
  rep.schnakenberg_sigma = sch.total_entropy_production;

  // Estimate mean forward/backward turnover across active edges for unicyclic TUR benchmark.
  const std::size_t n = payment_rate_matrix.size();
  double mean_fwd = 0.0, mean_bwd = 0.0;
  std::size_t n_pairs = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const std::size_t j = (i + 1) % n;
    if (payment_rate_matrix[i][j] > 0.0 && payment_rate_matrix[j][i] > 0.0) {
      mean_fwd += payment_rate_matrix[i][j];
      mean_bwd += payment_rate_matrix[j][i];
      ++n_pairs;
    }
  }
  if (n_pairs >= 2) {
    const auto tur = klimax::stochastic_thermo::unicyclic_ring_tur(
        n_pairs, mean_fwd / static_cast<double>(n_pairs), mean_bwd / static_cast<double>(n_pairs));
    rep.tur_Q_ring_bound = tur.tur_product_Q;
    rep.tur_min_dissipation = tur.inferred_sigma_lower_bound;
  }
  rep.circulation_drives_arbitrage =
      (std::fabs(rep.pairing.local + rep.pairing.global) > 1e-9) &&
      (rep.hodge.local + rep.hodge.global > 1e-9);
  return rep;
}

// Lift a MultiCommodityNetwork directly into phainein::rosetta 17-fiber IndProMCFState.
inline phainein::rosetta::IndProMCFState lift_economy_to_rosetta(
    const std::string& id,
    const MultiCommodityNetwork& net,
    const NonAbelianArbitrageReport& arb,
    const ValueThermoCirculationReport& thermo) {
  phainein::rosetta::InfFiberVec f{};
  f[0] = std::sqrt(std::clamp(thermo.hodge.driven, 0.0, 1.0));                 // f_grad: price-driven share
  f[1] = std::tanh(arb.max_nonabelian_curvature);                              // f_hol: Yang-Mills loop curvature
  f[2] = std::tanh(arb.max_pair_commutator);                                   // f_ord: non-Abelian order slippage
  f[5] = std::tanh(static_cast<double>(net.legs.size()) /
                   std::max(1.0, static_cast<double>(net.positions.size())));  // f_deg: trade connectivity
  f[6] = std::tanh(thermo.schnakenberg_sigma);                                 // f_fish: dissipative precision
  f[7] = std::tanh(std::fabs(arb.yang_mills_trace_action));                    // f_dev: shear action
  f[9] = std::tanh(0.25 * static_cast<double>(net.n_commodities));             // f_mod: commodity rank
  f[10] = std::clamp(2.0 / std::max(2.0, thermo.tur_Q_ring_bound), 0.0, 1.0);  // f_prob: TUR efficiency
  const std::int64_t trace = static_cast<std::int64_t>(net.positions.size() + 3 * net.legs.size() +
                                                       7 * net.faces.size());
  return phainein::rosetta::encode_mcf(id, f, trace, phainein::rosetta::RegimeTier::Stochastic);
}

}  // namespace economics::nonabelian_gauge
