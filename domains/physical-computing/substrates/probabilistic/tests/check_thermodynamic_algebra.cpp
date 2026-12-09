// Checks of thermodynamic linear algebra (thermodynamic_algebra.hpp).
//
// - The stationary law encodes the answers: its centre is A⁻¹b and its position covariance (k_BT/κ)A⁻¹, overdamped
//   and underdamped, to 1e-10 relative.
// - Relaxation against the spectrum: overdamped, a start along A's slowest eigenvector relaxes as e^{−μκ a_min t}
//   exactly (1e-12); underdamped, the decay rate measured from the exact mean agrees with the slowest mode's closed
//   form (2e-3 relative); at a fixed fastest rate, the measured relaxation time grows as κ(A)^1 overdamped and
//   κ(A)^{1/2} underdamped at near-critical friction (log-log slopes over κ(A) = 10 … 1000, within 0.03).
// - Averaging: over replicate solves from the stationary law, the mean squared error of the average of N samples
//   against physis's exact time-average covariance, at two N, overdamped and underdamped (four standard errors); the
//   exact error falls as 1/T (the ratio at T and 4T within 2% of 4 once T is many relaxation times).
// - The inverse: the replicate mean of (κ/k_BT) S_N against A⁻¹ − (κ/k_BT) Cov(x̄), its exact expectation (largest
//   standardised deviation over the entries).
// - Heat: a switch of the right-hand side from 0 to b in equilibrium gives the bath ½ κ bᵀA⁻¹b on average (four
//   standard errors).
// - A clock: the uniform driven ring's uncertainty product from physis's current statistics against Barato and
//   Seifert's (A/N)coth(A/2N), to 1e-9; and against the monograph's EC17 Part D table (its current, variance rate and
//   product, rounded to six places), to 1e-5.
// - Reported: the heat, error and time of a solve, and the condition numbers.

#include <physical_computing/probabilistic/thermodynamic_algebra.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace physical_computing::probabilistic;
using calx::linalg::Matrix;

namespace {

// A random symmetric positive-definite matrix with eigenvalues spread over [1, cond].
Matrix spd(std::size_t d, double cond, std::uint64_t seed) {
  calx::random::Stream rng(seed, 3, 0, 0);
  Matrix G(d);
  for (double& v : G.a) v = rng.normal();
  // Orthonormalise the columns (Gram–Schmidt).
  for (std::size_t j = 0; j < d; j++) {
    for (std::size_t k = 0; k < j; k++) {
      double dot = 0;
      for (std::size_t i = 0; i < d; i++) dot += G(i, j) * G(i, k);
      for (std::size_t i = 0; i < d; i++) G(i, j) -= dot * G(i, k);
    }
    double norm = 0;
    for (std::size_t i = 0; i < d; i++) norm += G(i, j) * G(i, j);
    for (std::size_t i = 0; i < d; i++) G(i, j) /= std::sqrt(norm);
  }
  Matrix A(d);
  for (std::size_t k = 0; k < d; k++) {
    const double lam = std::pow(cond, d > 1 ? double(k) / double(d - 1) : 0.0);
    for (std::size_t i = 0; i < d; i++)
      for (std::size_t j = 0; j < d; j++) A(i, j) += lam * G(i, k) * G(j, k);
  }
  for (std::size_t i = 0; i < d; i++)
    for (std::size_t j = i + 1; j < d; j++) A(i, j) = A(j, i) = 0.5 * (A(i, j) + A(j, i));
  return A;
}

double norm(const std::vector<double>& v) {
  double s = 0;
  for (double x : v) s += x * x;
  return std::sqrt(s);
}

struct MeanSe {
  double mean = 0, se = 0;
};
MeanSe mean_se(const std::vector<double>& x) {
  MeanSe m;
  for (double v : x) m.mean += v / x.size();
  double var = 0;
  for (double v : x) var += (v - m.mean) * (v - m.mean) / (x.size() - 1);
  m.se = std::sqrt(var / x.size());
  return m;
}

// The decay rate of the exact mean between t1 and t2, from a displacement along A's slowest eigenvector.
double measured_rate(const ThermodynamicSolver& s, double t1, double t2) {
  const auto e = calx::linalg::symmetric_eigen(s.matrix());
  const std::size_t d = s.size(), D = s.device().dimension();
  std::vector<double> z0(D, 0.0);
  for (std::size_t i = 0; i < d; i++) z0[i] = e.vectors(i, 0);
  auto dev = [&](double t) {
    auto m = s.device().mean_at(t, z0);
    for (std::size_t i = 0; i < D; i++) m[i] -= s.device().centre()[i];
    return norm(m);
  };
  return -std::log(dev(t2) / dev(t1)) / (t2 - t1);
}

}  // namespace

int main() {
  calx::verification::Suite suite;
  const Matrix A = spd(4, 10, 1);
  const std::vector<double> b = {1.0, -0.5, 0.25, 2.0};

  // ---- the stationary law ------------------------------------------------------------------------------------------
  for (auto regime : {LangevinRegime::overdamped, LangevinRegime::underdamped}) {
    ThermodynamicSolverOptions o;
    o.coupling = 2.0, o.thermal_energy = 0.3, o.regime = regime, o.mass = 0.5, o.friction = 1.5;
    ThermodynamicSolver s(A, o);
    s.set_right_hand_side(b);
    const auto x = s.solution(b);
    const Matrix S = s.device().stationary_covariance(), Ainv = s.inverse();
    double wc = 0, ws = 0, sc = 0;
    for (std::size_t i = 0; i < 4; i++) {
      wc = std::max(wc, std::fabs(s.device().centre()[i] - x[i]) / norm(x));
      for (std::size_t j = 0; j < 4; j++) ws = std::max(ws, std::fabs(S(i, j) - 0.3 / 2.0 * Ainv(i, j))), sc = std::max(sc, std::fabs(Ainv(i, j)) * 0.15);
    }
    const char* name = regime == LangevinRegime::overdamped ? "overdamped" : "underdamped";
    suite.check(std::string("stationary law, ") + name + ": centre A⁻¹b (relative)", wc, 1e-10);
    suite.check(std::string("stationary law, ") + name + ": covariance (k_BT/κ)A⁻¹ (relative)", ws / sc, 1e-10);
  }

  // ---- relaxation --------------------------------------------------------------------------------------------------
  {
    ThermodynamicSolverOptions o;
    o.coupling = 1.5, o.mobility = 0.8;
    ThermodynamicSolver s(A, o);
    const auto e = calx::linalg::symmetric_eigen(A);
    std::vector<double> bs(4), z0(4, 0.0);
    for (std::size_t i = 0; i < 4; i++) bs[i] = e.vectors(i, 0);
    s.set_right_hand_side(bs);
    const double t = 0.7;
    auto m = s.device().mean_at(t, z0);
    std::vector<double> dev(4), dev0(4);
    for (std::size_t i = 0; i < 4; i++) dev[i] = m[i] - s.device().centre()[i], dev0[i] = -s.device().centre()[i];
    suite.check("relaxation, overdamped: e^{−μκ a_min t} along the slowest mode", norm(dev) / norm(dev0) - std::exp(-0.8 * 1.5 * e.values[0] * t), 1e-12);

    ThermodynamicSolverOptions u;
    u.regime = LangevinRegime::underdamped, u.coupling = 1.0, u.mass = 1.0;
    u.friction = 1.05 * 2 * std::sqrt(e.values[0]);  // 1.05 × critical for the slowest mode
    ThermodynamicSolver su(A, u);
    const double r = su.slowest_rate();
    suite.check("relaxation, underdamped: measured decay against the slowest mode's closed form (relative)", measured_rate(su, 8 / r, 16 / r) / r - 1, 2e-3);

    // Scaling with the condition number at a fixed fastest rate ω_max = 1.
    std::vector<double> conds = {10, 100, 1000}, to, tu;
    for (double c : conds) {
      Matrix D(3);
      D(0, 0) = 1, D(1, 1) = std::sqrt(c), D(2, 2) = c;
      ThermodynamicSolverOptions od;
      od.coupling = 1, od.mobility = 1 / c;  // μκ a_max = 1
      ThermodynamicSolver so(D, od);
      to.push_back(1 / measured_rate(so, 8 / so.slowest_rate(), 16 / so.slowest_rate()));
      ThermodynamicSolverOptions ud;
      ud.regime = LangevinRegime::underdamped, ud.coupling = 1, ud.mass = c;  // √(κ a_max / m) = 1
      ud.friction = 1.05 * 2 * std::sqrt(1.0 * ud.mass);
      ThermodynamicSolver su2(D, ud);
      tu.push_back(1 / measured_rate(su2, 8 / su2.slowest_rate(), 16 / su2.slowest_rate()));
    }
    const double so = (std::log(to[2]) - std::log(to[0])) / (std::log(1000.0) - std::log(10.0));
    const double su_ = (std::log(tu[2]) - std::log(tu[0])) / (std::log(1000.0) - std::log(10.0));
    std::printf("info  relaxation time at ω_max = 1, κ(A) = 10, 100, 1000: overdamped %.1f, %.1f, %.1f; underdamped %.2f, %.2f, %.2f\n", to[0], to[1], to[2], tu[0], tu[1], tu[2]);
    suite.check("scaling: overdamped relaxation time ∝ κ(A) (slope − 1)", so - 1, 0.03);
    suite.check("scaling: underdamped relaxation time ∝ √κ(A) (slope − ½)", su_ - 0.5, 0.03);
  }

  // ---- averaging ---------------------------------------------------------------------------------------------------
  for (auto regime : {LangevinRegime::overdamped, LangevinRegime::underdamped}) {
    ThermodynamicSolverOptions o;
    o.coupling = 1, o.thermal_energy = 0.5, o.regime = regime, o.mass = 1, o.friction = 2, o.sample_interval = 0.1, o.seed = regime == LangevinRegime::overdamped ? 5 : 6;
    ThermodynamicSolver s(A, o);
    s.set_right_hand_side(b);
    const auto x = s.solution(b);
    const char* name = regime == LangevinRegime::overdamped ? "overdamped" : "underdamped";
    for (std::size_t N : {std::size_t(200), std::size_t(800)}) {
      std::vector<double> se2;
      for (int rep = 0; rep < 400; rep++) {
        s.equilibrate();
        const auto r = s.solve(b, 0, N);
        double e2 = 0;
        for (std::size_t i = 0; i < 4; i++) e2 += (r.mean[i] - x[i]) * (r.mean[i] - x[i]);
        se2.push_back(e2);
      }
      const auto m = mean_se(se2);
      const double expect = s.expected_squared_error(N);
      std::printf("info  %s, N = %zu (T = %.0f s, relaxation %.2f s): mean squared error %.4e, exact %.4e\n", name, N, N * 0.1, s.relaxation_time(), m.mean, expect);
      suite.check(std::string("averaging, ") + name + ", N = " + std::to_string(N) + ": mean squared error against the exact time-average covariance (z)", (m.mean - expect) / m.se, 4);
    }
    const double ratio = s.expected_squared_error(2000) / s.expected_squared_error(8000);
    suite.check(std::string("averaging, ") + name + ": exact error ratio at T and 4T against 4 (relative)", ratio / 4 - 1, 0.02);
  }

  // ---- the inverse -------------------------------------------------------------------------------------------------
  {
    ThermodynamicSolverOptions o;
    o.coupling = 1, o.thermal_energy = 0.5, o.sample_interval = 0.1, o.seed = 7;
    ThermodynamicSolver s(A, o);
    const std::size_t N = 300, R = 400;
    std::vector<std::vector<double>> est(16);
    for (std::size_t rep = 0; rep < R; rep++) {
      s.equilibrate();
      const auto r = s.solve(std::vector<double>(4, 0.0), 0, N);
      const Matrix inv = s.inverse_from(r.covariance);
      for (std::size_t k = 0; k < 16; k++) est[k].push_back(inv.a[k]);
    }
    const Matrix Ainv = s.inverse(), C = s.error_covariance(N);
    double worst = 0;
    for (std::size_t k = 0; k < 16; k++) {
      const auto m = mean_se(est[k]);
      worst = std::max(worst, std::fabs(m.mean - (Ainv.a[k] - C.a[k] / 0.5)) / m.se);
    }
    suite.check("inverse: replicate mean of (κ/k_BT)S_N against A⁻¹ − (κ/k_BT)Cov(x̄) (largest z)", worst, 4.5);
  }

  // ---- heat --------------------------------------------------------------------------------------------------------
  {
    ThermodynamicSolverOptions o;
    o.coupling = 1, o.thermal_energy = 0.5, o.sample_interval = 0.2, o.seed = 8;
    ThermodynamicSolver s(A, o);
    const std::vector<double> zero(4, 0.0);
    std::vector<double> q;
    for (int rep = 0; rep < 2000; rep++) {
      s.set_right_hand_side(zero);
      s.equilibrate();
      const auto r = s.solve(b, 0, static_cast<std::size_t>(30 * s.relaxation_time() / 0.2));
      q.push_back(r.heat);
    }
    const auto m = mean_se(q);
    const double expect = s.switch_heat(zero, b);
    std::printf("info  heat of a solve from b = 0: %.4f J (exact %.4f J, k_BT = 0.5 J)\n", m.mean, expect);
    suite.check("heat: a switch from 0 to b gives ½κ bᵀA⁻¹b on average (z)", (m.mean - expect) / m.se, 4);
  }

  // ---- a clock -----------------------------------------------------------------------------------------------------
  {
    double worst = 0;
    for (double a : {0.5, 1.0, 2.0, 4.0, 6.0}) worst = std::max(worst, std::fabs(2 * ring_clock(3, a).tur_ratio - ring_tur_product(3, a)));
    suite.check("clock: the ring's uncertainty product against (A/N)coth(A/2N)", worst, 1e-9);
    // The monograph's EC17 Part D table: affinity, current, variance rate, product (rounded to six places).
    const double table[4][4] = {{0.5, 0.05562, 0.222994, 2.004627}, {1.0, 0.111626, 0.225316, 2.018485}, {2.0, 0.22636, 0.234683, 2.073531}, {4.0, 0.478106, 0.273461, 2.287872}};
    double dev = 0;
    for (int k = 0; k < 4; k++) {
      const auto c = ring_clock(3, table[k][0]);
      dev = std::max({dev, std::fabs(c.mean_rate - table[k][1]), std::fabs(c.variance_rate - table[k][2]), std::fabs(2 * c.tur_ratio - table[k][3])});
    }
    suite.check("clock: the monograph's EC17 Part D current, variance and product", dev, 1e-5);
    std::printf("info  ring of three at A = 6 k_BT: Q = %.6f\n", 2 * ring_clock(3, 6).tur_ratio);
  }

  return suite.done();
}
