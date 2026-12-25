// Model migration age schedules (Rogers and Castro 1981, IIASA RR-81-30) and
// cohort-component demographic balancing equations. Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact identities): non-negativity of multi-exponential components, exact peak age of
//     double-exponential labor component x_peak = mu_2 - (1/lambda_2) ln(alpha_2/lambda_2), and exact
//     demographic balancing equation P_{t+1} = P_t + (B_t - D_t) + (I_t - E_t).
//   - Grade B (empirical demographic schedule): canonical 7- and 9-parameter Rogers-Castro age profiles.

#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace demography::migration {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("demography::migration: ") + what);
}
}  // namespace detail

// Canonical Rogers-Castro (1981) 9-parameter model migration schedule:
//   m(x) = a1 * exp(-alpha1 * x)
//        + a2 * exp(-alpha2*(x - mu2) - exp(-lambda2*(x - mu2)))
//        + a3 * exp(-alpha3*(x - mu3) - exp(-lambda3*(x - mu3)))
//        + c
// Setting a3 = 0 gives the standard 7-parameter schedule (pre-labor + labor + constant).
struct RogersCastroParams {
  double a1      = 0.020;  // pre-labor (childhood) amplitude
  double alpha1  = 0.100;  // pre-labor rate of descent
  double a2      = 0.060;  // young-adult labor force amplitude
  double alpha2  = 0.100;  // post-peak labor descent
  double mu2     = 20.0;   // labor modal position parameter (years)
  double lambda2 = 0.400;  // pre-peak labor ascent
  double a3      = 0.000;  // optional retirement peak amplitude (0 for 7-parameter standard)
  double alpha3  = 0.400;  // retirement descent
  double mu3     = 65.0;   // retirement modal position (years)
  double lambda3 = 0.600;  // retirement ascent
  double c       = 0.003;  // age-independent baseline mobility
};

inline double double_exponential(double x, double a, double alpha, double mu, double lambda) {
  if (a == 0.0) return 0.0;
  const double u = x - mu;
  const double exponent = -alpha * u - std::exp(-lambda * u);
  return a * std::exp(exponent);
}

inline double rogers_castro_rate(double x, const RogersCastroParams& p) {
  detail::require(x >= 0.0 && p.a1 >= 0.0 && p.a2 >= 0.0 && p.a3 >= 0.0 && p.c >= 0.0,
                  "non-negative age and amplitudes");
  detail::require(p.alpha1 >= 0.0 && p.alpha2 > 0.0 && p.lambda2 > 0.0, "positive labor shape rates");
  const double child = p.a1 * std::exp(-p.alpha1 * x);
  const double labor = double_exponential(x, p.a2, p.alpha2, p.mu2, p.lambda2);
  const double retire = (p.a3 > 0.0) ? double_exponential(x, p.a3, p.alpha3, p.mu3, p.lambda3) : 0.0;
  return child + labor + retire + p.c;
}

// Exact analytical mode of the isolated double-exponential labor component:
// d/dx [-alpha2*(x-mu2) - exp(-lambda2*(x-mu2))] = 0  <=>  x_peak = mu2 - (1/lambda2)*ln(alpha2/lambda2).
inline double labor_component_peak_age(const RogersCastroParams& p) {
  detail::require(p.alpha2 > 0.0 && p.lambda2 > 0.0, "positive alpha2 and lambda2");
  return p.mu2 - (1.0 / p.lambda2) * std::log(p.alpha2 / p.lambda2);
}

struct MigrationSchedule {
  std::vector<double> ages;
  std::vector<double> rates;
  double gross_migraproduction_rate = 0.0;  // integral / sum of age-specific migration rates
  double mean_age_at_migration = 0.0;
  double observed_peak_age = 0.0;
  double labor_peak_age_exact = 0.0;
};

inline MigrationSchedule evaluate_schedule(const std::vector<double>& ages,
                                           const RogersCastroParams& p) {
  detail::require(ages.size() >= 2, "need at least 2 ages");
  MigrationSchedule out;
  out.ages = ages;
  out.rates.resize(ages.size());
  out.labor_peak_age_exact = labor_component_peak_age(p);
  double best_rate = -1.0;
  for (std::size_t i = 0; i < ages.size(); ++i) {
    out.rates[i] = rogers_castro_rate(ages[i], p);
    if (out.rates[i] > best_rate) {
      best_rate = out.rates[i];
      out.observed_peak_age = ages[i];
    }
  }
  double gmr = 0.0, weighted_age = 0.0;
  for (std::size_t i = 0; i + 1 < ages.size(); ++i) {
    const double dx = ages[i + 1] - ages[i];
    detail::require(dx > 0.0, "strictly increasing ages required");
    const double r_mid = 0.5 * (out.rates[i] + out.rates[i + 1]);
    const double a_mid = 0.5 * (ages[i] + ages[i + 1]);
    gmr += r_mid * dx;
    weighted_age += r_mid * a_mid * dx;
  }
  out.gross_migraproduction_rate = gmr;
  out.mean_age_at_migration = (gmr > 0.0 ? weighted_age / gmr : 0.0);
  return out;
}

// ============================================================================================
// Exact Demographic Balancing Equation & Open-Population Cohort-Component Step
// ============================================================================================

struct DemographicBalance {
  double P0 = 0.0;
  double P1 = 0.0;
  double natural_increase = 0.0;  // B - D
  double net_migration = 0.0;     // I - E
  double total_change = 0.0;      // P1 - P0 = (B - D) + (I - E)
  double crude_growth_rate = 0.0; // (P1 - P0) / (0.5*(P0 + P1))
};

inline DemographicBalance demographic_balance(double P0, double births, double deaths,
                                              double immigration, double emigration) {
  detail::require(P0 >= 0.0 && births >= 0.0 && deaths >= 0.0 && immigration >= 0.0 && emigration >= 0.0,
                  "non-negative demographic counts required");
  const double nat = births - deaths;
  const double mig = immigration - emigration;
  const double P1 = P0 + nat + mig;
  const double mid = 0.5 * (P0 + P1);
  return {P0, P1, nat, mig, P1 - P0, (mid > 0.0 ? (P1 - P0) / mid : 0.0)};
}

// Advances an age-classified population vector N_t by one age-step with survivorship ratios s_i in [0, 1],
// age-specific births per survivor f_i >= 0, and net migration vector m_i (applied half before/after survival
// in the standard Preston-Heuveline-Guillot open-population cohort-component convention).
inline std::vector<double> cohort_component_step(const std::vector<double>& pop,
                                                 const std::vector<double>& survival_ratios,
                                                 const std::vector<double>& birth_multipliers,
                                                 const std::vector<double>& net_migration) {
  const std::size_t n = pop.size();
  detail::require(n >= 2 && survival_ratios.size() == n &&
                  birth_multipliers.size() == n && net_migration.size() == n,
                  "matching lengths (>= 2) required");
  std::vector<double> next(n, 0.0);
  double births_0 = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    births_0 += birth_multipliers[i] * (pop[i] + 0.5 * net_migration[i]);
  }
  next[0] = std::max(0.0, births_0 + 0.5 * net_migration[0]);
  for (std::size_t i = 0; i + 1 < n; ++i) {
    const double surviving = survival_ratios[i] * (pop[i] + 0.5 * net_migration[i]);
    if (i + 1 < n - 1) {
      next[i + 1] = std::max(0.0, surviving + 0.5 * net_migration[i + 1]);
    } else {
      // Open terminal age group accumulates both aging-in and surviving open-group members
      const double open_surv = survival_ratios[n - 1] * (pop[n - 1] + 0.5 * net_migration[n - 1]);
      next[n - 1] = std::max(0.0, surviving + open_surv + 0.5 * net_migration[n - 1]);
    }
  }
  return next;
}

}  // namespace demography::migration
