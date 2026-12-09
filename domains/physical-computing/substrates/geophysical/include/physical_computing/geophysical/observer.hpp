// A medium with unstable modes watched by a few sensors: the observer at the boundary of a "Tier-III" medium in
// *Emerging Computing for Climate Changes* (ch. 61: its lemma on the unstable subspace's Gramian and the data rate,
// its lemma on greedy placement of sensors), on the least medium that has what the lemmas need.
//
// The medium. A field u(x, t) on (0, L) that diffuses and grows, u_t = κ u_xx + r u, held at zero at both ends (a
// linearised reaction–diffusion medium: heat in rock with an exothermic reaction, a perturbation of a slowly
// unstable flow), discretised at N interior points x_i = (i + 1) h, h = L/(N + 1), by the three-point Laplacian.
// Its generator A is symmetric, with eigenvectors φ_k(i) = √(2/(N + 1)) sin(kπ(i + 1)/(N + 1)) and eigenvalues
// λ_k = r − (4κ/h²) sin²(kπ/(2(N + 1))), k = 1..N (exact for the discrete operator); the modes with λ_k > 0 are
// unstable, d₊ of them. Where N + 1 is composite a site can sit on a node of an interior mode: x_i is a node of mode
// k exactly when k(i + 1) is a multiple of N + 1.
//
// What the chapter asks, in this medium:
// - the sensors needed: point sensors at sites S read y = C u. An unstable mode is invisible exactly when every
//   sensor sits at one of its nodes, φ_k(i) = 0 (the PBH test, physis::dynamics::observers); as each λ_k is simple,
//   one sensor away from the nodes of every unstable mode suffices;
// - the unstable subspace's Gramian: W_S(j, l) = Σ_{i∈S} φ_j(i) φ_l(i) (e^{(λ_j+λ_l)T} − 1)/(λ_j + λ_l), j, l ≤ d₊;
//   the chapter's information f(S) = ln det(ε₀ I + W_S) − d₊ ln ε₀ is monotone and submodular, so greedy placement
//   reaches at least 1 − 1/e of the best set of a given size (Nemhauser, Wolsey and Fisher 1978);
// - the decay of the estimation error: a Luenberger observer of the unstable modes alone,
//   â' = Λ₊ â + L (y − C Φ₊ â), its gain placing the poles of Λ₊ − L C Φ₊ (Ackermann's formula, physis), with the
//   estimate û = Φ₊ â; the stable modes are left to decay. The error then decays at the slower of the placed rate
//   and the slowest stable mode's |λ_{d₊+1}|;
// - with noise, the scalar Kalman–Bucy filter of one unstable mode (physis::dynamics::ScalarKalmanBucy);
// - the data rate Σ λ₊ / ln 2 (bit/s), below which no encoder can keep the estimate bounded.
//
// State and parameters in SI: L (m), κ (m²/s), r (1/s), u in the caller's unit. Noise (switchable, calx keyed
// stream): a white process noise of intensity q driving each unstable mode along its eigenvector (the stable modes
// are left free of it, so that the measured signal is the unstable modes' and white measurement noise of intensity
// r per sensor).
//
// The integrators: without noise, the classical Runge–Kutta step of physis::dynamics on plant and observer together
// (O(dt⁴); stable for dt below about 2.8/max|λ|); with noise, Euler–Maruyama (weak order one), so that a steady
// variance is biased by O(γ dt).
//
// Limits: one dimension, linear, constant coefficients; point sensors; the observer of the unstable modes only;
// the Kalman–Bucy filter in closed form for one unstable mode; the chapter's Pyragas and OGY control, its
// wall-plug ceiling and its sheaf-theoretic fault detection are not modelled. Checks: tests/check_observer.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>
#include <physis/dynamics/flows.hpp>
#include <physis/dynamics/observers.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::geophysical {

struct ObserverNoise {
  double process = 0;      // q, intensity along each unstable mode ((unit)² / s)
  double measurement = 0;  // r, intensity per sensor ((unit)² s)
  std::uint64_t key = 0;
};

struct ObserverRun {
  std::vector<double> time;
  std::vector<double> error;           // ‖u − û‖₂ over the grid
  std::vector<double> mode_error;      // the first unstable mode's estimation error a₁ − â₁
};

class UnstableMedium {
 public:
  UnstableMedium(double length, double diffusivity, double growth, std::size_t points) : L_(length), kappa_(diffusivity), r_(growth), n_(points) {
    if (!(length > 0) || !(diffusivity > 0) || points < 2) throw std::invalid_argument("UnstableMedium: positive length and diffusivity, two points or more");
    h_ = L_ / double(n_ + 1);
    phi_.resize(n_ * n_);
    for (std::size_t k = 1; k <= n_; k++)
      for (std::size_t i = 0; i < n_; i++) phi_[(k - 1) * n_ + i] = std::sqrt(2.0 / double(n_ + 1)) * std::sin(double(k) * std::numbers::pi * double(i + 1) / double(n_ + 1));
    d_ = 0;
    for (std::size_t k = 1; k <= n_; k++)
      if (eigenvalue(k) > 0) d_++;
  }

  std::size_t points() const { return n_; }
  double spacing() const { return h_; }
  double position(std::size_t i) const { return double(i + 1) * h_; }
  std::size_t unstable() const { return d_; }

  calx::linalg::Matrix generator() const {
    calx::linalg::Matrix A(n_);
    const double c = kappa_ / (h_ * h_);
    for (std::size_t i = 0; i < n_; i++) {
      A(i, i) = r_ - 2 * c;
      if (i > 0) A(i, i - 1) = c;
      if (i + 1 < n_) A(i, i + 1) = c;
    }
    return A;
  }
  // λ_k, k = 1..N, in decreasing order.
  double eigenvalue(std::size_t k) const {
    const double s = std::sin(double(k) * std::numbers::pi / (2.0 * double(n_ + 1)));
    return r_ - 4 * kappa_ / (h_ * h_) * s * s;
  }
  // φ_k(i), normalised: Σ_i φ_k(i)² = 1.
  double mode(std::size_t k, std::size_t i) const { return phi_[(k - 1) * n_ + i]; }

  calx::linalg::Rectangular sensors(const std::vector<std::size_t>& sites) const {
    calx::linalg::Rectangular C(sites.size(), n_);
    for (std::size_t s = 0; s < sites.size(); s++) C(s, sites.at(s)) = 1;
    return C;
  }

  // Whether the sensors see every unstable mode, by the PBH test on each unstable eigenvalue.
  bool detectable(const std::vector<std::size_t>& sites) const {
    const auto A = generator();
    const auto C = sensors(sites);
    for (std::size_t k = 1; k <= d_; k++)
      if (physis::dynamics::pbh_rank(A, C, eigenvalue(k)) < n_) return false;
    return true;
  }

  // The unstable subspace's Gramian over a horizon T, d₊ × d₊, in modal coordinates, for sensors of unit noise
  // intensity (R = I); for sensors of intensity r divide by r.
  calx::linalg::Matrix unstable_gramian(const std::vector<std::size_t>& sites, double T) const {
    calx::linalg::Matrix W(d_);
    for (std::size_t j = 0; j < d_; j++)
      for (std::size_t l = 0; l < d_; l++) {
        const double s = eigenvalue(j + 1) + eigenvalue(l + 1);
        const double integral = std::fabs(s * T) < 1e-12 ? T : std::expm1(s * T) / s;
        for (std::size_t i : sites) W(j, l) += mode(j + 1, i) * mode(l + 1, i) * integral;
      }
    return W;
  }
  // The chapter's information of a set of sites: ln det(ε₀ I + W_S) − d₊ ln ε₀.
  double information(const std::vector<std::size_t>& sites, double T, double eps0) const {
    auto W = unstable_gramian(sites, T);
    for (std::size_t j = 0; j < d_; j++) W(j, j) += eps0;
    return calx::linalg::log_determinant(W).log_abs - double(d_) * std::log(eps0);
  }
  // Greedy placement of M sensors by the largest gain in information at each step.
  std::vector<std::size_t> greedy_placement(std::size_t M, double T, double eps0) const {
    std::vector<std::size_t> chosen;
    for (std::size_t m = 0; m < M; m++) {
      double best = -1e300;
      std::size_t pick = 0;
      for (std::size_t i = 0; i < n_; i++) {
        if (std::find(chosen.begin(), chosen.end(), i) != chosen.end()) continue;
        auto trial = chosen;
        trial.push_back(i);
        const double f = information(trial, T, eps0);
        if (f > best) best = f, pick = i;
      }
      chosen.push_back(pick);
    }
    return chosen;
  }

  // The unstable modes' dynamics and how the sensors read them: Λ₊ (d₊ × d₊) and C Φ₊ (sensors × d₊).
  calx::linalg::Matrix unstable_dynamics() const {
    calx::linalg::Matrix A(d_);
    for (std::size_t k = 0; k < d_; k++) A(k, k) = eigenvalue(k + 1);
    return A;
  }
  calx::linalg::Rectangular unstable_readout(const std::vector<std::size_t>& sites) const {
    calx::linalg::Rectangular C(sites.size(), d_);
    for (std::size_t s = 0; s < sites.size(); s++)
      for (std::size_t k = 0; k < d_; k++) C(s, k) = mode(k + 1, sites[s]);
    return C;
  }
  // A gain (d₊ × 1) for one sensor placing the observer's poles.
  calx::linalg::Rectangular gain(std::size_t site, const std::vector<std::complex<double>>& poles) const {
    const auto C = unstable_readout({site});
    std::vector<double> c(d_);
    for (std::size_t k = 0; k < d_; k++) c[k] = C(0, k);
    const auto l = physis::dynamics::observer_gain(unstable_dynamics(), c, poles);
    calx::linalg::Rectangular L(d_, 1);
    for (std::size_t k = 0; k < d_; k++) L(k, 0) = l[k];
    return L;
  }

  // The least data rate that keeps an estimate of the medium bounded (bit/s).
  double data_rate() const {
    double s = 0;
    for (std::size_t k = 1; k <= d_; k++) s += eigenvalue(k);
    return s / std::log(2.0);
  }

  // The medium from u0, its observer from â = 0, with the gain L (d₊ × sensors).
  ObserverRun observe(const std::vector<std::size_t>& sites, const calx::linalg::Rectangular& L, const std::vector<double>& u0, double t_end, double dt,
                      const ObserverNoise& noise = {}) const {
    if (u0.size() != n_ || L.rows != d_ || L.cols != sites.size()) throw std::invalid_argument("UnstableMedium::observe: an initial field and a d₊ × sensors gain");
    const auto A = generator();
    const auto Cu = unstable_readout(sites);
    const std::size_t m = sites.size();
    physis::dynamics::State x(n_ + d_, 0.0);
    for (std::size_t i = 0; i < n_; i++) x[i] = u0[i];
    ObserverRun run;
    auto record = [&](double t) {
      double e = 0;
      for (std::size_t i = 0; i < n_; i++) {
        double uh = 0;
        for (std::size_t k = 0; k < d_; k++) uh += mode(k + 1, i) * x[n_ + k];
        e += (x[i] - uh) * (x[i] - uh);
      }
      double a1 = 0;
      for (std::size_t i = 0; i < n_; i++) a1 += mode(1, i) * x[i];
      run.time.push_back(t);
      run.error.push_back(std::sqrt(e));
      run.mode_error.push_back(d_ ? a1 - x[n_] : 0.0);
    };
    // dx/dt of plant and observer without noise.
    auto f = [&](double, const physis::dynamics::State& s, physis::dynamics::State& ds) {
      for (std::size_t i = 0; i < n_; i++) {
        double v = A(i, i) * s[i];
        if (i > 0) v += A(i, i - 1) * s[i - 1];
        if (i + 1 < n_) v += A(i, i + 1) * s[i + 1];
        ds[i] = v;
      }
      std::vector<double> innovation(m);
      for (std::size_t q = 0; q < m; q++) {
        double yhat = 0;
        for (std::size_t k = 0; k < d_; k++) yhat += Cu(q, k) * s[n_ + k];
        innovation[q] = s[sites[q]] - yhat;
      }
      for (std::size_t k = 0; k < d_; k++) {
        double v = eigenvalue(k + 1) * s[n_ + k];
        for (std::size_t q = 0; q < m; q++) v += L(k, q) * innovation[q];
        ds[n_ + k] = v;
      }
    };
    const std::size_t steps = static_cast<std::size_t>(std::llround(t_end / dt));
    record(0);
    const bool noisy = noise.process > 0 || noise.measurement > 0;
    calx::random::Stream rng(noise.key, 61, 1, 0);
    physis::dynamics::State ds(n_ + d_);
    for (std::size_t k = 0; k < steps; k++) {
      if (!noisy) physis::dynamics::rk4_step(f, double(k) * dt, x, dt);
      else {
        // Euler–Maruyama: the measurement increments dz = C u dt + dv enter the observer as L (dz − C Φ₊ â dt).
        f(double(k) * dt, x, ds);
        std::vector<double> dv(m);
        for (auto& v : dv) v = std::sqrt(noise.measurement * dt) * rng.normal();
        for (std::size_t q = 0; q < m; q++)
          for (std::size_t j = 0; j < d_; j++) ds[n_ + j] += L(j, q) * dv[q] / dt;
        for (std::size_t i = 0; i < n_ + d_; i++) x[i] += dt * ds[i];
        for (std::size_t j = 0; j < d_; j++) {
          const double w = std::sqrt(noise.process * dt) * rng.normal();
          for (std::size_t i = 0; i < n_; i++) x[i] += w * mode(j + 1, i);
        }
      }
      record(double(k + 1) * dt);
    }
    return run;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "geophysical", d.substrate = "unstable diffusive medium watched by point sensors";
    d.accepts = {tasks::Kind::filter, tasks::Kind::phenomenon};
    d.inputs = {{"sensor readings", "field unit"}};
    d.outputs = {{"estimate of the field", "field unit"}};
    d.time_scale = eigenvalue(1) != 0 ? 1 / std::fabs(eigenvalue(1)) : 1.0;
    d.materials.materials = {{"silicon metal", "sensors' electronics"}, {"copper", "cabling"}};
    d.materials.hazards = {};
    d.materials.reuse = computer::Reuse::reusable;
    d.model = "u_t = κ u_xx + r u with Dirichlet ends, point sensors, a Luenberger or Kalman–Bucy observer of the unstable modes (physis::dynamics::observers)";
    d.limits = {"one dimension, linear", "point sensors", "observer of the unstable modes only", "Kalman–Bucy in closed form for one mode"};
    return d;
  }

 private:
  double L_, kappa_, r_, h_ = 0;
  std::size_t n_, d_ = 0;
  std::vector<double> phi_;
};

}  // namespace physical_computing::geophysical
