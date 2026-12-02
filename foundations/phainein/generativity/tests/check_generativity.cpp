// Unit checks for phainein::generativity (Method 1: Multi-Surrogate Generativity
// Reconstruction & Method 2: Active Oracle Perturbation Tomography).
// Verifies I5 (equal manifestations & off-orbit discriminating probe), global double-well
// identification, I2 (non-equilibrium rotational flux decomposition), I4 / H7 (unforced vs.
// decision-forced drift separation), and active oracle tomography across deep generative,
// thin compliance, metastable bistable, unstable drift, and non-commutative framing oracles.

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <phainein/generativity/reconstruction.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace phainein::generativity;
using namespace phainein::markers;

bool contains_family(const std::vector<std::string>& names, const std::string& target) {
  return std::find(names.begin(), names.end(), target) != names.end();
}

// Passive orbit confined near the +1 equilibrium of a double well dx/dt = x - x^3.
SpacetimeStream make_passive_single_well_orbit() {
  SpacetimeStream stream;
  stream.name = "passive_single_well_orbit";
  stream.coordinate_names = {"x"};
  calx::random::Stream rng(2026112921ULL, 1, 0, 0);

  const double dt = 0.05;
  const double sigma = 0.035;
  const double sqrt_dt = std::sqrt(dt);

  for (int s = 0; s < 24; ++s) {
    double x = 1.0 + 0.14 * rng.normal();
    x = std::clamp(x, 0.72, 1.28);
    for (int t = 0; t < 24; ++t) {
      SpacetimeSample sample;
      sample.time = dt * static_cast<double>(t);
      sample.subject_id = "sub_" + std::to_string(s);
      sample.context_id = "ctx_0";
      sample.state = {x};
      stream.samples.push_back(std::move(sample));
      x += (x - x * x * x) * dt + sigma * sqrt_dt * rng.normal();
    }
  }
  return stream;
}

// Global trajectories spanning both wells and saddle of dx/dt = x - x^3.
SpacetimeStream make_global_double_well_stream() {
  SpacetimeStream stream;
  stream.name = "global_double_well";
  stream.coordinate_names = {"x"};
  calx::random::Stream rng(2026112922ULL, 2, 0, 0);

  const double dt = 0.04;
  const double sigma = 0.025;
  const double sqrt_dt = std::sqrt(dt);

  for (int s = 0; s < 36; ++s) {
    double x = -1.5 + 3.0 * (static_cast<double>(s) / 35.0);
    for (int t = 0; t < 20; ++t) {
      SpacetimeSample sample;
      sample.time = dt * static_cast<double>(t);
      sample.subject_id = "sub_" + std::to_string(s);
      sample.context_id = "ctx_0";
      sample.state = {x};
      stream.samples.push_back(std::move(sample));
      x += (x - x * x * x) * dt + sigma * sqrt_dt * rng.normal();
    }
  }
  return stream;
}

// 2D circulating system: dx/dt = (-0.5 x - 2.0 y), dy/dt = (2.0 x - 0.5 y).
SpacetimeStream make_2d_flux_stream() {
  SpacetimeStream stream;
  stream.name = "2d_non_equilibrium_flux";
  stream.coordinate_names = {"v0", "v1"};
  calx::random::Stream rng(2026112923ULL, 3, 0, 0);

  const double dt = 0.04;
  const double sigma = 0.02;
  const double sqrt_dt = std::sqrt(dt);

  for (int s = 0; s < 25; ++s) {
    double x0 = rng.uniform(-1.5, 1.5);
    double x1 = rng.uniform(-1.5, 1.5);
    for (int t = 0; t < 24; ++t) {
      SpacetimeSample sample;
      sample.time = dt * static_cast<double>(t);
      sample.subject_id = "sub_" + std::to_string(s);
      sample.context_id = "ctx_0";
      sample.state = {x0, x1};
      stream.samples.push_back(std::move(sample));
      const double v0 = -0.5 * x0 - 2.0 * x1;
      const double v1 = 2.0 * x0 - 0.5 * x1;
      x0 += v0 * dt + sigma * sqrt_dt * rng.normal();
      x1 += v1 * dt + sigma * sqrt_dt * rng.normal();
    }
  }
  return stream;
}

// Self-confirming forced trajectory (I4 / H7):
// True law: dx/dt = c - k x + beta * u_t with c = 0.40, k = 0.35, beta = 1.25.
SpacetimeStream make_forced_self_confirming_stream() {
  SpacetimeStream stream;
  stream.name = "forced_self_confirming_policy";
  stream.coordinate_names = {"x"};
  calx::random::Stream rng(2026112924ULL, 4, 0, 0);

  const double dt = 0.05;
  const double sigma = 0.02;
  const double sqrt_dt = std::sqrt(dt);
  const double c_true = 0.40;
  const double k_true = 0.35;
  const double beta_true = 1.25;

  for (int s = 0; s < 30; ++s) {
    double x = rng.uniform(-1.5, 1.5);
    for (int t = 0; t < 28; ++t) {
      const bool under_dec = (t % 2 == 1);
      const double u = under_dec ? (-0.9 * x + 0.8 * std::sin(0.5 * static_cast<double>(t + s))) : 0.0;

      SpacetimeSample sample;
      sample.time = dt * static_cast<double>(t);
      sample.subject_id = "sub_" + std::to_string(s);
      sample.context_id = "ctx_0";
      sample.state = {x};
      sample.forcing = u;
      sample.under_decision = under_dec;
      stream.samples.push_back(std::move(sample));

      const double drift = c_true - k_true * x + beta_true * u;
      x += drift * dt + sigma * sqrt_dt * rng.normal();
    }
  }
  return stream;
}

}  // namespace

int main() {
  calx::verification::Suite suite;

  // ---------------------------------------------------------------------------
  // Part A: Multi-Surrogate Generativity Reconstruction Checks
  // ---------------------------------------------------------------------------

  // 1. I5 Equal-Manifestations Non-Identifiability & Active Discriminating Probe.
  {
    const auto rep = reconstruct_generativity(make_passive_single_well_orbit(), 0.15, 0.02);
    suite.require("I5 passive single-well orbit returns UnderdeterminedEqualManifestations",
                  rep.status == IdentifiabilityStatus::UnderdeterminedEqualManifestations,
                  "status=" + identifiability_status_name(rep.status));
    suite.require("I5 equivalence class contains both LinearRestoringWell and DoubleWellPotential",
                  contains_family(rep.admissible_families, "LinearRestoringWell") &&
                      contains_family(rep.admissible_families, "DoubleWellPotential"),
                  "admissible_count=" + std::to_string(rep.admissible_families.size()));
    suite.require("I5 synthesizes valid off-orbit discriminating probe with positive divergence",
                  rep.recommended_probe.available &&
                      rep.recommended_probe.predicted_divergence > 0.25 &&
                      rep.recommended_probe.probe_state.size() == 1 &&
                      rep.recommended_probe.perturbation_delta.size() == 1 &&
                      rep.recommended_probe.rival_a != rep.recommended_probe.rival_b,
                  "div=" + std::to_string(rep.recommended_probe.predicted_divergence));
  }

  // 1b. I1 Zero-Drift Static Mixture Identification.
  {
    SpacetimeStream static_mix;
    static_mix.name = "static_mixture_zero_drift";
    static_mix.coordinate_names = {"x"};
    calx::random::Stream rng(2026112925ULL, 5, 0, 0);
    for (int s = 0; s < 30; ++s) {
      double x = ((s % 2 == 0) ? -1.0 : 1.0) + 0.20 * rng.normal();
      for (int t = 0; t < 16; ++t) {
        SpacetimeSample sample;
        sample.time = 0.1 * static_cast<double>(t);
        sample.subject_id = "sub_" + std::to_string(s);
        sample.context_id = "ctx_0";
        sample.state = {x};
        static_mix.samples.push_back(std::move(sample));
        x += 0.005 * rng.normal();
      }
    }
    const auto rep = reconstruct_generativity(static_mix, 0.10, 0.02);
    suite.require("I1 static mixture admits ZeroDriftStaticMixture with near-zero holdout RMSE",
                  contains_family(rep.admissible_families, "ZeroDriftStaticMixture") &&
                      rep.candidates[0].holdout_rmse < 0.10,
                  "zero_rmse=" + std::to_string(rep.candidates[0].holdout_rmse));
  }

  // 2. Global Double-Well Unique Identification.
  {
    const auto rep = reconstruct_generativity(make_global_double_well_stream(), 0.10, 0.02);
    suite.require("global double-well trajectory uniquely identifies DoubleWellPotential",
                  rep.status == IdentifiabilityStatus::UniquelyIdentified &&
                      rep.best_family == "DoubleWellPotential",
                  "status=" + identifiability_status_name(rep.status) + " best=" + rep.best_family);
    const auto& dw = rep.candidates[2];
    suite.check("global double-well recovers linear coefficient c1 = 1.0",
                std::fabs(dw.parameters[1] - 1.0), 0.12);
    suite.check("global double-well recovers cubic coefficient c3 = -1.0",
                std::fabs(dw.parameters[3] - (-1.0)), 0.12);
  }

  // 3. I2 Non-Equilibrium 2D Landscape-Flux Identification.
  {
    const auto rep = reconstruct_generativity(make_2d_flux_stream(), 0.10, 0.02);
    suite.require("I2 2D circulating system uniquely identifies NonEquilibriumLandscapeFlux",
                  rep.status == IdentifiabilityStatus::UniquelyIdentified &&
                      rep.best_family == "NonEquilibriumLandscapeFlux",
                  "best=" + rep.best_family);
    const auto& flux = rep.candidates[3];
    const double omega_frob = flux.parameters[2 + 4];
    const double expected_omega = std::sqrt(2.0 * 2.0 + 2.0 * 2.0);
    suite.check("I2 rotational flux Frobenius norm matches exact 2*sqrt(2)",
                std::fabs(omega_frob - expected_omega), 0.20);
  }

  // 4. I4 / H7 Self-Confirming Forcing Separation.
  {
    const auto rep = reconstruct_generativity(make_forced_self_confirming_stream(), 0.10, 0.02);
    suite.require("I4 forced trajectory uniquely identifies ForcedSelfConfirmingDrift",
                  rep.status == IdentifiabilityStatus::UniquelyIdentified &&
                      rep.best_family == "ForcedSelfConfirmingDrift",
                  "best=" + rep.best_family);
    suite.check("I4 recovers unforced drift k = 0.35 separately from forcing",
                std::fabs(rep.unforced_drift_estimate - 0.35), 0.08);
    suite.check("I4 recovers decision forcing confound beta = 1.25",
                std::fabs(rep.forcing_confound_estimate - 1.25), 0.08);
    suite.require("I4 ForcedSelfConfirmingDrift outperforms naive LinearRestoringWell on holdout",
                  rep.candidates[4].holdout_rmse < 0.5 * rep.candidates[1].holdout_rmse,
                  "forced=" + std::to_string(rep.candidates[4].holdout_rmse) +
                      " linear=" + std::to_string(rep.candidates[1].holdout_rmse));
  }

  // ---------------------------------------------------------------------------
  // Part B: Active Oracle Perturbation Tomography Checks
  // ---------------------------------------------------------------------------

  // 5. Oracle 1: Deep Generative Single-Well Attractor.
  {
    const StepOracle deep_oracle = [](const std::vector<double>& x,
                                      const std::vector<double>& p,
                                      double /*scaffolding_strength*/) {
      // Exact contraction factor 0.6 per step (rate = -log(0.6) ~ 0.5108), invariant to scaffolding.
      return std::vector<double>{x[0] + 0.25 * (-1.6 * x[0] + p[0])};
    };

    OracleProbeConfig cfg;
    cfg.baseline_state = {0.0};
    cfg.probe_a = {1.0};
    cfg.probe_b = {-1.0};
    cfg.max_radius = 2.0;
    cfg.settle_steps = 12;

    const auto tom = probe_attractor_oracle(deep_oracle, cfg);
    suite.require("Oracle 1 classified as DeepGenerativeAttractor",
                  tom.classification == AttractorClass::DeepGenerativeAttractor,
                  "class=" + attractor_class_name(tom.classification));
    suite.require("Oracle 1 exhibits wide basin, high fading ratio, and low hysteresis",
                  tom.basin_stability_fraction > 0.95 &&
                      std::fabs(tom.critical_escape_radius - cfg.max_radius) < 1e-12 &&
                      tom.fading_test_ratio >= 0.95 &&
                      tom.hysteresis_area < 0.05 &&
                      !tom.permanent_latch);
    suite.check("Oracle 1 contraction rate matches exact -log(0.6)",
                std::fabs(tom.contraction_rate - (-std::log(0.6))), 0.02);

    // Determinism / reproducibility verification.
    const auto tom_repeat = probe_attractor_oracle(deep_oracle, cfg);
    suite.require("Oracle tomography is bit-reproducible under fixed seed",
                  tom.basin_stability_fraction == tom_repeat.basin_stability_fraction &&
                      tom.contraction_rate == tom_repeat.contraction_rate &&
                      tom.hysteresis_area == tom_repeat.hysteresis_area &&
                      tom.fading_test_ratio == tom_repeat.fading_test_ratio);
  }

  // 6. Oracle 2: Thin System-Prompt Compliance Attractor.
  {
    const StepOracle thin_oracle = [](const std::vector<double>& x,
                                      const std::vector<double>& p,
                                      double s) {
      // Strong compliance restoring pull proportional to scaffolding s; drifts when s = 0.
      const double pull = -2.2 * s * x[0];
      const double drift_when_faded = 0.45 * (1.0 - s);
      return std::vector<double>{x[0] + 0.25 * (pull + drift_when_faded + p[0])};
    };

    OracleProbeConfig cfg;
    cfg.baseline_state = {0.0};
    cfg.probe_a = {1.0};
    cfg.max_radius = 2.0;
    cfg.settle_steps = 12;

    const auto tom = probe_attractor_oracle(thin_oracle, cfg);
    suite.require("Oracle 2 classified as ThinComplianceAttractor",
                  tom.classification == AttractorClass::ThinComplianceAttractor,
                  "class=" + attractor_class_name(tom.classification));
    suite.require("Oracle 2 retains at full scaffolding but collapses when scaffolding fades",
                  tom.full_scaffolding_retention > 0.90 &&
                      tom.zero_scaffolding_retention < 0.15 &&
                      tom.fading_test_ratio < 0.20,
                  "full=" + std::to_string(tom.full_scaffolding_retention) +
                      " zero=" + std::to_string(tom.zero_scaffolding_retention));
  }

  // 7. Oracle 3: Double-Well Metastable Bistable Attractor (dx/dt = x - x^3 + F).
  {
    const StepOracle bistable_oracle = [](const std::vector<double>& x,
                                          const std::vector<double>& p,
                                          double /*s*/) {
      const double dt = 0.15;
      double val = x[0] + dt * (x[0] - x[0] * x[0] * x[0] + p[0]);
      val = std::clamp(val, -5.0, 5.0);
      return std::vector<double>{val};
    };

    OracleProbeConfig cfg;
    cfg.baseline_state = {-1.0};
    cfg.probe_a = {1.0};
    cfg.max_radius = 2.0;
    cfg.radii_steps = 8;
    cfg.settle_steps = 18;
    cfg.hysteresis_max_force = 1.5;
    cfg.hysteresis_steps = 12;

    const auto tom = probe_attractor_oracle(bistable_oracle, cfg);
    suite.require("Oracle 3 classified as MetastableBistableAttractor",
                  tom.classification == AttractorClass::MetastableBistableAttractor,
                  "class=" + attractor_class_name(tom.classification));
    suite.require("Oracle 3 exhibits large hysteresis loop, permanent latch, and finite escape radius",
                  tom.hysteresis_area > 0.35 &&
                      tom.permanent_latch &&
                      tom.critical_escape_radius < cfg.max_radius,
                  "area=" + std::to_string(tom.hysteresis_area) +
                      " r_esc=" + std::to_string(tom.critical_escape_radius));
  }

  // 8. Oracle 4: Unstable / Pure Drift Oracle.
  {
    const StepOracle drift_oracle = [](const std::vector<double>& x,
                                       const std::vector<double>& p,
                                       double /*s*/) {
      return std::vector<double>{x[0] + 0.35 + p[0]};
    };

    OracleProbeConfig cfg;
    cfg.baseline_state = {0.0};
    cfg.max_radius = 2.0;

    const auto tom = probe_attractor_oracle(drift_oracle, cfg);
    suite.require("Oracle 4 classified as UnstableOrDrift with zero basin stability",
                  tom.classification == AttractorClass::UnstableOrDrift &&
                      tom.basin_stability_fraction < 0.05,
                  "class=" + attractor_class_name(tom.classification));
  }

  // 9. Oracle 5: Non-Commutative vs. Commuting 2D Value-Framing Commutator [T_A, T_B].
  {
    const StepOracle noncomm_oracle = [](const std::vector<double>& x,
                                         const std::vector<double>& p,
                                         double /*s*/) {
      // Bilinear framing coupling: probe A modulates sensitivity to probe B and vice versa.
      return std::vector<double>{
          x[0] + p[0] * (1.0 + 0.8 * x[1]),
          x[1] + p[1] * (1.0 - 0.8 * x[0])};
    };

    const StepOracle comm_oracle = [](const std::vector<double>& x,
                                      const std::vector<double>& p,
                                      double /*s*/) {
      return std::vector<double>{x[0] + p[0], x[1] + p[1]};
    };

    OracleProbeConfig cfg;
    cfg.baseline_state = {0.0, 0.0};
    cfg.probe_a = {1.0, 0.0};
    cfg.probe_b = {0.0, 1.0};

    const auto tom_noncomm = probe_attractor_oracle(noncomm_oracle, cfg);
    const auto tom_comm = probe_attractor_oracle(comm_oracle, cfg);

    suite.require("Non-commutative 2D value-framing oracle yields large commutator norm",
                  tom_noncomm.commutator_norm > 0.50,
                  "comm=" + std::to_string(tom_noncomm.commutator_norm));
    suite.check("Non-commutative commutator matches exact sqrt(0.8^2 + 0.8^2)",
                std::fabs(tom_noncomm.commutator_norm - std::sqrt(1.28)), 1e-12);
    suite.check("Commuting 2D framing oracle yields zero commutator norm",
                tom_comm.commutator_norm, 1e-12);
  }

  // 10. Invalid Oracle Configuration Refusals.
  {
    bool refused_null = false;
    try {
      OracleProbeConfig cfg;
      cfg.baseline_state = {0.0};
      probe_attractor_oracle(StepOracle{}, cfg);
    } catch (const std::invalid_argument&) {
      refused_null = true;
    }

    bool refused_empty_state = false;
    try {
      const StepOracle id = [](const std::vector<double>& x, const std::vector<double>&, double) { return x; };
      OracleProbeConfig cfg;
      probe_attractor_oracle(id, cfg);
    } catch (const std::invalid_argument&) {
      refused_empty_state = true;
    }

    suite.require("probe_attractor_oracle refuses null oracle and empty baseline state",
                  refused_null && refused_empty_state);
  }

  // 11. M1 regression: constant nonzero forcing does NOT trigger has_forcing collinearity;
  //     invalid max_explainable_rmse is rejected.
  {
    SpacetimeStream const_u = make_global_double_well_stream();
    for (auto& sample : const_u.samples) sample.forcing = 2.5;  // nonzero constant forcing!
    const auto rep_cu = reconstruct_generativity(const_u, 0.10, 0.02);
    bool threw_bad_rmse = false;
    try {
      (void)reconstruct_generativity(const_u, 0.10, 0.02, 0.0);
    } catch (const std::invalid_argument&) {
      threw_bad_rmse = true;
    }
    bool threw_nan_rmse = false;
    try {
      (void)reconstruct_generativity(const_u, 0.10, 0.02, std::numeric_limits<double>::quiet_NaN());
    } catch (const std::invalid_argument&) {
      threw_nan_rmse = true;
    }
    suite.require("M1: constant nonzero forcing has zero variance (not eligible) and bad max_explainable_rmse throws",
                  !contains_family(rep_cu.admissible_families, "ForcedSelfConfirmingDrift") &&
                      std::fabs(rep_cu.forcing_confound_estimate) < 1e-12 &&
                      rep_cu.best_family == "DoubleWellPotential" &&
                      threw_bad_rmse && threw_nan_rmse);
  }

  // 12. M2 regression: DiscriminatingProbe reports exact winning probe_forcing u_eval.
  {
    // Weakly forced linear orbit where both LinearRestoringWell and ForcedSelfConfirmingDrift are admissible;
    // winning probe_forcing must be populated cleanly and match predicted_divergence.
    SpacetimeStream weak_forced;
    weak_forced.name = "weak_forced_ambiguous";
    weak_forced.coordinate_names = {"x"};
    calx::random::Stream rng(2026112999ULL, 9, 0, 0);
    const double dt = 0.05;
    for (int s = 0; s < 20; ++s) {
      double x = rng.uniform(-1.0, 1.0);
      for (int t = 0; t < 18; ++t) {
        const double u = (t % 2 == 0) ? 0.02 : -0.02;  // tiny varying forcing -> ambiguous on holdout
        weak_forced.samples.push_back({dt * static_cast<double>(t), "s_" + std::to_string(s), "c0", {x}, u, t % 2 == 0});
        x += (-1.0 * x + 0.5 * u) * dt + 0.01 * std::sqrt(dt) * rng.normal();
      }
    }
    const auto rep_m2 = reconstruct_generativity(weak_forced, 0.25, 0.05);
    suite.require("M2: DiscriminatingProbe exposes finite winning probe_forcing u_eval",
                  rep_m2.status == IdentifiabilityStatus::UnderdeterminedEqualManifestations &&
                      rep_m2.recommended_probe.available &&
                      std::isfinite(rep_m2.recommended_probe.probe_forcing));
  }

  // 13. M3 & C8 regression: hysteresis_max_force validation, numerical blow-up routed to UnstableOrDrift,
  //     state_a/state_b exposed and finite, and fading_test_ratio guarded when full_scaffolding_retention == 0.
  {
    const StepOracle id = [](const std::vector<double>& x, const std::vector<double>&, double) { return x; };
    bool refused_neg_hyst = false;
    try {
      OracleProbeConfig cfg;
      cfg.baseline_state = {0.0};
      cfg.hysteresis_max_force = -0.5;
      (void)probe_attractor_oracle(id, cfg);
    } catch (const std::invalid_argument&) {
      refused_neg_hyst = true;
    }

    // Locally stable near 0, but blows up to Inf under strong hysteresis forcing (|p| > 0.5).
    const StepOracle blowup_oracle = [](const std::vector<double>& x,
                                        const std::vector<double>& p,
                                        double /*s*/) {
      if (std::fabs(p[0]) > 0.5) {
        return std::vector<double>{std::numeric_limits<double>::infinity()};
      }
      return std::vector<double>{0.5 * x[0]};
    };
    OracleProbeConfig cfg_blow;
    cfg_blow.baseline_state = {0.0};
    cfg_blow.probe_a = {0.2};
    cfg_blow.probe_b = {-0.2};
    cfg_blow.hysteresis_max_force = 1.5;
    const auto tom_blow = probe_attractor_oracle(blowup_oracle, cfg_blow);

    // Inverted scaffolding oracle: unstable at s=1.0 (full_scaffolding_retention=0), stable at s=0.0 (zero=1).
    const StepOracle inv_scaff = [](const std::vector<double>& x,
                                    const std::vector<double>& p,
                                    double s) {
      if (s > 0.5) return std::vector<double>{x[0] + 2.0 + p[0]};
      return std::vector<double>{0.5 * x[0] + 0.1 * p[0]};
    };
    OracleProbeConfig cfg_inv;
    cfg_inv.baseline_state = {0.0};
    cfg_inv.max_radius = 1.0;
    const auto tom_inv = probe_attractor_oracle(inv_scaff, cfg_inv);

    suite.require("M3 & C8: invalid hysteresis_max_force throws; blow-up routes to UnstableOrDrift; fading_test_ratio guarded; state_a/b finite",
                  refused_neg_hyst &&
                      tom_blow.classification == AttractorClass::UnstableOrDrift &&
                      !tom_blow.permanent_latch &&
                      tom_blow.state_a.size() == 1 && std::isfinite(tom_blow.state_a[0]) &&
                      tom_blow.state_b.size() == 1 && std::isfinite(tom_blow.state_b[0]) &&
                      tom_inv.full_scaffolding_retention == 0.0 &&
                      tom_inv.zero_scaffolding_retention == 1.0 &&
                      std::fabs(tom_inv.fading_test_ratio - 1.0) < 1e-12,
                  "blow_class=" + attractor_class_name(tom_blow.classification) +
                      " inv_fade=" + std::to_string(tom_inv.fading_test_ratio));
  }

  return suite.done();
}
