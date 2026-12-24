#pragma once
// Pure, zero-I/O symplectic Sitnikov integrator (Yoshida 4th order, configurable D)
// and AD23 Hierarchical Kozai-Lidov Triple + Tidal Dissipation Clock-Fibre vs Direct
// Secular-ODE Integrator for astronomy::symbolic.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

namespace astronomy::symbolic {

namespace detail {
inline double kepler_radius(double t, double ecc) {
  constexpr double two_pi = 2.0 * std::numbers::pi;
  double M = std::remainder(t, two_pi);
  double E = M + ecc * std::sin(M);
  for (int i = 0; i < 30; ++i) {
    const double d = (E - ecc * std::sin(E) - M) / (1.0 - ecc * std::cos(E));
    E -= d;
    if (std::fabs(d) < 1e-15) break;
  }
  return 0.5 * (1.0 - ecc * std::cos(E));
}

inline double sitnikov_force(double z, double t, double ecc) {
  const double r = kepler_radius(t, ecc);
  const double s = z * z + r * r;
  return -z / (s * std::sqrt(s));
}

inline void yoshida4_step(double& z, double& v, double& t, double h, double ecc) {
  const double c = std::cbrt(2.0);
  const double w1 = 1.0 / (2.0 - c);
  const double w0 = -c * w1;
  const double w[3] = {w1, w0, w1};
  for (double a : w) {
    const double k = a * h;
    z += 0.5 * k * v;
    t += 0.5 * k;
    v += k * sitnikov_force(z, t, ecc);
    z += 0.5 * k * v;
    t += 0.5 * k;
  }
}
}  // namespace detail

struct SitnikovRun {
  std::vector<std::uint8_t> word;
  double min_gap_periods{0.0};
  double max_gap_periods{0.0};
  bool escaped{false};
};

// Integrate the Sitnikov problem with base step h = 2*pi / denom_D for K plane crossings.
inline SitnikovRun integrate_sitnikov(double ecc, double v0, double t0, std::size_t crossings, int denom_D = 1600) {
  constexpr double two_pi = 2.0 * std::numbers::pi;
  SitnikovRun out;
  out.word.reserve(crossings);
  out.min_gap_periods = 1e9;
  out.max_gap_periods = 0.0;

  double z = 0.0, v = v0, t = t0;
  const double base_h = two_pi / static_cast<double>(denom_D);

  for (std::size_t c = 0; c < crossings; ++c) {
    const double start_t = t;
    const long n0 = static_cast<long>(std::floor(t / two_pi));
    z = 0.0;
    const double sign = (v > 0.0) ? 1.0 : -1.0;
    detail::yoshida4_step(z, v, t, base_h, ecc);
    bool crossed = false;
    for (long i = 0; i < 20000000L; ++i) {
      const double z0 = z, v_prev = v, t_prev = t;
      double hh = base_h * (std::fabs(z) > 8.0 ? std::min(25.0, std::pow(std::fabs(z) / 8.0, 1.5)) : 1.0);
      if (hh > 0.25) hh = 0.25;
      detail::yoshida4_step(z, v, t, hh, ecc);
      if (z * sign <= 0.0) {
        double a = 0.0, b = hh;
        for (int k = 0; k < 60; ++k) {
          const double m = 0.5 * (a + b);
          z = z0;
          v = v_prev;
          t = t_prev;
          detail::yoshida4_step(z, v, t, m, ecc);
          if (z * sign <= 0.0)
            b = m;
          else
            a = m;
        }
        z = 0.0;
        crossed = true;
        break;
      }
      if (std::fabs(z) > 60.0 && 0.5 * v * v - 1.0 / std::fabs(z) > 0.0) break;
      if (t - start_t > two_pi * 30.0) break;
    }
    if (!crossed) {
      out.escaped = true;
      break;
    }
    const long sym = static_cast<long>(std::floor(t / two_pi)) - n0;
    out.word.push_back(static_cast<std::uint8_t>(sym < 0 ? 0 : (sym > 255 ? 255 : sym)));
    const double gap = (t - start_t) / two_pi;
    if (gap < out.min_gap_periods) out.min_gap_periods = gap;
    if (gap > out.max_gap_periods) out.max_gap_periods = gap;
  }
  return out;
}

// AD23: Hierarchical Kozai-Lidov triple with equilibrium tidal dissipation (Hut 1981 / Naoz 2016).
// Dimensionless secular quadrupole + GR apsidal precession + equilibrium tides:
// State: (a, e, omega, inc) with conserved Kozai integral Jz = sqrt(1 - e^2) cos(inc)
// in the pure quadrupole limit, broken monotonically by tidal dissipation.
struct KozaiTidalParams {
  double a0{1.0};          // initial inner semi-major axis (dimensionless)
  double e0{0.1};          // initial inner eccentricity
  double inc0{1.221730476}; // initial mutual inclination (~70 deg > 39.2 deg Kozai threshold)
  double omega0{0.4};      // initial argument of pericenter (rad)
  double k_gr{0.02};       // GR pericenter precession ratio
  double k_tide{2.5e-5};   // tidal dissipation strength (Hut 1981 equilibrium tide coefficient)
  double t_end{25.0};      // dimensionless Kozai timescales
  int steps{25000};
};

struct KozaiTidalState {
  double a{};
  double e{};
  double omega{};
  double inc{};
};

struct KozaiTidalSummary {
  double final_a_direct{};
  double final_e_direct{};
  double max_e_direct{};
  double final_a_clock_fibre_closed{};
  double final_e_clock_fibre_closed{};
  double final_a_clock_fibre_open{};
  double rel_err_a_closed{};
  double rel_err_a_open{};
  double max_adiabatic_ratio{};
  int kozai_peaks_closed{};
  int kozai_peaks_open{};
};

namespace detail {
inline void kozai_rhs(const KozaiTidalState& s, const KozaiTidalParams& p,
                      double& da, double& de, double& domega, double& dinc) {
  const double e = std::clamp(s.e, 1e-6, 0.995);
  const double e2 = e * e;
  const double one_m_e2 = std::max(1e-6, 1.0 - e2);
  const double sq = std::sqrt(one_m_e2);
  const double ci = std::cos(s.inc);
  const double si = std::sin(s.inc);
  const double s2w = std::sin(2.0 * s.omega);

  // Quadrupole Kozai-Lidov rates (dimensionless t_K = 1):
  const double de_kl = 2.5 * e * sq * si * si * s2w;
  const double dw_kl = (2.0 * one_m_e2 + 5.0 * (ci * ci - one_m_e2) * std::sin(s.omega) * std::sin(s.omega)) / sq;
  const double dw_gr = p.k_gr / (std::pow(s.a, 2.5) * one_m_e2);
  const double di_kl = -2.5 * e2 * si * ci * s2w / sq;

  // Equilibrium tides (Hut 1981, steep pericenter scaling a^-8 * (1-e^2)^-6.5):
  const double f1 = 1.0 + (31.0 / 2.0) * e2 + (255.0 / 8.0) * e2 * e2;
  const double f2 = 1.0 + (15.0 / 4.0) * e2 + (15.0 / 8.0) * e2 * e2;
  const double tide_fac = p.k_tide * std::pow(s.a, -8.0) * std::pow(one_m_e2, -6.5);
  const double de_tide = -tide_fac * e * (9.0 * f2 - (11.0 / 2.0) * one_m_e2 * f2) * 0.12;
  const double da_tide = -2.0 * s.a * tide_fac * (e2 / one_m_e2) * f1 * 0.08;

  da = da_tide;
  de = de_kl + de_tide;
  domega = dw_kl + dw_gr;
  dinc = di_kl;
}
}  // namespace detail

// Direct RK4 integration of the coupled Kozai-Lidov + tidal ODE, compared against:
//   (1) Closed-loop (bidirectional) Beta-Laplace Clock-Fibre impulse compiler (zero fitted parameters):
//       conservative Kozai+GR clock ticks at eccentricity maxima, applying the exact Beta(1/2, 7) = 2048/3003
//       and Beta(1/2, 6) = 512/693 Laplace-method tidal impulse with implicit a^8 flow and feeding (a, e) back
//       into the conservative clock's GR precession rate;
//   (2) Open-loop (unidirectional) Clock-Fibre compiler without feedback (demonstrating earlier failure).
inline KozaiTidalSummary run_ad23_kozai_tidal_benchmark(const KozaiTidalParams& p) {
  constexpr double beta_a = 2048.0 / 3003.0;  // exact Beta(1/2, 7) for (1 - e^2)^(-7.5)
  constexpr double beta_e = 512.0 / 693.0;    // exact Beta(1/2, 6) for (1 - e^2)^(-6.5)

  KozaiTidalState cur{p.a0, p.e0, p.omega0, p.inc0};
  KozaiTidalState cf{p.a0, p.e0, p.omega0, p.inc0};
  KozaiTidalState ol_clk{p.a0, p.e0, p.omega0, p.inc0};
  double a_ol = p.a0;

  KozaiTidalParams p_clk = p;
  p_clk.k_tide = 0.0;

  const double dt = p.t_end / static_cast<double>(p.steps);
  double max_e = cur.e;
  double prev_e = cf.e, prev_prev_e = cf.e;
  double ol_prev_e = ol_clk.e, ol_prev_prev_e = ol_clk.e;
  double max_eta = 0.0;
  int peaks_closed = 0;
  int peaks_open = 0;

  auto rk4 = [&](KozaiTidalState& st, double h, const KozaiTidalParams& pp) {
    double da1, de1, dw1, di1;
    detail::kozai_rhs(st, pp, da1, de1, dw1, di1);
    KozaiTidalState s2{st.a + 0.5 * h * da1, st.e + 0.5 * h * de1, st.omega + 0.5 * h * dw1, st.inc + 0.5 * h * di1};
    double da2, de2, dw2, di2;
    detail::kozai_rhs(s2, pp, da2, de2, dw2, di2);
    KozaiTidalState s3{st.a + 0.5 * h * da2, st.e + 0.5 * h * de2, st.omega + 0.5 * h * dw2, st.inc + 0.5 * h * di2};
    double da3, de3, dw3, di3;
    detail::kozai_rhs(s3, pp, da3, de3, dw3, di3);
    KozaiTidalState s4{st.a + h * da3, st.e + h * de3, st.omega + h * dw3, st.inc + h * di3};
    double da4, de4, dw4, di4;
    detail::kozai_rhs(s4, pp, da4, de4, dw4, di4);
    st.a = std::max(0.05, st.a + (h / 6.0) * (da1 + 2.0 * da2 + 2.0 * da3 + da4));
    st.e = std::clamp(st.e + (h / 6.0) * (de1 + 2.0 * de2 + 2.0 * de3 + de4), 1e-6, 0.995);
    st.omega += (h / 6.0) * (dw1 + 2.0 * dw2 + 2.0 * dw3 + dw4);
    st.inc += (h / 6.0) * (di1 + 2.0 * di2 + 2.0 * di3 + di4);
  };

  for (int i = 0; i < p.steps; ++i) {
    rk4(cur, dt, p);
    if (cur.e > max_e) max_e = cur.e;

    // Closed-loop conservative clock tick + analytical Beta-Laplace tidal fibre + state feedback.
    prev_prev_e = prev_e;
    prev_e = cf.e;
    const KozaiTidalState cf_prev = cf;
    rk4(cf, dt, p_clk);
    if (i >= 2 && prev_e > prev_prev_e && prev_e > cf.e && prev_e > 0.35) {
      ++peaks_closed;
      const double ap = cf_prev.a;
      const double ep = std::clamp(cf_prev.e, 1e-4, 0.992);
      const double ome2 = std::max(1e-6, 1.0 - ep * ep);
      const double sq = std::sqrt(ome2);
      const double ci = std::cos(cf_prev.inc);
      const double si = std::sin(cf_prev.inc);
      const double dw_p =
          (2.0 * ome2 + 5.0 * (ci * ci - ome2) * std::sin(cf_prev.omega) * std::sin(cf_prev.omega)) / sq +
          p.k_gr / (std::pow(ap, 2.5) * ome2);
      const double abs_edd = std::max(1e-9, std::fabs(5.0 * ep * sq * si * si * std::cos(2.0 * cf_prev.omega) * dw_p));
      const double tau_base = std::sqrt(ome2 / (ep * abs_edd));
      const double dt_a = tau_base * beta_a;
      const double dt_e = tau_base * beta_e;
      const double e2 = ep * ep;
      const double f1 = 1.0 + 15.5 * e2 + (255.0 / 8.0) * e2 * e2;
      const double f2 = 1.0 + 3.75 * e2 + 1.875 * e2 * e2;
      const double ca = 2.0 * p.k_tide * std::pow(ome2, -7.5) * e2 * f1 * 0.08;
      const double ap8 = std::pow(ap, 8.0);
      const double eta = (8.0 * ca * dt_a) / std::max(1e-18, ap8);
      if (eta > max_eta) max_eta = eta;
      const double a_new = std::pow(std::max(std::pow(0.05, 8.0), ap8 - 8.0 * ca * dt_a), 0.125);
      const double a_mid = 0.5 * (ap + a_new);
      const double de_step =
          -p.k_tide * std::pow(a_mid, -8.0) * std::pow(ome2, -6.5) * ep * (9.0 * f2 - 5.5 * ome2 * f2) * 0.12 * dt_e;
      cf.a = a_new;
      cf.e = std::clamp(cf.e + de_step, 1e-6, 0.995);
    }

    // Open-loop unidirectional clock -> fibre (no feedback to clock).
    ol_prev_prev_e = ol_prev_e;
    ol_prev_e = ol_clk.e;
    const KozaiTidalState ol_prev = ol_clk;
    rk4(ol_clk, dt, p_clk);
    if (i >= 2 && ol_prev_e > ol_prev_prev_e && ol_prev_e > ol_clk.e && ol_prev_e > 0.35) {
      ++peaks_open;
      const double ep = std::clamp(ol_prev.e, 1e-4, 0.992);
      const double ome2 = std::max(1e-6, 1.0 - ep * ep);
      const double sq = std::sqrt(ome2);
      const double ci = std::cos(ol_prev.inc);
      const double si = std::sin(ol_prev.inc);
      const double dw_p =
          (2.0 * ome2 + 5.0 * (ci * ci - ome2) * std::sin(ol_prev.omega) * std::sin(ol_prev.omega)) / sq +
          p.k_gr / (std::pow(p.a0, 2.5) * ome2);
      const double abs_edd = std::max(1e-9, std::fabs(5.0 * ep * sq * si * si * std::cos(2.0 * ol_prev.omega) * dw_p));
      const double dt_a = std::sqrt(ome2 / (ep * abs_edd)) * beta_a;
      const double e2 = ep * ep;
      const double f1 = 1.0 + 15.5 * e2 + (255.0 / 8.0) * e2 * e2;
      const double ca = 2.0 * p.k_tide * std::pow(ome2, -7.5) * e2 * f1 * 0.08;
      a_ol = std::pow(std::max(std::pow(0.05, 8.0), std::pow(a_ol, 8.0) - 8.0 * ca * dt_a), 0.125);
    }
  }

  KozaiTidalSummary sum;
  sum.final_a_direct = cur.a;
  sum.final_e_direct = cur.e;
  sum.max_e_direct = max_e;
  sum.final_a_clock_fibre_closed = cf.a;
  sum.final_e_clock_fibre_closed = cf.e;
  sum.final_a_clock_fibre_open = a_ol;
  sum.rel_err_a_closed = std::fabs(cf.a - cur.a) / std::max(1e-12, cur.a);
  sum.rel_err_a_open = std::fabs(a_ol - cur.a) / std::max(1e-12, cur.a);
  sum.max_adiabatic_ratio = max_eta;
  sum.kozai_peaks_closed = peaks_closed;
  sum.kozai_peaks_open = peaks_open;
  return sum;
}

}  // namespace astronomy::symbolic
