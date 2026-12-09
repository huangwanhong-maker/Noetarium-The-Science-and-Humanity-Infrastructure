// Checks of observer.hpp, on a declared medium: L = 100 m, κ = 1 m²/s, N = 29 interior points (h = 10/3 m, so that
// N + 1 = 30 is composite and some sites sit on nodes), and r = 2.5e−3, 5e−3 or 1e−2 /s for one, two or three
// unstable modes.
//
// - The spectrum: calx's symmetric eigensolver on the generator against the closed form λ_k, and physis's data rate
//   from the eigenvalues against Σλ₊/ln 2 (1e−12 relative to max|λ|).
// - Detectability: the PBH test on every single site and every pair of sites against the closed form (a site is
//   blind to mode k exactly when k(i + 1) ≡ 0 mod 30); no disagreement.
// - The unstable subspace's Gramian in closed modal form against physis's Van Loan Gramian of the whole grid,
//   projected onto the unstable modes, over T = 30 s (1e−11 relative: rounding amplified by the exponential of a
//   matrix of norm 2|A|T ≈ 22 by scaling and squaring).
// - Greedy placement of two and three sensors reaches at least 1 − 1/e of the best set found by enumeration.
// - The information is monotone and submodular on 2000 random nested pairs of sets (violations below rounding).
// - A Luenberger observer of the two unstable modes with one sensor and poles at −0.01 and −0.02 /s: started in the
//   unstable modes its error decays at 0.01 /s (physis's closed-loop rate and the simulated rate agree); with
//   stable content it decays only at the slowest stable mode's |λ₃| (relative 1e−4: the faster terms are reduced by
//   e^{−0.01·1000} and e^{−0.0062·2000} at the start of the windows).
// - The scalar Kalman–Bucy filter of one unstable mode: the Monte Carlo variance of the mode's error over 100 runs
//   (Euler–Maruyama, dt = 0.1 s) against the discrete scheme's closed form (q + L²r)/(2γ − γ²dt), within four
//   standard errors; its distance from physis's continuous steady variance is the scheme's γdt/2.
// - The chapter's contraction bound κ ≥ (1/2T) ln(1 + γ_O/α_u): as printed it is not free of the field's unit, and
//   with the field in a unit 1000 times larger it promises a faster decay than the optimal filter achieves; with the
//   product γ_O α_u in place of the quotient it is unit-free and below the true rate at every horizon tried.

#include <physical_computing/geophysical/observer.hpp>

#include <calx/linalg/eigen.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

using namespace physical_computing::geophysical;

namespace {

std::string str(double x) {
  char b[64];
  std::snprintf(b, sizeof b, "%.6g", x);
  return b;
}

constexpr double length = 100, diffusivity = 1;
constexpr std::size_t grid = 29;

// The rate of decay of a positive series between two times.
double rate(const ObserverRun& run, double t1, double t2) {
  const auto at = [&](double t) {
    const auto it = std::lower_bound(run.time.begin(), run.time.end(), t - 1e-9);
    return run.error[std::size_t(it - run.time.begin())];
  };
  return -std::log(at(t2) / at(t1)) / (t2 - t1);
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const UnstableMedium one(length, diffusivity, 2.5e-3, grid), two(length, diffusivity, 5e-3, grid), three(length, diffusivity, 1e-2, grid);

  {  // The spectrum and the data rate.
    double worst = 0, scale = 0;
    for (const UnstableMedium* m : {&one, &two, &three}) {
      const auto e = calx::linalg::symmetric_eigen(m->generator()).values;  // ascending
      for (std::size_t j = 0; j < grid; j++) {
        const double closed = m->eigenvalue(grid - j);  // λ_N is the least
        worst = std::max(worst, std::fabs(e[j] - closed));
        scale = std::max(scale, std::fabs(closed));
      }
      const double rate_physis = physis::dynamics::minimum_data_rate(m->generator());
      worst = std::max(worst, std::fabs(rate_physis / m->data_rate() - 1) * scale);
    }
    std::printf("  unstable modes %zu, %zu, %zu; λ₁ = %s, %s /s; data rate (r = 5e-3) %s bit/s\n", one.unstable(), two.unstable(), three.unstable(),
                str(two.eigenvalue(1)).c_str(), str(two.eigenvalue(2)).c_str(), str(two.data_rate()).c_str());
    s.check("spectrum and data rate against the closed form (relative to max|λ|)", worst / scale, 1e-12);
  }

  {  // Detectability by PBH against the nodes.
    const std::size_t d = three.unstable();
    auto blind = [&](std::size_t i, std::size_t k) { return (k * (i + 1)) % (grid + 1) == 0; };
    std::size_t disagree = 0, blind_sites = 0, blind_pairs = 0;
    for (std::size_t i = 0; i < grid; i++) {
      bool closed = true;
      for (std::size_t k = 1; k <= d; k++) closed = closed && !blind(i, k);
      blind_sites += !closed;
      disagree += closed != three.detectable({i});
      for (std::size_t j = i + 1; j < grid; j++) {
        bool pair = true;
        for (std::size_t k = 1; k <= d; k++) pair = pair && !(blind(i, k) && blind(j, k));
        blind_pairs += !pair;
        disagree += pair != three.detectable({i, j});
      }
    }
    std::printf("  three unstable modes: %zu blind sites of %zu, %zu blind pairs of %zu\n", blind_sites, grid, blind_pairs, grid * (grid - 1) / 2);
    s.require("PBH detectability agrees with the nodes on every site and pair", disagree == 0 && blind_sites == 3 && blind_pairs == 1,
              std::to_string(disagree) + " disagreements");
  }

  {  // The modal Gramian against Van Loan's.
    const std::vector<std::size_t> sites{3, 11};
    const double T = 30;
    const auto W = two.unstable_gramian(sites, T);
    const auto full = physis::dynamics::observability_gramian(two.generator(), two.sensors(sites), T);
    double worst = 0, scale = 0;
    for (std::size_t j = 0; j < two.unstable(); j++)
      for (std::size_t l = 0; l < two.unstable(); l++) {
        double p = 0;
        for (std::size_t a = 0; a < grid; a++)
          for (std::size_t b = 0; b < grid; b++) p += two.mode(j + 1, a) * full(a, b) * two.mode(l + 1, b);
        worst = std::max(worst, std::fabs(p - W(j, l)));
        scale = std::max(scale, std::fabs(W(j, l)));
      }
    s.check("unstable Gramian in modal form against Van Loan projected (relative)", worst / scale, 1e-11);
  }

  const double horizon = 300, eps0 = 1e-2;
  {  // Greedy against enumeration.
    double worst_ratio = 1;
    std::string table;
    for (std::size_t M : {2u, 3u}) {
      const auto g = two.greedy_placement(M, horizon, eps0);
      const double fg = two.information(g, horizon, eps0);
      double best = -1;
      std::vector<std::size_t> pick(M);
      if (M == 2) {
        for (std::size_t a = 0; a < grid; a++)
          for (std::size_t b = a + 1; b < grid; b++) best = std::max(best, two.information({a, b}, horizon, eps0));
      } else {
        for (std::size_t a = 0; a < grid; a++)
          for (std::size_t b = a + 1; b < grid; b++)
            for (std::size_t c = b + 1; c < grid; c++) best = std::max(best, two.information({a, b, c}, horizon, eps0));
      }
      worst_ratio = std::min(worst_ratio, fg / best);
      table += "M = " + std::to_string(M) + ": greedy at";
      for (auto i : g) table += " " + str(two.position(i)) + " m";
      table += ", f = " + str(fg) + " of " + str(best) + "; ";
    }
    std::printf("  %s\n", table.c_str());
    s.require("greedy placement reaches at least 1 − 1/e of the best (ratio " + str(worst_ratio) + ")", worst_ratio >= 1 - std::exp(-1.0), table);
  }

  {  // Monotone and submodular.
    calx::random::Stream rng(61, 2, 0, 0);
    double worst = 0;
    for (int trial = 0; trial < 2000; trial++) {
      std::vector<std::size_t> perm(grid);
      for (std::size_t i = 0; i < grid; i++) perm[i] = i;
      for (std::size_t i = grid - 1; i > 0; i--) std::swap(perm[i], perm[std::size_t(rng.uniform(0, double(i + 1)))]);
      const std::size_t na = std::size_t(rng.uniform(0, 4)), nb = na + 1 + std::size_t(rng.uniform(0, 4));
      const std::vector<std::size_t> A(perm.begin(), perm.begin() + long(na)), B(perm.begin(), perm.begin() + long(nb));
      const std::size_t x = perm[nb];
      auto Ax = A, Bx = B;
      Ax.push_back(x), Bx.push_back(x);
      const double fA = two.information(A, horizon, eps0), fB = two.information(B, horizon, eps0);
      const double gainA = two.information(Ax, horizon, eps0) - fA, gainB = two.information(Bx, horizon, eps0) - fB;
      worst = std::max({worst, gainB - gainA, fA - fB});
    }
    s.check("information monotone and submodular on 2000 nested pairs (worst violation, nats)", std::max(worst, 0.0), 1e-12);
  }

  {  // The Luenberger observer's decay.
    const std::size_t site = 5;
    const std::vector<std::complex<double>> poles{{-0.01, 0}, {-0.02, 0}};
    const auto L = two.gain(site, poles);
    const double placed = physis::dynamics::observer_decay_rate(two.unstable_dynamics(), L, two.unstable_readout({site}));
    std::vector<double> u0(grid, 0.0), u1(grid, 0.0);
    for (std::size_t i = 0; i < grid; i++) {
      u0[i] = two.mode(1, i) + two.mode(2, i);
      u1[i] = u0[i] + two.mode(3, i) + two.mode(4, i);
    }
    const auto clean = two.observe({site}, L, u0, 1500, 0.5);
    const auto mixed = two.observe({site}, L, u1, 3000, 0.5);
    const double r_clean = rate(clean, 1000, 1500), r_mixed = rate(mixed, 2000, 3000), slowest = -two.eigenvalue(3);
    std::printf("  observer: placed rate %s /s, simulated %s /s; with stable content %s /s against |λ₃| = %s /s\n", str(placed).c_str(), str(r_clean).c_str(),
                str(r_mixed).c_str(), str(slowest).c_str());
    s.check("observer error decays at the placed rate, or at |λ₃| with stable content (relative)",
            std::max({std::fabs(r_clean / 0.01 - 1), std::fabs(placed / 0.01 - 1), std::fabs(r_mixed / slowest - 1)}), 1e-4);
  }

  const double q = 0.04, r = 1;
  const std::size_t centre = 14;
  {  // Kalman–Bucy by Monte Carlo.
    const double c = one.mode(1, centre);
    const physis::dynamics::ScalarKalmanBucy kb{one.eigenvalue(1), c, q, r};
    calx::linalg::Rectangular L(1, 1);
    L(0, 0) = kb.steady_gain();
    const double dt = 0.1, g = kb.gamma(), discrete = (q + L(0, 0) * L(0, 0) * r) / (2 * g - g * g * dt);
    const int runs = 100;
    std::vector<double> means;
    for (int run = 0; run < runs; run++) {
      const auto out = one.observe({centre}, L, std::vector<double>(grid, 0.0), 1000, dt, {q, r, std::uint64_t(run)});
      double s2 = 0;
      std::size_t n = 0;
      for (std::size_t k = 0; k < out.time.size(); k++)
        if (out.time[k] > 100) s2 += out.mode_error[k] * out.mode_error[k], n++;
      means.push_back(s2 / double(n));
    }
    double m = 0, v = 0;
    for (double x : means) m += x / runs;
    for (double x : means) v += (x - m) * (x - m) / (runs - 1);
    const double se = std::sqrt(v / runs);
    std::printf("  Kalman–Bucy: γ = %s /s, steady variance %s (continuous), %s (scheme), Monte Carlo %s ± %s\n", str(g).c_str(), str(kb.steady_variance()).c_str(),
                str(discrete).c_str(), str(m).c_str(), str(se).c_str());
    s.check("Kalman–Bucy variance by Monte Carlo against the scheme's closed form (standard errors)", std::fabs(m - discrete) / se, 4);
  }

  {  // The chapter's contraction bound and the field's unit.
    const double c = one.mode(1, centre), lambda = one.eigenvalue(1);
    std::string table;
    bool corrected_holds = true, printed_fails = false;
    double drift = 0;
    for (double unit : {1.0, 1e3}) {  // the field in a unit `unit` times larger: numbers divided by `unit`
      const double qs = q / (unit * unit), rs = r / (unit * unit);
      const physis::dynamics::ScalarKalmanBucy kb{lambda, c, qs, rs};
      const double alpha = kb.steady_variance(), truth = kb.gamma();
      for (double T : {10.0, 100.0, 300.0, 1000.0, 3000.0}) {
        const double gO = one.unstable_gramian({centre}, T)(0, 0) / rs;
        const double printed = std::log1p(gO / alpha) / (2 * T) - lambda, corrected = std::log1p(gO * alpha) / (2 * T) - lambda;
        corrected_holds = corrected_holds && corrected <= truth;
        printed_fails = printed_fails || printed > truth;
        if (unit != 1.0) {
          const physis::dynamics::ScalarKalmanBucy base{lambda, c, q, r};
          const double g0 = one.unstable_gramian({centre}, T)(0, 0) / r;
          drift = std::max(drift, std::fabs(corrected - (std::log1p(g0 * base.steady_variance()) / (2 * T) - lambda)));
        }
        if (T == 10.0) table += "unit ×" + str(unit) + ", T = 10 s: printed rate " + str(printed) + ", corrected " + str(corrected) + ", true " + str(truth) + " /s; ";
      }
    }
    std::printf("  %s\n", table.c_str());
    s.require("printed bound depends on the unit and exceeds the optimal rate; the product form is unit-free and holds",
              printed_fails && corrected_holds && drift < 1e-12, table);
  }

  return s.done();
}
