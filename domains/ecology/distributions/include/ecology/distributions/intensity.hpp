// Integrated distribution models on quadrature cells. A record's
// exposure combines cell area, search effort and known detection.
#pragma once
#include <calx/linalg/cholesky.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ecology::distributions {
using Vector = std::vector<double>;
using calx::linalg::Matrix;
enum class Survey { count, presence, conditional };
struct Cell {
  Vector x; // include an explicit intercept only when identifiable
  double exposure;
  std::uint32_t y;
  Survey survey = Survey::count;
  std::size_t campaign = 0; // conditional surveys share a profiled scale within a campaign
  std::size_t block = 0;    // independent groups for a sandwich comparison
};

struct Likelihood {
  double log_likelihood;
  Vector score;
  Matrix curvature;
  Vector expected;
  std::map<std::size_t, Vector> block_scores;
};

namespace detail {
inline void finite(double x) {
  if (!std::isfinite(x)) throw std::invalid_argument("nonfinite species distribution input");
}
inline double predictor(std::span<const double> x, std::span<const double> beta) {
  if (x.size() != beta.size()) throw std::invalid_argument("environment column count");
  const auto eta = std::inner_product(x.begin(), x.end(), beta.begin(), 0.);
  finite(eta);
  return eta;
}

struct Source {
  double total = 0, maximum = -std::numeric_limits<double>::infinity();
  long double sum = 0;
  Vector center, reference;
};
struct Kernel {
  double logp, score, curvature, expected;
};
inline Kernel visit(double log_mu, std::uint32_t y, bool binary) {
  if (binary && y > 1) throw std::invalid_argument("presence is binary");
  if (binary && y && log_mu > std::log(750.)) return {0, 0, 0, 1};
  const double mu = std::exp(log_mu);
  if (!std::isfinite(mu)) throw std::overflow_error("species intensity");
  const double hit = -std::expm1(-mu);
  if (!binary || !y) return {y * log_mu - mu - std::lgamma(double(y) + 1), y - mu, mu, binary ? hit : mu};
  // log(1-exp(-mu)) for an occupied quadrat. Series keep derivatives
  // nonzero when subtracting two nearly equal numbers would lose them.
  if (mu < 1e-4) {
    const auto z = mu * mu;
    return {log_mu - .5 * mu + z / 24 - z * z / 2880, 1 - .5 * mu + z / 12 - z * z / 720, .5 * mu - z / 6 + z * z / 180,
            hit};
  }
  const auto s = mu * std::exp(-mu) / hit;
  return {mu > 1 ? std::log1p(-std::exp(-mu)) : std::log(hit), s, s * (mu + s - 1), hit};
}
inline void validate(std::span<const Cell> data, std::span<const double> beta) {
  const auto p = beta.size();
  if (data.empty() || p > std::numeric_limits<std::size_t>::max() / std::max<std::size_t>(1, p))
    throw std::invalid_argument("species data dimensions");
  for (auto q : beta)
    finite(q);
  for (auto& cell : data) {
    if (cell.x.size() != p || !std::isfinite(cell.exposure) || cell.exposure <= 0)
      throw std::invalid_argument("species predictor length or exposure");
    if (cell.survey != Survey::count && cell.survey != Survey::presence && cell.survey != Survey::conditional)
      throw std::invalid_argument("invalid species survey");
    if (cell.survey == Survey::presence && cell.y > 1) throw std::invalid_argument("binary presence");
    for (auto q : cell.x)
      finite(q);
  }
}

inline Likelihood evaluate(std::span<const Cell> data, std::span<const double> beta, bool blocks) {
  const auto n = data.size(), p = beta.size();
  std::map<std::size_t, Source> groups;
  Vector eta(n);
  for (std::size_t i = 0; i < n; ++i) {
    auto& d = data[i];
    eta[i] = predictor(d.x, beta) + std::log(d.exposure);
    finite(eta[i]);
    if (d.survey == Survey::conditional) {
      auto& g = groups[d.campaign];
      if (g.reference.empty()) g.reference = d.x;
      g.total += d.y;
      g.maximum = std::max(g.maximum, eta[i]);
    }
  }
  long double ll = 0;
  for (auto& [id, g] : groups) {
    if (!g.total) throw std::invalid_argument("empty conditional survey");
    ll += std::lgamma(g.total + 1);
    g.center.resize(p);
  }
  for (std::size_t i = 0; i < n; ++i)
    if (data[i].survey == Survey::conditional) {
      const auto& d = data[i];
      auto& g = groups.at(d.campaign);
      eta[i] -= g.maximum;
      const auto w = std::exp(eta[i]);
      g.sum += w;
      for (std::size_t j = 0; j < p; ++j)
        g.center[j] += w * (d.x[j] - g.reference[j]);
    }
  for (auto& [id, g] : groups)
    for (auto& u : g.center)
      u /= static_cast<double>(g.sum);
  Likelihood result{0, Vector(p), Matrix(p), Vector(n), {}};
  Vector x(p);
  for (std::size_t i = 0; i < n; ++i) {
    const auto& d = data[i];
    Kernel part;
    if (d.survey == Survey::conditional) {
      auto& g = groups.at(d.campaign);
      const auto logp = eta[i] - std::log(static_cast<double>(g.sum));
      const double e = g.total * std::exp(logp);
      part = {d.y * logp - std::lgamma(double(d.y) + 1), d.y - e, e, e};
      for (std::size_t j = 0; j < p; ++j)
        x[j] = (d.x[j] - g.reference[j]) - g.center[j];
    } else {
      part = visit(eta[i], d.y, d.survey == Survey::presence);
      x = d.x;
    }
    Vector* b = nullptr;
    if (blocks) {
      b = &result.block_scores[d.block];
      if (b->empty()) b->resize(p);
    }
    result.expected[i] = part.expected;
    ll += part.logp;
    for (std::size_t j = 0; j < p; ++j) {
      const double z = x[j] * part.score;
      result.score[j] += z;
      if (b) (*b)[j] += z;
      for (std::size_t k = 0; k <= j; ++k)
        result.curvature(j, k) += x[k] * x[j] * part.curvature;
    }
  }
  for (std::size_t j = 0; j < p; ++j)
    for (std::size_t k = 0; k < j; ++k)
      result.curvature(k, j) = result.curvature(j, k);
  result.log_likelihood = static_cast<double>(ll);
  finite(result.log_likelihood);
  for (double xj : result.score)
    finite(xj);
  for (double h : result.curvature.a)
    finite(h);
  return result;
}
} // namespace detail

inline Likelihood likelihood(std::span<const Cell> data, std::span<const double> beta) {
  detail::validate(data, beta);
  return detail::evaluate(data, beta, true);
}

struct Options {
  Vector penalty{}; // ridge precision per coefficient around zero
  std::size_t max_steps = 100;
  double tolerance = 1.e-11;
};

struct Fit {
  Vector beta;
  Matrix inverse;                 // inverse penalized observed information
  std::optional<Matrix> sandwich; // uncorrected sum over blocks
  double log_likelihood;
  std::size_t steps, blocks;
  bool absolute;         // at least one absolute survey included
  bool requires_penalty; // data curvature alone lacks full numerical rank
};

namespace detail {
struct Factor {
  calx::linalg::Cholesky scaled;
  Vector scale;
  bool usable() const {
    if (!scaled.positive_definite) return false;
    for (std::size_t j = 0; j < scale.size(); ++j)
      if (!(scaled.l(j, j) > 1e-7 && std::isfinite(scaled.l(j, j)))) return false;
    return true;
  }
  Vector solve(Vector y) const {
    for (std::size_t j = 0; j < scale.size(); ++j)
      y[j] /= scale[j];
    auto z = calx::linalg::cholesky_solve(scaled, y);
    for (std::size_t j = 0; j < scale.size(); ++j) {
      z[j] /= scale[j];
      finite(z[j]);
    }
    return z;
  }
};
inline Factor factor(Matrix info) {
  Vector d(info.n);
  for (std::size_t i = 0; i < info.n; ++i) {
    if (!(info(i, i) > 0)) return {{}, {}};
    d[i] = std::sqrt(info(i, i));
  }
  for (std::size_t i = 0; i < info.n; ++i)
    for (std::size_t j = 0; j < info.n; ++j)
      info(i, j) = info(i, j) / d[i] / d[j];
  return {calx::linalg::cholesky(info), std::move(d)};
}
inline double objective(double value, std::span<const double> beta, std::span<const double> penalty) {
  for (std::size_t j = 0; j < beta.size(); ++j)
    value -= .5 * beta[j] * penalty[j] * beta[j];
  finite(value);
  return value;
}
} // namespace detail

inline Fit fit(std::span<const Cell> data, Vector beta, Options options = {}) {
  detail::validate(data, beta);
  const auto p = beta.size();
  if (p == 0 || options.max_steps == 0 ||
      !(std::isfinite(options.tolerance) && options.tolerance > 0 && options.tolerance < 1))
    throw std::invalid_argument("invalid species fit controls");
  auto& penalty = options.penalty;
  if (penalty.empty()) penalty.resize(p);
  if (penalty.size() != p) throw std::invalid_argument("ridge dimension");
  for (double r : penalty)
    if (!std::isfinite(r) || r < 0) throw std::invalid_argument("ridge precision");
  const bool absolute = std::any_of(data.begin(), data.end(), [](auto& c) { return c.survey != Survey::conditional; });
  auto a = detail::evaluate(data, beta, false);
  for (std::size_t step = 0; step <= options.max_steps; ++step) {
    auto score = a.score;
    auto info = a.curvature;
    for (std::size_t j = 0; j < p; ++j) {
      score[j] -= penalty[j] * beta[j];
      info(j, j) += penalty[j];
    }
    const auto system = detail::factor(info);
    if (!system.usable()) throw std::invalid_argument("unsupported species model directions");
    auto delta = system.solve(score);
    const double slope = detail::predictor(delta, score);
    double change = 0;
    for (std::size_t j = 0; j < p; ++j)
      change = std::max(change, std::abs(delta[j]) / (1 + std::abs(beta[j])));
    if (change <= options.tolerance && slope <= options.tolerance) {
      auto result = detail::evaluate(data, beta, true);
      const auto count = result.block_scores.size();
      Matrix inverse(p);
      for (std::size_t j = 0; j < p; ++j) {
        Vector unit(p);
        unit[j] = 1;
        const auto column = system.solve(unit);
        for (std::size_t k = 0; k < p; ++k)
          inverse(k, j) = column[k];
      }
      std::optional<Matrix> sandwich;
      if (count > 1) {
        sandwich.emplace(p);
        for (auto& [id, u] : result.block_scores) {
          auto z = system.solve(u);
          for (std::size_t j = 0; j < p; ++j)
            for (std::size_t k = 0; k < p; ++k)
              (*sandwich)(j, k) += z[j] * z[k];
        }
        for (double x : sandwich->a)
          detail::finite(x);
      }
      return {std::move(beta),
              std::move(inverse),
              std::move(sandwich),
              result.log_likelihood,
              step,
              count,
              absolute,
              !detail::factor(a.curvature).usable()};
    }
    if (step == options.max_steps) break;
    if (!(slope > 0)) throw std::runtime_error("species fit failed to ascend");
    const auto old = detail::objective(a.log_likelihood, beta, penalty);
    const double slack = 32 * std::numeric_limits<double>::epsilon() * (1 + std::abs(old));
    bool accepted = false;
    for (double f = 1; f >= 0x1p-40; f *= .5) {
      auto candidate = beta;
      for (std::size_t j = 0; j < p; ++j)
        candidate[j] += f * delta[j];
      try {
        auto next = detail::evaluate(data, candidate, false);
        if (detail::objective(next.log_likelihood, candidate, penalty) + slack >= old + 1e-4 * f * slope) {
          beta = std::move(candidate);
          a = std::move(next);
          accepted = true;
          break;
        }
      } catch (const std::overflow_error&) { /* reduce step */
      }
    }
    if (!accepted) throw std::runtime_error("species likelihood line search failed");
  }
  throw std::runtime_error("no finite optimum located within species fit budget");
}

struct Effect {
  double log_ratio;
  double se;
  std::optional<double> block_se;
};
inline Effect contrast(const Fit& model, std::span<const double> row) {
  const auto p = row.size();
  if (!p || model.beta.size() != p || p > std::numeric_limits<std::size_t>::max() / p)
    throw std::invalid_argument("invalid species contrast");
  auto sd = [&](const Matrix& c) {
    if (c.n != p || c.a.size() != p * p) throw std::invalid_argument("invalid coefficient covariance");
    double variance = 0, scale = 0;
    for (std::size_t j = 0; j < p; ++j)
      for (std::size_t k = 0; k < p; ++k) {
        const auto u = c(j, k) * row[j] * row[k];
        variance += u;
        scale += std::abs(u);
      }
    detail::finite(variance);
    detail::finite(scale);
    if (variance < -1e-10 * scale) throw std::runtime_error("indefinite variance");
    return std::sqrt(std::max(variance, 0.));
  };
  Effect e{detail::predictor(row, model.beta), sd(model.inverse), {}};
  if (model.sandwich) e.block_se = sd(*model.sandwich);
  return e;
}

inline double expected_count(const Fit& m, std::span<const double> row, double exposure) {
  if (!m.absolute || !(std::isfinite(exposure) && exposure > 0))
    throw std::invalid_argument("absolute observation and exposure needed");
  auto y = std::exp(std::log(exposure) + detail::predictor(row, m.beta));
  if (!std::isfinite(y)) throw std::overflow_error("expected count");
  return y;
}

// Fix the observed total and compare the spatial allocation against
// exposure alone. Also evaluate the full count model when identifiable.
struct Assessment {
  double observed;
  std::optional<double> expected, deviance;
  double allocation_gain; // total log likelihood gain over uniform intensity
};
inline Assessment assess(const Fit& model, std::span<const Cell> test) {
  detail::validate(test, model.beta);
  Vector eta;
  double max = -std::numeric_limits<double>::infinity();
  long double y = 0, exposure = 0, total = 0, dev = 0;
  for (auto& c : test) {
    if (c.survey != Survey::count) throw std::invalid_argument("count test panel required");
    auto x = detail::predictor(c.x, model.beta) + std::log(c.exposure);
    max = std::max(max, x);
    eta.push_back(x);
    y += c.y;
    exposure += c.exposure;
    if (model.absolute) {
      const auto mu = std::exp(x);
      total += mu;
      dev += 2 * (mu - c.y + (c.y ? c.y * (std::log(double(c.y)) - x) : 0.));
    }
  }
  long double norm = 0, gain = 0;
  for (auto x : eta)
    norm += std::exp(x - max);
  const auto baseline = std::log(exposure) - std::log(norm);
  for (std::size_t i = 0; i < test.size(); ++i)
    gain += test[i].y * (eta[i] - max + baseline - std::log(test[i].exposure));
  Assessment out{double(y), {}, {}, double(gain)};
  if (model.absolute) {
    out.expected = double(total);
    out.deviance = std::max(0., double(dev));
    detail::finite(*out.expected);
    detail::finite(*out.deviance);
  }
  detail::finite(out.allocation_gain);
  return out;
}
} // namespace ecology::distributions
