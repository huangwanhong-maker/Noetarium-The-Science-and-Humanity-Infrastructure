#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::sinkhorn_barycenter_wasserstein {

// Exact 2-Wasserstein (Agueh-Carlier / Bures-Wasserstein) Fréchet Barycenter
// between two Gaussian / quantile transport distributions N(m1, s1^2) and N(m2, s2^2)
// with weights (1 - lambda, lambda):
//   - W2^2(mu1, mu2) = (m1 - m2)^2 + (s1 - s2)^2
//   - W2 Barycenter: m* = (1-lam)*m1 + lam*m2,  s* = (1-lam)*s1 + lam*s2
//   - Linear Mixture: m_mix = m*,  var_mix = (1-lam)*s1^2 + lam*s2^2 + lam*(1-lam)*(m2 - m1)^2
//   - EXACT VARIANCE-INFLATION IDENTITY:
//       var_mix - (s*)^2 == lam*(1 - lam) * W2^2(mu1, mu2) == F_Frechet(mu*)!
//   - EXACT CONSTANT-SPEED GEODESIC: W2(mu1, mu*) = lam*W2(mu1,mu2), W2(mu*, mu2) = (1-lam)*W2(mu1,mu2)!

struct WassersteinBaryParams {
  double mean1{2.0};
  double std1{1.0};
  double mean2{8.0};
  double std2{3.0};
  double weight_lambda{0.5}; // barycentric weight lambda in [0, 1]
};

struct WassersteinBaryResult {
  double weight_lambda{0.0};
  double w2_distance{0.0};           // W2(mu1, mu2)
  double w2_sq{0.0};                 // W2^2(mu1, mu2)
  double bary_mean{0.0};             // m*
  double bary_std{0.0};              // s* = (1-lam)*s1 + lam*s2
  double bary_var{0.0};              // (s*)^2
  double mixture_var{0.0};           // linear mixture variance
  double mixture_std{0.0};
  double variance_inflation{0.0};    // mixture_var - bary_var
  double frechet_objective{0.0};     // (1-lam)*W2^2(mu1, mu*) + lam*W2^2(mu2, mu*)
  double inflation_identity_err{0.0};// |variance_inflation - frechet_objective|
  double geodesic_speed_err{0.0};    // |W2(mu1,mu*) - lam*W2| + |W2(mu*,mu2) - (1-lam)*W2|
  double bures_fp_err{0.0};          // fixed-point residual of Agueh-Carlier Bures equation
  std::vector<double> lam_sweep;
  std::vector<double> bary_std_sweep;
  std::vector<double> mix_std_sweep;
  bool certified{false};
};

inline WassersteinBaryResult analyze_wasserstein_barycenter(const WassersteinBaryParams& p) {
  WassersteinBaryResult r{};
  const double m1 = p.mean1;
  const double s1 = std::max(0.1, p.std1);
  const double m2 = p.mean2;
  const double s2 = std::max(0.1, p.std2);
  const double lam = std::clamp(p.weight_lambda, 0.0, 1.0);

  r.weight_lambda = lam;
  const double dm = m2 - m1;
  const double ds = s2 - s1;
  r.w2_sq = dm * dm + ds * ds;
  r.w2_distance = std::sqrt(r.w2_sq);

  r.bary_mean = (1.0 - lam) * m1 + lam * m2;
  r.bary_std = (1.0 - lam) * s1 + lam * s2;
  r.bary_var = r.bary_std * r.bary_std;

  r.mixture_var = (1.0 - lam) * (s1 * s1) + lam * (s2 * s2) + lam * (1.0 - lam) * dm * dm;
  r.mixture_std = std::sqrt(r.mixture_var);
  r.variance_inflation = r.mixture_var - r.bary_var;

  const double w1_sq = (r.bary_mean - m1) * (r.bary_mean - m1) + (r.bary_std - s1) * (r.bary_std - s1);
  const double w2_sq_b = (r.bary_mean - m2) * (r.bary_mean - m2) + (r.bary_std - s2) * (r.bary_std - s2);
  r.frechet_objective = (1.0 - lam) * w1_sq + lam * w2_sq_b;

  r.inflation_identity_err = std::abs(r.variance_inflation - r.frechet_objective);
  r.geodesic_speed_err = std::abs(std::sqrt(w1_sq) - lam * r.w2_distance) +
                         std::abs(std::sqrt(w2_sq_b) - (1.0 - lam) * r.w2_distance);

  // Agueh-Carlier Bures-Wasserstein matrix fixed point:
  //   Sigma* == (1-lam)*(Sigma*^{1/2} Sigma_1 Sigma*^{1/2})^{1/2} + lam*(Sigma*^{1/2} Sigma_2 Sigma*^{1/2})^{1/2}
  const double rhs_bures = (1.0 - lam) * std::sqrt(r.bary_std * s1 * s1 * r.bary_std) +
                           lam * std::sqrt(r.bary_std * s2 * s2 * r.bary_std);
  r.bures_fp_err = std::abs(r.bary_var - rhs_bures);

  // Sweep lambda across [0, 1] in 11 steps comparing sharp W2 barycenter std vs inflated mixture std
  r.lam_sweep.reserve(11);
  r.bary_std_sweep.reserve(11);
  r.mix_std_sweep.reserve(11);
  for (int i = 0; i <= 10; ++i) {
    const double l = 0.1 * static_cast<double>(i);
    const double bs = (1.0 - l) * s1 + l * s2;
    const double mv = (1.0 - l) * s1 * s1 + l * s2 * s2 + l * (1.0 - l) * dm * dm;
    r.lam_sweep.push_back(l);
    r.bary_std_sweep.push_back(bs);
    r.mix_std_sweep.push_back(std::sqrt(mv));
  }

  r.certified = (r.inflation_identity_err < 1e-12) &&
                (r.geodesic_speed_err < 1e-12) &&
                (r.bures_fp_err < 1e-12) &&
                (r.variance_inflation >= -1e-12);
  return r;
}

} // namespace phainein::sinkhorn_barycenter_wasserstein
