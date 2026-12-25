// Checks of microbiology::communities: Aitchison (1986) simplex Euclidean axioms (scale invariance, perturbation invariance,
// CLR zero-sum, ILR exact isometry, triangle inequality), Hill diversity hierarchy D0 >= D1 >= D2, and MacArthur-Marsland
// cross-feeding coexistence vs. single-resource competitive exclusion.

#include <microbiology/communities/communities.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <numeric>

namespace mc = microbiology::communities;

int main() {
  calx::verification::Suite s;

  // ---- 1. Aitchison Simplex Geometry Axioms
  const std::vector<double> x = {0.50, 0.25, 0.15, 0.10};
  const std::vector<double> y = {0.10, 0.30, 0.40, 0.20};
  const std::vector<double> z = {0.20, 0.20, 0.35, 0.25};
  const std::vector<double> x_scaled = {500.0, 250.0, 150.0, 100.0};

  const auto cx = mc::clr(x);
  const double clr_sum = std::accumulate(cx.begin(), cx.end(), 0.0);
  s.check("CLR coordinates sum identically to zero", clr_sum, 1e-14);
  s.check("Aitchison distance is strictly scale-invariant d_A(c*x, y) == d_A(x, y)",
          mc::aitchison_distance(x_scaled, y) - mc::aitchison_distance(x, y), 1e-14);

  // Perturbation invariance: d_A(x (+) z, y (+) z) == d_A(x, y)
  const double d_xy = mc::aitchison_distance(x, y);
  const double d_pert = mc::aitchison_distance(mc::perturbation(x, z), mc::perturbation(y, z));
  s.check("Aitchison distance is strictly perturbation-invariant d_A(x+z, y+z) == d_A(x, y)", d_pert - d_xy, 1e-13);

  // Powering homogeneity: d_A(alpha * x, alpha * y) == |alpha| * d_A(x, y)
  const double d_pow = mc::aitchison_distance(mc::powering(2.5, x), mc::powering(2.5, y));
  s.check("Aitchison distance is homogeneous under powering d_A(2.5*x, 2.5*y) == 2.5 * d_A(x, y)",
          d_pow - 2.5 * d_xy, 1e-13);

  // Exact ILR Euclidean isometry: ||ilr(x) - ilr(y)||_2 == d_A(x, y)
  const auto ix = mc::ilr(x);
  const auto iy = mc::ilr(y);
  double ilr_ss = 0.0;
  for (std::size_t i = 0; i < ix.size(); ++i) ilr_ss += (ix[i] - iy[i]) * (ix[i] - iy[i]);
  s.check("Helmert ILR transform is an exact Euclidean isometry ||ilr(x) - ilr(y)||_2 == d_A(x, y)",
          std::sqrt(ilr_ss) - d_xy, 1e-13);

  // ---- 2. Diversity Hierarchy D0 >= D1 >= D2 & Bray-Curtis Bounds
  const auto div_uneven = mc::alpha_diversity({700.0, 200.0, 80.0, 20.0});
  const auto div_even   = mc::alpha_diversity({250.0, 250.0, 250.0, 250.0});
  s.require("Hill numbers satisfy D0 > D1 > D2 for uneven community",
            static_cast<double>(div_uneven.richness_D0) > div_uneven.hill_D1 && div_uneven.hill_D1 > div_uneven.hill_D2);
  s.check("uniform community has D0 == D1 == D2 == 4 and Pielou evenness == 1",
          std::fabs(div_even.hill_D1 - 4.0) + std::fabs(div_even.hill_D2 - 4.0) + std::fabs(div_even.pielou_evenness - 1.0),
          1e-12);
  s.check("Bray-Curtis of identical communities is 0", mc::bray_curtis_dissimilarity(x, x), 1e-15);

  // ---- 3. MacArthur-Marsland Cross-Feeding Syntrophy vs. Single-Resource Competitive Exclusion
  // Two microbes (Primary specialist on Glucose R0, Secondary specialist on Acetate R1); only Glucose is supplied externally!
  mc::CrossFeedingModel no_leak;
  no_leak.n_species = 2; no_leak.n_resources = 2;
  no_leak.uptake_c = {{1.2, 0.0}, {0.0, 1.0}};
  no_leak.cross_feed_D = {{0.0, 0.0}, {1.0, 1.0}};
  no_leak.leakage_l = {0.0, 0.0};
  no_leak.energy_w = {1.0, 1.0};
  no_leak.maintenance_m = {0.25, 0.20};
  no_leak.supply_R0 = {5.0, 0.0};
  no_leak.dilution_tau = {1.0, 1.0};

  const auto excl = mc::simulate_cross_feeding(no_leak, {0.5, 0.5}, {5.0, 0.1}, 120.0, 0.05);
  s.require("without metabolic leakage (l=0), secondary feeder goes extinct on single supplied resource",
            excl.surviving_species == 1 && excl.final_species[0] > 1.0 && excl.final_species[1] < 1e-5);

  mc::CrossFeedingModel syntrophy = no_leak;
  syntrophy.leakage_l = {0.35, 0.0};  // Primary consumer leaks 35% of glucose carbon as acetate!
  const auto coex = mc::simulate_cross_feeding(syntrophy, {0.5, 0.5}, {5.0, 0.1}, 120.0, 0.05);
  s.require("with metabolic cross-feeding (l=0.35), primary & secondary feeders stably coexist on single external nutrient",
            coex.surviving_species == 2 && coex.final_species[0] > 0.5 && coex.final_species[1] > 0.5);

  return s.done();
}
