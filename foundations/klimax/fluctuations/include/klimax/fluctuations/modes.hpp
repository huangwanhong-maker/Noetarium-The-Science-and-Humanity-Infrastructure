// Linear fluctuations on weighted undirected graphs. See fluctuations/README.md for
// the model, units, Laplacian convention, source literature and limitations.
#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/linalg/eigenvalues.hpp>
#include <calx/linalg/expm.hpp>
#include <calx/linalg/rectangular.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace klimax::fluctuations {

using calx::linalg::Matrix;
using Vector = std::vector<double>;
using Complex = std::complex<double>;

namespace detail {

inline std::size_t product(std::size_t a, std::size_t b) {
  if (a && b > std::numeric_limits<std::size_t>::max() / a) throw std::length_error("fluctuations: size overflow");
  return a * b;
}

inline void check(std::span<const double> x, std::size_t size) {
  if (x.size() != size) throw std::invalid_argument("fluctuations: inconsistent dimensions");
  for (auto z : x)
    if (!std::isfinite(z)) throw std::invalid_argument("fluctuations: nonfinite input");
}

inline void check(const Matrix& x, std::size_t size) {
  if (x.n != size) throw std::invalid_argument("fluctuations: inconsistent matrix order");
  check(x.a, product(size, size));
}

inline double finite(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("fluctuations: nonfinite calculation");
  return x;
}

using calx::linalg::transpose;

inline Matrix symmetric(const Matrix& m) {
  Matrix x(m.n);
  for (std::size_t i = 0; i < m.n; ++i)
    for (std::size_t j = 0; j < m.n; ++j)
      x(i, j) = std::midpoint(m(i, j), m(j, i));
  return x;
}

inline Matrix exponential(const Matrix& a) {
  finite(calx::linalg::norm1(a));
  for (double x : a.a)
    finite(x);
  auto m = calx::linalg::expm(a);
  for (double x : m.a)
    finite(x);
  return m;
}

inline double largest(const Matrix& a) {
  for (auto x : a.a)
    finite(x);
  return finite(calx::linalg::symmetric_eigen(a).values.back());
}
} // namespace detail

struct Edge {
  std::size_t i, j;
  double weight = 1;
};

// An unnormalized graph Laplacian. Count the null modes from connectivity,
// so very weak links cannot silently be treated as disconnected pieces.
class Graph {
  Matrix laplacian_;
  calx::linalg::SymmetricEigen spectrum_;
  std::size_t components_;

public:
  Graph(std::size_t sites, const std::vector<Edge>& edges) : components_(sites) {
    if (!sites) throw std::invalid_argument("fluctuations: empty network");
    detail::product(sites, sites);
    laplacian_ = Matrix(sites);
    std::vector<std::size_t> parent(sites);
    std::iota(parent.begin(), parent.end(), 0);
    auto root = [&](std::size_t i) {
      while (parent[i] != i) {
        parent[i] = parent[parent[i]];
        i = parent[i];
      }
      return i;
    };
    for (const auto& [i, j, w] : edges) {
      if (i >= sites || j >= sites || i == j || !(w > 0) || !std::isfinite(w))
        throw std::invalid_argument("fluctuations: expected a positive link between two distinct sites");
      laplacian_(i, i) = detail::finite(laplacian_(i, i) + w);
      laplacian_(j, j) = detail::finite(laplacian_(j, j) + w);
      laplacian_(i, j) -= w;
      laplacian_(j, i) -= w;
      auto a = root(i), b = root(j);
      if (a != b) {
        parent[a] = b;
        --components_;
      }
    }
    const double scale = detail::finite(calx::linalg::norm1(laplacian_));
    if (scale == 0) {
      spectrum_ = {Vector(sites), Matrix::identity(sites)};
      return;
    }
    Matrix unit = laplacian_;
    for (auto& x : unit.a)
      x /= scale;
    spectrum_ = calx::linalg::symmetric_eigen(unit);
    const double tol = 64 * sites * std::numeric_limits<double>::epsilon();
    for (std::size_t k = 0; k < sites; ++k) {
      auto& lambda = spectrum_.values[k];
      if (k < components_) {
        if (!(std::abs(lambda) <= tol)) throw std::runtime_error("fluctuations: Laplacian null space unresolved");
        lambda = 0;
      } else {
        if (!(lambda > tol) || !(lambda * scale > 0))
          throw std::runtime_error("fluctuations: unresolved positive Laplacian mode");
        lambda = detail::finite(lambda * scale);
      }
    }
    detail::check(spectrum_.vectors, sites);
  }

  std::size_t size() const { return laplacian_.n; }
  std::size_t components() const { return components_; }
  const Matrix& laplacian() const { return laplacian_; }
  const Matrix& basis() const { return spectrum_.vectors; }
  const Vector& eigenvalues() const { return spectrum_.values; }

  // Input [site][coordinate] to [mode][coordinate], or the inverse.
  Vector transform(std::span<const double> input, std::size_t coordinates, bool inverse = false) const {
    if (!coordinates) throw std::invalid_argument("fluctuations: no site coordinates");
    detail::check(input, detail::product(size(), coordinates));
    Vector result(input.size());
    for (std::size_t i = 0; i < size(); ++i)
      for (std::size_t j = 0; j < size(); ++j) {
        double weight = inverse ? basis()(i, j) : basis()(j, i);
        for (std::size_t k = 0; k < coordinates; ++k)
          result[i * coordinates + k] += weight * input[j * coordinates + k];
      }
    for (double z : result)
      detail::finite(z);
    return result;
  }
};

struct Mode {
  double lambda;
  Matrix drift;
  Complex leading;   // one eigenvalue of maximal real part
  double reactivity; // instantaneous log norm growth in the given coordinates

  double gain(double time) const {
    if (!(time >= 0) || !std::isfinite(time)) throw std::invalid_argument("fluctuations: duration");
    auto p = detail::exponential(time * drift);
    return std::sqrt(std::max(0., detail::largest(detail::transpose(p) * p)));
  }
};

// The same local Jacobian is repeated at every node. Each coordinate
// diffuses independently. Coordinates with zero diffusion are allowed.
class Dynamics {
  Graph graph_;
  std::vector<Mode> modes_;
  std::size_t fastest_ = 0;

public:
  Dynamics(Graph graph, const Matrix& local, std::span<const double> diffusion) : graph_(std::move(graph)) {
    if (!local.n || local.n > 12) throw std::invalid_argument("fluctuations: expected one to twelve coordinates per site");
    detail::check(local, local.n);
    detail::check(diffusion, local.n);
    for (auto d : diffusion)
      if (d < 0) throw std::invalid_argument("fluctuations: negative diffusivity");
    for (double lambda : graph_.eigenvalues()) {
      Matrix a = local;
      for (std::size_t i = 0; i < a.n; ++i)
        a(i, i) = detail::finite(a(i, i) - lambda * diffusion[i]);
      double scale = detail::finite(calx::linalg::norm1(a));
      Matrix unit = a;
      if (scale > 0)
        for (auto& x : unit.a)
          x /= scale;
      auto values = calx::linalg::eigenvalues(unit);
      Complex lead{-std::numeric_limits<double>::infinity(), 0};
      for (auto z : values) {
        detail::finite(z.real());
        detail::finite(z.imag());
        if (z.real() > lead.real()) lead = z;
      }
      lead *= scale;
      detail::finite(lead.real());
      detail::finite(lead.imag());
      modes_.push_back({lambda, a, lead, detail::largest(detail::symmetric(a))});
      if (lead.real() > modes_[fastest_].leading.real()) fastest_ = modes_.size() - 1;
    }
  }

  const Graph& graph() const { return graph_; }
  const std::vector<Mode>& modes() const { return modes_; }
  std::size_t width() const { return modes_.front().drift.n; }
  std::size_t size() const { return graph_.size() * width(); }
  std::size_t fastest() const { return fastest_; }
  double growth() const { return modes_[fastest_].leading.real(); }
  bool diffusion_unstable() const { return modes_[0].leading.real() < 0 && growth() > 0; }
};

} // namespace klimax::fluctuations
