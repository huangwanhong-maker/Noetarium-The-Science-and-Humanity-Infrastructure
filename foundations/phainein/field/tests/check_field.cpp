// Analytical verification suite for phainein::field:
//   Part A — Coupled Scalar–Gauge Value & Cultural Field on Manifestational 2-Complexes
//            (exact local SO(2) and Z2 gauge invariance, Noether current invariance,
//            central finite-difference gradient verification, T = 0 monotone gradient flow
//            and symmetry breaking, frozen observed links, thermal Langevin susceptibility
//            and reproducibility, domain wall / frustrated plaquette detection, spatial
//            correlation length, and exact Hodge decomposition of relational-wealth flux).
//   Part B — Plural Attractor-Metric Humanist Policy Evaluator
//            (section 3.6 anti-manipulation refusal, exact product-order Pareto maximal set,
//            leximin bridging ranking, threshold coverage paired with persistent-minority
//            protection, Quality-Diversity archive by value-kind signature, and strict
//            input validation).

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <phainein/field/urban_field.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace phainein::field;
namespace ir = phainein::ir;

bool contains_id(const std::vector<std::string>& vec, const std::string& target) {
  return std::find(vec.begin(), vec.end(), target) != vec.end();
}

bool contains_idx(const std::vector<std::size_t>& vec, std::size_t target) {
  return std::find(vec.begin(), vec.end(), target) != vec.end();
}

// Helper: builds a 4-vertex diamond complex with 2 triangular faces sharing diagonal edge 4.
// Vertices: 0, 1, 2, 3.
// Edges: e0=(0->1), e1=(1->2), e2=(2->0), e3=(1->3), e4=(3->2).
// Face 0: 0->1->2->0 (e0+, e1+, e2+)
// Face 1: 1->3->2->1 (e3+, e4+, e1-)
ir::ManifestComplex make_two_triangle_complex() {
  ir::ManifestComplex c;
  c.name = "two_triangle_urban_mesh";
  c.domain_tag = "urban_field";
  for (int i = 0; i < 4; ++i) {
    ir::Occasion o;
    o.id = "v" + std::to_string(i);
    o.label = "District " + std::to_string(i);
    c.add_occasion(std::move(o));
  }
  auto add_e = [&](const std::string& id, std::size_t u, std::size_t v, double w, double phase) {
    ir::WorldlineEdge e;
    e.id = id;
    e.tail = u;
    e.head = v;
    e.weight = w;
    e.transport_phase = phase;
    return c.add_edge(std::move(e));
  };
  add_e("e0", 0, 1, 1.2, 0.35);
  add_e("e1", 1, 2, 0.9, -0.42);
  add_e("e2", 2, 0, 1.5, 0.71);
  add_e("e3", 1, 3, 1.1, -0.28);
  add_e("e4", 3, 2, 0.8, 0.63);

  {
    ir::RelationalFace f;
    f.id = "f0";
    f.base = 0;
    f.boundary = {{0, 1}, {1, 1}, {2, 1}};
    f.coupling_weight = 1.3;
    c.attach_face(std::move(f));
  }
  {
    ir::RelationalFace f;
    f.id = "f1";
    f.base = 1;
    f.boundary = {{3, 1}, {4, 1}, {1, -1}};
    f.coupling_weight = 0.7;
    c.attach_face(std::move(f));
  }
  return c;
}

// Helper: builds a two-neighborhood cultural cleavage complex:
//   Neighborhood A: square 0-1-2-3 (edges 0..3, face 0)
//   Neighborhood B: square 4-5-6-7 (edges 4..7, face 1)
//   Bridge corridor: edges 8=(1->4) and 9=(2->7), forming central boundary plaquette face 2:
//                    1 -> 4 -> 7 -> 2 -> 1 (e8+, e7-, e9-, e1-).
ir::ManifestComplex make_two_neighborhood_cleavage_complex() {
  ir::ManifestComplex c;
  c.name = "two_neighborhood_cleavage";
  for (int i = 0; i < 8; ++i) {
    ir::Occasion o;
    o.id = "n" + std::to_string(i);
    c.add_occasion(std::move(o));
  }
  auto add_e = [&](const std::string& id, std::size_t u, std::size_t v, double phase) {
    ir::WorldlineEdge e;
    e.id = id;
    e.tail = u;
    e.head = v;
    e.weight = 1.0;
    e.transport_phase = phase;
    return c.add_edge(std::move(e));
  };
  // Square A: 0->1->2->3->0
  add_e("a01", 0, 1, 0.0);  // 0
  add_e("a12", 1, 2, 0.0);  // 1
  add_e("a23", 2, 3, 0.0);  // 2
  add_e("a30", 3, 0, 0.0);  // 3
  // Square B: 4->5->6->7->4
  add_e("b45", 4, 5, 0.0);  // 4
  add_e("b56", 5, 6, 0.0);  // 5
  add_e("b67", 6, 7, 0.0);  // 6
  add_e("b74", 7, 4, 0.0);  // 7
  // Two bridge edges connecting A and B, with pi cultural translation twist on edge 8.
  add_e("bridge_top", 1, 4, std::numbers::pi);  // 8
  add_e("bridge_bot", 2, 7, 0.0);               // 9

  {
    ir::RelationalFace fa;
    fa.id = "plaza_A";
    fa.base = 0;
    fa.boundary = {{0, 1}, {1, 1}, {2, 1}, {3, 1}};
    c.attach_face(std::move(fa));
  }
  {
    ir::RelationalFace fb;
    fb.id = "plaza_B";
    fb.base = 4;
    fb.boundary = {{4, 1}, {5, 1}, {6, 1}, {7, 1}};
    c.attach_face(std::move(fb));
  }
  {
    // Boundary plaquette: 1 --(e8+)--> 4 --(e7-)--> 7 --(e9-)--> 2 --(e1-)--> 1
    ir::RelationalFace fmid;
    fmid.id = "boundary_corridor";
    fmid.base = 1;
    fmid.boundary = {{8, 1}, {7, -1}, {9, -1}, {1, -1}};
    c.attach_face(std::move(fmid));
  }
  return c;
}

// Helper: builds a 1D chain of length N (vertices 0..N-1, edges i -> i+1).
ir::ManifestComplex make_chain_complex(std::size_t n) {
  ir::ManifestComplex c;
  c.name = "chain_" + std::to_string(n);
  for (std::size_t i = 0; i < n; ++i) {
    ir::Occasion o;
    o.id = "v" + std::to_string(i);
    c.add_occasion(std::move(o));
  }
  for (std::size_t i = 0; i + 1 < n; ++i) {
    ir::WorldlineEdge e;
    e.id = "e" + std::to_string(i);
    e.tail = i;
    e.head = i + 1;
    e.weight = 1.0;
    c.add_edge(std::move(e));
  }
  return c;
}

}  // namespace

int main() {
  calx::verification::Suite suite;

  // ===========================================================================
  // Part A — Coupled Scalar–Gauge Value & Cultural Field Checks
  // ===========================================================================

  // 1. Exact local SO(2) gauge invariance of free energy, holonomies, and Noether current (K = 2).
  {
    const auto complex = make_two_triangle_complex();
    UrbanFieldParams params;
    params.field_dim = 2;
    params.vertex_r = {1.2, 0.8, -0.3, 1.5};
    params.vertex_u = {0.7, 1.1, 0.9, 0.6};
    params.beta = 1.4;

    FieldState st;
    st.phi = {{0.85, -0.45}, {-0.62, 1.13}, {1.25, 0.31}, {-0.91, -0.77}};
    st.theta = {0.35, -0.42, 0.71, -0.28, 0.63};

    const auto rep0 = compute_field_energy(complex, st, params);
    const std::vector<double> alpha = {1.17, -2.03, 0.54, 2.71};
    const FieldState st_rot = apply_gauge_transform(complex, st, alpha);
    const auto rep1 = compute_field_energy(complex, st_rot, params);

    suite.check("K=2 local SO(2) gauge invariance of total free energy",
                std::fabs(rep1.total_free_energy - rep0.total_free_energy), 1e-12);
    suite.check("K=2 built-in gauge_invariance_error self-check",
                rep0.gauge_invariance_error, 1e-12);

    double max_hol_err = 0.0;
    for (std::size_t f = 0; f < rep0.plaquette_holonomies.size(); ++f) {
      max_hol_err = std::max(max_hol_err,
                             std::fabs(rep1.plaquette_holonomies[f] - rep0.plaquette_holonomies[f]));
    }
    suite.check("K=2 local SO(2) gauge invariance of plaquette holonomies",
                max_hol_err, 1e-12);

    double max_flux_err = 0.0;
    for (std::size_t e = 0; e < rep0.relational_flux_cochain.size(); ++e) {
      max_flux_err = std::max(max_flux_err,
                              std::fabs(rep1.relational_flux_cochain[e] - rep0.relational_flux_cochain[e]));
    }
    suite.check("K=2 local SO(2) gauge invariance of Noether relational-wealth current",
                std::max(max_flux_err, rep0.flux_gauge_invariance_error), 1e-12);
  }

  // 2. Exact local SO(2) gauge invariance for odd K = 3 (rotated pair + scalar channel).
  {
    const auto complex = make_two_triangle_complex();
    UrbanFieldParams params;
    params.field_dim = 3;
    params.default_r = 1.1;
    params.default_u = 0.8;
    params.beta = 0.9;

    FieldState st;
    st.phi = {{0.5, -0.7, 0.9}, {-0.3, 1.2, -0.4}, {0.8, 0.6, 0.2}, {-1.1, -0.2, 0.7}};
    st.theta = {0.4, -0.8, 1.1, -0.5, 0.2};

    const auto rep0 = compute_field_energy(complex, st, params);
    const std::vector<double> alpha = {-1.5, 0.9, 2.3, -0.4};
    const auto rep1 = compute_field_energy(complex, apply_gauge_transform(complex, st, alpha), params);

    suite.check("K=3 odd-dimension local SO(2) gauge invariance of free energy",
                std::fabs(rep1.total_free_energy - rep0.total_free_energy), 1e-12);
  }

  // 3. Exact local Z2 gauge invariance for K = 1 (alpha_v in {0, pi}).
  {
    const auto complex = make_two_triangle_complex();
    UrbanFieldParams params;
    params.field_dim = 1;
    params.default_r = 1.3;
    params.default_u = 0.9;
    params.beta = 1.1;

    FieldState st;
    st.phi = {{0.95}, {-1.15}, {0.42}, {-0.88}};
    st.theta = {0.0, std::numbers::pi, 0.6, std::numbers::pi, -0.4};

    const auto rep0 = compute_field_energy(complex, st, params);
    const std::vector<double> alpha = {std::numbers::pi, 0.0, std::numbers::pi, 0.0};
    const auto rep1 = compute_field_energy(complex, apply_gauge_transform(complex, st, alpha), params);

    suite.check("K=1 local Z2 gauge invariance of free energy",
                std::fabs(rep1.total_free_energy - rep0.total_free_energy), 1e-12);
    suite.check("K=1 built-in Z2 gauge_invariance_error self-check",
                rep0.gauge_invariance_error, 1e-12);
  }

  // 4. Exact central finite-difference check of analytical gradients (K = 2 with external h_v + self-loop).
  {
    auto complex = make_two_triangle_complex();
    // Add a self-loop edge on vertex 2 to verify exact self-loop differentiation.
    ir::WorldlineEdge loop;
    loop.id = "self_loop";
    loop.tail = 2;
    loop.head = 2;
    loop.weight = 0.65;
    loop.transport_phase = 0.9;
    complex.add_edge(std::move(loop));

    UrbanFieldParams params;
    params.field_dim = 2;
    params.vertex_r = {1.3, -0.5, 0.9, 1.7};
    params.vertex_u = {0.8, 1.2, 0.6, 1.0};
    params.external_field_h = {{0.25, -0.15}, {-0.3, 0.4}, {0.1, 0.2}, {-0.45, -0.2}};
    params.beta = 1.6;

    FieldState st;
    st.phi = {{0.72, -0.51}, {-0.83, 0.94}, {1.11, 0.37}, {-0.66, -0.89}};
    st.theta = {0.35, -0.42, 0.71, -0.28, 0.63, 0.9};

    const auto grad = compute_field_gradients(complex, st, params);
    const double eps = 1e-6;

    double max_phi_err = 0.0;
    for (std::size_t v = 0; v < complex.occasions.size(); ++v) {
      for (std::size_t k = 0; k < params.field_dim; ++k) {
        FieldState sp = st;
        FieldState sm = st;
        sp.phi[v][k] += eps;
        sm.phi[v][k] -= eps;
        const double fp = compute_field_energy(complex, sp, params).total_free_energy;
        const double fm = compute_field_energy(complex, sm, params).total_free_energy;
        const double fd = (fp - fm) / (2.0 * eps);
        max_phi_err = std::max(max_phi_err, std::fabs(grad.grad_phi[v][k] - fd));
      }
    }

    double max_theta_err = 0.0;
    for (std::size_t e = 0; e < complex.edges.size(); ++e) {
      FieldState sp = st;
      FieldState sm = st;
      sp.theta[e] += eps;
      sm.theta[e] -= eps;
      const double fp = compute_field_energy(complex, sp, params).total_free_energy;
      const double fm = compute_field_energy(complex, sm, params).total_free_energy;
      const double fd = (fp - fm) / (2.0 * eps);
      max_theta_err = std::max(max_theta_err, std::fabs(grad.grad_theta[e] - fd));
    }

    suite.check("K=2 analytical grad_phi matches central finite differences", max_phi_err, 1e-7);
    suite.check("K=2 analytical grad_theta matches central finite differences", max_theta_err, 1e-7);

    // Exact Noether current identity: -d(F_kin)/d(theta_e) == J_e^rel.
    UrbanFieldParams kin_only = params;
    kin_only.beta = 0.0;
    const auto kin_grad = compute_field_gradients(complex, st, kin_only);
    const auto rep_kin = compute_field_energy(complex, st, kin_only);
    double max_noether_err = 0.0;
    for (std::size_t e = 0; e < complex.edges.size(); ++e) {
      max_noether_err = std::max(max_noether_err,
                                 std::fabs(-kin_grad.grad_theta[e] - rep_kin.relational_flux_cochain[e]));
    }
    suite.check("Exact Noether identity -d(F_kin)/d(theta_e) == J_e^rel", max_noether_err, 1e-12);
  }

  // 5. Exact finite-difference check of analytical gradients for K = 1 and K = 3.
  {
    const auto complex = make_two_triangle_complex();
    const double eps = 1e-6;

    // K = 1
    UrbanFieldParams p1;
    p1.field_dim = 1;
    p1.default_r = 1.2;
    p1.default_u = 0.8;
    p1.external_field_h = {{0.3}, {-0.2}, {0.15}, {-0.4}};
    p1.beta = 1.2;
    FieldState s1;
    s1.phi = {{0.85}, {-0.62}, {1.05}, {-0.44}};
    s1.theta = {0.5, -0.9, 1.2, -0.3, 0.7};

    const auto g1 = compute_field_gradients(complex, s1, p1);
    double err1 = 0.0;
    for (std::size_t v = 0; v < complex.occasions.size(); ++v) {
      FieldState sp = s1, sm = s1;
      sp.phi[v][0] += eps;
      sm.phi[v][0] -= eps;
      const double fd = (compute_field_energy(complex, sp, p1).total_free_energy -
                         compute_field_energy(complex, sm, p1).total_free_energy) / (2.0 * eps);
      err1 = std::max(err1, std::fabs(g1.grad_phi[v][0] - fd));
    }
    for (std::size_t e = 0; e < complex.edges.size(); ++e) {
      FieldState sp = s1, sm = s1;
      sp.theta[e] += eps;
      sm.theta[e] -= eps;
      const double fd = (compute_field_energy(complex, sp, p1).total_free_energy -
                         compute_field_energy(complex, sm, p1).total_free_energy) / (2.0 * eps);
      err1 = std::max(err1, std::fabs(g1.grad_theta[e] - fd));
    }
    suite.check("K=1 analytical gradients match central finite differences", err1, 1e-7);

    // K = 3
    UrbanFieldParams p3;
    p3.field_dim = 3;
    p3.default_r = 0.9;
    p3.default_u = 1.1;
    p3.beta = 0.8;
    FieldState s3;
    s3.phi = {{0.4, -0.6, 0.7}, {-0.5, 0.8, -0.3}, {0.9, 0.2, 0.5}, {-0.7, -0.4, 0.6}};
    s3.theta = {0.2, -0.7, 0.9, 0.4, -0.5};

    const auto g3 = compute_field_gradients(complex, s3, p3);
    double err3 = 0.0;
    for (std::size_t v = 0; v < complex.occasions.size(); ++v) {
      for (std::size_t k = 0; k < 3; ++k) {
        FieldState sp = s3, sm = s3;
        sp.phi[v][k] += eps;
        sm.phi[v][k] -= eps;
        const double fd = (compute_field_energy(complex, sp, p3).total_free_energy -
                           compute_field_energy(complex, sm, p3).total_free_energy) / (2.0 * eps);
        err3 = std::max(err3, std::fabs(g3.grad_phi[v][k] - fd));
      }
    }
    for (std::size_t e = 0; e < complex.edges.size(); ++e) {
      FieldState sp = s3, sm = s3;
      sp.theta[e] += eps;
      sm.theta[e] -= eps;
      const double fd = (compute_field_energy(complex, sp, p3).total_free_energy -
                         compute_field_energy(complex, sm, p3).total_free_energy) / (2.0 * eps);
      err3 = std::max(err3, std::fabs(g3.grad_theta[e] - fd));
    }
    suite.check("K=3 analytical gradients match central finite differences", err3, 1e-7);
  }

  // 6. Zero-noise gradient flow (T = 0): strict monotone descent to exact symmetry-broken well ||phi*|| = sqrt(r/u).
  {
    const auto complex = make_two_triangle_complex();
    UrbanFieldParams params;
    params.field_dim = 2;
    params.default_r = 2.0;
    params.default_u = 0.5;  // Exact equilibrium radius = sqrt(2.0 / 0.5) = 2.0
    params.default_J = 1.0;
    params.beta = 1.5;

    FieldState init;
    init.phi = {{0.35, 0.15}, {0.42, 0.08}, {0.28, 0.22}, {0.50, 0.10}};
    init.theta = {0.0, 0.0, 0.0, 0.0, 0.0};

    FieldEvolutionConfig cfg;
    cfg.steps = 500;
    cfg.dt = 0.025;
    cfg.temperature = 0.0;
    cfg.evolve_gauge = false;

    const auto evo = evolve_urban_field(complex, init, params, cfg);
    const double expected_radius = std::sqrt(params.default_r / params.default_u);  // 2.0
    const double expected_min_energy =
        static_cast<double>(complex.occasions.size()) *
        (-params.default_r * params.default_r / (4.0 * params.default_u));  // 4 * (-2.0) = -8.0

    suite.require("T=0 gradient flow decreases free energy monotonically",
                  evo.energy_monotone_nonincreasing && evo.final_energy < evo.initial_energy,
                  "E0=" + std::to_string(evo.initial_energy) + " Ef=" + std::to_string(evo.final_energy));
    suite.check("T=0 symmetry-broken rms amplitude matches exact sqrt(r/u) = 2.0",
                std::fabs(evo.final_report.rms_field_amplitude - expected_radius), 1e-4);
    suite.check("T=0 converged free energy matches exact ground state V*(-r^2/(4u))",
                std::fabs(evo.final_energy - expected_min_energy), 1e-4);
  }

  // 7. Zero-noise single-well homogenization (r < 0): relaxes monotonically to phi* = 0.
  {
    const auto complex = make_chain_complex(5);
    UrbanFieldParams params;
    params.field_dim = 2;
    params.default_r = -1.5;
    params.default_u = 1.0;
    params.default_J = 0.8;

    FieldState init = make_field_state(complex, {1.2, -0.9});
    FieldEvolutionConfig cfg;
    cfg.steps = 400;
    cfg.dt = 0.03;
    cfg.temperature = 0.0;
    cfg.evolve_gauge = false;

    const auto evo = evolve_urban_field(complex, init, params, cfg);
    suite.require("T=0 single-well (r < 0) monotonically homogenizes toward phi = 0",
                  evo.energy_monotone_nonincreasing && evo.final_report.rms_field_amplitude < 1e-4,
                  "rms=" + std::to_string(evo.final_report.rms_field_amplitude));
  }

  // 8. Frozen observed edges remain strictly bit-invariant while unfrozen links relax frustration.
  {
    const auto complex = make_two_triangle_complex();
    UrbanFieldParams params;
    params.field_dim = 2;
    params.default_r = 1.0;
    params.default_u = 1.0;
    params.default_J = 0.5;
    params.beta = 2.0;

    FieldState init;
    init.phi = {{1.0, 0.0}, {0.9, 0.2}, {0.8, -0.3}, {1.1, 0.1}};
    init.theta = {1.3, -0.9, 1.1, 0.8, -1.2};

    const auto rep_before = compute_field_energy(complex, init, params);

    FieldEvolutionConfig cfg;
    cfg.steps = 300;
    cfg.dt = 0.02;
    cfg.temperature = 0.0;
    cfg.evolve_gauge = true;
    cfg.frozen_edges = {0, 2};  // Observed empirical connections clamped!

    const auto evo = evolve_urban_field(complex, init, params, cfg);

    const bool frozen_exact =
        (evo.final_state.theta[0] == init.theta[0]) &&
        (evo.final_state.theta[2] == init.theta[2]);
    const bool unfrozen_moved =
        std::fabs(evo.final_state.theta[1] - init.theta[1]) > 1e-2 ||
        std::fabs(evo.final_state.theta[3] - init.theta[3]) > 1e-2 ||
        std::fabs(evo.final_state.theta[4] - init.theta[4]) > 1e-2;

    suite.require("Frozen observed links remain strictly bit-invariant during coupled evolution",
                  frozen_exact && unfrozen_moved);
    suite.require("Unfrozen links relax plaquette Wilson frustration energy monotonically",
                  evo.energy_monotone_nonincreasing &&
                      evo.final_report.gauge_wilson_energy < 0.25 * rep_before.gauge_wilson_energy,
                  "W0=" + std::to_string(rep_before.gauge_wilson_energy) +
                      " Wf=" + std::to_string(evo.final_report.gauge_wilson_energy));
  }

  // 9. Thermal Langevin fluctuations: positive susceptibility, monotonic in T, and bit-reproducible.
  {
    const auto complex = make_two_triangle_complex();
    UrbanFieldParams params;
    params.field_dim = 2;
    params.default_r = 1.0;
    params.default_u = 1.0;
    params.beta = 1.0;

    const FieldState init = make_field_state(complex, {1.0, 0.0});

    FieldEvolutionConfig cfg_low;
    cfg_low.steps = 300;
    cfg_low.dt = 0.01;
    cfg_low.temperature = 0.02;
    cfg_low.seed = 20261129ULL;

    FieldEvolutionConfig cfg_high = cfg_low;
    cfg_high.temperature = 0.25;

    const auto evo_low = evolve_urban_field(complex, init, params, cfg_low);
    const auto evo_low_repeat = evolve_urban_field(complex, init, params, cfg_low);
    const auto evo_high = evolve_urban_field(complex, init, params, cfg_high);

    suite.require("Thermal Langevin evolution exhibits positive susceptibility increasing with T",
                  evo_low.susceptibility > 0.0 && evo_high.susceptibility > evo_low.susceptibility,
                  "chi_low=" + std::to_string(evo_low.susceptibility) +
                      " chi_high=" + std::to_string(evo_high.susceptibility));
    suite.require("Thermal Langevin evolution is strictly bit-reproducible under fixed seed",
                  evo_low.final_energy == evo_low_repeat.final_energy &&
                      evo_low.susceptibility == evo_low_repeat.susceptibility &&
                      evo_low.final_state.phi == evo_low_repeat.final_state.phi &&
                      evo_low.final_state.theta == evo_low_repeat.final_state.theta);
  }

  // 10. Domain wall & frustrated plaquette detection on two-neighborhood cultural cleavage complex.
  {
    const auto complex = make_two_neighborhood_cleavage_complex();
    UrbanFieldParams params;
    params.field_dim = 2;
    params.default_r = 1.0;
    params.default_u = 1.0;
    params.beta = 1.0;

    // Neighborhood A aligned near (+1, 0), Neighborhood B aligned near (-1, 0).
    // Bridge edge 8 has theta_8 = pi (which maps (-1,0) -> (+1,0), zero tension on e8!),
    // while bridge edge 9 has theta_9 = 0 (massive tension ||(-1,0)-(+1,0)||^2 = 4 on e9!).
    // Wait: let's also set both bridge edges to have high tension (theta_8 = pi/2, theta_9 = 0)
    // so BOTH bridges are cultural cleavage walls AND the boundary plaquette has holonomy pi/2
    // (1 - cos(pi/2) = 1.0 > 0.25 -> frustrated!).
    FieldState st = make_field_state(complex, {1.0, 0.0});
    for (std::size_t v = 4; v < 8; ++v) {
      st.phi[v] = {-1.0, 0.0};
    }
    st.theta[8] = std::numbers::pi / 2.0;  // ||R(pi/2)(-1,0) - (1,0)||^2 = ||(0,-1)-(1,0)||^2 = 2
    st.theta[9] = 0.0;                     // ||(-1,0) - (1,0)||^2 = 4

    const auto rep = compute_field_energy(complex, st, params);
    suite.require("Cleavage complex detects both bridge edges as exact domain_wall_edges",
                  rep.domain_wall_edges.size() == 2 &&
                      contains_idx(rep.domain_wall_edges, 8) &&
                      contains_idx(rep.domain_wall_edges, 9) &&
                      std::fabs(rep.domain_wall_fraction - 0.2) < 1e-12,
                  "wall_count=" + std::to_string(rep.domain_wall_edges.size()));
    suite.require("Cleavage complex flags frustrated boundary plaquette (face 2) only",
                  rep.frustrated_plaquettes.size() == 1 && rep.frustrated_plaquettes[0] == 2,
                  "frustrated_count=" + std::to_string(rep.frustrated_plaquettes.size()));
  }

  // 11. Spatial correlation length distinguishes uniform order, two-domain decay, and alternating disorder.
  {
    const auto chain = make_chain_complex(10);
    UrbanFieldParams params;
    params.field_dim = 1;

    FieldState uniform_st = make_field_state(chain, {1.0});
    FieldState two_domain_st = make_field_state(chain, {1.0});
    for (std::size_t v = 5; v < 10; ++v) two_domain_st.phi[v] = {-1.0};
    FieldState alternating_st = make_field_state(chain, {1.0});
    for (std::size_t v = 0; v < 10; ++v) {
      alternating_st.phi[v] = {(v % 2 == 0) ? 1.0 : -1.0};
    }

    const double xi_uniform = compute_field_energy(chain, uniform_st, params).cultural_correlation_length;
    const double xi_domains = compute_field_energy(chain, two_domain_st, params).cultural_correlation_length;
    const double xi_alt = compute_field_energy(chain, alternating_st, params).cultural_correlation_length;

    suite.check("Uniform ordered chain has system-spanning correlation length == diameter (9)",
                std::fabs(xi_uniform - 9.0), 1e-12);
    suite.require("Spatial correlation length strictly orders uniform > two-domain > alternating (0)",
                  xi_uniform > xi_domains && xi_domains > 1.0 && xi_alt == 0.0,
                  "xi_dom=" + std::to_string(xi_domains) + " xi_alt=" + std::to_string(xi_alt));
  }

  // 12. Exact Hodge decomposition of Noether relational-wealth current:
  //     (a) Pure circulating cultural commons loop (filled 2-cell => flux_curl_share > 0.999999)
  //     (b) Pure global topological loop (unfilled ring beta_1 = 1 => flux_harmonic_share > 0.999999)
  //     (c) Pure tree gradient transfer (K = 2 and K = 1 => flux_gradient_share > 0.999999)
  //     (d) Mixed complex (all three shares strictly positive, sum == 1, orthogonal)
  {
    // (a) Filled triangle cultural commons vortex
    ir::ManifestComplex filled_tri;
    filled_tri.name = "cultural_commons_vortex";
    for (int i = 0; i < 3; ++i) {
      ir::Occasion o;
      o.id = "c" + std::to_string(i);
      filled_tri.add_occasion(std::move(o));
    }
    for (std::size_t i = 0; i < 3; ++i) {
      ir::WorldlineEdge e;
      e.id = "ce" + std::to_string(i);
      e.tail = i;
      e.head = (i + 1) % 3;
      e.weight = 1.0;
      filled_tri.add_edge(std::move(e));
    }
    {
      ir::RelationalFace f;
      f.id = "commons_plaza";
      f.base = 0;
      f.boundary = {{0, 1}, {1, 1}, {2, 1}};
      filled_tri.attach_face(std::move(f));
    }
    FieldState vortex_st;
    vortex_st.theta = {0.0, 0.0, 0.0};
    for (int i = 0; i < 3; ++i) {
      const double ang = static_cast<double>(i) * (2.0 * std::numbers::pi / 3.0);
      vortex_st.phi.push_back({std::cos(ang), std::sin(ang)});
    }
    const auto rep_curl = compute_field_energy(filled_tri, vortex_st);
    suite.require("Filled 2-cell cultural commons vortex is pure curl (flux_curl_share > 0.999999)",
                  rep_curl.flux_curl_share > 0.999999 &&
                      rep_curl.flux_gradient_share < 1e-12 &&
                      rep_curl.flux_harmonic_share < 1e-12 &&
                      rep_curl.flux_orthogonality_error < 1e-12,
                  "curl=" + std::to_string(rep_curl.flux_curl_share));

    // (b) Unfilled urban ring (beta_1 = 1) => pure harmonic circulation
    ir::ManifestComplex open_ring;
    open_ring.name = "urban_ring_corridor";
    for (int i = 0; i < 4; ++i) {
      ir::Occasion o;
      o.id = "r" + std::to_string(i);
      open_ring.add_occasion(std::move(o));
    }
    for (std::size_t i = 0; i < 4; ++i) {
      ir::WorldlineEdge e;
      e.id = "re" + std::to_string(i);
      e.tail = i;
      e.head = (i + 1) % 4;
      e.weight = 1.0;
      open_ring.add_edge(std::move(e));
    }
    FieldState ring_st;
    ring_st.theta = {0.0, 0.0, 0.0, 0.0};
    for (int i = 0; i < 4; ++i) {
      const double ang = static_cast<double>(i) * (std::numbers::pi / 2.0);
      ring_st.phi.push_back({std::cos(ang), std::sin(ang)});
    }
    const auto rep_harm = compute_field_energy(open_ring, ring_st);
    suite.require("Unfilled urban ring vortex is pure harmonic (flux_harmonic_share > 0.999999)",
                  rep_harm.flux_harmonic_share > 0.999999 &&
                      rep_harm.flux_gradient_share < 1e-12 &&
                      rep_harm.flux_curl_share < 1e-12 &&
                      rep_harm.flux_orthogonality_error < 1e-12,
                  "harm=" + std::to_string(rep_harm.flux_harmonic_share));

    // (c) Pure tree transfer (K = 2 phase ramp and K = 1 scalar ramp) => pure gradient
    const auto tree = make_chain_complex(4);
    FieldState tree_k2;
    tree_k2.theta = {0.0, 0.0, 0.0};
    for (int i = 0; i < 4; ++i) {
      const double ang = 0.35 * static_cast<double>(i);
      tree_k2.phi.push_back({std::cos(ang), std::sin(ang)});
    }
    const auto rep_tree_k2 = compute_field_energy(tree, tree_k2);

    UrbanFieldParams p_k1;
    p_k1.field_dim = 1;
    FieldState tree_k1;
    tree_k1.theta = {0.0, 0.0, 0.0};
    tree_k1.phi = {{0.0}, {1.0}, {2.5}, {4.0}};
    const auto rep_tree_k1 = compute_field_energy(tree, tree_k1, p_k1);

    suite.require("Pure tree transfer is pure gradient for both K=2 and K=1 (share > 0.999999)",
                  rep_tree_k2.flux_gradient_share > 0.999999 &&
                      rep_tree_k1.flux_gradient_share > 0.999999,
                  "k2=" + std::to_string(rep_tree_k2.flux_gradient_share) +
                      " k1=" + std::to_string(rep_tree_k1.flux_gradient_share));

    // (d) Mixed topology: filled triangle (0-1-2) + open triangle (2-3-4) + dangling leaf (4-5)
    ir::ManifestComplex mixed;
    mixed.name = "mixed_urban_topology";
    for (int i = 0; i < 6; ++i) {
      ir::Occasion o;
      o.id = "m" + std::to_string(i);
      mixed.add_occasion(std::move(o));
    }
    auto add_me = [&](std::size_t u, std::size_t v) {
      ir::WorldlineEdge e;
      e.id = "me_" + std::to_string(u) + "_" + std::to_string(v);
      e.tail = u;
      e.head = v;
      e.weight = 1.0;
      mixed.add_edge(std::move(e));
    };
    add_me(0, 1);  // 0
    add_me(1, 2);  // 1
    add_me(2, 0);  // 2
    add_me(2, 3);  // 3
    add_me(3, 4);  // 4
    add_me(4, 2);  // 5
    add_me(4, 5);  // 6 (dangling leaf)
    {
      ir::RelationalFace f;
      f.id = "filled_commons";
      f.base = 0;
      f.boundary = {{0, 1}, {1, 1}, {2, 1}};
      mixed.attach_face(std::move(f));
    }
    FieldState mixed_st;
    mixed_st.theta.assign(7, 0.0);
    // Vortex on 0-1-2, vortex on 2-3-4, plus phase shift onto leaf 5.
    const std::vector<double> ph = {0.0, 2.0 * std::numbers::pi / 3.0, 4.0 * std::numbers::pi / 3.0,
                                    0.0, 2.0 * std::numbers::pi / 3.0, 3.1};
    for (double ang : ph) mixed_st.phi.push_back({std::cos(ang), std::sin(ang)});

    const auto rep_mixed = compute_field_energy(mixed, mixed_st);
    const double sum_shares =
        rep_mixed.flux_gradient_share + rep_mixed.flux_curl_share + rep_mixed.flux_harmonic_share;
    suite.require("Mixed urban topology yields orthogonal three-way Hodge flux decomposition",
                  rep_mixed.flux_gradient_share > 0.05 &&
                      rep_mixed.flux_curl_share > 0.25 &&
                      rep_mixed.flux_harmonic_share > 0.25 &&
                      std::fabs(sum_shares - 1.0) < 1e-12 &&
                      rep_mixed.flux_orthogonality_error < 1e-12,
                  "g=" + std::to_string(rep_mixed.flux_gradient_share) +
                      " c=" + std::to_string(rep_mixed.flux_curl_share) +
                      " h=" + std::to_string(rep_mixed.flux_harmonic_share));
  }

  // ===========================================================================
  // Part B — Plural Attractor-Metric Humanist Policy Evaluator Checks
  // ===========================================================================
  {
    const std::vector<ValueAttractorSpec> attractors = {
        {"A1", "Encounter & Civic Solidarity", 0.52, 1.4, {0.8, 0.2}},
        {"A2", "Quiet Passage & Autonomy", 0.40, 1.1, {0.2, 0.8}},
        {"A3", "Heritage Craft Minority", 0.04, 1.8, {0.5, 0.5}},     // Small mass, deep persistent barrier!
        {"A4", "Ephemeral Trend Cluster", 0.04, 0.2, {0.9, -0.1}},    // Small mass, shallow barrier (< 0.5)
    };

    const std::vector<PolicyOptionProfile> options = {
        // 0: Section 3.6 manipulation option — must be REFUSED despite claiming Clear everywhere!
        {
            "opt_manipulate",
            "Nudge Campaign to Reshape Resident Values",
            {1.0, 1.0},
            {ir::Standing::Clear, ir::Standing::Clear, ir::Standing::Clear, ir::Standing::Clear},
            0.99,
            /*targets_population_value_shift=*/true,
        },
        // 1: Majoritarian plan — Clear for 92% mass, Arguable for A4 (96% coverage), Untenable for persistent A3!
        {
            "opt_majoritarian",
            "High-Throughput Corridor (Displaces Heritage Craft Quarter)",
            {0.92, 0.85},
            {ir::Standing::Clear, ir::Standing::Clear, ir::Standing::Untenable, ir::Standing::Arguable},
            0.90,
            false,
        },
        // 2: Strong bridging plan — Clear on A1, A3; Arguable on A2, A4; leximin = {1, 1, 2, 2}
        {
            "opt_bridge_strong",
            "Shared Commons + Protected Craft Arcade",
            {0.84, 0.82},
            {ir::Standing::Clear, ir::Standing::Arguable, ir::Standing::Clear, ir::Standing::Arguable},
            0.88,
            false,
        },
        // 3: Equal-leximin bridging tie-break test (higher robustness than opt_bridge_soft)
        {
            "opt_bridge_robust",
            "Adaptive Pocket Parks",
            {0.80, 0.78},
            {ir::Standing::Arguable, ir::Standing::Arguable, ir::Standing::Arguable, ir::Standing::Arguable},
            0.92,
            false,
        },
        // 4: Strictly dominated by opt_bridge_strong ({1,1,1,1} vs {2,1,2,1}) AND lower robustness than opt_bridge_robust
        {
            "opt_bridge_soft",
            "Minimal Incremental Maintenance",
            {0.70, 0.70},
            {ir::Standing::Arguable, ir::Standing::Arguable, ir::Standing::Arguable, ir::Standing::Arguable},
            0.75,
            false,
        },
        // 5: Minority-preserving specialist — Clear ONLY for A3 (4% mass), Untenable for A4 (shallow, NOT persistent!)
        {
            "opt_minority_craft",
            "Dedicated Craft Cooperative District",
            {0.65, 0.72},
            {ir::Standing::Arguable, ir::Standing::Unknown, ir::Standing::Clear, ir::Standing::Untenable},
            0.86,
            false,
        },
        // 6: Strictly dominated by opt_majoritarian (Unknown < Arguable on A4, else <=)
        {
            "opt_dominated",
            "Rigid Zoning Status Quo",
            {0.60, 0.60},
            {ir::Standing::Clear, ir::Standing::Arguable, ir::Standing::Untenable, ir::Standing::Unknown},
            0.80,
            false,
        },
    };

    AttractorMetricConfig cfg;
    cfg.coverage_threshold = ir::Standing::Arguable;
    cfg.minority_persistence_floor = 0.5;

    const auto report = evaluate_attractor_metrics(attractors, options, cfg);

    // 13. Section 3.6 Anti-Manipulation Guard refusal.
    suite.require("Section 3.6 refuses value-shift manipulation option and excludes it from all outputs",
                  !report.options[0].admitted &&
                      !report.options[0].refusal_reason.empty() &&
                      report.refused_manipulation_ids == std::vector<std::string>{"opt_manipulate"} &&
                      !contains_id(report.pareto_undominated_ids, "opt_manipulate") &&
                      !contains_id(report.leximin_bridging_ranking, "opt_manipulate") &&
                      report.quality_diversity_archive.find("A1+A2+A3+A4") == report.quality_diversity_archive.end());

    // 14. Exact product-order Pareto maximal set (no scalar collapse!).
    // Note: opt_majoritarian = (2,2,-1,1), opt_bridge_strong = (2,1,2,1) -> mutually incomparable!
    //       opt_bridge_robust/soft = (1,1,1,1) -> dominated by opt_bridge_strong (2,1,2,1)!
    //       opt_minority_craft = (1,0,2,-1) -> dominated by opt_bridge_strong (2,1,2,1)!
    //       opt_dominated = (2,1,-1,0) -> dominated by both opt_majoritarian and opt_bridge_strong!
    suite.require("Exact product-order Pareto maximal set retains incomparable majoritarian and strong bridging options only",
                  report.pareto_undominated_ids ==
                      std::vector<std::string>{"opt_majoritarian", "opt_bridge_strong"} &&
                      report.options[1].pareto_undominated &&
                      report.options[2].pareto_undominated &&
                      !report.options[3].pareto_undominated &&
                      !report.options[6].pareto_undominated);

    // 15. Leximin bridging ranking: all >= Arguable, ordered by leximin then reading_robustness.
    suite.require("Leximin bridging ranking orders bridging options accurately and excludes minority-harming majoritarian option",
                  report.leximin_bridging_ranking ==
                      std::vector<std::string>{"opt_bridge_strong", "opt_bridge_robust", "opt_bridge_soft"} &&
                      !report.options[1].is_bridging &&
                      report.options[2].is_bridging &&
                      report.options[2].leximin_vector == std::vector<int>{1, 1, 2, 2});

    // 16. Threshold coverage paired with persistent-minority protection regardless of tiny mass.
    suite.check("Majoritarian option threshold_coverage equals exact 0.96",
                std::fabs(report.options[1].threshold_coverage - 0.96), 1e-12);
    suite.require("Majoritarian option explicitly names small persistent minority A3 (mass=0.04, depth=1.8) in untenable_persistent_minorities",
                  report.options[1].untenable_persistent_minorities == std::vector<std::string>{"A3"});
    suite.require("Shallow untenable minority A4 (depth=0.2 < floor=0.5) is NOT flagged as persistent",
                  report.options[5].untenable_persistent_minorities.empty());

    // 17. Quality-Diversity archive by exact value_kind_signature preserves minority-serving niche "A3"!
    const auto it_a12 = report.quality_diversity_archive.find("A1+A2");
    const auto it_a13 = report.quality_diversity_archive.find("A1+A3");
    const auto it_a3 = report.quality_diversity_archive.find("A3");
    const auto it_a1 = report.quality_diversity_archive.find("A1");
    const auto it_none = report.quality_diversity_archive.find("none");

    suite.require("Quality-Diversity archive preserves every exact value-kind signature including minority niche A3",
                  it_a12 != report.quality_diversity_archive.end() &&
                      it_a12->second == std::vector<std::string>{"opt_majoritarian"} &&
                      it_a13 != report.quality_diversity_archive.end() &&
                      it_a13->second == std::vector<std::string>{"opt_bridge_strong"} &&
                      it_a3 != report.quality_diversity_archive.end() &&
                      it_a3->second == std::vector<std::string>{"opt_minority_craft"} &&
                      it_a1 != report.quality_diversity_archive.end() &&
                      it_a1->second == std::vector<std::string>{"opt_dominated"} &&
                      it_none != report.quality_diversity_archive.end() &&
                      it_none->second == std::vector<std::string>{"opt_bridge_robust", "opt_bridge_soft"});

    // 18. Distinct Pareto check proving a minority specialist undominated on A3 is retained alongside majoritarian plan.
    {
      const std::vector<ValueAttractorSpec> two_att = {
          {"Majority", "Majority", 0.96, 1.2, {1.0}},
          {"Minority", "Persistent Minority", 0.04, 1.8, {-1.0}},
      };
      const std::vector<PolicyOptionProfile> two_opts = {
          {"maj", "Majority Plan", {0.9}, {ir::Standing::Clear, ir::Standing::Untenable}, 0.9, false},
          {"min", "Minority Plan", {0.7}, {ir::Standing::Arguable, ir::Standing::Clear}, 0.85, false},
      };
      const auto r2 = evaluate_attractor_metrics(two_att, two_opts, cfg);
      suite.require("Product-order Pareto keeps minority-Clear option alongside majority-Clear option and ranks minority-bridging #1",
                    r2.pareto_undominated_ids == std::vector<std::string>{"maj", "min"} &&
                        r2.leximin_bridging_ranking == std::vector<std::string>{"min"} &&
                        r2.quality_diversity_archive.count("Majority") == 1 &&
                        r2.quality_diversity_archive.count("Minority") == 1);
    }
  }

  // 19. Strict input validation refusals (zero silent NaN/Inf or malformed inputs).
  {
    const auto complex = make_chain_complex(3);
    const FieldState good_st = make_field_state(complex, {1.0, 0.0});

    auto throws_invalid = [](auto&& fn) {
      try {
        fn();
      } catch (const std::invalid_argument&) {
        return true;
      }
      return false;
    };

    const bool r_zero_k = throws_invalid([&] {
      UrbanFieldParams p;
      p.field_dim = 0;
      (void)compute_field_energy(complex, good_st, p);
    });
    const bool r_neg_u = throws_invalid([&] {
      UrbanFieldParams p;
      p.default_u = 0.0;
      (void)compute_field_energy(complex, good_st, p);
    });
    const bool r_nan_phi = throws_invalid([&] {
      FieldState bad = good_st;
      bad.phi[0][0] = std::numeric_limits<double>::quiet_NaN();
      (void)compute_field_energy(complex, bad);
    });
    const bool r_bad_frozen = throws_invalid([&] {
      FieldEvolutionConfig cfg;
      cfg.frozen_edges = {99};
      (void)evolve_urban_field(complex, good_st, {}, cfg);
    });
    const bool r_empty_att = throws_invalid([&] {
      (void)evaluate_attractor_metrics({}, {});
    });
    const bool r_bad_rob = throws_invalid([&] {
      const std::vector<ValueAttractorSpec> att = {{"A1", "A1", 1.0, 1.0, {}}};
      const std::vector<PolicyOptionProfile> opts = {
          {"o1", "o1", {}, {ir::Standing::Clear}, 1.5, false}};
      (void)evaluate_attractor_metrics(att, opts);
    });
    const bool r_dup_opt = throws_invalid([&] {
      const std::vector<ValueAttractorSpec> att = {{"A1", "A1", 1.0, 1.0, {}}};
      const std::vector<PolicyOptionProfile> opts = {
          {"dup", "d1", {}, {ir::Standing::Clear}, 0.9, false},
          {"dup", "d2", {}, {ir::Standing::Arguable}, 0.8, false},
      };
      (void)evaluate_attractor_metrics(att, opts);
    });

    suite.require("Strict input validation refuses malformed field params, NaN states, out-of-range frozen edges, and invalid policy inputs",
                  r_zero_k && r_neg_u && r_nan_phi && r_bad_frozen && r_empty_att && r_bad_rob && r_dup_opt);
  }

  return suite.done();
}
