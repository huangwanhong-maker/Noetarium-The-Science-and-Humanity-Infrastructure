// Checks of the geography compiler (geography_compiler.hpp).
//
// The dual-frequency router:
// 1. On a flat floor the tank is mirror-symmetric about its midline, so both contrasts are exactly 0 dB (10⁻⁹ dB).
// 2. The gradient of J with respect to the design variables (adjoint, chain rule through a = g H and the tanh)
//    agrees with centred finite differences of J at six cells of a random design (relative 10⁻⁶).
// 3. Forty steps of compilation from the flat floor route f₁ to A and f₂ to B, each contrast above 3 dB (the
//    manuscript reports +9.97 and +12.54 dB; the numbers here are printed).
// 4. The compiled floor is reciprocal: the response at B to an impulse at A equals that at A to one at B, at every
//    step (10⁻¹² relative): a linear floor sorts frequencies but cannot isolate directions.
// The channel over a sill (PG1's floor):
// 5. Linear medium: y(1,1) + y(0,0) = y(1,0) + y(0,1) exactly for every probe and time (10⁻¹²).
// 6. Linear medium: the least-squares affine readout of the four responses has mean squared error 1 on the signed
//    XOR targets, the bound the parity identity sets (10⁻⁶; ridge 10⁻¹⁴ on features scaled to unit size).
// 7. With the Borda–Carnot loss the scheme's energy obeys Q_n − Q_{n−1} = −(h/4) Σ (r + k)(q_+ + q_−)²/(g H_f)
//    exactly, step by step (10⁻¹² relative), the loss coefficient k taken from the flux before the step.
// 8. The loss is quadratic in the flow, so the superposition defect is proportional to the drive while it is small:
//    doubling the amplitude doubles it (ratio in [1.95, 2.05]) on the step sill.
// The defect at large amplitude and the held-out XOR accuracy under probe noise are printed: a finding, not a check.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <tyche/learning/readout.hpp>

#include <physical_computing/fluids/geography_compiler.hpp>

using calx::verification::Suite;
using physical_computing::fluids::DualFrequencyRouter;
using physical_computing::fluids::SillChannel;
using physical_computing::fluids::SillChannelOptions;
using Vector = std::vector<double>;

namespace {

// Held-out XOR accuracy of a ridge readout over 50 noisy trials per class (25 train, 25 test), probe noise sigma.
double noisy_xor(const SillChannel& c, double A, double sigma) {
  const std::vector<Vector> y = {c.respond(0, 0, A), c.respond(1, 0, A), c.respond(0, 1, A), c.respond(1, 1, A)};
  const double t[4] = {-1, 1, 1, -1};
  calx::random::Stream rng(5, 2, 0, 0);
  const std::size_t F = y[0].size(), N = 200;
  calx::linalg::Rectangular X(N, F);
  Vector target(N);
  for (std::size_t r = 0; r < N; r++) {
    const std::size_t k = r % 4;
    target[r] = t[k];
    for (std::size_t f = 0; f < F; f++) X(r, f) = y[k][f] + sigma * rng.normal();
  }
  const auto p = tyche::learning::apply_readout(tyche::learning::fit_readout(X, target, 0, 100, 1e-12), X);
  double ok = 0;
  for (std::size_t r = 100; r < N; r++) ok += (p[r] > 0) == (target[r] > 0);
  return ok / 100;
}

}  // namespace

int main() {
  Suite s;
  DualFrequencyRouter router({});

  // 1. Mirror symmetry.
  {
    const auto ev = router.evaluate(Vector(router.variables(), 0.0), false);
    s.check("router: a flat floor gives 0 dB in both contrasts, by mirror symmetry", std::max(std::abs(ev.contrast1_db), std::abs(ev.contrast2_db)), 1e-9);
  }

  // 2. Gradient against finite differences.
  {
    calx::random::Stream rng(31, 1, 0, 0);
    Vector z(router.variables());
    for (double& v : z) v = 0.5 * rng.normal();
    const auto ev = router.evaluate(z, true);
    double worst = 0;
    for (std::size_t k : {5ul, 77ul, 160ul, 301ul, 444ul, 610ul}) {
      Vector zp = z, zm = z;
      zp[k] += 1e-5, zm[k] -= 1e-5;
      const double fd = (router.evaluate(zp, false).J - router.evaluate(zm, false).J) / 2e-5;
      worst = std::max(worst, std::abs(ev.gradient[k] - fd) / std::abs(fd));
    }
    s.check("router: ∂J/∂z by the adjoint against centred differences (six cells)", worst, 1e-6);
  }

  // 3 and 4. Compilation and reciprocity.
  {
    Vector z(router.variables(), 0.0);
    router.compile(z, 40, 0.25);
    const auto ev = router.evaluate(z, false);
    std::printf("note  compiled floor: f₁ = %.1f Hz to A %+.2f dB, f₂ = %.1f Hz to B %+.2f dB (manuscript: +9.97 and +12.54 dB)\n", router.options().f1,
                ev.contrast1_db, router.options().f2, ev.contrast2_db);
    s.require("router: forty steps of compilation route f₁ to A and f₂ to B, each by more than 3 dB", ev.contrast1_db > 3 && ev.contrast2_db > 3);
    const auto& o = router.options();
    const std::size_t A = o.port_a_j * o.n + o.port_i, B = o.port_b_j * o.n + o.port_i;
    const auto ab = router.impulse_response(z, A, B), ba = router.impulse_response(z, B, A);
    double err = 0, peak = 0;
    for (std::size_t n = 0; n < ab.size(); n++) err = std::max(err, std::abs(ab[n] - ba[n])), peak = std::max(peak, std::abs(ab[n]));
    s.check("router: the compiled floor is reciprocal, G(B ← A) = G(A ← B)", err / peak, 1e-12);
  }

  // 5 and 6. The no-go.
  {
    SillChannelOptions o;
    o.borda_carnot = false;
    const SillChannel lin(o);
    const double A = 8;
    const std::vector<Vector> y = {lin.respond(0, 0, A), lin.respond(1, 0, A), lin.respond(0, 1, A), lin.respond(1, 1, A)};
    double err = 0, peak = 0;
    for (std::size_t k = 0; k < y[3].size(); k++) err = std::max(err, std::abs(y[3][k] + y[0][k] - y[1][k] - y[2][k])), peak = std::max(peak, std::abs(y[3][k]));
    s.check("linear channel: y(1,1) + y(0,0) = y(1,0) + y(0,1) for every probe and time", err / peak, 1e-12);
    calx::linalg::Rectangular X(4, y[0].size());
    for (std::size_t r = 0; r < 4; r++)
      for (std::size_t f = 0; f < y[0].size(); f++) X(r, f) = y[r][f] / peak;
    const Vector target{-1, 1, 1, -1};
    const auto p = tyche::learning::apply_readout(tyche::learning::fit_readout(X, target, 0, 4, 1e-14), X);
    double mse = 0;
    for (std::size_t r = 0; r < 4; r++) mse += (p[r] - target[r]) * (p[r] - target[r]) / 4;
    s.check("linear channel: the best affine readout's XOR mean squared error is 1, the parity bound", mse - 1, 1e-6);
  }

  // 7. The energy identity with the expansion loss.
  {
    SillChannelOptions o;
    o.step_sill = true;
    const SillChannel c(o);
    auto st = c.rest();
    for (std::size_t n = 0; n < 60; n++) c.step(st, c.force(n * c.step_size(), 1, 1, 16));
    double worst = 0;
    const Vector zero(c.depth().size() - 1, 0.0);
    auto before = st;
    c.step(st, zero);  // so that both half-step fluxes are free of forcing
    for (std::size_t n = 0; n < 300; n++) {
      const auto prev = before;
      before = st;
      const double q0 = c.invariant(prev, before);
      const Vector qm = st.q;
      const Vector rate = c.step(st, zero);
      double loss = 0;
      for (std::size_t f = 0; f < rate.size(); f++)
        loss += rate[f] * std::pow(st.q[f] + qm[f], 2) / (physical_computing::fluids::standard_gravity * 0.5 * (c.depth()[f] + c.depth()[f + 1]));
      loss *= c.step_size() / 4 * c.cell_size();
      worst = std::max(worst, std::abs(c.invariant(before, st) - q0 + loss) / q0);
    }
    s.check("expansion loss: Q_n − Q_{n−1} = −(h/4) Σ (r + k)(q_+ + q_−)²/(g H_f), step by step", worst, 1e-12);
  }

  // 8. The defect grows in proportion to the drive.
  {
    SillChannelOptions o;
    o.step_sill = true;
    const SillChannel c(o);
    const double d1 = c.superposition_defect(0.5), d2 = c.superposition_defect(1.0);
    s.check("expansion loss: doubling the drive doubles the superposition defect (small amplitude)", std::abs(d2 / d1 - 2), 0.05);
    for (bool step : {false, true}) {
      o.step_sill = step;
      const SillChannel ch(o);
      const auto y = ch.respond(1, 1, 2);
      double m = 0;
      for (double v : y) m = std::max(m, std::abs(v));
      std::printf("note  %s sill, drive 2 m/s²: max height at the probes %.4f m (crest depth 0.030 m), defect %.2e, held-out XOR accuracy %.2f with probe noise 0.1 mm\n",
                  step ? "step" : "smooth", m, ch.superposition_defect(2), noisy_xor(ch, 2, 1e-4));
    }
  }
  return s.done();
}
