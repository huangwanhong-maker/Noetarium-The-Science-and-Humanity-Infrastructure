#pragma once
// Belief diffusion on a curved line: the Laplace–Beltrami equation across a translation ridge, solved exactly in arc
// length, by a conservative graph chain, and by the monograph's engine scheme; and the ridge's own lock-in dynamics.
//
// Model. Chapter 64 of the monograph (Huang 2026, "Emerging Computing for Climate Changes", Theorem "Geodesic
// Translation Friction", Propositions "Bistable Glossary-Bridge Hysteresis" and "Cheeger Isoperimetric Bottleneck",
// Theorem "Effective-Medium Harmonic Homogenization") and its engine (EC12 Part B) take a belief density b(x, t) on
// [−1, 1] with metric g(x) = 1 + κ exp(−(x/σ)²) and
//
//   ∂_t b = g^{−1/2} ∂_x (g^{−1/2} ∂_x b),   ∂_x b(±1) = 0,
//
// from b(x, 0) ∝ exp(−((x − x₀)/w)²). In the arc length s(x) = ∫_{−1}^{x} √g this is the heat equation
// ∂_t b = ∂_s² b on [0, L], L = ∫_{−1}^{1} √g, with Neumann ends, so b(s, t) = a₀ + Σ_n a_n e^{−(nπ/L)² t} cos(nπs/L)
// and the conserved quantity is the Riemannian mass ∫ b √g dx = ∫ b ds, not ∫ b dx.
//
// - RectifiedDiffusion solves it so: s(x) by Gauss–Kronrod on each cell of a fine grid, the a_n by composite Simpson
//   in x with ds = √g dx, the mass beyond a cut in closed form from the series, and the coordinate fraction
//   ∫_{x>cut} b dx / ∫ b dx by Simpson. Error: the series truncated where e^{−(nπ/L)² t} < 1e−30 or at the mode
//   limit; quadrature O(h⁴).
// - ConservativeChain discretises the same law as a weighted graph Laplacian with physis's Hodge Laplacian: vertex
//   capacities C_i = √g(x_i) Δx (halved at the ends) and edge conductances G_e = 1/(√g(x_e) Δx) at the midpoints, so
//   that C ḃ = −dᵀ G d b conserves Σ C_i b_i exactly; it is evolved exactly in time through its spectrum.
// - ec12_scheme() is the engine's own scheme, transcribed: 81 points, numpy's gradient applied twice (central inside,
//   one-sided at the ends), explicit Euler with dt = 2e−4 for 1500 steps, clipping at zero, b₀ = b₁ and b₈₀ = b₇₉
//   after each step, and the crossed fraction as the trapezoid over the nodes with x > 0 divided by the trapezoid
//   over all nodes. Its numerator therefore starts at the first node past 0, x = 0.025, not at 0.
//
// The ridge's dynamics (the hysteresis Proposition, eq. kappa_ode) in its dimensionless form θ = βκ, τ = Γ_drift t,
// ũ = u_ext/Γ_drift: dθ/dτ = F(θ; ũ) = (s − θ) − rθe^{−θ} − ũθ, s = βκ_div, r = Γ_bridge Φ₀/Γ_drift. JargonRidge finds
// its equilibria, the fold investment ũ_c = max_{[θ_sep, θ_trap]} (s/θ − 1 − re^{−θ}) (golden section; unimodal
// there), and the time a constant investment ũ > ũ_c takes to carry θ from the trap past the separatrix, both by
// RK4 to the crossing and by the quadrature ∫ dθ/|F|. Near the fold θ_f this time is π/√(θ_f δ |G''(θ_f)|/2) + O(1),
// δ = ũ − ũ_c, G(θ) = s − θ − rθe^{−θ}, G'' = r(2 − θ)e^{−θ} (the passage through a saddle-node's ghost; Strogatz
// 2015, Nonlinear Dynamics and Chaos, §4.3).
//
// State and parameters: κ, σ, x₀, w, the horizon t; for the ridge s, r, ũ. No noise.
//
// Limits. People are not a fluid: the metric, the ridge and the lock-in law are the chapter's declarations, and the
// fractions say what this equation does, not how fast any community learns anything. One dimension; Neumann ends.
//
// Checks: tests/check_belief_diffusion.cpp.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <calx/quadrature/gauss_kronrod.hpp>
#include <morphe/topology/simplicial.hpp>
#include <physical_computing/runtime/backend.hpp>
#include <physis/discretisation/hodge_laplacian.hpp>

namespace physical_computing::language {

struct Ridge {
  double kappa = 0, sigma = 0.25;
  double g(double x) const { return 1 + kappa * std::exp(-(x / sigma) * (x / sigma)); }
  double root_g(double x) const { return std::sqrt(g(x)); }
};

inline double arc_length(const Ridge& r, double a, double b) {
  return calx::quadrature::integrate([&](double x) { return r.root_g(x); }, a, b, 1e-14, 1e-13, 4000).value;
}
inline double geodesic_span(const Ridge& r) { return arc_length(r, -1, 1); }

// The theorem's bounds (eq. geodesic_bounds).
inline double span_lower_bound(double kappa, double sigma) {
  return 2 + sigma * std::sqrt(M_PI) * (std::sqrt(1 + kappa) - 1) * std::erf(1 / sigma);
}
inline double span_upper_bound(double kappa, double sigma) {
  return 2 + sigma * std::sqrt(2 * M_PI * kappa) * std::erf(1 / (sigma * std::sqrt(2.0)));
}

// ---------------------------------------------------------------------------------------------------------------
// The exact solution in arc length.

class RectifiedDiffusion {
 public:
  RectifiedDiffusion(Ridge ridge, double x0 = -0.65, double w = 0.12, std::size_t cells = 8000, std::size_t modes = 600)
      : ridge_(ridge), n_(cells), modes_(modes) {
    if (cells < 2 || cells % 2) throw std::invalid_argument("RectifiedDiffusion: an even number of cells");
    x_.resize(n_ + 1), s_.resize(n_ + 1), rg_.resize(n_ + 1);
    for (std::size_t i = 0; i <= n_; i++) x_[i] = -1 + 2.0 * static_cast<double>(i) / static_cast<double>(n_), rg_[i] = ridge_.root_g(x_[i]);
    x_[n_] = 1;
    s_[0] = 0;
    for (std::size_t i = 1; i <= n_; i++) s_[i] = s_[i - 1] + arc_length(ridge_, x_[i - 1], x_[i]);
    L_ = s_[n_];
    std::vector<double> b0(n_ + 1), f(n_ + 1);
    for (std::size_t i = 0; i <= n_; i++) b0[i] = std::exp(-((x_[i] - x0) / w) * ((x_[i] - x0) / w));
    coordinate0_ = simpson(b0, 0, n_);
    a_.assign(modes_, 0.0);
    for (std::size_t k = 0; k < modes_; k++) {
      for (std::size_t i = 0; i <= n_; i++) f[i] = b0[i] * rg_[i] * std::cos(static_cast<double>(k) * M_PI * s_[i] / L_);
      a_[k] = (k == 0 ? 1.0 : 2.0) / L_ * simpson(f, 0, n_);
    }
  }

  double span() const { return L_; }
  double eigenvalue(std::size_t n) const { return (static_cast<double>(n) * M_PI / L_) * (static_cast<double>(n) * M_PI / L_); }
  double arc(double x) const {
    const std::size_t i = std::min<std::size_t>(n_ - 1, static_cast<std::size_t>((x + 1) / 2 * static_cast<double>(n_)));
    return s_[i] + arc_length(ridge_, x_[i], x);
  }

  // b at the grid node i and time t.
  double node(std::size_t i, double t) const {
    double v = a_[0];
    for (std::size_t k = 1; k < modes_; k++) {
      const double decay = std::exp(-eigenvalue(k) * t);
      if (decay < 1e-30) break;
      v += a_[k] * decay * std::cos(static_cast<double>(k) * M_PI * s_[i] / L_);
    }
    return v;
  }

  // Riemannian mass beyond x_cut over the whole, from the series.
  double riemannian_fraction_beyond(double x_cut, double t) const {
    const double sc = arc(x_cut);
    double m = a_[0] * (L_ - sc);
    for (std::size_t k = 1; k < modes_; k++) {
      const double decay = std::exp(-eigenvalue(k) * t);
      if (decay < 1e-30) break;
      m -= a_[k] * decay * L_ / (static_cast<double>(k) * M_PI) * std::sin(static_cast<double>(k) * M_PI * sc / L_);
    }
    return m / (a_[0] * L_);
  }

  // ∫_{x ≥ x_cut} b dx / ∫ b dx, x_cut a grid node.
  double coordinate_fraction_beyond(double x_cut, double t) const {
    const auto c = static_cast<std::size_t>(std::llround((x_cut + 1) / 2 * static_cast<double>(n_)));
    if (std::fabs(x_[c] - x_cut) > 1e-12 || (n_ - c) % 2) throw std::invalid_argument("RectifiedDiffusion: the cut at a node, an even number of cells beyond");
    std::vector<double> b(n_ + 1);
    for (std::size_t i = 0; i <= n_; i++) b[i] = node(i, t);
    return simpson(b, c, n_) / simpson(b, 0, n_);
  }

  // ∫ b dx at t over its value at 0; the Riemannian mass a₀L does not change.
  double coordinate_mass_ratio(double t) const {
    std::vector<double> b(n_ + 1);
    for (std::size_t i = 0; i <= n_; i++) b[i] = node(i, t);
    return simpson(b, 0, n_) / coordinate0_;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "language", d.substrate = "belief density on a line with a translation ridge (a model; no material substrate)";
    d.accepts = {tasks::Kind::phenomenon};
    d.outputs = {{"belief density b(x, t)", "1/length"}, {"mass beyond a cut, Riemannian or coordinate", "1"}};
    d.model = "Laplace–Beltrami diffusion with g = 1 + kappa exp(-(x/sigma)^2), solved in arc length (Huang 2026, ch. 64; engine EC12 Part B)";
    d.limits = {"people, not a fluid: a declared metric and law", "one dimension, Neumann ends", "time in the engine's units"};
    return d;
  }

 private:
  double simpson(const std::vector<double>& f, std::size_t a, std::size_t b) const {
    const double h = 2.0 / static_cast<double>(n_);
    double sum = f[a] + f[b];
    for (std::size_t i = a + 1; i < b; i++) sum += f[i] * ((i - a) % 2 ? 4.0 : 2.0);
    return sum * h / 3;
  }
  Ridge ridge_;
  std::size_t n_, modes_;
  double L_ = 0, coordinate0_ = 1;
  std::vector<double> x_, s_, rg_, a_;
};

// ---------------------------------------------------------------------------------------------------------------
// The conservative chain on physis's Hodge Laplacian.

class ConservativeChain {
 public:
  ConservativeChain(Ridge ridge, std::size_t nodes, double x0 = -0.65, double w = 0.12) : n_(nodes) {
    if (nodes < 3) throw std::invalid_argument("ConservativeChain: at least three nodes");
    const double dx = 2.0 / static_cast<double>(n_ - 1);
    std::vector<morphe::topology::Simplex> edges;
    for (std::size_t i = 0; i + 1 < n_; i++) edges.push_back({i, i + 1});
    const auto K = morphe::topology::SimplicialComplex::from_facets(edges, n_);
    x_.resize(n_), cap_.resize(n_), b0_.resize(n_);
    std::vector<double> cond(n_ - 1);
    for (std::size_t i = 0; i < n_; i++) {
      x_[i] = -1 + dx * static_cast<double>(i);
      cap_[i] = ridge.root_g(x_[i]) * dx * (i == 0 || i + 1 == n_ ? 0.5 : 1.0);
      b0_[i] = std::exp(-((x_[i] - x0) / w) * ((x_[i] - x0) / w));
    }
    for (std::size_t e = 0; e + 1 < n_; e++) cond[e] = 1 / (ridge.root_g(x_[e] + 0.5 * dx) * dx);
    H_ = physis::discretisation::hodge_laplacian(K.chain_complex(), 0, {cap_, cond});
    dx_ = dx;
  }

  const physis::discretisation::HodgeLaplacian& laplacian() const { return H_; }
  double riemannian_mass(const std::vector<double>& b) const {
    double m = 0;
    for (std::size_t i = 0; i < n_; i++) m += cap_[i] * b[i];
    return m;
  }

  // exp(−tΔ₀) b₀ through the spectrum, eigenvectors orthonormal for ⟨a, b⟩ = Σ C_i a_i b_i.
  std::vector<double> evolve(double t) const {
    std::vector<double> b(n_, 0.0);
    for (std::size_t k = 0; k < n_; k++) {
      double c = 0;
      for (std::size_t i = 0; i < n_; i++) c += cap_[i] * H_.vectors(i, k) * b0_[i];
      c *= std::exp(-std::max(0.0, H_.values[k]) * t);
      for (std::size_t i = 0; i < n_; i++) b[i] += c * H_.vectors(i, k);
    }
    return b;
  }
  const std::vector<double>& initial() const { return b0_; }

  // Mass beyond the node at x = 0 (half its dual cell), Riemannian or coordinate, over the whole.
  double fraction_beyond_zero(const std::vector<double>& b, bool riemannian) const {
    const std::size_t c = (n_ - 1) / 2;
    double num = 0, den = 0;
    for (std::size_t i = 0; i < n_; i++) {
      const double cell = riemannian ? cap_[i] : dx_ * (i == 0 || i + 1 == n_ ? 0.5 : 1.0);
      den += cell * b[i];
      if (i > c) num += cell * b[i];
      if (i == c) num += 0.5 * cell * b[i];
    }
    return num / den;
  }

 private:
  std::size_t n_;
  double dx_ = 0;
  std::vector<double> x_, cap_, b0_;
  physis::discretisation::HodgeLaplacian H_;
};

// ---------------------------------------------------------------------------------------------------------------
// The engine's scheme (EC12 Part B), transcribed.

struct SchemeResult {
  double geodesic = 0, crossed = 0, coordinate_mass_ratio = 0, riemannian_mass_ratio = 0;
};

inline SchemeResult ec12_scheme(double kappa, int steps = 1500) {
  const std::size_t N = 81;
  std::vector<double> xs(N), g(N), inv(N), b(N), flux(N), db(N);
  const double step = 2.0 / 80;
  for (std::size_t i = 0; i < N; i++) xs[i] = static_cast<double>(i) * step + -1.0;
  xs[N - 1] = 1.0;
  const double dx = xs[1] - xs[0], dt = 0.0002;
  const auto trapz = [](const std::vector<double>& y, const std::vector<double>& x, std::size_t from) {
    double sum = 0;
    for (std::size_t i = from + 1; i < y.size(); i++) sum += (x[i] - x[i - 1]) * (y[i] + y[i - 1]) / 2;
    return sum;
  };
  const auto gradient = [&](const std::vector<double>& f, std::vector<double>& out) {
    out[0] = (f[1] - f[0]) / dx;
    for (std::size_t i = 1; i + 1 < N; i++) out[i] = (f[i + 1] - f[i - 1]) / (2 * dx);
    out[N - 1] = (f[N - 1] - f[N - 2]) / dx;
  };
  std::vector<double> rg(N);
  for (std::size_t i = 0; i < N; i++) {
    g[i] = 1.0 + kappa * std::exp(-((xs[i] / 0.25) * (xs[i] / 0.25)));
    inv[i] = 1.0 / std::sqrt(g[i]), rg[i] = std::sqrt(g[i]);
    const double z = (xs[i] + 0.65) / 0.12;
    b[i] = std::exp(-(z * z));
  }
  SchemeResult r;
  r.geodesic = trapz(rg, xs, 0);
  const double norm = trapz(b, xs, 0);
  for (auto& v : b) v /= norm;
  std::vector<double> bw(N);
  for (std::size_t i = 0; i < N; i++) bw[i] = b[i] * rg[i];
  const double m0c = trapz(b, xs, 0), m0r = trapz(bw, xs, 0);
  for (int it = 0; it < steps; it++) {
    gradient(b, flux);
    for (std::size_t i = 0; i < N; i++) flux[i] *= inv[i];
    gradient(flux, db);
    for (std::size_t i = 0; i < N; i++) b[i] = std::max(0.0, b[i] + dt * (inv[i] * db[i]));
    b[0] = b[1], b[N - 1] = b[N - 2];
  }
  std::vector<double> pos_b, pos_x;
  for (std::size_t i = 0; i < N; i++)
    if (xs[i] > 0) pos_b.push_back(b[i]), pos_x.push_back(xs[i]);
  r.crossed = trapz(pos_b, pos_x, 0) / trapz(b, xs, 0);
  for (std::size_t i = 0; i < N; i++) bw[i] = b[i] * rg[i];
  r.coordinate_mass_ratio = trapz(b, xs, 0) / m0c, r.riemannian_mass_ratio = trapz(bw, xs, 0) / m0r;
  return r;
}

// ---------------------------------------------------------------------------------------------------------------
// The ridge's lock-in dynamics.

class JargonRidge {
 public:
  JargonRidge(double s, double r) : s_(s), r_(r) {
    if (!(s > 0) || !(r > 0)) throw std::invalid_argument("JargonRidge: s, r > 0");
  }
  double steepness() const { return s_; }
  double coupling() const { return r_; }

  double rate(double theta, double u = 0) const { return (s_ - theta) - r_ * theta * std::exp(-theta) - u * theta; }
  double G2(double theta) const { return r_ * (2 - theta) * std::exp(-theta); }

  // θ± = (s ± √(s(s − 4)))/2 and r(θ) = (s − θ)e^θ/θ (eq. r_interval).
  static std::array<double, 2> fold_thetas(double s) {
    if (s <= 4) throw std::invalid_argument("JargonRidge: folds need s > 4");
    const double q = std::sqrt(s * (s - 4));
    return {(s - q) / 2, (s + q) / 2};
  }
  static double coupling_at(double s, double theta) { return (s - theta) / theta * std::exp(theta); }

  // The equilibria in (0, s], ascending, by sign changes on a fine grid refined by bisection.
  std::vector<double> equilibria(double u = 0) const {
    std::vector<double> out;
    const std::size_t M = 20000;
    double prev = 1e-9, fprev = rate(prev, u);
    for (std::size_t i = 1; i <= M; i++) {
      const double th = s_ * static_cast<double>(i) / M, f = rate(th, u);
      if ((f > 0) != (fprev > 0)) {
        double lo = prev, hi = th;
        for (int it = 0; it < 200; it++) {
          const double mid = 0.5 * (lo + hi);
          if (mid == lo || mid == hi) break;
          ((rate(mid, u) > 0) == (fprev > 0) ? lo : hi) = mid;
        }
        out.push_back(0.5 * (lo + hi));
      }
      prev = th, fprev = f;
    }
    return out;
  }

  // ũ_c and its θ_f: the maximum of φ(θ) = s/θ − 1 − re^{−θ} on [θ_sep, θ_trap] (golden section).
  std::array<double, 2> fold() const {
    const auto eq = equilibria();
    if (eq.size() != 3) throw std::invalid_argument("JargonRidge: not bistable");
    const auto phi = [&](double th) { return s_ / th - 1 - r_ * std::exp(-th); };
    double a = eq[1], b = eq[2];
    const double gr = (std::sqrt(5.0) - 1) / 2;
    double c = b - gr * (b - a), d = a + gr * (b - a);
    for (int it = 0; it < 300 && b - a > 1e-15 * b; it++) {
      if (phi(c) > phi(d)) b = d;
      else a = c;
      c = b - gr * (b - a), d = a + gr * (b - a);
    }
    const double th = 0.5 * (a + b);
    return {phi(th), th};
  }

  // The time a constant investment u takes to carry θ from the trap (u = 0) past the separatrix (u = 0): by RK4
  // with step dt to the crossing, interpolated linearly.
  double passage_rk4(double u, double dt) const {
    const auto eq = equilibria();
    double th = eq[2], t = 0;
    const double target = eq[1];
    while (th > target) {
      const double k1 = rate(th, u), k2 = rate(th + 0.5 * dt * k1, u), k3 = rate(th + 0.5 * dt * k2, u), k4 = rate(th + dt * k3, u);
      const double next = th + dt / 6 * (k1 + 2 * k2 + 2 * k3 + k4);
      if (next <= target) return t + dt * (th - target) / (th - next);
      th = next, t += dt;
      if (t > 1e9) throw std::runtime_error("JargonRidge: no passage");
    }
    return t;
  }

  // The same time as ∫_{θ_sep}^{θ_trap} dθ/|F(θ; u)|, split at the fold θ_f.
  double passage_quadrature(double u) const {
    const auto eq = equilibria();
    const double tf = fold()[1];
    const auto f = [&](double th) { return 1 / std::fabs(rate(th, u)); };
    return calx::quadrature::integrate(f, eq[1], tf, 1e-13, 1e-12, 20000).value + calx::quadrature::integrate(f, tf, eq[2], 1e-13, 1e-12, 20000).value;
  }

  // The bottleneck's constant: passage · √δ → π/√(θ_f |G''(θ_f)|/2).
  double bottleneck_constant() const {
    const double tf = fold()[1];
    return M_PI / std::sqrt(tf * std::fabs(G2(tf)) / 2);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "language", d.substrate = "lock-in of a translation ridge (a model; no material substrate)";
    d.accepts = {tasks::Kind::phenomenon};
    d.outputs = {{"ridge steepness theta = beta kappa", "1"}};
    d.model = "d theta/d tau = (s - theta) - r theta exp(-theta) - u theta (Huang 2026, ch. 64, eq. kappa_ode)";
    d.limits = {"a declared law with no data behind it", "time in units of 1/Gamma_drift"};
    return d;
  }

 private:
  double s_, r_;
};

}  // namespace physical_computing::language
