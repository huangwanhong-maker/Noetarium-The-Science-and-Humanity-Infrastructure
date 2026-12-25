// Structural mechanics: 2D pin-jointed truss analysis by the Direct Stiffness Method (DSM),
// exact nodal & global equilibrium checks, Clapeyron strain-energy verification, and exact
// Euler-Bernoulli beam bending & Euler column buckling. Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact linear elasticity & statics theorems): symmetric positive-semidefinite element
//     stiffness matrices, zero strain energy under rigid-body motions, exact nodal equilibrium
//     K u = F + R, global static balance (sum Fx = sum Fy = sum Mz = 0), exact Clapeyron work-energy
//     identity U = (1/2) u^T K u = (1/2) F^T u = sum_e N_e^2 L_e / (2 E_e A_e), and Euler-Bernoulli
//     closed-form deflections & buckling loads P_cr = pi^2 E I / (K L)^2.

#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace civil_engineering::structures {

inline constexpr double kPi = 3.14159265358979323846;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("civil_engineering::structures: ") + what);
}

// Gaussian elimination with partial pivoting for dense small-to-medium SPD linear systems A x = b.
inline std::vector<double> solve_linear(std::vector<std::vector<double>> A, std::vector<double> b) {
  const std::size_t n = b.size();
  for (std::size_t col = 0; col < n; ++col) {
    std::size_t piv = col;
    double best = std::fabs(A[col][col]);
    for (std::size_t row = col + 1; row < n; ++row) {
      const double v = std::fabs(A[row][col]);
      if (v > best) { best = v; piv = row; }
    }
    require(best > 1e-14, "singular stiffness matrix (mechanism or insufficient supports)");
    if (piv != col) {
      std::swap(A[col], A[piv]);
      std::swap(b[col], b[piv]);
    }
    const double diag = A[col][col];
    for (std::size_t row = col + 1; row < n; ++row) {
      const double fac = A[row][col] / diag;
      if (fac == 0.0) continue;
      for (std::size_t k = col; k < n; ++k) A[row][k] -= fac * A[col][k];
      b[row] -= fac * b[col];
    }
  }
  std::vector<double> x(n, 0.0);
  for (std::size_t i = n; i-- > 0;) {
    double s = b[i];
    for (std::size_t k = i + 1; k < n; ++k) s -= A[i][k] * x[k];
    x[i] = s / A[i][i];
  }
  return x;
}
}  // namespace detail

// ============================================================================================
// 1. 2D Pin-Jointed Truss Direct Stiffness Method (DSM)
// ============================================================================================

struct Node2D {
  double x_m   = 0.0;
  double y_m   = 0.0;
  bool   fix_x = false;  // Dirichlet boundary condition u_x = 0
  bool   fix_y = false;  // Dirichlet boundary condition u_y = 0
  double fx_N  = 0.0;    // applied external nodal load F_x [N]
  double fy_N  = 0.0;    // applied external nodal load F_y [N]
};

struct TrussMember {
  std::size_t n1 = 0;
  std::size_t n2 = 0;
  double young_E_Pa = 200.0e9;  // Young's modulus E [Pa] (structural steel ~200 GPa)
  double area_A_m2  = 1.0e-3;   // cross-sectional area A [m^2]
};

struct TrussSolution {
  std::vector<double> ux_m;              // nodal x-displacements [m]
  std::vector<double> uy_m;              // nodal y-displacements [m]
  std::vector<double> rx_N;              // support reaction forces R_x [N]
  std::vector<double> ry_N;              // support reaction forces R_y [N]
  std::vector<double> axial_force_N;     // member axial force N_e (+ tension, - compression) [N]
  std::vector<double> axial_stress_Pa;   // member axial stress sigma_e = N_e / A_e [Pa]
  double external_work_J         = 0.0;  // (1/2) F^T u
  double strain_energy_global_J  = 0.0;  // (1/2) u^T K u
  double strain_energy_members_J = 0.0;  // sum_e N_e^2 L_e / (2 E_e A_e)
  double clapeyron_residual_J    = 0.0;  // max pairwise discrepancy among the three energies
  double global_fx_residual_N    = 0.0;  // |sum (F_x + R_x)|
  double global_fy_residual_N    = 0.0;  // |sum (F_y + R_y)|
  double global_mz_residual_Nm   = 0.0;  // |sum (x*(F_y+R_y) - y*(F_x+R_x))|
};

inline TrussSolution solve_truss_2d(const std::vector<Node2D>& nodes,
                                    const std::vector<TrussMember>& members) {
  const std::size_t nn = nodes.size();
  detail::require(nn >= 2 && !members.empty(), "truss needs >= 2 nodes and >= 1 member");
  const std::size_t ndof = 2 * nn;

  std::vector<std::vector<double>> K(ndof, std::vector<double>(ndof, 0.0));
  std::vector<double> F(ndof, 0.0);
  std::vector<bool> fixed(ndof, false);
  for (std::size_t i = 0; i < nn; ++i) {
    F[2 * i] = nodes[i].fx_N;
    F[2 * i + 1] = nodes[i].fy_N;
    fixed[2 * i] = nodes[i].fix_x;
    fixed[2 * i + 1] = nodes[i].fix_y;
  }

  std::vector<double> mem_L(members.size(), 0.0);
  std::vector<double> mem_c(members.size(), 0.0);
  std::vector<double> mem_s(members.size(), 0.0);

  for (std::size_t e = 0; e < members.size(); ++e) {
    const auto& m = members[e];
    detail::require(m.n1 < nn && m.n2 < nn && m.n1 != m.n2, "valid distinct node indices required");
    detail::require(m.young_E_Pa > 0.0 && m.area_A_m2 > 0.0, "positive E and A required");
    const double dx = nodes[m.n2].x_m - nodes[m.n1].x_m;
    const double dy = nodes[m.n2].y_m - nodes[m.n1].y_m;
    const double L = std::hypot(dx, dy);
    detail::require(L > 0.0, "zero-length truss member forbidden");
    const double c = dx / L, s = dy / L;
    mem_L[e] = L; mem_c[e] = c; mem_s[e] = s;

    const double k = (m.young_E_Pa * m.area_A_m2) / L;
    const double ke[4][4] = {
        { k * c * c,  k * c * s, -k * c * c, -k * c * s},
        { k * c * s,  k * s * s, -k * c * s, -k * s * s},
        {-k * c * c, -k * c * s,  k * c * c,  k * c * s},
        {-k * c * s, -k * s * s,  k * c * s,  k * s * s},
    };
    const std::size_t dof[4] = {2 * m.n1, 2 * m.n1 + 1, 2 * m.n2, 2 * m.n2 + 1};
    for (int a = 0; a < 4; ++a)
      for (int b = 0; b < 4; ++b)
        K[dof[a]][dof[b]] += ke[a][b];
  }

  // Partition free DOFs and solve K_ff * u_f = F_f
  std::vector<std::size_t> free_dofs;
  for (std::size_t d = 0; d < ndof; ++d) if (!fixed[d]) free_dofs.push_back(d);
  detail::require(!free_dofs.empty(), "at least one free DOF required");

  const std::size_t nf = free_dofs.size();
  std::vector<std::vector<double>> Kff(nf, std::vector<double>(nf, 0.0));
  std::vector<double> Ff(nf, 0.0);
  for (std::size_t i = 0; i < nf; ++i) {
    Ff[i] = F[free_dofs[i]];
    for (std::size_t j = 0; j < nf; ++j) Kff[i][j] = K[free_dofs[i]][free_dofs[j]];
  }
  const auto uf = detail::solve_linear(Kff, Ff);
  std::vector<double> u(ndof, 0.0);
  for (std::size_t i = 0; i < nf; ++i) u[free_dofs[i]] = uf[i];

  // Reactions R = K u - F and Clapeyron energies
  std::vector<double> Ku(ndof, 0.0);
  for (std::size_t i = 0; i < ndof; ++i) {
    double sum = 0.0;
    for (std::size_t j = 0; j < ndof; ++j) sum += K[i][j] * u[j];
    Ku[i] = sum;
  }

  TrussSolution sol;
  sol.ux_m.resize(nn); sol.uy_m.resize(nn);
  sol.rx_N.resize(nn); sol.ry_N.resize(nn);
  double sum_fx = 0.0, sum_fy = 0.0, sum_mz = 0.0;
  for (std::size_t i = 0; i < nn; ++i) {
    sol.ux_m[i] = u[2 * i];
    sol.uy_m[i] = u[2 * i + 1];
    sol.rx_N[i] = Ku[2 * i] - F[2 * i];
    sol.ry_N[i] = Ku[2 * i + 1] - F[2 * i + 1];
    const double tot_fx = F[2 * i] + sol.rx_N[i];
    const double tot_fy = F[2 * i + 1] + sol.ry_N[i];
    sum_fx += tot_fx;
    sum_fy += tot_fy;
    sum_mz += nodes[i].x_m * tot_fy - nodes[i].y_m * tot_fx;
    sol.external_work_J += 0.5 * (F[2 * i] * u[2 * i] + F[2 * i + 1] * u[2 * i + 1]);
    sol.strain_energy_global_J += 0.5 * (Ku[2 * i] * u[2 * i] + Ku[2 * i + 1] * u[2 * i + 1]);
  }
  sol.global_fx_residual_N = std::fabs(sum_fx);
  sol.global_fy_residual_N = std::fabs(sum_fy);
  sol.global_mz_residual_Nm = std::fabs(sum_mz);

  sol.axial_force_N.resize(members.size());
  sol.axial_stress_Pa.resize(members.size());
  for (std::size_t e = 0; e < members.size(); ++e) {
    const auto& m = members[e];
    const double dl = mem_c[e] * (sol.ux_m[m.n2] - sol.ux_m[m.n1]) +
                      mem_s[e] * (sol.uy_m[m.n2] - sol.uy_m[m.n1]);
    const double N = (m.young_E_Pa * m.area_A_m2 / mem_L[e]) * dl;
    sol.axial_force_N[e] = N;
    sol.axial_stress_Pa[e] = N / m.area_A_m2;
    sol.strain_energy_members_J += (N * N * mem_L[e]) / (2.0 * m.young_E_Pa * m.area_A_m2);
  }
  sol.clapeyron_residual_J = std::max(
      std::fabs(sol.external_work_J - sol.strain_energy_global_J),
      std::fabs(sol.strain_energy_global_J - sol.strain_energy_members_J));
  return sol;
}

// ============================================================================================
// 2. Euler-Bernoulli Simply Supported Beam & Euler Column Buckling
// ============================================================================================

struct SimplySupportedPointLoad {
  double reaction_left_N   = 0.0;  // R_1 = P * (L - a) / L
  double reaction_right_N  = 0.0;  // R_2 = P * a / L
  double max_moment_Nm     = 0.0;  // M_max = P * a * (L - a) / L (at x = a)
  double deflection_load_m = 0.0;  // delta(a) = P * a^2 * (L - a)^2 / (3 E I L)
};

// Simply supported beam of span L with downward point load P at position a in (0, L).
inline SimplySupportedPointLoad simply_supported_point_load(double P_N, double a_m, double L_m,
                                                            double E_Pa, double I_m4) {
  detail::require(L_m > 0.0 && a_m > 0.0 && a_m < L_m && E_Pa > 0.0 && I_m4 > 0.0,
                  "0 < a < L and positive E, I required");
  const double b = L_m - a_m;
  return {
      P_N * b / L_m,
      P_N * a_m / L_m,
      P_N * a_m * b / L_m,
      (P_N * a_m * a_m * b * b) / (3.0 * E_Pa * I_m4 * L_m),
  };
}

// Exact Euler column critical buckling load P_cr = pi^2 * E * I / (K * L)^2.
// Effective length factor K: 1.0 (pinned-pinned), 0.5 (fixed-fixed), 2.0 (cantilever), 0.7 (fixed-pinned).
inline double euler_buckling_load_N(double E_Pa, double I_m4, double L_m, double K_eff = 1.0) {
  detail::require(E_Pa > 0.0 && I_m4 > 0.0 && L_m > 0.0 && K_eff > 0.0,
                  "positive E, I, L, K_eff required");
  const double Le = K_eff * L_m;
  return (kPi * kPi * E_Pa * I_m4) / (Le * Le);
}

}  // namespace civil_engineering::structures
