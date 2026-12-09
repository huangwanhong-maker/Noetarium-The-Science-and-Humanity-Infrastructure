// Checks of physical_computing::memristive::HPMemristor and BoundedMemristor (memristor.hpp).
//
// HP memristor without a window, driven by I₀ sin ωt from w/D = 0.1 (the state stays inside the film):
// - the memristance is M(q) = M(q₀) − k q with k = (R_off − R_on) μ_v R_on/D² (relative 1e-9, RK4);
// - the flux ∫ v dt (Simpson) is φ(q) = M(q₀) q − k q²/2 (relative 1e-8);
// - each lobe encloses (2/3) k I₀³/ω at ω and at 10ω, the collapse with frequency (relative 1e-6).
// - With Joglekar's window (p = 2) and a voltage drive that would push the state through the film, it stays in
//   [0, 1].
// The monograph's bounded memristor (ch. 38, EC6), in its periodic state under V₀ sin ωt at ω = β:
// - at V₀ = 0.005 the area of a lobe against (2/3) α W₀ V₀³ ω/(ω² + β²) (relative 10 ε², ε the small parameter
//   α V₀ (g_max − g_min)/√(ω² + β²) of the monograph);
// - the net area of the loop against the monograph's 3π α² W₀ |g_max + g_min − 2g₀| V₀⁴ β ω/(4(ω² + β²)(4ω² + β²))
//   (relative 10 ε²), and its ratio to the claim the same at V₀/2 (the V₀⁴ law; relative 10 ε²).
// Printed: the monograph's own case (V₀ = 0.8, ω = 2π) by RK4: its loop area on the second cycle, against EC6's
// value by Euler's method.

#include <cmath>
#include <cstdio>
#include <numbers>

#include "calx/verification/check.hpp"
#include "physical_computing/memristive/memristor.hpp"

using namespace physical_computing;
using memristive::BoundedMemristor;
using memristive::HPMemristor;
using memristive::HPParameters;

namespace {
// The numerical lobe area ∫₀^{π/ω} v (di/dt) dt (Simpson), the net area, and the M(q) and flux errors.
struct HPRun {
  double lobe = 0, worst_m = 0, flux_err = 0;
};
HPRun run_hp(double I0, double omega, int n) {
  HPMemristor m({}, 0.1);
  const double k = m.charge_slope(), m0 = m.memristance(), T = std::numbers::pi / omega, h = T / n;
  auto i = [&](double t) { return I0 * std::sin(omega * t); };
  HPRun r;
  double flux = 0, prev_v = m.memristance() * i(0);
  std::vector<double> v(n + 1), di(n + 1);
  v[0] = prev_v, di[0] = I0 * omega;
  for (int s = 1; s <= n; s++) {
    m.step(i, (s - 1) * h, h, true);
    const double t = s * h, q = I0 * (1 - std::cos(omega * t)) / omega;
    r.worst_m = std::max(r.worst_m, std::fabs(m.memristance() / (m0 - k * q) - 1));
    v[s] = m.memristance() * i(t), di[s] = I0 * omega * std::cos(omega * t);
  }
  double lobe = 0;
  for (int s = 0; s <= n; s++) {
    const double w = (s == 0 || s == n) ? 1 : (s % 2 ? 4 : 2);
    lobe += w * v[s] * di[s], flux += w * v[s];
  }
  r.lobe = std::fabs(lobe * h / 3);
  flux *= h / 3;
  const double q = 2 * I0 / omega;
  r.flux_err = flux / (m0 * q - 0.5 * k * q * q) - 1;
  return r;
}
// Periodic state of the bounded law: lobe (positive half) and net areas over one period after `settle` periods.
void bounded_areas(const BoundedMemristor& b, double v0, double omega, int settle, double& lobe, double& net) {
  const int n = 4000;
  const double T = 2 * std::numbers::pi / omega, h = T / n;
  auto v = [&](double t) { return v0 * std::sin(omega * t); };
  double g = b.g_rest, t = 0;
  for (int c = 0; c < settle; c++)
    for (int s = 0; s < n; s++) g = b.step(g, v, t, h), t += h;
  // Simpson over one period of g V V̇.
  std::vector<double> f(n + 1);
  for (int s = 0; s <= n; s++) {
    f[s] = g * v(t) * v0 * omega * std::cos(omega * t);
    if (s < n) g = b.step(g, v, t, h), t += h;
  }
  lobe = net = 0;
  for (int s = 0; s <= n; s++) {
    const double w = (s == 0 || s == n) ? 1 : (s % 2 ? 4 : 2);
    net += w * f[s];
  }
  for (int s = 0; s <= n / 2; s++) {
    const double w = (s == 0 || s == n / 2) ? 1 : (s % 2 ? 4 : 2);
    lobe += w * f[s];
  }
  net *= h / 3, lobe *= h / 3;
}
}  // namespace

int main() {
  calx::verification::Suite s;
  HPMemristor ref;
  const double k = ref.charge_slope(), I0 = 1e-4, om = 2 * std::numbers::pi;
  const auto a = run_hp(I0, om, 20000), b = run_hp(I0, 10 * om, 20000);
  s.check("HP without a window: M(q) = M(q₀) − k q along the run", a.worst_m, 1e-9);
  s.check("HP without a window: the flux ∫ v dt against φ(q)", a.flux_err, 1e-8);
  s.check("HP: lobe area at ω against (2/3) k I₀³/ω", a.lobe / (2.0 / 3.0 * k * I0 * I0 * I0 / om) - 1, 1e-6);
  s.check("HP: lobe area at 10ω against (2/3) k I₀³/(10ω) (collapse)", b.lobe / (2.0 / 3.0 * k * I0 * I0 * I0 / (10 * om)) - 1, 1e-6);
  std::printf("      HP: k = %.4e Ω/C; lobe areas %.4e and %.4e W at 1 Hz and 10 Hz\n", k, a.lobe, b.lobe);
  {
    HPParameters hp;
    hp.window = 2;
    HPMemristor w(hp, 0.5);
    auto v = [&](double t) { return 1.0 * std::sin(2 * std::numbers::pi * t); };
    double lo = 1, hi = 0;
    for (int st = 0; st < 40000; st++) w.step(v, st * 1e-4, 1e-4, false), lo = std::min(lo, w.state()), hi = std::max(hi, w.state());
    s.require("HP with Joglekar's window (p = 2): the state stays in [0, 1] under 1 V at 1 Hz", !w.left_film(),
              "w/D from " + std::to_string(lo) + " to " + std::to_string(hi));
  }
  // The monograph's bounded law.
  {
    const BoundedMemristor bm;
    const double omega = bm.relaxation;
    double l1, n1, l2, n2;
    const double v0 = 0.005;
    bounded_areas(bm, v0, omega, 12, l1, n1);
    bounded_areas(bm, v0 / 2, omega, 12, l2, n2);
    const double eps = bm.gain * v0 * (bm.g_max - bm.g_min) / std::hypot(omega, bm.relaxation);
    s.check("bounded law: lobe area against the monograph's (2/3) α W₀ V₀³ ω/(ω² + β²)", std::fabs(l1) / bm.claimed_lobe_area(v0, omega) - 1, 10 * eps * eps);
    const double r1 = std::fabs(n1) / bm.claimed_net_area(v0, omega), r2 = std::fabs(n2) / bm.claimed_net_area(v0 / 2, omega);
    std::printf("      bounded law at ω = β: ε = %.4f; net area %.6e (claimed %.6e), ratio %.6f; at V₀/2 ratio %.6f\n", eps, std::fabs(n1),
                bm.claimed_net_area(v0, omega), r1, r2);
    s.check("bounded law: net area against the monograph's 3π formula", r1 - 1, 10 * eps * eps);
    s.check("bounded law: the net area follows V₀⁴ (ratios at V₀ and V₀/2 agree)", r1 / r2 - 1, 10 * eps * eps);
    // The monograph's own case.
    double lobe, net;
    bounded_areas(bm, 0.8, 2 * std::numbers::pi, 1, lobe, net);
    std::printf("      the monograph's case V₀ = 0.8, ω = 2π: lobe %.6f, net area on the second cycle %.6f (EC6 reports 0.002731)\n", std::fabs(lobe), std::fabs(net));
  }
  return s.done();
}
