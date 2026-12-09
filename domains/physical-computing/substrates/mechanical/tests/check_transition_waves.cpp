// Checks of transition waves in bistable lattices (transition_waves.hpp).
//
// - With inertia and light damping (k = 25, m = 1, α = 0.45, γ set for v ≈ c₀/2), the front moves at McLaughlin and
//   Scott's speed within 1e−2, the size (1 − 2α)² of the law's second-order terms in the tilt.
// - It releases ΔV = β(1 − 2α)/12 per cell switched: the dissipation over 250 sites of steady motion divided by the
//   sites switched equals ΔV within 1e−2 (the change of the kink's own energy and the front's position over the
//   stretch).
// - The energy balance E(0) − E(t) = D(t) holds to 1e−6 of the energy released (Runge–Kutta's error at Δt = 0.02).
// - Launching (overdamped, α = 0.25, far end held at 0): the smallest clamp that starts a front, by bisection on
//   runs of 1200 γ/β, equals the continuum's u* = 2[(1 + α)/3 − √((1 + α)²/9 − α/2)] within 1e−3 at k = 16, the
//   discreteness error of order β/k plus the over-estimate of a finite run near the threshold (critical slowing);
//   at k = 4 the error is larger (the discreteness error falls as k grows).
// - A fan-out (one branch into two, overdamped, k = 16): the tilt above which the front is blocked equals the
//   continuum's α_c, where ΔV/V(α) = 3 (V(α) = βα³(2 − α)/12), within 1e−3.
// - Gates on a junction of two inputs and one output (k = 16): at α = α_c − 0.03 it computes OR, at α = α_c + 0.03
//   AND (all four rows each).
// - A linear chain with the well's curvature βα as a ground spring holds a clamped displacement falling by e^{−κ} per
//   site, cosh κ = 1 + βα/(2k): with both ends held its profile is sinh(κ(N − 1 − i))/sinh(κ(N − 1)) exactly (1e−10,
//   the relaxation's remainder after 400 γ/β being far smaller), so that a clamp of one travel reaches the middle of
//   80 sites as about 1e−2; the bistable chain carries the same clamp to its far end (the middle within 1e−2 of 1).

#include <cmath>
#include <cstdio>
#include <vector>

#include <calx/verification/check.hpp>
#include <physical_computing/mechanical/transition_waves.hpp>

using calx::verification::Suite;
namespace mech = physical_computing::mechanical;

namespace {

// Run an overdamped network in chunks until a watched site crosses 1/2 (a front), the state stops changing (no
// site moves 1e−11 over a chunk: a stationary, blocking state) or the time runs out.
bool switches(mech::TransitionNetwork& net, std::size_t watch, double duration, double dt) {
  while (net.time() < duration - 1e-9) {
    const std::vector<double> before = net.displacements();
    net.run(std::min(50.0, duration - net.time()), dt);
    if (net.u(watch) > 0.5) return true;
    double moved = 0;
    for (std::size_t i = 0; i < before.size(); i++) moved = std::max(moved, std::abs(net.u(i) - before[i]));
    if (moved < 1e-11) return false;
  }
  return false;
}

double launch(double k, double alpha) {
  const std::size_t n = static_cast<std::size_t>(14 * std::sqrt(k / alpha));
  double lo = 0.3, hi = 0.5;
  for (int it = 0; it < 11; it++) {
    const double u0 = 0.5 * (lo + hi);
    auto c = mech::transition_chain(n, k, 1, alpha, 0, 1);
    c.clamp(0, u0);
    c.clamp(n - 1, 0);
    (switches(c, n / 2, 1200, 0.6 / k) ? hi : lo) = u0;
  }
  return 0.5 * (lo + hi);
}

}  // namespace

int main() {
  Suite s;

  // ---- inertial fronts: speed, energy per cell, balance ----------------------------------------------------------------------------
  {
    const double k = 25, m = 1, alpha = 0.45, dV = (1 - 2 * alpha) / 12, c0 = std::sqrt(k / m);
    const double gamma = dV / (0.577 * c0) * 6 / std::sqrt(1 / (2 * k));
    const physis::mechanics::BistableChain law{k, 1, alpha, gamma, m};
    const std::size_t n = 500;
    auto c = mech::transition_chain(n, k, 1, alpha, m, gamma);
    for (std::size_t i = 0; i < n; i++) c.set(i, 1 / (1 + std::exp((double(i) - 40) * std::sqrt(1 / (2 * k)))));
    const double E0 = c.energy();
    double D1 = 0, f1 = 0, released = 0;
    bool started = false;
    while (c.time() < 600) {
      c.run(0.5, 0.02);
      const double f = physis::mechanics::front_position(c.displacements(), n);
      if (!started && f > 150) started = true, D1 = c.dissipated(), f1 = f;
      if (f > 400) {
        released = c.dissipated() - D1;
        released /= (f - f1);
        break;
      }
    }
    const double v = 200 / (c.arrival(380) - c.arrival(180));
    s.check("inertial front at McLaughlin and Scott's speed (relative)", std::abs(v / law.kink_speed() - 1), (1 - 2 * alpha) * (1 - 2 * alpha));
    s.check("energy dissipated per cell switched = dV (relative)", std::abs(released / dV - 1), 1e-2);
    s.check("energy balance E(0) - E(t) = D(t) (relative to the energy released)", std::abs(E0 - c.energy() - c.dissipated()) / c.dissipated(), 1e-6);
  }

  // ---- launching ----------------------------------------------------------------------------------------------------------------------
  {
    const double alpha = 0.25, exact = mech::launch_threshold(alpha);
    const double e16 = std::abs(launch(16, alpha) - exact), e4 = std::abs(launch(4, alpha) - exact);
    s.check("launch threshold = continuum u* at k = 16", e16, 1e-3);
    s.require("and the error is smaller at k = 16 than at k = 4", e16 < e4);
  }

  // ---- junctions ------------------------------------------------------------------------------------------------------------------------
  {
    const double k = 16, ac = mech::critical_tilt(1, 2);
    auto passes = [&](double alpha) {
      const std::size_t L = static_cast<std::size_t>(14 * std::sqrt(k / alpha));
      auto j = mech::transition_junction(1, 2, L, k, 1, alpha, 0, 1);
      j.network.clamp(j.far_end(0), 1);
      j.network.clamp(j.far_end(1), 0);
      j.network.clamp(j.far_end(2), 0);
      return switches(j.network, j.far_end(2) + L / 2, 1200, 0.6 / k);
    };
    double lo = 0.33, hi = 0.42;
    for (int it = 0; it < 10; it++) {
      const double a = 0.5 * (lo + hi);
      (passes(a) ? lo : hi) = a;
    }
    s.check("fan-out of two is blocked above the continuum's critical tilt (|alpha_sim - alpha_c|)", std::abs(0.5 * (lo + hi) - ac), 1e-3);

    const std::size_t L = static_cast<std::size_t>(14 * std::sqrt(k / 0.34));
    bool or_ok = true, and_ok = true;
    for (int a = 0; a < 2; a++)
      for (int b = 0; b < 2; b++) {
        or_ok = or_ok && (mech::junction_gate(a, b, L, k, ac - 0.03, 1200, 0.6 / k) == (a || b));
        and_ok = and_ok && (mech::junction_gate(a, b, L, k, ac + 0.03, 1200, 0.6 / k) == (a && b));
      }
    s.require("a junction below alpha_c computes OR", or_ok);
    s.require("a junction above alpha_c computes AND", and_ok);
  }

  // ---- stored energy against a linear chain -----------------------------------------------------------------------------------------
  {
    const double k = 16, alpha = 0.25;
    const std::size_t n = 80;
    auto lin = mech::transition_chain(n, k, 1, alpha, 0, 1);
    for (std::size_t i = 0; i < n; i++) lin.make_linear(i, alpha);
    lin.clamp(0, 1);
    lin.clamp(n - 1, 0);
    lin.run(400, 0.6 / k);
    const double kappa = mech::linear_decay(k, alpha);
    double err = 0;
    for (std::size_t i = 0; i < n; i++)
      err = std::max(err, std::abs(lin.u(i) - std::sinh(kappa * double(n - 1 - i)) / std::sinh(kappa * double(n - 1))));
    s.check("a linear chain holds u_i = sinh(kappa(N-1-i))/sinh(kappa(N-1)), cosh kappa = 1 + g/2k", err, 1e-10);

    auto bi = mech::transition_chain(n, k, 1, alpha, 0, 1);
    bi.clamp(0, 1);
    bi.run(400, 0.6 / k);
    s.check("the bistable chain carries the clamp to its far end (1 - u at the middle)", std::abs(1 - bi.u(n / 2)), 1e-2);
  }

  return s.done();
}
