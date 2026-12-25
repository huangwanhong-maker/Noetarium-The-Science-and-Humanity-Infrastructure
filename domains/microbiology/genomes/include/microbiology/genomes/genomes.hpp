// Microbial comparative genomics & pangenome mathematics:
//   - Heaps' Law open vs. closed pangenome size P(N) = kappa * N^gamma & marginal discovery rate
//   - Tettelin et al. (2005) exponential core-genome decay C(N) = C_inf + A * exp(-N / tau)
//   - Exact Jaccard / Sorensen gene-content similarity & Average Nucleotide Identity (ANI) 95% threshold
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact set-theory & power-law calculus identities): Jaccard J in [0, 1], exact
//     Sorensen-Jaccard bijection D = 2 J / (1 + J), Heaps derivative dP/dN = kappa * gamma * N^(gamma-1),
//     and strict monotonicity of core decay toward asymptote C_inf.
//   - Grade B (microbial species boundary convention): ANI >= 95% species delineation
//     (Goris et al. 2007; Jain et al. 2018, Nature Communications 9:5114).

#pragma once

#include <cmath>
#include <cstddef>
#include <set>
#include <stdexcept>
#include <string>

namespace microbiology::genomes {

inline constexpr double kAniSpeciesThresholdPct = 95.0;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("microbiology::genomes: ") + what);
}
}  // namespace detail

// ============================================================================================
// 1. Heaps' Law Pangenome Growth & Tettelin Core-Genome Decay
// ============================================================================================

struct HeapsPangenomeParams {
  double kappa = 2000.0;  // baseline single-genome gene families (> 0)
  double gamma = 0.25;    // openness exponent in [0, 1]: gamma > 0 open, gamma == 0 closed
};

inline double heaps_pangenome_size(double n_genomes, const HeapsPangenomeParams& p) {
  detail::require(n_genomes >= 1.0 && p.kappa > 0.0 && p.gamma >= 0.0 && p.gamma <= 1.0,
                  "valid Heaps pangenome parameters required");
  return p.kappa * std::pow(n_genomes, p.gamma);
}

// Instantaneous new-gene discovery rate dP/dN = kappa * gamma * N^(gamma - 1).
inline double heaps_marginal_new_genes(double n_genomes, const HeapsPangenomeParams& p) {
  detail::require(n_genomes >= 1.0 && p.kappa > 0.0 && p.gamma >= 0.0 && p.gamma <= 1.0,
                  "valid Heaps pangenome parameters required");
  return p.kappa * p.gamma * std::pow(n_genomes, p.gamma - 1.0);
}

inline bool is_open_pangenome(const HeapsPangenomeParams& p) { return p.gamma > 0.0; }

// Tettelin et al. (2005) core-genome size C(N) = C_inf + A * exp(-N / tau) (monotone decreasing -> C_inf).
inline double tettelin_core_genome_size(double n_genomes, double core_asymptote,
                                        double decay_amplitude, double decay_tau) {
  detail::require(n_genomes >= 1.0 && core_asymptote >= 0.0 && decay_amplitude >= 0.0 && decay_tau > 0.0,
                  "valid Tettelin core-genome parameters required");
  return core_asymptote + decay_amplitude * std::exp(-n_genomes / decay_tau);
}

// ============================================================================================
// 2. Exact Gene-Content Similarity (Jaccard / Sorensen) & ANI Species Boundary
// ============================================================================================

struct GenomePairComparison {
  std::size_t shared_genes  = 0;
  std::size_t union_genes   = 0;
  double jaccard            = 0.0;  // |A cap B| / |A cup B| in [0, 1]
  double sorensen_dice      = 0.0;  // 2 |A cap B| / (|A| + |B|) == 2 J / (1 + J) identically
};

inline GenomePairComparison compare_gene_repertoires(const std::set<std::string>& a,
                                                     const std::set<std::string>& b) {
  detail::require(!a.empty() || !b.empty(), "at least one non-empty gene repertoire required");
  std::size_t inter = 0;
  for (const auto& g : a) {
    if (b.count(g) != 0) ++inter;
  }
  const std::size_t uni = a.size() + b.size() - inter;
  const double j = static_cast<double>(inter) / static_cast<double>(uni);
  const double d = (2.0 * static_cast<double>(inter)) / static_cast<double>(a.size() + b.size());
  return {inter, uni, j, d};
}

// Alignment-length-weighted Average Nucleotide Identity (ANI) in [0, 100]% and species decision (>= 95%).
inline double weighted_ani_pct(double matching_bp, double aligned_bp) {
  detail::require(aligned_bp > 0.0 && matching_bp >= 0.0 && matching_bp <= aligned_bp,
                  "valid aligned base-pair counts required");
  return 100.0 * (matching_bp / aligned_bp);
}

inline bool same_species_by_ani(double ani_pct, double threshold_pct = kAniSpeciesThresholdPct) {
  return ani_pct >= threshold_pct;
}

}  // namespace microbiology::genomes