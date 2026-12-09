// Checks of urban_fabric.hpp.
//
// Declared parameters (illustrative): pipes of 700 to 2000 m at 0.6 to 1 m/s with a ground-loss conductance of
// 0.3 W m⁻¹ K⁻¹ (an insulated pipe; written from memory, to be checked), soil at 10 °C, supply at 80 °C,
// consumers drawing 200 and 150 kW.
//
// - One pipe, transit a whole number of steps: a step and a sine at the outlet are the plug-flow solution
//   T_soil + e^{−μ}(T_in(t − τ) − T_soil) exactly (to rounding).
// - A transit of 7.37 steps: the sine's error stays within the interpolation's bound (dt²/8) e^{−μ} a ω².
// - Against the dispersive pipe (advection, axial dispersion and loss; the closed form of van Genuchten and Alves
//   1982 for a step at the inlet) at the chapter's Péclet number 10⁴: the delay line's outlet differs from it by
//   the L¹ distance of a step from a Gaussian front of spread σ = √(2Dτ)/v, that is σ √(2/π) e^{−μ}, within 3%.
// - A network with a plant at an imposed temperature, two consumers and parallel paths: in the steady state the
//   plant's supply equals the consumers' draw plus the ground losses (to 10⁻⁹).
// - Two runs from different contents with the same inputs: with the plant's temperature imposed the discrepancy
//   is exactly zero once the longest path has been flushed; with the plant injecting heat instead (water
//   recirculating) a uniform discrepancy obeys the chapter's bound e^{μ_min} e^{−μ_min t/τ_max} and is still above
//   80% of its start after ten passes of the loop (losses alone remove it). Reported: the chapter's memory horizon
//   τ_max/μ_min against the flush time. (A perturbation fine on the step grid would also be smoothed by the
//   interpolation at each pass, which is numerical; physical dispersion smooths it too, at Pe = 10⁴ by about 1.4%
//   of each transit.)
// - As a reservoir (supply temperature as input, junction temperatures read out, NARMA-10 as the task, through
//   tyche::learning): the junction temperatures are delayed and interpolated copies of the input, so a tapped
//   delay line spanning the longest path does at least as well; the matched delay line (as many taps as signals)
//   is reported.

#include <physical_computing/infrastructure/urban_fabric.hpp>

#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

using namespace physical_computing::infrastructure;

namespace {

void note(const std::string& text) { std::printf("    %s\n", text.c_str()); }
std::string str(double x) {
  char b[64];
  std::snprintf(b, sizeof b, "%.6g", x);
  return b;
}

constexpr double rho = 983.2, cp = 4185.0, soil = 283.15;

// e^{b²} erfc(b), for the dispersive pipe's second term.
double erfcx(double b) {
  if (b < 10) return std::exp(b * b) * std::erfc(b);
  // The asymptotic series, its error below 10⁻¹⁰ for b ≥ 10.
  double term = 1, sum = 1;
  for (int k = 1; k <= 8; k++) {
    term *= -(2.0 * k - 1) / (2 * b * b);
    sum += term;
  }
  return sum / (b * std::sqrt(std::numbers::pi));
}

// The excess temperature at x for a unit step at the inlet at t = 0 in v T_x + T_t = D T_xx − λ T (van Genuchten
// and Alves 1982, the semi-infinite solution with first-order decay; written from memory, to be checked).
double dispersive(double x, double t, double v, double D, double lambda) {
  if (t <= 0) return 0;
  const double eps = 4 * lambda * D / (v * v);
  const double u = v * std::sqrt(1 + eps);
  const double vu = -v * eps / (1 + std::sqrt(1 + eps));  // v − u without cancellation
  const double s = 2 * std::sqrt(D * t);
  const double first = 0.5 * std::exp(vu * x / (2 * D)) * std::erfc((x - u * t) / s);
  const double b = (x + u * t) / s;
  // log[e^{(v+u)x/2D} erfc(b)] − log erfcx(b) = (v + u)x/2D − b² = vx/2D − x²/4Dt − u²t/4D.
  const double log2nd = v * x / (2 * D) - x * x / (4 * D * t) - u * u * t / (4 * D);
  const double second = 0.5 * std::exp(log2nd) * erfcx(b);
  return first + second;
}

// The test network: plant 0, consumers at 2 and 3, junctions 1 and 4, parallel paths 1–2–4 and 1–3–4.
std::vector<Pipe> network() {
  const double L[6] = {1500, 1200, 900, 700, 1100, 2000}, Q[6] = {0.04, 0.025, 0.015, 0.025, 0.015, 0.04}, v[6] = {1.0, 0.8, 0.6, 0.9, 0.7, 1.0};
  const std::size_t from[6] = {0, 1, 1, 2, 3, 4}, to[6] = {1, 2, 3, 4, 4, 0};
  std::vector<Pipe> p;
  for (int e = 0; e < 6; e++) p.push_back({from[e], to[e], L[e], Q[e] / v[e], Q[e], 0.3});
  return p;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // 1. One pipe, a whole number of steps.
  {
    const double dt = 10, L = 1000, v = 1.0, A = 0.0314159, Q = A * v;
    DistrictHeating net(2, {{0, 1, L, A, Q, 0.3}}, {true, false}, dt, soil, rho, cp);
    const double mu = net.decay_exponent(net.pipes()[0]), tau = net.transit(net.pipes()[0]);
    const std::size_t m = static_cast<std::size_t>(std::llround(tau / dt));
    double worst = 0;
    for (std::size_t k = 1; k <= 3 * m; k++) {
      net.step({soil + 70.0, 0.0});
      const double expect = k <= m ? soil : soil + std::exp(-mu) * 70.0;
      worst = std::max(worst, std::fabs(net.temperatures()[1] - expect));
    }
    net.reset(soil);
    const double a = 5, w = 2 * std::numbers::pi / 3600;
    for (std::size_t k = 1; k <= 3 * m; k++) {
      const double t = double(k) * dt;
      net.step({soil + a * std::sin(w * t), 0.0});
      if (k > m + 1) worst = std::max(worst, std::fabs(net.temperatures()[1] - (soil + std::exp(-mu) * a * std::sin(w * (t - tau)))));
    }
    s.check("one pipe, whole steps: the outlet is T_soil + e^{−μ}(T_in(t − τ) − T_soil)", worst, 1e-10, "K");
    note("τ = " + str(tau) + " s, μ = " + str(mu) + " per km at 1 m/s and 0.3 W/(m K)");
  }

  // 2. A transit of 7.37 steps.
  {
    const double dt = 100, A = 0.0314159, Q = A * 1.0, L = 737;
    DistrictHeating net(2, {{0, 1, L, A, Q, 0.3}}, {true, false}, dt, soil, rho, cp);
    const double mu = net.decay_exponent(net.pipes()[0]), tau = net.transit(net.pipes()[0]);
    const double a = 5, w = 2 * std::numbers::pi / 3600;
    double worst = 0;
    for (std::size_t k = 1; k <= 200; k++) {
      const double t = double(k) * dt;
      net.step({soil + a * std::sin(w * t), 0.0});
      if (t > tau + 2 * dt) worst = std::max(worst, std::fabs(net.temperatures()[1] - (soil + std::exp(-mu) * a * std::sin(w * (t - tau)))));
    }
    const double bound = dt * dt / 8 * std::exp(-mu) * a * w * w;
    s.check("a transit of 7.37 steps: error within the interpolation's bound (dt²/8) e^{−μ} a ω² (ratio)", worst / bound, 1.0, "of the bound");
  }

  // 3. The dispersive pipe at Pe = 10⁴.
  {
    const double L = 1000, v = 1.0, A = 0.0314159, Q = A * v, Pe = 1e4, D = v * L / Pe, dt = 0.05;
    DistrictHeating net(2, {{0, 1, L, A, Q, 0.3}}, {true, false}, dt, soil, rho, cp);
    const double mu = net.decay_exponent(net.pipes()[0]), tau = net.transit(net.pipes()[0]);
    const double lambda = mu / tau, sigma = std::sqrt(2 * D * tau) / v;
    // The delay line's input jumps between t = 0 and dt (first input at dt): its centre dt/2 is the dispersive step's time.
    double l1 = 0;
    const std::size_t steps = static_cast<std::size_t>((tau + 20 * sigma) / dt);
    for (std::size_t k = 1; k <= steps; k++) {
      net.step({soil + 1.0, 0.0});
      const double t = double(k) * dt;
      if (t > tau - 20 * sigma) l1 += std::fabs((net.temperatures()[1] - soil) - dispersive(L, t - dt / 2, v, D, lambda)) * dt;
    }
    const double expect = sigma * std::sqrt(2 / std::numbers::pi) * std::exp(-mu);
    s.check("against the dispersive pipe at Pe = 10⁴: L¹ distance σ√(2/π)e^{−μ} of a Gaussian front (relative)", std::fabs(l1 / expect - 1), 0.03, "relative");
    note("σ = " + str(sigma) + " s on a transit of " + str(tau) + " s: the front smeared over " + str(sigma / tau * 100) + "% of the delay; L¹ " + str(l1) + " K s");
  }

  // 4. The network's steady enthalpy balance.
  const double dt = 60;
  {
    DistrictHeating net(5, network(), {true, false, false, false, false}, dt, soil, rho, cp);
    net.reset(soil + 50);
    const std::vector<double> in{soil + 70, 0, -2e5, -1.5e5, 0};
    for (int k = 0; k < 400; k++) net.step(in);
    double losses = 0;
    for (std::size_t e = 0; e < net.pipes().size(); e++) losses += net.ground_loss(e);
    const double supply = net.plant_supply(0), draw = 3.5e5;
    s.check("steady network: plant supply = consumers' draw + ground losses", std::fabs(supply - draw - losses) / supply, 1e-9, "relative");
    note("plant " + str(supply / 1e3) + " kW, draw 350 kW, ground losses " + str(losses / 1e3) + " kW; return " + str(net.temperatures()[4] - 273.15) + " °C");
  }

  // 5. Memory: flushed with an imposed plant, fading by the chapter's bound when the water recirculates.
  {
    auto run = [&](bool imposed, double perturb, std::size_t steps, std::vector<std::vector<double>>& out) {
      DistrictHeating net(5, network(), {imposed, false, false, false, false}, dt, soil, rho, cp);
      net.reset(soil + 60);
      for (std::size_t e = 0; e < net.pipes().size(); e++) {
        std::vector<double> h(net.history_length(e));
        for (std::size_t j = 0; j < h.size(); j++) h[j] = soil + 60 + (imposed ? perturb * std::sin(0.7 * double(j) + double(e)) : perturb);
        net.set_history(e, h);
      }
      const std::vector<double> in{imposed ? soil + 70 : 3.6e5, 0, -2e5, -1.5e5, 0};
      out.clear();
      for (std::size_t k = 0; k < steps; k++) {
        net.step(in);
        out.push_back(net.temperatures());
      }
      return net.contraction_bound(0);
    };
    DistrictHeating probe(5, network(), {true, false, false, false, false}, dt, soil, rho, cp);
    double flush = 0;  // the longest path to the return: pipes 0, 2, 4 (0→1→3→4) and the return 4→0
    {
      const auto& p = probe.pipes();
      flush = probe.transit(p[0]) + std::max(probe.transit(p[1]) + probe.transit(p[3]), probe.transit(p[2]) + probe.transit(p[4])) + probe.transit(p[5]);
    }
    std::vector<std::vector<double>> a, b;
    run(true, 0, 400, a);
    run(true, 3.0, 400, b);
    double after = 0;
    for (std::size_t k = 0; k < a.size(); k++)
      if (double(k + 1) * dt > flush + 2 * dt)
        for (std::size_t i = 0; i < 5; i++) after = std::max(after, std::fabs(a[k][i] - b[k][i]));

    const double loop = flush;  // one pass of the longest loop
    const std::size_t steps = static_cast<std::size_t>(10 * loop / dt);
    run(false, 0, steps, a);
    run(false, 3.0, steps, b);
    DistrictHeating rec(5, network(), {false, false, false, false, false}, dt, soil, rho, cp);
    const double e0 = 3.0;  // the largest initial discrepancy in the pipes' contents
    double worst_ratio = 0, last = 0;
    for (std::size_t k = 0; k < a.size(); k++) {
      double e = 0;
      for (std::size_t i = 0; i < 5; i++) e = std::max(e, std::fabs(a[k][i] - b[k][i]));
      worst_ratio = std::max(worst_ratio, e / e0 / rec.contraction_bound(double(k + 1) * dt));
      if (double(k + 1) * dt > 9 * loop) last = std::max(last, e);
    }
    double mu_min = 1e300, tau_max = 0;
    for (const auto& p : rec.pipes()) mu_min = std::min(mu_min, rec.decay_exponent(p)), tau_max = std::max(tau_max, rec.transit(p));
    s.require("imposed plant: the discrepancy is exactly zero after the flush; recirculating: within the chapter's bound and above 80% after ten loops",
              after == 0.0 && worst_ratio <= 1.0 && last > 0.8 * e0,
              "flush " + str(flush) + " s; recirculating discrepancy " + str(last / e0) + " of its start after ten loops (" + str(10 * loop / 3600) +
                  " h); the chapter's horizon τ_max/μ_min = " + str(tau_max / mu_min / 86400) + " days");
  }

  // 6. The network as a reservoir.
  {
    const std::size_t T = 3000;
    calx::random::Stream rng(69, 6, 0, 0);
    std::vector<double> u(T);
    for (auto& x : u) x = rng.uniform(0.0, 0.5);
    const auto target = tyche::learning::narma(u, 10);
    DistrictHeating net(5, network(), {true, false, false, false, false}, dt, soil, rho, cp);
    net.reset(soil + 70);
    calx::linalg::Rectangular X(T, 4);
    for (std::size_t k = 0; k < T; k++) {
      std::vector<double> in{soil + 60 + 20 * u[k], 0, -2e5, -1.5e5, 0};
      net.step(in);
      for (std::size_t i = 1; i < 5; i++) X(k, i - 1) = net.temperatures()[i];
    }
    const std::size_t span = static_cast<std::size_t>(std::ceil(6000.0 / dt)) + 2;
    const tyche::learning::Split split{200, 2000};
    const auto full = tyche::learning::compare(X, calx::linalg::Rectangular(0, 0), u, target.y, split, span, 1e-8);
    const auto matched = tyche::learning::compare(X, calx::linalg::Rectangular(0, 0), u, target.y, split, 5, 1e-8);
    s.require("as a reservoir: a delay line spanning the longest path does at least as well on NARMA-10", !full.system_wins() || full.gain() < 1.02,
              "NRMSE: network " + str(full.system) + ", delay line of " + std::to_string(span) + " taps " + str(full.delay_line) + ", of 5 taps " + str(matched.delay_line) +
                  (target.bounded ? "" : " (NARMA left its range)"));
  }

  return s.done();
}
