#pragma once
// Compositional syntax: the commutative collapse of word order, tensor-product binding of headed Merge trees, and a
// free pregroup grammar whose reductions contract word meanings.
//
// Model. Three finite constructions that chapter 62 of the monograph (Huang 2026, "Emerging Computing for Climate
// Changes", Definition "Minimalist Lexical Merge Algebra", Lemma "Resource-Sensitive Tensor Binding Faithfulness",
// Theorem "Bag-of-Words Compositional Collapse") states about language:
//
// - The symmetriser Π⁽ⁿ⁾ = (1/n!) Σ_σ U_σ on the n-th tensor power of a d-dimensional lexical space (U_σ permutes the
//   factors). Its rank is the number of multisets C(n+d−1, n); the surviving fraction is
//   ρ(d, n) = C(n+d−1, n)/dⁿ = (1/n!) Π_{j<n} (1 + j/d) ≤ (1/n!)(1 + (n−1)/d)ⁿ.
//   symmetriser() builds Π⁽ⁿ⁾ entry by entry from the permutations, so that its rank can be held to the count.
//
// - Headed binary Merge trees over V fillers, encoded as the chapter's eqs. (tree_base), (tree_mergeL),
//   (tree_mergeR): a leaf is |w⟩ ⊗ |∅⟩; Merge_L(T₁, T₂) = (E(T₁) ◁ L) ⊗ (E(T₂) ◁ R) and Merge_R(T₁, T₂) =
//   (E(T₂) ◁ R) ⊗ (E(T₁) ◁ L), where ◁ r appends the role r to the path of every leaf. A tree's image is a product
//   of slots, each a filler with a role path, so it is one basis vector of a space of dimension (V(2^{D+1} − 1))ⁿ for
//   depth at most D. encode() returns the slots, decode() inverts them, dense() writes the vector, and
//   superposed() writes Smolensky's (1990) original binding Σ_k |w_k⟩ ⊗ |π_k⟩, in which the leaves are added in one
//   space rather than tensored in order.
//
// - A free pregroup (Lambek 1999) on basic types, a simple type being a^{(z)} with z ∈ ℤ (z = −1 the left adjoint
//   a^l, z = +1 the right adjoint a^r), with the contraction a^{(z)} a^{(z+1)} ≤ 1. By Lambek's switching lemma a
//   string reduces to a simple type exactly when it does so by contractions alone, which is a non-crossing matching
//   of contracting pairs with the target left unmatched; reduce() finds one by dynamic programming over intervals
//   (O(n³)), and reduces_by_search() decides the same question by applying contractions in every order, so that the
//   two can be compared. CompositionalModel contracts the words' tensors along the matching (the categorical
//   compositional model of Coecke, Sadrzadeh and Clark 2010), with real orthonormal bases so that a^{(z)} and
//   a^{(z±1)} pair by the Euclidean inner product.
//
// State and parameters: the lexical dimension d and length n; trees as shared nodes with a filler or a head side;
// basic types as integers with a dimension each. No noise, no integrator: every result is exact up to rounding in a
// sum of at most a few thousand products.
//
// Limits. These are statements about vector spaces and strings. They model no physical carrier of language and
// estimate nothing about corpora: the dimension counts say how many ordered distinctions a symmetric representation
// cannot hold, not how many readers or classifiers lose. The pregroup is free (no partial order of basic types);
// meanings are contracted for one reduction, chosen leftmost by the dynamic programme. The pregroup reducer is
// general and is provisional here: to move to morphe's formal grammars.
//
// Checks: tests/check_grammar.cpp.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::language {

using calx::linalg::Matrix;

// ---------------------------------------------------------------------------------------------------------------
// 1. The commutative collapse.

// C(n + d − 1, n), the number of multisets of size n from d kinds (exact for results below 2⁵³).
inline double multisets(std::size_t d, std::size_t n) {
  double c = 1;
  for (std::size_t j = 0; j < n; j++) c = c * static_cast<double>(d + j) / static_cast<double>(j + 1);
  return c;
}

// ρ(d, n) = C(n+d−1, n)/dⁿ, as the product (1/n!) Π_{j<n} (1 + j/d).
inline double survival_ratio(std::size_t d, std::size_t n) {
  double r = 1;
  for (std::size_t j = 0; j < n; j++) r *= static_cast<double>(d + j) / (static_cast<double>(d) * static_cast<double>(j + 1));
  return r;
}

// The chapter's bound (1/n!)(1 + (n − 1)/d)ⁿ.
inline double survival_bound(std::size_t d, std::size_t n) {
  double f = 1;
  for (std::size_t j = 2; j <= n; j++) f *= static_cast<double>(j);
  const double base = 1 + (static_cast<double>(n) - 1) / static_cast<double>(d);
  return std::pow(base, static_cast<double>(n)) / f;
}

// Π⁽ⁿ⁾ = (1/n!) Σ_σ U_σ on (ℝ^d)^{⊗n}, with U_σ |w₁ … w_n⟩ = |w_{σ⁻¹(1)} … w_{σ⁻¹(n)}⟩ (the chapter's eq. symmetrizer).
// Index of a word: Σ_k w_k d^{n−1−k}.
inline Matrix symmetriser(std::size_t d, std::size_t n) {
  std::size_t N = 1;
  for (std::size_t k = 0; k < n; k++) N *= d;
  if (d < 1 || n < 1 || N > 1024) throw std::invalid_argument("symmetriser: d^n must lie in [1, 1024]");
  Matrix P(N);
  std::vector<std::size_t> perm(n), w(n), u(n);
  std::iota(perm.begin(), perm.end(), std::size_t{0});
  double count = 0;
  do {
    count += 1;
    for (std::size_t idx = 0; idx < N; idx++) {
      std::size_t r = idx;
      for (std::size_t k = n; k-- > 0;) w[k] = r % d, r /= d;
      for (std::size_t k = 0; k < n; k++) u[perm[k]] = w[k];
      std::size_t jdx = 0;
      for (std::size_t k = 0; k < n; k++) jdx = jdx * d + u[k];
      P(jdx, idx) += 1;
    }
  } while (std::next_permutation(perm.begin(), perm.end()));
  return (1 / count) * P;
}

// ---------------------------------------------------------------------------------------------------------------
// 2. Headed Merge trees and their tensor-product binding.

struct MergeTree;
using Tree = std::shared_ptr<const MergeTree>;

// A leaf (filler ≥ 0), or Merge_L(first, second) (head_left) or Merge_R(first, second), the chapter's
// eq. (directed_merge) read as an ordered pair with a head side.
struct MergeTree {
  int filler = -1;
  bool head_left = true;
  Tree first, second;
  std::size_t leaves = 1;
};

inline Tree leaf(int w) {
  if (w < 0) throw std::invalid_argument("leaf: fillers are numbered from 0");
  auto t = std::make_shared<MergeTree>();
  t->filler = w;
  return t;
}

inline Tree merge(bool head_left, Tree a, Tree b) {
  auto t = std::make_shared<MergeTree>();
  t->head_left = head_left, t->first = std::move(a), t->second = std::move(b);
  t->leaves = t->first->leaves + t->second->leaves;
  return t;
}
inline Tree merge_left(Tree a, Tree b) { return merge(true, std::move(a), std::move(b)); }
inline Tree merge_right(Tree a, Tree b) { return merge(false, std::move(a), std::move(b)); }

// Structural equality of ordered headed trees.
inline bool same_tree(const Tree& a, const Tree& b) {
  if (a->filler >= 0 || b->filler >= 0) return a->filler == b->filler;
  return a->head_left == b->head_left && same_tree(a->first, b->first) && same_tree(a->second, b->second);
}

// A tensor slot: a filler and its role path read from the leaf to the root (0 = L, 1 = R).
struct Slot {
  int filler;
  std::vector<int> path;
  bool operator==(const Slot&) const = default;
  auto operator<=>(const Slot&) const = default;
};

inline std::vector<Slot> encode(const Tree& t) {
  if (t->filler >= 0) return {Slot{t->filler, {}}};
  auto a = encode(t->first), b = encode(t->second);
  for (auto& s : a) s.path.push_back(0);
  for (auto& s : b) s.path.push_back(1);
  std::vector<Slot> out;
  if (t->head_left) out = a, out.insert(out.end(), b.begin(), b.end());
  else out = b, out.insert(out.end(), a.begin(), a.end());
  return out;
}

// The inverse of encode(): the first slot's last role names the head side, and the head block is the longest prefix
// sharing it. Throws on slots that are not the image of a tree.
inline Tree decode(std::vector<Slot> slots) {
  if (slots.empty()) throw std::invalid_argument("decode: no slots");
  if (slots.size() == 1 && slots[0].path.empty()) return leaf(slots[0].filler);
  for (const auto& s : slots)
    if (s.path.empty()) throw std::invalid_argument("decode: a leaf beside other leaves");
  const int head_role = slots[0].path.back();
  std::size_t split = 0;
  while (split < slots.size() && slots[split].path.back() == head_role) split++;
  if (split == slots.size()) throw std::invalid_argument("decode: no complement");
  for (std::size_t k = split; k < slots.size(); k++)
    if (slots[k].path.back() == head_role) throw std::invalid_argument("decode: roles interleaved");
  std::vector<Slot> head(slots.begin(), slots.begin() + static_cast<std::ptrdiff_t>(split)), rest(slots.begin() + static_cast<std::ptrdiff_t>(split), slots.end());
  for (auto& s : head) s.path.pop_back();
  for (auto& s : rest) s.path.pop_back();
  Tree h = decode(head), c = decode(rest);
  return head_role == 0 ? merge_left(h, c) : merge_right(c, h);
}

// Every headed tree with n leaves over fillers 0 … V−1, in a fixed order.
inline std::vector<Tree> all_trees(std::size_t n, int V) {
  std::vector<std::vector<Tree>> by(n + 1);
  for (int w = 0; w < V; w++) by[1].push_back(leaf(w));
  for (std::size_t m = 2; m <= n; m++)
    for (std::size_t k = 1; k < m; k++)
      for (const auto& a : by[k])
        for (const auto& b : by[m - k]) by[m].push_back(merge_left(a, b)), by[m].push_back(merge_right(a, b));
  return by[n];
}

// Index of a role path among paths of length at most D: offset 2^ℓ − 1, then the path read as binary.
inline std::size_t path_index(const std::vector<int>& p) {
  std::size_t v = 0;
  for (int r : p) v = 2 * v + static_cast<std::size_t>(r);
  return ((std::size_t{1} << p.size()) - 1) + v;
}
inline std::size_t slot_dimension(int V, std::size_t D) { return static_cast<std::size_t>(V) * ((std::size_t{1} << (D + 1)) - 1); }

// The product vector ⊗_k (|w_k⟩ ⊗ |π_k⟩) in (ℝ^V ⊗ ⊕_{ℓ≤D} (ℝ²)^{⊗ℓ})^{⊗n}, slot 0 most significant.
inline std::vector<double> dense(const std::vector<Slot>& slots, int V, std::size_t D) {
  const std::size_t S = slot_dimension(V, D), R = S / static_cast<std::size_t>(V);
  std::size_t N = 1;
  for (std::size_t k = 0; k < slots.size(); k++) N *= S;
  std::vector<double> v(N, 0.0);
  std::size_t idx = 0;
  for (const auto& s : slots) {
    if (s.path.size() > D || s.filler >= V) throw std::invalid_argument("dense: a slot beyond the space");
    idx = idx * S + static_cast<std::size_t>(s.filler) * R + path_index(s.path);
  }
  v[idx] = 1;
  return v;
}

// For each filler w, ‖(⟨w| ⊗ ⟨π|)_k v‖²: the weight that unbinding slot k with the role path π gives to w (the
// chapter's Claim 2).
inline std::vector<double> unbind(const std::vector<double>& v, std::size_t n, int V, std::size_t D, std::size_t k, const std::vector<int>& pi) {
  const std::size_t S = slot_dimension(V, D), R = S / static_cast<std::size_t>(V);
  std::size_t stride = 1;
  for (std::size_t j = k + 1; j < n; j++) stride *= S;
  std::vector<double> weight(static_cast<std::size_t>(V), 0.0);
  for (std::size_t idx = 0; idx < v.size(); idx++) {
    const std::size_t local = (idx / stride) % S;
    if (local % R != path_index(pi)) continue;
    weight[local / R] += v[idx] * v[idx];
  }
  return weight;
}

// Smolensky's superposed binding Σ_k |w_k⟩ ⊗ |π_k⟩ in ℝ^V ⊗ ⊕_{ℓ≤D} (ℝ²)^{⊗ℓ}.
inline std::vector<double> superposed(const std::vector<Slot>& slots, int V, std::size_t D) {
  const std::size_t S = slot_dimension(V, D), R = S / static_cast<std::size_t>(V);
  std::vector<double> v(S, 0.0);
  for (const auto& s : slots) v[static_cast<std::size_t>(s.filler) * R + path_index(s.path)] += 1;
  return v;
}

// ---------------------------------------------------------------------------------------------------------------
// 3. A free pregroup and meanings contracted along its reductions. Provisional: to move to morphe.

// a^{(z)}: base a, adjoint order z (z = −1 is a^l, z = +1 is a^r).
struct SimpleType {
  int base;
  int z = 0;
  bool operator==(const SimpleType&) const = default;
  auto operator<=>(const SimpleType&) const = default;
};

// a^{(z)} a^{(z+1)} ≤ 1 (the chapter's eq. pregroup_axioms).
inline bool contracts(SimpleType a, SimpleType b) { return a.base == b.base && b.z == a.z + 1; }

// One reduction of t to the simple type `target` by contractions, as the matched pairs and the position left over;
// nullopt when there is none. Interval dynamic programme: unit(i, j) holds when t[i, j) contracts to 1.
struct Reduction {
  std::vector<std::pair<std::size_t, std::size_t>> pairs;
  std::size_t head;
};

// The interval table: unit[i][j] holds when t[i, j) contracts to 1, and partner[i][j] is the position that t[i]
// contracts with in the leftmost such reduction.
struct UnitTable {
  std::vector<std::vector<char>> unit;
  std::vector<std::vector<std::size_t>> partner;
};

inline UnitTable unit_table(const std::vector<SimpleType>& t) {
  const std::size_t n = t.size();
  UnitTable u{std::vector<std::vector<char>>(n + 1, std::vector<char>(n + 1, 0)), std::vector<std::vector<std::size_t>>(n + 1, std::vector<std::size_t>(n + 1, 0))};
  for (std::size_t i = 0; i <= n; i++) u.unit[i][i] = 1;
  for (std::size_t len = 2; len <= n; len += 2)
    for (std::size_t i = 0; i + len <= n; i++) {
      const std::size_t j = i + len;
      for (std::size_t k = i + 1; k < j; k += 2)
        if (contracts(t[i], t[k]) && u.unit[i + 1][k] && u.unit[k + 1][j]) {
          u.unit[i][j] = 1, u.partner[i][j] = k;
          break;
        }
    }
  return u;
}

inline std::optional<Reduction> reduce(const std::vector<SimpleType>& t, SimpleType target) {
  const std::size_t n = t.size();
  const UnitTable u = unit_table(t);
  std::function<void(std::size_t, std::size_t, std::vector<std::pair<std::size_t, std::size_t>>&)> collect;
  collect = [&](std::size_t i, std::size_t j, std::vector<std::pair<std::size_t, std::size_t>>& out) {
    if (i >= j) return;
    const std::size_t k = u.partner[i][j];
    out.emplace_back(i, k);
    collect(i + 1, k, out);
    collect(k + 1, j, out);
  };
  for (std::size_t p = 0; p < n; p++)
    if (t[p] == target && u.unit[0][p] && u.unit[p + 1][n]) {
      Reduction r{{}, p};
      collect(0, p, r.pairs);
      collect(p + 1, n, r.pairs);
      return r;
    }
  return std::nullopt;
}

// Whether t contracts to 1.
inline bool reduces_to_unit(const std::vector<SimpleType>& t) { return unit_table(t).unit[0][t.size()] != 0; }

// The same question decided by applying adjacent contractions in every order (exhaustive; strings of at most 12).
inline bool reduces_by_search(const std::vector<SimpleType>& t, const std::vector<SimpleType>& goal) {
  if (t.size() > 12) throw std::invalid_argument("reduces_by_search: at most 12 simple types");
  std::set<std::vector<SimpleType>> seen{t};
  std::vector<std::vector<SimpleType>> frontier{t};
  while (!frontier.empty()) {
    auto s = std::move(frontier.back());
    frontier.pop_back();
    if (s == goal) return true;
    for (std::size_t i = 0; i + 1 < s.size(); i++)
      if (contracts(s[i], s[i + 1])) {
        std::vector<SimpleType> u(s.begin(), s.begin() + static_cast<std::ptrdiff_t>(i));
        u.insert(u.end(), s.begin() + static_cast<std::ptrdiff_t>(i) + 2, s.end());
        if (seen.insert(u).second) frontier.push_back(std::move(u));
      }
  }
  return false;
}

// A word: its pregroup type and a tensor in ⊗_j ℝ^{dim(base_j)}, row-major in the order of its simple types.
struct Word {
  std::vector<SimpleType> type;
  std::vector<double> tensor;
};

// Meanings composed by contracting the words' tensors along a reduction (Coecke, Sadrzadeh and Clark 2010).
class CompositionalModel {
 public:
  explicit CompositionalModel(std::vector<std::size_t> base_dimensions) : dim_(std::move(base_dimensions)) {
    for (auto d : dim_)
      if (d == 0) throw std::invalid_argument("CompositionalModel: a basic type of dimension 0");
  }

  std::size_t dimension(SimpleType t) const {
    if (t.base < 0 || static_cast<std::size_t>(t.base) >= dim_.size()) throw std::invalid_argument("CompositionalModel: unknown basic type");
    return dim_[static_cast<std::size_t>(t.base)];
  }

  // The meaning of the sentence in ℝ^{dim(target)}; nullopt when the words do not reduce to the target.
  std::optional<std::vector<double>> meaning(const std::vector<Word>& words, SimpleType target) const {
    std::vector<SimpleType> types;
    std::vector<std::size_t> owner, local;
    for (std::size_t w = 0; w < words.size(); w++) {
      std::size_t expect = 1;
      for (std::size_t j = 0; j < words[w].type.size(); j++) {
        types.push_back(words[w].type[j]), owner.push_back(w), local.push_back(j);
        expect *= dimension(words[w].type[j]);
      }
      if (words[w].tensor.size() != expect) throw std::invalid_argument("CompositionalModel: a tensor of the wrong size");
    }
    const auto r = reduce(types, target);
    if (!r) return std::nullopt;
    // One summation variable per matched pair, and the output variable at the head.
    std::vector<std::size_t> var(types.size());
    std::vector<std::size_t> range;
    for (const auto& [i, k] : r->pairs) var[i] = var[k] = range.size(), range.push_back(dimension(types[i]));
    const std::size_t out_var = range.size();
    var[r->head] = out_var, range.push_back(dimension(target));
    std::vector<double> result(dimension(target), 0.0);
    std::vector<std::size_t> value(range.size(), 0);
    while (true) {
      double product = 1;
      std::size_t p = 0;
      for (std::size_t w = 0; w < words.size() && product != 0; w++) {
        std::size_t idx = 0;
        for (std::size_t j = 0; j < words[w].type.size(); j++, p++) idx = idx * dimension(words[w].type[j]) + value[var[p]];
        product *= words[w].tensor[idx];
      }
      result[value[out_var]] += product;
      std::size_t v = 0;
      while (v < range.size() && ++value[v] == range[v]) value[v] = 0, v++;
      if (v == range.size()) break;
    }
    return result;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "language", d.substrate = "tensor-product binding and a free pregroup grammar (a model; no material substrate)";
    d.accepts = {tasks::Kind::phenomenon};
    d.outputs = {{"sentence meaning, a vector in the target type's space", "1"}};
    d.model = "Smolensky's binding of headed Merge trees, the symmetriser's collapse, and pregroup contraction of word tensors (Huang 2026, ch. 62)";
    d.limits = {"vector spaces and strings: no physical carrier of language", "a free pregroup, one reduction contracted",
                "dimension counts, not estimates of what readers or classifiers lose"};
    return d;
  }

 private:
  std::vector<std::size_t> dim_;
};

}  // namespace physical_computing::language
