// Checks of physical_computing::spintronics::StochasticJunction and TelegraphJunction (stochastic_junction.hpp).
//
// The macrospin at Δ = 1.5 with α = 0.05 (a larger damping than the default's, so that a Néel time takes fewer
// steps), thresholds ±0.5, over 16000 Néel times in 20 batches:
// - biased by a field h = 0.3: the time average of m_z against Boltzmann's ⟨x⟩ by quadrature (physis), the mean of
//   the thresholded state against (τ₊ − τ₋)/(τ₊ + τ₋), and the mean dwell in s = +1 against the exact mean
//   first-passage time from +0.5 to −0.5, each within 4 standard errors (batch means; for the dwell, its sample
//   deviation over √n);
// - biased by a current I = 0.3 I_c0 and no field: the time average of m_z against the same ⟨x⟩ (the torque acts
//   as the field h = I/I_c0), within 4 standard errors.
// - The law of the dwell under a bias: c = d ln τ₊/dh at h = 0 tends to 2Δ (the barrier Δ(1 + h)², an exponent of
//   two), within 1/Δ at Δ = 20 and Δ = 40.
// The telegraph reduction at Δ = 4, driven by h₁ cos Ωt with c h₁ = 0.1 and Ω = 2r over 4·10⁵ periods (thinning):
// - the cosine and sine parts of the output's Fourier component at Ω against the linear response A cos φ and
//   A sin φ, A = 2rc h₁/√(4r² + Ω²), within 4 batch standard errors plus the neglected third order, (c h₁)² A.
// Printed: the sigmoid ⟨s⟩(h) against tanh(2Δh); the signal-to-noise ratio (π/2) r c² h₁² against Δ at a field
// fixed in tesla and its peak.

#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

#include "calx/verification/check.hpp"
#include "physical_computing/spintronics/stochastic_junction.hpp"

using namespace physical_computing;
using spintronics::StochasticJunction;
using spintronics::TelegraphJunction;
using spintronics::TelegraphRecord;

namespace {
struct Batches {
  double mean = 0, se = 0;
};
Batches batch(const std::vector<double>& v) {
  Batches b;
  for (double x : v) b.mean += x;
  b.mean /= v.size();
  double var = 0;
  for (double x : v) var += (x - b.mean) * (x - b.mean);
  b.se = std::sqrt(var / (v.size() - 1) / v.size());
  return b;
}
}  // namespace

int main() {
  calx::verification::Suite s;
  const int B = 20;
  auto cell = spintronics::low_barrier_junction(1.5);
  cell.damping = 0.05;
  // Field bias.
  {
    StochasticJunction j(cell);
    j.reset(11);
    const auto& p = j.parameters();
    const double h = 0.3, len = 800 * p.neel_time();
    j.evolve(0, h * p.anisotropy_field, 20 * p.neel_time());  // to equilibrium
    std::vector<double> mz, st, up;
    for (int b = 0; b < B; b++) {
      TelegraphRecord r;
      j.evolve(0, h * p.anisotropy_field, len, &r);
      mz.push_back(r.integral_projection / r.duration), st.push_back(r.integral_state / r.duration);
      up.insert(up.end(), r.dwell_up.begin(), r.dwell_up.end());
    }
    const auto a = batch(mz), c = batch(st);
    double du = 0, vu = 0;
    for (double x : up) du += x;
    du /= up.size();
    for (double x : up) vu += (x - du) * (x - du);
    const double se_du = std::sqrt(vu / (up.size() - 1) / up.size());
    std::printf("      Δ = %.3f, τ_N = %.3e s, step %.3e s; %zu dwells up\n", p.stability(), p.neel_time(), j.step_size(), up.size());
    s.check("field bias h = 0.3: ⟨m_z⟩ against Boltzmann's", a.mean - j.exact_mean_projection(h), 4 * a.se);
    s.check("field bias h = 0.3: ⟨s⟩ against (τ₊ − τ₋)/(τ₊ + τ₋)", c.mean - j.exact_mean_state(h), 4 * c.se);
    s.check("field bias h = 0.3: mean dwell up against the exact first passage from +0.5 to −0.5", du / j.exact_dwell(h, true) - 1, 4 * se_du / du);
  }
  // Current bias.
  {
    StochasticJunction j(cell);
    j.reset(12);
    const auto& p = j.parameters();
    const double I = 0.3 * p.critical_current(), len = 800 * p.neel_time();
    j.evolve(I, 0, 20 * p.neel_time());
    std::vector<double> mz;
    for (int b = 0; b < B; b++) {
      TelegraphRecord r;
      j.evolve(I, 0, len, &r);
      mz.push_back(r.integral_projection / r.duration);
    }
    const auto a = batch(mz);
    s.check("current bias I = 0.3 I_c0: ⟨m_z⟩ against Boltzmann's at h = I/I_c0", a.mean - j.exact_mean_projection(j.bias(I, 0)), 4 * a.se);
  }
  // The exponent of the barrier.
  for (double D : {20.0, 40.0}) {
    StochasticJunction j(spintronics::low_barrier_junction(D));
    const double d = 1e-3, c = (std::log(j.exact_dwell(d, true)) - std::log(j.exact_dwell(-d, true))) / (2 * d);
    char name[96];
    std::snprintf(name, sizeof name, "dwell law: d ln τ₊/dh → 2Δ at Δ = %.0f (exponent two)", D);
    s.check(name, c / (2 * D) - 1, 1 / D);
  }
  // Sigmoid, printed.
  {
    StochasticJunction j(spintronics::low_barrier_junction(4.0));
    std::printf("      sigmoid at Δ = 4: h, ⟨sign m_z⟩ (Boltzmann), ⟨s⟩ (thresholds ±0.5), tanh(2Δh)\n");
    for (double h : {0.05, 0.1, 0.2, 0.3})
      std::printf("        %.2f  %.4f  %.4f  %.4f\n", h, j.exact_mean_sign(h), j.exact_mean_state(h), std::tanh(8 * h));
  }
  // Telegraph linear response.
  {
    StochasticJunction j(spintronics::low_barrier_junction(4.0));
    const TelegraphJunction tj(j, 0.2);
    const double r = tj.rate(), c = tj.coupling(), h1 = 0.1 / c, Om = 2 * r;
    const double A = tj.response_amplitude(h1, Om), phi = tj.response_lag(Om);
    calx::random::Stream rng(77, 3, 0, 0);
    const double period = 2 * std::numbers::pi / Om;
    const long per_batch = 20000;
    std::vector<double> ca, sa;
    int state = 1;
    double t0 = 0;
    for (int b = 0; b < B; b++) {
      double ic = 0, is = 0, last = t0;
      int cur = state;
      const double len = per_batch * period;
      auto flip = [&](double t, int ns) {
        ic += cur * (std::sin(Om * t) - std::sin(Om * last)) / Om, is += cur * (std::cos(Om * last) - std::cos(Om * t)) / Om;
        last = t, cur = ns;
      };
      state = tj.sample([&](double t) { return h1 * std::cos(Om * t); }, state, t0, len, rng, flip);
      const double end = t0 + len;
      ic += cur * (std::sin(Om * end) - std::sin(Om * last)) / Om, is += cur * (std::cos(Om * last) - std::cos(Om * end)) / Om;
      ca.push_back(2 * ic / len), sa.push_back(2 * is / len);
      t0 = end;
    }
    const auto bc = batch(ca), bs = batch(sa);
    std::printf("      telegraph at Δ = 4: r = %.4e s⁻¹, c = %.4f, h₁ = %.4e; A = %.5f, φ = %.4f; measured %.5f ± %.5f, %.5f ± %.5f\n", r, c, h1, A, phi, bc.mean,
                bc.se, bs.mean, bs.se);
    s.check("telegraph: cosine part of the response against A cos φ", bc.mean - A * std::cos(phi), 4 * bc.se + 0.01 * A);
    s.check("telegraph: sine part of the response against A sin φ", bs.mean - A * std::sin(phi), 4 * bs.se + 0.01 * A);
  }
  // Stochastic resonance against the temperature, printed: a fixed cell (B_K, V) at T = E_b/(k_B Δ).
  {
    const auto ref = spintronics::low_barrier_junction(4.0);
    const double h1 = 0.01;
    double best = 0, at = 0;
    std::printf("      SNR at a fixed field h₁ = %.2f against Δ = E_b/(k_B T):", h1);
    for (double D = 0.5; D <= 10.001; D += 0.25) {
      auto p = ref;
      p.temperature = ref.barrier_energy() / (physis::units::si::boltzmann * D);
      StochasticJunction j(p);
      const double d = 1e-3, tu = j.exact_dwell(0, true);
      const double c = (std::log(j.exact_dwell(d, true)) - std::log(j.exact_dwell(-d, true))) / (2 * d);
      const double snr = 0.5 * std::numbers::pi * c * c * h1 * h1 / tu;
      if (snr > best) best = snr, at = D;
      if (std::fmod(D, 1.0) == 0) std::printf(" Δ=%.0f: %.3e", D, snr);
    }
    std::printf("\n      SNR peaks at Δ = %.2f (s⁻¹ per unit bandwidth %.3e)\n", at, best);
  }
  return s.done();
}
