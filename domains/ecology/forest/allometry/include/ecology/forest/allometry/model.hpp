// Calibrate log biomass from destructive harvests, partially pooling
// residual offsets across sites. All mass is oven-dry aboveground kg.
#pragma once

#include <ecology/forest/allometry.hpp>
#include <tyche/mixed/mixed.hpp>
#include <calx/linalg/qr.hpp>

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

namespace ecology::forest::allometry {

using Vector = std::vector<double>;
using Id = std::uint64_t;
using calx::linalg::Matrix;

enum class Equation {
  diameter,      // log D
  diameter_wood, // log D, log rho
  volume,        // log(rho D^2 H)
  separate       // log D, log H, log rho
};

struct Tree {
  double dbh_cm;
  double height_m = NAN, wood_gravity = NAN;
};

struct Harvest {
  Id site;
  Tree size;
  double dry_kg;
};

struct Linear {
  // For a tree at a calibration site the conditional offset itself depends
  // on the fixed effects. Subtract this dependence from the design vector.
  Vector design;
  double offset, site_variance;
  std::optional<bool> outside_range;
};

namespace detail {
inline bool positive(double x) { return std::isfinite(x) && x > 0; }
inline void check(Tree t, Equation equation) {
  const bool height = equation == Equation::volume || equation == Equation::separate;
  const bool wood = equation != Equation::diameter;
  if (!positive(t.dbh_cm) || (height && !positive(t.height_m)) || (wood && !positive(t.wood_gravity)))
    throw std::invalid_argument("forest allometry: required dimensions must be positive and finite");
}

inline Vector features(Equation equation, double intercept, double d, double h, double rho) {
  switch (equation) {
  case Equation::diameter:
    return {intercept, d};
  case Equation::diameter_wood:
    return {intercept, d, rho};
  case Equation::volume:
    return {intercept, 2 * d + h + rho};
  case Equation::separate:
    return {intercept, d, h, rho};
  }
  throw std::invalid_argument("forest allometry: invalid equation");
}

inline Vector design(Equation equation, Tree t) {
  check(t, equation);
  const double h = equation == Equation::volume || equation == Equation::separate ? std::log(t.height_m) : 0;
  const double rho = equation == Equation::diameter ? 0 : std::log(t.wood_gravity);
  return features(equation, 1, std::log(t.dbh_cm), h, rho);
}

struct Site {
  std::size_t count = 0;
  Vector mean;
  double response = 0;
};

struct Range {
  Tree low, high;
  bool outside(Tree t, Equation eq) const {
    return t.dbh_cm < low.dbh_cm || t.dbh_cm > high.dbh_cm ||
           (eq != Equation::diameter && (t.wood_gravity < low.wood_gravity || t.wood_gravity > high.wood_gravity)) ||
           ((eq == Equation::volume || eq == Equation::separate) &&
            (t.height_m < low.height_m || t.height_m > high.height_m));
  }
  void insert(Tree t) {
    low = {std::min(low.dbh_cm, t.dbh_cm), std::min(low.height_m, t.height_m), std::min(low.wood_gravity, t.wood_gravity)};
    high = {std::max(high.dbh_cm, t.dbh_cm), std::max(high.height_m, t.height_m),
            std::max(high.wood_gravity, t.wood_gravity)};
  }
};
} // namespace detail

class Model {
  Equation equation_;
  Vector beta_;
  Matrix covariance_, lower_;
  double tree_, site_;
  std::map<Id, detail::Site> groups_;
  std::optional<detail::Range> range_;

public:
  // Coefficients model mean log mass. An empty covariance fixes the
  // coefficients. The two other variances are on the log scale as well.
  Model(Equation eq, Vector beta, Matrix covariance = {}, double tree_variance = 0, double site_variance = 0)
      : equation_(eq), beta_(std::move(beta)), covariance_(std::move(covariance)), tree_(tree_variance),
        site_(site_variance) {
    const auto p = detail::features(eq, 1, 0, 0, 0).size();
    if (beta_.size() != p || !(tree_ >= 0 && site_ >= 0 && std::isfinite(site_ + tree_)))
      throw std::invalid_argument("forest allometry: inconsistent coefficients or log variances");
    for (double b : beta_)
      if (!std::isfinite(b)) throw std::invalid_argument("forest allometry: non-finite coefficient");
    if (covariance_.n == 0 && covariance_.a.empty()) return;
    if (covariance_.n != p || covariance_.a.size() != p * p)
      throw std::invalid_argument("forest allometry: covariance dimension");
    for (std::size_t i = 0; i < p; ++i)
      for (std::size_t j = 0; j <= i; ++j) {
        const double a = covariance_(i, j), b = covariance_(j, i);
        if (!(std::isfinite(a) && std::isfinite(b) && std::abs(a - b) <= 1e-11 * std::max(std::abs(a), std::abs(b))))
          throw std::invalid_argument("forest allometry: require symmetric covariance");
      }
    auto factor = calx::linalg::cholesky(covariance_);
    if (!factor.positive_definite) throw std::invalid_argument("forest allometry: covariance must be positive definite");
    lower_ = std::move(factor.l);
  }

  static Model from_power(Power law) {
    if (!detail::positive(law.scale)) throw std::invalid_argument("forest allometry: invalid scale");
    return {Equation::diameter, {law.b0 + std::log(law.scale), law.b1}};
  }

  Equation equation() const { return equation_; }
  const Vector& coefficients() const { return beta_; }
  const Matrix& covariance() const { return covariance_; }
  const Matrix& lower_factor() const { return lower_; }
  double tree_variance() const { return tree_; }
  double site_variance() const { return site_; }
  std::size_t sites() const { return groups_.size(); }
  bool known(Id site) const { return groups_.contains(site); }

  // Predict a new tree, even at a sampled site. A previously harvested
  // individual cannot also be a live independent prediction target.
  Linear linear(Id site, Tree t) const {
    Linear result{detail::design(equation_, t), 0, site_, {}};
    if (range_) result.outside_range = range_->outside(t, equation_);
    if (auto it = groups_.find(site); it != groups_.end()) {
      const auto& s = it->second;
      const double gain = s.count * site_ / (tree_ + s.count * site_);
      for (std::size_t j = 0; j < beta_.size(); ++j)
        result.design[j] -= gain * s.mean[j];
      result.offset = gain * s.response;
      result.site_variance = site_ * tree_ / (tree_ + s.count * site_);
    }
    return result;
  }

  static Model fit(Equation eq, std::span<const Harvest> data) {
    const auto p = detail::features(eq, 1, 0, 0, 0).size(), n = data.size();
    if (n <= p) throw std::invalid_argument("forest allometry: insufficient calibration trees");
    detail::Range range{data.front().size, data.front().size};
    std::map<Id, std::size_t> index;
    std::map<Id, detail::Site> groups;
    tyche::mixed::Data rows;
    rows.x.resize(p - 1);
    calx::linalg::Rectangular x(n, p);
    for (std::size_t i = 0; i < n; ++i) {
      const auto& row = data[i];
      if (!detail::positive(row.dry_kg)) throw std::invalid_argument("forest allometry: mass must be positive");
      const auto v = detail::design(eq, row.size);
      range.insert(row.size);
      const auto id = index.emplace(row.site, index.size()).first->second;
      rows.group.push_back(id);
      rows.y.push_back(std::log(row.dry_kg));
      auto& g = groups[row.site];
      ++g.count;
      g.response += rows.y.back();
      if (g.mean.empty()) g.mean.resize(p);
      for (std::size_t j = 0; j < p; ++j) {
        x(i, j) = v[j];
        g.mean[j] += v[j];
        if (j) rows.x[j - 1].push_back(v[j]);
      }
    }
    if (groups.size() < 2 || groups.size() == n)
      throw std::invalid_argument("forest allometry: require multiple sites and within-site replication");
    for (auto& [id, g] : groups) {
      for (auto& a : g.mean)
        a /= g.count;
      g.response /= g.count;
    }
    auto design = calx::linalg::qr(x, true, 1.e-10);
    if (design.rank != p) throw std::invalid_argument("forest allometry: collinear predictors");
    // Exclude designs with no residual contrasts at either level. In
    // particular, exact fits up to site offsets can drive sigma2 to zero.
    calx::linalg::Rectangular within(n, p - 1);
    Vector response(n);
    for (std::size_t i = 0; i < n; ++i) {
      const auto& g = groups.at(data[i].site);
      response[i] = rows.y[i] - g.response;
      for (std::size_t j = 1; j < p; ++j) {
        const double d = x(i, j) - g.mean[j];
        within(i, j - 1) = std::abs(d) > 1e-12 ? d : 0;
      }
    }
    const auto centered = calx::linalg::qr(std::move(within), true, 1.e-10);
    if (n <= groups.size() + centered.rank || groups.size() <= p - centered.rank)
      throw std::invalid_argument("forest allometry: insufficient contrasts within or between sites");
    const auto residual = calx::linalg::apply_qt(centered, response);
    double power = 0;
    for (std::size_t i = centered.rank; i < n; ++i)
      power += residual[i] * residual[i];
    if (!(power > 1.e-20 * n)) throw std::invalid_argument("forest allometry: zero within-site residual variation");

    tyche::mixed::Options options;
    options.search.x_tolerance = 1.e-7;
    options.search.f_tolerance = 1.e-7;
    const auto fit = tyche::mixed::fit(rows, options);
    if (!fit.converged || !detail::positive(fit.sigma2) || !std::isfinite(fit.criterion))
      throw std::runtime_error("forest allometry: REML failed to converge");
    const double random = fit.G(0, 0);
    // The inverse square root of I + (tau^2/sigma^2) 11' contracts
    // only the component along each site's constant vector.
    for (std::size_t i = 0; i < n; ++i) {
      const auto& g = groups.at(data[i].site);
      const double shrink = 1 - 1 / std::sqrt(1 + g.count * random / fit.sigma2);
      for (std::size_t j = 0; j < p; ++j)
        x(i, j) -= shrink * g.mean[j];
    }
    const auto factor = calx::linalg::qr(std::move(x), true, 1.e-10);
    if (factor.rank != p) throw std::domain_error("forest allometry: singular weighted design");
    auto covariance = calx::linalg::normal_inverse(factor);
    for (auto& entry : covariance.a)
      entry *= fit.sigma2;
    Model result(eq, fit.beta, std::move(covariance), fit.sigma2, random);
    result.groups_ = std::move(groups);
    result.range_ = range;
    return result;
  }
};

} // namespace ecology::forest::allometry
