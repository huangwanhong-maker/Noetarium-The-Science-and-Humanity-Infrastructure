// Checks of the oscillator–library latch on two time scales (coevolution.hpp).
//
// - The Brusselator's Hopf point is b = 1 + a²: physis's continuation in b finds it there (to 1e−6).
// - On the frozen limit cycle at b = b(1) the cycle averages obey ⟨x⟩ = a and ⟨x²y⟩ = ab (identities of every periodic
//   orbit), to 1e−6 relative (the trapezoid rule over whole periods of a periodic signal).
// - The averaged slow drift is negative just above s = 0 and positive just below s = 1, with one zero s* between
//   (from frozen cycle averages on a grid of s): the library is bistable.
// - Averaging: started at s = 0.9 on the frozen cycle, the full slow–fast system follows the averaged equation; the
//   largest difference in s over the run halves (within 30%) as ε halves from 0.02 to 0.01, and is below 0.02 at
//   ε = 0.01 (the averaging theorem's O(ε)).
// - The latch: from s = 0.05 at rest, an input of +1 on b for 600 writes 1 (s > 0.95 and the oscillator running,
//   var x > 0.1, 600 after the input ends); from s = 0.95 running, an input of −1 for 600 writes 0 (s < 0.05 and
//   var x < 10⁻⁶, 600 after).

#include <physical_computing/chemical/coevolution.hpp>

#include <physis/dynamics/continuation.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <string>

using namespace physical_computing;
using physis::dynamics::State;

int main() {
  calx::verification::Suite s;
  const chemical::Coevolution C;
  {
    auto f = [&](const State& x, double b, State& out) {
      out[0] = C.a - (b + 1) * x[0] + x[0] * x[0] * x[1];
      out[1] = b * x[0] - x[0] * x[0] * x[1];
    };
    physis::dynamics::ContinuationOptions o;
    o.step = 0.005, o.max_step = 0.02, o.mu_max = 3.0, o.max_points = 4000;
    const auto B = physis::dynamics::continue_equilibria(f, {C.a, 1.0 / C.a}, 1.0, o);
    double found = -1;
    for (const auto& p : B.bifurcations)
      if (p.kind == physis::dynamics::Bifurcation::Kind::hopf) found = p.mu;
    s.check("Brusselator: Hopf point at b = 1 + a² (continuation)", found - C.hopf_b(), 1e-6);
  }
  {
    const auto c = C.frozen(C.b_of(1));
    s.check("cycle: ⟨x⟩ = a and ⟨x²y⟩ = ab (relative)",
            std::max(std::fabs(c.mean_x / C.a - 1), std::fabs(c.mean_x2y / (C.a * C.b_of(1)) - 1)), 1e-6);
  }
  {
    int changes = 0;
    double prev = C.averaged_drift(0.01, C.frozen(C.b_of(0.01)).mean_x2), first = prev, star = -1, last = prev;
    for (int k = 2; k <= 99; k++) {
      const double sk = 0.01 * k, d = C.averaged_drift(sk, C.frozen(C.b_of(sk)).mean_x2);
      if ((d > 0) != (prev > 0)) changes++, star = sk;
      prev = last = d;
    }
    s.require("library: drift negative near 0, positive near 1, one zero between", first < 0 && last > 0 && changes == 1,
              "s* ≈ " + std::to_string(star));
  }
  {
    auto difference = [&](double eps) {
      chemical::Coevolution c = C;
      c.epsilon = eps;
      // The averaged equation from a table of frozen averages on s ∈ [0.7, 1].
      const int n = 61;
      std::vector<double> table(n);
      for (int k = 0; k < n; k++) table[k] = c.frozen(c.b_of(0.7 + 0.3 * k / (n - 1))).mean_x2;
      auto mean_x2 = [&](double sv) {
        const double p = std::clamp((sv - 0.7) / 0.3 * (n - 1), 0.0, n - 1.0 - 1e-12);
        const int i = static_cast<int>(p);
        return table[i] + (p - i) * (table[i + 1] - table[i]);
      };
      const auto start = c.frozen(c.b_of(0.9));
      State z{start.x, start.y, 0.9};
      State avg{0.9};
      const auto g = [&](double, const State& w, State& dw) { dw[0] = c.averaged_drift(w[0], mean_x2(w[0])); };
      double worst = 0, t_prev = 0;
      c.run(z, 3.0 / (eps * c.alpha * 0.1), {}, [&](double t, const State& w) {
        physis::dynamics::rk4_step(g, t_prev, avg, t - t_prev);
        t_prev = t;
        worst = std::max(worst, std::fabs(w[2] - avg[0]));
      });
      return worst;
    };
    const double d2 = difference(0.02), d1 = difference(0.01);
    s.require("averaging: the slow variable follows the averaged law at O(ε)", std::fabs(d1 / d2 - 0.5) < 0.15 && d1 < 0.02,
              "largest difference " + std::to_string(d2) + " at ε = 0.02, " + std::to_string(d1) + " at ε = 0.01");
  }
  {
    auto latch = [&](double s0, double input, bool running, double& s_end, double& var) {
      const auto start = running ? C.frozen(C.b_of(s0)) : C.frozen(C.b0 - 1);
      State z{running ? start.x : C.a, running ? start.y : C.b_of(s0) / C.a, s0};
      C.run(z, 600, [&](double) { return input; });
      C.run(z, 600, {});
      double m = 0, m2 = 0;
      int k = 0;
      C.run(z, 100, {}, [&](double, const State& w) { m += w[0], m2 += w[0] * w[0], k++; });
      s_end = z[2], var = m2 / k - (m / k) * (m / k);
    };
    double s1, v1, s0, v0;
    latch(0.05, +1.0, false, s1, v1);
    latch(0.95, -1.0, true, s0, v0);
    s.require("latch: +1 writes 1 and −1 writes 0, each held after the input ends", s1 > 0.95 && v1 > 0.1 && s0 < 0.05 && v0 < 1e-6,
              "written 1: s " + std::to_string(s1) + ", var x " + std::to_string(v1) + "; written 0: s " + std::to_string(s0) + ", var x " +
                  std::to_string(v0));
  }
  return s.done();
}
