// Comprehensive pure C++20 verification suite for klimax::normflow (ADR 0193):
//   (A) Dual-Layer AI-Human Initial Norm Formation (PureDistributed, CustodialCrystallization,
//       ColonizingImposition, PolycentricRotating, AI pre-compiled prior stiffness sweep,
//       graded-Fock quotient compression, contestability/exit-cost mechanics, chicken-and-egg
//       phase sweep, determinism, and edge/degenerate inputs).
//   (B) Five-Scale Urban Norm Migration & Renormalization (Person-Person, Community-Person,
//       Community-Community, City-Person, City-City): exact [0, 1] 5x5 migration matrix with
//       unit diagonal, upward RG & downward decree monotonicity, symmetry, cross-scale
//       frustration under mismatched city decrees, RG scaling exponent classification,
//       friction & amplitude scaling, and RK4 stability under extreme/malformed inputs.
//   (C) Non-Dualist Reflexive Meta-Structure Engine (Universal-Machine unified tape Z):
//       spontaneous instruction/data timescale separation, Jacobi spectral effective rank
//       collapse, live Fourth-Channel rewrite activity, fluid undifferentiated phase under
//       zero gain or high noise, read-only ossification lock sweep, plasticity modulation,
//       determinism, and edge cases.

#include <klimax/normflow.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace klimax::normflow;

namespace {

bool all_finite_dual(const DualLayerNormReport& r) {
  bool ok = std::isfinite(r.relational_coherence) &&
            std::isfinite(r.relational_manifestational_fidelity) &&
            std::isfinite(r.surface_compliance) && std::isfinite(r.living_legitimacy) &&
            std::isfinite(r.schism_gap) && std::isfinite(r.generative_colonization_index) &&
            std::isfinite(r.emergent_power_gini) && std::isfinite(r.fock_vacuum_silence) &&
            std::isfinite(r.fock_symbolic_complexity) && std::isfinite(r.quotient_info_loss) &&
            std::isfinite(r.human_ai_alignment_overlap) &&
            std::isfinite(r.minority_preservation_floor);
  for (double v : r.fidelity_series) ok = ok && std::isfinite(v);
  for (double v : r.coherence_series) ok = ok && std::isfinite(v);
  for (double v : r.schism_series) ok = ok && std::isfinite(v);
  return ok;
}

bool all_finite_urban(const UrbanScaleMigrationReport& r) {
  bool ok = std::isfinite(r.cross_scale_frustration_index) &&
            std::isfinite(r.overall_norm_coherence) &&
            std::isfinite(r.upward_vs_downward_asymmetry);
  for (double v : r.steady_norm_amplitude) ok = ok && std::isfinite(v);
  for (double v : r.migration_efficiency) ok = ok && std::isfinite(v);
  for (double v : r.rg_effective_scaling_exponent) ok = ok && std::isfinite(v);
  for (const auto& row : r.scale_to_scale_migration_matrix) {
    for (double v : row) ok = ok && std::isfinite(v);
  }
  return ok;
}

bool all_finite_reflexive(const ReflexiveMetaNormReport& r) {
  return std::isfinite(r.instruction_data_timescale_ratio) &&
         std::isfinite(r.effective_meta_rank) && std::isfinite(r.rule_rewrite_activity) &&
         std::isfinite(r.ossification_lock_index) && std::isfinite(r.unified_coherence);
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // (A) Dual-Layer AI-Human Initial Norm Formation
  // ==========================================================================
  {
    // A1-A2: PureDistributed stays in Fock vacuum silence while building relational coherence.
    DualLayerNormParams p_dist;
    p_dist.center_mode = CenterMode::PureDistributed;
    p_dist.center_broadcast_strength = 0.0;
    const DualLayerNormReport r_dist = simulate_dual_layer_norm_formation(p_dist);

    s.require("A1: PureDistributed builds relational coherence in Fock vacuum silence",
              all_finite_dual(r_dist) && !r_dist.norm_manifested &&
                  r_dist.crystallization_step == -1 &&
                  std::fabs(r_dist.fock_vacuum_silence - 1.0) < 1e-12 &&
                  r_dist.fock_symbolic_complexity == 0.0 && r_dist.quotient_info_loss == 0.0 &&
                  r_dist.relational_coherence > 0.60 &&
                  r_dist.regime_classification == "DISTRIBUTED_PROTO_EQUILIBRIUM");

    s.require("A2: PureDistributed exhibits zero compliance/legitimacy/schism and near-zero power Gini",
              r_dist.surface_compliance == 0.0 && r_dist.living_legitimacy == 0.0 &&
                  r_dist.schism_gap == 0.0 && r_dist.emergent_power_gini < 1e-9);

    // A3-A5: CustodialCrystallization crystallizes organically above threshold with high fidelity.
    DualLayerNormParams p_cust;
    p_cust.center_mode = CenterMode::CustodialCrystallization;
    p_cust.center_capture_bias = 0.0;
    p_cust.contestability_feedback = 0.7;
    p_cust.exit_cost = 0.2;
    p_cust.ai_prior_stiffness = 0.5;
    p_cust.return_series = true;
    const DualLayerNormReport r_cust = simulate_dual_layer_norm_formation(p_cust);

    s.require("A3: CustodialCrystallization manifests after threshold crossing as CUSTODIAL_CRYSTALLIZATION",
              all_finite_dual(r_cust) && r_cust.norm_manifested &&
                  r_cust.crystallization_step > 0 && r_cust.crystallization_step < p_cust.steps &&
                  r_cust.regime_classification == "CUSTODIAL_CRYSTALLIZATION");

    s.require("A4: CustodialCrystallization achieves fidelity > 0.85, low schism, low colonization",
              r_cust.relational_manifestational_fidelity > 0.85 &&
                  r_cust.living_legitimacy > 0.75 && std::fabs(r_cust.schism_gap) < 0.12 &&
                  r_cust.generative_colonization_index < 0.22 &&
                  r_cust.fock_vacuum_silence < 0.35 && r_cust.fock_symbolic_complexity > 1.0);

    s.require("A5: CustodialCrystallization time series has exact length and clean pre/post transition",
              r_cust.fidelity_series.size() == static_cast<std::size_t>(p_cust.steps) &&
                  r_cust.coherence_series.size() == static_cast<std::size_t>(p_cust.steps) &&
                  r_cust.schism_series.size() == static_cast<std::size_t>(p_cust.steps) &&
                  r_cust.fidelity_series.front() == 0.0 &&
                  r_cust.fidelity_series.back() > 0.85 &&
                  r_cust.coherence_series.back() > r_cust.coherence_series.front());

    // A6-A8: ColonizingImposition imposes prematurely with severe colonization and low fidelity.
    DualLayerNormParams p_col;
    p_col.center_mode = CenterMode::ColonizingImposition;
    p_col.center_capture_bias = 0.9;
    p_col.center_broadcast_strength = 1.6;
    p_col.exit_cost = 0.85;
    p_col.contestability_feedback = 0.05;
    p_col.ai_prior_stiffness = 0.5;
    const DualLayerNormReport r_col = simulate_dual_layer_norm_formation(p_col);

    s.require("A6: ColonizingImposition manifests prematurely at step 0 in colonizing/schism regime",
              all_finite_dual(r_col) && r_col.norm_manifested && r_col.crystallization_step == 0 &&
                  (r_col.regime_classification == "PREMATURE_COLONIZING_IMPOSITION" ||
                   r_col.regime_classification == "DUAL_LAYER_SCHISM"));

    s.require("A7: ColonizingImposition yields drastically higher colonization & lower fidelity than custodial",
              r_col.generative_colonization_index > 3.0 * r_cust.generative_colonization_index &&
                  r_col.generative_colonization_index > 0.50 &&
                  r_col.relational_manifestational_fidelity < 0.50 &&
                  r_col.relational_manifestational_fidelity + 0.35 <
                      r_cust.relational_manifestational_fidelity &&
                  r_col.schism_gap > r_cust.schism_gap + 0.10);

    s.require("A8: ColonizingImposition increases emergent power Gini and drives vacuum silence to zero",
              r_col.emergent_power_gini > r_cust.emergent_power_gini &&
                  r_cust.emergent_power_gini > r_dist.emergent_power_gini &&
                  r_col.fock_vacuum_silence < 1e-6);

    // A9: Non-premature DUAL_LAYER_SCHISM under stiff opposing AI priors + blocked exit + low contestability.
    DualLayerNormParams p_schism;
    p_schism.center_mode = CenterMode::CustodialCrystallization;
    p_schism.center_broadcast_strength = 1.1;
    p_schism.center_capture_bias = 0.25;
    p_schism.ai_prior_stiffness = 3.0;
    p_schism.contestability_feedback = 0.05;
    p_schism.exit_cost = 0.85;
    const DualLayerNormReport r_schism = simulate_dual_layer_norm_formation(p_schism);

    s.require("A9: Stiff opposing AI priors + blocked exit triggers DUAL_LAYER_SCHISM",
              all_finite_dual(r_schism) && r_schism.norm_manifested &&
                  r_schism.crystallization_step > 0 &&
                  r_schism.regime_classification == "DUAL_LAYER_SCHISM" &&
                  r_schism.schism_gap > 0.14);

    // A10-A12: AI Pre-Compiled Prior Stiffness Sweep from 0.0 to 3.0.
    const std::vector<double> ai_grid = {0.0, 0.5, 1.2, 2.0, 3.0};
    std::vector<DualLayerNormReport> ai_reps;
    ai_reps.reserve(ai_grid.size());
    for (double stiff : ai_grid) {
      DualLayerNormParams p_ai;
      p_ai.center_mode = CenterMode::CustodialCrystallization;
      p_ai.center_broadcast_strength = 0.8;
      p_ai.contestability_feedback = 0.35;
      p_ai.exit_cost = 0.45;
      p_ai.ai_prior_stiffness = stiff;
      ai_reps.push_back(simulate_dual_layer_norm_formation(p_ai));
    }

    bool align_dec = true;
    bool schism_inc = true;
    bool col_inc = true;
    for (std::size_t i = 0; i + 1 < ai_reps.size(); ++i) {
      align_dec = align_dec &&
                  (ai_reps[i].human_ai_alignment_overlap > ai_reps[i + 1].human_ai_alignment_overlap);
      schism_inc = schism_inc && (ai_reps[i].schism_gap < ai_reps[i + 1].schism_gap);
      col_inc = col_inc && (ai_reps[i].generative_colonization_index <
                            ai_reps[i + 1].generative_colonization_index);
    }

    s.require("A10: Sweeping ai_prior_stiffness 0.0 -> 3.0 strictly decreases human-AI alignment overlap",
              align_dec && ai_reps.front().human_ai_alignment_overlap > 0.90 &&
                  ai_reps.back().human_ai_alignment_overlap < 0.40);

    s.require("A11: Sweeping ai_prior_stiffness 0.0 -> 3.0 strictly increases schism_gap",
              schism_inc && ai_reps.back().schism_gap > ai_reps.front().schism_gap + 0.05);

    s.require("A12: Sweeping ai_prior_stiffness 0.0 -> 3.0 strictly increases generative_colonization_index",
              col_inc && ai_reps.back().generative_colonization_index >
                             ai_reps.front().generative_colonization_index + 0.15);

    // A13-A14: PolycentricRotating preserves minority interior floor and avoids power monopoly.
    DualLayerNormParams p_poly;
    p_poly.center_mode = CenterMode::PolycentricRotating;
    p_poly.center_broadcast_strength = 0.9;
    p_poly.center_capture_bias = 0.0;
    p_poly.contestability_feedback = 0.7;
    p_poly.exit_cost = 0.2;
    p_poly.ai_prior_stiffness = 0.4;
    const DualLayerNormReport r_poly = simulate_dual_layer_norm_formation(p_poly);

    s.require("A13: PolycentricRotating preserves substantially higher minority_preservation_floor than imposition",
              all_finite_dual(r_poly) && r_poly.norm_manifested &&
                  r_poly.minority_preservation_floor > r_col.minority_preservation_floor + 0.25 &&
                  r_poly.minority_preservation_floor > 0.55);

    s.require("A14: PolycentricRotating yields much lower emergent_power_gini & colonization than imposition",
              r_poly.emergent_power_gini < 0.25 * r_col.emergent_power_gini &&
                  r_poly.generative_colonization_index < 0.35 * r_col.generative_colonization_index);

    // A15: Graded-Fock quotient_compression monotonically raises info loss & shrinks complexity.
    DualLayerNormParams p_q0 = p_cust;
    p_q0.return_series = false;
    p_q0.quotient_compression = 0.0;
    DualLayerNormParams p_q5 = p_q0;
    p_q5.quotient_compression = 0.5;
    DualLayerNormParams p_q1 = p_q0;
    p_q1.quotient_compression = 1.0;

    const DualLayerNormReport r_q0 = simulate_dual_layer_norm_formation(p_q0);
    const DualLayerNormReport r_q5 = simulate_dual_layer_norm_formation(p_q5);
    const DualLayerNormReport r_q1 = simulate_dual_layer_norm_formation(p_q1);

    s.require("A15: Graded-Fock quotient_compression raises quotient_info_loss and compresses symbolic complexity",
              r_q0.quotient_info_loss < r_q5.quotient_info_loss &&
                  r_q5.quotient_info_loss < r_q1.quotient_info_loss &&
                  r_q0.fock_symbolic_complexity > r_q5.fock_symbolic_complexity &&
                  r_q5.fock_symbolic_complexity > r_q1.fock_symbolic_complexity);

    // A16: Exit cost amplifies schism/colonization while contestability mitigates capture.
    DualLayerNormParams p_exit_lo;
    p_exit_lo.center_mode = CenterMode::CustodialCrystallization;
    p_exit_lo.center_broadcast_strength = 1.0;
    p_exit_lo.center_capture_bias = 0.65;
    p_exit_lo.contestability_feedback = 0.2;
    p_exit_lo.exit_cost = 0.1;

    DualLayerNormParams p_exit_hi = p_exit_lo;
    p_exit_hi.exit_cost = 0.9;

    DualLayerNormParams p_cont_hi = p_exit_hi;
    p_cont_hi.contestability_feedback = 0.9;

    const DualLayerNormReport r_exit_lo = simulate_dual_layer_norm_formation(p_exit_lo);
    const DualLayerNormReport r_exit_hi = simulate_dual_layer_norm_formation(p_exit_hi);
    const DualLayerNormReport r_cont_hi = simulate_dual_layer_norm_formation(p_cont_hi);

    s.require("A16: Higher exit_cost raises schism & colonization; higher contestability reduces colonization",
              r_exit_hi.schism_gap > r_exit_lo.schism_gap &&
                  r_exit_hi.generative_colonization_index >
                      r_exit_lo.generative_colonization_index &&
                  r_cont_hi.generative_colonization_index <
                      r_exit_hi.generative_colonization_index);

    // A17: Chicken-and-egg phase sweep grid.
    const std::vector<double> center_strengths = {0.0, 0.6, 1.4};
    const std::vector<double> ai_stiffs = {0.0, 1.5, 3.0};
    DualLayerNormParams p_sweep_base;
    p_sweep_base.steps = 250;
    p_sweep_base.exit_cost = 0.5;
    p_sweep_base.contestability_feedback = 0.3;
    const auto grid = sweep_chicken_egg_phase(center_strengths, ai_stiffs, p_sweep_base);

    bool grid_ok = (grid.size() == center_strengths.size() * ai_stiffs.size());
    for (const auto& cell : grid) grid_ok = grid_ok && all_finite_dual(cell);
    const auto& cell_zero_center = grid[0 * ai_stiffs.size() + 0];
    const auto& cell_mid_low_ai = grid[1 * ai_stiffs.size() + 0];
    const auto& cell_hi_hi = grid[2 * ai_stiffs.size() + 2];

    s.require("A17: sweep_chicken_egg_phase covers exact grid and separates vacuum, custodial, and schism corners",
              grid_ok &&
                  cell_zero_center.regime_classification == "DISTRIBUTED_PROTO_EQUILIBRIUM" &&
                  cell_mid_low_ai.norm_manifested &&
                  cell_hi_hi.generative_colonization_index >
                      cell_mid_low_ai.generative_colonization_index &&
                  cell_hi_hi.schism_gap > cell_mid_low_ai.schism_gap);

    // A18: Exact bit-level determinism.
    const DualLayerNormReport r_cust_rep = simulate_dual_layer_norm_formation(p_cust);
    s.require("A18: Dual-layer simulator is bit-deterministic across repeated invocations",
              r_cust_rep.crystallization_step == r_cust.crystallization_step &&
                  r_cust_rep.relational_coherence == r_cust.relational_coherence &&
                  r_cust_rep.relational_manifestational_fidelity ==
                      r_cust.relational_manifestational_fidelity &&
                  r_cust_rep.schism_gap == r_cust.schism_gap &&
                  r_cust_rep.fidelity_series == r_cust.fidelity_series);

    // A19: Clean edge cases (n_ai = 0, n_human = 2, zero coupling).
    DualLayerNormParams p_no_ai;
    p_no_ai.n_human = 12;
    p_no_ai.n_ai = 0;
    const DualLayerNormReport r_no_ai = simulate_dual_layer_norm_formation(p_no_ai);

    DualLayerNormParams p_tiny;
    p_tiny.n_human = 2;
    p_tiny.n_ai = 0;
    p_tiny.n_communities = 1;
    const DualLayerNormReport r_tiny = simulate_dual_layer_norm_formation(p_tiny);

    DualLayerNormParams p_zero_c;
    p_zero_c.relational_coupling = 0.0;
    p_zero_c.center_broadcast_strength = 0.0;
    const DualLayerNormReport r_zero_c = simulate_dual_layer_norm_formation(p_zero_c);

    s.require("A19: Edge cases (n_ai=0, n_human=2, zero coupling) stay strictly finite with valid bounds",
              all_finite_dual(r_no_ai) && r_no_ai.human_ai_alignment_overlap == 1.0 &&
                  all_finite_dual(r_tiny) && r_tiny.relational_coherence >= 0.0 &&
                  all_finite_dual(r_zero_c) && !r_zero_c.norm_manifested &&
                  r_zero_c.fock_vacuum_silence == 1.0);

    // A20: Degenerate/invalid/NaN inputs produce zero NaN/Inf.
    DualLayerNormParams p_d1;
    p_d1.dim = 1;
    p_d1.steps = 100;
    const DualLayerNormReport r_d1 = simulate_dual_layer_norm_formation(p_d1);

    DualLayerNormParams p_bad;
    p_bad.n_human = 0;
    p_bad.n_ai = 0;
    p_bad.steps = 0;
    p_bad.dt = -0.1;
    const DualLayerNormReport r_bad = simulate_dual_layer_norm_formation(p_bad);

    DualLayerNormParams p_nan;
    p_nan.relational_coupling = std::numeric_limits<double>::quiet_NaN();
    p_nan.center_broadcast_strength = std::numeric_limits<double>::infinity();
    p_nan.noise_sigma = std::numeric_limits<double>::quiet_NaN();
    p_nan.steps = 80;
    const DualLayerNormReport r_nan = simulate_dual_layer_norm_formation(p_nan);

    s.require("A20: Degenerate (dim=1, N=0, dt<0, NaN/Inf params) inputs stay 100% NaN/Inf-free",
              all_finite_dual(r_d1) && all_finite_dual(r_bad) && all_finite_dual(r_nan));
  }

  // ==========================================================================
  // (B) Five-Scale Urban Norm Migration & Renormalization
  // ==========================================================================
  {
    const UrbanScaleMigrationParams p_base;
    const UrbanScaleMigrationReport r_base = simulate_urban_norm_migration(p_base);

    // B1: Exact 5 urban scale names and dimensions.
    const std::vector<std::string> expected_names = {
        "Person-Person",
        "Community-Person",
        "Community-Community",
        "City-Person",
        "City-City"};
    s.require("B1: Urban migration report has exact 5 scale names and matching vector dimensions",
              all_finite_urban(r_base) && r_base.source_scale == 0 &&
                  r_base.scale_names == expected_names &&
                  r_base.steady_norm_amplitude.size() == 5 &&
                  r_base.migration_efficiency.size() == 5 &&
                  r_base.rg_effective_scaling_exponent.size() == 5 &&
                  r_base.scale_rg_class.size() == 5 &&
                  r_base.scale_to_scale_migration_matrix.size() == 5);

    // B2: Exact [0, 1] 5x5 migration matrix with exact 1.0 diagonal.
    bool mat_bounds = true;
    bool mat_diag = true;
    for (std::size_t i = 0; i < 5; ++i) {
      if (r_base.scale_to_scale_migration_matrix[i].size() != 5) {
        mat_bounds = false;
        break;
      }
      for (std::size_t j = 0; j < 5; ++j) {
        const double v = r_base.scale_to_scale_migration_matrix[i][j];
        if (!(v >= 0.0 && v <= 1.0)) mat_bounds = false;
        if (i == j && std::fabs(v - 1.0) > 1e-12) mat_diag = false;
      }
    }
    s.require("B2: 5x5 scale_to_scale_migration_matrix has all entries in [0, 1] and exact 1.0 diagonal",
              mat_bounds && mat_diag);

    // B3: Person-Person source (scale 0) decays monotonically upward and matches matrix row 0.
    bool mono_decay = true;
    bool row0_match = true;
    for (std::size_t k = 0; k < 4; ++k) {
      if (!(r_base.steady_norm_amplitude[k] > r_base.steady_norm_amplitude[k + 1])) {
        mono_decay = false;
      }
    }
    for (std::size_t k = 0; k < 5; ++k) {
      if (std::fabs(r_base.migration_efficiency[k] -
                    r_base.scale_to_scale_migration_matrix[0][k]) > 1e-12) {
        row0_match = false;
      }
    }
    s.require("B3: Person-Person source decays across dissipative urban strata and matches matrix row 0",
              mono_decay && row0_match && r_base.steady_norm_amplitude[0] == 1.0 &&
                  r_base.steady_norm_amplitude[4] > 0.0);

    // B4: City-Person source (scale 3) peaks at 3 and propagates both downward and upward.
    UrbanScaleMigrationParams p_city = p_base;
    p_city.impulse_source_scale = 3;
    const UrbanScaleMigrationReport r_city = simulate_urban_norm_migration(p_city);

    s.require("B4: City-Person source peaks at scale 3 and propagates bidirectionally (3->2->1->0 & 3->4)",
              all_finite_urban(r_city) && r_city.source_scale == 3 &&
                  std::fabs(r_city.migration_efficiency[3] - 1.0) < 1e-12 &&
                  r_city.migration_efficiency[2] > r_city.migration_efficiency[1] &&
                  r_city.migration_efficiency[1] > r_city.migration_efficiency[0] &&
                  r_city.migration_efficiency[0] > 0.0 && r_city.migration_efficiency[4] > 0.0);

    // B5: Stronger upward RG weights strictly increase Person-Person -> City-Person migration.
    const std::vector<double> up_mults = {0.25, 0.75, 1.0, 2.2};
    std::vector<double> eff_0_to_3;
    std::vector<double> coh_up;
    for (double mult : up_mults) {
      UrbanScaleMigrationParams p_u = p_base;
      for (double& w : p_u.upward_rg_weights) w *= mult;
      const auto r_u = simulate_urban_norm_migration(p_u);
      eff_0_to_3.push_back(r_u.scale_to_scale_migration_matrix[0][3]);
      coh_up.push_back(r_u.overall_norm_coherence);
    }
    bool up_mono = true;
    for (std::size_t i = 0; i + 1 < eff_0_to_3.size(); ++i) {
      up_mono = up_mono && (eff_0_to_3[i] < eff_0_to_3[i + 1]) && (coh_up[i] < coh_up[i + 1]);
    }
    s.require("B5: Stronger upward RG weights strictly raise Person-Person -> City-Person migration efficiency",
              up_mono && eff_0_to_3.back() > 3.0 * eff_0_to_3.front());

    // B6: Stronger downward norm weights boost City-Person -> Person-Person and lower upward asymmetry.
    UrbanScaleMigrationParams p_dn_lo = p_base;
    p_dn_lo.downward_norm_weights = {0.10, 0.10, 0.10, 0.10};
    UrbanScaleMigrationParams p_dn_hi = p_base;
    p_dn_hi.downward_norm_weights = {1.20, 1.20, 1.20, 1.20};
    const auto r_dn_lo = simulate_urban_norm_migration(p_dn_lo);
    const auto r_dn_hi = simulate_urban_norm_migration(p_dn_hi);

    s.require("B6: Stronger downward weights raise M[3][0] and flip upward_vs_downward_asymmetry negative",
              r_dn_hi.scale_to_scale_migration_matrix[3][0] >
                  r_dn_lo.scale_to_scale_migration_matrix[3][0] &&
                  r_dn_lo.upward_vs_downward_asymmetry > 0.0 &&
                  r_dn_hi.upward_vs_downward_asymmetry < 0.0);

    // B7: Symmetric weights/couplings/friction yield zero asymmetry and persymmetric matrix M[i][j] == M[4-i][4-j].
    UrbanScaleMigrationParams p_sym;
    p_sym.scale_couplings = {0.80, 0.80, 0.80, 0.80, 0.80};
    p_sym.upward_rg_weights = {0.60, 0.60, 0.60, 0.60};
    p_sym.downward_norm_weights = {0.60, 0.60, 0.60, 0.60};
    p_sym.scale_friction = {0.15, 0.15, 0.15, 0.15, 0.15};
    const auto r_sym = simulate_urban_norm_migration(p_sym);

    double max_sym_err = 0.0;
    for (std::size_t i = 0; i < 5; ++i) {
      for (std::size_t j = 0; j < 5; ++j) {
        max_sym_err = std::max(max_sym_err,
                               std::fabs(r_sym.scale_to_scale_migration_matrix[i][j] -
                                         r_sym.scale_to_scale_migration_matrix[4 - i][4 - j]));
      }
    }
    s.check("B7: Symmetric urban RG parameters yield persymmetric matrix & zero asymmetry",
            std::max(max_sym_err, std::fabs(r_sym.upward_vs_downward_asymmetry)), 1e-9);

    // B8: High downward decree vs mismatched micro-regularity raises cross_scale_frustration_index.
    UrbanScaleMigrationParams p_frust_lo = p_base;
    p_frust_lo.downward_norm_weights = {0.05, 0.05, 0.05, 0.05};
    UrbanScaleMigrationParams p_frust_mid = p_base;
    p_frust_mid.downward_norm_weights = {0.45, 0.45, 0.45, 0.45};
    UrbanScaleMigrationParams p_frust_hi = p_base;
    p_frust_hi.downward_norm_weights = {1.50, 1.50, 1.50, 1.50};

    const auto r_frust_lo = simulate_urban_norm_migration(p_frust_lo);
    const auto r_frust_mid = simulate_urban_norm_migration(p_frust_mid);
    const auto r_frust_hi = simulate_urban_norm_migration(p_frust_hi);

    s.require("B8: Stronger downward decree colliding with micro-regularity strictly raises cross_scale_frustration_index",
              r_frust_lo.cross_scale_frustration_index < r_frust_mid.cross_scale_frustration_index &&
                  r_frust_mid.cross_scale_frustration_index <
                      r_frust_hi.cross_scale_frustration_index);

    // B9: RG effective scaling exponent classifies RELEVANT_MIGRATING, MARGINAL_PERSISTENT, IRRELEVANT_DECAYING.
    UrbanScaleMigrationParams p_rel;
    p_rel.scale_couplings = {0.96, 0.96, 0.96, 0.96, 0.96};
    p_rel.upward_rg_weights = {1.40, 1.40, 1.40, 1.40};
    p_rel.downward_norm_weights = {0.30, 0.30, 0.30, 0.30};
    p_rel.scale_friction = {0.02, 0.02, 0.02, 0.02, 0.02};
    const auto r_rel = simulate_urban_norm_migration(p_rel);

    UrbanScaleMigrationParams p_irr;
    p_irr.scale_couplings = {0.50, 0.50, 0.50, 0.50, 0.50};
    p_irr.upward_rg_weights = {0.20, 0.20, 0.20, 0.20};
    p_irr.downward_norm_weights = {0.10, 0.10, 0.10, 0.10};
    p_irr.scale_friction = {0.80, 0.80, 0.80, 0.80, 0.80};
    const auto r_irr = simulate_urban_norm_migration(p_irr);

    s.require("B9: RG scaling exponents distinguish RELEVANT_MIGRATING, MARGINAL_PERSISTENT, and IRRELEVANT_DECAYING",
              r_rel.scale_rg_class[0] == "RELEVANT_MIGRATING" &&
                  r_rel.rg_effective_scaling_exponent[0] > -0.35 &&
                  r_base.scale_rg_class[0] == "MARGINAL_PERSISTENT" &&
                  r_irr.scale_rg_class[0] == "IRRELEVANT_DECAYING" &&
                  r_irr.rg_effective_scaling_exponent[0] < -0.85);

    // B10: Raising scale_friction strictly lowers overall_norm_coherence and M[0][4].
    UrbanScaleMigrationParams p_fric_hi = p_base;
    for (double& f : p_fric_hi.scale_friction) f *= 3.0;
    const auto r_fric_hi = simulate_urban_norm_migration(p_fric_hi);
    s.require("B10: Higher scale_friction strictly lowers overall_norm_coherence and M[0][4]",
              r_fric_hi.overall_norm_coherence < r_base.overall_norm_coherence &&
                  r_fric_hi.scale_to_scale_migration_matrix[0][4] <
                      r_base.scale_to_scale_migration_matrix[0][4]);

    // B11: Linear impulse amplitude scaling with invariant normalized efficiency matrix.
    UrbanScaleMigrationParams p_amp2 = p_base;
    p_amp2.impulse_amplitude = 2.5;
    const auto r_amp2 = simulate_urban_norm_migration(p_amp2);
    double max_amp_err = 0.0;
    for (std::size_t k = 0; k < 5; ++k) {
      max_amp_err = std::max(
          max_amp_err,
          std::fabs(r_amp2.steady_norm_amplitude[k] - 2.5 * r_base.steady_norm_amplitude[k]));
    }
    s.check("B11: steady_norm_amplitude scales linearly with impulse_amplitude", max_amp_err, 1e-12);

    // B12: Exact determinism.
    const auto r_base_rep = simulate_urban_norm_migration(p_base);
    s.require("B12: Urban 5-scale simulator is bit-deterministic",
              r_base_rep.steady_norm_amplitude == r_base.steady_norm_amplitude &&
                  r_base_rep.cross_scale_frustration_index == r_base.cross_scale_frustration_index &&
                  r_base_rep.scale_to_scale_migration_matrix ==
                      r_base.scale_to_scale_migration_matrix);

    // B13: Zero inter-scale coupling yields identity matrix and zero frustration.
    UrbanScaleMigrationParams p_iso = p_base;
    p_iso.upward_rg_weights = {0.0, 0.0, 0.0, 0.0};
    p_iso.downward_norm_weights = {0.0, 0.0, 0.0, 0.0};
    const auto r_iso = simulate_urban_norm_migration(p_iso);
    double off_diag_max = 0.0;
    for (std::size_t i = 0; i < 5; ++i) {
      for (std::size_t j = 0; j < 5; ++j) {
        if (i != j) off_diag_max = std::max(off_diag_max, r_iso.scale_to_scale_migration_matrix[i][j]);
      }
    }
    s.require("B13: Zero inter-scale weights yield exact identity matrix and zero frustration",
              all_finite_urban(r_iso) && off_diag_max < 1e-12 &&
                  r_iso.cross_scale_frustration_index == 0.0 &&
                  std::fabs(r_iso.overall_norm_coherence - 0.2) < 1e-12);

    // B14: Zero impulse amplitude produces zero amplitudes and zero frustration.
    UrbanScaleMigrationParams p_zero_a = p_base;
    p_zero_a.impulse_amplitude = 0.0;
    const auto r_zero_a = simulate_urban_norm_migration(p_zero_a);
    s.require("B14: Zero impulse_amplitude yields zero steady amplitudes & frustration without NaN",
              all_finite_urban(r_zero_a) && r_zero_a.steady_norm_amplitude[0] == 0.0 &&
                  r_zero_a.overall_norm_coherence == 0.0 &&
                  r_zero_a.cross_scale_frustration_index == 0.0);

    // B15: Malformed / short / NaN / extreme-dt / out-of-range source inputs stay finite & bounded.
    UrbanScaleMigrationParams p_weird;
    p_weird.scale_couplings = {std::numeric_limits<double>::quiet_NaN()};
    p_weird.upward_rg_weights = {20.0, 20.0};
    p_weird.downward_norm_weights = {15.0};
    p_weird.scale_friction = {-1.0, std::numeric_limits<double>::infinity()};
    p_weird.impulse_source_scale = 99;
    p_weird.dt = 1.5;
    p_weird.steps = 60;
    const auto r_weird = simulate_urban_norm_migration(p_weird);
    bool weird_ok = all_finite_urban(r_weird) && r_weird.source_scale == 4;
    for (const auto& row : r_weird.scale_to_scale_migration_matrix) {
      for (double v : row) weird_ok = weird_ok && (v >= 0.0 && v <= 1.0);
    }
    s.require("B15: Malformed/NaN/large-dt urban inputs remain 100% finite and bounded in [0, 1]",
              weird_ok);
  }

  // ==========================================================================
  // (C) Non-Dualist Reflexive Meta-Structure Engine (Unified Tape Z)
  // ==========================================================================
  {
    // C1-C3: Default reflexive run spontaneously forms slow low-rank meta-structure while editable.
    const ReflexiveMetaNormParams p_def;
    const ReflexiveMetaNormReport r_def = simulate_reflexive_meta_norm(p_def);

    s.require("C1: Default reflexive unified tape emerges into REFLEXIVE_META_EQUILIBRIUM with timescale separation",
              all_finite_reflexive(r_def) && r_def.meta_structure_emerged &&
                  r_def.reflexive_regime == "REFLEXIVE_META_EQUILIBRIUM" &&
                  r_def.unified_coherence > 0.70 &&
                  r_def.instruction_data_timescale_ratio > 2.0);

    s.require("C2: Self-encoded operator K(Z) collapses spectral effective_meta_rank well below dim",
              r_def.effective_meta_rank >= 1.0 &&
                  r_def.effective_meta_rank < 2.2 &&
                  r_def.effective_meta_rank < 0.60 * static_cast<double>(p_def.dim));

    s.require("C3: Editable reflexive equilibrium maintains live Fourth-Channel rewrite activity & low ossification",
              r_def.rule_rewrite_activity > 0.005 && r_def.ossification_lock_index < 0.35);

    // C4: Zero self-encoding gain stays FLUID_UNDIFFERENTIATED.
    ReflexiveMetaNormParams p_zero_g = p_def;
    p_zero_g.self_encoding_gain = 0.0;
    const ReflexiveMetaNormReport r_zero_g = simulate_reflexive_meta_norm(p_zero_g);

    s.require("C4: Zero self_encoding_gain remains FLUID_UNDIFFERENTIATED with high meta-rank",
              all_finite_reflexive(r_zero_g) && !r_zero_g.meta_structure_emerged &&
                  r_zero_g.reflexive_regime == "FLUID_UNDIFFERENTIATED" &&
                  r_zero_g.unified_coherence < 0.45 &&
                  r_zero_g.effective_meta_rank > r_def.effective_meta_rank + 1.0);

    // C5: High noise dissolves meta-structure into FLUID_UNDIFFERENTIATED.
    ReflexiveMetaNormParams p_noisy = p_def;
    p_noisy.noise_sigma = 1.6;
    const ReflexiveMetaNormReport r_noisy = simulate_reflexive_meta_norm(p_noisy);

    s.require("C5: High noise dissolves emergent meta-structure into FLUID_UNDIFFERENTIATED",
              all_finite_reflexive(r_noisy) && !r_noisy.meta_structure_emerged &&
                  r_noisy.reflexive_regime == "FLUID_UNDIFFERENTIATED" &&
                  r_noisy.unified_coherence < r_def.unified_coherence - 0.30 &&
                  r_noisy.effective_meta_rank > r_def.effective_meta_rank + 0.8);

    // C6-C7: Sweeping read_only_lock from 0.0 -> 1.0 monotonically ossifies K(Z) and halts rewriting.
    const std::vector<double> locks = {0.0, 0.4, 0.8, 1.0};
    std::vector<ReflexiveMetaNormReport> lock_reps;
    lock_reps.reserve(locks.size());
    for (double lk : locks) {
      ReflexiveMetaNormParams p_lk = p_def;
      p_lk.read_only_lock = lk;
      lock_reps.push_back(simulate_reflexive_meta_norm(p_lk));
    }

    bool oss_inc = true;
    bool rw_dec = true;
    for (std::size_t i = 0; i + 1 < lock_reps.size(); ++i) {
      oss_inc = oss_inc && (lock_reps[i].ossification_lock_index <
                            lock_reps[i + 1].ossification_lock_index);
      rw_dec = rw_dec &&
               (lock_reps[i].rule_rewrite_activity > lock_reps[i + 1].rule_rewrite_activity);
    }

    s.require("C6: Sweeping read_only_lock 0.0 -> 1.0 strictly raises ossification & lowers rewrite activity",
              oss_inc && rw_dec);

    const auto& r_locked = lock_reps.back();
    s.require("C7: Full read_only_lock=1.0 yields OSSIFIED_READ_ONLY_RULE with zero rewrite activity",
              all_finite_reflexive(r_locked) &&
                  r_locked.reflexive_regime == "OSSIFIED_READ_ONLY_RULE" &&
                  r_locked.rule_rewrite_activity == 0.0 &&
                  std::fabs(r_locked.ossification_lock_index - 1.0) < 1e-12 &&
                  std::fabs(r_locked.effective_meta_rank - 1.0) < 1e-9);

    // C8: Zero rewrite_plasticity also ossifies the Fourth Channel even at read_only_lock=0.
    ReflexiveMetaNormParams p_no_plas = p_def;
    p_no_plas.rewrite_plasticity = 0.0;
    const auto r_no_plas = simulate_reflexive_meta_norm(p_no_plas);
    s.require("C8: Zero rewrite_plasticity freezes Fourth-Channel editing into OSSIFIED_READ_ONLY_RULE",
              all_finite_reflexive(r_no_plas) &&
                  r_no_plas.reflexive_regime == "OSSIFIED_READ_ONLY_RULE" &&
                  r_no_plas.rule_rewrite_activity == 0.0 &&
                  std::fabs(r_no_plas.ossification_lock_index - 1.0) < 1e-12);

    // C9: Higher rewrite_plasticity raises rule_rewrite_activity and narrows timescale separation.
    ReflexiveMetaNormParams p_pl_lo = p_def;
    p_pl_lo.rewrite_plasticity = 0.08;
    ReflexiveMetaNormParams p_pl_hi = p_def;
    p_pl_hi.rewrite_plasticity = 0.90;
    const auto r_pl_lo = simulate_reflexive_meta_norm(p_pl_lo);
    const auto r_pl_hi = simulate_reflexive_meta_norm(p_pl_hi);

    s.require("C9: Higher rewrite_plasticity raises rule_rewrite_activity and lowers timescale ratio",
              r_pl_hi.rule_rewrite_activity > r_pl_lo.rule_rewrite_activity &&
                  r_pl_hi.instruction_data_timescale_ratio <
                      r_pl_lo.instruction_data_timescale_ratio);

    // C10: Exact determinism.
    const auto r_def_rep = simulate_reflexive_meta_norm(p_def);
    s.require("C10: Reflexive meta-structure simulator is bit-deterministic",
              r_def_rep.instruction_data_timescale_ratio == r_def.instruction_data_timescale_ratio &&
                  r_def_rep.effective_meta_rank == r_def.effective_meta_rank &&
                  r_def_rep.rule_rewrite_activity == r_def.rule_rewrite_activity &&
                  r_def_rep.ossification_lock_index == r_def.ossification_lock_index &&
                  r_def_rep.unified_coherence == r_def.unified_coherence);

    // C11: Edge & degenerate cases (n_nodes=1, dim=1, noise=0, n_nodes=0, NaN).
    ReflexiveMetaNormParams p_one;
    p_one.n_nodes = 1;
    p_one.dim = 1;
    p_one.noise_sigma = 0.0;
    const auto r_one = simulate_reflexive_meta_norm(p_one);

    ReflexiveMetaNormParams p_det = p_def;
    p_det.noise_sigma = 0.0;
    const auto r_det = simulate_reflexive_meta_norm(p_det);

    ReflexiveMetaNormParams p_empty;
    p_empty.n_nodes = 0;
    p_empty.steps = 0;
    const auto r_empty = simulate_reflexive_meta_norm(p_empty);

    ReflexiveMetaNormParams p_rnan;
    p_rnan.self_encoding_gain = std::numeric_limits<double>::quiet_NaN();
    p_rnan.read_only_lock = std::numeric_limits<double>::infinity();
    p_rnan.steps = 50;
    const auto r_rnan = simulate_reflexive_meta_norm(p_rnan);

    s.require("C11: Reflexive edge cases (N=1, dim=1, noise=0, N=0, NaN) remain 100% NaN/Inf-free",
              all_finite_reflexive(r_one) && all_finite_reflexive(r_det) &&
                  r_det.meta_structure_emerged && all_finite_reflexive(r_empty) &&
                  all_finite_reflexive(r_rnan));
  }

  return s.done();
}
