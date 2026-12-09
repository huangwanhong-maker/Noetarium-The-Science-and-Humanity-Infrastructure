// Checks of stochastic resonance in the bistable element (stochastic_resonance.hpp).
//
// - Kramers's rate against the exact mean first-passage time between the wells: r_K T → 1 as D → 0, the
//   error of first order in D (it halves when D halves: ratio of errors at D = 0.02 and 0.01 within 15% of 2).
// - 1000 simulated passages at D = 0.1 (Euler–Maruyama, Δτ = 0.005) against the exact mean, within four
//   standard errors plus the scheme's bias of order Δτ.
// - The unforced Fokker–Planck solver relaxes to the Boltzmann law e^{−U/D}/Z, to the grid's O(h²).
// - At EC17's drive (A = 0.22, f = 0.025) and D = 0.16 the Fokker–Planck periodic state and a Langevin
//   ensemble of 160 realisations give the same first harmonic of ⟨x⟩, within four standard errors and the
//   Euler–Maruyama bias.
// - At small drive (A = 0.005) and low frequency (f = 0.001), D = 0.04, the Fokker–Planck amplitude of
//   ⟨sign x⟩ agrees with McNamara and Wiesenfeld's two-state formula 2rε/√(4r² + ω²) (r the exact passage
//   rate) within 5%, the two-state reduction's error at D/ΔU = 0.16.
// - There the amplitude peaks where ΔU ω² = D(4r² + ω²) (two-state, exact r), within the grid of D (0.005),
//   and not where r_K = 2f (D = 0.053), which lies more than 0.01 below.
// - A cell's dimensionless noise keeps the ratio of barrier to thermal energy: ΔU/D = ΔU_phys/k_BT.

#include <cmath>
#include <vector>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <physical_computing/mechanical/stochastic_resonance.hpp>

using calx::verification::Suite;
namespace mech = physical_computing::mechanical;

int main() {
  Suite s;

  // ---- Kramers and the exact passage time ------------------------------------------------------------------------------------------
  {
    const double e1 = mech::kramers_rate(0.01) * mech::mean_passage_time(0.01) - 1;
    const double e2 = mech::kramers_rate(0.02) * mech::mean_passage_time(0.02) - 1;
    s.check("Kramers vs exact passage time at D = 0.01 (relative)", std::abs(e1), 0.02);
    s.check("the error is of first order in D (ratio at 0.02 and 0.01 near 2)", std::abs(e2 / e1 / 2 - 1), 0.15);
  }
  {
    calx::random::Stream rng(20261209, 81, 0, 0);
    const double D = 0.1, dt = 0.005;
    const int n = 1000;
    double sum = 0, sq = 0;
    for (int k = 0; k < n; k++) {
      const double t = mech::simulated_passage(D, dt, rng);
      sum += t;
      sq += t * t;
    }
    const double mean = sum / n, se = std::sqrt((sq / n - mean * mean) / (n - 1));
    const double exact = mech::mean_passage_time(D);
    s.check("simulated passages at D = 0.1 vs exact mean (in standard errors, bias allowed)",
            std::abs(mean - exact) / (4 * se + 0.02 * exact), 1.0);
  }

  // ---- the Fokker–Planck solver ----------------------------------------------------------------------------------------------------
  {
    mech::BistableNoise p{0.0, 0.025, 0.1};
    mech::FokkerPlanck fp(p);
    // Start far from equilibrium: everything in the left well.
    auto& P = const_cast<std::vector<double>&>(fp.density());
    double z = 0;
    for (std::size_t i = 0; i < P.size(); i++) {
      P[i] = fp.x(i) < 0 ? std::exp(-std::pow(fp.x(i) + 1, 2) / 0.02) : 0.0;
      z += P[i] * fp.spacing();
    }
    for (double& v : P) v /= z;
    double t = 0;
    for (int k = 0; k < 8000; k++, t += 0.1) fp.step(t, 0.1);
    double Z = 0, l1 = 0;
    std::vector<double> b(P.size());
    for (std::size_t i = 0; i < P.size(); i++) {
      b[i] = std::exp(-mech::BistableNoise::potential(fp.x(i)) / 0.1);
      Z += b[i] * fp.spacing();
    }
    for (std::size_t i = 0; i < P.size(); i++) l1 += std::abs(P[i] - b[i] / Z) * fp.spacing();
    s.check("Fokker-Planck relaxes to the Boltzmann law (L1)", l1, 20 * fp.spacing() * fp.spacing());
  }
  {
    const mech::BistableNoise p{0.22, 0.025, 0.16};
    mech::FokkerPlanck fp(p);
    const auto exact = fp.periodic(6, 2, 800);
    const auto ens = mech::langevin_harmonic(p, 160, 2, 8, 0.01, 4242);
    s.check("EC17's drive at D = 0.16: Fokker-Planck = Langevin ensemble first harmonic (in 4 SE + bias)",
            std::abs(exact.mean_harmonic - ens.value) / (4 * ens.standard_error + 0.01 * exact.mean_amplitude()), 1.0);
  }

  // ---- the two-state theory --------------------------------------------------------------------------------------------------------
  {
    const mech::BistableNoise p{0.005, 0.001, 0.04};
    mech::FokkerPlanck fp(p, 240);
    const auto r = fp.periodic(3, 2, 2000);
    const double theory = mech::two_state_amplitude(p, 1 / mech::mean_passage_time(p.noise));
    s.check("small drive: Fokker-Planck <sign x> amplitude vs two-state 2 r eps / sqrt(4 r^2 + w^2) (relative)",
            std::abs(r.sign_amplitude() / theory - 1), 0.05);

    double best_d = 0, best = 0;
    for (double D = 0.055; D <= 0.0851; D += 0.005) {
      mech::BistableNoise q = p;
      q.noise = D;
      mech::FokkerPlanck f(q, 240);
      const double a = f.periodic(3, 2, 1200).sign_amplitude();
      if (a > best) {
        best = a;
        best_d = D;
      }
    }
    // The two-state peak: ΔU ω² = D(4r² + ω²), with the exact rate, by bisection.
    double lo = 0.03, hi = 0.15;
    const double w2 = p.omega() * p.omega();
    for (int k = 0; k < 60; k++) {
      const double D = 0.5 * (lo + hi), r = 1 / mech::mean_passage_time(D, -1, 1, 4000);
      if (0.25 * w2 > D * (4 * r * r + w2)) lo = D;
      else hi = D;
    }
    const double theory_peak = 0.5 * (lo + hi);
    const double matching = 0.25 / std::log(std::sqrt(2.0) / (2 * std::numbers::pi) / (2 * p.frequency));  // r_K = 2f
    s.check("the amplitude peaks where dU w^2 = D (4 r^2 + w^2) (|D_peak - D_theory|)", std::abs(best_d - theory_peak), 0.005);
    s.require("and not where r_K = 2f (more than 0.01 below the peak)", best_d - matching > 0.01);
  }

  // ---- a cell's units --------------------------------------------------------------------------------------------------------------
  {
    const double k2 = 4.2, k4 = 8.5, L0 = 1e-9, T = 300;
    const auto b = mech::BistableNoise::from_cell(k2, k4, L0, 0.1, T, 1.0, 1e-3);
    const double dU_phys = k2 * k2 / (4 * k4) * L0;
    s.check("a cell's D keeps dU/D = dU_phys/kT (relative)", std::abs((0.25 / b.noise) / (dU_phys / (1.380649e-23 * T)) - 1), 1e-14);
  }

  return s.done();
}
