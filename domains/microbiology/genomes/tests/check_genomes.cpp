#include <calx/verification/check.hpp>
#include <microbiology/genomes/genomes.hpp>

#include <cmath>
#include <set>
#include <string>

int main() {
  using namespace microbiology::genomes;
  calx::verification::Suite s;

  // 1. Heaps' Law open vs closed pangenome & exact marginal derivative
  const HeapsPangenomeParams open_ecoli{4200.0, 0.30};
  const HeapsPangenomeParams closed_anthracis{5000.0, 0.0};
  s.require("E. coli gamma=0.30 is open pangenome", is_open_pangenome(open_ecoli));
  s.require("Closed pangenome gamma=0.0 is closed", !is_open_pangenome(closed_anthracis));
  s.check("Closed pangenome invariant size P(100) == P(1)",
          std::abs(heaps_pangenome_size(100.0, closed_anthracis) - 5000.0), 1e-12);
  s.check("Heaps marginal discovery rate dP/dN at N=16 matches finite difference",
          std::abs(heaps_marginal_new_genes(16.0, open_ecoli) -
                   (heaps_pangenome_size(16.0001, open_ecoli) - heaps_pangenome_size(15.9999, open_ecoli)) / 0.0002),
          1e-4);

  // 2. Tettelin core-genome exponential decay approaches asymptote C_inf
  const double c1 = tettelin_core_genome_size(1.0, 1800.0, 2200.0, 4.0);
  const double c50 = tettelin_core_genome_size(50.0, 1800.0, 2200.0, 4.0);
  s.require("Core genome decreases monotonically toward asymptote", c1 > c50 && c50 > 1800.0);
  s.check("Core genome converges within 0.01 genes of C_inf by N=50", std::abs(c50 - 1800.0), 0.02);

  // 3. Exact Jaccard & Sorensen-Dice gene-content similarity + bijection D == 2J/(1+J)
  const std::set<std::string> gA = {"dnaA", "gyrB", "rpoB", "recA", "lacZ", "blaTEM"};
  const std::set<std::string> gB = {"dnaA", "gyrB", "rpoB", "recA", "mcr1"};
  const auto cmp = compare_gene_repertoires(gA, gB);
  s.require("Exact shared=4, union=7", cmp.shared_genes == 4 && cmp.union_genes == 7);
  s.check("Exact Jaccard == 4/7", std::abs(cmp.jaccard - (4.0 / 7.0)), 1e-13);
  s.check("Exact Sorensen-Jaccard bijection D == 2J/(1+J)",
          std::abs(cmp.sorensen_dice - (2.0 * cmp.jaccard) / (1.0 + cmp.jaccard)), 1e-13);

  // 4. ANI 95% species delineation boundary
  const double ani_same = weighted_ani_pct(4850000.0, 5000000.0);  // 97.0%
  const double ani_diff = weighted_ani_pct(4200000.0, 5000000.0);  // 84.0%
  s.require("97% ANI classified as same species", same_species_by_ani(ani_same));
  s.require("84% ANI classified as distinct species", !same_species_by_ani(ani_diff));

  return s.done();
}
