// Street Spin Foam, Discrete Regge-Euler Event-Spacetime Curvature, Hodge-Schnakenberg
// Street Circulation, and Cellular Sheaf of Urban Observers (`urban::spin_foam`).
//
// Realizes the user's Street Oceanography §6/§10, Street Spin Foam, and Grammar of Event
// Spacetime formalisms on top of ploke::sheaf_gauge and klimax::stochastic_thermo.
//
// Pure header-only C++20; zero file, console, or network I/O.

#pragma once

#include <klimax/stochastic_thermo.hpp>
#include <morphe/topology/cw_complex.hpp>
#include <physis/discretisation/hodge.hpp>
#include <ploke/sheaf_gauge.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace urban::spin_foam {

struct StreetSegment {
  std::size_t from = 0;
  std::size_t to = 0;
  double flow_forward = 1.0;   // n_{u->v} > 0 pedestrians/hr
  double flow_backward = 1.0;  // n_{v->u} > 0 pedestrians/hr
  double valuation_1form = 0.0;// perceived street attractiveness / cost differential a_e
  double spin_phase = 0.0;     // U(1) / SO(2) street-valuation connection phase
  double conductance = 1.0;    // walkway capacity
};

struct UrbanBlockFace {
  std::vector<ploke::sheaf_gauge::OrientedStep> boundary;
  double area_weight = 1.0;
};

struct StreetSpinFoam {
  std::vector<std::string> junctions;
  std::vector<StreetSegment> segments;
  std::vector<UrbanBlockFace> blocks;

  morphe::topology::CWComplex to_cw() const {
    morphe::topology::CWComplex X;
    X.vertices = junctions.size();
    for (const auto& seg : segments) {
      if (seg.from >= junctions.size() || seg.to >= junctions.size()) {
        throw std::invalid_argument("StreetSpinFoam: segment junction out of range");
      }
      X.edges.push_back({seg.from, seg.to});
    }
    for (const auto& blk : blocks) {
      if (blk.boundary.empty()) throw std::invalid_argument("StreetSpinFoam: empty block boundary");
      morphe::topology::Path p;
      for (const auto& s : blk.boundary) p.push_back({s.edge, s.sign});
      const auto& first = segments.at(blk.boundary.front().edge);
      const std::size_t base = (blk.boundary.front().sign > 0) ? first.from : first.to;
      X.faces.push_back({base, std::move(p)});
    }
    X.validate();
    return X;
  }
};

// ============================================================================
// 1. Discrete Regge-Euler Event-Spacetime Curvature & Gauss-Bonnet Identity
//    kappa(v) = 1 - (1/2) e(v) + (1/2) c(v)  (Grammar of Event Spacetime)
//    Wait: for general 2-complex with faces of length L_f, each face contributes 1/L_f to each
//    corner so sum_v kappa(v) = V - E + F = chi(X) EXACTLY! For triangular faces (L_f=3):
//    1 - (1/2)e(v) + (1/3)c(v). For 2-gon event lenses (L_f=2): 1 - (1/2)e(v) + (1/2)c(v)!
// ============================================================================

struct ReggeCurvatureReport {
  std::vector<double> vertex_curvature;  // exact Gauss-Bonnet curvature kappa(v)
  double sum_curvature = 0.0;
  long euler_characteristic = 0;         // chi = V - E + F
  double gauss_bonnet_error = 0.0;       // |sum_v kappa(v) - chi| == 0
  double closure_curvature = 0.0;        // 1 - chi
  std::size_t betti0 = 0, betti1 = 0, betti2 = 0;
  double dirac_squaring_error = 0.0;
};

inline ReggeCurvatureReport analyze_regge_curvature(const StreetSpinFoam& foam) {
  const auto X = foam.to_cw();
  const std::size_t V = X.vertices;
  const std::size_t E = X.edges.size();
  const std::size_t F = X.faces.size();

  std::vector<double> deg_e(V, 0.0);
  for (const auto& e : X.edges) {
    deg_e[e[0]] += 1.0;
    deg_e[e[1]] += 1.0;
  }
  std::vector<double> face_share(V, 0.0);
  for (const auto& f : X.faces) {
    const double inv_len = 1.0 / static_cast<double>(f.boundary.size());
    for (const auto& step : f.boundary) {
      const std::size_t tail = (step.sign > 0) ? X.edges[step.edge][0] : X.edges[step.edge][1];
      face_share[tail] += inv_len;
    }
  }

  ReggeCurvatureReport rep;
  rep.vertex_curvature.resize(V, 0.0);
  for (std::size_t v = 0; v < V; ++v) {
    rep.vertex_curvature[v] = 1.0 - 0.5 * deg_e[v] + face_share[v];
    rep.sum_curvature += rep.vertex_curvature[v];
  }
  rep.euler_characteristic = static_cast<long>(V) - static_cast<long>(E) + static_cast<long>(F);
  rep.gauss_bonnet_error =
      std::fabs(rep.sum_curvature - static_cast<double>(rep.euler_characteristic));
  rep.closure_curvature = 1.0 - static_cast<double>(rep.euler_characteristic);

  const auto hd = ploke::sheaf_gauge::build_hodge_dirac(X);
  rep.betti0 = hd.betti0;
  rep.betti1 = hd.betti1;
  rep.betti2 = hd.betti2;
  rep.dirac_squaring_error = hd.squaring_error;
  return rep;
}

// ============================================================================
// 2. Hodge-Schnakenberg Street Circulation & U(1)/SO(2) Spin-Foam Holonomy
// ============================================================================

struct StreetCirculationReport {
  double total_flow_energy = 0.0;
  double gradient_flow_share = 0.0;
  double curl_flow_share = 0.0;
  double harmonic_flow_share = 0.0;
  double potential_power = 0.0;      // <J_grad, a_grad>
  double topological_power = 0.0;    // <J_curl, a_curl> + <J_harm, a_harm>
  double total_power = 0.0;          // <J, a>
  double hodge_orthogonality_err = 0.0;
  double schnakenberg_sigma = 0.0;   // sum_e (n+ - n-) ln(n+ / n-)
  double tur_sigma_lower_bound = 0.0;// 2 * (<J>^2 / Var(J)) on street ring estimate
  double spin_foam_action = 0.0;     // Yang-Mills SO(2) plaquette action
  double gauge_invariance_error = 0.0;
};

inline StreetCirculationReport audit_street_circulation(const StreetSpinFoam& foam) {
  const auto X = foam.to_cw();
  const std::size_t E = foam.segments.size();
  physis::discretisation::Cochain J(E, 0.0), a(E, 0.0), cond(E, 1.0);
  double sigma = 0.0;
  double mean_fwd = 0.0, mean_bwd = 0.0;

  // Build SO(2) 2x2 non-Abelian-ready spin connection on the street complex.
  ploke::sheaf_gauge::NonAbelianGaugeField G;
  G.vertices = foam.junctions.size();
  G.rank = 2;

  for (std::size_t e = 0; e < E; ++e) {
    const auto& seg = foam.segments[e];
    if (!(seg.flow_forward > 0.0) || !(seg.flow_backward > 0.0) || !(seg.conductance > 0.0)) {
      throw std::invalid_argument("audit_street_circulation: flows and conductances must be > 0");
    }
    J[e] = seg.flow_forward - seg.flow_backward;
    a[e] = seg.valuation_1form;
    cond[e] = seg.conductance;
    sigma += (seg.flow_forward - seg.flow_backward) *
             std::log(seg.flow_forward / seg.flow_backward);
    mean_fwd += seg.flow_forward;
    mean_bwd += seg.flow_backward;

    const double c = std::cos(seg.spin_phase);
    const double sn = std::sin(seg.spin_phase);
    G.edges.push_back({seg.from, seg.to, {{c, -sn}, {sn, c}}});
  }
  for (const auto& blk : foam.blocks) {
    G.faces.push_back({blk.boundary, blk.area_weight});
  }

  const auto fd = physis::discretisation::flow_decomposition(X, J, cond);
  const auto hd = physis::discretisation::hodge_decomposition(X, a, physis::discretisation::Weights{cond, {}});

  StreetCirculationReport rep;
  rep.total_flow_energy = fd.energy;
  if (fd.energy > 1e-15) {
    rep.gradient_flow_share = fd.driven_energy / fd.energy;
    rep.curl_flow_share = fd.local_energy / fd.energy;
    rep.harmonic_flow_share = fd.global_energy / fd.energy;
  }
  for (std::size_t e = 0; e < E; ++e) {
    rep.total_power += J[e] * a[e];
    rep.potential_power += fd.driven[e] * hd.exact[e];
    rep.topological_power += fd.local[e] * hd.coexact[e] + fd.global[e] * hd.harmonic[e];
  }
  rep.hodge_orthogonality_err =
      std::fabs(rep.total_power - (rep.potential_power + rep.topological_power));
  rep.schnakenberg_sigma = sigma;

  if (E >= 2) {
    const auto tur = klimax::stochastic_thermo::unicyclic_ring_tur(
        E, mean_fwd / static_cast<double>(E), mean_bwd / static_cast<double>(E));
    rep.tur_sigma_lower_bound = tur.inferred_sigma_lower_bound;
  }

  const auto ym = ploke::sheaf_gauge::audit_yang_mills(G, 1.0);
  rep.spin_foam_action = ym.trace_action;
  // Verify exact SO(2) local gauge invariance of spin-foam plaquette traces.
  std::vector<ploke::sheaf_gauge::DenseMat> g(G.vertices);
  for (std::size_t v = 0; v < G.vertices; ++v) {
    const double ang = 0.43 * static_cast<double>(v + 1);
    g[v] = {{std::cos(ang), -std::sin(ang)}, {std::sin(ang), std::cos(ang)}};
  }
  const auto ym_p = ploke::sheaf_gauge::audit_yang_mills(G.regauged(g), 1.0);
  rep.gauge_invariance_error = std::fabs(ym.trace_action - ym_p.trace_action);
  return rep;
}

// ============================================================================
// 3. Cellular Sheaf of Urban Observers (Street Oceanography Theorem 2.2 lifted)
// ============================================================================

struct UrbanObserverTerrainReport {
  std::size_t dim_h0_shared_dominance = 0;
  std::size_t dim_h1_preference_frustration = 0;
  double robinson_terrain_radius = 0.0;
  double post_diffusion_disagreement = 0.0;
  bool unified_dominance_exists = false;
};

// Multiple urban groups observe the same street blocks; restriction ratios scale how strongly
// each group weights shared corridors. H^0 measures shared dominance agreement; H^1 measures
// irreconcilable cohomological preference frustration across neighborhoods.
inline UrbanObserverTerrainReport audit_urban_observer_sheaf(
    std::size_t n_groups,
    const std::vector<std::array<std::size_t, 2>>& shared_corridors,
    const std::vector<std::array<double, 2>>& group_weights,
    const std::vector<double>& group_street_ratings) {
  if (shared_corridors.size() != group_weights.size() || group_street_ratings.size() != n_groups) {
    throw std::invalid_argument("audit_urban_observer_sheaf: input size mismatch");
  }
  ploke::sheaf_gauge::CellularSheaf sheaf;
  sheaf.vertex_dims.assign(n_groups, 1);
  for (std::size_t i = 0; i < shared_corridors.size(); ++i) {
    sheaf.edges.push_back({shared_corridors[i][0], shared_corridors[i][1], 1, 1.0,
                           {{group_weights[i][0]}}, {{group_weights[i][1]}}});
  }
  const auto coh = ploke::sheaf_gauge::analyze_sheaf(sheaf);
  const auto diff = ploke::sheaf_gauge::diffuse_sheaf(sheaf, group_street_ratings, 200, 0.08);
  return UrbanObserverTerrainReport{
      coh.dim_h0,
      coh.dim_h1,
      diff.robinson_consistency_distance,
      diff.final_disagreement_energy,
      coh.dim_h0 >= 1,
  };
}

}  // namespace urban::spin_foam
