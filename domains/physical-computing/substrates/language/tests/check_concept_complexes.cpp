// Checks of the concept complexes of chapter 63 (concept_complexes.hpp), with physis's Hodge Laplacian and sheaves
// and morphe's exact sheaf cohomology as independent methods.
//
// - The boom's closed forms equal concept-by-concept enumeration for 1 ≤ M ≤ 4, 2 ≤ k ≤ 4, and reproduce EC12's
//   table at k = 20 (1330, 10660, 85320, 287980, 682640; ratios 66.5 … 4266.5; at M = 8, 10640 siloed, 672000
//   crossing, 448000 tri-disciplinary, 98.44%).
// - Claim 3: C(N, K) ≥ (N/K)^K and Σ_{r=2}^{N} C(N, r) = 2^N − N − 1 (N ≤ 60). With K = 2M and k = 20,
//   ln C(20M, 2M)/M rises to 20 H(1/10) = 6.502 and no further, and the theorem's own Θ-form (Mk)^K (e/K)^K/√(2πK)
//   has ln/M → 2 ln(10e) = 6.605: both exponential in M (the Θ-form, an approximation for K ≪ √N, above the count by
//   about e^{0.103 M}); the claimed super-exponential lift does not occur.
// - Gauge closure prunes by |G|^{−C(d,2)} exactly: flat labellings of K₃ and K₄ number |G|^{d} for ℤ₂, ℤ₃, ℤ₅, S₃.
//   The Fuss–Catalan formula gives 1, 4, 22, 140 at d = 3 (morphe's enumerated rooted melonic graphs) and 1, 3, 12,
//   55 at d = 2 (ternary trees), within the bound [(d+1)^{d+1}/d^d]^p for p ≤ 60, d ≤ 7.
// - Melonic branch: its Fuss–Catalan series at g = g_c/2 equals the bisected root (d = 2, 3, 7); u(g_c) = (d+1)/d; the
//   square-root coefficient, extrapolated from 1 − g/g_c = 1e-6 and 1e-8, is √(2(d+1)/d³); χ√(g_c − g) tends to
//   ½√(2(d+1)/(d³ g_c)).
// - Silence lattice and commutators (eqs. sil_lattice, sil_comm) hold exactly on truncated canonical modes and in the
//   hard-core sector.
// - On any truncated space P_{0,α} is the finite series Σ_{m≤n_max} (−1)^m/m! a†^m a^m and in the hard-core sector
//   the degree-2 polynomial C_αᵀC_α: Claim 1 needs the unbounded space. A series cut at order D detects silence
//   wrongly at occupation D + 1, with diagonal (−1)^D C(n − 1, D).
// - The trigger λ₀(a_β† − 1)P_{0,S} conserves probability in the Doi–Peliti normalisation (every column below the
//   cutoff sums to 0, any β), not in the canonical one that the Definition writes (column sum √2 − 1 at n_β = 1), and
//   in the hard-core sector only when β ∈ S.
// - Hodge (physis): on two triangles sharing an edge, one filled, β₁ = 1 and the harmonic flow is ∝ (1, 2, −3, 1, 3):
//   it does not localise on the hollow triangle's edges (1/12 of its weight lies on edges of the filled triangle
//   alone), though the hollow loop's projection (8/√24) and the filled loop's (0) separate them.
// - Sheaves (physis against morphe's exact ℚ cohomology): on a 3-cycle with ℝ² stalks, holonomy I, a reflection and
//   a Pythagorean rotation give (dim H⁰, dim H¹) = (2, 2), (1, 1), (0, 0): H¹ falls with H⁰, contrary to the
//   Proposition's "increases H¹ by the same deficit"; diffusion then erases the frustrated sheaf's state.

#include <physical_computing/language/concept_complexes.hpp>
#include <physical_computing/language/fock.hpp>

#include <calx/verification/check.hpp>
#include <morphe/topology/sheaf.hpp>
#include <morphe/topology/simplicial.hpp>
#include <physis/discretisation/hodge_laplacian.hpp>
#include <physis/discretisation/sheaves.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace physical_computing::language;

namespace {

double max_abs(const Matrix& A) {
  double m = 0;
  for (double v : A.a) m = std::max(m, std::fabs(v));
  return m;
}

calx::linalg::Rectangular rect(double a, double b, double c, double d) {
  calx::linalg::Rectangular R(2, 2);
  R(0, 0) = a, R(0, 1) = b, R(1, 0) = c, R(1, 1) = d;
  return R;
}

morphe::topology::RatMatrix rat(long long a, long long b, long long c, long long d, long long den) {
  morphe::topology::RatMatrix R(2, 2);
  using morphe::arithmetic::Integer;
  R(0, 0) = morphe::topology::Rational(Integer(a), Integer(den)), R(0, 1) = morphe::topology::Rational(Integer(b), Integer(den));
  R(1, 0) = morphe::topology::Rational(Integer(c), Integer(den)), R(1, 1) = morphe::topology::Rational(Integer(d), Integer(den));
  return R;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // 1. The boom: closed forms, enumeration and EC12's table.
  {
    bool ok = true;
    for (std::uint64_t M = 1; M <= 4; M++)
      for (std::uint64_t k = 2; k <= 4; k++) {
        const auto a = knowledge_boom(M, k), b = knowledge_boom_by_enumeration(M, k);
        ok = ok && a.pairs == b.pairs && a.triads == b.triads && a.total == b.total && a.intra == b.intra && a.cross == b.cross && a.tri_disciplinary == b.tri_disciplinary;
        ok = ok && 6 * a.total == M * k * (M * M * k * k - 1) && std::fabs(a.cross_share() - (1 - (k * k - 1.0) / (M * M * k * k - 1.0))) < 1e-15;
      }
    const std::vector<std::uint64_t> Ms{1, 2, 4, 6, 8}, totals{1330, 10660, 85320, 287980, 682640};
    const std::vector<double> ratios{66.5, 266.5, 1066.5, 14399.0 / 6, 4266.5}, shares{0.0, 0.7505, 0.9376, 0.9723, 0.9844};
    for (std::size_t i = 0; i < Ms.size(); i++) {
      const auto b = knowledge_boom(Ms[i], 20);
      ok = ok && b.total == totals[i] && std::fabs(b.ratio() - ratios[i]) < 1e-12 && std::fabs(b.cross_share() - shares[i]) < 5e-5;
    }
    const auto b8 = knowledge_boom(8, 20);
    ok = ok && b8.intra == 10640 && b8.cross == 672000 && b8.tri_disciplinary == 448000;
    s.require("boom closed forms = enumeration (M <= 4, k <= 4); EC12's table at k = 20 and M = 8's 10640 / 672000 / 448000 / 98.44%", ok);
  }

  // 2. Claim 3: the bound, the power set, and growth at K proportional to M.
  {
    bool ok = true;
    for (std::uint64_t N = 2; N <= 60; N++) {
      std::uint64_t sum = 0;
      for (std::uint64_t r = 2; r <= N; r++) {
        sum += choose(N, r);
        ok = ok && log_choose(static_cast<double>(N), static_cast<double>(r)) >= static_cast<double>(r) * std::log(static_cast<double>(N) / static_cast<double>(r)) - 1e-9;
      }
      ok = ok && sum == (std::uint64_t{1} << N) - N - 1;
    }
    const double H = -(0.1 * std::log(0.1) + 0.9 * std::log(0.9)), rate = 20 * H;
    double prev = 0;
    bool bounded = true;
    double theta = 0;
    for (double M : {50.0, 100.0, 200.0, 400.0, 800.0}) {
      const double K = 2 * M, N = 20 * M;
      const double exact = log_choose(N, K) / M;
      theta = (K * std::log(N) + K * (1 - std::log(K)) - 0.5 * std::log(2 * M_PI * K)) / M;
      bounded = bounded && exact < rate && exact > prev && theta > exact;
      prev = exact;
    }
    const bool theta_exponential = std::fabs(theta - 2 * std::log(10 * M_E)) < 0.01 && std::fabs(theta - prev - 0.103) < 0.01;
    s.require("C(N,K) >= (N/K)^K and sum_{r>=2} C(N,r) = 2^N - N - 1 (N <= 60)", ok);
    s.require("K = 2M, k = 20: ln C(20M, 2M)/M rises to 20 H(1/10) = 6.502; the Theta-form's ln/M -> 2 ln(10e) = 6.605: exponential, not super-exponential",
              bounded && theta_exponential && rate - prev < 0.01);
  }

  // 3. Gauge-closure pruning and the Fuss–Catalan count.
  {
    bool ok = true;
    for (const auto& G : {cyclic_group(2), cyclic_group(3), cyclic_group(5), symmetric_group_3()})
      for (std::size_t v : {3, 4}) {
        const std::size_t d = v - 1;
        std::uint64_t want = 1;
        for (std::size_t i = 0; i < d; i++) want *= G.order;
        ok = ok && flat_connections(G, v) == want;
      }
    ok = ok && std::vector<std::uint64_t>{fuss_catalan(1, 3), fuss_catalan(2, 3), fuss_catalan(3, 3), fuss_catalan(4, 3)} == std::vector<std::uint64_t>{1, 4, 22, 140};
    ok = ok && std::vector<std::uint64_t>{fuss_catalan(1, 2), fuss_catalan(2, 2), fuss_catalan(3, 2), fuss_catalan(4, 2)} == std::vector<std::uint64_t>{1, 3, 12, 55};
    for (int d = 2; d <= 7; d++)
      for (int p = 1; p <= 60; p++) ok = ok && log_fuss_catalan(p, d) <= p * std::log(std::pow(d + 1.0, d + 1) / std::pow(static_cast<double>(d), d)) + 1e-9;
    s.require("flat labellings of K3, K4 number |G|^d (fraction |G|^-C(d,2)) for Z2, Z3, Z5, S3; Fuss-Catalan 1,4,22,140 and 1,3,12,55; its bound holds", ok);
  }

  // 4. The melonic branch.
  {
    double series = 0, crit = 0, coeff = 0, chi = 0;
    for (int d : {2, 3, 7}) {
      const double gc = critical_coupling(d), g = 0.5 * gc;
      double sum = 0;
      for (int p = 0; p <= 200; p++) sum += std::exp(log_fuss_catalan(p, d) + p * std::log(g));
      series = std::max(series, std::fabs(sum - melonic_branch(g, d)));
      crit = std::max(crit, std::fabs(melonic_branch(gc, d) - critical_amplitude(d)));
      const double A = std::sqrt(2.0 * (d + 1) / (d * d * d));
      const auto ratio = [&](double eps) { return (critical_amplitude(d) - melonic_branch(gc * (1 - eps), d)) / std::sqrt(eps); };
      const double extrapolated = (10 * ratio(1e-8) - ratio(1e-6)) / 9;
      coeff = std::max(coeff, std::fabs(extrapolated - A));
      const double gg = gc * (1 - 1e-8), u = melonic_branch(gg, d);
      const double dgdu = std::pow(u, -(d + 2)) * ((d + 1) - d * u);
      chi = std::max(chi, std::fabs((1 / dgdu) * std::sqrt(gc - gg) / (0.5 * A / std::sqrt(gc)) - 1));
    }
    s.check("Fuss-Catalan series at g_c/2 equals the bisected physical branch (d = 2, 3, 7)", series, 1e-12);
    s.check("u(g_c) = (d+1)/d (a double root: bisection resolves it to ~sqrt(eps)); g_c(2) = 4/27, g_c(3) = 27/256", crit + std::fabs(critical_coupling(2) - 4.0 / 27) + std::fabs(critical_coupling(3) - 27.0 / 256), 1e-7);
    s.check("square-root coefficient (Richardson from 1e-6, 1e-8) equals sqrt(2(d+1)/d^3)", coeff, 1e-5);
    s.check("chi sqrt(g_c - g) against (1/2) sqrt(2(d+1)/(d^3 g_c)) at 1 - g/g_c = 1e-8 (relative)", chi, 1e-3);
  }

  // 5. The silence lattice and commutators.
  {
    double worst = 0;
    const SilenceAlgebra B(2, 5, Normalisation::canonical);
    const std::vector<std::vector<std::size_t>> sets{{0}, {1}, {0, 1}};
    for (const auto& S : sets) {
      const Matrix P = B.silence(S);
      worst = std::max(worst, max_abs(P * P - P));
      for (const auto& T : sets) {
        std::vector<std::size_t> U = S;
        for (auto t : T)
          if (std::find(U.begin(), U.end(), t) == U.end()) U.push_back(t);
        worst = std::max(worst, max_abs(P * B.silence(T) - B.silence(U)));
      }
      for (std::size_t a = 0; a < 2; a++) {
        const bool in = std::find(S.begin(), S.end(), a) != S.end();
        const Matrix c = B.annihilation(a), cd = B.creation(a);
        worst = std::max(worst, max_abs(commutator(c, P) + (in ? 1.0 : 0.0) * (P * c)));
        worst = std::max(worst, max_abs(commutator(cd, P) - (in ? 1.0 : 0.0) * (cd * P)));
      }
    }
    const HardCoreSector h(3);
    for (std::size_t i = 1; i <= 3; i++) {
      const Matrix P = h.silence({i});
      for (std::size_t j = 1; j <= 3; j++) {
        const double in = i == j ? 1.0 : 0.0;
        worst = std::max(worst, max_abs(commutator(h.annihilation(j), P) + in * (P * h.annihilation(j))));
        worst = std::max(worst, max_abs(commutator(h.creation(j), P) - in * (h.creation(j) * P)));
      }
    }
    s.check("P_S P_T = P_{S u T}, P^2 = P, [c, P_S] = -1_S P_S c, [c+, P_S] = 1_S c+ P_S (truncated modes, hard-core sector)", worst, 1e-14);
  }

  // 6. Silence is a polynomial on any truncated space.
  {
    const std::size_t nmax = 6;
    const SilenceAlgebra B(1, nmax, Normalisation::canonical);
    const double full = max_abs(B.silence_series(0, nmax) - B.silence({0}));
    double cut = 0;
    for (std::size_t D = 1; D < nmax; D++) {
      const Matrix S = B.silence_series(0, D);
      for (std::size_t n = 1; n <= nmax; n++) {
        const double want = (D % 2 ? -1.0 : 1.0) * static_cast<double>(n >= 1 ? choose(n - 1, D) : 0);
        cut = std::max(cut, std::fabs(S(n, n) - want));
      }
    }
    const HardCoreSector h(3);
    double hard = 0;
    for (std::size_t i = 1; i <= 3; i++) hard = std::max(hard, max_abs(h.annihilation(i) * h.creation(i) - h.silence({i})));
    s.check("P_0 = the finite normal-ordered series on a truncated mode; = C^T C in the hard-core sector; order-D series has diagonal (-1)^D C(n-1, D)",
            std::max({full, cut, hard}), 1e-12);
  }

  // 7. Guarded triggers and the conservation of probability.
  {
    bool dp_ok = true, metzler = true;
    const SilenceAlgebra dp(2, 4, Normalisation::doi_peliti), can(2, 4, Normalisation::canonical);
    for (const auto& S : std::vector<std::vector<std::size_t>>{{0}, {1}, {0, 1}})
      for (std::size_t beta = 0; beta < 2; beta++) {
        const Matrix L = dp.trigger(S, beta, 0.7);
        const auto col = column_sums(L);
        for (std::size_t j = 0; j < dp.dimension(); j++) {
          if (dp.occupation(j, beta) < dp.cutoff()) dp_ok = dp_ok && std::fabs(col[j]) < 1e-15;
          for (std::size_t i = 0; i < dp.dimension(); i++)
            if (i != j) metzler = metzler && L(i, j) >= 0;
        }
      }
    // Canonical: β = 1 ∉ S = {0}, at the state n = (0, 1) the column sums to λ(√2 − 1).
    const auto col = column_sums(can.trigger({0}, 1, 1.0));
    const double canonical_leak = col[can.stride(1)];
    // Hard-core: β ∈ S conserves; β ∉ S loses λ at states with S silent and β occupied.
    const HardCoreSector h(2);
    const Matrix in = 1.0 * ((h.creation(1) - Matrix::identity(4)) * h.silence({1})), out = 1.0 * ((h.creation(2) - Matrix::identity(4)) * h.silence({1}));
    const auto ci = column_sums(in), co = column_sums(out);
    const bool hard = *std::max_element(ci.begin(), ci.end()) == 0 && *std::min_element(ci.begin(), ci.end()) == 0 && co[2] == -1 && co[0] == 0;
    s.require("Doi-Peliti trigger conserves probability below the cutoff for any beta and is Metzler; canonical leaks sqrt 2 - 1; hard-core conserves only for beta in S",
              dp_ok && metzler && std::fabs(canonical_leak - (std::sqrt(2.0) - 1)) < 1e-15 && hard);
  }

  // 8. Hodge: the harmonic flow of a complex with one hollow triangle.
  {
    const auto K = morphe::topology::SimplicialComplex::from_facets({{0, 1, 2}, {2, 3}, {0, 3}});
    const auto H = physis::discretisation::hodge_laplacian(K.chain_complex(), 1);
    // Edges in order [0,1], [0,2], [0,3], [1,2], [2,3].
    std::vector<double> h(5);
    for (std::size_t i = 0; i < 5; i++) h[i] = H.vectors(i, 0);
    const double sign = h[0] > 0 ? 1 : -1, norm = std::sqrt(24.0);
    const std::vector<double> want{1, 2, -3, 1, 3};
    double shape = 0;
    for (std::size_t i = 0; i < 5; i++) shape = std::max(shape, std::fabs(sign * h[i] - want[i] / norm));
    const double hollow = sign * (h[1] + h[4] - h[2]), filled = sign * (h[0] + h[3] - h[1]);
    const double off_hollow = h[0] * h[0] + h[3] * h[3];
    s.require("beta_1 = 1; harmonic flow = (1, 2, -3, 1, 3)/sqrt 24, 1/12 of its weight on edges of the filled triangle alone; hollow loop projection 8/sqrt 24, filled 0",
              H.harmonic() == 1 && shape < 1e-12 && std::fabs(hollow - 8 / norm) < 1e-12 && std::fabs(filled) < 1e-12 && std::fabs(off_hollow - 1.0 / 12) < 1e-12);
  }

  // 9. Sheaf cohomology of a 3-cycle with R^2 stalks under three holonomies.
  {
    struct Case { calx::linalg::Rectangular O; morphe::topology::RatMatrix Q; std::size_t h0, h1; };
    const std::vector<Case> cases{{rect(1, 0, 0, 1), rat(1, 0, 0, 1, 1), 2, 2}, {rect(1, 0, 0, -1), rat(1, 0, 0, -1, 1), 1, 1},
                                  {rect(0.6, -0.8, 0.8, 0.6), rat(3, -4, 4, 3, 5), 0, 0}};
    bool ok = true;
    double erased = 0;
    for (const auto& c : cases) {
      const auto I = physis::discretisation::identity_map(2);
      const auto F = physis::discretisation::connection_sheaf(3, 2, {{0, 1, c.O, 1}, {1, 2, I, 1}, {2, 0, I, 1}});
      morphe::topology::CellularSheaf G;
      G.vertex_dims = {2, 2, 2};
      const auto one = rat(1, 0, 0, 1, 1);
      G.edges = {{0, 1, 2, c.Q, one}, {1, 2, 2, one, one}, {2, 0, 2, one, one}};
      const auto exact = morphe::topology::sheaf_cohomology(G);
      ok = ok && F.h0() == c.h0 && F.h1() == c.h1 && exact.dim_h0 == c.h0 && exact.dim_h1 == c.h1;
      if (c.h0 == 0) {
        const std::vector<double> x0{1, 0.5, -0.3, 0.8, 0.2, -1};
        const auto xt = F.diffuse(x0, 300);
        double n = 0;
        for (double v : xt) n += v * v;
        erased = std::sqrt(n);
      }
    }
    s.require("(dim H0, dim H1) = (2,2), (1,1), (0,0) for holonomy I, reflection, rotation (3/5, 4/5): physis = morphe's exact Q; H1 falls with H0", ok);
    s.check("the frustrated sheaf's diffusion erases its state (|x(300)|, rate 2 - 2 cos(theta/3) = 0.095): nothing is trapped", erased, 1e-9);
  }

  s.require("describe(): family language", SilenceAlgebra(1, 2, Normalisation::doi_peliti).describe().family == "language");
  return s.done();
}
