// Joint moments of stand stock and change. Integrate the product of
// Gaussian coefficients and Gaussian log-measurement errors exactly.
#pragma once

#include "model.hpp"

#include <array>
#include <set>
#include <tuple>

namespace ecology::forest::allometry {

// One loading vector on a standard normal error. A common key denotes
// the SAME error across stems and dates, including across sites.
struct Loading {
  Id key;
  double log_dbh = 0, log_height = 0, log_gravity = 0;
};

struct Stem {
  Id site, tag;
  double year;
  Tree size;
  std::vector<Loading> errors{};
};

struct StockOptions {
  double fraction = 1, fraction_sd = 0; // 1 and 0 give dry mass
  double annual_correlation = 0;        // tree residual, raised to elapsed years
};

struct Components {
  double coefficients = 0, measurements = 0, site = 0, residual = 0, fraction = 0;
  double total() const { return coefficients + measurements + site + residual + fraction; }
};

struct Individual {
  double mean;
  Components variance;
  bool known_site;
  std::optional<bool> outside_range;
};

struct Stock {
  std::vector<Individual> stems;
  Vector mean;
  std::vector<Components> matrix; // covariance of arbitrary signed sums
  const Components& covariance(std::size_t i, std::size_t j) const {
    if (i >= mean.size() || j >= mean.size()) throw std::out_of_range("forest allometry: covariance index");
    return matrix.at(i * mean.size() + j);
  }
};

namespace detail {
inline double dot(const Vector& x, const Vector& y) { return std::inner_product(x.begin(), x.end(), y.begin(), 0.); }

inline double bilinear(const Vector& x, const Matrix& m, const Vector& y) {
  double v = 0;
  for (std::size_t i = 0; i < m.n; ++i)
    for (std::size_t j = 0; j < m.n; ++j)
      v += x[i] * m(i, j) * y[j];
  return v;
}

// log E exp(x' b + b' V b/2) for b=N(beta,LL') minus its value
// with fixed coefficients. Separate the latter to avoid subtracting
// two large log masses when a measurement variance is nearly zero.
// Completing the square requires a positive definite Q.
inline double correction(const Model& model, const Vector& x, const Matrix& v) {
  const auto& l = model.lower_factor();
  if (!l.n) return 0;
  if (!v.n) return .5 * bilinear(x, model.covariance(), x);
  const auto& beta = model.coefficients();
  const auto vb = calx::linalg::multiply(v, beta);
  double answer = 0;
  const auto p = beta.size();
  const auto lt = calx::linalg::transpose(l);
  auto q = Matrix::identity(p);
  auto scaled = lt * v * l;
  for (std::size_t i = 0; i < p; ++i)
    for (std::size_t j = 0; j < p; ++j)
      q(i, j) -= scaled(i, j);
  auto f = calx::linalg::cholesky(q);
  if (!f.positive_definite) throw std::domain_error("forest allometry: Gaussian product has no finite moment");
  Vector rhs = x;
  for (std::size_t j = 0; j < p; ++j) {
    rhs[j] += vb[j];
    answer -= std::log(f.l(j, j));
  }
  const auto u = calx::linalg::multiply(lt, rhs);
  return answer + .5 * dot(u, calx::linalg::cholesky_solve(f, u));
}

inline void check(const StockOptions& o) {
  if (!(positive(o.fraction) && o.fraction <= 1 && o.fraction_sd >= 0 &&
        o.fraction_sd * o.fraction_sd <= o.fraction * (1 - o.fraction) && o.annual_correlation >= 0 &&
        o.annual_correlation <= 1))
    throw std::invalid_argument("forest allometry: invalid fraction moments or temporal correlation");
}

struct Node {
  Linear predictor;
  Id site, tag;
  double year;
  std::map<Id, Vector> loading;
  Matrix measurement;
  double log_adjustment, mean;

  Node(const Model& model, const Stem& stem, const StockOptions& settings)
      : predictor(model.linear(stem.site, stem.size)), site(stem.site), tag(stem.tag), year(stem.year) {
    if (!std::isfinite(year)) throw std::invalid_argument("forest allometry: non-finite year");
    const auto d = predictor.design.size();
    if (!stem.errors.empty()) measurement = Matrix(d);
    for (const auto& e : stem.errors) {
      if (!(std::isfinite(e.log_dbh) && std::isfinite(e.log_height) && std::isfinite(e.log_gravity)))
        throw std::invalid_argument("forest allometry: invalid uncertainty loading");
      const auto z = features(model.equation(), 0, e.log_dbh, e.log_height, e.log_gravity);
      if (!loading.emplace(e.key, z).second)
        throw std::invalid_argument("forest allometry: duplicate loading key in one stem");
      for (std::size_t i = 0; i < d; ++i)
        for (std::size_t j = 0; j < d; ++j)
          measurement(i, j) += z[i] * z[j];
    }
    const auto& beta = model.coefficients();
    log_adjustment = correction(model, predictor.design, measurement);
    const double log_core = dot(predictor.design, beta) + .5 * bilinear(beta, measurement, beta) + log_adjustment;
    mean =
        settings.fraction * std::exp(log_core + predictor.offset + .5 * (predictor.site_variance + model.tree_variance()));
    if (!positive(mean)) throw std::overflow_error("forest allometry: unrepresentable mean");
  }
};

// Covariances of successive conditional means. Integrate shared
// coefficients first, then the log predictors, site, tree and carbon ratio.
inline Components pair(const Model& model, const Node& a, const Node& b, const StockOptions& settings) {
  const auto& x = a.predictor.design;
  const auto& y = b.predictor.design;
  double coefficients = bilinear(x, model.covariance(), y), measurements = 0;
  if (a.measurement.n || b.measurement.n) {
    const auto p = x.size();
    Matrix independent(p);
    Vector sum(p);
    for (std::size_t i = 0; i < p; ++i)
      sum[i] = x[i] + y[i];
    for (const auto* node : {&a, &b})
      if (node->measurement.n)
        for (std::size_t k = 0; k < p * p; ++k)
          independent.a[k] += node->measurement.a[k];
    const auto u = correction(model, sum, independent);
    coefficients = u - a.log_adjustment - b.log_adjustment;
    bool shared = false;
    for (const auto& [key, r] : a.loading) {
      const auto it = b.loading.find(key);
      if (it == b.loading.end()) continue;
      shared = true;
      const auto& s = it->second;
      measurements += dot(r, model.coefficients()) * dot(s, model.coefficients());
      for (std::size_t i = 0; i < p; ++i)
        for (std::size_t j = 0; j < p; ++j)
          independent(i, j) += r[i] * s[j] + s[i] * r[j];
    }
    if (shared) measurements += correction(model, sum, independent) - u;
  }
  const double site = a.site == b.site ? a.predictor.site_variance : 0;
  double residual = 0;
  if (a.site == b.site && a.tag == b.tag) {
    const double elapsed = std::abs(a.year - b.year);
    residual = model.tree_variance() * (elapsed == 0 ? 1 : std::pow(settings.annual_correlation, elapsed));
  }
  double product = a.mean * b.mean;
  auto component = [&](double log_ratio) {
    const double result = product * std::expm1(log_ratio);
    product *= std::exp(log_ratio);
    return result;
  };
  const double ratio = settings.fraction_sd / settings.fraction;
  Components result{component(coefficients), component(measurements), component(site), component(residual),
                    product * ratio * ratio};
  if (!std::isfinite(result.total())) throw std::overflow_error("forest allometry: unrepresentable covariance");
  return result;
}

struct Sum {
  long double beta = 0, predictor = 0, site = 0, tree = 0, fraction = 0;
  void add(const Components& x, long double w) {
    beta += w * x.coefficients;
    predictor += w * x.measurements;
    site += w * x.site;
    tree += w * x.residual;
    fraction += w * x.fraction;
  }
  Components result() const {
    Components x{static_cast<double>(beta), static_cast<double>(predictor), static_cast<double>(site),
                 static_cast<double>(tree), static_cast<double>(fraction)};
    if (!std::isfinite(x.total())) throw std::overflow_error("forest allometry: stock covariance overflow");
    return x;
  }
};
} // namespace detail

inline Individual predict(const Model& model, const Stem& stem, const StockOptions& settings = {}) {
  detail::check(settings);
  const detail::Node node(model, stem, settings);
  return {node.mean, detail::pair(model, node, node, settings), model.known(stem.site), node.predictor.outside_range};
}

// Rows of weights can encode plot totals, Mg/ha, contrasts across dates
// and totals over multiple plots. Preserve one row per actual tree visit.
inline Stock stock(const Model& model, std::span<const Stem> stems, std::span<const Vector> weights,
                   const StockOptions& settings = {}) {
  detail::check(settings);
  const auto n = stems.size(), k = weights.size();
  if (!n || !k || k > std::numeric_limits<std::size_t>::max() / k)
    throw std::invalid_argument("forest allometry: require observations and valid output count");
  for (const auto& w : weights) {
    if (w.size() != n) throw std::invalid_argument("forest allometry: inconsistent weight vector");
    for (double a : w)
      if (!std::isfinite(a)) throw std::invalid_argument("forest allometry: non-finite weight");
  }
  Stock out;
  std::vector<detail::Node> nodes;
  nodes.reserve(n);
  std::set<std::tuple<Id, Id, double>> visits;
  std::vector<detail::Sum> sums(k * k);
  std::vector<long double> means(k);
  for (std::size_t i = 0; i < n; ++i) {
    const auto& a = nodes.emplace_back(model, stems[i], settings);
    if (!visits.emplace(a.site, a.tag, a.year).second)
      throw std::invalid_argument("forest allometry: repeated observation of the same tagged tree and date");
    for (std::size_t h = 0; h < k; ++h)
      means[h] += static_cast<long double>(weights[h][i]) * a.mean;
    for (std::size_t j = 0; j <= i; ++j) {
      const auto cov = detail::pair(model, a, nodes[j], settings);
      if (i == j) out.stems.push_back({a.mean, cov, model.known(a.site), a.predictor.outside_range});
      for (std::size_t h = 0; h < k; ++h)
        for (std::size_t l = 0; l <= h; ++l) {
          long double w = static_cast<long double>(weights[h][i]) * weights[l][j];
          if (i != j) w += static_cast<long double>(weights[h][j]) * weights[l][i];
          sums[h * k + l].add(cov, w);
        }
    }
  }
  out.matrix.resize(k * k);
  for (std::size_t h = 0; h < k; ++h) {
    const double mean = static_cast<double>(means[h]);
    if (!std::isfinite(mean)) throw std::overflow_error("forest allometry: stock mean overflow");
    out.mean.push_back(mean);
    for (std::size_t l = 0; l <= h; ++l)
      out.matrix[h * k + l] = out.matrix[l * k + h] = sums[h * k + l].result();
  }
  return out;
}

// A single equation choice for the inventory, including all revisits.
// With externally supplied weights this can also be used for sensitivity
// to alternative calibrations of the same equation.
struct Candidate {
  double weight;
  Model model;
};

struct Mixture {
  Vector mean;
  Matrix within, between;
  double covariance(std::size_t i, std::size_t j) const {
    if (i >= mean.size() || j >= mean.size()) throw std::out_of_range("forest allometry: covariance index");
    return within(i, j) + between(i, j);
  }
};

inline Mixture mixture(std::span<const Candidate> candidates, std::span<const Stem> stems, std::span<const Vector> weights,
                       const StockOptions& settings = {}) {
  double total = 0;
  for (const auto& c : candidates) {
    if (!detail::positive(c.weight)) throw std::invalid_argument("forest allometry: expected positive model weight");
    total += c.weight;
  }
  if (!detail::positive(total)) throw std::invalid_argument("forest allometry: invalid total model weight");
  const auto k = weights.size();
  if (!k || k > std::numeric_limits<std::size_t>::max() / k)
    throw std::invalid_argument("forest allometry: invalid mixture output count");
  Mixture result{Vector(k), Matrix(k), Matrix(k)};
  std::vector<Vector> means;
  for (const auto& c : candidates) {
    auto report = stock(c.model, stems, weights, settings);
    const double probability = c.weight / total;
    for (std::size_t i = 0; i < k; ++i) {
      result.mean[i] += probability * report.mean[i];
      for (std::size_t j = 0; j < k; ++j)
        result.within(i, j) += probability * report.covariance(i, j).total();
    }
    means.push_back(std::move(report.mean));
  }
  for (std::size_t i = 0; i < k; ++i) {
    for (std::size_t j = 0; j <= i; ++j) {
      long double between = 0;
      for (std::size_t a = 0; a < candidates.size(); ++a) {
        const long double w = static_cast<long double>(candidates[a].weight) / total;
        between += w * (means[a][i] - result.mean[i]) * (means[a][j] - result.mean[j]);
      }
      result.between(i, j) = result.between(j, i) = static_cast<double>(between);
      if (!std::isfinite(result.covariance(i, j)))
        throw std::overflow_error("forest allometry: mixture covariance overflow");
    }
  }
  return result;
}

} // namespace ecology::forest::allometry
