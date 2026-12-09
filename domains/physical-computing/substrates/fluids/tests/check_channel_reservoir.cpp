// Checks of the channel reservoir (channel_reservoir.hpp), and the comparison with its baselines.
//
// - The linear twin is linear: driven by u₁ + u₂ it reads the sum of its readings driven by each, and by 3u three
//   times its reading by u (relative 1e−12).
// - The twin is the channel's linearisation: without drag, the gap between the Saint-Venant channel and the twin,
//   driven by the EC2 input scaled to amplitude ε, falls as ε² (order 2 to 0.15 between ε = 4 mm and 2 mm), the
//   twin being written apart from physis's solver.
// - Lorentz's linearisation: the matched drag r = (8/3π) C_f U/h₀ dissipates over a period of u = U sin ωt the mean
//   power C_f⟨|u|³⟩ of the quadratic drag, computed by quadrature (relative 1e−10).
// - Fading memory (the echo-state property of ch. 19's theorem on damped subcritical reservoirs): two channels
//   (samples of 0.1 s) started 5 cm apart and driven alike come within 1e−6 of their first gap in 100 s.
// - Jaeger's bound: the memory capacity of the 32 gauges is at most 32.
// - A product: for an independent, symmetric input, neither the twin nor the delay line can read
//   u_{k−1} u_{k−3} (held-out NRMSE above 0.95: such a product is uncorrelated with every linear functional of the
//   input); the channel's reading of it is reported at amplitudes of 5, 10 and 20 cm.
// - The EC2 task as the monograph's engine defines it (input, target, split, ridge 1e−5, 12 taps): the delay line
//   gives the engine's own 0.638132 (absolute 5e−7), which shows the task replicated.
// - Reported (printed, not held): the EC2 task for the channel, the matched twin and the twin at its best drag,
//   beside the monograph's 0.561514 and 0.598183, and again with a washout of two transits; NARMA10; the memory
//   capacities.

#include <physical_computing/fluids/channel_reservoir.hpp>

#include <calx/quadrature/gauss_kronrod.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <tyche/learning/readout.hpp>

#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

using physical_computing::fluids::ChannelReservoir;
namespace tl = tyche::learning;
using calx::linalg::Rectangular;

namespace {

double max_abs(const Rectangular& m) {
  double s = 0;
  for (double x : m.a) s = std::max(s, std::fabs(x));
  return s;
}
double max_gap(const Rectangular& a, const Rectangular& b) {
  double s = 0;
  for (std::size_t i = 0; i < a.a.size(); i++) s = std::max(s, std::fabs(a.a[i] - b.a[i]));
  return s;
}

// The EC2 input: u(t) = 0.08 sin 1.7t + 0.05 sin(3.9t + 0.7) + 0.03 cos 0.65t at t = k Δt (validate_eccc_master.py).
std::vector<double> ec2_input(std::size_t n, double dt, double scale = 1) {
  std::vector<double> u(n);
  for (std::size_t k = 0; k < n; k++) {
    const double t = static_cast<double>(k) * dt;
    u[k] = scale * (0.08 * std::sin(1.7 * t) + 0.05 * std::sin(3.9 * t + 0.7) + 0.03 * std::cos(0.65 * t));
  }
  return u;
}

// The twin's held-out error at the best drag of a grid about the matched one.
struct TwinScan {
  double matched_error = 0, best_error = 0, best_damping = 0;
};
TwinScan scan_twin(const ChannelReservoir& ch, std::span<const double> u, std::span<const double> y, tl::Split split, double ridge) {
  const double r0 = ch.matched_damping(u);
  TwinScan s;
  s.matched_error = tl::readout_error(ch.run_linear(u, r0), y, split, ridge);
  s.best_error = s.matched_error, s.best_damping = r0;
  for (double f : {0.0, 0.125, 0.25, 0.5, 2.0, 4.0, 8.0}) {
    const double e = tl::readout_error(ch.run_linear(u, f * r0), y, split, ridge);
    if (e < s.best_error) s.best_error = e, s.best_damping = f * r0;
  }
  return s;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const ChannelReservoir ec2;

  {  // The twin is linear.
    calx::random::Stream rng(3, 0xC4A1, 0, 0);
    std::vector<double> u1(300), u2(300), sum(300), triple(300);
    for (std::size_t k = 0; k < 300; k++) u1[k] = rng.uniform(-0.05, 0.05), u2[k] = rng.uniform(-0.05, 0.05), sum[k] = u1[k] + u2[k], triple[k] = 3 * u1[k];
    const double r = 0.3;
    const auto a = ec2.run_linear(u1, r), b = ec2.run_linear(u2, r), c = ec2.run_linear(sum, r), d = ec2.run_linear(triple, r);
    Rectangular ab = a;
    for (std::size_t i = 0; i < ab.a.size(); i++) ab.a[i] += b.a[i];
    Rectangular a3 = a;
    for (double& x : a3.a) x *= 3;
    s.check("twin: superposition (relative)", max_gap(c, ab) / max_abs(c), 1e-12);
    s.check("twin: homogeneity (relative)", max_gap(d, a3) / max_abs(d), 1e-12);
  }

  {  // The twin is the channel's linearisation.
    ChannelReservoir::Parameters p;
    p.friction = 0;
    const ChannelReservoir ch(p);
    auto gap = [&](double eps) {
      const auto u = ec2_input(400, p.sample, eps / 0.16);
      return max_gap(ch.run(u).eta, ch.run_linear(u, 0.0));
    };
    const double g1 = gap(4e-3), g2 = gap(2e-3);
    s.check("twin: without drag the channel departs from it as ε² (order between ε = 4 mm and 2 mm)", calx::verification::order(g1, g2) - 2, 0.15);
  }

  {  // Lorentz's linearisation.
    const double cf = 0.45, h0 = 0.5, U = 0.3, w = 2.0;
    const double r = ChannelReservoir::equivalent_damping(cf, U, h0);
    const double T = 2 * std::numbers::pi / w;
    const double quad = calx::quadrature::integrate([&](double t) { const double u = U * std::sin(w * t); return cf * std::fabs(u) * u * u; }, 0, T, 0, 1e-13).value / T;
    const double lin = calx::quadrature::integrate([&](double t) { const double u = U * std::sin(w * t); return r * h0 * u * u; }, 0, T, 0, 1e-13).value / T;
    s.check("Lorentz: the matched linear drag dissipates the quadratic drag's mean power (relative)", lin / quad - 1, 1e-10);
  }

  // Independent inputs, held for 0.1 s each.
  ChannelReservoir::Parameters pi;
  pi.sample = 0.1;
  const ChannelReservoir slow(pi);
  const std::size_t n = 4000;
  const tl::Split split{200, 3000};
  calx::random::Stream rng(11, 0xC4A1, 1, 0);
  std::vector<double> sym(n);
  for (double& x : sym) x = rng.uniform(-0.1, 0.1);
  const double ridge = 1e-8;

  {  // Fading memory.
    const auto u = ec2_input(1000, pi.sample);
    std::vector<double> bump(pi.cells, 0.0);
    for (std::size_t i = 8; i < 16; i++) bump[i] = 0.05;
    const auto a = slow.run(u).eta, b = slow.run(u, bump).eta;
    auto gap_at = [&](std::size_t k) {
      double g = 0;
      for (std::size_t i = 0; i < a.cols; i++) g = std::max(g, std::fabs(a(k, i) - b(k, i)));
      return g;
    };
    std::printf("  fading memory: gap over the first gap after 10 s %.3e, 30 s %.3e, 100 s %.3e\n", gap_at(99) / 0.05, gap_at(299) / 0.05, gap_at(999) / 0.05);
    s.check("fading memory: two channels started 5 cm apart, driven alike, after 100 s (gap over the first gap)", gap_at(999) / 0.05, 1e-6);
  }

  {  // Memory capacity.
    const auto X = slow.run(sym).eta;
    const auto mc = tl::memory_capacity(X, sym, split, 60, ridge);
    const auto mt = tl::memory_capacity(slow.run_linear(sym, slow.matched_damping(sym)), sym, split, 60, ridge);
    const auto md = tl::memory_capacity(tl::tapped_delay(sym, 32), sym, split, 60, ridge);
    std::printf("  memory capacity (delays 1–60, 32 signals): channel %.2f, matched twin %.2f, delay line of 32 taps %.2f\n", mc.total, mt.total, md.total);
    s.require("Jaeger's bound: the channel's memory capacity is at most its 32 gauges", mc.total <= 32.0);
  }

  {  // A product of two delayed inputs, at three amplitudes.
    for (double amp : {0.05, 0.1, 0.2}) {
      std::vector<double> v(n), y(n, 0.0);
      for (std::size_t k = 0; k < n; k++) v[k] = sym[k] * amp / 0.1;
      for (std::size_t k = 3; k < n; k++) y[k] = v[k - 1] * v[k - 3];
      const auto c = tl::compare(slow.run(v).eta, slow.run_linear(v, slow.matched_damping(v)), v, y, split, 12, ridge);
      const auto t = scan_twin(slow, v, y, split, ridge);
      std::printf("  product u(k−1) u(k−3), ±%.2f m on 0.5 m: channel %.4f, twin matched %.4f (best %.4f), delay line %.4f; channel wins: %s (gain %.3f)\n", amp, c.system,
                  c.linear_twin, t.best_error, c.delay_line, c.system_wins() && c.system < t.best_error ? "yes" : "no", std::min(c.best_baseline(), t.best_error) / c.system);
      if (amp == 0.1) s.require("product: neither the twin (at any drag scanned) nor the delay line reads it (NRMSE > 0.95)", t.best_error > 0.95 && c.delay_line > 0.95);
    }
  }

  {  // NARMA10, the input in [0, 0.5] carried to levels of ±0.1 m.
    std::vector<double> u01(n), lv(n);
    calx::random::Stream r2(12, 0xC4A1, 2, 0);
    for (std::size_t k = 0; k < n; k++) u01[k] = r2.uniform(0, 0.5), lv[k] = 0.4 * (u01[k] - 0.25);
    const auto target = tl::narma(u01, 10);
    const auto c = tl::compare(slow.run(lv).eta, slow.run_linear(lv, slow.matched_damping(lv)), lv, target.y, split, 12, ridge);
    const auto t = scan_twin(slow, lv, target.y, split, ridge);
    std::printf("  NARMA10: channel %.4f, twin matched %.4f (best %.4f), delay line %.4f; channel wins: %s; target bounded: %s\n", c.system, c.linear_twin, t.best_error,
                c.delay_line, c.system_wins() && c.system < t.best_error ? "yes" : "no", target.bounded ? "yes" : "no");
  }

  {  // The EC2 task: as the engine runs it, and again with a washout longer than two transits of the channel.
    auto task = [&](std::size_t m, tl::Split sp, const char* label) {
      const auto u = ec2_input(m, ec2.parameters().sample);
      std::vector<double> y(m, 0.0);
      for (std::size_t k = 12; k < m; k++)
        y[k] = 1.4 * u[k - 4] * u[k - 9] + 0.8 * u[k - 6] * u[k - 6] - 0.5 * u[k - 11] * u[k - 3] * u[k - 3] + 0.3 * u[k - 7];
      const double rg = 1e-5;
      const auto c = tl::compare(ec2.run(u).eta, ec2.run_linear(u, ec2.matched_damping(u)), u, y, sp, 12, rg);
      const auto t = scan_twin(ec2, u, y, sp, rg);
      std::printf("  EC2 task, %s: channel %.6f, twin matched %.6f (drag %.3f/s; best %.6f at %.3f/s), delay line %.6f\n", label, c.system, c.linear_twin,
                  ec2.matched_damping(u), t.best_error, t.best_damping, c.delay_line);
      return c;
    };
    const auto c = task(420, {60, 280}, "the engine's 420 samples, washout 60, train to 280 (monograph: 0.561514, 0.598183, 0.638132)");
    s.check("EC2 task: the delay line reproduces the monograph's 0.638132 (the task, split and taps as its engine's; absolute)", c.delay_line - 0.638132, 5e-7);
    task(3000, {600, 2000}, "3000 samples, washout 600 (9 s, two transits), train to 2000");
  }

  return s.done();
}
