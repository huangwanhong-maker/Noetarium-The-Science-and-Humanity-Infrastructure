// Checks of the analogue recurrent-network reservoir (chaotic_reservoir.hpp).
//
// - W is scaled to the declared spectral radius (relative 1e-10);
// - the cube [−1, 1]^N is invariant under inputs far beyond the saturation (every |x_i| ≤ 1);
// - the Runge–Kutta integration of the linear twin converges to its exact zero-order-hold solution
//   x_{k+1} = e^{AΔ} x_k + A⁻¹(e^{AΔ} − I) B u_k (A = (W − I)/τ, B = W_in/τ) at fourth order: the error falls by a
//   factor between 12 and 20 when the substeps double;
// - with no input, the exponent is the largest real part of (W − I)/τ, the decay of the fixed point at 0 (relative
//   1e-3);
// - driven by Lorenz-63, where the conditional exponent is negative two copies from different states converge at
//   that rate (relative 0.1), and where it is positive they do not (their distance stays above 1e-3);
// - NARMA-10 and the memory capacity through tyche's compare() against the linear twin and a delay line of 10 taps
//   (reported), the capacity at most N (Jaeger 2002).
// Suite EC17, Part B (the Lorenz forecasts across the spectral radius) is in check_reservoir_lorenz.cpp.
#include <physical_computing/analogue/chaotic_reservoir.hpp>

#include <calx/linalg/expm.hpp>
#include <calx/verification/check.hpp>
#include <physis/dynamics/flows.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace physical_computing;
using namespace physical_computing::analogue;
using calx::linalg::Rectangular;
namespace learn = tyche::learning;

namespace {

double rms_distance(const std::vector<double>& a, const std::vector<double>& b) {
  double s = 0;
  for (std::size_t i = 0; i < a.size(); i++) s += (a[i] - b[i]) * (a[i] - b[i]);
  return std::sqrt(s);
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ---- the machine ----------------------------------------------------------------------------------------------------
  {
    ReservoirOptions o;
    o.nodes = 60, o.spectral_radius = 0.9, o.seed = 3;
    ChaoticReservoir r(o);
    s.check("W is scaled to the declared spectral radius (relative)", calx::verification::relative(calx::linalg::spectral_radius(r.coupling()), 0.9), 1e-10);
    calx::random::Stream rng(5, 1, 0, 0);
    std::vector<double> u(2000);
    for (double& x : u) x = rng.uniform(-50, 50);
    const auto X = r.drive(u);
    double worst = 0;
    for (double x : X.a) worst = std::max(worst, std::fabs(x));
    s.check("the cube [−1, 1]^N is invariant (largest |x_i| − 1, inputs of ±50)", std::max(0.0, worst - 1), 0);

    // The linear twin against its exact zero-order-hold solution, at two substep counts.
    ReservoirOptions lo = o;
    lo.linear = true;
    const std::size_t n = o.nodes;
    const ChaoticReservoir reference(lo);
    const double tau = reference.time_constant(), dt = o.sample_interval;
    const auto W = reference.coupling();
    const auto Win = reference.input_weights();
    calx::linalg::Matrix A(n);
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t j = 0; j < n; j++) A(i, j) = (W(i, j) - (i == j ? 1 : 0)) / tau;
    const auto E = calx::linalg::expm(dt * A);
    const auto F = calx::linalg::solve(A, E - calx::linalg::Matrix::identity(n));  // A⁻¹(e^{AΔ} − I)
    std::vector<double> uu(200);
    for (double& x : uu) x = rng.uniform(-1, 1);
    std::vector<double> exact(n, 0.0);
    for (double v : uu) {
      std::vector<double> next(n, 0.0);
      for (std::size_t i = 0; i < n; i++) {
        double b = 0;
        for (std::size_t j = 0; j < n; j++) next[i] += E(i, j) * exact[j], b += F(i, j) * Win(j, 0) / tau;
        next[i] += b * v;
      }
      exact = next;
    }
    std::vector<double> err;
    for (std::size_t sub : {2u, 4u}) {
      lo.substeps = sub;
      ChaoticReservoir twin(lo);
      twin.drive(uu);
      err.push_back(rms_distance(twin.state(), exact) / std::sqrt(static_cast<double>(n)));
    }
    s.check("Runge–Kutta converges to the exact solution at fourth order (error ratio as substeps double − 16)", err[0] / err[1] - 16, 4);
    std::printf("note  linear twin against its exact solution: rms error %.2e at 2 substeps, %.2e at 4\n", err[0], err[1]);

    // No input: the decay rate of the fixed point at 0.
    ChaoticReservoir quiet(o);
    double re = -1e300;
    for (const auto& l : calx::linalg::eigenvalues(quiet.coupling())) re = std::max(re, l.real());
    s.check("with no input the exponent is (max Re λ(W) − 1)/τ (relative)", calx::verification::relative(quiet.autonomous_lyapunov(4000, 2000), (re - 1) / quiet.time_constant()), 1e-3);
  }

  // ---- Lorenz-63, normalised and sampled at Δ = 0.02 -----------------------------------------------------------
  physis::dynamics::Lorenz lorenz;
  physis::dynamics::State z{1, 1, 1};
  physis::dynamics::integrate(lorenz, 0.0, 50.0, z, 0.01);
  const std::size_t samples = 1500;
  std::vector<double> flat(3 * samples);
  for (std::size_t k = 0; k < samples; k++) {
    physis::dynamics::rk4_step(lorenz, 0, z, 0.01);
    physis::dynamics::rk4_step(lorenz, 0, z, 0.01);
    for (std::size_t c = 0; c < 3; c++) flat[3 * k + c] = z[c] / 8;  // divided by 8, a declared scale
  }
  const double dt_s = 0.02;

  // ---- echo states: synchronisation and its rate --------------------------------------------------------------------
  {
    for (double rho : {0.35, 3.0}) {
      ReservoirOptions o;
      o.inputs = 3, o.nodes = 100, o.spectral_radius = rho, o.seed = 20261207;
      ChaoticReservoir a(o), b(o), c(o);
      calx::random::Stream rng(9, 2, 0, 0);
      std::vector<double> xb(o.nodes);
      for (double& v : xb) v = rng.uniform(-0.5, 0.5);
      b.set_state(xb);
      const std::size_t T = 100, t1 = 40;
      double d1 = 0, d2 = 0;
      for (std::size_t k = 0; k < T; k++) {
        const std::span<const double> u(flat.data() + 3 * k, 3);
        a.step(u), b.step(u);
        if (k + 1 == t1) d1 = rms_distance(a.state(), b.state());
      }
      d2 = rms_distance(a.state(), b.state());
      const double lc = c.conditional_lyapunov(std::span<const double>(flat).subspan(0, 3 * T), t1);
      if (lc < 0) {
        const double rate = std::log(d2 / d1) / ((T - t1) * dt_s);
        s.check("ρ = 0.35: copies driven alike converge at the conditional exponent (relative)", calx::verification::relative(rate, lc), 0.1);
      } else {
        s.require("ρ = 3: the conditional exponent is positive and copies driven alike stay apart", d2 > 1e-3,
                  "exponent " + std::to_string(lc) + ", distance " + std::to_string(d2));
      }
    }
  }

  // ---- NARMA-10 and memory capacity -----------------------------------------------------------------------------
  {
    calx::random::Stream rng(21, 3, 0, 0);
    const std::size_t L = 4000;
    std::vector<double> u(L);
    for (double& x : u) x = rng.uniform(0, 0.5);
    const auto target = learn::narma(u, 10);
    const learn::Split split{200, 3000};
    std::vector<double> centred(L);
    for (std::size_t k = 0; k < L; k++) centred[k] = u[k] - 0.25;
    // tanh is odd: at a symmetric operating point (no bias, centred input) it offers no products of even order,
    // and NARMA-10 needs u_t u_{t−9}; a bias moves the operating point and adds them.
    for (double bias : {0.0, 0.5})
      for (double rho : {0.5, 0.9}) {
        ReservoirOptions o;
        o.nodes = 50, o.spectral_radius = rho, o.input_scale = 1.0, o.bias_scale = bias, o.seed = 33;
        ChaoticReservoir sys(o);
        o.linear = true;
        ChaoticReservoir twin(o);
        const auto Xs = sys.drive(centred), Xt = twin.drive(centred);
        const auto cmp = learn::compare(Xs, Xt, centred, target.y, split, 10, 1e-8);
        std::printf("note  ρ = %.1f, bias scale %.1f: NARMA-10 NRMSE system %.3f, linear twin %.3f, delay line %.3f (system wins: %s, gain %.2f)", rho, bias, cmp.system,
                    cmp.linear_twin, cmp.delay_line, cmp.system_wins() ? "yes" : "no", cmp.gain());
        if (bias == 0) {
          const auto mc_s = learn::memory_capacity(Xs, centred, split, 40);
          const auto mc_t = learn::memory_capacity(Xt, centred, split, 40);
          std::printf("; memory capacity %.1f (twin %.1f) of N = 50\n", mc_s.total, mc_t.total);
          s.require("memory capacity at most N (Jaeger 2002), system and twin", mc_s.total <= 50 && mc_t.total <= 50);
        } else {
          std::printf("\n");
        }
      }
  }

  return s.done();
}
