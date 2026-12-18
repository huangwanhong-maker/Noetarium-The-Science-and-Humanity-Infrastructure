// Stationary node and sensor fluctuations, allowing correlated forcing
// across spatial modes. References and complexity in fluctuations/README.md.
#pragma once

#include "modes.hpp"
#include <kinesis/transitions/linear.hpp>

namespace klimax::fluctuations {

// Per-site and per-link covariance rates. Each vector in shared is the
// loading of a single independent Wiener process in site-major order.
struct Forcing {
  Matrix site, link;
  std::vector<Vector> shared;
};

namespace detail {
inline void covariance_matrix(const Matrix& q, std::size_t n) {
  check(q, n);
  double scale = finite(calx::linalg::norm1(q));
  if (scale == 0) return;
  const double tol = 128 * n * std::numeric_limits<double>::epsilon();
  Matrix unit(n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) {
      if (std::abs(q(i, j) - q(j, i)) > tol * scale)
        throw std::invalid_argument("fluctuations: asymmetric covariance rate");
      unit(i, j) = q(i, j) / scale;
    }
  if (calx::linalg::symmetric_eigen(unit).values.front() < -tol)
    throw std::invalid_argument("fluctuations: indefinite covariance rate");
}

// Solve A C + C B^T + Q = 0. Distinct modes need the rectangular
// Sylvester equation even though their local state sizes are equal.
inline Matrix stationary_block(const Matrix& a, const Matrix& b, const Matrix& q, bool diagonal) {
  const auto p = a.n;
  Matrix c(p);
  for (auto x : q.a)
    finite(x);
  if (diagonal)
    c = symmetric(kinesis::transitions::continuous_lyapunov(a, q));
  else {
    Matrix k(p * p);
    for (std::size_t i = 0; i < p; ++i)
      for (std::size_t j = 0; j < p; ++j)
        for (std::size_t r = 0; r < p; ++r) {
          k(i * p + j, r * p + j) += a(i, r);
          k(i * p + j, i * p + r) += b(j, r);
        }
    c.a = calx::linalg::solve(k, (-1. * q).a);
  }
  for (auto x : c.a)
    finite(x);
  auto norm = [](const Matrix& m) { return finite(calx::linalg::norm1(m)); };
  const auto bt = transpose(b);
  const double denom = finite(norm(q) + (norm(a) + norm(bt)) * norm(c));
  if (norm(a * c + c * bt + q) > 1.e-10 * denom)
    throw std::runtime_error("fluctuations: unresolved stationary covariance");
  if (diagonal && calx::linalg::symmetric_eigen(c).values.front() < -1.e-10 * norm(c))
    throw std::runtime_error("fluctuations: covariance lost positive semidefiniteness");
  return c;
}

struct Projection {
  Vector sensor;   // graph basis
  Vector response; // stationary covariance times sensor
};

inline double bilinear(const Matrix& m, const Projection& later, const Projection& earlier, std::size_t mode) {
  const auto start = mode * m.n;
  double value = 0;
  for (std::size_t i = 0; i < m.n; ++i)
    for (std::size_t j = 0; j < m.n; ++j)
      value += later.sensor[start + i] * m(i, j) * earlier.response[start + j];
  return finite(value);
}

// The half transform of C(t), t >= 0, using the convention exp(-i wt).
inline Complex response(const Matrix& a, double w, std::size_t mode, const Projection& later, const Projection& earlier) {
  const auto p = a.n;
  Matrix block(2 * p);
  Vector rhs(2 * p);
  for (std::size_t i = 0; i < p; ++i) {
    rhs[i] = earlier.response[mode * p + i];
    block(i, i + p) = -w;
    block(i + p, i) = w;
    for (std::size_t j = 0; j < p; ++j)
      block(i, j) = block(i + p, j + p) = -a(i, j);
  }
  auto v = calx::linalg::solve(block, rhs);
  Complex sum{};
  for (std::size_t i = 0; i < p; ++i)
    sum += later.sensor[mode * p + i] * Complex{v[i], v[i + p]};
  return sum;
}
} // namespace detail

class Stationary {
  Dynamics dynamics_;
  std::vector<Matrix> blocks_;
  bool coupled_;

  const Matrix& block(std::size_t i, std::size_t j) const {
    return blocks_[coupled_ ? i * dynamics_.graph().size() + j : i];
  }

public:
  Stationary(Dynamics dynamics, const Forcing& noise) : dynamics_(std::move(dynamics)), coupled_(!noise.shared.empty()) {
    const auto p = dynamics_.width(), n = dynamics_.graph().size();
    const auto& modes = dynamics_.modes();
    for (const auto& mode : modes) {
      const double tolerance = 128 * p * std::numeric_limits<double>::epsilon() * calx::linalg::norm1(mode.drift);
      if (!(mode.leading.real() < -tolerance))
        throw std::domain_error("fluctuations: stationary calculation requires resolved negative growth in every mode");
    }
    detail::covariance_matrix(noise.site, p);
    detail::covariance_matrix(noise.link, p);
    const auto site = detail::symmetric(noise.site), link = detail::symmetric(noise.link);
    std::vector<Vector> drives;
    for (const auto& source : noise.shared)
      drives.push_back(dynamics_.graph().transform(source, p));
    blocks_.resize(coupled_ ? detail::product(n, n) : n);
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i; j < (coupled_ ? n : i + 1); ++j) {
        Matrix q(p);
        if (i == j) q = site + modes[i].lambda * link;
        for (const auto& h : drives)
          for (std::size_t r = 0; r < p; ++r)
            for (std::size_t c = 0; c < p; ++c)
              q(r, c) += h[i * p + r] * h[j * p + c];
        const auto index = coupled_ ? i * n + j : i;
        blocks_[index] = detail::stationary_block(modes[i].drift, modes[j].drift, q, i == j);
        if (j != i) blocks_[j * n + i] = detail::transpose(blocks_[index]);
      }
    }
  }

  const Dynamics& dynamics() const { return dynamics_; }
  bool has_shared_forcing() const { return coupled_; }

  Matrix modal_covariance(std::size_t i, std::size_t j) const {
    if (i >= dynamics_.graph().size() || j >= dynamics_.graph().size())
      throw std::out_of_range("fluctuations: mode index");
    return i == j || coupled_ ? block(i, j) : Matrix(dynamics_.width());
  }

  detail::Projection project(std::span<const double> loading) const {
    const auto p = dynamics_.width(), n = dynamics_.graph().size();
    auto h = dynamics_.graph().transform(loading, p);
    Vector response(h.size());
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = coupled_ ? 0 : i; j < (coupled_ ? n : i + 1); ++j) {
        const auto& c = block(i, j);
        for (std::size_t r = 0; r < p; ++r)
          for (std::size_t s = 0; s < p; ++s)
            response[i * p + r] += c(r, s) * h[j * p + s];
      }
    for (auto x : response)
      detail::finite(x);
    return {std::move(h), std::move(response)};
  }

  // Cov(X_i(t+delay), Y_j(t)). A negative delay exchanges the roles.
  double covariance(std::span<const double> x, std::span<const double> y, double delay = 0.) const {
    if (!std::isfinite(delay)) throw std::invalid_argument("fluctuations: nonfinite lag");
    if (delay < 0) return covariance(y, x, -delay);
    auto a = project(x), b = project(y);
    if (delay == 0) return detail::finite(std::inner_product(a.sensor.begin(), a.sensor.end(), b.response.begin(), 0.));
    double result = 0;
    for (std::size_t k = 0; k < dynamics_.modes().size(); ++k)
      result += detail::bilinear(detail::exponential(delay * dynamics_.modes()[k].drift), a, b, k);
    return detail::finite(result);
  }

  // Two-sided cross spectral density per angular frequency, with
  // C(t) = integral S(w) exp(iwt) dw/(2 pi).
  Complex spectrum(std::span<const double> x, std::span<const double> y, double omega) const {
    if (!std::isfinite(omega)) throw std::invalid_argument("fluctuations: nonfinite frequency");
    auto a = project(x), b = project(y);
    Complex total{};
    for (std::size_t k = 0; k < dynamics_.modes().size(); ++k) {
      const auto& drift = dynamics_.modes()[k].drift;
      total += detail::response(drift, omega, k, a, b) + std::conj(detail::response(drift, omega, k, b, a));
    }
    return {detail::finite(total.real()), detail::finite(total.imag())};
  }
};

struct SpatialMoments {
  double mean_variance;     // Var(site mean)
  double dispersion;        // E sum_i (x_i - site mean)^2 / n
  double roughness;         // E sum_edges w_ij (x_i - x_j)^2 / n
  double within_components; // expected variance about each connected component mean, weighted by component size
};

// One common local observation vector per site. The state has zero
// equilibrium mean. Traces over graph modes are basis-independent even
// under shared forcing and repeated Laplacian eigenvalues.
inline SpatialMoments spatial_moments(const Stationary& process, std::span<const double> observation) {
  const auto& d = process.dynamics();
  const auto p = d.width(), n = d.graph().size();
  detail::check(observation, p);
  Vector mean(n * p);
  double trace = 0, rough = 0, within = 0;
  for (std::size_t k = 0; k < n; ++k) {
    auto block = process.modal_covariance(k, k);
    double var = 0;
    for (std::size_t i = 0; i < p; ++i) {
      mean[k * p + i] = observation[i] / n;
      for (std::size_t j = 0; j < p; ++j)
        var += observation[i] * observation[j] * block(i, j);
    }
    trace += var;
    rough += d.modes()[k].lambda * var;
    if (k >= d.graph().components()) within += var;
  }
  double variance = process.covariance(mean, mean);
  double dispersion = d.graph().components() == 1 ? within / n : trace / n - variance;
  return {variance, detail::finite(dispersion), detail::finite(rough / n), detail::finite(within / n)};
}

} // namespace klimax::fluctuations
