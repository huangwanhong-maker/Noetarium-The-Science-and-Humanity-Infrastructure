// Comprehensive verification suite for ploke::triangulate (ADR 0191):
//   1. Exact 2D Bowyer-Watson Delaunay + Edelsbrunner-Mucke Alpha-Complex Engine
//      (deduplication, cocircular grids, empty-circumcircle optimality, annular hole preservation,
//      bimodal cluster separation, Gabriel 1D ring extraction, collinear degenerate fallback).
//   2. Exact Acyclic Forman Discrete Morse Analyzer (valid disjoint matching, DFS cycle absence,
//      weak & strong discrete Morse inequalities, exact Euler identity on disks, annuli, bimodal
//      complexes, closed sphere S^2, and triangulated torus T^2).
//   3. Classical Dynamical System Triangulation -> phainein::ir::ManifestComplex
//      (auto-scaled alpha limit-cycle annulus preserving beta_1=1, rotational vortex dominant
//      Curl+Harmonic Hodge shares, ordered-trajectory empirical flux, conservative radial sink
//      dominant Gradient share & exact Stabilization divergence classification, U(1) Wilson action,
//      and SHA-256 fixity).
//   4. Quantum Dynamical System Triangulation -> phainein::ir::ManifestComplex:
//      - Mode A: 8x8 QWZ Brillouin torus Freudenthal triangulation (|V|=64, |E|=192, |F|=128,
//        chi=0, beta=(1,2,1), optimal Forman Morse c=(1,2,1), exact Wilson-Berry-Chern
//        correspondence C1 = 0, +1, -1, 0 at m = -3, -1, +1, +3, plaquette-by-plaquette FHS
//        agreement, exact local U(1) Bloch gauge invariance, and non-square torus dispatcher).
//      - Mode B: Open quantum density-matrix clouds (exact trace distances, isometric Classical
//        MDS, exact Pancharatnam-Berry solid-angle holonomy Omega/2 on octant & arbitrary Bloch
//        spherical triangles, discrete Stokes theorem on a 12-state Bloch latitude cap, mixed-state
//        decoherence suppression of Uhlmann phase, live GKSL Lindblad dissipative spiral, annular
//        quantum state cloud with beta_1=1, and 3-level qutrit ensemble).
//   5. Strict defensive input validation & LossManifest completeness audit.

#include <ploke/triangulate/triangulate.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

using namespace ploke::triangulate;

namespace {

template <class Fn>
bool throws_invalid_argument(Fn&& fn) {
  try {
    fn();
    return false;
  } catch (const std::invalid_argument&) {
    return true;
  } catch (...) {
    return false;
  }
}

// Pure spin-1/2 state |theta, phi> = (cos(theta/2), exp(i phi) sin(theta/2))^T.
std::vector<Complex> bloch_ket(double theta, double phi) {
  return {
      Complex(std::cos(0.5 * theta), 0.0),
      std::polar(std::sin(0.5 * theta), phi),
  };
}

// Qubit density matrix rho = (I + r * n . sigma) / 2 for Bloch vector (nx, ny, nz) and purity radius r.
Operator bloch_density(double nx, double ny, double nz, double r = 1.0) {
  Operator rho = Complex(0.5, 0.0) * Operator::identity(2);
  rho = rho + Complex(0.5 * r * nx, 0.0) * physis::quantum::pauli_x();
  rho = rho + Complex(0.5 * r * ny, 0.0) * physis::quantum::pauli_y();
  rho = rho + Complex(0.5 * r * nz, 0.0) * physis::quantum::pauli_z();
  return rho;
}

// Analytical spherical triangle solid angle Omega (van Oosterom & Strackee 1983) for unit vectors.
double spherical_triangle_solid_angle(
    const std::array<double, 3>& a,
    const std::array<double, 3>& b,
    const std::array<double, 3>& c) {
  auto dot3 = [](const std::array<double, 3>& u, const std::array<double, 3>& v) {
    return u[0] * v[0] + u[1] * v[1] + u[2] * v[2];
  };
  const std::array<double, 3> bxc{
      b[1] * c[2] - b[2] * c[1],
      b[2] * c[0] - b[0] * c[2],
      b[0] * c[1] - b[1] * c[0],
  };
  const double num = std::fabs(dot3(a, bxc));
  const double den = 1.0 + dot3(a, b) + dot3(b, c) + dot3(c, a);
  return 2.0 * std::atan2(num, den);
}

// Build a clean two-ring annular point cloud centered at the origin.
std::vector<std::array<double, 2>> make_annulus_points(
    std::size_t n_per_ring,
    double r_in,
    double r_out,
    double phase_offset = 0.0) {
  std::vector<std::array<double, 2>> pts;
  pts.reserve(2 * n_per_ring);
  const double two_pi = 2.0 * std::numbers::pi;
  for (std::size_t k = 0; k < n_per_ring; ++k) {
    const double th = two_pi * static_cast<double>(k) / static_cast<double>(n_per_ring);
    pts.push_back({r_in * std::cos(th), r_in * std::sin(th)});
  }
  for (std::size_t k = 0; k < n_per_ring; ++k) {
    const double th =
        two_pi * (static_cast<double>(k) + 0.5) / static_cast<double>(n_per_ring) + phase_offset;
    pts.push_back({r_out * std::cos(th), r_out * std::sin(th)});
  }
  return pts;
}

// Build a filled disk point cloud (origin + two concentric rings).
std::vector<std::array<double, 2>> make_disk_points() {
  std::vector<std::array<double, 2>> pts;
  pts.push_back({0.0, 0.0});
  const double two_pi = 2.0 * std::numbers::pi;
  for (std::size_t k = 0; k < 8; ++k) {
    const double th = two_pi * static_cast<double>(k) / 8.0;
    pts.push_back({0.5 * std::cos(th), 0.5 * std::sin(th)});
  }
  for (std::size_t k = 0; k < 16; ++k) {
    const double th = two_pi * static_cast<double>(k) / 16.0;
    pts.push_back({1.0 * std::cos(th), 1.0 * std::sin(th)});
  }
  return pts;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const double pi = std::numbers::pi;

  // ==========================================================================
  // Section 1: Exact 2D Bowyer-Watson Delaunay + Alpha-Complex + Forman Morse
  // ==========================================================================

  // 1.1 Cocircular 4x4 grid with exact & near-duplicates: deduplication, CCW area, empty circumcircle.
  {
    std::vector<std::array<double, 2>> grid;
    for (int i = 0; i < 4; ++i) {
      for (int j = 0; j < 4; ++j) {
        grid.push_back({static_cast<double>(i), static_cast<double>(j)});
      }
    }
    // Inject exact and sub-1e-12 near duplicates.
    grid.push_back({1.0, 2.0});
    grid.push_back({2.0 + 3e-13, 1.0 - 4e-13});

    const auto res = delaunay_alpha_triangulate_2d(grid, 0.0);
    bool all_ccw = true;
    double total_area = 0.0;
    double max_circum_violation = 0.0;

    for (std::size_t ti = 0; ti < res.triangles.size(); ++ti) {
      const auto& t = res.triangles[ti];
      const auto& pa = res.vertices[t[0]];
      const auto& pb = res.vertices[t[1]];
      const auto& pc = res.vertices[t[2]];
      const double a2 = (pb[0] - pa[0]) * (pc[1] - pa[1]) - (pb[1] - pa[1]) * (pc[0] - pa[0]);
      if (!(a2 > 0.0)) all_ccw = false;
      total_area += 0.5 * a2;

      // Exact circumcenter & empty-circumcircle verification against all vertices.
      const double d = 2.0 * a2;
      const double a_sq = pa[0] * pa[0] + pa[1] * pa[1];
      const double b_sq = pb[0] * pb[0] + pb[1] * pb[1];
      const double c_sq = pc[0] * pc[0] + pc[1] * pc[1];
      const double ux = (a_sq * (pb[1] - pc[1]) + b_sq * (pc[1] - pa[1]) + c_sq * (pa[1] - pb[1])) / d;
      const double uy = (a_sq * (pc[0] - pb[0]) + b_sq * (pa[0] - pc[0]) + c_sq * (pb[0] - pa[0])) / d;
      const double R = std::hypot(pa[0] - ux, pa[1] - uy);
      for (std::size_t vi = 0; vi < res.vertices.size(); ++vi) {
        if (vi == t[0] || vi == t[1] || vi == t[2]) continue;
        const double dv = std::hypot(res.vertices[vi][0] - ux, res.vertices[vi][1] - uy);
        if (dv < R) max_circum_violation = std::max(max_circum_violation, R - dv);
      }
    }

    const long long chi = static_cast<long long>(res.vertices.size()) -
                          static_cast<long long>(res.edges.size()) +
                          static_cast<long long>(res.triangles.size());

    s.require("Bowyer-Watson 4x4 cocircular grid deduplication, CCW orientation & topology (V=16, F=18, chi=1)",
              res.vertices.size() == 16 && res.triangles.size() == 18 && all_ccw && chi == 1 &&
                  !res.degenerate_collinear);
    s.check("Bowyer-Watson 4x4 grid total triangulated area error (exact = 9.0)",
            std::fabs(total_area - 9.0), 1e-12);
    s.check("Bowyer-Watson 4x4 grid Delaunay empty-circumcircle violation", max_circum_violation, 1e-11);
  }

  // 1.2 Alpha-complex hole preservation on an annulus vs filled Delaunay.
  {
    const auto pts = make_annulus_points(20, 0.85, 1.15);
    const auto full = delaunay_alpha_triangulate_2d(pts, 0.0);
    const auto alpha = delaunay_alpha_triangulate_2d(pts, 0.45);
    const auto m_full = forman_discrete_morse_2complex(full.vertices.size(), full.edges, full.triangles);
    const auto m_alpha = forman_discrete_morse_2complex(alpha.vertices.size(), alpha.edges, alpha.triangles);

    s.require("Full Delaunay fills annulus (beta=(1,0,0), chi=1) while alpha-pruning preserves exact hole (beta=(1,1,0), chi=0)",
              m_full.betti == std::array<std::size_t, 3>{1, 0, 0} && m_full.euler_chi == 1 &&
                  alpha.pruned_triangles > 0 && !alpha.triangles.empty() &&
                  m_alpha.betti == std::array<std::size_t, 3>{1, 1, 0} && m_alpha.euler_chi == 0);
    s.require("Forman Discrete Morse on disk & annulus is valid, acyclic, and attains optimal critical counts",
              m_full.is_valid_matching && m_full.is_acyclic && m_full.weak_morse_inequalities &&
                  m_full.strong_morse_inequalities && m_full.euler_identity_satisfied &&
                  m_full.c0 == 1 && m_full.c1 == 0 && m_full.c2 == 0 &&
                  m_alpha.is_valid_matching && m_alpha.is_acyclic && m_alpha.weak_morse_inequalities &&
                  m_alpha.strong_morse_inequalities && m_alpha.euler_identity_satisfied &&
                  m_alpha.c0 == 1 && m_alpha.c1 == 1 && m_alpha.c2 == 0);
  }

  // 1.3 Bimodal separated clusters -> alpha-pruning recovers beta_0 = 2.
  {
    std::vector<std::array<double, 2>> bimodal;
    for (int cluster = 0; cluster < 2; ++cluster) {
      const double cx = cluster == 0 ? -3.0 : +3.0;
      bimodal.push_back({cx, 0.0});
      for (std::size_t k = 0; k < 8; ++k) {
        const double th = 2.0 * pi * static_cast<double>(k) / 8.0;
        bimodal.push_back({cx + 0.5 * std::cos(th), 0.5 * std::sin(th)});
      }
    }
    const auto mesh = delaunay_alpha_triangulate_2d(bimodal, 0.6);
    const auto morse = forman_discrete_morse_2complex(mesh.vertices.size(), mesh.edges, mesh.triangles);
    s.require("Alpha-complex separates bimodal point cloud into beta_0=2, beta_1=0 with optimal Forman Morse c=(2,0,0)",
              morse.betti == std::array<std::size_t, 3>{2, 0, 0} && morse.euler_chi == 2 &&
                  morse.is_acyclic && morse.c0 == 2 && morse.c1 == 0 && morse.c2 == 0);
  }

  // 1.4 1D Gabriel circle preservation & collinear degenerate 1-complex fallback.
  {
    std::vector<std::array<double, 2>> ring;
    for (std::size_t k = 0; k < 20; ++k) {
      const double th = 2.0 * pi * static_cast<double>(k) / 20.0;
      ring.push_back({std::cos(th), std::sin(th)});
    }
    const auto ring_alpha = delaunay_alpha_triangulate_2d(ring, 0.40);
    const auto ring_morse =
        forman_discrete_morse_2complex(ring_alpha.vertices.size(), ring_alpha.edges, ring_alpha.triangles);

    std::vector<std::array<double, 2>> line;
    for (int k = 0; k < 8; ++k) {
      line.push_back({1.0 + 0.5 * static_cast<double>(k), -2.0 + 1.5 * static_cast<double>(k)});
    }
    const auto line_mesh = delaunay_alpha_triangulate_2d(line, 0.0);
    const auto line_morse =
        forman_discrete_morse_2complex(line_mesh.vertices.size(), line_mesh.edges, line_mesh.triangles);

    s.require("Edelsbrunner-Mucke Gabriel alpha-rule preserves 1D S^1 ring (V=20, E=20, F=0, beta=(1,1,0))",
              ring_alpha.vertices.size() == 20 && ring_alpha.edges.size() == 20 &&
                  ring_alpha.triangles.empty() &&
                  ring_morse.betti == std::array<std::size_t, 3>{1, 1, 0} &&
                  ring_morse.is_acyclic && ring_morse.euler_identity_satisfied);
    s.require("Collinear degenerate points cleanly fall back to valid 1-complex (V=8, E=7, F=0, chi=1)",
              line_mesh.degenerate_collinear && line_mesh.vertices.size() == 8 &&
                  line_mesh.edges.size() == 7 && line_mesh.triangles.empty() &&
                  line_morse.betti == std::array<std::size_t, 3>{1, 0, 0} &&
                  line_morse.is_acyclic && line_morse.euler_identity_satisfied);
  }

  // 1.5 Forman Discrete Morse on a closed 2-sphere S^2 (tetrahedron boundary) & small 0/1/2-vertex complexes.
  {
    const std::vector<std::array<std::size_t, 2>> tet_edges{
        {0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}};
    const std::vector<std::array<std::size_t, 3>> tet_faces{
        {0, 2, 1}, {0, 1, 3}, {0, 3, 2}, {1, 2, 3}};
    const auto m_s2 = forman_discrete_morse_2complex(4, tet_edges, tet_faces);

    const auto empty_mesh = delaunay_alpha_triangulate_2d({});
    const auto one_mesh = delaunay_alpha_triangulate_2d({{3.0, -4.0}});
    const auto two_mesh = delaunay_alpha_triangulate_2d({{0.0, 0.0}, {1.0, 0.0}});
    const auto m_two = forman_discrete_morse_2complex(2, two_mesh.edges, two_mesh.triangles);

    s.require("Forman Discrete Morse on closed S^2 tetrahedron achieves optimal c=(1,0,1), chi=2, zero cycles",
              m_s2.is_valid_matching && m_s2.is_acyclic &&
                  m_s2.betti == std::array<std::size_t, 3>{1, 0, 1} &&
                  m_s2.c0 == 1 && m_s2.c1 == 0 && m_s2.c2 == 1 &&
                  m_s2.euler_chi == 2 && m_s2.weak_morse_inequalities &&
                  m_s2.strong_morse_inequalities && m_s2.euler_identity_satisfied &&
                  empty_mesh.vertices.empty() && one_mesh.vertices.size() == 1 &&
                  two_mesh.edges.size() == 1 && m_two.euler_identity_satisfied);
  }

  // ==========================================================================
  // Section 2: Classical Dynamical System Triangulation -> ManifestComplex
  // ==========================================================================

  // 2.1 Annular limit-cycle trajectory with auto-scaled alpha (alpha_radius = 0) and vortex circulation.
  {
    ClassicalTriangulationSpec spec;
    spec.name = "limit_cycle_annulus_vortex";
    spec.points = make_annulus_points(20, 0.85, 1.15);
    spec.velocities.reserve(spec.points.size());
    for (const auto& p : spec.points) {
      // Pure CCW rotational field v = (-y, x) (div v = 0, curl v = +2).
      spec.velocities.push_back({-p[1], p[0]});
    }
    spec.alpha_radius = 0.0;  // auto-scale 2.2 * median_nearest_neighbor_dist
    spec.phase_scale = 0.5;

    const auto rep = triangulate_classical_dynamics(spec);

    // Also test irrotational harmonic vortex v = (-y, x) / (x^2 + y^2) on the same annulus!
    ClassicalTriangulationSpec harm_spec = spec;
    harm_spec.name = "limit_cycle_annulus_harmonic";
    harm_spec.velocities.clear();
    for (const auto& p : harm_spec.points) {
      const double r2 = p[0] * p[0] + p[1] * p[1];
      harm_spec.velocities.push_back({-p[1] / r2, p[0] / r2});
    }
    const auto harm_rep = triangulate_classical_dynamics(harm_spec);

    s.require("Classical limit-cycle annulus auto-alpha compiles valid ManifestComplex with beta=(1,1,0), chi=0 & SHA-256",
              rep.diagnostics.valid && rep.diagnostics.faces > 0 &&
                  rep.diagnostics.betti == std::vector<std::size_t>{1, 1, 0} &&
                  rep.diagnostics.euler_chi == 0 && rep.diagnostics.digest_hex.size() == 64 &&
                  rep.effective_alpha_radius > 0.0 && rep.hodge.harmonic_dim_h1 == 1);
    s.require("Classical limit-cycle Forman Morse inequalities c_k >= beta_k & exact Euler c0-c1+c2=chi",
              rep.morse.is_valid_matching && rep.morse.is_acyclic &&
                  rep.morse.weak_morse_inequalities && rep.morse.strong_morse_inequalities &&
                  rep.morse.euler_identity_satisfied && rep.morse.morse_euler == rep.diagnostics.euler_chi);
    s.check("Classical limit-cycle SpectralHodgeRep d1*d2 & orthogonality residual",
            std::max(rep.hodge.boundary_squared_norm, rep.hodge.orthogonality_error), 1e-13);
    s.require("Rotational limit-cycle flow yields dominant Curl+Harmonic Hodge share (> 0.90) & non-zero U(1) Wilson action",
              (rep.hodge.curl_fraction + rep.hodge.harmonic_fraction) > 0.90 &&
                  rep.hodge.gradient_fraction < 0.05 &&
                  harm_rep.hodge.harmonic_fraction > 0.85 &&
                  rep.gauge.wilson_action > 1e-3);
    s.check("Classical limit-cycle GaugeFieldRep(U1) local gauge invariance error",
            rep.gauge.gauge_invariance_error, 1e-13);

    // Pure rotation is divergence-free => all faces classified as Coupling (0 Stabilization).
    double max_abs_div = 0.0;
    for (double d : rep.face_divergences) max_abs_div = std::max(max_abs_div, std::fabs(d));
    s.require("Incompressible rotational field has zero discrete divergence & classifies all faces as FaceKind::Coupling",
              max_abs_div < 1e-12 && rep.coupling_faces == rep.diagnostics.faces &&
                  rep.contracting_faces == 0 && rep.diagnostics.stabilization_faces == 0);
  }

  // 2.2 Ordered trajectory without explicit velocities (empirical transition flux around annulus).
  {
    ClassicalTriangulationSpec spec;
    spec.name = "ordered_limit_cycle_trajectory";
    const std::size_t n_ring = 20;
    const double two_pi = 2.0 * pi;
    // Spiral/oscillate twice around an annular band so consecutive transitions follow CCW circulation.
    for (std::size_t k = 0; k < 2 * n_ring; ++k) {
      const double th = two_pi * static_cast<double>(k) / static_cast<double>(n_ring);
      const double r = (k % 2 == 0) ? 0.88 : 1.12;
      spec.points.push_back({r * std::cos(th), r * std::sin(th)});
    }
    // Add the second ring phase points to fill the band cleanly while walking CCW.
    spec.ordered_trajectory = true;
    spec.alpha_radius = 0.50;
    spec.phase_scale = 0.4;

    const auto rep = triangulate_classical_dynamics(spec);
    s.require("Ordered trajectory empirical transition flux recovers annular beta_1=1 & dominant non-gradient circulation",
              rep.diagnostics.valid && rep.diagnostics.betti == std::vector<std::size_t>{1, 1, 0} &&
                  (rep.hodge.curl_fraction + rep.hodge.harmonic_fraction) > 0.70 &&
                  rep.hodge.orthogonality_error < 1e-13 && rep.morse.is_acyclic &&
                  rep.morse.euler_identity_satisfied);
  }

  // 2.3 Conservative radial sink v(x, y) = (-x, -y) on a filled disk: exact Gradient share = 1, Stabilization faces!
  {
    ClassicalTriangulationSpec spec;
    spec.name = "conservative_radial_sink_disk";
    spec.points = make_disk_points();
    spec.velocities.reserve(spec.points.size());
    for (const auto& p : spec.points) {
      spec.velocities.push_back({-p[0], -p[1]});
    }
    spec.alpha_radius = 0.0;  // auto-scale keeps full disk triangulated
    spec.phase_scale = 0.5;

    const auto rep = triangulate_classical_dynamics(spec);

    double max_div_err = 0.0;
    for (double d : rep.face_divergences) {
      max_div_err = std::max(max_div_err, std::fabs(d - (-2.0)));
    }

    s.require("Conservative radial sink produces filled disk beta=(1,0,0), exact Gradient dominance & all Stabilization faces",
              rep.diagnostics.valid && rep.diagnostics.betti == std::vector<std::size_t>{1, 0, 0} &&
                  rep.diagnostics.euler_chi == 1 && rep.hodge.gradient_fraction > 1.0 - 1e-12 &&
                  rep.hodge.curl_fraction < 1e-12 && rep.hodge.harmonic_fraction < 1e-12 &&
                  rep.contracting_faces == rep.diagnostics.faces &&
                  rep.diagnostics.stabilization_faces == rep.diagnostics.faces &&
                  rep.diagnostics.coupling_faces == 0);
    s.check("Conservative radial sink exact FEM triangle divergence error (exact = -2.0)", max_div_err, 1e-12);
    s.check("Conservative radial sink flat U(1) Wilson action (zero vorticity)", rep.gauge.wilson_action, 1e-13);
  }

  // ==========================================================================
  // Section 3: Quantum Triangulation — Mode A (Brillouin Torus & Wilson-Berry-Chern)
  // ==========================================================================

  // 3.1 8x8 QWZ Brillouin torus across all 4 topological phases (m = -3, -1, +1, +3).
  {
    const std::size_t nk = 8;
    const auto q_m3 = triangulate_qwz_torus(nk, -3.0);
    const auto q_m1 = triangulate_qwz_torus(nk, -1.0);
    const auto q_p1 = triangulate_qwz_torus(nk, +1.0);
    const auto q_p3 = triangulate_qwz_torus(nk, +3.0);

    // Cross-check directly against ploke::topalg::discrete_chern_number.
    const auto model_m1 = ploke::topalg::qwz_chern_model(nk, -1.0);
    const auto model_p1 = ploke::topalg::qwz_chern_model(nk, +1.0);
    const auto fhs_m1 = ploke::topalg::discrete_chern_number(nk, nk, model_m1.lower_band_states);
    const auto fhs_p1 = ploke::topalg::discrete_chern_number(nk, nk, model_p1.lower_band_states);

    s.require("8x8 QWZ Freudenthal torus compiles exact ManifestComplex topology (V=64, E=192, F=128, chi=0, beta=(1,2,1))",
              q_m1.diagnostics.valid && q_m1.diagnostics.vertices == 64 &&
                  q_m1.diagnostics.edges == 192 && q_m1.diagnostics.faces == 128 &&
                  q_m1.diagnostics.euler_chi == 0 &&
                  q_m1.diagnostics.betti == std::vector<std::size_t>{1, 2, 1} &&
                  q_m1.hodge.harmonic_dim_h0 == 1 && q_m1.hodge.harmonic_dim_h1 == 2 &&
                  q_m1.hodge.harmonic_dim_h2 == 1);
    s.check("8x8 QWZ torus SpectralHodgeRep d1*d2 & orthogonality residual",
            std::max(q_m1.hodge.boundary_squared_norm, q_m1.hodge.orthogonality_error), 1e-13);
    s.require("8x8 QWZ torus Forman Discrete Morse achieves exact optimal torus critical counts c=(1,2,1) & zero cycles",
              q_m1.morse.is_valid_matching && q_m1.morse.is_acyclic &&
                  q_m1.morse.c0 == 1 && q_m1.morse.c1 == 2 && q_m1.morse.c2 == 1 &&
                  q_m1.morse.weak_morse_inequalities && q_m1.morse.strong_morse_inequalities &&
                  q_m1.morse.euler_identity_satisfied);

    s.require("Wilson-Berry-Chern correspondence: triangulated QWZ Chern C1 = 0, +1, -1, 0 at m = -3, -1, +1, +3",
              q_m3.triangulated_chern_integer == 0 && q_m1.triangulated_chern_integer == +1 &&
                  q_p1.triangulated_chern_integer == -1 && q_p3.triangulated_chern_integer == 0 &&
                  q_m1.triangulated_chern_integer == fhs_m1.chern_integer &&
                  q_p1.triangulated_chern_integer == fhs_p1.chern_integer);
    s.check("Triangulated Chern exact integer quantization error across all 4 QWZ phases",
            std::max({q_m3.chern_quantization_error, q_m1.chern_quantization_error,
                      q_p1.chern_quantization_error, q_p3.chern_quantization_error}),
            1e-12);

    // Verify exact plaquette-by-plaquette sum of paired Freudenthal triangles == FHS square curvature.
    double max_square_diff = 0.0;
    for (std::size_t sq = 0; sq < nk * nk; ++sq) {
      const double sum_m1 =
          q_m1.triangle_berry_curvatures[2 * sq] + q_m1.triangle_berry_curvatures[2 * sq + 1];
      const double sum_p1 =
          q_p1.triangle_berry_curvatures[2 * sq] + q_p1.triangle_berry_curvatures[2 * sq + 1];
      max_square_diff = std::max(max_square_diff, std::fabs(sum_m1 - fhs_m1.berry_curvature[sq]));
      max_square_diff = std::max(max_square_diff, std::fabs(sum_p1 - fhs_p1.berry_curvature[sq]));
    }
    s.check("Freudenthal paired-triangle Berry flux matches FHS square plaquette curvature identically",
            max_square_diff, 1e-13);

    // 3.2 Exact local U(1) Bloch gauge invariance under random site phases |psi_v> -> exp(i alpha_v) |psi_v>.
    auto gauged_states = model_m1.lower_band_states;
    calx::random::Stream rng(0x504C4F4B4534ULL, 1u, 2u, 3u);
    for (std::size_t v = 0; v < gauged_states.size(); ++v) {
      const double alpha = (2.0 * rng.uniform() - 1.0) * pi;
      const Complex phase = std::polar(1.0, alpha);
      for (Complex& amp : gauged_states[v]) amp *= phase;
    }
    const auto q_gauged = triangulate_quantum_band_torus(nk, nk, gauged_states);

    double max_tri_curv_diff = 0.0;
    for (std::size_t f = 0; f < q_m1.triangle_berry_curvatures.size(); ++f) {
      max_tri_curv_diff = std::max(
          max_tri_curv_diff,
          std::fabs(q_gauged.triangle_berry_curvatures[f] - q_m1.triangle_berry_curvatures[f]));
    }
    const double action_diff = std::fabs(q_gauged.gauge.wilson_action - q_m1.gauge.wilson_action);
    const double chern_diff = std::fabs(q_gauged.triangulated_chern_raw - q_m1.triangulated_chern_raw);

    s.check("Local U(1) Bloch gauge invariance of every triangle Berry curvature, Wilson action & Chern",
            std::max({max_tri_curv_diff, action_diff, chern_diff,
                      q_m1.gauge.gauge_invariance_error, q_gauged.gauge.gauge_invariance_error}),
            1e-13);
  }

  // 3.3 Non-square Brillouin torus (6 x 9) via unified `triangulate_quantum_dynamics` dispatcher.
  {
    const std::size_t nk1 = 6, nk2 = 9;
    std::vector<std::vector<Complex>> rect_states;
    rect_states.reserve(nk1 * nk2);
    const double m = -1.0;
    for (std::size_t i = 0; i < nk1; ++i) {
      const double kx = 2.0 * pi * static_cast<double>(i) / static_cast<double>(nk1);
      const double sx = std::sin(kx), cx = std::cos(kx);
      for (std::size_t j = 0; j < nk2; ++j) {
        const double ky = 2.0 * pi * static_cast<double>(j) / static_cast<double>(nk2);
        const double sy = std::sin(ky), cy = std::cos(ky);
        const double dz = m + cx + cy;
        const double r = std::sqrt(sx * sx + sy * sy + dz * dz);
        std::vector<Complex> psi(2);
        if (dz >= 0.0) {
          const double inv = 1.0 / std::sqrt(2.0 * r * (r + dz));
          psi[0] = Complex(-sx, sy) * inv;
          psi[1] = Complex(r + dz, 0.0) * inv;
        } else {
          const double inv = 1.0 / std::sqrt(2.0 * r * (r - dz));
          psi[0] = Complex(r - dz, 0.0) * inv;
          psi[1] = Complex(-sx, -sy) * inv;
        }
        rect_states.push_back(std::move(psi));
      }
    }

    QuantumDynamicsSpec qspec;
    qspec.mode = QuantumTriangulationMode::BandTorus;
    qspec.nk1 = nk1;
    qspec.nk2 = nk2;
    qspec.states_grid = std::move(rect_states);

    const auto rect_rep = triangulate_quantum_dynamics(qspec);
    s.require("Rectangular 6x9 QWZ torus via triangulate_quantum_dynamics gives V=54, E=162, F=108, beta=(1,2,1), C1=+1",
              rect_rep.diagnostics.valid && rect_rep.diagnostics.vertices == 54 &&
                  rect_rep.diagnostics.edges == 162 && rect_rep.diagnostics.faces == 108 &&
                  rect_rep.diagnostics.betti == std::vector<std::size_t>{1, 2, 1} &&
                  rect_rep.triangulated_chern_integer == +1 &&
                  rect_rep.chern_quantization_error < 1e-12);
  }

  // ==========================================================================
  // Section 4: Quantum Triangulation — Mode B (Open Quantum State Clouds)
  // ==========================================================================

  // 4.1 Positive-octant Bloch sphere triangle (|+z>, |+x>, |+y>) -> exact solid angle Omega/2 = pi/4!
  {
    const std::vector<Operator> octant{
        bloch_density(0.0, 0.0, 1.0, 1.0),
        bloch_density(1.0, 0.0, 0.0, 1.0),
        bloch_density(0.0, 1.0, 0.0, 1.0),
    };
    const auto rep = triangulate_quantum_state_cloud(octant, 0.0);

    const double expected_dist = std::sqrt(0.5);
    const double max_dist_err = std::max({
        std::fabs(rep.trace_distance_matrix(0, 1) - expected_dist),
        std::fabs(rep.trace_distance_matrix(1, 2) - expected_dist),
        std::fabs(rep.trace_distance_matrix(2, 0) - expected_dist),
    });
    const double expected_phase = 0.25 * pi;  // Omega = pi/2 => Omega/2 = pi/4
    const double hol_err =
        rep.triangle_holonomies.size() == 1
            ? std::fabs(std::fabs(rep.triangle_holonomies[0]) - expected_phase)
            : 1.0;

    s.require("Bloch-sphere octant triangle compiles valid ManifestComplex (V=3, E=3, F=1, chi=1) & exact Forman Morse",
              rep.diagnostics.valid && rep.diagnostics.vertices == 3 && rep.diagnostics.edges == 3 &&
                  rep.diagnostics.faces == 1 && rep.diagnostics.euler_chi == 1 &&
                  rep.morse.is_acyclic && rep.morse.euler_identity_satisfied);
    s.check("Bloch-sphere octant trace-distance & isometric Classical MDS embedding error",
            std::max(max_dist_err, rep.mds_stress), 1e-13);
    s.check("Bloch-sphere octant Pancharatnam-Berry holonomy matches exact solid angle Omega/2 = pi/4",
            hol_err, 1e-13);
  }

  // 4.2 Arbitrary asymmetric spherical triangle on the Bloch sphere -> exact van Oosterom-Strackee Omega/2!
  {
    auto unit_bloch = [](double theta, double phi) -> std::array<double, 3> {
      return {std::sin(theta) * std::cos(phi), std::sin(theta) * std::sin(phi), std::cos(theta)};
    };
    const auto n0 = unit_bloch(0.35, 0.10);
    const auto n1 = unit_bloch(1.25, 0.45);
    const auto n2 = unit_bloch(1.05, 1.85);
    const double expected_half_omega = 0.5 * spherical_triangle_solid_angle(n0, n1, n2);

    const std::vector<Operator> asym_tri{
        physis::quantum::pure_state(bloch_ket(0.35, 0.10)),
        physis::quantum::pure_state(bloch_ket(1.25, 0.45)),
        physis::quantum::pure_state(bloch_ket(1.05, 1.85)),
    };
    const auto rep = triangulate_quantum_state_cloud(asym_tri, 0.0);
    const double phase_err =
        rep.triangle_holonomies.size() == 1
            ? std::fabs(std::fabs(rep.triangle_holonomies[0]) - expected_half_omega)
            : 1.0;
    s.check("Asymmetric Bloch spherical triangle holonomy matches exact analytical solid angle Omega/2",
            phase_err, 1e-13);
  }

  // 4.3 Discrete Stokes theorem on a 12-state pure Bloch latitude cap (theta = pi/3).
  {
    const std::size_t n_pts = 12;
    const double theta = pi / 3.0;
    std::vector<Operator> cap_states;
    std::vector<std::array<double, 3>> bloch_vecs;
    cap_states.reserve(n_pts);
    bloch_vecs.reserve(n_pts);
    for (std::size_t k = 0; k < n_pts; ++k) {
      const double phi = 2.0 * pi * static_cast<double>(k) / static_cast<double>(n_pts);
      cap_states.push_back(physis::quantum::pure_state(bloch_ket(theta, phi)));
      bloch_vecs.push_back({std::sin(theta) * std::cos(phi), std::sin(theta) * std::sin(phi), std::cos(theta)});
    }
    // Exact geodesic polygon solid angle by fanning from vertex 0 across the 10 spherical triangles.
    double poly_omega = 0.0;
    for (std::size_t k = 1; k + 1 < n_pts; ++k) {
      poly_omega += spherical_triangle_solid_angle(bloch_vecs[0], bloch_vecs[k], bloch_vecs[k + 1]);
    }
    const auto rep = triangulate_quantum_state_cloud(cap_states, 0.0);
    const double stokes_err = std::fabs(std::fabs(rep.total_geometric_phase) - 0.5 * poly_omega);

    s.require("12-state Bloch latitude cap triangulates to disk (V=12, F=10, chi=1, isometric MDS stress < 1e-12)",
              rep.diagnostics.valid && rep.diagnostics.vertices == 12 && rep.diagnostics.faces == 10 &&
                  rep.diagnostics.euler_chi == 1 && rep.mds_stress < 1e-12 &&
                  rep.morse.is_acyclic && rep.morse.euler_identity_satisfied);
    s.check("Discrete Stokes theorem: sum of 10 triangle U(1) holonomies matches exact geodesic cap solid angle Omega/2",
            stokes_err, 1e-12);
  }

  // 4.4 Mixed-state decoherence suppression of Uhlmann geometric phase as Bloch purity decreases.
  {
    auto eval_at_r = [](double r) {
      return triangulate_quantum_state_cloud(
          {
              bloch_density(0.0, 0.0, 1.0, r),
              bloch_density(1.0, 0.0, 0.0, r),
              bloch_density(0.0, 1.0, 0.0, r),
          },
          0.0);
    };
    const auto r10 = eval_at_r(1.0);
    const auto r07 = eval_at_r(0.7);
    const auto r03 = eval_at_r(0.3);
    const auto r005 = eval_at_r(0.05);

    const double p10 = std::fabs(r10.total_geometric_phase);
    const double p07 = std::fabs(r07.total_geometric_phase);
    const double p03 = std::fabs(r03.total_geometric_phase);
    const double p005 = std::fabs(r005.total_geometric_phase);

    s.require("Mixed-state decoherence monotonically reduces purity, raises entropy & damps Uhlmann holonomy toward 0",
              r10.mean_purity > r07.mean_purity && r07.mean_purity > r03.mean_purity &&
                  r03.mean_purity > r005.mean_purity &&
                  r10.mean_von_neumann_entropy < r07.mean_von_neumann_entropy &&
                  r07.mean_von_neumann_entropy < r03.mean_von_neumann_entropy &&
                  r03.mean_von_neumann_entropy < r005.mean_von_neumann_entropy &&
                  p10 > p07 && p07 > p03 && p03 > p005 && p005 < 1e-2);
  }

  // 4.5 Live GKSL Lindblad open quantum dissipative spiral via `triangulate_quantum_dynamics` (StateCloud mode).
  {
    const Operator H = Complex(0.9, 0.0) * physis::quantum::pauli_z() +
                       Complex(0.35, 0.0) * physis::quantum::pauli_x();
    const Operator L_amp = Complex(std::sqrt(0.18), 0.0) * physis::quantum::lowering();
    const Operator L_deph = Complex(std::sqrt(0.06), 0.0) * physis::quantum::pauli_z();
    const auto lind = physis::quantum::lindbladian(H, {L_amp, L_deph});
    const auto prop = physis::quantum::propagator(lind, 0.22);

    Operator rho = physis::quantum::pure_state(bloch_ket(1.1, 0.0));
    std::vector<Operator> orbit;
    orbit.reserve(20);
    for (std::size_t step = 0; step < 20; ++step) {
      orbit.push_back(ploke::opalg::hermitian_part(rho));
      rho = physis::quantum::stepped(prop, rho);
    }

    QuantumDynamicsSpec qspec;
    qspec.mode = QuantumTriangulationMode::StateCloud;
    qspec.density_matrices = std::move(orbit);
    qspec.alpha_radius = 0.0;

    const auto rep = triangulate_quantum_dynamics(qspec);
    s.require("Open quantum GKSL Lindblad spiral compiles valid ManifestComplex with mixed entropy > 0 & Forman Euler",
              rep.diagnostics.valid && rep.diagnostics.vertices == 20 && rep.diagnostics.faces > 0 &&
                  rep.mean_purity > 0.5 && rep.mean_purity < 1.0 &&
                  rep.mean_von_neumann_entropy > 0.05 &&
                  rep.morse.is_valid_matching && rep.morse.is_acyclic &&
                  rep.morse.weak_morse_inequalities && rep.morse.euler_identity_satisfied);
    s.check("GKSL Lindblad state-cloud Hodge & GaugeFieldRep(U1) residual errors",
            std::max({rep.hodge.boundary_squared_norm, rep.hodge.orthogonality_error,
                      rep.gauge.gauge_invariance_error}),
            1e-13);
  }

  // 4.6 Alpha-pruned annular quantum state cloud (two concentric latitude rings -> beta_1 = 1) & qutrit (d = 3).
  {
    std::vector<Operator> q_annulus;
    const std::size_t n_ring = 16;
    for (std::size_t k = 0; k < n_ring; ++k) {
      const double phi = 2.0 * pi * static_cast<double>(k) / static_cast<double>(n_ring);
      q_annulus.push_back(bloch_density(std::cos(phi), std::sin(phi), 0.0, 0.55));
      q_annulus.push_back(bloch_density(std::cos(phi + pi / static_cast<double>(n_ring)),
                                        std::sin(phi + pi / static_cast<double>(n_ring)),
                                        0.0, 0.90));
    }
    const auto ann_rep = triangulate_quantum_state_cloud(q_annulus, 0.22);

    // 3-level qutrit pure-state triangle spanning |0>, (|0>+|1>)/sqrt(2), (|0>+i|1>+|2>)/sqrt(3).
    const std::vector<Operator> qutrits{
        physis::quantum::pure_state({Complex(1, 0), Complex(0, 0), Complex(0, 0)}),
        physis::quantum::pure_state({Complex(1, 0), Complex(1, 0), Complex(0, 0)}),
        physis::quantum::pure_state({Complex(1, 0), Complex(0, 1), Complex(1, 0)}),
        physis::quantum::pure_state({Complex(0, 0), Complex(1, 0), Complex(1, 0)}),
    };
    const auto qutrit_rep = triangulate_quantum_state_cloud(qutrits, 0.0);

    s.require("Alpha-pruned annular quantum state cloud preserves exact hole beta_1=1 & valid Forman Morse",
              ann_rep.diagnostics.valid && ann_rep.diagnostics.faces > 0 &&
                  ann_rep.diagnostics.betti == std::vector<std::size_t>{1, 1, 0} &&
                  ann_rep.morse.is_acyclic && ann_rep.morse.euler_identity_satisfied);
    s.require("3-level qutrit (d=3) density-matrix cloud compiles valid ManifestComplex with exact Hodge & Morse",
              qutrit_rep.diagnostics.valid && qutrit_rep.diagnostics.vertices == 4 &&
                  qutrit_rep.diagnostics.faces >= 2 &&
                  qutrit_rep.hodge.boundary_squared_norm < 1e-13 &&
                  qutrit_rep.gauge.gauge_invariance_error < 1e-13 &&
                  qutrit_rep.morse.is_acyclic && qutrit_rep.morse.euler_identity_satisfied);
  }

  // ==========================================================================
  // Section 5: Defensive Input Validation & LossManifest Audit
  // ==========================================================================

  {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    ClassicalTriangulationSpec bad_empty;
    ClassicalTriangulationSpec bad_vel;
    bad_vel.points = {{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}};
    bad_vel.velocities = {{1.0, 0.0}};  // size mismatch

    ClassicalTriangulationSpec bad_phase;
    bad_phase.points = {{0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}};
    bad_phase.phase_scale = nan;

    Operator non_herm(2);
    non_herm(0, 0) = 0.5;
    non_herm(1, 1) = 0.5;
    non_herm(0, 1) = Complex(0.2, 0.0);

    Operator bad_trace = Complex(0.7, 0.0) * Operator::identity(2);

    Operator non_psd(2);
    non_psd(0, 0) = 1.2;
    non_psd(1, 1) = -0.2;

    const bool all_rejected =
        throws_invalid_argument([&] { delaunay_alpha_triangulate_2d({{nan, 0.0}}); }) &&
        throws_invalid_argument([&] { delaunay_alpha_triangulate_2d({{0.0, 0.0}}, -1.0); }) &&
        throws_invalid_argument([&] { delaunay_alpha_triangulate_2d({{0.0, 0.0}}, inf); }) &&
        throws_invalid_argument([&] { forman_discrete_morse_2complex(2, {{0, 5}}, std::vector<std::array<std::size_t, 3>>{}); }) &&
        throws_invalid_argument([&] { forman_discrete_morse_2complex(3, {{0, 1}, {1, 2}}, std::vector<std::array<std::size_t, 3>>{{0, 1, 2}}); }) &&
        throws_invalid_argument([&] { triangulate_classical_dynamics(bad_empty); }) &&
        throws_invalid_argument([&] { triangulate_classical_dynamics(bad_vel); }) &&
        throws_invalid_argument([&] { triangulate_classical_dynamics(bad_phase); }) &&
        throws_invalid_argument([&] { triangulate_quantum_band_torus(1, 4, std::vector<std::vector<Complex>>(4, {Complex(1, 0)})); }) &&
        throws_invalid_argument([&] { triangulate_quantum_band_torus(2, 2, std::vector<std::vector<Complex>>(3, {Complex(1, 0)})); }) &&
        throws_invalid_argument([&] { triangulate_quantum_band_torus(2, 2, std::vector<std::vector<Complex>>(4, {Complex(0, 0)})); }) &&
        throws_invalid_argument([&] { triangulate_quantum_state_cloud({}); }) &&
        throws_invalid_argument([&] { triangulate_quantum_state_cloud({non_herm}); }) &&
        throws_invalid_argument([&] { triangulate_quantum_state_cloud({bad_trace}); }) &&
        throws_invalid_argument([&] { triangulate_quantum_state_cloud({non_psd}); }) &&
        throws_invalid_argument([&] { triangulate_quantum_state_cloud({bloch_density(0, 0, 1)}, -0.1); });

    s.require("Strict validation rejects NaN/Inf, negative radii, mismatched shapes, zero states & invalid density matrices",
              all_rejected);
  }

  {
    ClassicalTriangulationSpec cspec;
    cspec.points = make_disk_points();
    const auto crep = triangulate_classical_dynamics(cspec);
    const auto qtorus = triangulate_qwz_torus(4, -1.0);
    const auto qcloud = triangulate_quantum_state_cloud(
        {bloch_density(0, 0, 1), bloch_density(1, 0, 0), bloch_density(0, 1, 0)});

    auto manifest_ok = [](const phainein::rep::LossManifest& m) {
      return !m.representation_name.empty() && !m.algebraic_target.empty() &&
             !m.preserved.empty() && !m.lost.empty() && !m.reversible;
    };

    s.require("Every flagship triangulation functor emits a populated, non-empty phainein::rep::LossManifest",
              manifest_ok(crep.loss_manifest) && manifest_ok(qtorus.loss_manifest) &&
                  manifest_ok(qcloud.loss_manifest) &&
                  manifest_ok(crep.hodge.loss_manifest) && manifest_ok(crep.gauge.loss_manifest));
  }

  // ==========================================================================
  // Section 6: Hardening Regression Tests (C4, C5, M4, M7)
  // ==========================================================================

  // 6.1 C4: Symbolic infinite super-triangle Bowyer-Watson eliminates finite-M hull intrusion.
  {
    // Counterexample 1: 3 skinny points (circumradius ~ 10,000 >> 1,000).
    const std::vector<std::array<double, 2>> skinny3{{-1.0, 0.0}, {1.0, 0.0}, {0.0, 5e-5}};
    const auto mesh3 = delaunay_alpha_triangulate_2d(skinny3, 0.0);
    ClassicalTriangulationSpec cspec3;
    cspec3.points = skinny3;
    cspec3.disable_alpha_pruning = true;
    const auto crep3 = triangulate_classical_dynamics(cspec3);

    // Ultra-skinny 3 points (circumradius ~ 5e9).
    const auto mesh3_ultra = delaunay_alpha_triangulate_2d({{-1.0, 0.0}, {1.0, 0.0}, {0.0, 1e-10}}, 0.0);

    // Counterexample 2: 4 points with interior skinny vertex (0, 1e-5) inside hull triangle (0, 1, 3).
    // By Euler's formula F = 2n - 2 - h = 2(4) - 2 - 3 = 3 exact Delaunay triangles:
    // (0, 1, 2), (1, 3, 2), (3, 0, 2), preserving hull triangle (0, 1, 2) and hull edge (0, 1)!
    const std::vector<std::array<double, 2>> skinny4{{-1.0, 0.0}, {1.0, 0.0}, {0.0, 1e-5}, {0.0, 1.0}};
    const auto mesh4 = delaunay_alpha_triangulate_2d(skinny4, 0.0);
    bool has_hull_tri_012 = false;
    double area4 = 0.0;
    for (std::size_t i = 0; i < mesh4.triangles.size(); ++i) {
      area4 += mesh4.triangle_areas[i];
      if (mesh4.triangles[i] == std::array<std::size_t, 3>{0, 1, 2}) has_hull_tri_012 = true;
    }
    bool has_hull_edge_01 = false;
    for (const auto& e : mesh4.edges) {
      if (e == std::array<std::size_t, 2>{0, 1}) has_hull_edge_01 = true;
    }

    s.require("C4: Symbolic infinite super-triangle preserves skinny 3-pt (1 tri, 3 edges, b0=1) and 4-pt hull tri (0,1,2)",
              mesh3.raw_delaunay_triangles == 1 && mesh3.triangles.size() == 1 && mesh3.edges.size() == 3 &&
                  crep3.diagnostics.valid && crep3.diagnostics.betti == std::vector<std::size_t>{1, 0, 0} &&
                  mesh3_ultra.raw_delaunay_triangles == 1 && mesh3_ultra.edges.size() == 3 &&
                  mesh4.raw_delaunay_triangles == 3 && mesh4.triangles.size() == 3 &&
                  mesh4.edges.size() == 6 && has_hull_tri_012 && has_hull_edge_01 &&
                  std::fabs(area4 - 1.0) < 1e-12);
  }

  // 6.2 C5 & M7: Consistent 1e-8 trace tolerance in triangulate_quantum_state_cloud & m==1 MDS variance=1.0.
  {
    const Complex trace_bump(1.0 + 5e-9, 0.0);
    const std::vector<Operator> near_unit_trace{
        trace_bump * bloch_density(0.0, 0.0, 1.0, 0.8),
        trace_bump * bloch_density(1.0, 0.0, 0.0, 0.8),
        trace_bump * bloch_density(0.0, 1.0, 0.0, 0.8),
    };
    const auto rep_c5 = triangulate_quantum_state_cloud(near_unit_trace, 0.0);
    const auto rep_m1 = triangulate_quantum_state_cloud({bloch_density(0.0, 0.0, 1.0, 0.9)}, 0.0);

    s.require("C5 & M7: Accepts |Tr(rho)-1|=5e-9 consistently and reports mds_variance_explained=1.0 for m=1",
              rep_c5.diagnostics.valid && rep_c5.diagnostics.faces == 1 &&
                  rep_c5.mean_von_neumann_entropy > 0.0 &&
                  rep_m1.diagnostics.valid && rep_m1.mds_variance_explained == 1.0 &&
                  rep_m1.mds_stress == 0.0);
  }

  // 6.3 M4: Large-amplitude conservative gradient flow retains exact 0.0 Wilson vorticity via wrap_angle.
  {
    ClassicalTriangulationSpec gspec;
    gspec.points = make_disk_points();
    gspec.velocities.reserve(gspec.points.size());
    for (const auto& pt : gspec.points) {
      // Exact gradient of phi(x, y) = 20*x + 15*y + 8*x^2 - 6*y^2 (|J_e| >> pi on every edge!).
      gspec.velocities.push_back({20.0 + 16.0 * pt[0], 15.0 - 12.0 * pt[1]});
    }
    gspec.phase_scale = 1.0;
    gspec.disable_alpha_pruning = true;
    const auto grep = triangulate_classical_dynamics(gspec);
    double max_vort = 0.0;
    for (double v : grep.face_vorticities) max_vort = std::max(max_vort, std::fabs(v));
    double max_flow = 0.0;
    for (double f : grep.flow_cochain) max_flow = std::max(max_flow, std::fabs(f));
    s.require("M4: Large-amplitude conservative gradient flow (|J_e| > 2*pi) maintains exact zero Wilson vorticity",
              max_flow > 2.0 * pi && !grep.face_vorticities.empty() && max_vort < 1e-12);
  }

  return s.done();
}
