// Checks of the hard-core semantic Fock sector and the discourse chain (fock.hpp).
//
// - EC12 Part A, exactly: the sector's operators are the engine's matrices; [M₁₂, M₂₁] = diag(0, −1, 1, 0) with
//   Frobenius norm √2; C₁ᵀC₁ − C₁C₁ᵀ = 1 − 2N₁; C_i² = 0; C_iᵀC_i + C_iC_iᵀ = 1; P₀ idempotent of trace 1 and
//   annihilated by C_i on the left, C_iᵀ on the right, and M on both sides (integer identities, held to 0).
// - The sector's modes commute (C₁C₂ = C₂C₁) and do not anticommute: hard-core bosons, not fermions as the chapter
//   names them; for K = 3, [C_iᵀ, C_j] = 0 for i ≠ j and C_iᵀC_i − C_iC_iᵀ = 1 − 2N_i for every i.
// - No finite matrices satisfy [a, a†] = 1: tr [A, B] = 0 for 20 random pairs, against tr 1 = n.
// - Chevalley's relations [H, E±] = ±2E±, [E₊, E₋] = H for every pair of concepts with K = 2, 3, 4, and the
//   Casimir ½(E₊E₋ + E₋E₊) + ¼H² = ¾ on the doublets (spin ½) and 0 elsewhere.
// - The monograph's operator expansion of L_lang is Q_lang entry for entry, and Q_lang is Metzler with columns
//   summing to 0.
// - The stationary law by physis's GTH algorithm is (69, 115, 171, 320)/675 (the chapter's exact claim).
// - The characteristic polynomial of 100 Q_lang, by Faddeev and LeVerrier's integer recursion, is
//   λ⁴ + 123λ³ + 4862λ² + 60750λ: the chapter's 0.4889 for the linear coefficient of the cubic is 0.4862. Its roots
//   by bisection agree with calx's QR eigenvalues to 1e-12 and with the chapter's −0.258208, −0.457273, −0.514519.
// - The relaxation from silence decays at the spectral gap: the logarithmic slope of p₀(t) − π₀ between t = 60 and
//   t = 70 is 0.258208 (an independent route through physis's evolve, calx's expm).
// - Currents: J along 0 → 1 → 2 → 3 → 0 are (4.6, 3.6, 5.4, 6.4)/675, every state's currents balance, the cycle
//   affinities are ln(3/2) and ln(4/3); Schnakenberg's entropy production is infinite because of the one-way edge,
//   and physis's irreversibility() refuses the chain for that reason.

#include <physical_computing/language/fock.hpp>

#include <calx/linalg/eigenvalues.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

using namespace physical_computing;
using calx::linalg::Matrix;

namespace {

Matrix literal(const double (&m)[4][4]) {
  Matrix a(4);
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++) a(i, j) = m[i][j];
  return a;
}

Matrix diag(const std::vector<double>& d) {
  Matrix a(d.size());
  for (std::size_t i = 0; i < d.size(); i++) a(i, i) = d[i];
  return a;
}

bool zero(const Matrix& a) {
  for (double v : a.a)
    if (v != 0) return false;
  return true;
}

// The root of c(λ) = Σ c_k λ^k between lo and hi, where it changes sign.
double bisect(const std::vector<long long>& c, double lo, double hi) {
  const auto p = [&](double x) {
    double v = 0;
    for (std::size_t k = c.size(); k-- > 0;) v = v * x + static_cast<double>(c[k]);
    return v;
  };
  double plo = p(lo);
  for (int it = 0; it < 200; it++) {
    const double mid = 0.5 * (lo + hi), pm = p(mid);
    if ((pm < 0) == (plo < 0)) lo = mid, plo = pm;
    else hi = mid;
  }
  return 0.5 * (lo + hi);
}

}  // namespace

int main() {
  calx::verification::Suite s;
  using language::commutator;
  using language::transpose;

  // 1. EC12 Part A.
  {
    const language::HardCoreSector f(2);
    const Matrix C1 = f.creation(1), C2 = f.creation(2), M12 = f.merge(1, 2), M21 = f.merge(2, 1), P0 = f.silence(), I = Matrix::identity(4);
    const double c1[4][4] = {{0, 0, 0, 0}, {1, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 1, 0}};
    const double c2[4][4] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {1, 0, 0, 0}, {0, 1, 0, 0}};
    const double m12[4][4] = {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 0, 1}};
    const double m21[4][4] = {{0, 0, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 1}};
    bool ok = zero(C1 - literal(c1)) && zero(C2 - literal(c2)) && zero(M12 - literal(m12)) && zero(M21 - literal(m21));
    ok = ok && zero(commutator(M12, M21) - diag({0, -1, 1, 0})) && language::frobenius(commutator(M12, M21)) == std::sqrt(2.0);
    ok = ok && zero(transpose(C1) * C1 - C1 * transpose(C1) - (I - 2.0 * f.number(1))) && zero(f.number(1) - diag({0, 1, 0, 1}));
    ok = ok && zero(C1 * C1) && zero(C2 * C2) && zero(transpose(C1) * C1 + C1 * transpose(C1) - I) && zero(transpose(C2) * C2 + C2 * transpose(C2) - I);
    ok = ok && zero(P0 * P0 - P0) && language::trace(P0) == 1 && zero(P0 * C1) && zero(P0 * C2) && zero(transpose(C1) * P0) && zero(transpose(C2) * P0);
    ok = ok && zero(M12 * P0) && zero(P0 * M12) && zero(M21 * P0) && zero(P0 * M21);
    s.require("EC12 Part A: the engine's operators and its three identities hold exactly, with ||[M12, M21]||_F = sqrt 2", ok);
  }

  // 2. Hard-core bosons, not fermions.
  {
    const language::HardCoreSector f(2);
    const Matrix C1 = f.creation(1), C2 = f.creation(2);
    bool ok = zero(C1 * C2 - C2 * C1) && language::frobenius(C1 * C2 + C2 * C1) == 2;
    const language::HardCoreSector g(3);
    const Matrix I = Matrix::identity(8);
    for (std::size_t i = 1; i <= 3; i++) {
      ok = ok && zero(g.annihilation(i) * g.creation(i) - g.creation(i) * g.annihilation(i) - (I - 2.0 * g.number(i)));
      for (std::size_t j = 1; j <= 3; j++)
        if (i != j) ok = ok && zero(commutator(g.annihilation(i), g.creation(j))) && zero(commutator(g.creation(i), g.creation(j)));
    }
    s.require("modes commute (C1 C2 = C2 C1, ||C1 C2 + C2 C1||_F = 2): hard-core bosons, not fermions; K = 3 relations exact", ok);
  }

  // 3. No finite-dimensional canonical commutation relation.
  {
    calx::random::Stream rng(2026, 12, 10, 62);
    double worst = 0;
    for (int t = 0; t < 20; t++) {
      const std::size_t n = 2 + static_cast<std::size_t>(t % 7);
      Matrix A(n), B(n);
      for (auto& v : A.a) v = rng.normal();
      for (auto& v : B.a) v = rng.normal();
      worst = std::max(worst, std::fabs(language::trace(commutator(A, B))) / (1 + language::frobenius(A) * language::frobenius(B)));
    }
    const language::HardCoreSector f(3);
    const double hard_core_trace = language::trace(f.annihilation(2) * f.creation(2) - f.creation(2) * f.annihilation(2));
    s.check("tr [A, B] = 0 for 20 random pairs (so [a, a+] = 1 has no finite solution); the hard-core relation has trace 0", std::max(worst, std::fabs(hard_core_trace)), 1e-14);
  }

  // 4. sl(2) on every pair; spin ½.
  {
    bool ok = true;
    for (std::size_t K = 2; K <= 4; K++) {
      const language::HardCoreSector f(K);
      const std::size_t n = f.dimension();
      for (std::size_t i = 1; i <= K; i++)
        for (std::size_t j = 1; j <= K; j++) {
          if (i == j) continue;
          const auto t = f.sl2(i, j);
          ok = ok && zero(commutator(t.h, t.e_plus) - 2.0 * t.e_plus) && zero(commutator(t.h, t.e_minus) + 2.0 * t.e_minus);
          ok = ok && zero(commutator(t.e_plus, t.e_minus) - t.h);
          const Matrix cas = 0.5 * (t.e_plus * t.e_minus + t.e_minus * t.e_plus) + 0.25 * (t.h * t.h);
          for (std::size_t a = 0; a < n; a++)
            for (std::size_t b = 0; b < n; b++) {
              const bool doublet = language::HardCoreSector::holds(a, i) != language::HardCoreSector::holds(a, j);
              const double want = a == b && doublet ? 0.75 : 0.0;
              ok = ok && cas(a, b) == want;
            }
        }
    }
    const language::HardCoreSector f(2);
    const auto t = f.sl2(1, 2);
    ok = ok && zero(t.e_plus - (f.merge(2, 1) - f.projector(3)));
    s.require("sl(2): [H, E+-] = +-2 E+-, [E+, E-] = H for every pair (K = 2, 3, 4); Casimir 3/4 on the doublets, 0 elsewhere", ok);
  }

  // 5. The operator expansion of L_lang.
  {
    const Matrix Q = language::discourse_generator();
    const double d = language::max_abs_difference(language::discourse_generator_from_operators(), Q);
    s.check("the monograph's operator expansion of L_lang equals Q_lang entry for entry", d, 1e-15);
    s.require("Q_lang is Metzler and its columns sum to 0", language::metzler_conservative(Q));
  }

  const language::DiscourseChain chain;
  const std::vector<double> pi = chain.stationary();

  // 6. The stationary law.
  {
    const std::vector<double> want{69.0 / 675, 115.0 / 675, 171.0 / 675, 320.0 / 675};
    s.check("stationary law by GTH equals (69, 115, 171, 320)/675", calx::verification::max_difference(pi, want), 2e-16);
  }

  // 7. The spectrum.
  std::vector<double> roots;
  {
    std::vector<long long> A(16);
    const Matrix& Q = chain.generator();
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 4; j++) A[i * 4 + j] = std::llround(100 * Q(i, j));
    const auto c = language::characteristic_polynomial(A, 4);
    s.require("det(l I - 100 Q) = l^4 + 123 l^3 + 4862 l^2 + 60750 l exactly (the chapter's 0.4889 is 0.4862)",
              c == std::vector<long long>{0, 60750, 4862, 123, 1});
    for (auto [lo, hi] : {std::pair{-30.0, -20.0}, std::pair{-48.0, -40.0}, std::pair{-60.0, -48.0}}) roots.push_back(bisect(c, lo, hi) / 100);
    auto ev = calx::linalg::eigenvalues(Q);
    std::vector<double> re;
    double imag = 0;
    for (auto z : ev) re.push_back(z.real()), imag = std::max(imag, std::fabs(z.imag()));
    std::sort(re.begin(), re.end());
    const double qr_vs_poly = std::max({std::fabs(re[2] - roots[0]), std::fabs(re[1] - roots[1]), std::fabs(re[0] - roots[2]), std::fabs(re[3]), imag});
    const double vs_chapter = std::max({std::fabs(roots[0] + 0.258208), std::fabs(roots[1] + 0.457273), std::fabs(roots[2] + 0.514519)});
    s.check("eigenvalues: calx QR against the integer polynomial's roots (all real)", qr_vs_poly, 1e-12);
    s.check("eigenvalues: against the chapter's -0.258208, -0.457273, -0.514519", vs_chapter, 5e-7);
  }

  // 8. Relaxation at the spectral gap.
  {
    const std::vector<double> p60 = chain.evolve({1, 0, 0, 0}, 60), p70 = chain.evolve({1, 0, 0, 0}, 70);
    const double rate = std::log((p60[0] - pi[0]) / (p70[0] - pi[0])) / 10;
    s.check("relaxation from silence: log-slope of p0(t) - pi0 over t in [60, 70] equals the gap", rate + roots[0], 1e-5);
  }

  // 9. Currents, affinities, entropy production.
  {
    const Matrix J = chain.currents();
    const double fwd = std::max({std::fabs(J(1, 0) - 4.6 / 675), std::fabs(J(2, 1) - 3.6 / 675), std::fabs(J(3, 2) - 5.4 / 675), std::fabs(J(0, 3) - 6.4 / 675)});
    double kirchhoff = 0;
    for (int j = 0; j < 4; j++) {
      double out = 0;
      for (int i = 0; i < 4; i++) out += J(i, j);
      kirchhoff = std::max(kirchhoff, std::fabs(out));
    }
    const Matrix& Q = chain.generator();
    const double aff = std::max(std::fabs(language::cycle_affinity(Q, {0, 1, 2}) - std::log(1.5)), std::fabs(language::cycle_affinity(Q, {1, 2, 3}) - std::log(4.0 / 3)));
    s.check("currents along 0 -> 1 -> 2 -> 3 -> 0 are (4.6, 3.6, 5.4, 6.4)/675; currents balance at every state; affinities ln 3/2, ln 4/3",
            std::max({fwd, kirchhoff, aff}), 1e-15);
    bool refused = false;
    try {
      (void)physis::statistical_mechanics::irreversibility(language::rates_from_generator(Q));
    } catch (const std::invalid_argument&) {
      refused = true;
    }
    s.require("entropy production is infinite (the edge 3 -> 0 has no reverse), and physis's irreversibility() refuses the chain",
              std::isinf(chain.entropy_production()) && refused);
  }

  s.require("describe(): family language, no materials, limits stated", chain.describe().family == "language" && chain.describe().materials.materials.empty() && !chain.describe().limits.empty());
  return s.done();
}
