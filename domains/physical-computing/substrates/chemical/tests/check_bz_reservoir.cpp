// Checks of the reservoir of coupled photosensitive BZ cells (bz_reservoir.hpp).
//
// - Its rest at u_ref solves the coupled kinetics (residual below 1e−12).
// - Fading memory (the echo state property): started from its rest and from a state 50% away, driven by the same
//   300 inputs, the two runs meet (their distance falls by more than 10⁶).
// - Its linear twin is its linearisation: driven by inputs within a of u_ref, the network's departure from its own
//   run at constant u_ref agrees with the twin's departure from rest; the relative error falls as a and the split
//   step h fall (a from 10⁻³ to 6.25 × 10⁻⁵, h from 0.01 to 0.005) and is below 1% at the smallest (the error is
//   the nonlinearity, of order a, plus the step's, of order h²).
// - Jaeger's bound: the short-term memory capacity over delays 1 … 30 of the reservoir and of its twin are each at
//   most the number of signals, 24 (tyche::learning::memory_capacity on i.i.d. inputs).
// - The twin has no quadratic capacity: for i.i.d. inputs symmetric about u_ref its signals are linear in past
//   inputs and uncorrelated with P₂ of any of them, so its capacity for P₂(ξ_{t−k}), k = 1 … 5, stays below 0.05 in
//   all (the estimate's bias from 24 signals and 800 test rows is about 0.03 a delay before it is clipped at zero).
// - NARMA-10 against the matched baselines (tyche::learning::compare): the three held-out errors are reported and
//   the verdict is stated, whichever way it falls; the check requires only that the comparison was made on a
//   bounded NARMA series.

#include <physical_computing/chemical/bz_reservoir.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <tyche/learning/readout.hpp>

#include <cmath>
#include <string>

using namespace physical_computing;
namespace tl = tyche::learning;

int main() {
  calx::verification::Suite s;
  const chemical::BZReservoir R;
  const std::size_t N = R.features();
  {
    std::vector<double> F(N);
    R.rate(R.rest(), 0.25, F);
    double m = 0;
    for (double v : F) m = std::max(m, std::fabs(v));
    s.check("rest: solves the coupled kinetics", m, 1e-12);
  }
  calx::random::Stream rng(20261209, 7, 0, 0);
  {
    std::vector<double> u(300);
    for (auto& x : u) x = rng.uniform(0.0, 0.5);
    std::vector<double> start = R.rest();
    for (auto& x : start) x *= 1.5;
    const auto A = R.drive(u), B = R.drive(u, start);
    double d0 = 0, d1 = 0;
    for (std::size_t j = 0; j < N; j++) d0 = std::max(d0, 0.5 * R.rest()[j]), d1 = std::max(d1, std::fabs(A(u.size() - 1, j) - B(u.size() - 1, j)));
    s.check("fading memory: two starts meet under the same drive (distance ratio)", d1 / d0, 1e-6);
  }
  {
    const std::size_t T = 200;
    std::vector<double> u(T), u0(T, 0.25);
    for (auto& x : u) x = 0.25 + 2.5e-4 * rng.uniform(-1.0, 1.0);
    auto error = [&](double h, double a) {
      std::vector<double> v(T);
      for (std::size_t t = 0; t < T; t++) v[t] = 0.25 + (a / 2.5e-4) * (u[t] - 0.25);
      const auto tw = R.linear_twin(v);
      chemical::BZReservoirOptions o;
      o.step = h;
      const chemical::BZReservoir r(o);
      const auto X = r.drive(v), X0 = r.drive(u0);
      double err = 0, size = 0;
      for (std::size_t t = 0; t < T; t++)
        for (std::size_t j = 0; j < N; j++) {
          const double lin = tw(t, j) - R.rest()[j];
          err = std::max(err, std::fabs((X(t, j) - X0(t, j)) - lin));
          size = std::max(size, std::fabs(lin));
        }
      return err / size;
    };
    const double e1 = error(0.01, 1e-3), e2 = error(0.01, 2.5e-4), e3 = error(0.005, 2.5e-4), e4 = error(0.005, 6.25e-5);
    s.require("linear twin: the network's small response converges to it", e4 < 0.01,
              "relative error " + std::to_string(e1) + " (h 0.01, a 1e-3), " + std::to_string(e2) + " (h 0.01, a 2.5e-4), " + std::to_string(e3) +
                  " (h 0.005, a 2.5e-4), " + std::to_string(e4) + " (h 0.005, a 6.25e-5)");
  }
  // Memory and quadratic capacity on i.i.d. inputs.
  {
    const std::size_t T = 2000;
    const tl::Split split{200, 1200};
    std::vector<double> u(T);
    for (auto& x : u) x = rng.uniform(0.0, 0.5);
    const auto X = chemical::standardise(R.drive(u), split.washout, split.train_end);
    const auto L = chemical::standardise(R.linear_twin(u), split.washout, split.train_end);
    const auto mx = tl::memory_capacity(X, u, split, 30, 1e-6), ml = tl::memory_capacity(L, u, split, 30, 1e-6);
    s.require("Jaeger's bound: memory capacity at most 24, reservoir and twin", mx.total <= 24 && ml.total <= 24,
              "reservoir " + std::to_string(mx.total) + ", twin " + std::to_string(ml.total));
    double qx = 0, ql = 0;
    for (std::size_t k = 1; k <= 5; k++) {
      std::vector<double> y(T, 0.0);
      for (std::size_t t = k; t < T; t++) {
        const double xi = (u[t - k] - 0.25) / 0.25;
        y[t] = 0.5 * (3 * xi * xi - 1);
      }
      const double ex = tl::readout_error(X, y, split, 1e-6), el = tl::readout_error(L, y, split, 1e-6);
      qx += std::max(0.0, 1 - ex * ex), ql += std::max(0.0, 1 - el * el);
    }
    s.require("the twin has no quadratic capacity (k = 1..5, total below 0.05)", ql < 0.05,
              "twin " + std::to_string(ql) + ", reservoir " + std::to_string(qx));
  }
  {
    const std::size_t T = 2000;
    const tl::Split split{200, 1200};
    std::vector<double> u(T);
    for (auto& x : u) x = rng.uniform(0.0, 0.5);
    const auto target = tl::narma(u, 10);
    const auto X = chemical::standardise(R.drive(u), split.washout, split.train_end);
    const auto L = chemical::standardise(R.linear_twin(u), split.washout, split.train_end);
    const auto c = tl::compare(X, L, u, target.y, split, 10, 1e-6);
    s.require("NARMA-10: compared with its linear twin and a 10-tap delay line", target.bounded && c.system > 0 && c.delay_line > 0,
              "NRMSE reservoir " + std::to_string(c.system) + ", twin " + std::to_string(c.linear_twin) + ", delay line " + std::to_string(c.delay_line) +
                  (c.system_wins() ? ": the reservoir wins, gain " : ": a baseline wins, gain ") + std::to_string(c.gain()));
  }
  return s.done();
}
