// Checks of physical_computing::spintronics::SkyrmionTrack (skyrmion_track.hpp).
//
// - Profile: the 360° wall's topological charge by quadrature is −1 (1e-8).
// - Force: π ∫ (rθ' + sin θ cos θ) dr against the brute-force sum of (∂ₓm)·(m × ŷ) over a square grid of 0.25 nm
//   with central differences of m (relative 1e-3, the grid's second-order error).
// - Free motion (no edges, no notches): the direction of travel is the Hall angle atan2(−G, αD) (1e-9 rad).
// - Notches without edges, F = 1.5 F_c: ten slots take ten Adler periods ((α²D² + G²)/(αD)) d/√(F² − F_c²)
//   (relative 1e-4, the interpolation of the crossings).
// - Edge guidance at F = 0.5 F_max: the steady velocity along the track is F/(αD) and the transverse position the
//   root of F_edge(y) = G F/(αD) (relative 1e-6 and 1e-3 nm after 60 relaxation times).
// - Annihilation: at 0.99 F_max the skyrmion survives, at 1.01 F_max it reaches the edge.
// - Depinning without edges (motion along x overdamped): at 0.98 F_c the skyrmion stays in its slot, at 1.02 F_c
//   it passes two slots within four Adler periods. On the track the edge pushes along x through G, and the force at which a sudden current depins is
//   printed (a finding: below F_c).
// - Shift register: a window of pulse lengths at 1.3 F_c moves one skyrmion one slot at each of three pulses
//   (each followed by 5 ns at rest); at its middle, the pattern 1, 0, 1, 1 lands three slots on (within d/20).
// Printed: Q, D, G, αD, the current density at depinning, the energy per slot of a shift against the monograph's
// 5–40 fJ.

#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

#include "calx/verification/check.hpp"
#include "physical_computing/spintronics/skyrmion_track.hpp"

using namespace physical_computing;
using spintronics::Skyrmion;
using spintronics::SkyrmionTrack;

int main() {
  calx::verification::Suite s;
  const SkyrmionTrack tr;
  const auto& p = tr.parameters();
  const double G = tr.gyrocoupling(), aD = tr.damped_dissipation(), Fc = tr.depinning_force(), Fm = tr.annihilation_force();
  std::printf("      Q = %.8f, D = %.4f M_s t/γ, G = %.4e N s/m, αD = %.4e N s/m, F_c = %.4e N, F_max = %.4e N, Hall angle %.4f rad\n", tr.charge(),
              tr.dissipation_factor(), G, aD, Fc, Fm, tr.hall_angle());
  s.check("profile: the 360° wall's charge is −1", tr.charge() + 1, 1e-8);
  // Brute-force force integral.
  {
    auto m = [&](double x, double y) {
      const double r = std::hypot(x, y), th = tr.theta(r), ph = std::atan2(y, x);
      return std::array<double, 3>{std::sin(th) * std::cos(ph), std::sin(th) * std::sin(ph), std::cos(th)};
    };
    const double h = 0.25e-9, L = p.radius + 25 * p.wall_width;
    double sum = 0;
    for (double x = -L + 0.5 * h; x < L; x += h)
      for (double y = -L + 0.5 * h; y < L; y += h) {
        const auto a = m(x + 0.5 * h, y), b = m(x - 0.5 * h, y), c = m(x, y);
        const double dx[3] = {(a[0] - b[0]) / h, (a[1] - b[1]) / h, (a[2] - b[2]) / h};
        const double cy[3] = {-c[2], 0, c[0]};  // m × ŷ
        sum += (dx[0] * cy[0] + dx[1] * cy[1] + dx[2] * cy[2]) * h * h;
      }
    s.check("force: the profile integral against a brute-force grid", std::fabs(sum) / tr.profile_integral() - 1, 1e-3);
  }
  // Free motion.
  {
    std::vector<Skyrmion> one{{0, 0, true}};
    tr.evolve(one, 0.5 * Fc, 1e-10, false, false);
    s.check("free motion: direction of travel is the Hall angle", std::atan2(one[0].y, one[0].x) - tr.hall_angle(), 1e-9, "rad");
  }
  // Washboard without edges.
  {
    const double F = 1.5 * Fc, T = tr.free_washboard_period(F), dt = T / 4000;
    physis::electromagnetism::ThieleTexture tex{G, aD, {0, 0}, 0};
    auto force = [&](double x, double, double) { return std::array<double, 2>{F + tr.pinning_force(x), 0.0}; };
    std::vector<double> cross;
    int next = 0;
    while (cross.size() < 12) {
      const double x0 = tex.position[0], t0 = tex.time;
      tex.step(force, dt);
      const double target = (next + 0.5) * p.slot;
      if (x0 < target && tex.position[0] >= target) cross.push_back(t0 + dt * (target - x0) / (tex.position[0] - x0)), next++;
    }
    s.check("notches without edges: ten slots against ten Adler periods", (cross[11] - cross[1]) / (10 * T) - 1, 1e-4);
  }
  // Edge guidance.
  {
    const double F = 0.5 * Fm, ys = tr.edge_position(F);
    const double kappa = (tr.edge_force(ys - 1e-12) - tr.edge_force(ys + 1e-12)) / 2e-12;
    const double rate = kappa * aD / (aD * aD + G * G);
    std::vector<Skyrmion> one{{0, 0, true}};
    tr.evolve(one, F, 60 / rate, true, false);
    const double x1 = one[0].x;
    tr.evolve(one, F, 1e-9, true, false);
    s.check("edge: steady velocity along the track against F/(αD)", (one[0].x - x1) / 1e-9 / tr.edge_velocity(F) - 1, 1e-6);
    s.check("edge: transverse position against the root of F_edge(y) = G F/(αD)", (one[0].y - ys) * 1e9, 1e-3, "nm");
    std::printf("      edge-guided: v = %.2f m/s at F = %.3e N (free speed %.2f m/s), y* = %.3f nm of y_e = %.3f nm\n", tr.edge_velocity(F), F,
                F * aD / (aD * aD + G * G), ys * 1e9, tr.annihilation_line() * 1e9);
  }
  // Annihilation.
  {
    std::vector<Skyrmion> a{{0, 0, true}}, b{{0, 0, true}};
    tr.evolve(a, 0.99 * Fm, 5e-9, true, false), tr.evolve(b, 1.01 * Fm, 5e-9, true, false);
    s.require("annihilation: 0.99 F_max survives", a[0].alive);
    s.require("annihilation: 1.01 F_max reaches the edge", !b[0].alive);
  }
  // Depinning: without edges the motion along x is overdamped and the notches hold exactly up to F_c; on the
  // track the edge's force acts along x through G, and a sudden current depins below F_c (printed).
  {
    std::vector<Skyrmion> a{{0, 0, true}}, b{{0, 0, true}};
    const double T = tr.free_washboard_period(1.02 * Fc);  // four periods: past two slots at 1.02 F_c
    tr.evolve(a, 0.98 * Fc, 4 * T, false), tr.evolve(b, 1.02 * Fc, 4 * T, false);
    s.require("depinning without edges: 0.98 F_c stays in its slot, 1.02 F_c leaves", a[0].x < 0.5 * p.slot && b[0].x > 2 * p.slot,
              "x = " + std::to_string(a[0].x / p.slot) + " and " + std::to_string(b[0].x / p.slot) + " slots");
    double lo = 0, hi = Fc;
    for (int it = 0; it < 20; it++) {
      const double mid = 0.5 * (lo + hi);
      std::vector<Skyrmion> c{{0, 0, true}};
      tr.evolve(c, mid, 5e-9);
      (c[0].alive && c[0].x < 0.5 * p.slot ? lo : hi) = mid;
    }
    std::printf("      on the track a sudden current from rest depins at %.4f F_c (the edge's gyrotropic push)\n", 0.5 * (lo + hi) / Fc);
  }
  // Shift register: the pulse length is chosen as the middle of the window of lengths that move one skyrmion by
  // exactly one slot at each of three pulses (each followed by 5 ns at rest).
  {
    const double F = 1.3 * Fc;
    auto slots_after = [&](double tp, int k) {
      std::vector<Skyrmion> one{{0, 0, true}};
      std::vector<int> out;
      for (int i = 0; i < k; i++) {
        tr.evolve(one, F, tp), tr.evolve(one, 0, 5e-9);
        out.push_back(one[0].alive ? static_cast<int>(std::lround(one[0].x / p.slot)) : -1);
      }
      return out;
    };
    double first = 0, last = 0;
    for (double tp = 1e-10; tp < 4e-10; tp += 5e-12) {
      const auto o = slots_after(tp, 3);
      if (o[0] == 1 && o[1] == 2 && o[2] == 3) {
        if (first == 0) first = tp;
        last = tp;
      } else if (first > 0) break;
    }
    s.require("shift register: a window of pulse lengths moves a skyrmion one slot per pulse", first > 0);
    const double tp = 0.5 * (first + last);
    const int pattern[4] = {1, 0, 1, 1};
    std::vector<Skyrmion> reg;
    for (int k = 0; k < 4; k++)
      if (pattern[k]) reg.push_back({k * p.slot, 0, true});
    for (int shift = 0; shift < 3; shift++) tr.evolve(reg, F, tp), tr.evolve(reg, 0, 5e-9);
    bool ok = true;
    int j = 0;
    for (int k = 0; k < 4; k++)
      if (pattern[k]) ok = ok && reg[j].alive && std::fabs(reg[j].x - (k + 3) * p.slot) < p.slot / 20, j++;
    s.require("shift register: 1011 shifted three slots by three pulses", ok);
    const double J = tr.current_for_force(F);
    std::printf("      pulse window at 1.3 F_c: %.3e to %.3e s; depinning current density %.3e A/m^2; pulse %.3e A/m^2; heat per slot per shift %.3e J (monograph: 5–40 fJ)\n",
                first, last, tr.current_for_force(Fc), J, tr.joule_energy_per_slot(J, tp));
  }
  return s.done();
}
