#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ploke::hodge_magnetic_helmholtz {

// 2D Discrete Torus (2x2 Periodic Grid) 3-Way Helmholtz-Hodge Decomposition & Exact Parseval Conservation:
// Complex T^2: V = 4 vertices (00,10,01,11), E = 8 directed edges (4 horiz + 4 vert), F = 4 faces (chi = 0, beta1 = 2).
// Exact coboundary matrices d0 (8x4) and d1 (4x8) satisfy d1 * d0 == 0 identically!
// Any discrete wind/traffic 1-cochain f in R^8 decomposes orthogonally into:
//   f = f_grad (im d0)  +  f_curl (im d1^T)  +  f_harm (ker d0^T intersect ker d1, dim = beta1 = 2)!
// Exact 3-way Parseval energy identity:
//   ||f||^2 == ||f_grad||^2 + ||f_curl||^2 + ||f_harm||^2
// Canonical parametric field: f = grad_amp * d0(phi) + curl_amp * d1^T(psi) + harm_x * h_x + harm_y * h_y,
//   with phi = (1,-1,0,0), psi = (1,-1,0,0) => ||d0(phi)||^2 = 12, ||d1^T(psi)||^2 = 12, ||h_x||^2 = ||h_y||^2 = 4.
// At (1.0, 1.0, 1.5, 0.5): E_grad = 12, E_curl = 12, E_harm = 10, E_total = 34 exact!
struct TorusHelmholtzAudit {
  double grad_amp = 1.0;
  double curl_amp = 1.0;
  double harm_x = 1.5;
  double harm_y = 0.5;

  double total_energy = 0.0;        // 34.0
  double grad_energy = 0.0;         // 12.0
  double curl_energy = 0.0;         // 12.0
  double harmonic_energy = 0.0;     // 10.0
  double parseval_err = 0.0;        // |E_tot - (E_grad + E_curl + E_harm)| == 0
  double max_orthogonality_err = 0.0; // max pairwise inner products == 0
  double d1_d0_cochain_err = 0.0;   // ||d1 * d0||_inf == 0
  double harm_div_curl_err = 0.0;   // ||d0^T f_harm|| + ||d1 f_harm|| == 0
  bool helmholtz_certified = false;

  std::vector<double> harm_sweep;
  std::vector<double> harm_share_sweep;
};

inline TorusHelmholtzAudit audit_torus_helmholtz(double grad_amp = 1.0,
                                                 double curl_amp = 1.0,
                                                 double harm_x = 1.5,
                                                 double harm_y = 0.5) {
  TorusHelmholtzAudit rep{};
  rep.grad_amp = std::clamp(grad_amp, 0.0, 4.0);
  rep.curl_amp = std::clamp(curl_amp, 0.0, 4.0);
  rep.harm_x = std::clamp(harm_x, 0.0, 4.0);
  rep.harm_y = std::clamp(harm_y, 0.0, 4.0);

  // Vertices: idx(x,y) = x + 2*y for x,y in {0,1}.
  // Edges 0..3 (horizontal): e_{x,k} from (x,y) -> (1-x, y) for k = x + 2*y.
  // Edges 4..7 (vertical):   e_{y,k} from (x,y) -> (x, 1-y) for k = x + 2*y.
  std::array<std::array<double, 4>, 8> d0{};
  for (int y = 0; y < 2; ++y) {
    for (int x = 0; x < 2; ++x) {
      const std::size_t k = static_cast<std::size_t>(x + 2 * y);
      const std::size_t u = k;
      const std::size_t vx = static_cast<std::size_t>((1 - x) + 2 * y);
      const std::size_t vy = static_cast<std::size_t>(x + 2 * (1 - y));
      d0[k][u] = -1.0;
      d0[k][vx] = 1.0;
      d0[4 + k][u] = -1.0;
      d0[4 + k][vy] = 1.0;
    }
  }
  // Faces 0..3: f_{x,y} has boundary +e_{x,(x,y)} + e_{y,(1-x,y)} - e_{x,(x,1-y)} - e_{y,(x,y)}
  std::array<std::array<double, 8>, 4> d1{};
  for (int y = 0; y < 2; ++y) {
    for (int x = 0; x < 2; ++x) {
      const std::size_t f = static_cast<std::size_t>(x + 2 * y);
      const std::size_t ex_bot = f;
      const std::size_t ey_right = 4 + static_cast<std::size_t>((1 - x) + 2 * y);
      const std::size_t ex_top = static_cast<std::size_t>(x + 2 * (1 - y));
      const std::size_t ey_left = 4 + f;
      d1[f][ex_bot] += 1.0;
      d1[f][ey_right] += 1.0;
      d1[f][ex_top] -= 1.0;
      d1[f][ey_left] -= 1.0;
    }
  }

  // Verify cochain identity d1 * d0 == 0 identically:
  double cochain_err = 0.0;
  for (std::size_t f = 0; f < 4; ++f) {
    for (std::size_t v = 0; v < 4; ++v) {
      double acc = 0.0;
      for (std::size_t e = 0; e < 8; ++e) acc += d1[f][e] * d0[e][v];
      cochain_err = std::max(cochain_err, std::abs(acc));
    }
  }
  rep.d1_d0_cochain_err = cochain_err;

  // Build composite field f:
  const std::array<double, 4> phi{rep.grad_amp, -rep.grad_amp, 0.0, 0.0};
  const std::array<double, 4> psi{rep.curl_amp, -rep.curl_amp, 0.0, 0.0};
  std::array<double, 8> f_tot{};
  for (std::size_t e = 0; e < 8; ++e) {
    double g = 0.0, c = 0.0;
    for (std::size_t v = 0; v < 4; ++v) g += d0[e][v] * phi[v];
    for (std::size_t fa = 0; fa < 4; ++fa) c += d1[fa][e] * psi[fa];
    const double h = (e < 4) ? rep.harm_x : rep.harm_y;
    f_tot[e] = g + c + h;
  }

  // Algorithmic Hodge projection using exact pseudoinverse of L0 = d0^T d0 and L2 = d1 d1^T on 2x2 torus!
  // On 2x2 torus, L0 = L2 has eigenvalues {0, 4, 4, 8} on eigenvectors:
  //   e0=(1,1,1,1)/2 (lam=0), e1=(1,-1,1,-1)/2 (lam=4), e2=(1,1,-1,-1)/2 (lam=4), e3=(1,-1,-1,1)/2 (lam=8)!
  auto apply_L_pinv = [](const std::array<double, 4>& rhs) {
    const double c1 = 0.5 * (rhs[0] - rhs[1] + rhs[2] - rhs[3]);
    const double c2 = 0.5 * (rhs[0] + rhs[1] - rhs[2] - rhs[3]);
    const double c3 = 0.5 * (rhs[0] - rhs[1] - rhs[2] + rhs[3]);
    // Check eigenvalues of 2x2 torus Laplacian L0 = d0^T d0:
    // Each vertex has 2 horiz edges to x-neighbor (weight 2) and 2 vert edges to y-neighbor (weight 2) => degree 4:
    // L0 = [[4,-2,-2,0],[-2,4,0,-2],[-2,0,4,-2],[0,-2,-2,4]]
    // L0*e1 = 4*e1 (exact!), L0*e2 = 4*e2 (exact!), L0*e3 = 8*e3 (exact!)
    std::array<double, 4> x{};
    const double w1 = c1 / 4.0;
    const double w2 = c2 / 4.0;
    const double w3 = c3 / 8.0;
    x[0] = 0.5 * (w1 + w2 + w3);
    x[1] = 0.5 * (-w1 + w2 - w3);
    x[2] = 0.5 * (w1 - w2 - w3);
    x[3] = 0.5 * (-w1 - w2 + w3);
    return x;
  };

  std::array<double, 4> div_f{}, curl_f{};
  for (std::size_t v = 0; v < 4; ++v) {
    for (std::size_t e = 0; e < 8; ++e) div_f[v] += d0[e][v] * f_tot[e];
  }
  for (std::size_t fa = 0; fa < 4; ++fa) {
    for (std::size_t e = 0; e < 8; ++e) curl_f[fa] += d1[fa][e] * f_tot[e];
  }
  const auto phi_rec = apply_L_pinv(div_f);
  const auto psi_rec = apply_L_pinv(curl_f);

  std::array<double, 8> f_grad{}, f_curl{}, f_harm{};
  for (std::size_t e = 0; e < 8; ++e) {
    for (std::size_t v = 0; v < 4; ++v) f_grad[e] += d0[e][v] * phi_rec[v];
    for (std::size_t fa = 0; fa < 4; ++fa) f_curl[e] += d1[fa][e] * psi_rec[fa];
    f_harm[e] = f_tot[e] - f_grad[e] - f_curl[e];
  }

  auto dot8 = [](const std::array<double, 8>& a, const std::array<double, 8>& b) {
    double s = 0.0;
    for (std::size_t i = 0; i < 8; ++i) s += a[i] * b[i];
    return s;
  };
  rep.total_energy = dot8(f_tot, f_tot);
  rep.grad_energy = dot8(f_grad, f_grad);
  rep.curl_energy = dot8(f_curl, f_curl);
  rep.harmonic_energy = dot8(f_harm, f_harm);
  rep.parseval_err = std::abs(rep.total_energy - (rep.grad_energy + rep.curl_energy + rep.harmonic_energy));
  rep.max_orthogonality_err = std::max({std::abs(dot8(f_grad, f_curl)),
                                        std::abs(dot8(f_grad, f_harm)),
                                        std::abs(dot8(f_curl, f_harm))});

  double hdc = 0.0;
  for (std::size_t v = 0; v < 4; ++v) {
    double s = 0.0;
    for (std::size_t e = 0; e < 8; ++e) s += d0[e][v] * f_harm[e];
    hdc += std::abs(s);
  }
  for (std::size_t fa = 0; fa < 4; ++fa) {
    double s = 0.0;
    for (std::size_t e = 0; e < 8; ++e) s += d1[fa][e] * f_harm[e];
    hdc += std::abs(s);
  }
  rep.harm_div_curl_err = hdc;
  rep.helmholtz_certified =
      (rep.d1_d0_cochain_err < 1e-13 && rep.parseval_err < 1e-12 &&
       rep.max_orthogonality_err < 1e-12 && rep.harm_div_curl_err < 1e-12);

  const double non_harm = rep.grad_energy + rep.curl_energy;
  for (int i = 0; i <= 8; ++i) {
    const double hx = 0.5 * static_cast<double>(i);  // 0.0 .. 4.0
    const double eh = 4.0 * (hx * hx + rep.harm_y * rep.harm_y);
    rep.harm_sweep.push_back(hx);
    rep.harm_share_sweep.push_back((non_harm + eh > 1e-12) ? (eh / (non_harm + eh)) : 0.0);
  }
  return rep;
}

}  // namespace ploke::hodge_magnetic_helmholtz
