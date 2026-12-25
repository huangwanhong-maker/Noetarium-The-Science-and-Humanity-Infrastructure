// Cell Biology — Cell Cycle & Size Homeostasis: Tyson-Novák eukaryotic CDK1-APC/C mitotic switch-oscillator with
// DNA-damage checkpoint arrest, and bacterial/eukaryotic size control laws (Sizer, Timer, Adder — Taheri-Araghi et al. 2015).
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0284)

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace cell_biology::cycle {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("cell_biology::cycle: ") + what);
}
}  // namespace detail

// ---- 1. Tyson-Novák (2001) Eukaryotic Cell-Cycle Switch & Mitotic Oscillator ------------------------------------------------
// Authentic 4-variable Tyson-Novák (2001, J. Theor. Biol. 210, 249-263) minimal eukaryotic cell cycle:
//   X : Cyclin B-CDK1 complex (mitotic driver)
//   Y : APC/Cdh1 (mutual antagonist of X: degrades X, while X phosphorylates & inactivates Y -> bistable G1/M switch!)
//   Z : APC/Cdc20 (activated slowly by high X in mitosis, degrades X to trigger mitotic exit & cell division M -> M/2)
//   M : Cell mass growing exponentially at rate mu (doubling time ln(2)/mu)
// Raising DNA-damage checkpoint inhibition k_checkpoint prevents X from tripping the G1/M bistable switch (arrest!).

struct CellCycleParams {
  double k1 = 0.04;           // Cyclin synthesis rate per unit mass (min^-1)
  double k2p = 0.04;          // Basal cyclin degradation
  double k2pp = 1.0;          // Cdh1-driven cyclin degradation
  double k2ppp = 0.0;         // Direct Cdc20 cyclin degradation (0 in Tyson-Novák 2001 minimal model: Cdc20 acts via Cdh1)
  double k3p = 1.0;           // Cdh1 reactivation rate (Cdc14/basal)
  double k3pp = 10.0;         // Cdc20-assisted Cdh1 reactivation
  double J3 = 0.04;           // Cdh1 activation Michaelis constant
  double k4 = 35.0;           // CDK1-driven Cdh1 inactivation
  double J4 = 0.04;           // Cdh1 inactivation Michaelis constant
  double k5p = 0.005;         // Basal Cdc20 activation
  double k5pp = 0.2;          // CDK1-driven Cdc20 activation
  double J5 = 0.3;            // CDK1 threshold for Cdc20
  double n_hill = 4.0;        // Cooperativity of mitotic exit switch
  double k6 = 0.1;            // Cdc20 inactivation rate
  double mu = 0.005;          // Mass growth rate (doubling time ln(2)/0.005 = 138.6 min)
  double k_checkpoint = 0.0;  // DNA-damage checkpoint CDK1 inhibition (0 = healthy cycling, >= 1.5 = arrest)
  double X_mitosis = 0.30;
  double X_div = 0.10;
};

struct CellCycleTrace {
  std::vector<double> t_min;
  std::vector<double> cdk1;
  std::vector<double> apc;
  std::vector<double> mass;
  std::vector<double> division_times;
  std::vector<double> division_masses;
  bool arrested = false;
  double mean_cycle_period_min = 0.0;
};

inline CellCycleTrace simulate_cell_cycle(double t_end_min = 800.0, const CellCycleParams& p = {}, double dt = 0.05) {
  detail::require(t_end_min > 0.0 && dt > 0.0 && p.mu > 0.0, "invalid cell-cycle simulation params");
  using Vec4 = std::array<double, 4>;  // X (CDK1), Y (Cdh1), Z (Cdc20), M (mass)
  Vec4 s = {0.02, 0.98, 0.01, 0.50};

  auto rhs = [&](const Vec4& y) -> Vec4 {
    const double X = std::max(0.0, y[0]);
    const double Y = std::clamp(y[1], 0.0, 1.0);
    const double Z = std::clamp(y[2], 0.0, 1.0);
    const double M = std::max(0.0, y[3]);
    const double MX = M * X;
    const double MXn = std::pow(MX, p.n_hill);
    const double Jn = std::pow(p.J5, p.n_hill);
    // Exact Tyson & Novák (2001, J. Theor. Biol. 210, 249-263) minimal eukaryotic cell cycle equations:
    const double dX = p.k1 - (p.k2p + p.k2pp * Y + p.k2ppp * Z + p.k_checkpoint) * X;
    const double dY = (p.k3p + p.k3pp * Z) * (1.0 - Y) / (p.J3 + 1.0 - Y) - (p.k4 * MX * Y) / (p.J4 + Y);
    const double dZ = p.k5p + p.k5pp * MXn / (Jn + MXn) - p.k6 * Z;
    const double dM = p.mu * M;
    return {dX, dY, dZ, dM};
  };
  auto add = [](const Vec4& a, const Vec4& b, double sc) {
    return Vec4{a[0] + sc * b[0], a[1] + sc * b[1], a[2] + sc * b[2], a[3] + sc * b[3]};
  };

  CellCycleTrace out;
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end_min / dt));
  const std::size_t stride = std::max<std::size_t>(1, steps / 600);
  double t = 0.0;
  bool in_mitosis = false;

  for (std::size_t i = 0; i <= steps; ++i) {
    if (i % stride == 0 || i == steps) {
      out.t_min.push_back(t);
      out.cdk1.push_back(s[0]);
      out.apc.push_back(s[1]);
      out.mass.push_back(s[3]);
    }
    if (i == steps) break;

    const double prev_X = s[0];
    const Vec4 k1 = rhs(s);
    const Vec4 k2 = rhs(add(s, k1, 0.5 * dt));
    const Vec4 k3 = rhs(add(s, k2, 0.5 * dt));
    const Vec4 k4 = rhs(add(s, k3, dt));
    for (std::size_t j = 0; j < 4; ++j) s[j] += (dt / 6.0) * (k1[j] + 2.0 * k2[j] + 2.0 * k3[j] + k4[j]);
    s[0] = std::max(0.0, s[0]);
    s[1] = std::clamp(s[1], 0.0, 1.0);
    s[2] = std::max(0.0, s[2]);
    t += dt;

    if (s[0] >= p.X_mitosis) in_mitosis = true;
    if (in_mitosis && prev_X >= p.X_div && s[0] < p.X_div) {
      out.division_times.push_back(t);
      out.division_masses.push_back(s[3]);
      s[3] *= 0.5;
      in_mitosis = false;
    }
  }

  out.arrested = out.division_times.empty();
  if (out.division_times.size() >= 2) {
    double sum_p = 0.0;
    for (std::size_t i = 1; i < out.division_times.size(); ++i) sum_p += (out.division_times[i] - out.division_times[i - 1]);
    out.mean_cycle_period_min = sum_p / static_cast<double>(out.division_times.size() - 1);
  }
  return out;
}

// ---- 2. Cell-Size Homeostasis Laws: Sizer, Adder, Timer (Taheri-Araghi et al. 2015) ----------------------------------------

enum class SizeControlLaw { Sizer, Adder, Timer };

struct SizeTrajectory {
  std::vector<double> birth_volumes;
  std::vector<double> division_volumes;
  double final_deviation_from_target = 0.0;
};

// Simulates deterministic cell-size recursion across `generations` symmetric divisions:
//   - Sizer: V_div = 2 * V_target                 => V_b(n+1) = V_target in 1 generation
//   - Adder: V_div = V_b(n) + Delta               => V_b(n+1) = 0.5 * (V_b(n) + Delta), |V_b(n) - Delta| = 2^-n |V_b(0) - Delta|
//   - Timer: V_div = V_b(n) * exp(mu * tau_div)   => fails to correct perturbation when mu * tau_div == ln(2)!
inline SizeTrajectory simulate_size_homeostasis(SizeControlLaw law, double initial_birth_vol,
                                                double target_vol = 1.0, std::size_t generations = 12,
                                                double timer_growth_factor = 2.0) {
  detail::require(initial_birth_vol > 0.0 && target_vol > 0.0 && generations >= 1, "invalid size-control parameters");
  SizeTrajectory out;
  double vb = initial_birth_vol;
  for (std::size_t g = 0; g < generations; ++g) {
    double vd = 0.0;
    if (law == SizeControlLaw::Sizer) vd = 2.0 * target_vol;
    else if (law == SizeControlLaw::Adder) vd = vb + target_vol;
    else vd = vb * timer_growth_factor;
    out.birth_volumes.push_back(vb);
    out.division_volumes.push_back(vd);
    vb = 0.5 * vd;
  }
  out.final_deviation_from_target = std::fabs(out.birth_volumes.back() - target_vol);
  return out;
}

}  // namespace cell_biology::cycle
