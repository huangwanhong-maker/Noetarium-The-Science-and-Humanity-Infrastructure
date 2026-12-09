// Checks of the commutative collapse, tensor-product binding and the pregroup grammar (grammar.hpp).
//
// - The symmetriser built from the n! permutations is an orthogonal projector whose trace equals the number of
//   sorted words (multisets) counted by enumeration and Pólya's (1/n!) Σ_σ d^{cycles(σ)}, for five (d, n); its kernel
//   has dimension dⁿ − C(n+d−1, n).
// - ρ(d, n) equals (n+1)/2ⁿ at d = 2 exactly; the chapter's bound holds on 2 ≤ d ≤ 60, 1 ≤ n ≤ 40; ρ(1000, 10) =
//   2.882e-7 (the chapter's 2.88e-7, to its three figures); ρ·n! → 1 when d ≫ n². At fixed d the decay is geometric,
//   ρ(d, n+1)/ρ(d, n) → 1/d, not super-exponential as the theorem's Claim 1 says.
// - The symmetriser annihilates |c₁c₂⟩ − |c₂c₁⟩, and a symmetric observable ΠAΠ cannot tell the two orders apart.
// - Headed trees over V = 2 fillers number 2^{n−1} Vⁿ Cat(n−1) for n ≤ 5 (by enumeration), their encodings are
//   distinct and decode() inverts them.
// - The dense images of all 74 trees with n ≤ 3 are orthonormal (Gram matrix = 1 exactly, within each grade), and
//   unbinding a slot with its role path returns its filler with weight 1 and with any other path weight 0.
// - Claim 3 holds for ordered trees; but the Definition writes Merge_L(α, β) = ⟨α, {α, β}⟩ = Merge_R(β, α), and the
//   encoding sends these two expressions of one object to orthogonal vectors (likewise Merge_L(T, T), Merge_R(T, T)).
// - In Smolensky's superposed binding the head is lost: Merge_L(T₁, T₂) and Merge_R(T₁, T₂) have one image, there are
//   Vⁿ Cat(n−1) distinct images among the 2^{n−1} Vⁿ Cat(n−1) trees, distinct trees are not orthogonal, and unbinding
//   by role path still recovers every filler.
// - The interval dynamic programme agrees with exhaustive contraction on 4000 strings (2000 built reducible, half of
//   them then perturbed, and 2000 random), and each reduction it returns is a valid non-crossing matching.
// - John loves Mary (n · n^r s n^l · n) reduces to s and loves John Mary does not; a^l a ≤ 1 while a a^l does not
//   contract. Both orders of "warming accelerates release" are well typed, so typing does not carry the polarity;
//   contraction along the reduction equals Σ a_i V_{ikj} b_j and swaps the polarity, unless V is symmetric.

#include <physical_computing/language/grammar.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <set>
#include <vector>

using namespace physical_computing::language;

namespace {

double dot(const std::vector<double>& a, const std::vector<double>& b) {
  double s = 0;
  for (std::size_t i = 0; i < a.size(); i++) s += a[i] * b[i];
  return s;
}

std::size_t catalan(std::size_t m) {
  std::size_t c = 1;
  for (std::size_t k = 0; k < m; k++) c = c * 2 * (2 * k + 1) / (k + 2);
  return c;
}

// Whether r is a valid contraction-only reduction of t to target.
bool valid(const std::vector<SimpleType>& t, const Reduction& r, SimpleType target) {
  if (r.head >= t.size() || !(t[r.head] == target) || 2 * r.pairs.size() + 1 != t.size()) return false;
  std::vector<int> used(t.size(), 0);
  used[r.head] = 1;
  for (auto [i, k] : r.pairs) {
    if (i >= k || k >= t.size() || used[i] || used[k] || !contracts(t[i], t[k])) return false;
    used[i] = used[k] = 1;
    if (r.head > i && r.head < k) return false;
    for (auto [a, b] : r.pairs)
      if ((a > i && a < k) != (b > i && b < k)) return false;
  }
  return true;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // 1. The symmetriser.
  {
    bool ok = true;
    double worst = 0;
    for (auto [d, n] : {std::pair<std::size_t, std::size_t>{2, 2}, {2, 5}, {3, 3}, {3, 4}, {4, 3}}) {
      const Matrix P = symmetriser(d, n);
      const Matrix PP = P * P;
      for (std::size_t i = 0; i < P.n; i++)
        for (std::size_t j = 0; j < P.n; j++) worst = std::max({worst, std::fabs(PP(i, j) - P(i, j)), std::fabs(P(i, j) - P(j, i))});
      double tr = 0;
      for (std::size_t i = 0; i < P.n; i++) tr += P(i, i);
      // Sorted words, by enumeration.
      std::size_t sorted = 0, N = P.n;
      for (std::size_t idx = 0; idx < N; idx++) {
        std::size_t r = idx, prev = d;
        bool nonincreasing = true;
        for (std::size_t k = 0; k < n; k++) {
          const std::size_t digit = r % d;
          r /= d;
          if (digit > prev) nonincreasing = false;
          prev = digit;
        }
        sorted += nonincreasing;
      }
      // Pólya: (1/n!) Σ_σ d^{cycles(σ)}.
      std::vector<std::size_t> perm(n);
      std::iota(perm.begin(), perm.end(), std::size_t{0});
      double polya = 0, count = 0;
      do {
        std::vector<int> seen(n, 0);
        std::size_t cycles = 0;
        for (std::size_t i = 0; i < n; i++)
          if (!seen[i]) {
            cycles++;
            for (std::size_t j = i; !seen[j]; j = perm[j]) seen[j] = 1;
          }
        polya += std::pow(static_cast<double>(d), static_cast<double>(cycles)), count += 1;
      } while (std::next_permutation(perm.begin(), perm.end()));
      polya /= count;
      ok = ok && std::fabs(tr - multisets(d, n)) < 1e-9 && static_cast<double>(sorted) == multisets(d, n) && std::fabs(polya - multisets(d, n)) < 1e-9;
      ok = ok && std::fabs((static_cast<double>(N) - tr) - (std::pow(static_cast<double>(d), static_cast<double>(n)) - multisets(d, n))) < 1e-9;
    }
    s.check("symmetriser idempotent and symmetric for (d, n) = (2,2), (2,5), (3,3), (3,4), (4,3)", worst, 1e-15);
    s.require("its rank = sorted words = Polya's count = C(n+d-1, n); kernel dimension d^n - C(n+d-1, n)", ok);
  }

  // 2. The surviving fraction.
  {
    double worst = 0;
    bool bound = true, monotone = true;
    for (std::size_t n = 1; n <= 60; n++) worst = std::max(worst, std::fabs(survival_ratio(2, n) / ((n + 1.0) / std::pow(2.0, static_cast<double>(n))) - 1));
    for (std::size_t d = 2; d <= 60; d++)
      for (std::size_t n = 1; n <= 40; n++) {
        bound = bound && survival_ratio(d, n) <= survival_bound(d, n) * (1 + 1e-13);
        monotone = monotone && survival_ratio(d, n + 1) <= survival_ratio(d, n);
      }
    const double r = survival_ratio(1000, 10), f10 = 3628800.0;
    s.check("rho(2, n) = (n+1)/2^n for n <= 60 (relative)", worst, 1e-14);
    s.require("the chapter's bound and monotone decrease hold on 2 <= d <= 60, 1 <= n <= 40", bound && monotone);
    s.check("rho(1000, 10) against the chapter's 2.88e-7 (relative; three figures); rho > 1/10! by the factor 1.0459",
            std::fabs(r / 2.88e-7 - 1), 2e-3);
    // At fixed d the step ratio tends to 1/d: geometric decay. When d >> n^2, rho n! -> 1.
    const double step = survival_ratio(5, 101) / survival_ratio(5, 100);
    s.require("at fixed d = 5 the step ratio is (n+d)/((n+1)d) = 0.2079 at n = 100 (-> 1/d: geometric, not super-exponential); rho(1e8, 10) 10! = 1 + 4.5e-7",
              std::fabs(step - 105.0 / 505.0) < 1e-12 && std::fabs(step - 0.2) < 0.01 && std::fabs(survival_ratio(100000000, 10) * f10 - 1 - 4.5e-7) < 1e-12);
  }

  // 3. Blindness of symmetric observables to order.
  {
    const std::size_t d = 3;
    const Matrix P = symmetriser(d, 2);
    calx::random::Stream rng(2026, 12, 10, 621);
    Matrix A(9);
    for (auto& v : A.a) v = rng.normal();
    const Matrix B = P * A * P;
    const std::size_t i12 = 0 * d + 1, i21 = 1 * d + 0;
    double antisym = 0, applied = 0;
    for (std::size_t r = 0; r < 9; r++) {
      antisym = std::max(antisym, std::fabs(P(r, i12) - P(r, i21)));
      applied = std::max(applied, std::fabs(B(r, i12) - B(r, i21)));
    }
    s.check("Pi(|c1 c2> - |c2 c1>) = 0 and a symmetric observable gives B|Delta> = 0, <12|B|12> = <21|B|21>",
            std::max({antisym, applied, std::fabs(B(i12, i12) - B(i21, i21))}), 1e-15);
  }

  // 4. Headed trees: counts, injectivity, inverse.
  {
    bool ok = true;
    for (std::size_t n = 1; n <= 5; n++) {
      const auto trees = all_trees(n, 2);
      const std::size_t want = (std::size_t{1} << (n - 1)) * (std::size_t{1} << n) * catalan(n - 1);
      std::set<std::vector<Slot>> images;
      for (const auto& t : trees) {
        const auto e = encode(t);
        images.insert(e);
        ok = ok && same_tree(decode(e), t);
      }
      ok = ok && trees.size() == want && images.size() == want;
    }
    s.require("headed trees number 2^(n-1) V^n Cat(n-1) (2, 8, 64, 640, 7168); encodings distinct; decode(encode(T)) = T", ok);
  }

  // 5. Orthonormality and unbinding (dense vectors, n <= 3, depth 2).
  {
    double gram = 0, unbinding = 0;
    for (std::size_t n = 1; n <= 3; n++) {
      const auto trees = all_trees(n, 2);
      std::vector<std::vector<double>> v;
      for (const auto& t : trees) v.push_back(dense(encode(t), 2, 2));
      for (std::size_t a = 0; a < v.size(); a++)
        for (std::size_t b = 0; b < v.size(); b++) gram = std::max(gram, std::fabs(dot(v[a], v[b]) - (a == b ? 1.0 : 0.0)));
      const std::vector<std::vector<int>> paths{{}, {0}, {1}, {0, 0}, {0, 1}, {1, 0}, {1, 1}};
      for (std::size_t a = 0; a < trees.size(); a++) {
        const auto e = encode(trees[a]);
        for (std::size_t k = 0; k < n; k++)
          for (const auto& pi : paths) {
            const auto w = unbind(v[a], n, 2, 2, k, pi);
            for (int f = 0; f < 2; f++) unbinding = std::max(unbinding, std::fabs(w[static_cast<std::size_t>(f)] - (pi == e[k].path && f == e[k].filler ? 1.0 : 0.0)));
          }
      }
    }
    s.check("Gram matrix of the 74 trees with n <= 3 is the identity; unbinding by role path gives weight 1 to the filler, 0 elsewhere",
            std::max(gram, unbinding), 0.0);
  }

  // 6. Claim 3, and the encoding on the Definition's set-Merge objects.
  {
    bool claim3 = true;
    double set_merge = 0;
    for (std::size_t n1 = 1; n1 <= 2; n1++)
      for (std::size_t n2 = 1; n1 + n2 <= 3; n2++)
        for (const auto& a : all_trees(n1, 2))
          for (const auto& b : all_trees(n2, 2)) {
            const auto L = dense(encode(merge_left(a, b)), 2, 2), R = dense(encode(merge_right(a, b)), 2, 2), Lswap = dense(encode(merge_left(b, a)), 2, 2);
            if (!same_tree(a, b)) claim3 = claim3 && dot(L, R) == 0 && dot(L, Lswap) == 0;
            // <a, {a, b}> written as Merge_L(a, b) and as Merge_R(b, a): one object, two orthogonal images.
            set_merge = std::max(set_merge, std::fabs(dot(L, dense(encode(merge_right(b, a)), 2, 2))));
            if (same_tree(a, b)) set_merge = std::max(set_merge, std::fabs(dot(L, R)));
          }
    s.require("Claim 3: Merge_L(T1, T2), Merge_R(T1, T2), Merge_L(T2, T1) orthogonal for T1 != T2 (n <= 3)", claim3);
    s.require("Merge_L(a, b) and Merge_R(b, a), one object <a, {a, b}> of the Definition, have orthogonal images: E is not a function of set-Merge objects",
              set_merge == 0 && [] {
                const auto w = leaf(0);
                return dot(dense(encode(merge_left(w, w)), 2, 1), dense(encode(merge_right(w, w)), 2, 1)) == 0;
              }());
  }

  // 7. Smolensky's superposed binding loses the head.
  {
    bool lost = true;
    for (std::size_t n1 = 1; n1 <= 3; n1++)
      for (std::size_t n2 = 1; n1 + n2 <= 4; n2++)
        for (const auto& a : all_trees(n1, 2))
          for (const auto& b : all_trees(n2, 2)) lost = lost && superposed(encode(merge_left(a, b)), 2, 3) == superposed(encode(merge_right(a, b)), 2, 3);
    std::set<std::vector<double>> distinct;
    double overlap = 0, unbinding = 0;
    const auto trees = all_trees(4, 2);
    std::vector<std::vector<double>> v;
    for (const auto& t : trees) {
      const auto e = encode(t);
      v.push_back(superposed(e, 2, 3));
      distinct.insert(v.back());
      for (const auto& sl : e) unbinding = std::max(unbinding, std::fabs(v.back()[static_cast<std::size_t>(sl.filler) * 15 + path_index(sl.path)] - 1));
    }
    for (std::size_t a = 0; a < v.size(); a++)
      for (std::size_t b = a + 1; b < v.size(); b++)
        if (v[a] != v[b]) overlap = std::max(overlap, dot(v[a], v[b]) / std::sqrt(dot(v[a], v[a]) * dot(v[b], v[b])));
    s.require("superposed binding: Merge_L and Merge_R share an image (n <= 4); 80 distinct images among 640 trees; overlaps up to 3/4; roles still unbind",
              lost && distinct.size() == 16 * catalan(3) && std::fabs(overlap - 0.75) < 1e-15 && unbinding == 0);
  }

  // 8. The pregroup reducer against exhaustive contraction.
  {
    calx::random::Stream rng(2026, 12, 10, 622);
    const SimpleType sent{1, 0};
    std::size_t positive = 0, negative = 0, disagree = 0, invalid = 0;
    for (int trial = 0; trial < 4000; trial++) {
      std::vector<SimpleType> t;
      if (trial < 2000) {
        t = {sent};
        const std::size_t pairs = rng.below(5);
        for (std::size_t p = 0; p < pairs; p++) {
          const SimpleType a{static_cast<int>(rng.below(2)), static_cast<int>(rng.below(5)) - 2};
          const auto at = static_cast<std::ptrdiff_t>(rng.below(t.size() + 1));
          t.insert(t.begin() + at, {a, SimpleType{a.base, a.z + 1}});
        }
        if (trial % 2) t[rng.below(t.size())].z += rng.below(2) ? 1 : -1;
      } else {
        const std::size_t len = 1 + rng.below(9);
        for (std::size_t k = 0; k < len; k++) t.push_back({static_cast<int>(rng.below(2)), static_cast<int>(rng.below(5)) - 2});
      }
      const auto r = reduce(t, sent);
      const bool brute = reduces_by_search(t, {sent});
      disagree += r.has_value() != brute;
      disagree += reduces_to_unit(t) != reduces_by_search(t, {});
      if (r) invalid += !valid(t, *r, sent);
      (brute ? positive : negative)++;
    }
    s.require("interval DP agrees with exhaustive contraction on 4000 strings (both to s and to 1); every returned reduction valid; >= 500 of each answer",
              disagree == 0 && invalid == 0 && positive >= 500 && negative >= 500);
  }

  // 9. Examples, and meanings contracted along the reduction.
  {
    const SimpleType n{0, 0}, nr{0, 1}, nl{0, -1}, sent{1, 0};
    const bool john = reduce({n, nr, sent, nl, n}, sent).has_value();
    const bool loves_first = reduce({nr, sent, nl, n, n}, sent).has_value();
    const bool adjoints = reduces_to_unit({nl, n}) && !reduces_to_unit({n, nl});
    s.require("John loves Mary reduces to s; loves John Mary does not; a^l a <= 1 while a a^l does not contract", john && !loves_first && adjoints);

    calx::random::Stream rng(2026, 12, 10, 623);
    const CompositionalModel model({2, 2});
    const std::vector<double> a{0.8, 0.2}, b{0.1, 0.9};
    std::vector<double> V(8);
    for (auto& x : V) x = rng.normal();
    const Word warming{{n}, a}, release{{n}, b}, verb{{nr, sent, nl}, V};
    const auto m1 = model.meaning({warming, verb, release}, sent), m2 = model.meaning({release, verb, warming}, sent);
    double closed = 0, polarity = 0;
    for (std::size_t k = 0; k < 2; k++) {
      double e1 = 0, e2 = 0;
      for (std::size_t i = 0; i < 2; i++)
        for (std::size_t j = 0; j < 2; j++) e1 += a[i] * V[(i * 2 + k) * 2 + j] * b[j], e2 += b[i] * V[(i * 2 + k) * 2 + j] * a[j];
      closed = std::max({closed, std::fabs((*m1)[k] - e1), std::fabs((*m2)[k] - e2)});
      polarity = std::max(polarity, std::fabs((*m1)[k] - (*m2)[k]));
    }
    std::vector<double> Vs(8);
    for (std::size_t i = 0; i < 2; i++)
      for (std::size_t k = 0; k < 2; k++)
        for (std::size_t j = 0; j < 2; j++) Vs[(i * 2 + k) * 2 + j] = 0.5 * (V[(i * 2 + k) * 2 + j] + V[(j * 2 + k) * 2 + i]);
    const Word sym{{nr, sent, nl}, Vs};
    const auto s1 = model.meaning({warming, sym, release}, sent), s2 = model.meaning({release, sym, warming}, sent);
    const double symmetric = std::max(std::fabs((*s1)[0] - (*s2)[0]), std::fabs((*s1)[1] - (*s2)[1]));
    s.check("contraction along the reduction equals sum a_i V_ikj b_j for both orders", closed, 1e-15);
    s.require("both orders are typed s; their meanings differ for a generic verb tensor and coincide for a symmetric one",
              m1 && m2 && polarity > 0.05 && symmetric < 1e-15 && model.describe().family == "language");
  }

  return s.done();
}
