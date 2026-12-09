// The monograph's Suite EC17, Part B (ch. 80, the theorem on physical delay embedding and the edge-of-chaos
// shadowing horizon), put to the test on the analogue reservoir (chaotic_reservoir.hpp) with the baselines the
// brief's anti-readout-illusion rule asks for.
//
// The set-up follows EC17: Lorenz-63 integrated at 0.01, sampled at Δ = 0.02 and normalised; washout 300 samples,
// training 3200; a reservoir with the monograph's construction (density 0.12, input scale 0.35, leak 0.35, readout
// [x, x², 1] with ridge 1e-6), of 60 nodes (the monograph's has 160; a smaller one keeps the run within the time
// allowed), swept over the monograph's seven spectral radii as its leaky map and as the analogue network. Each
// closed-loop horizon (the first step whose error ‖ŷ − y‖/√3 exceeds 0.40, capped at 600 steps) is reported from the
// first start, as the monograph does, and averaged over 19 starts 100 samples apart. Baselines on the same starts:
// VAR(4), the monograph's; the linear twin with the same quadratic readout; and a next-generation reservoir
// (Gauthier, Bollt, Griffith and Barbosa 2021, Nature Communications 12, 5564; from memory, to be checked), the
// increments read from the 27 monomials of degree at most 2 in the two most recent inputs, no reservoir at all.
//
// Checks: the Lorenz exponent from physis's spectrum lies within 2% of 0.9056 (Sprott 2003, Chaos and Time-Series
// Analysis, table, from memory, to be checked); VAR(4) loses the trajectory within one Lyapunov time from every start
// (the monograph's claim that a linear predictor collapses); the conditional exponent is negative at every radius of
// the monograph's sweep, so the loss of skill it finds above ρ = 1 is not a loss of generalised synchronisation
// (its theorem says it is). The horizons are reported.
#include <physical_computing/analogue/chaotic_reservoir.hpp>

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

// A multi-output linear readout: one tyche ridge fit per output column.
struct Readout3 {
  std::vector<learn::Readout> r;
  std::vector<double> apply(const std::vector<double>& features) const {
    std::vector<double> out(r.size());
    for (std::size_t k = 0; k < r.size(); k++) {
      double v = r[k].intercept;
      for (std::size_t j = 0; j < features.size(); j++) v += r[k].weights[j] * features[j];
      out[k] = v;
    }
    return out;
  }
};
Readout3 fit3(const Rectangular& F, const std::vector<std::vector<double>>& targets, std::size_t from, std::size_t to, double ridge) {
  Readout3 out;
  for (const auto& y : targets) out.r.push_back(learn::fit_readout(F, y, from, to, ridge));
  return out;
}
std::vector<double> quadratic_of(const std::vector<double>& x) {
  std::vector<double> f(2 * x.size());
  for (std::size_t i = 0; i < x.size(); i++) f[i] = x[i], f[x.size() + i] = x[i] * x[i];
  return f;
}
// The next-generation reservoir's features of the two most recent inputs: the six linear terms and their 21 products.
std::vector<double> nvar_of(const std::vector<double>& now, const std::vector<double>& before) {
  std::vector<double> lin{now[0], now[1], now[2], before[0], before[1], before[2]}, f = lin;
  for (std::size_t i = 0; i < 6; i++)
    for (std::size_t j = i; j < 6; j++) f.push_back(lin[i] * lin[j]);
  return f;
}
// The first step at which the closed-loop error ‖ŷ − y‖/√3 exceeds 0.40, or the cap.
std::size_t horizon_of(const std::vector<std::vector<double>>& pred, const std::vector<std::vector<double>>& truth) {
  for (std::size_t k = 0; k < pred.size(); k++)
    if (rms_distance(pred[k], truth[k]) / std::sqrt(3.0) > 0.40) return k;
  return pred.size();
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ---- Lorenz-63, normalised and sampled ------------------------------------------------------------------------------
  physis::dynamics::Lorenz lorenz;
  physis::dynamics::State z{1, 1, 1};
  physis::dynamics::integrate(lorenz, 0.0, 50.0, z, 0.01);
  const std::size_t samples = 6000;
  std::vector<std::vector<double>> U(samples, std::vector<double>(3));
  for (std::size_t k = 0; k < samples; k++) {
    physis::dynamics::rk4_step(lorenz, 0, z, 0.01);
    physis::dynamics::rk4_step(lorenz, 0, z, 0.01);
    U[k] = z;
  }
  for (std::size_t c = 0; c < 3; c++) {
    double m = 0, v = 0;
    for (const auto& r : U) m += r[c] / samples;
    for (const auto& r : U) v += (r[c] - m) * (r[c] - m) / samples;
    for (auto& r : U) r[c] = (r[c] - m) / std::sqrt(v);
  }
  std::vector<double> flat(3 * samples);
  for (std::size_t k = 0; k < samples; k++)
    for (std::size_t c = 0; c < 3; c++) flat[3 * k + c] = U[k][c];
  physis::dynamics::LyapunovOptions lo;
  lo.count = 1, lo.step = 0.01, lo.transient = 10, lo.time = 300;
  const double lambda1 = physis::dynamics::lyapunov_spectrum(lorenz, [&](double, const physis::dynamics::State& x, const physis::dynamics::State& v) { return lorenz.jacobian_vector(x, v); },
                                                              physis::dynamics::State{1, 1, 1}, lo).exponents[0];
  const double t_lyap = 1 / lambda1, dt_s = 0.02;
  const std::size_t wash = 300, train = 3200, first_start = wash + train, starts = 19, gap = 100, cap = 600;
  std::vector<std::vector<double>> targets(3, std::vector<double>(samples, 0.0)), increments(3, std::vector<double>(samples, 0.0));
  for (std::size_t k = 0; k + 1 < samples; k++)
    for (std::size_t c = 0; c < 3; c++) targets[c][k] = U[k + 1][c], increments[c][k] = U[k + 1][c] - U[k][c];
  auto truth_from = [&](std::size_t t0) {
    return std::vector<std::vector<double>>(U.begin() + static_cast<std::ptrdiff_t>(t0 + 1), U.begin() + static_cast<std::ptrdiff_t>(t0 + 1 + cap));
  };
  struct Horizons {
    double mean = 0, low = 1e300, high = 0, first = 0;
  };
  auto summarise = [&](const std::vector<std::size_t>& steps) {
    Horizons h;
    for (std::size_t k = 0; k < steps.size(); k++) {
      const double v = steps[k] * dt_s / t_lyap;
      h.mean += v / steps.size(), h.low = std::min(h.low, v), h.high = std::max(h.high, v);
      if (k == 0) h.first = v;
    }
    return h;
  };

  // VAR(4): the next value from four lags, linear.
  Horizons var4;
  {
    Rectangular X(samples, 12);
    for (std::size_t k = 3; k < samples; k++)
      for (std::size_t l = 0; l < 4; l++)
        for (std::size_t c = 0; c < 3; c++) X(k, 3 * l + c) = U[k - l][c];
    const auto R = fit3(X, targets, wash, wash + train, 1e-4);
    std::vector<std::size_t> h;
    for (std::size_t st = 0; st < starts; st++) {
      const std::size_t t0 = first_start + st * gap;
      std::vector<std::vector<double>> buf{U[t0], U[t0 - 1], U[t0 - 2], U[t0 - 3]}, pred;
      for (std::size_t k = 0; k < cap; k++) {
        std::vector<double> f;
        for (const auto& b : buf) f.insert(f.end(), b.begin(), b.end());
        auto next = R.apply(f);
        for (double& v : next) v = std::clamp(v, -10.0, 10.0);
        pred.push_back(next);
        buf.insert(buf.begin(), next), buf.pop_back();
      }
      h.push_back(horizon_of(pred, truth_from(t0)));
    }
    var4 = summarise(h);
  }
  // The next-generation reservoir: increments from the quadratic monomials of two delays.
  Horizons ngrc;
  {
    Rectangular X(samples, 27);
    for (std::size_t k = 1; k < samples; k++) {
      const auto f = nvar_of(U[k], U[k - 1]);
      for (std::size_t j = 0; j < f.size(); j++) X(k, j) = f[j];
    }
    const auto R = fit3(X, increments, wash, wash + train, 1e-6);
    std::vector<std::size_t> h;
    for (std::size_t st = 0; st < starts; st++) {
      const std::size_t t0 = first_start + st * gap;
      std::vector<double> now = U[t0], before = U[t0 - 1];
      std::vector<std::vector<double>> pred;
      for (std::size_t k = 0; k < cap; k++) {
        const auto d = R.apply(nvar_of(now, before));
        std::vector<double> next(3);
        for (std::size_t c = 0; c < 3; c++) next[c] = std::clamp(now[c] + d[c], -10.0, 10.0);
        pred.push_back(next);
        before = now, now = next;
      }
      h.push_back(horizon_of(pred, truth_from(t0)));
    }
    ngrc = summarise(h);
  }
  // A reservoir with the quadratic readout, closed loop from each start.
  auto reservoir_run = [&](ReservoirOptions o, double& lambda_cond) {
    ChaoticReservoir r(o);
    const auto X = r.drive(flat);
    Rectangular F(samples, 2 * o.nodes);
    for (std::size_t k = 0; k < samples; k++)
      for (std::size_t i = 0; i < o.nodes; i++) F(k, i) = X(k, i), F(k, o.nodes + i) = X(k, i) * X(k, i);
    const auto R = fit3(F, targets, wash, wash + train, 1e-6);
    std::vector<std::size_t> h;
    for (std::size_t st = 0; st < starts; st++) {
      const std::size_t t0 = first_start + st * gap;
      std::vector<double> x(o.nodes);
      for (std::size_t i = 0; i < o.nodes; i++) x[i] = X(t0, i);
      r.set_state(x);
      std::vector<std::vector<double>> pred;
      for (std::size_t k = 0; k < cap; k++) {
        auto next = R.apply(quadratic_of(r.state()));
        for (double& v : next) v = std::clamp(v, -10.0, 10.0);
        pred.push_back(next);
        r.step(next);
      }
      h.push_back(horizon_of(pred, truth_from(t0)));
    }
    ChaoticReservoir c(o);
    lambda_cond = c.conditional_lyapunov(std::span<const double>(flat).subspan(0, 3 * (wash + train)), wash);
    return summarise(h);
  };

  s.check("the Lorenz exponent from physis's spectrum against 0.9056 (relative)", calx::verification::relative(lambda1, 0.9056), 0.02);
  s.check("VAR(4) loses the trajectory within one Lyapunov time from every start (longest horizon − 1, in T_λ)", std::max(0.0, var4.high - 1), 0);
  std::printf("note  Lorenz-63: λ₁ = %.4f, T_λ = %.4f; VAR(4) horizon %.3f T_λ (from the first start; mean %.3f over %zu starts, range %.3f–%.3f); next-generation reservoir %.3f (mean %.3f, range %.3f–%.3f)\n",
              lambda1, t_lyap, var4.first, var4.mean, starts, var4.low, var4.high, ngrc.first, ngrc.mean, ngrc.low, ngrc.high);
  const std::vector<double> rhos{0.35, 0.65, 0.85, 0.96, 1.05, 1.25, 1.55};
  double best_map = 0, best_rho = 0, mean_at_085 = 0, twin_mean = 0, worst_lc = -1e300;
  for (int scheme = 0; scheme < 2; scheme++)
    for (double rho : rhos) {
      ReservoirOptions o;
      o.inputs = 3, o.nodes = 60, o.spectral_radius = rho, o.seed = 20261207;
      o.scheme = scheme == 0 ? ReservoirScheme::euler_map : ReservoirScheme::runge_kutta;
      double lc = 0;
      const auto h = reservoir_run(o, lc);
      worst_lc = std::max(worst_lc, lc);
      if (scheme == 0 && h.mean > best_map) best_map = h.mean, best_rho = rho;
      if (scheme == 0 && rho == 0.85) mean_at_085 = h.mean;
      std::printf("note  %s ρ = %.2f: conditional exponent %+.3f; horizon %.3f T_λ from the first start, mean %.3f (range %.3f–%.3f)\n",
                  scheme == 0 ? "leaky map " : "analogue  ", rho, lc, h.first, h.mean, h.low, h.high);
    }
  {
    ReservoirOptions o;
    o.inputs = 3, o.nodes = 60, o.spectral_radius = 0.85, o.seed = 20261207, o.scheme = ReservoirScheme::euler_map, o.linear = true;
    double lc = 0;
    const auto h = reservoir_run(o, lc);
    twin_mean = h.mean;
    std::printf("note  linear twin (ρ = 0.85, map) with the quadratic readout: horizon mean %.3f T_λ (range %.3f–%.3f)\n", h.mean, h.low, h.high);
  }
  s.check("the conditional exponent is negative at every radius of the monograph's sweep (largest)", std::max(0.0, worst_lc), 0);
  std::printf("note  EC17 B: best leaky map at ρ = %.2f, mean horizon %.3f T_λ (%.1f× VAR(4)); at ρ = 0.85 %.3f; next-generation reservoir %.3f; linear twin %.3f\n",
              best_rho, best_map, best_map / std::max(var4.mean, 1e-9), mean_at_085, ngrc.mean, twin_mean);

  return s.done();
}
