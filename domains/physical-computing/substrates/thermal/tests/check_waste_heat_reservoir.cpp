// Checks of the waste-heat reservoir (waste_heat_reservoir.hpp): ch17's lumped network of twelve nodes in three tiers
// of capacity (1700, 3400 and 5950 J/(m² K), the sensible heat of 1, 2 and 3.5 mm of PCM laminate), convective and
// radiative sinks toward a 280 K sky, a chain of conductors, four NDTR bridges within the echo-state budget, and the
// waste-heat input into nodes 0 and 6; samples of 20 s, Runge–Kutta steps of 2 s.
//
// - Conservation: Σ C_i ΔT_i equals the heat in less the heat out, each summed with the integrator's weights (the
//   bridges' fluxes cancel), to rounding.
// - The twin is linear: driven by u₁ + u₂ − ū it reads the sum of its responses to u₁ and u₂ about T* (1e−12).
// - The twin is the network's linearisation: the gap between them, driven by ū + ε s_k, falls as ε² (ratio 4 ± 0.6
//   between ε = 0.2 and 0.1).
// - The NDTR law: the least slope is −2g₀e^{−3/2} at Δ = √3 w (by Brent's minimiser, 1e−8).
// - The budget is sharp for a pair: two equal nodes with linear sinks h joined by one NDTR bridge keep two stable
//   states under one load when 2a⁻ = 1.1 h (started apart, they come to rest 0.88 K apart, each on a rising branch of
//   F(x) = h x + 2Φ(x)), and forget their start when 2a⁻ = 0.9 h (within the theorem's 4 e^{−μt} K).
// - The echo-state theorem on the twelve nodes: two copies started up to 3 K apart and driven alike by NARMA's input
//   stay within e^{−μt} of their first gap in the C-weighted ℓ₁ norm, μ the theorem's margin on the temperatures
//   visited; the measured rate of contraction (1.4 μ) is reported beside it.
// - Jaeger's bound: the memory capacities of the network and its twin are at most 12.
// - The monograph's Proposition (part 1): neither the twin nor a delay line can read the product v_{k−1} v_{k−3} of a
//   centred, independent input (held-out NRMSE above 0.95); the network's reading of it is reported at the checks'
//   drive and at four times it.
// - NARMA10 (the shared benchmark): the network, its twin and a 12-tap delay line under one split and ridge; the
//   verdict is reported.
// - The tiers' times in the monograph's district-heating example, ρ L d²/(2 k_l ΔT) with ΔT = 15 K: 25.76, 103.03 and
//   315.53 s, within half a unit of the last digit; its range [6, 650] s for d in [0.5, 5] mm holds 6.44 to 643.9 s.

#include <physical_computing/thermal/waste_heat_reservoir.hpp>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include <calx/optimisation/minimise.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <tyche/learning/readout.hpp>

using namespace physical_computing::thermal;
namespace tl = tyche::learning;
using calx::linalg::Rectangular;

namespace {

std::string text(const char* format, double a, double b = 0, double c = 0, double d = 0, double e = 0, double f = 0) {
  char buffer[320];
  std::snprintf(buffer, sizeof buffer, format, a, b, c, d, e, f);
  return buffer;
}

constexpr double period = 20, dt = 2;

WasteHeatReservoir network(double beta = 120) {
  std::vector<WasteHeatReservoir::Node> nodes(12);
  const double tiers[3] = {1700, 3400, 5950};
  for (std::size_t i = 0; i < 12; i++) nodes[i].capacity = tiers[i % 3];
  nodes[0].coupling = beta, nodes[6].coupling = beta;
  std::vector<ThermalBridge> bridges;
  for (std::size_t i = 0; i + 1 < 12; i++) bridges.push_back({i, i + 1, ThermalBridge::Kind::conductor, 3.0, 1.0});
  for (std::size_t i : {0u, 3u, 6u, 9u}) bridges.push_back({i, (i + 3) % 12, ThermalBridge::Kind::ndtr, 5.0, 1.0});
  return WasteHeatReservoir(nodes, bridges);
}

std::vector<double> inputs(std::size_t n, std::uint32_t stream) {
  calx::random::Stream rng(20261210, stream, 0, 0);
  std::vector<double> u(n);
  for (auto& x : u) x = rng.uniform(0.0, 0.5);
  return u;
}

double c_norm(const WasteHeatReservoir& r, const std::vector<double>& a, const std::vector<double>& b) {
  double s = 0;
  for (std::size_t i = 0; i < a.size(); i++) s += r.nodes()[i].capacity * std::fabs(a[i] - b[i]);
  return s;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const double ubar = 0.25;
  const WasteHeatReservoir base = network();
  const std::vector<double> Tstar = base.steady_state(ubar);

  // 1. Conservation.
  {
    WasteHeatReservoir r = base;
    r.set_state(Tstar);
    const double e0 = r.energy();
    const auto u = inputs(500, 1);
    for (double x : u) r.hold(x, period, dt);
    const double balance = (r.energy() - e0) - (r.heat_in() - r.heat_out());
    s.check(text("conservation: Σ C ΔT − (in − out) over 10⁴ s, relative to the heat through (%.4e J/m²)", r.heat_in()), balance / r.heat_in(), 1e-12);
  }

  const LinearThermalTwin twin0(base, ubar);

  // 2. The twin is linear.
  {
    const auto a = inputs(300, 2), b = inputs(300, 3);
    std::vector<double> sum(300);
    for (std::size_t k = 0; k < 300; k++) sum[k] = a[k] + b[k] - ubar;
    LinearThermalTwin ta = twin0, tb = twin0, tsum = twin0;
    const auto Xa = ta.drive(a, period, dt), Xb = tb.drive(b, period, dt), Xs = tsum.drive(sum, period, dt);
    double worst = 0, scale = 0;
    for (std::size_t k = 0; k < 300; k++)
      for (std::size_t i = 0; i < 12; i++) {
        const double ea = Xa(k, i) - Tstar[i], eb = Xb(k, i) - Tstar[i], es = Xs(k, i) - Tstar[i];
        worst = std::fmax(worst, std::fabs(es - ea - eb)), scale = std::fmax(scale, std::fabs(es));
      }
    s.check(text("the twin is linear: |e(u₁ + u₂ − ū) − e(u₁) − e(u₂)| over the largest response (%.4f K)", scale), worst / scale, 1e-12);
  }

  // 3. The twin is the linearisation.
  double gaps[2];
  {
    calx::random::Stream rng(20261210, 4, 0, 0);
    std::vector<double> sgn(400);
    for (auto& x : sgn) x = rng.uniform(-1.0, 1.0);
    int idx = 0;
    for (double eps : {0.2, 0.1}) {
      std::vector<double> u(400);
      for (std::size_t k = 0; k < 400; k++) u[k] = ubar + eps * sgn[k];
      WasteHeatReservoir r = base;
      r.set_state(Tstar);
      LinearThermalTwin t = twin0;
      const auto X = r.drive(u, period, dt), Y = t.drive(u, period, dt);
      double g = 0;
      for (std::size_t k = 0; k < 400; k++)
        for (std::size_t i = 0; i < 12; i++) g = std::fmax(g, std::fabs(X(k, i) - Y(k, i)));
      gaps[idx++] = g;
    }
    s.check(text("the twin is the linearisation: gap %.4e K at ε = 0.2, %.4e K at 0.1; |ratio/4 − 1|", gaps[0], gaps[1]), gaps[0] / gaps[1] / 4 - 1, 0.15);
  }

  // 4. The NDTR law's least slope.
  {
    const ThermalBridge b{0, 1, ThermalBridge::Kind::ndtr, 5.0, 1.3};
    const auto m = calx::optimisation::brent_minimise([&](double d) { return b.slope(d); }, 0.5, 4.0, 1e-12);
    const double err = std::fmax(std::fabs(m.x / (std::sqrt(3.0) * b.width) - 1), std::fabs(-m.f / b.worst_negative_slope() - 1));
    s.check(text("the NDTR law: least slope %.6f W/(m² K) at Δ = %.6f K (−2g₀e^{−3/2} = %.6f at √3 w); relative error", m.f, m.x, -b.worst_negative_slope()), err, 1e-8);
  }

  // 5. The budget is sharp for a pair.
  {
    auto pair_gap = [](double over) {
      const double h = 10, w = 1, g0 = over * h / (4 * std::exp(-1.5));
      std::vector<WasteHeatReservoir::Node> nodes(2);
      for (auto& n : nodes) n.capacity = 3400, n.convection = h, n.emissivity = 0;
      nodes[0].coupling = 1;
      const ThermalBridge br{0, 1, ThermalBridge::Kind::ndtr, g0, w};
      const WasteHeatReservoir pair(nodes, {br});
      // F(x) = h x + 2Φ(x): the load q between its local extremes when they exist, else F(√3 w).
      auto F = [&](double x) { return h * x + 2 * br.flux(x); };
      double q = F(std::sqrt(3.0) * w);
      if (over > 1) {
        const auto top = calx::optimisation::brent_maximise(F, 0.5, std::sqrt(3.0) * w, 1e-12);
        const auto low = calx::optimisation::brent_minimise(F, std::sqrt(3.0) * w, 4.0, 1e-12);
        q = 0.5 * (top.f + low.f);
      }
      WasteHeatReservoir a = pair, b = pair;
      a.set_state({300.0, 300.0}), b.set_state({304.0, 300.0});
      a.hold(q, 4e4, 2), b.hold(q, 4e4, 2);
      const double xa = a.state()[0] - a.state()[1], xb = b.state()[0] - b.state()[1];
      // Each end an equilibrium of C ẋ = q − F(x) on a rising branch; the theorem's rate (h − 2a⁻)/C where it holds.
      const double rest = std::fmax(std::fabs(F(xa) - q), std::fabs(F(xb) - q)) / q;
      const double rising = std::fmin(h + 2 * br.slope(xa), h + 2 * br.slope(xb));
      const double mu = (h - 4 * g0 * std::exp(-1.5)) / 3400;
      return std::vector<double>{std::fabs(xa - xb), xa, xb, q, rest, rising, 4 * std::exp(-mu * 4e4)};
    };
    const auto over = pair_gap(1.1), under = pair_gap(0.9);
    s.require("the budget is sharp for a pair: two stable states at 2a⁻ = 1.1 h, one at 0.9 h",
              over[0] > 0.5 && over[4] < 1e-9 && over[5] > 0 && under[0] <= under[6],
              text("at 1.1 h the starts end at x = %.4f and %.4f K, both at rest (%.1e) on rising branches (least F′ %.3f), load %.3f W/m²", over[1], over[2], over[4], over[5], over[3]) +
                  text("; at 0.9 h they end %.2e K apart, within the theorem's 4e^{−μt} = %.2e K", under[0], under[6]));
  }

  const auto u = inputs(3200, 5);
  const tl::Split split{200, 2200};

  // 6. The echo-state theorem on the twelve nodes.
  {
    WasteHeatReservoir a = base, b = base;
    calx::random::Stream rng(20261210, 6, 0, 0);
    std::vector<double> T0 = Tstar, T1 = Tstar;
    for (auto& x : T1) x += rng.uniform(-3.0, 3.0);
    a.set_state(T0), b.set_state(T1);
    const double first = c_norm(base, T0, T1);
    std::vector<double> norms;
    double lo = 1e300;
    for (std::size_t k = 0; k < 600; k++) {
      a.hold(u[k], period, dt), b.hold(u[k], period, dt);
      norms.push_back(c_norm(base, a.state(), b.state()));
      for (std::size_t i = 0; i < 12; i++) lo = std::fmin(lo, std::fmin(a.state()[i], b.state()[i]));
    }
    const double mu = base.echo_state_margin(lo);
    double worst = 0;
    for (std::size_t k = 0; k < norms.size(); k++) worst = std::fmax(worst, norms[k] / (first * std::exp(-mu * period * static_cast<double>(k + 1))));
    const double measured = std::log(norms[9] / norms[99]) / (90 * period);
    s.require("the echo-state theorem: ‖T − T′‖_{C,1} ≤ e^{−μt}‖T(0) − T′(0)‖_{C,1} on the twelve nodes",
              mu > 0 && worst <= 1,
              text("μ = %.4e /s on T ≥ %.3f K; largest ratio to the bound %.3e; measured contraction %.4e /s (%.1f times μ)", mu, lo, worst, measured, measured / mu));
  }

  WasteHeatReservoir sys = base;
  sys.set_state(Tstar);
  LinearThermalTwin lin = twin0;
  const Rectangular X = sys.drive(u, period, dt), Y = lin.drive(u, period, dt);

  // 7. Jaeger's bound.
  {
    const auto mx = tl::memory_capacity(X, u, split, 40), my = tl::memory_capacity(Y, u, split, 40);
    s.require("Jaeger's bound: the memory capacities of the network and its twin are at most 12", mx.total <= 12 && my.total <= 12,
              text("network %.4f, twin %.4f (delays 1 to 40)", mx.total, my.total));
  }

  // 8. The product of a centred input, at the checks' drive (β = 120 W/m²) and four times harder.
  {
    std::vector<double> y(u.size(), 0.0);
    for (std::size_t k = 3; k < u.size(); k++) y[k] = (u[k - 1] - ubar) * (u[k - 3] - ubar);
    const auto c = tl::compare(X, Y, u, y, split, 12);
    const WasteHeatReservoir hard = network(480);
    WasteHeatReservoir hs = hard;
    hs.set_state(hard.steady_state(ubar));
    LinearThermalTwin ht(hard, ubar);
    const auto Xh = hs.drive(u, period, dt), Yh = ht.drive(u, period, dt);
    const auto ch = tl::compare(Xh, Yh, u, y, split, 12);
    s.require("the Proposition, part 1: neither the twin nor a delay line reads v_{k−1} v_{k−3}", c.linear_twin > 0.95 && c.delay_line > 0.95 && ch.linear_twin > 0.95,
              text("held-out NRMSE at β = 120: network %.4f, twin %.4f, delay line %.4f; at β = 480: network %.4f, twin %.4f", c.system, c.linear_twin, c.delay_line, ch.system, ch.linear_twin) +
                  text(" (gains %.4f and %.4f)", c.gain(), ch.gain()));
  }

  // 9. NARMA10.
  {
    const auto target = tl::narma(u, 10);
    const auto c = tl::compare(X, Y, u, target.y, split, 12);
    s.require("NARMA10: the network, its twin and a 12-tap delay line under one split", target.bounded && std::isfinite(c.system) && std::isfinite(c.linear_twin),
              text("held-out NRMSE: network %.4f, twin %.4f, delay line %.4f; ", c.system, c.linear_twin, c.delay_line) +
                  (c.system_wins() ? "the network beats both" : "a baseline wins") + text(" (gain %.4f)", c.gain()));
  }

  // 10. The tiers' times of the district-heating example.
  {
    auto tau = [](double d) { return 850 * 2e5 * d * d / (2 * 0.22 * 15); };
    double worst = 0;
    worst = std::fmax(worst, std::fabs(tau(1e-3) - 25.76) / 0.005);
    worst = std::fmax(worst, std::fabs(tau(2e-3) - 103.03) / 0.005);
    worst = std::fmax(worst, std::fabs(tau(3.5e-3) - 315.53) / 0.005);
    const bool range = tau(0.5e-3) >= 6 && tau(5e-3) <= 650;
    s.check(text("the tiers' times: %.4f, %.4f, %.4f s; the range %.2f to %.1f s; |error| ÷ half the last printed digit", tau(1e-3), tau(2e-3), tau(3.5e-3), tau(0.5e-3), tau(5e-3)),
            range ? worst : 1e9, 1.0);
  }

  return s.done();
}
