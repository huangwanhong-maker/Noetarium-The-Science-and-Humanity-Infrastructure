// Values: Bench-Capon (2003) Value-Based Argumentation Frameworks (VAF) on top of apodeixis::argumentation.
// The domain's theory note, theory/aesthetic-judgment-and-values.md, §1; Open Question #5 of domains/philosophy/README.md.
//
// In a VAF, each argument promotes a declared value, and each audience holds a (possibly partial) strict preference order
// over values. An attack (a, b) succeeds for an audience iff the audience does not strictly prefer val(b) over val(a).
// Separating objective acceptance (every audience), subjective acceptance (at least one audience), and exact value pivots
// formalizes plural normative and aesthetic debate without imposing a single universal ranking.
//
// Pure header-only C++20, zero I/O, standing solely on apodeixis::argumentation.

#pragma once

#include <apodeixis/argumentation/frameworks.hpp>

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace philosophy::values {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("philosophy::values: ") + what);
}
}  // namespace detail

struct ValueFramework {
  std::size_t arg_count = 0;
  std::vector<std::string> arg_names;
  std::vector<std::string> value_names;
  std::vector<std::size_t> arg_value;                         // length == arg_count, index into value_names
  std::vector<std::pair<std::size_t, std::size_t>> attacks;   // (attacker, attacked)

  void validate() const {
    detail::require(arg_value.size() == arg_count, "arg_value size must match arg_count");
    detail::require(arg_names.empty() || arg_names.size() == arg_count, "arg_names must be empty or match arg_count");
    for (std::size_t v : arg_value) {
      detail::require(v < value_names.size(), "argument references out-of-range value index");
    }
    for (const auto& [a, b] : attacks) {
      detail::require(a < arg_count && b < arg_count, "attack references out-of-range argument index");
    }
  }
};

// An audience declares strict pairwise preferences (u > v) over values. Partial orders are first-class: incomparable values
// never silently collapse into a linear order.
struct Audience {
  std::string name;
  std::size_t value_count = 0;
  std::vector<std::pair<std::size_t, std::size_t>> strict_prefs;  // (preferred, less_preferred)

  // Convenience constructor for a total strict order: ranking[0] > ranking[1] > ... > ranking[k-1].
  static Audience from_ranking(std::string audience_name, std::size_t num_values, const std::vector<std::size_t>& ranking) {
    Audience aud;
    aud.name = std::move(audience_name);
    aud.value_count = num_values;
    for (std::size_t i = 0; i < ranking.size(); ++i) {
      detail::require(ranking[i] < num_values, "ranking index out of range");
      for (std::size_t j = i + 1; j < ranking.size(); ++j) {
        aud.strict_prefs.emplace_back(ranking[i], ranking[j]);
      }
    }
    return aud;
  }

  // Computes transitive reachability matrix; returns false if strict preferences contain a cycle.
  bool reachability(std::vector<std::vector<bool>>& reach) const {
    reach.assign(value_count, std::vector<bool>(value_count, false));
    for (const auto& [u, v] : strict_prefs) {
      detail::require(u < value_count && v < value_count, "strict preference references out-of-range value");
      if (u == v) return false;
      reach[u][v] = true;
    }
    for (std::size_t k = 0; k < value_count; ++k) {
      for (std::size_t i = 0; i < value_count; ++i) {
        if (!reach[i][k]) continue;
        for (std::size_t j = 0; j < value_count; ++j) {
          if (reach[k][j]) reach[i][j] = true;
        }
      }
    }
    for (std::size_t i = 0; i < value_count; ++i) {
      if (reach[i][i]) return false;
    }
    return true;
  }

  bool is_consistent() const {
    std::vector<std::vector<bool>> reach;
    return reachability(reach);
  }
};

struct AudienceVerdict {
  std::string audience_name;
  apodeixis::argumentation::Framework defeat_framework;
  std::vector<std::pair<std::size_t, std::size_t>> successful_attacks;
  std::vector<std::pair<std::size_t, std::size_t>> blocked_attacks;
  apodeixis::argumentation::Grounded grounded;
  apodeixis::argumentation::Extensions preferred;
};

// Induces the audience-specific Dung defeat framework: attack (a, b) succeeds iff the audience does NOT strictly prefer val(b) > val(a).
inline AudienceVerdict evaluate_audience(const ValueFramework& vf, const Audience& aud, bool compute_preferred = true) {
  vf.validate();
  detail::require(aud.value_count == vf.value_names.size(), "audience value_count must match ValueFramework");
  std::vector<std::vector<bool>> pref;
  detail::require(aud.reachability(pref), "audience value preferences must be acyclic (a strict partial order)");

  AudienceVerdict out;
  out.audience_name = aud.name;
  out.defeat_framework = apodeixis::argumentation::Framework(vf.arg_count);

  for (const auto& [a, b] : vf.attacks) {
    const std::size_t va = vf.arg_value[a];
    const std::size_t vb = vf.arg_value[b];
    if (pref[vb][va]) {
      out.blocked_attacks.emplace_back(a, b);
    } else {
      out.successful_attacks.emplace_back(a, b);
      out.defeat_framework.add(a, b);
    }
  }
  out.grounded = apodeixis::argumentation::grounded(out.defeat_framework);
  if (compute_preferred) {
    out.preferred = apodeixis::argumentation::preferred_extensions(out.defeat_framework);
  }
  return out;
}

struct UniversalVAFAnalysis {
  std::size_t total_linear_audiences = 0;
  // Arguments accepted in the grounded extension of EVERY linear audience ordering (Bench-Capon objective acceptance).
  std::vector<std::size_t> objectively_acceptable;
  // Arguments accepted in the grounded extension of AT LEAST ONE linear audience ordering (subjective acceptance).
  std::vector<std::size_t> subjectively_acceptable;
  // Share of linear audiences accepting each argument in their grounded extension.
  std::vector<double> acceptance_fraction;
};

// Exhaustive analysis over all |V|! total audience orderings (supports |V| <= 6, i.e., up to 720 audiences).
inline UniversalVAFAnalysis analyze_all_audiences(const ValueFramework& vf) {
  vf.validate();
  const std::size_t nv = vf.value_names.size();
  detail::require(nv >= 1 && nv <= 6, "exhaustive audience enumeration supports 1 <= |V| <= 6 values");

  std::vector<std::size_t> order(nv);
  std::iota(order.begin(), order.end(), std::size_t{0});

  std::vector<std::size_t> accepted_counts(vf.arg_count, 0);
  std::size_t total = 0;
  do {
    const Audience aud = Audience::from_ranking("perm", nv, order);
    const auto verdict = evaluate_audience(vf, aud, false);
    for (std::size_t a : verdict.grounded.extension) ++accepted_counts[a];
    ++total;
  } while (std::next_permutation(order.begin(), order.end()));

  UniversalVAFAnalysis res;
  res.total_linear_audiences = total;
  res.acceptance_fraction.resize(vf.arg_count, 0.0);
  for (std::size_t a = 0; a < vf.arg_count; ++a) {
    res.acceptance_fraction[a] = static_cast<double>(accepted_counts[a]) / static_cast<double>(total);
    if (accepted_counts[a] == total) res.objectively_acceptable.push_back(a);
    if (accepted_counts[a] > 0) res.subjectively_acceptable.push_back(a);
  }
  return res;
}

// Jaccard agreement between two audiences' grounded accepted argument sets.
inline double audience_jaccard(const AudienceVerdict& a, const AudienceVerdict& b) noexcept {
  const auto& sa = a.grounded.extension;
  const auto& sb = b.grounded.extension;
  if (sa.empty() && sb.empty()) return 1.0;
  std::size_t inter = 0;
  std::size_t i = 0, j = 0;
  while (i < sa.size() && j < sb.size()) {
    if (sa[i] == sb[j]) { ++inter; ++i; ++j; }
    else if (sa[i] < sb[j]) ++i;
    else ++j;
  }
  const std::size_t uni = sa.size() + sb.size() - inter;
  return uni > 0 ? static_cast<double>(inter) / static_cast<double>(uni) : 1.0;
}

}  // namespace philosophy::values
