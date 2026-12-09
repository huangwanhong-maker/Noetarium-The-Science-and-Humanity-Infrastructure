// Checks of the elastic reservoir (elastic_reservoir.hpp), with tyche::learning's readouts and baselines.
//
// - The integrator: a single linear node (k = 1 N/m, m = 1 kg, γ = 0.1 s⁻¹) under a held unit force follows the
//   exact solution (F/k)(1 − e^{−γt}(cos ω_d t + (γ/ω_d) sin ω_d t)) over 40 intervals (1e−7, Runge–Kutta's error
//   at a step of 0.025 s).
// - Jaeger's bound: the linear twin's memory capacity (the declared reservoir: 20 nodes, γ = 0.3 s⁻¹, Δt = 1.5 s,
//   2N = 40 signals; delays 1–80, i.i.d. uniform input) does not exceed 2N plus the estimate's bias, (delays × signals)/(test rows).
// - Symmetry: with an even potential (α = 0) and an input symmetric in law, the signals are odd functionals of the
//   input, so u²_{t−1} is uncorrelated with every linear readout: the held-out NRMSE is at least 0.98 for the
//   reservoir as for its linear twin; with α = 0.5 the reservoir reaches it (NRMSE below 0.9).
// - Echo states: two different initial states (random, and every node at +1.3 against every node at −1.3) under
//   the same input agree to 1e−9 after 400 intervals when the nodes are monostable; when they are bistable
//   (κ = 3k₀, α = 0) and the input weak, the two uniform states stay more than 0.1 apart. (Random initial states
//   of the bistable chain fall into one uniform state: the quartic coupling penalises domain walls.)
// - The monograph's contraction rate: a linear node overdamped (γ = 3 s⁻¹, λ₀ = 1 s⁻²) forgets at
//   γ − √(γ² − λ₀) = 0.172 s⁻¹ (1e−6 relative, measured between 20 and 40 s), below the monograph's
//   μ_el = (2γ√λ₀ − Δλ)/(2√λ₀ + 2γ) = 0.75 s⁻¹ with Δλ = 0: the theorem's rate does not hold for heavy damping. An
//   underdamped node (γ = 0.1) forgets at γ, above μ_el, as the theorem says.
// The NARMA-10 comparison with the linear twin and a tapped delay line is printed, not checked: it is a finding.

#include <cmath>
#include <cstdio>
#include <vector>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <physical_computing/mechanical/elastic_reservoir.hpp>
#include <tyche/learning/readout.hpp>

using calx::verification::Suite;
namespace mech = physical_computing::mechanical;
namespace tl = tyche::learning;

int main() {
  Suite s;

  // ---- the integrator --------------------------------------------------------------------------------------------------------------
  {
    mech::ElasticReservoirParameters p;
    p.nodes = 1, p.spread = 0, p.alpha = p.beta = p.chi = 0, p.input_gain = 1, p.damping = 0.1, p.interval = 0.5, p.substeps = 20;
    const mech::ElasticReservoir node(p);
    std::vector<double> u(40, 1.0);
    const auto X = node.run(u);
    // The input gain is drawn from the keyed stream; the force it gives is read from the field at rest.
    std::vector<double> dz(2), z0(2, 0.0);
    node.field(z0, 1.0, dz);
    const double F = dz[1] * p.mass, k = 1, g = p.damping, wd = std::sqrt(k - g * g);
    double err = 0;
    for (std::size_t t = 0; t < u.size(); t++) {
      const double time = (t + 1) * p.interval;
      const double exact = F / k * (1 - std::exp(-g * time) * (std::cos(wd * time) + g / wd * std::sin(wd * time)));
      err = std::max(err, std::abs(X(t, 0) - exact));
    }
    s.check("a linear node under a held force follows the exact damped response", err, 1e-7);
  }

  // ---- memory and symmetry ---------------------------------------------------------------------------------------------------------
  const std::size_t T = 4000;
  const tl::Split split{200, 2500};
  std::vector<double> u(T);
  {
    calx::random::Stream rng(26, 7, 0, 0);
    for (auto& x : u) x = rng.uniform(-1, 1);
  }
  mech::ElasticReservoirParameters p;  // defaults: 20 nodes, α = 0.5, β = 1, χ = 0.5
  const mech::ElasticReservoir res(p);
  const auto twin = res.linear_twin();
  const auto Xr = res.run(u), Xt = twin.run(u);
  {
    const std::size_t delays = 80;
    const auto mc = tl::memory_capacity(Xt, u, split, delays, 1e-10);
    const double bias = double(delays) * double(res.signals()) / double(T - split.train_end);
    s.check("the linear twin's memory capacity is within Jaeger's bound 2N (excess over 2N + bias)",
            std::max(0.0, mc.total - (2.0 * p.nodes + bias)), 0.0);
    std::printf("      memory capacity: linear twin %.2f, reservoir %.2f (2N = %zu)\n", mc.total, tl::memory_capacity(Xr, u, split, delays, 1e-10).total,
                2 * p.nodes);
  }
  {
    std::vector<double> y(T, 0.0);
    for (std::size_t t = 1; t < T; t++) y[t] = u[t - 1] * u[t - 1];
    mech::ElasticReservoirParameters even = p;
    even.alpha = 0;
    const auto Xe = mech::ElasticReservoir(even).run(u);
    const double e_even = tl::readout_error(Xe, y, split, 1e-8), e_twin = tl::readout_error(Xt, y, split, 1e-8);
    const double e_odd = tl::readout_error(Xr, y, split, 1e-8);
    s.check("an even potential cannot produce u^2_{t-1}: NRMSE short of 0.98", std::max(0.0, 0.98 - e_even), 0.0);
    s.check("nor can the linear twin: NRMSE short of 0.98", std::max(0.0, 0.98 - e_twin), 0.0);
    s.check("with alpha = 0.5 the reservoir reaches it: NRMSE above 0.9", std::max(0.0, e_odd - 0.9), 0.0);
    std::printf("      u^2_{t-1}: even potential %.3f, linear twin %.3f, alpha = 0.5 %.3f\n", e_even, e_twin, e_odd);
  }
  {
    std::vector<double> un(T);
    for (std::size_t t = 0; t < T; t++) un[t] = 0.25 * (u[t] + 1);  // NARMA's inputs in [0, 0.5]
    const auto target = tl::narma(un, 10);
    const auto c = tl::compare(res.run(un), twin.run(un), un, target.y, split, 20, 1e-8);
    std::printf("      NARMA-10 (bounded %d): reservoir %.3f, linear twin %.3f, delay line (20 taps) %.3f; system wins: %s, gain %.3f\n",
                int(target.bounded), c.system, c.linear_twin, c.delay_line, c.system_wins() ? "yes" : "no", c.gain());
  }

  // ---- echo states -----------------------------------------------------------------------------------------------------------------
  {
    // Two initial states: random displacements in ±1.5, or (opposite) every node at +1.3 and every node at −1.3.
    auto separation = [&](const mech::ElasticReservoir& r, bool opposite) {
      calx::random::Stream rng(99, 1, 0, 0);
      std::vector<double> a(r.signals(), 0.0), b(r.signals(), 0.0);
      for (std::size_t j = 0; j < r.parameters().nodes; j++) {
        a[j] = opposite ? 1.3 : rng.uniform(-1.5, 1.5);
        b[j] = opposite ? -1.3 : rng.uniform(-1.5, 1.5);
      }
      std::vector<double> part(u.begin(), u.begin() + 400);
      const auto Xa = r.run(part, a), Xb = r.run(part, b);
      double d = 0;
      for (std::size_t j = 0; j < r.signals(); j++) d = std::max(d, std::abs(Xa(399, j) - Xb(399, j)));
      return d;
    };
    s.check("monostable nodes forget their initial state (echo states)", std::max(separation(res, false), separation(res, true)), 1e-9);
    mech::ElasticReservoirParameters bi = p;
    bi.kappa = 3 * p.onsite, bi.alpha = 0, bi.input_gain = 0.05;
    s.require("bistable nodes under a weak input remember it (no echo states)", separation(mech::ElasticReservoir(bi), true) > 0.1);
  }

  // ---- the monograph's contraction rate ----------------------------------------------------------------------------------------------
  {
    auto measured_rate = [](double gamma) {
      mech::ElasticReservoirParameters q;
      q.nodes = 1, q.spread = 0, q.alpha = q.beta = q.chi = 0, q.damping = gamma, q.interval = 0.5, q.substeps = 10, q.input_gain = 0;
      const mech::ElasticReservoir node(q);
      std::vector<double> zero(80, 0.0);
      const auto X = node.run(zero, {1.0, 0.0});
      auto norm = [&](std::size_t t) { return std::hypot(X(t, 0), X(t, 1)); };
      return -std::log(norm(79) / norm(39)) / 20.0;  // rows 39 and 79: t = 20 s and 40 s
    };
    const double heavy = measured_rate(3.0), exact = mech::oscillator_decay_rate(3.0, 1.0), claim = mech::monograph_contraction_rate(3.0, 1.0, 0.0);
    s.check("an overdamped node forgets at gamma - sqrt(gamma^2 - lambda) (relative)", std::abs(heavy / exact - 1), 1e-6);
    s.require("which is below the monograph's contraction rate mu_el (its theorem fails for heavy damping)", heavy < claim);
    std::printf("      overdamped node: rate %.4f against mu_el %.4f\n", heavy, claim);
    s.require("an underdamped node forgets at gamma, above mu_el, as the theorem says",
              mech::oscillator_decay_rate(0.1, 1.0) >= mech::monograph_contraction_rate(0.1, 1.0, 0.0));
  }

  return s.done();
}
