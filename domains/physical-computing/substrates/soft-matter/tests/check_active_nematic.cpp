// Checks of the active nematic defects as braid strands (include/physical_computing/soft_matter/active_nematic.hpp).
//
// - The core-disc active force: an isolated +1/2 and −1/2 against the closed forms (rounding); a +1/2 beside a −1/2
//   at distance d against the closed form turned by the background director (limit (R/d)², the order dropped).
// - A ±1/2 pair's meeting times, passive, head-on and receding, against their closed forms with K = ζ = 1, r0 = 1,
//   a core of 0.05 and h = 1e−4 (1e−8 relative: the step resolves the last stage, h c/a² = 0.13; the error falls
//   more than eightfold when h is halved); the unbinding speed πK/(ζ r0) with bounds on the separation above it.
// - Exchanges by traps (k = 200) read by kinesis as braids and compared by morphe: σ1σ2σ1 = σ2σ1σ2 realised by
//   trajectories, (12)(23) ≠ (23)(12), a clockwise exchange σ1⁻¹, an exchange undone trivial, the line's angle
//   immaterial.
// - The reduced Burau matrices: the braid relation, ‖[σ1, σ2]‖_F = 2√2 at e^{iπ/3}, the full twist t³I, the two
//   orders of two exchanges 2√2 apart, the reduced trace the unreduced less one (rounding); the alternating
//   protocol read as σ1σ2⁻¹, its matrix at t = −1 of spectral radius φ².
// - Positional noise with traps of k = 20: every one of 40 runs keeps the braid at D = 0.01; the others reported.
#include <physical_computing/soft_matter/active_nematic.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <complex>
#include <cstdio>
#include <string>
#include <numbers>
#include <vector>

using namespace physical_computing::soft_matter;
namespace kb = kinesis::braids;
namespace ma = morphe::algebra;

namespace {

// Three +1/2 defects in traps at (−1, 0), (0, 0), (1, 0), exchanged by the protocol of (site, sign) pairs.
struct Run {
  ma::Braid braid;
  std::vector<std::size_t> occupants;
};

Run braid_run(const std::vector<std::pair<std::size_t, int>>& protocol, double trap, double D, std::uint32_t realisation, double angle = 0) {
  FilmParameters p;
  p.K = 1, p.drag = 1, p.v0 = 0, p.trap = trap, p.diffusion = D, p.seed = 2701;
  DefectFilm film(p);
  for (int i = -1; i <= 1; i++) film.add({static_cast<double>(i), 0, 0.5, 0});
  film.set_sites({{-1, 0}, {0, 0}, {1, 0}});
  film.set_realisation(realisation);
  kb::Samples rec;
  film.record(rec);
  const double h = 0.005;
  film.hold(0.5, h, rec, 2);
  for (auto [site, sign] : protocol) {
    film.exchange(site, sign, 2.0, h, rec, 2);
    film.hold(0.5, h, rec, 2);
  }
  Run r;
  r.braid = kb::read(rec, angle).braid;
  r.occupants = {film.occupant(0), film.occupant(1), film.occupant(2)};
  return r;
}

bool same(const ma::Braid& a, const ma::Braid& b) {
  const auto e = ma::equal(a, b);
  return e.has_value() && *e;
}
bool differ(const ma::Braid& a, const ma::Braid& b) {
  const auto e = ma::equal(a, b);
  return e.has_value() && !*e;
}

std::complex<double> unreduced_trace(const ma::Braid& b, std::complex<double> t) {
  const auto m = ma::burau(b);
  std::complex<double> s = 0;
  for (std::size_t i = 0; i < m.size(); i++) s += m[i][i].at(t);
  return s;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const double pi = std::numbers::pi;

  // 1. The active force over a core disc: −απSR(cos 2θ₀, sin 2θ₀) for a +1/2, nothing for a −1/2.
  {
    const double alpha = 1.3, S = 0.8, R = 0.7, th0 = 0.3;
    const auto f = core_force({{0, 0, 0.5}}, 0, alpha, S, R, 256, th0);
    const auto g = plus_half_core_force(alpha, S, R, th0);
    s.check("isolated +1/2: the core-disc force equals −απSR(cos 2θ₀, sin 2θ₀)", std::hypot(f[0] - g[0], f[1] - g[1]) / std::hypot(g[0], g[1]), 1e-12);
    const auto z = core_force({{0, 0, -0.5}}, 0, alpha, S, R, 256, th0);
    s.check("isolated −1/2: no active force", std::hypot(z[0], z[1]) / (alpha * pi * S * R), 1e-12);
    // A −1/2 at distance d turns the +1/2's axis by the background director there and leaves |F| = παSR, to
    // second order in R/d (the gradient term averages out over the circle).
    const double d = 10, psi = 0.9;
    const std::vector<physis::continuum::Defect> two = {{0, 0, 0.5}, {-d * std::cos(psi), -d * std::sin(psi), -0.5}};
    const auto h = core_force(two, 0, alpha, S, R, 512, th0);
    const double background = -0.5 * psi;  // the −1/2's angle field at the +1/2 (seen from the −1/2 at angle ψ)
    const auto k = plus_half_core_force(alpha, S, R, th0 + background);
    const double err = std::hypot(h[0] - k[0], h[1] - k[1]) / std::hypot(k[0], k[1]);
    std::printf("  +1/2 beside a -1/2 at d = %.0f: relative departure from the turned closed form %.3e (R/d)^2 = %.3e\n", d, err, (R / d) * (R / d));
    s.check("beside a distant −1/2 the +1/2's force is the closed form turned by the background director", err, (R / d) * (R / d));
    std::printf("  speed alpha S/(gamma_s R) for R = 0.5, 1, 2 (alpha = S = gamma_s = 1): %.3f %.3f %.3f\n", self_propulsion_speed(1, 1, 1, 0.5),
                self_propulsion_speed(1, 1, 1, 1), self_propulsion_speed(1, 1, 1, 2));
  }

  // 2. A passive ±1/2 pair meets after ζ(r0² − a²)/(2πK).
  const double r0 = 1, a = 0.05;
  const auto pair = [&](double v0, double heading, double h, double max_time) {
    FilmParameters p;
    p.K = 1, p.drag = 1, p.v0 = v0;
    DefectFilm film(p);
    film.add({0, 0, -0.5, 0});
    film.add({r0, 0, 0.5, heading});
    const double t = film.run_until_meeting(a, max_time, h);
    return std::make_pair(t, film.separation());
  };
  {
    const double exact = passive_meeting_time(1, 1, r0, a);
    const double e1 = std::abs(pair(0, 0, 2e-4, 10).first - exact) / exact, e2 = std::abs(pair(0, 0, 1e-4, 10).first - exact) / exact;
    std::printf("  passive pair: T = %.10f, relative errors %.2e (h = 2e-4), %.2e (h = 1e-4)\n", exact, e1, e2);
    s.check("passive pair: meeting time ζ(r0² − a²)/(2πK) (h = 1e-4, hc/a² = 0.13)", e2, 1e-8);
    s.require("passive pair: the error falls at least eightfold when the step is halved (fourth order)", e2 < e1 / 8 || e2 < 1e-12);
  }

  // 3. The +1/2 heading at v0 towards the −1/2: T = (r0 − a)/v0 − (c/v0²) ln((v0 r0 + c)/(v0 a + c)).
  {
    const double v0 = 2;
    const double exact = head_on_meeting_time(1, 1, v0, r0, a);
    const double e1 = std::abs(pair(v0, pi, 2e-4, 10).first - exact) / exact, e2 = std::abs(pair(v0, pi, 1e-4, 10).first - exact) / exact;
    std::printf("  head-on pair at v0 = 2: T = %.10f (passive %.10f), relative errors %.2e, %.2e\n", exact, passive_meeting_time(1, 1, r0, a), e1, e2);
    s.check("head-on active pair: meeting time against the closed form (h = 1e-4)", e2, 1e-8);
  }

  // 4. Heading away: unbinding iff v0 > πK/(ζ r0).
  {
    const double vc = unbinding_speed(1, 1, r0);
    const double below = 0.9 * vc, above = 1.1 * vc;
    const double exact = receding_meeting_time(1, 1, below, r0, a);
    const double got = pair(below, 0, 1e-4, 50).first;
    std::printf("  receding at 0.9 v_c: T = %.8f (simulated %.8f); v_c = pi K/(zeta r0) = %.6f\n", exact, got, vc);
    s.check("receding below the unbinding speed: the pair still meets, at the closed-form time (h = 1e-4)", std::abs(got - exact) / exact, 1e-8);
    const auto [t_above, r_above] = pair(above, 0, 1e-3, 10);
    const double lower = r0 + (above - vc) * 10, upper = r0 + above * 10;
    std::printf("  receding at 1.1 v_c: separation after 10 = %.6f, within [%.6f, %.6f]\n", r_above, lower, upper);
    s.require("receding above the unbinding speed: the pair never meets", std::isinf(t_above));
    s.require("receding above the unbinding speed: r(10) between r0 + (v0 − c/r0)·10 and r0 + v0·10", r_above >= lower && r_above <= upper);
  }

  // 5. Exchanges by traps, read as braids.
  const ma::Braid s121(3, {1, 2, 1}), s212(3, {2, 1, 2});
  const Run A = braid_run({{0, 1}, {1, 1}, {0, 1}}, 200, 0, 0);
  const Run B = braid_run({{1, 1}, {0, 1}, {1, 1}}, 200, 0, 0);
  const Run C = braid_run({{0, 1}, {1, 1}}, 200, 0, 0);
  const Run Dr = braid_run({{1, 1}, {0, 1}}, 200, 0, 0);
  const Run E = braid_run({{0, -1}}, 200, 0, 0);
  const Run F = braid_run({{0, 1}, {0, -1}}, 200, 0, 0);
  const Run A_tilted = braid_run({{0, 1}, {1, 1}, {0, 1}}, 200, 0, 0, 0.3);
  {
    const auto word = [](const ma::Braid& b) {
      std::string w;
      for (int l : b.word) w += (l > 0 ? "s" : "S") + std::to_string(std::abs(l)) + " ";
      return w;
    };
    std::printf("  read words: A = %s| B = %s| C = %s| D = %s| E = %s| F = %s\n", word(A.braid).c_str(), word(B.braid).c_str(), word(C.braid).c_str(),
                word(Dr.braid).c_str(), word(E.braid).c_str(), word(F.braid).c_str());
    s.require("exchanges at sites (12)(23)(12), counterclockwise, read as σ1σ2σ1", same(A.braid, s121));
    s.require("exchanges at sites (23)(12)(23) read as σ2σ1σ2", same(B.braid, s212));
    s.require("the two protocols' worldlines are one braid (the braid relation, realised by trajectories)", same(A.braid, B.braid));
    s.require("and leave the defects in the same sites", A.occupants == B.occupants);
    s.require("(12)(23) and (23)(12) are different braids", differ(C.braid, Dr.braid));
    s.require("a clockwise exchange reads σ1⁻¹", same(E.braid, ma::Braid(3, {-1})));
    s.require("an exchange undone is the trivial braid", same(F.braid, ma::Braid(3)));
    s.require("the braid read on a line turned by 0.3 rad is the same braid", same(A.braid, A_tilted.braid));
  }

  // 6. The reduced Burau representation (the monograph's EC4 numbers).
  {
    const std::complex<double> t = std::polar(1.0, pi / 3);
    const auto r1 = reduced_burau(ma::Braid(3, {1}), t), r2 = reduced_burau(ma::Braid(3, {2}), t);
    s.check("Burau: σ1σ2σ1 = σ2σ1σ2 (Frobenius residual)", frobenius_distance(r1 * r2 * r1, r2 * r1 * r2), 1e-14);
    const double comm = frobenius_distance(r1 * r2, r2 * r1);
    std::printf("  ||[rho(s1), rho(s2)]||_F at t = exp(i pi/3) = %.12f (2 sqrt 2 = %.12f)\n", comm, 2 * std::sqrt(2.0));
    s.check("Burau: ‖[σ1, σ2]‖_F = 2√2 at t = e^{iπ/3} (EC4)", std::abs(comm - 2 * std::sqrt(2.0)), 1e-14);
    const auto twist = reduced_burau(ma::Braid(3, {1, 2, 1, 1, 2, 1}), t);
    auto t3 = complex_identity(2);
    t3[0][0] = t3[1][1] = t * t * t;
    s.check("Burau: the full twist (σ1σ2σ1)² is t³ I", frobenius_distance(twist, t3), 1e-14);
    s.check("Burau: the protocols (12)(23)(12) and (23)(12)(23) give one matrix", frobenius_distance(reduced_burau(A.braid, t), reduced_burau(B.braid, t)), 1e-13);
    const double cd = frobenius_distance(reduced_burau(C.braid, t), reduced_burau(Dr.braid, t));
    std::printf("  ||rho(C) - rho(D)||_F = %.12f: the two orders of two exchanges are the commutator apart\n", cd);
    s.check("Burau: (12)(23) and (23)(12) are 2√2 apart at e^{iπ/3}", std::abs(cd - 2 * std::sqrt(2.0)), 1e-13);
    const ma::Braid u(3, {1, 2, -1}), v(3, {2, 1, -2});
    s.require("σ1σ2σ1⁻¹ and σ2σ1σ2⁻¹ are different braids", differ(u, v));
    const double at_t = frobenius_distance(reduced_burau(u, t), reduced_burau(v, t)), at_1 = frobenius_distance(reduced_burau(u, 1.0), reduced_burau(v, 1.0));
    std::printf("  ||rho(s1 s2 S1) - rho(s2 s1 S2)||: %.6f at e^{i pi/3}, %.2e at t = 1 (the symmetric group)\n", at_t, at_1);
    s.require("their Burau images differ at e^{iπ/3} and coincide at t = 1", at_t > 0.5 && at_1 < 1e-14);
    // tr(unreduced) = tr(reduced) + 1 on the braids read and on words of four strands.
    double worst = 0;
    for (const auto& b : {A.braid, B.braid, C.braid, Dr.braid, E.braid, u, v, ma::Braid(4, {1, -3, 2, 2, -1, 3, -2}), ma::Braid(4, {3, 2, 1, -2, 3})})
      worst = std::max(worst, std::abs(unreduced_trace(b, t) - trace(reduced_burau(b, t)) - 1.0));
    s.check("Burau: the reduced trace is morphe's unreduced trace less one", worst, 1e-12);
    // The alternating protocol σ1σ2⁻¹: at t = −1 its matrix is [[2, 1], [1, 1]], of spectral radius φ² (ch. 27's
    // pseudo-Anosov lemma; for three strands Burau at −1 gives the dilatation).
    const Run P = braid_run({{0, 1}, {1, -1}}, 200, 0, 0);
    s.require("exchanging (12) counterclockwise, then (23) clockwise, reads σ1σ2⁻¹", same(P.braid, ma::Braid(3, {1, -2})));
    const auto m = reduced_burau(P.braid, -1.0);
    const std::complex<double> tr = m[0][0] + m[1][1], det = m[0][0] * m[1][1] - m[0][1] * m[1][0];
    const double rho = std::max(std::abs(0.5 * (tr + std::sqrt(tr * tr - 4.0 * det))), std::abs(0.5 * (tr - std::sqrt(tr * tr - 4.0 * det))));
    std::printf("  rho(sigma1 sigma2^-1) at t = -1: %.12f, entropy per cycle %.6f\n", rho, std::log(rho));
    s.check("its Burau matrix at t = −1 has spectral radius φ² = (3 + √5)/2", std::abs(rho - (3 + std::sqrt(5.0)) / 2), 1e-12);
  }

  // 7. Noise: the braid survives positional noise while the traps hold the defects well apart.
  {
    const double trap = 20;
    const std::size_t runs = 40;
    for (double D : {0.01, 0.1, 0.5, 1.0, 2.0}) {
      std::size_t kept = 0;
      for (std::uint32_t r = 0; r < runs; r++)
        if (same(braid_run({{0, 1}, {1, 1}, {0, 1}}, trap, D, r).braid, s121)) kept++;
      std::printf("  trap k = %.0f, D = %.2f (rms spread in a trap %.3f): braid kept in %zu of %zu runs\n", trap, D, std::sqrt(D / trap), kept, runs);
      if (D == 0.01) s.require("at D = 0.01 (spread 0.02 against a half-spacing 0.5) every run keeps the braid", kept == runs);
    }
  }

  return s.done();
}
