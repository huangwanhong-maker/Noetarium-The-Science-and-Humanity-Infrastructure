#pragma once
// Concept complexes: the counting of the knowledge boom, closure of interface labels around simplices, melonic
// Schwinger–Dyson growth, and the silence algebra of concept modes with its guarded triggers.
//
// Model. Chapter 63 of the monograph (Huang 2026, "Emerging Computing for Climate Changes") reads multidisciplinary
// synthesis through a coloured group field theory. What has a definite model is held here:
//
// - The knowledge boom (Theorem "Multidisciplinary Combinatorial Knowledge Order Boom"): M disciplines of k concepts
//   each, N = Mk; C₂₃ = C(N, 2) + C(N, 3) = C(N + 1, 3), siloed C_intra = M C(k + 1, 3), the cross-disciplinary
//   surplus C_cross = k³ C(M + 1, 3), of which k³ C(M, 3) span three disciplines, and η = 1 − (k² − 1)/(M²k² − 1).
//   knowledge_boom() evaluates the closed forms; knowledge_boom_by_enumeration() counts the pairs and triples of
//   coloured concepts one by one.
//
// - Gauge-closure pruning (Corollary "Simplicial Filtering", Claim 1): an interface label g_ab ∈ G on each edge of
//   the complete graph on d + 1 vertices, g_ba = g_ab⁻¹, closed when every triangle's holonomy g_ab g_bc g_ca is the
//   identity. flat_connections() counts the closed labellings by enumeration; on the filled simplex, which is simply
//   connected, they are the |G|^d pure gauges, a fraction |G|^{−C(d,2)} of the |G|^{C(d+1,2)} labellings.
//
// - Melonic growth (Corollary Claim 2; Theorem "Melonic Schwinger–Dyson Percolation Threshold"): the physical branch
//   u(g) of u = 1 + g u^{d+1}, u(0) = 1, whose series is Σ_p FC_{d+1}(p) g^p with the Fuss–Catalan numbers
//   FC_{d+1}(p) = C((d+1)p + 1, p)/((d+1)p + 1) (rooted melonic graphs; their enumeration is morphe's
//   coloured_graph check), radius g_c = d^d/(d+1)^{d+1} and u(g_c) = (d+1)/d. melonic_branch() solves for u by
//   bisection on [1, u_c], where the branch is the smaller root of a convex function.
//
// - The silence algebra (Definition "Extended Colored Linguistic Silence Algebra", Theorem "Non-Weyl Transcendence"):
//   K bosonic concept modes truncated at a cutoff n_max, numbered 0 … K−1, in one of two normalisations that both
//   satisfy [a, a†] = 1 below the cutoff: canonical (a†|n⟩ = √(n+1)|n+1⟩, a|n⟩ = √n|n−1⟩) or Doi–Peliti
//   (a†|n⟩ = |n+1⟩, a|n⟩ = n|n−1⟩, Doi 1976, Peliti 1985), in which the flat state ⟨1| = Σ_n ⟨n| is a left
//   eigenvector of a† and probability is conserved by generators of the form (a† − 1)·(…). The silence projector
//   P_{0,S} keeps the states with every mode of S empty; silence_series() is the normal-ordered series
//   Σ_{m≤D} (−1)^m/m! a†^m a^m of eq. (mode_silence), whose diagonal at occupation n is Σ_{m≤D} (−1)^m C(n, m) =
//   (−1)^D C(n − 1, D); trigger() is the guarded rule λ₀ (a_β† − 1) P_{0,S} of eq. (sil_trigger). Matrices act on
//   probability (or amplitude) columns: A(i, j) = ⟨i|A|j⟩, so a generator conserves probability when its columns sum
//   to zero.
//
// State and parameters: integers M, k, d; a finite group as a multiplication table; the coupling g; the number of
// modes, the cutoff and the normalisation. No noise. No integrator: bisection to the last bit for u(g).
//
// Limits. The counts count subsets; they do not say that any subset is a synthesis worth having. The group-field-
// theory reading of a discipline as a colour, and of coherence as melonicity, is the chapter's metaphor and is not
// modelled. The truncation makes every operator a polynomial in a and a† (they generate the whole matrix algebra of
// the truncated space), so the transcendence of silence holds only on the unbounded Fock space; the checks show
// where the cutoff enters. Dense matrices of dimension (n_max + 1)^K ≤ 1024.
//
// Checks: tests/check_concept_complexes.cpp.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::language {

using calx::linalg::Matrix;

// ---------------------------------------------------------------------------------------------------------------
// 1. The knowledge boom.

inline std::uint64_t choose(std::uint64_t n, std::uint64_t r) {
  if (r > n) return 0;
  std::uint64_t c = 1;
  for (std::uint64_t j = 1; j <= r; j++) c = c * (n - r + j) / j;
  return c;
}

inline double log_choose(double n, double r) { return std::lgamma(n + 1) - std::lgamma(r + 1) - std::lgamma(n - r + 1); }

struct BoomCounts {
  std::uint64_t concepts = 0, pairs = 0, triads = 0, total = 0, intra = 0, cross = 0, tri_disciplinary = 0;
  double ratio() const { return static_cast<double>(total) / static_cast<double>(concepts); }
  double cross_share() const { return static_cast<double>(cross) / static_cast<double>(total); }
};

// The theorem's closed forms.
inline BoomCounts knowledge_boom(std::uint64_t M, std::uint64_t k) {
  BoomCounts b;
  b.concepts = M * k;
  b.pairs = choose(b.concepts, 2), b.triads = choose(b.concepts, 3);
  b.total = choose(b.concepts + 1, 3);
  b.intra = M * choose(k + 1, 3);
  b.cross = k * k * k * choose(M + 1, 3);
  b.tri_disciplinary = k * k * k * choose(M, 3);
  return b;
}

// The same counts, concept by concept: concept i has colour i / k.
inline BoomCounts knowledge_boom_by_enumeration(std::uint64_t M, std::uint64_t k) {
  BoomCounts b;
  const std::uint64_t N = M * k;
  b.concepts = N;
  for (std::uint64_t i = 0; i < N; i++)
    for (std::uint64_t j = i + 1; j < N; j++) {
      b.pairs++;
      if (i / k == j / k) b.intra++;
      for (std::uint64_t l = j + 1; l < N; l++) {
        b.triads++;
        const std::uint64_t a = i / k, c = j / k, e = l / k;
        if (a == c && c == e) b.intra++;
        if (a != c && c != e && a != e) b.tri_disciplinary++;
      }
    }
  b.total = b.pairs + b.triads;
  b.cross = b.total - b.intra;
  return b;
}

// ---------------------------------------------------------------------------------------------------------------
// 2. Closure of interface labels on the complete graph.

struct FiniteGroup {
  std::size_t order = 0;
  std::vector<std::size_t> mul;  // mul[a * order + b] = ab
  std::size_t identity = 0;
  std::size_t times(std::size_t a, std::size_t b) const { return mul[a * order + b]; }
  std::size_t inverse(std::size_t a) const {
    for (std::size_t b = 0; b < order; b++)
      if (times(a, b) == identity) return b;
    throw std::logic_error("FiniteGroup: no inverse");
  }
};

inline FiniteGroup cyclic_group(std::size_t n) {
  FiniteGroup G{n, std::vector<std::size_t>(n * n), 0};
  for (std::size_t a = 0; a < n; a++)
    for (std::size_t b = 0; b < n; b++) G.mul[a * n + b] = (a + b) % n;
  return G;
}

// S₃ as the permutations of {0, 1, 2} in lexicographic order, composed (ab)(x) = a(b(x)).
inline FiniteGroup symmetric_group_3() {
  std::vector<std::vector<std::size_t>> p{{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
  FiniteGroup G{6, std::vector<std::size_t>(36), 0};
  for (std::size_t a = 0; a < 6; a++)
    for (std::size_t b = 0; b < 6; b++) {
      std::vector<std::size_t> c{p[a][p[b][0]], p[a][p[b][1]], p[a][p[b][2]]};
      for (std::size_t r = 0; r < 6; r++)
        if (p[r] == c) G.mul[a * 6 + b] = r;
    }
  return G;
}

// The labellings g_ab (a < b) of K_v's edges whose every triangle a < b < c closes: g_ab g_bc = g_ac.
inline std::uint64_t flat_connections(const FiniteGroup& G, std::size_t v) {
  std::vector<std::pair<std::size_t, std::size_t>> edges;
  for (std::size_t a = 0; a < v; a++)
    for (std::size_t b = a + 1; b < v; b++) edges.emplace_back(a, b);
  std::vector<std::size_t> label(edges.size(), 0);
  const auto at = [&](std::size_t a, std::size_t b) {
    std::size_t idx = 0;
    for (std::size_t x = 0; x < a; x++) idx += v - 1 - x;
    return label[idx + (b - a - 1)];
  };
  std::uint64_t flat = 0;
  while (true) {
    bool closed = true;
    for (std::size_t a = 0; a < v && closed; a++)
      for (std::size_t b = a + 1; b < v && closed; b++)
        for (std::size_t c = b + 1; c < v && closed; c++) closed = G.times(at(a, b), at(b, c)) == at(a, c);
    flat += closed;
    std::size_t i = 0;
    while (i < label.size() && ++label[i] == G.order) label[i] = 0, i++;
    if (i == label.size()) break;
  }
  return flat;
}

// ---------------------------------------------------------------------------------------------------------------
// 3. Melonic growth.

inline double critical_coupling(int d) { return std::pow(static_cast<double>(d), d) / std::pow(static_cast<double>(d + 1), d + 1); }
inline double critical_amplitude(int d) { return static_cast<double>(d + 1) / d; }

// FC_{d+1}(p) = C((d+1)p + 1, p)/((d+1)p + 1), exact while it fits.
inline std::uint64_t fuss_catalan(std::uint64_t p, std::uint64_t d) { return choose((d + 1) * p + 1, p) / ((d + 1) * p + 1); }
inline double log_fuss_catalan(double p, double d) { return log_choose((d + 1) * p + 1, p) - std::log((d + 1) * p + 1); }

// The physical branch of u = 1 + g u^{d+1} for 0 ≤ g ≤ g_c: the root in [1, u_c].
inline double melonic_branch(double g, int d) {
  const double gc = critical_coupling(d), uc = critical_amplitude(d);
  if (!(g >= 0) || g > gc * (1 + 1e-15)) throw std::invalid_argument("melonic_branch: 0 <= g <= g_c");
  const auto f = [&](double u) { return 1 + g * std::pow(u, d + 1) - u; };
  double lo = 1, hi = uc;
  for (int it = 0; it < 200 && hi - lo > 0; it++) {
    const double mid = 0.5 * (lo + hi);
    if (mid == lo || mid == hi) break;
    (f(mid) > 0 ? lo : hi) = mid;
  }
  return 0.5 * (lo + hi);
}

// ---------------------------------------------------------------------------------------------------------------
// 4. The silence algebra of truncated concept modes.

enum class Normalisation { canonical, doi_peliti };

class SilenceAlgebra {
 public:
  SilenceAlgebra(std::size_t modes, std::size_t cutoff, Normalisation norm) : K_(modes), nmax_(cutoff), norm_(norm) {
    dim_ = 1;
    for (std::size_t a = 0; a < K_; a++) dim_ *= nmax_ + 1;
    if (K_ < 1 || nmax_ < 1 || dim_ > 1024) throw std::invalid_argument("SilenceAlgebra: (cutoff + 1)^modes must lie in [2, 1024]");
  }

  std::size_t dimension() const { return dim_; }
  std::size_t modes() const { return K_; }
  std::size_t cutoff() const { return nmax_; }

  std::size_t stride(std::size_t alpha) const {
    std::size_t s = 1;
    for (std::size_t a = 0; a < alpha; a++) s *= nmax_ + 1;
    return s;
  }
  std::size_t occupation(std::size_t state, std::size_t alpha) const { return (state / stride(alpha)) % (nmax_ + 1); }

  Matrix creation(std::size_t alpha) const {
    check(alpha);
    Matrix A(dim_);
    for (std::size_t j = 0; j < dim_; j++) {
      const std::size_t n = occupation(j, alpha);
      if (n < nmax_) A(j + stride(alpha), j) = norm_ == Normalisation::canonical ? std::sqrt(n + 1.0) : 1.0;
    }
    return A;
  }

  Matrix annihilation(std::size_t alpha) const {
    check(alpha);
    Matrix A(dim_);
    for (std::size_t j = 0; j < dim_; j++) {
      const std::size_t n = occupation(j, alpha);
      if (n > 0) A(j - stride(alpha), j) = norm_ == Normalisation::canonical ? std::sqrt(static_cast<double>(n)) : static_cast<double>(n);
    }
    return A;
  }

  // P_{0,S}: the diagonal projector onto the states with every mode of S empty.
  Matrix silence(const std::vector<std::size_t>& S) const {
    Matrix P(dim_);
    for (std::size_t j = 0; j < dim_; j++) {
      bool quiet = true;
      for (auto a : S) quiet = quiet && (check(a), occupation(j, a) == 0);
      P(j, j) = quiet ? 1 : 0;
    }
    return P;
  }

  // Σ_{m=0}^{order} (−1)^m/m! (a†)^m a^m for the mode alpha, by repeated products.
  Matrix silence_series(std::size_t alpha, std::size_t order) const {
    const Matrix c = creation(alpha), a = annihilation(alpha);
    Matrix sum = Matrix::identity(dim_), up = Matrix::identity(dim_), down = Matrix::identity(dim_);
    double factorial = 1;
    for (std::size_t m = 1; m <= order; m++) {
      up = up * c, down = down * a, factorial *= static_cast<double>(m);
      sum = sum + ((m % 2 ? -1.0 : 1.0) / factorial) * (up * down);
    }
    return sum;
  }

  // λ₀ (a_β† − 1) P_{0,S}.
  Matrix trigger(const std::vector<std::size_t>& S, std::size_t beta, double rate) const {
    return rate * ((creation(beta) - Matrix::identity(dim_)) * silence(S));
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "language", d.substrate = "concept modes with silence projectors and guarded triggers (a model; no material substrate)";
    d.accepts = {tasks::Kind::phenomenon};
    d.outputs = {{"occupation probabilities of the truncated concept modes", "1"}};
    d.model = "bosonic modes truncated at a cutoff, canonical or Doi–Peliti, with P_{0,S} and lambda (a+ - 1) P_{0,S} (Huang 2026, ch. 63)";
    d.limits = {"a truncated Fock space, on which silence is a polynomial in a and a+", "rates and modes declared, not measured",
                "no claim about what disciplines or audits do"};
    return d;
  }

 private:
  void check(std::size_t alpha) const {
    if (alpha >= K_) throw std::invalid_argument("SilenceAlgebra: no such mode");
  }
  std::size_t K_, nmax_, dim_;
  Normalisation norm_;
};

// Column sums of a generator (zero for every column when probability is conserved).
inline std::vector<double> column_sums(const Matrix& L) {
  std::vector<double> s(L.n, 0.0);
  for (std::size_t i = 0; i < L.n; i++)
    for (std::size_t j = 0; j < L.n; j++) s[j] += L(i, j);
  return s;
}

}  // namespace physical_computing::language
