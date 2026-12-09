// Checks of the delay reservoir (delay_reservoir.hpp): the fixed point, the echo-state contraction and the Hopf
// boundary of the monograph's Theorem ch31 esp ipc, the bound MC ≤ N, NARMA10 against the linear twin and a delay
// line (tyche::learning), the operating phase the bias actually sets, the monograph's discrete map against the
// delay equation, convergence in the step, and the backend.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

#include <calx/random/stream.hpp>
#include <calx/solvers/roots.hpp>
#include <calx/verification/check.hpp>

#include <tyche/learning/readout.hpp>

#include <physical_computing/photonics/delay_reservoir.hpp>

namespace ph = physical_computing::photonics;
namespace tl = tyche::learning;

static std::vector<double> uniform_input(std::size_t n, double lo, double hi, std::uint64_t seed) {
  calx::random::Stream z(seed, 31, 0, 0);
  std::vector<double> u(n);
  for (auto& v : u) v = lo + (hi - lo) * z.uniform();
  return u;
}

int main() {
  calx::verification::Suite s;
  const tl::Split split{200, 2200};
  const std::size_t rows = 3200;

  // 1. The unforced loop settles to x* = β sin²(x* + Φ₀).
  {
    ph::DelayLoop p;
    ph::DelayReservoir r(p);
    const double xs = r.operating_point();
    const auto path = r.free_run(xs + 0.2, 2000);
    s.check("fixed point: x* - beta sin^2(x* + phi0)", xs - p.beta * std::pow(std::sin(xs + p.phi0), 2), 1e-14);
    s.check("fixed point: the unforced loop settles to x*", path.back() - xs, 1e-9);
  }
  // 2. Echo-state contraction for β < 1 (the monograph's eq. ch31_esp_decay): |δx(t)| ≤ K₀ e^{−μt}/(1 − r_μ) with
  //    r_μ = β e^{μτ_D}/(1 − μτ_L) < 1; two copies from histories 0 and 1 (K₀ = 1) under one input.
  {
    ph::DelayLoop p;
    p.beta = 0.9;
    ph::DelayReservoir r(p);
    const auto u = uniform_input(400, 0, 0.5, 2);
    const auto d = r.divergence(u, 0.0, 1.0);
    const double mu = 0.005, rmu = p.beta * std::exp(mu * r.delay()) / (1 - mu);
    double worst = 0;
    for (std::size_t j = 0; j < d.size(); j++) {
      const double t = static_cast<double>(j + 1) * p.theta;
      worst = std::max(worst, d[j] / (std::exp(-mu * t) / (1 - rmu)));
    }
    std::printf("  contraction at beta = 0.9: r_mu = %.4f, largest |dx|/bound %.3e, |dx| after %zu slots %.3e\n", rmu, worst, d.size(), d.back());
    s.require("contraction: r_mu < 1", rmu < 1);
    s.require("contraction: the bound holds at every slot", worst <= 1);
  }
  // 3. The Hopf boundary (eq. ch31_ikeda_hopf): κ_H = −√(1 + (ω_c τ_L)²) with tan(ω_c τ_D) = −ω_c τ_L, which is
  //    physis's hopf_gain(−1/τ_L, τ_D). At a bias where the slope is negative, β is found where κ(β) = κ_H; the
  //    loop decays below and oscillates above it, near the period 2π/ω_c.
  {
    ph::DelayLoop p;
    p.phi0 = 0.4 * std::numbers::pi;
    const double tau_d = p.theta * static_cast<double>(p.nodes + 1);
    const double kh = physis::dynamics::hopf_gain(-1.0, tau_d), wc = physis::dynamics::hopf_frequency(-1.0, tau_d);
    const auto kappa = [&](double b) {
      const double xs = ph::DelayReservoir::fixed_point(b, p.phi0);
      return b * std::sin(2 * (xs + p.phi0));
    };
    const double bh = calx::solvers::brent([&](double b) { return kappa(b) - kh; }, 0.5, 3.0, 1e-13).x;
    std::printf("  Hopf: kappa_H = %.6f, omega_c tau_L = %.6f, period %.4f tau_L (2 tau_D = %.4f); beta_H = %.6f at phi0 = 0.4 pi\n", kh, wc, 2 * std::numbers::pi / wc, 2 * tau_d, bh);
    s.check("Hopf: kappa_H^2 = 1 + (omega_c tau_L)^2", kh * kh - 1 - wc * wc, 1e-12);
    s.check("Hopf: tan(omega_c tau_D) = -omega_c tau_L", std::tan(wc * tau_d) + wc, 1e-9);
    auto swing = [&](double b, std::size_t from, std::size_t to, std::vector<double>* path_out) {
      ph::DelayLoop q = p;
      q.beta = b;
      ph::DelayReservoir r(q);
      const auto path = r.free_run(r.operating_point() + 0.01, to);
      double lo = 1e9, hi = -1e9;
      for (std::size_t j = from; j < to; j++) lo = std::min(lo, path[j]), hi = std::max(hi, path[j]);
      if (path_out) *path_out = path;
      return hi - lo;
    };
    const double below_early = swing(0.97 * bh, 500, 1000, nullptr), below_late = swing(0.97 * bh, 9500, 10000, nullptr);
    std::vector<double> path;
    const double above_early = swing(1.03 * bh, 500, 1000, nullptr), above_late = swing(1.03 * bh, 9500, 10000, &path);
    std::printf("  Hopf: swing at 0.97 beta_H %.3e -> %.3e; at 1.03 beta_H %.3e -> %.3e\n", below_early, below_late, above_early, above_late);
    s.require("Hopf: 3% below beta_H the swing decays", below_late < 0.1 * below_early);
    s.require("Hopf: 3% above beta_H the swing grows", above_late > 3 * above_early);
    // The period from upward crossings of the mean over the last stretch.
    double mean = 0;
    for (std::size_t j = 8000; j < path.size(); j++) mean += path[j] / static_cast<double>(path.size() - 8000);
    std::vector<double> ups;
    for (std::size_t j = 8001; j < path.size(); j++)
      if (path[j - 1] < mean && path[j] >= mean) ups.push_back((static_cast<double>(j) - (path[j] - mean) / (path[j] - path[j - 1])) * p.theta);
    const double period = (ups.back() - ups.front()) / static_cast<double>(ups.size() - 1);
    std::printf("  Hopf: measured period %.4f tau_L over %zu cycles\n", period, ups.size() - 1);
    s.check("Hopf: the period at 1.03 beta_H against 2 pi/omega_c", period * wc / (2 * std::numbers::pi) - 1, 0.02);
  }
  // 4. Memory capacity at the operating phase π/4 (β = 0.9, θ = τ_L): MC ≤ N (Jaeger 2002; the monograph's
  //    eq. ch31_dambre_bound), beside the linear twin and a delay line of N taps.
  const auto um = uniform_input(rows, -1, 1, 4);
  auto at_phase = [](double beta, double phase) { return phase - beta * std::pow(std::sin(phase), 2); };  // the bias giving that operating phase
  {
    ph::DelayLoop p;
    p.beta = 0.9, p.phi0 = at_phase(0.9, std::numbers::pi / 4), p.theta = 1.0, p.steps_per_slot = 4;
    ph::DelayLoop q = p;
    q.linear = true;
    ph::DelayReservoir sys(p, {}, 1), twin(q, {}, 1);
    const auto mcs = tl::memory_capacity(sys.run(um), um, split, 100), mct = tl::memory_capacity(twin.run(um), um, split, 100);
    const auto mcd = tl::memory_capacity(tl::tapped_delay(um, p.nodes), um, split, 100);
    std::printf("  memory capacity, N = %zu: system %.2f, linear twin %.2f, delay line %.2f\n", p.nodes, mcs.total, mct.total, mcd.total);
    s.check("memory capacity: MC - N (bias of the finite test stretch allowed)", std::max(0.0, mcs.total - static_cast<double>(p.nodes)), 2.5);
  }
  // 5. NARMA10 (u in [0, 0.5]) beside the linear twin and a delay line of N taps, at the best of a 24-point grid
  //    (θ ∈ {0.2, 1, 3} τ_L, β ∈ {0.7, 0.95}, operating phase ∈ {π/4, 0.3}, γ ∈ {0.5, 2}) chosen on the held-out
  //    error itself, which favours the system.
  {
    ph::DelayLoop p;
    p.beta = 0.7, p.phi0 = at_phase(0.7, std::numbers::pi / 4), p.gamma = 0.5, p.theta = 1.0, p.steps_per_slot = 4;
    ph::DelayLoop q = p;
    q.linear = true;
    ph::DelayReservoir sys(p, {}, 1), twin(q, {}, 1);
    const auto un = uniform_input(rows, 0, 0.5, 5);
    const auto target = tl::narma(un, 10);
    const auto c = tl::compare(sys.run(un), twin.run(un), un, target.y, split, p.nodes);
    std::printf("  NARMA10 NRMSE: system %.4f, linear twin %.4f, delay line %.4f; system wins: %s (gain %.3f)\n", c.system, c.linear_twin, c.delay_line, c.system_wins() ? "yes" : "no", c.gain());
    s.require("NARMA10: the target stays bounded", target.bounded);
  }
  // 6. What the bias steers (the monograph's eq. ch31_mzm_taylor and its reading): at an operating phase of π/4 the
  //    loop's deviations are odd functionals of a symmetric input, so a product of inputs is unlearnable; at the
  //    monograph's "linear" setting Φ₀ = π/4, β = 0.9, the operating phase is x* + Φ₀ = 1.68 rad, curvature rules
  //    and the product is learnt. The linear twin and the delay line cannot learn it at all.
  {
    std::vector<double> prod(rows, 0.0);
    for (std::size_t t = 1; t < rows; t++) prod[t] = um[t] * um[t - 1];
    auto product_error = [&](double beta, double phi0, double* twin_err, double* line_err, double* phase, double* kappa) {
      ph::DelayLoop p;
      p.beta = beta, p.phi0 = phi0, p.theta = 1.0, p.steps_per_slot = 4;
      ph::DelayLoop q = p;
      q.linear = true;
      ph::DelayReservoir sys(p, {}, 1), twin(q, {}, 1);
      const auto c = tl::compare(sys.run(um), twin.run(um), um, prod, split, p.nodes);
      if (twin_err) *twin_err = c.linear_twin, *line_err = c.delay_line;
      *phase = sys.operating_phase(), *kappa = sys.slope();
      return c.system;
    };
    double tw = 0, li = 0, z1 = 0, k1 = 0, z2 = 0, k2 = 0;
    const double odd = product_error(0.9, at_phase(0.9, std::numbers::pi / 4), nullptr, nullptr, &z1, &k1);
    const double mono = product_error(0.9, std::numbers::pi / 4, &tw, &li, &z2, &k2);
    std::printf("  product u(n)u(n-1): operating phase %.4f (kappa %+.3f) NRMSE %.3f; phi0 = pi/4 gives phase %.4f (kappa %+.3f) NRMSE %.3f; twin %.3f, delay line %.3f\n", z1, k1, odd, z2, k2, mono, tw, li);
    s.require("steering: at operating phase pi/4 the product is unlearnable (NRMSE > 0.98)", odd > 0.98);
    s.require("steering: at phi0 = pi/4, beta = 0.9 the product is learnt (NRMSE < 0.1)", mono < 0.1);
    s.require("steering: neither baseline learns the product (NRMSE > 0.98)", tw > 0.98 && li > 0.98);
    // The monograph's "chaotic attractor predictor" setting Φ₀ = 0.15π, β = 1.15: its slope against the boundary.
    ph::DelayLoop p;
    p.beta = 1.15, p.phi0 = 0.15 * std::numbers::pi;
    ph::DelayReservoir r(p);
    const double kh = physis::dynamics::hopf_gain(-1.0, r.delay());
    std::printf("  phi0 = 0.15 pi, beta = 1.15: operating phase %.4f, kappa %+.4f against kappa_H %.4f\n", r.operating_phase(), r.slope(), kh);
    s.require("the monograph's pre-chaotic setting lies far inside the stable region (|kappa| < |kappa_H|/2)", std::fabs(r.slope()) < 0.5 * std::fabs(kh));
  }
  // 7. The monograph's discrete map (synchronous coupling) against the delay equation it is said to integrate exactly.
  {
    const auto u = uniform_input(600, -1, 1, 7);
    auto gap = [&](double theta) {
      ph::DelayLoop p;
      p.coupling = ph::DelayCoupling::synchronous, p.theta = theta, p.steps_per_slot = 16, p.phi0 = at_phase(0.9, std::numbers::pi / 4);
      ph::DelayReservoir r(p);
      const auto a = r.run(u), b = r.virtual_node_map(u);
      double num = 0, den = 0, mean = 0;
      for (std::size_t i = 100 * p.nodes; i < a.a.size(); i++) mean += a.a[i] / static_cast<double>(a.a.size() - 100 * p.nodes);
      for (std::size_t i = 100 * p.nodes; i < a.a.size(); i++) num += (a.a[i] - b.a[i]) * (a.a[i] - b.a[i]), den += (a.a[i] - mean) * (a.a[i] - mean);
      return std::sqrt(num / den);
    };
    const double g02 = gap(0.2), g005 = gap(0.05);
    std::printf("  discrete map against the delay equation: relative rms gap %.3e at theta = 0.2, %.3e at theta = 0.05\n", g02, g005);
    s.require("the discrete map is not exact at theta = 0.2 (gap above 1%)", g02 > 0.01);
  }
  // 8. Convergence in the step (θ = 0.2): samples with 4, 8 and 16 steps per slot.
  {
    const auto u = uniform_input(400, 0, 0.5, 8);
    auto samples = [&](std::size_t steps) {
      ph::DelayLoop p;
      p.steps_per_slot = steps;
      ph::DelayReservoir r(p);
      return r.run(u);
    };
    const auto a = samples(4), b = samples(8), c = samples(16);
    double e1 = 0, e2 = 0;
    for (std::size_t i = 0; i < a.a.size(); i++) e1 = std::max(e1, std::fabs(a.a[i] - c.a[i])), e2 = std::max(e2, std::fabs(b.a[i] - c.a[i]));
    std::printf("  step: largest difference from 16 steps per slot %.3e (4 steps), %.3e (8 steps)\n", e1, e2);
    s.check("step: 4 steps per slot within 1e-4 of 16", e1, 1e-4);
  }
  // 9. The backend: a seed fixes the mask and the noise; energy per symbol from its declared parts; materials.
  {
    ph::DelayLoop p;
    p.loop_noise = 0.01, p.detection_noise = 0.01;
    ph::DelayReservoir r(p, {}, 3);
    std::vector<double> u{0.3};
    for (int k = 0; k < 5; k++) r.apply(u, 1e-6);
    const auto a = r.read();
    r.reset(3);
    for (int k = 0; k < 5; k++) r.apply(u, 1e-6);
    s.require("backend: the same seed gives the same samples", a == r.read());
    const ph::DelayDevice d;
    const double expected = (d.laser_power / d.laser_efficiency + d.amplifier_power) * p.theta * p.nodes * d.tau_l + p.nodes * 2 * d.adc_figure_of_merit * 256;
    s.check("energy per symbol from its declared parts", r.energy_per_symbol() / expected - 1, 1e-14);
    std::printf("  energy per symbol: %.4f uJ, of which conversion %.2f nJ\n", 1e6 * r.energy_per_symbol(), 1e9 * p.nodes * 2 * d.adc_figure_of_merit * 256);
    s.require("materials: lithium, niobium, phosphorus, gallium, arsenic and silicon metal are critical", r.describe().materials.critical().size() == 6);
  }
  return s.done();
}
