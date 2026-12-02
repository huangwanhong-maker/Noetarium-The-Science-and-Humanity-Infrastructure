// Comprehensive pure C++20 verification suite for ploke::criticality (ADR 0192):
//   - Clauset-Shalizi-Newman (2009) continuous power-law MLE, KS goodness-of-fit bootstrap,
//     exponential / left-truncated lognormal / truncated power-law (32-pt Gauss-Legendre)
//     competitors, Vuong (1989) normalized LR tests, nested Wilks deviance test, and
//     calibrated humble 4-tier verdict across synthetic PL, LN, Exp, TPL, and edge cases.
//   - Wilting & Priesemann (2018) multistep-regression (MR) branching-ratio invariance under
//     15% binomial subsampling, Kendall / Marriott-Pope finite-sample AR(1) bias, and
//     Huang's Near-Unit-Root Triple Bind safety-overstatement ratio (DOI: 10.17613/rkhds-w4z64).
//   - Coupled asymmetric counter-perturbation network SDE (Huang 2026 Claim 1.1 & Hypothesis 1.2)
//     phase sweep verifying lock-in, near-critical reconfigurability, and supercritical turbulence.

#include <ploke/criticality.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <string>
#include <vector>

using namespace ploke::criticality;

namespace {

bool all_finite_tail(const TailFitReport& r) {
  return std::isfinite(r.xmin) && std::isfinite(r.alpha) && std::isfinite(r.alpha_se) &&
         std::isfinite(r.ks_stat) && std::isfinite(r.gof_p_value) && std::isfinite(r.pl_ll) &&
         std::isfinite(r.exp_lambda) && std::isfinite(r.exp_ll) && std::isfinite(r.ln_mu) &&
         std::isfinite(r.ln_sigma) && std::isfinite(r.ln_ll) && std::isfinite(r.tpl_alpha) &&
         std::isfinite(r.tpl_lambda) && std::isfinite(r.tpl_ll) &&
         std::isfinite(r.vuong_pl_vs_exp.R) && std::isfinite(r.vuong_pl_vs_exp.p_value) &&
         std::isfinite(r.vuong_pl_vs_ln.R) && std::isfinite(r.vuong_pl_vs_ln.p_value) &&
         std::isfinite(r.vuong_tpl_vs_ln.R) && std::isfinite(r.vuong_tpl_vs_ln.p_value) &&
         std::isfinite(r.vuong_tpl_vs_exp.R) && std::isfinite(r.vuong_tpl_vs_exp.p_value) &&
         std::isfinite(r.tpl_vs_pl_lr) && std::isfinite(r.tpl_vs_pl_p);
}

bool all_finite_mr(const MRBranchingReport& r) {
  bool ok = std::isfinite(r.m_mr) && std::isfinite(r.tau_mr) && std::isfinite(r.chi_mr) &&
            std::isfinite(r.intercept_b) && std::isfinite(r.r2_fit) &&
            std::isfinite(r.m_naive_ar1) && std::isfinite(r.ar1_kendall_bias) &&
            std::isfinite(r.true_recovery_rate_est) && std::isfinite(r.biased_recovery_rate) &&
            std::isfinite(r.safety_overstatement_ratio);
  for (double s : r.lag_slopes) ok = ok && std::isfinite(s);
  return ok;
}

bool all_finite_cp(const CounterPerturbationReport& r) {
  bool ok = std::isfinite(r.mean_abs_order) && std::isfinite(r.susceptibility_fd) &&
            std::isfinite(r.lock_in_fraction) && std::isfinite(r.basin_escape_rate) &&
            std::isfinite(r.repertoire_entropy) && std::isfinite(r.mr_branching_m) &&
            std::isfinite(r.mr_chi) && std::isfinite(r.effective_participation);
  for (double v : r.order_series) ok = ok && std::isfinite(v);
  return ok;
}

// Exact deterministic Poisson draw using chunked Knuth product (exact for any lambda >= 0).
int sample_poisson(detail::DeterministicRng& rng, double lambda) {
  if (!(lambda > 0.0)) return 0;
  int total = 0;
  double rem = lambda;
  constexpr double kStep = 10.0;
  const double exp_neg_step = std::exp(-kStep);
  while (rem > kStep) {
    double p = 1.0;
    int k = 0;
    do {
      ++k;
      p *= std::max(rng.uniform01(), 1e-16);
    } while (p > exp_neg_step);
    total += (k - 1);
    rem -= kStep;
  }
  const double exp_neg_rem = std::exp(-rem);
  double p = 1.0;
  int k = 0;
  do {
    ++k;
    p *= std::max(rng.uniform01(), 1e-16);
  } while (p > exp_neg_rem);
  total += (k - 1);
  return total;
}

// Exact deterministic Binomial(n, p) draw.
int sample_binomial(detail::DeterministicRng& rng, int n, double p) {
  int hits = 0;
  for (int i = 0; i < n; ++i) {
    if (rng.uniform01() < p) ++hits;
  }
  return hits;
}

std::vector<double> generate_power_law(std::size_t n, double xmin, double alpha, std::uint64_t seed) {
  detail::DeterministicRng rng(seed);
  std::vector<double> out(n);
  const double inv_am1 = 1.0 / (alpha - 1.0);
  for (std::size_t i = 0; i < n; ++i) {
    const double u = rng.uniform01();
    out[i] = xmin * std::pow(std::max(1.0 - u, 1e-15), -inv_am1);
  }
  return out;
}

std::vector<double> generate_exponential(std::size_t n, double xmin, double lambda, std::uint64_t seed) {
  detail::DeterministicRng rng(seed);
  std::vector<double> out(n);
  for (std::size_t i = 0; i < n; ++i) {
    const double u = rng.uniform01();
    out[i] = xmin - std::log(std::max(1.0 - u, 1e-15)) / lambda;
  }
  return out;
}

std::vector<double> generate_lognormal(std::size_t n, double mu, double sigma, std::uint64_t seed) {
  detail::DeterministicRng rng(seed);
  std::vector<double> out(n);
  for (std::size_t i = 0; i < n; ++i) {
    out[i] = std::exp(mu + sigma * rng.normal01());
  }
  return out;
}

// Exact rejection sampler for p(x) \propto x^{-alpha} * exp(-lambda * x) on [xmin, inf).
std::vector<double> generate_truncated_power_law(std::size_t n, double xmin, double alpha,
                                                 double lambda, std::uint64_t seed) {
  detail::DeterministicRng rng(seed);
  std::vector<double> out;
  out.reserve(n);
  const double inv_am1 = 1.0 / (alpha - 1.0);
  while (out.size() < n) {
    const double u = rng.uniform01();
    const double x = xmin * std::pow(std::max(1.0 - u, 1e-15), -inv_am1);
    const double accept_prob = std::exp(-lambda * (x - xmin));
    if (rng.uniform01() <= accept_prob) {
      out.push_back(x);
    }
  }
  return out;
}

std::vector<double> generate_ar1(std::size_t n, double m, double sigma, std::uint64_t seed,
                                 int burn_in = 200) {
  detail::DeterministicRng rng(seed);
  double x = 0.0;
  for (int i = 0; i < burn_in; ++i) {
    x = m * x + sigma * rng.normal01();
  }
  std::vector<double> out(n);
  for (std::size_t i = 0; i < n; ++i) {
    x = m * x + sigma * rng.normal01();
    out[i] = x;
  }
  return out;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // =========================================================================
  // 1. Numerical Kernel Precision: 32-pt Gauss-Legendre, TPL Integral & Normal SF
  // =========================================================================
  {
    // Check 1: 32-pt Gauss-Legendre integrates x^62 over [-1, 1] to machine precision.
    const double integral_x62 =
        detail::gauss_legendre_32([](double x) { return std::pow(x, 62); }, -1.0, 1.0);
    s.check("A0a: 32-pt Gauss-Legendre exactness on x^62 over [-1, 1]",
            integral_x62 - (2.0 / 63.0), 1e-14);

    // Check 2: TPL normalization I(1.5, a) vs exact closed form 2 - 2*sqrt(pi*a)*exp(a)*erfc(sqrt(a)).
    double max_rel_err = 0.0;
    for (double a : {1e-8, 1e-4, 1e-2, 0.1, 1.0, 10.0}) {
      const double approx = detail::tpl_integral_I(1.5, a);
      const double exact = 2.0 - 2.0 * std::sqrt(std::numbers::pi * a) * std::exp(a) *
                                     std::erfc(std::sqrt(a));
      max_rel_err = std::max(max_rel_err, std::fabs(approx - exact) / exact);
    }
    s.check("A0b: TPL quadrature I(1.5, a) max relative error across a in [1e-8, 10]",
            max_rel_err, 1e-12);

    // Check 3: log_normal_sf continuity across z=6 crossover and finiteness at extreme z=40.
    const double sf_lo = detail::log_normal_sf(5.999999);
    const double sf_hi = detail::log_normal_sf(6.000001);
    const double sf_extreme = detail::log_normal_sf(40.0);
    const double sf_extreme_asymp =
        -0.5 * 40.0 * 40.0 - 0.5 * std::log(2.0 * std::numbers::pi) - std::log(40.0);
    s.require("A0c: log_normal_sf is continuous at z=6 and finite/accurate at z=40 (no underflow)",
              std::isfinite(sf_lo) && std::isfinite(sf_hi) && std::fabs(sf_hi - sf_lo) < 1e-4 &&
                  std::isfinite(sf_extreme) && std::fabs(sf_extreme - sf_extreme_asymp) < 1e-3);
  }

  // =========================================================================
  // 2. Component (A): Synthetic Power Law (alpha = 2.5)
  // =========================================================================
  {
    const auto pl_data = generate_power_law(1200, 2.0, 2.5, 1001ULL);
    TailOptions opts;
    opts.min_tail_n = 30;
    opts.bootstrap_reps = 200;
    opts.seed = 20261130ULL;

    const TailFitReport rep = fit_tail_models(pl_data, opts);
    const TailFitReport rep_repeat = fit_tail_models(pl_data, opts);

    TailOptions fixed_opts = opts;
    fixed_opts.fixed_xmin = 2.0;
    const TailFitReport rep_fixed = fit_tail_models(pl_data, fixed_opts);

    // Check 4: All fields finite.
    s.require("A1: Synthetic PL report has strictly finite fields", all_finite_tail(rep));
    // Check 5: Power-law alpha recovered accurately (fixed xmin).
    s.check("A2: Synthetic PL (fixed xmin=2) recovers alpha=2.5 within 0.12",
            rep_fixed.alpha - 2.5, 0.12);
    // Check 6: Power-law alpha recovered accurately (free CSN xmin).
    s.check("A3: Synthetic PL (CSN xmin) recovers alpha=2.5 within 0.25",
            rep.alpha - 2.5, 0.25);
    // Check 7: Standard error matches (alpha - 1) / sqrt(n_tail).
    s.check("A4: Synthetic PL alpha_se matches exact CSN formula",
            rep_fixed.alpha_se - (rep_fixed.alpha - 1.0) / std::sqrt(static_cast<double>(rep_fixed.n_tail)),
            1e-12);
    // Check 8: GOF p-value passes CSN >= 0.10 threshold.
    s.require("A5: Synthetic PL passes semiparametric KS goodness-of-fit (p >= 0.10)",
              rep.gof_p_value >= 0.10 && rep_fixed.gof_p_value >= 0.10);
    // Check 9: Vuong PL vs Exp decisively prefers power_law.
    s.require("A6: Synthetic PL Vuong test prefers power_law over exponential (R > 0, p < 0.05)",
              rep.vuong_pl_vs_exp.R > 0.0 && rep.vuong_pl_vs_exp.p_value < 0.05 &&
                  rep.vuong_pl_vs_exp.preferred == "power_law" &&
                  rep.pl_ll > rep.exp_ll);
    // Check 10: Verdict is POWER_LAW_CANDIDATE or TRUNCATED_CRITICAL_CANDIDATE.
    s.require("A7: Synthetic PL verdict is POWER_LAW_CANDIDATE or TRUNCATED_CRITICAL_CANDIDATE",
              rep.verdict == "POWER_LAW_CANDIDATE" || rep.verdict == "TRUNCATED_CRITICAL_CANDIDATE");
    // Check 11: Bit-exact determinism across repeated calls.
    s.require("A8: fit_tail_models is strictly deterministic for identical seed",
              rep.xmin == rep_repeat.xmin && rep.alpha == rep_repeat.alpha &&
                  rep.gof_p_value == rep_repeat.gof_p_value && rep.tpl_ll == rep_repeat.tpl_ll &&
                  rep.verdict == rep_repeat.verdict);
  }

  // =========================================================================
  // 3. Component (A): Synthetic Body + Power-Law Tail Mixture
  // =========================================================================
  {
    detail::DeterministicRng rng(1009ULL);
    std::vector<double> mixed;
    mixed.reserve(1000);
    // 300 uniform body points on [0.2, 5.0), 700 continuous PL tail points on [5.0, inf) with alpha=2.4.
    for (int i = 0; i < 300; ++i) mixed.push_back(0.2 + 4.8 * rng.uniform01());
    const double inv_am1 = 1.0 / (2.4 - 1.0);
    for (int i = 0; i < 700; ++i) {
      mixed.push_back(5.0 * std::pow(std::max(1.0 - rng.uniform01(), 1e-15), -inv_am1));
    }
    TailOptions opts;
    opts.min_tail_n = 30;
    opts.bootstrap_reps = 120;
    opts.seed = 20261131ULL;
    const TailFitReport rep = fit_tail_models(mixed, opts);
    // Check 12: CSN finds xmin near the true crossover 5.0 and recovers alpha ~ 2.4.
    s.require("A9: Body+PL mixture recovers xmin near 5.0 and alpha near 2.4 with PL/TPL verdict",
              rep.xmin >= 3.5 && rep.xmin <= 8.0 && std::fabs(rep.alpha - 2.4) < 0.25 &&
                  rep.vuong_pl_vs_exp.preferred == "power_law" &&
                  (rep.verdict == "POWER_LAW_CANDIDATE" ||
                   rep.verdict == "TRUNCATED_CRITICAL_CANDIDATE"));
  }

  // =========================================================================
  // 4. Component (A): Synthetic Lognormal (Falsification Guard)
  // =========================================================================
  {
    const auto ln_data = generate_lognormal(1500, 1.0, 0.9, 2002ULL);
    TailOptions opts;
    opts.min_tail_n = 30;
    opts.bootstrap_reps = 150;
    opts.seed = 20261132ULL;
    const TailFitReport rep = fit_tail_models(ln_data, opts);

    TailOptions fixed_opts = opts;
    fixed_opts.fixed_xmin = 1.0;
    const TailFitReport rep_fixed = fit_tail_models(ln_data, fixed_opts);

    // Check 13: Free-xmin lognormal does NOT falsely claim power-law.
    s.require("A10: Synthetic lognormal (free xmin) yields NULL_PREFERRED or INDETERMINATE",
              all_finite_tail(rep) &&
                  (rep.verdict == "NULL_PREFERRED" || rep.verdict == "INDETERMINATE"));
    // Check 14: Fixed-xmin lognormal decisively prefers lognormal over power_law.
    s.require("A11: Synthetic lognormal (xmin=1) has ln_ll > pl_ll and prefers lognormal",
              rep_fixed.ln_ll > rep_fixed.pl_ll &&
                  rep_fixed.vuong_pl_vs_ln.R < 0.0 &&
                  rep_fixed.vuong_pl_vs_ln.p_value < 0.05 &&
                  rep_fixed.vuong_pl_vs_ln.preferred == "lognormal" &&
                  rep_fixed.verdict == "NULL_PREFERRED");
    // Check 15: Left-truncated lognormal MLE accurately recovers (mu=1.0, sigma=0.9).
    s.require("A12: Left-truncated lognormal MLE recovers mu~1.0 and sigma~0.9",
              std::fabs(rep_fixed.ln_mu - 1.0) < 0.12 &&
                  std::fabs(rep_fixed.ln_sigma - 0.9) < 0.10);
  }

  // =========================================================================
  // 5. Component (A): Synthetic Exponential (Falsification Guard)
  // =========================================================================
  {
    const auto exp_shifted = generate_exponential(1200, 1.0, 0.5, 3003ULL);
    const auto exp_unshifted = generate_exponential(1500, 0.0, 0.5, 3004ULL);
    TailOptions opts;
    opts.min_tail_n = 30;
    opts.bootstrap_reps = 150;
    opts.seed = 20261133ULL;
    const TailFitReport rep_free_shifted = fit_tail_models(exp_shifted, opts);
    const TailFitReport rep_free_unshifted = fit_tail_models(exp_unshifted, opts);

    TailOptions fixed_opts = opts;
    fixed_opts.fixed_xmin = 1.0;
    const TailFitReport rep_fixed = fit_tail_models(exp_shifted, fixed_opts);

    // Check 16: Exponential rate lambda=0.5 recovered accurately.
    s.check("A13: Synthetic exponential recovers lambda=0.5 within 0.05",
            rep_fixed.exp_lambda - 0.5, 0.05);
    // Check 17: Exponential decisively beats power law via Vuong test on true support.
    s.require("A14: Synthetic exponential Vuong test prefers exponential over power_law (R < 0, p < 0.05)",
              rep_fixed.exp_ll > rep_fixed.pl_ll && rep_fixed.vuong_pl_vs_exp.R < 0.0 &&
                  rep_fixed.vuong_pl_vs_exp.p_value < 0.05 &&
                  rep_fixed.vuong_pl_vs_exp.preferred == "exponential" &&
                  rep_free_shifted.exp_ll > rep_free_shifted.pl_ll &&
                  rep_free_unshifted.exp_ll > rep_free_unshifted.pl_ll);
    // Check 18: Verdict is strictly NULL_PREFERRED on exponential data (never claims criticality).
    s.require("A15: Synthetic exponential yields verdict NULL_PREFERRED (never claims power law)",
              rep_fixed.verdict == "NULL_PREFERRED" &&
                  rep_free_shifted.verdict == "NULL_PREFERRED" &&
                  (rep_free_unshifted.verdict == "NULL_PREFERRED" ||
                   rep_free_unshifted.verdict == "INDETERMINATE"));
  }

  // =========================================================================
  // 6. Component (A): Synthetic Truncated Power Law
  // =========================================================================
  {
    const auto tpl_data = generate_truncated_power_law(1600, 1.0, 1.65, 0.06, 4004ULL);
    TailOptions opts;
    opts.min_tail_n = 30;
    opts.bootstrap_reps = 120;
    opts.seed = 20261134ULL;
    opts.fixed_xmin = 1.0;
    const TailFitReport rep = fit_tail_models(tpl_data, opts);

    TailOptions free_opts = opts;
    free_opts.fixed_xmin = 0.0;
    const TailFitReport rep_free = fit_tail_models(tpl_data, free_opts);

    // Check 19: TPL parameter recovery for tpl_alpha ~ 1.65.
    s.check("A16: Synthetic TPL recovers tpl_alpha=1.65 within 0.15",
            rep.tpl_alpha - 1.65, 0.15);
    // Check 20: TPL parameter recovery for tpl_lambda ~ 0.06.
    s.check("A17: Synthetic TPL recovers tpl_lambda=0.06 within 0.025",
            rep.tpl_lambda - 0.06, 0.025);
    // Check 21: Nested Wilks deviance test strongly prefers TPL over pure PL (p < 0.05).
    s.require("A18: Synthetic TPL nested Wilks test satisfies tpl_ll > pl_ll and tpl_vs_pl_p < 0.05",
              rep.tpl_ll > rep.pl_ll && rep.tpl_vs_pl_lr > 3.84 && rep.tpl_vs_pl_p < 0.05);
    // Check 22: TPL beats exponential via Vuong test and achieves TRUNCATED_CRITICAL_CANDIDATE.
    s.require("A19: Synthetic TPL beats exponential and yields TRUNCATED_CRITICAL_CANDIDATE",
              rep.vuong_tpl_vs_exp.R > 0.0 && rep.vuong_tpl_vs_exp.p_value < 0.05 &&
                  rep.vuong_tpl_vs_exp.preferred == "truncated_power_law" &&
                  rep.verdict == "TRUNCATED_CRITICAL_CANDIDATE");
    // Check 23: Free-xmin TPL fit is finite and also detects cutoff (tpl_vs_pl_p < 0.05).
    s.require("A20: Synthetic TPL (free xmin) detects exponential cutoff (tpl_vs_pl_p < 0.05)",
              all_finite_tail(rep_free) && rep_free.tpl_vs_pl_p < 0.05);
  }

  // =========================================================================
  // 7. Component (A): Edge Cases & NaN/Inf Immunity
  // =========================================================================
  {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double pinf = std::numeric_limits<double>::infinity();

    const TailFitReport r_empty = fit_tail_models({});
    const TailFitReport r_nonpos = fit_tail_models({-10.0, 0.0, -1e-6, qnan, pinf, -pinf});
    const TailFitReport r_small = fit_tail_models({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0});
    const TailFitReport r_const = fit_tail_models(std::vector<double>(60, 4.2));
    TailOptions bad_xmin;
    bad_xmin.fixed_xmin = 1e9;
    const TailFitReport r_high_xmin = fit_tail_models(generate_power_law(100, 1.0, 2.5, 55ULL), bad_xmin);

    // Check 24: Empty vector safe fallback.
    s.require("A21: Empty sample vector returns finite INDETERMINATE report",
              all_finite_tail(r_empty) && r_empty.n_total == 0 && r_empty.n_tail == 0 &&
                  r_empty.verdict == "INDETERMINATE");
    // Check 25: Non-positive / NaN / Inf samples safely filtered.
    s.require("A22: Non-positive/NaN/Inf samples return finite INDETERMINATE report",
              all_finite_tail(r_nonpos) && r_nonpos.n_total == 0 &&
                  r_nonpos.verdict == "INDETERMINATE");
    // Check 26: Small sample < min_tail_n safe fallback.
    s.require("A23: Small sample (< min_tail_n) returns finite INDETERMINATE report",
              all_finite_tail(r_small) && r_small.n_total == 8 && r_small.n_tail == 0 &&
                  r_small.verdict == "INDETERMINATE");
    // Check 27: Constant positive vector safe fallback.
    s.require("A24: Constant positive vector returns finite INDETERMINATE report (zero NaN/Inf)",
              all_finite_tail(r_const) && r_const.n_total == 60 &&
                  r_const.verdict == "INDETERMINATE");
    // Check 28: Out-of-range fixed_xmin safe fallback.
    s.require("A25: fixed_xmin exceeding all samples returns finite INDETERMINATE report",
              all_finite_tail(r_high_xmin) && r_high_xmin.n_tail == 0 &&
                  r_high_xmin.verdict == "INDETERMINATE");
  }

  // =========================================================================
  // 8. Component (B): Wilting & Priesemann (2018) Subsampling-Invariant MR
  // =========================================================================
  {
    // Exact Poisson branching process with immigration: A_{t+1} ~ Poisson(m * A_t + h),
    // m = 0.92, h = 8.0 (stationary mean 100), both fully observed and 15% binomially subsampled.
    detail::DeterministicRng rng(5005ULL);
    constexpr double kTrueM = 0.92;
    constexpr double kImm = 8.0;
    constexpr std::size_t kT = 6000;
    int a_cur = 100;
    for (int i = 0; i < 400; ++i) {
      a_cur = sample_poisson(rng, kTrueM * static_cast<double>(a_cur) + kImm);
    }
    std::vector<double> full_series(kT);
    std::vector<double> sub15_series(kT);
    for (std::size_t t = 0; t < kT; ++t) {
      a_cur = sample_poisson(rng, kTrueM * static_cast<double>(a_cur) + kImm);
      full_series[t] = static_cast<double>(a_cur);
      sub15_series[t] = static_cast<double>(sample_binomial(rng, a_cur, 0.15));
    }

    const MRBranchingReport mr_full = estimate_mr_branching(full_series, 1, 12);
    const MRBranchingReport mr_sub = estimate_mr_branching(sub15_series, 1, 12);
    const MRBranchingReport mr_sub_k2 = estimate_mr_branching(sub15_series, 2, 12);

    // Check 29: Fully observed branching process recovers m = 0.92 accurately.
    s.check("B1: Fully observed branching process (m=0.92) MR recovery error",
            mr_full.m_mr - kTrueM, 0.03);
    // Check 30: Fully observed intercept_b ~ 1.0, high R^2, near_critical_candidate.
    s.require("B2: Fully observed MR has intercept_b ~ 1.0, R^2 > 0.95, and near_critical_candidate",
              all_finite_mr(mr_full) && std::fabs(mr_full.intercept_b - 1.0) < 0.05 &&
                  mr_full.r2_fit > 0.95 && mr_full.lags_used == 12 &&
                  mr_full.regime_hint == "near_critical_candidate");
    // Check 31: 15% subsampled branching process STILL recovers m ~ 0.92 (subsampling invariance!).
    s.check("B3: 15% binomially subsampled branching process (m=0.92) MR recovery error",
            mr_sub.m_mr - kTrueM, 0.04);
    // Check 32: Naive AR(1) drops sharply under 15% subsampling while MR stays invariant.
    s.require("B4: Under 15% subsampling, m_naive_ar1 drops heavily (< 0.65) while m_mr stays near 0.92",
              all_finite_mr(mr_sub) && mr_sub.m_naive_ar1 < 0.65 &&
                  (mr_sub.m_mr - mr_sub.m_naive_ar1) > 0.25 &&
                  mr_sub.intercept_b < 0.70 && mr_sub.r2_fit > 0.90);
    // Check 33: Excluding lag 1 (k_min=2) still recovers m ~ 0.92 on subsampled process.
    s.check("B4b: 15% subsampled MR with k_min=2 still recovers m=0.92 accurately",
            mr_sub_k2.m_mr - kTrueM, 0.04);
    // Check 34: tau_mr and chi_mr obey exact analytical identities from m_mr.
    s.require("B5: tau_mr = -1/ln(m_mr) and chi_mr = 1/(1 - m_mr) exact identities",
              std::fabs(mr_full.tau_mr - (-1.0 / std::log(mr_full.m_mr))) < 1e-12 &&
                  std::fabs(mr_full.chi_mr - (1.0 / (1.0 - mr_full.m_mr))) < 1e-12 &&
                  mr_sub_k2.lags_used == 11);
  }

  // =========================================================================
  // 9. Component (B): Near-Unit-Root Triple Bind & Unit-Root/Edge Cases
  // =========================================================================
  {
    // Two finite-sample AR(1) series of identical length T=400 (and shorter T=200): m=0.50 vs m=0.97.
    const auto ar_050 = generate_ar1(400, 0.50, 1.0, 6001ULL);
    const auto ar_097 = generate_ar1(400, 0.97, 1.0, 6002ULL);
    const auto ar_050_short = generate_ar1(200, 0.50, 1.0, 6004ULL);
    const auto ar_097_short = generate_ar1(200, 0.97, 1.0, 6005ULL);
    const MRBranchingReport mr_050 = estimate_mr_branching(ar_050, 1, 10);
    const MRBranchingReport mr_097 = estimate_mr_branching(ar_097, 1, 10);
    const MRBranchingReport mr_050_s = estimate_mr_branching(ar_050_short, 1, 8);
    const MRBranchingReport mr_097_s = estimate_mr_branching(ar_097_short, 1, 8);

    // Random walk (unit root m = 1.0) of length T = 2500.
    detail::DeterministicRng rw_rng(6003ULL);
    std::vector<double> rw(2500, 0.0);
    for (std::size_t t = 1; t < rw.size(); ++t) {
      rw[t] = rw[t - 1] + rw_rng.normal01();
    }
    const MRBranchingReport mr_rw = estimate_mr_branching(rw, 1, 12);

    // Check 35: Exact Kendall / Marriott-Pope bias formula -(1 + 3*m) / T.
    const double expected_bias_050 = -(1.0 + 3.0 * mr_050.m_mr) / 400.0;
    const double expected_bias_097 = -(1.0 + 3.0 * mr_097.m_mr) / 400.0;
    s.require("B6: Kendall bias matches -(1 + 3*m_mr)/T exactly and biased_rate > true_rate",
              std::fabs(mr_050.ar1_kendall_bias - expected_bias_050) < 1e-12 &&
                  std::fabs(mr_097.ar1_kendall_bias - expected_bias_097) < 1e-12 &&
                  mr_050.biased_recovery_rate > mr_050.true_recovery_rate_est &&
                  mr_097.biased_recovery_rate > mr_097.true_recovery_rate_est);

    // Check 36: Huang's Triple Bind — safety_overstatement_ratio is dramatically larger at m=0.97 than m=0.50
    //           (at both T=400 and T=200; excess overstatement > 10x larger near unit root!).
    s.require("B7: Near-unit-root Triple Bind: safety_overstatement_ratio(m=0.97) >> ratio(m=0.50)",
              mr_050.regime_hint == "subcritical" &&
                  mr_097.m_mr > 0.90 &&
                  mr_097.safety_overstatement_ratio > 1.18 &&
                  mr_050.safety_overstatement_ratio < 1.04 &&
                  (mr_097.safety_overstatement_ratio - 1.0) >
                      8.0 * (mr_050.safety_overstatement_ratio - 1.0) &&
                  mr_097_s.safety_overstatement_ratio > mr_097.safety_overstatement_ratio &&
                  mr_097_s.safety_overstatement_ratio > 1.35 * mr_050_s.safety_overstatement_ratio);

    // Check 36: Unit-root random walk classified as unit_root_or_supercritical.
    s.require("B8: Unit-root random walk yields m_mr >= 0.992 and unit_root_or_supercritical",
              all_finite_mr(mr_rw) && mr_rw.m_mr >= 0.992 &&
                  mr_rw.regime_hint == "unit_root_or_supercritical");

    // Check 37: MR edge cases (empty, too short, constant, NaN-poisoned, white noise).
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const MRBranchingReport mr_empty = estimate_mr_branching({});
    const MRBranchingReport mr_short = estimate_mr_branching({1.0, 2.0, 3.0});
    const MRBranchingReport mr_const = estimate_mr_branching(std::vector<double>(100, 7.0));
    const MRBranchingReport mr_nan = estimate_mr_branching({1.0, 2.0, qnan, 4.0, 5.0, 6.0, 7.0, 8.0});
    s.require("B9: MR edge cases (empty/short/constant/NaN) return finite indeterminate reports",
              all_finite_mr(mr_empty) && mr_empty.regime_hint == "indeterminate" &&
                  all_finite_mr(mr_short) && mr_short.regime_hint == "indeterminate" &&
                  all_finite_mr(mr_const) && mr_const.regime_hint == "indeterminate" &&
                  all_finite_mr(mr_nan) && mr_nan.regime_hint == "indeterminate");
  }

  // =========================================================================
  // 10. Component (C): Coupled Asymmetric Counter-Perturbation Network Model
  // =========================================================================
  {
    CounterPerturbationParams base;
    base.n_actors = 24;
    base.coupling = 1.0;
    base.damping = 0.35;
    base.dt = 0.05;
    base.steps = 1200;
    base.burn_in = 250;
    base.seed = 20261130ULL;

    const std::vector<double> alphas = {0.0, 1.0, 2.0};
    const std::vector<double> etas = {0.10, 0.95, 3.00};
    const auto grid = sweep_asymmetry_vs_perturbation(alphas, etas, base);

    // Check 38: Sweep dimensions & strict finiteness across all grid points.
    bool grid_finite = (grid.size() == alphas.size() * etas.size());
    for (const auto& r : grid) {
      grid_finite = grid_finite && all_finite_cp(r) &&
                    (r.order_series.size() == static_cast<std::size_t>(base.steps));
    }
    s.require("C1: Counter-perturbation sweep returns expected grid size with all finite metrics",
              grid_finite);

    // Check 39: Effective participation ratio equals 1.0 at alpha=0 and strictly decreases with asymmetry.
    const auto& r_a0 = grid[0 * etas.size() + 0];
    const auto& r_a1 = grid[1 * etas.size() + 0];
    const auto& r_a2 = grid[2 * etas.size() + 0];
    s.require("C2: effective_participation = 1.0 at alpha=0 and strictly decreases with power asymmetry",
              std::fabs(r_a0.effective_participation - 1.0) < 1e-12 &&
                  r_a0.effective_participation > r_a1.effective_participation &&
                  r_a1.effective_participation > r_a2.effective_participation &&
                  r_a2.effective_participation > 0.0);

    // High asymmetry (alpha = 2.0) slice across low / intermediate / excessive perturbation:
    const auto& r_locked = grid[2 * etas.size() + 0];  // alpha=2.0, eta=0.10
    const auto& r_crit   = grid[2 * etas.size() + 1];  // alpha=2.0, eta=0.95
    const auto& r_turb   = grid[2 * etas.size() + 2];  // alpha=2.0, eta=3.00

    // Check 40: High asymmetry + low perturbation locks in (SUBCRITICAL_LOCKED_IN).
    s.require("C3: High asymmetry + low perturbation yields SUBCRITICAL_LOCKED_IN with high lock-in",
              r_locked.regime_classification == "SUBCRITICAL_LOCKED_IN" &&
                  r_locked.lock_in_fraction >= 0.90 &&
                  r_locked.mean_abs_order >= 0.65 &&
                  r_locked.basin_escape_rate < 0.01);

    // Check 41: Intermediate perturbation unlocks reconfigurability (NEAR_CRITICAL_RECONFIGURABLE)
    //           with higher susceptibility and higher repertoire entropy than locked-in.
    s.require("C4: Intermediate perturbation yields NEAR_CRITICAL_RECONFIGURABLE with higher chi_fd & entropy",
              r_crit.regime_classification == "NEAR_CRITICAL_RECONFIGURABLE" &&
                  r_crit.susceptibility_fd > 3.0 * r_locked.susceptibility_fd &&
                  r_crit.repertoire_entropy > r_locked.repertoire_entropy + 0.5);

    // Check 42: Excessive perturbation degrades order into SUPERCRITICAL_TURBULENT.
    s.require("C5: Excessive perturbation degrades order into SUPERCRITICAL_TURBULENT",
              r_turb.regime_classification == "SUPERCRITICAL_TURBULENT" &&
                  r_turb.mean_abs_order < 0.28 &&
                  r_turb.mean_abs_order < 0.5 * r_locked.mean_abs_order &&
                  r_turb.lock_in_fraction < 0.10);

    // Check 43: Determinism & extreme-noise numerical stability (zero blow-up even at eta=25.0).
    CounterPerturbationParams p_repeat = base;
    p_repeat.power_asymmetry = 2.0;
    p_repeat.counter_perturbation = 0.95;
    const CounterPerturbationReport r_repeat = simulate_counter_perturbation(p_repeat);

    CounterPerturbationParams p_extreme = base;
    p_extreme.counter_perturbation = 25.0;
    p_extreme.steps = 300;
    const CounterPerturbationReport r_extreme = simulate_counter_perturbation(p_extreme);

    CounterPerturbationParams p_invalid;
    p_invalid.n_actors = 1;
    p_invalid.dt = -0.1;
    const CounterPerturbationReport r_invalid = simulate_counter_perturbation(p_invalid);

    s.require("C6: Counter-perturbation simulator is bit-deterministic and stable even at eta=25 / invalid params",
              r_repeat.mean_abs_order == r_crit.mean_abs_order &&
                  r_repeat.repertoire_entropy == r_crit.repertoire_entropy &&
                  r_repeat.order_series == r_crit.order_series &&
                  all_finite_cp(r_extreme) && r_extreme.regime_classification == "SUPERCRITICAL_TURBULENT" &&
                  all_finite_cp(r_invalid) && r_invalid.order_series.empty());
    // Check 44: Zero-perturbation deterministic limit locks in cleanly with zero NaN/Inf.
    CounterPerturbationParams p_zero = base;
    p_zero.power_asymmetry = 1.5;
    p_zero.counter_perturbation = 0.0;
    p_zero.steps = 300;
    const CounterPerturbationReport r_zero = simulate_counter_perturbation(p_zero);
    s.require("C7: Zero-noise deterministic limit locks in cleanly with zero susceptibility/escapes",
              all_finite_cp(r_zero) && r_zero.regime_classification == "SUBCRITICAL_LOCKED_IN" &&
                  r_zero.lock_in_fraction == 1.0 && r_zero.basin_escape_rate == 0.0 &&
                  r_zero.susceptibility_fd < 1e-6);
  }

  return s.done();
}
