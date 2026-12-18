// Scalar Gaussian trait inference on a fixed rooted tree. Linear passes
// integrate every internal state and recover the full conditional tree.
#pragma once
#include "tree.hpp"
#include <numbers>
#include <optional>
#include <span>

namespace evolution::phylogeny::comparative {

struct Normal {
  double mean = 0;
  double variance = 0; // zero denotes a point mass
};
using Observations = std::vector<std::optional<Normal>>;

struct Diffusion {
  double rate = 1;       // variance per unit time
  double attraction = 0; // inverse time, zero for Brownian motion
  double optimum = 0;
  void validate() const {
    if (!(std::isfinite(rate) && rate > 0 && std::isfinite(attraction) && attraction >= 0 && std::isfinite(optimum)))
      throw std::invalid_argument("invalid trait diffusion");
  }
  Normal stationary() const {
    validate();
    if (!attraction) throw std::domain_error("Brownian motion has no stationary distribution");
    const double v = static_cast<double>(.5L * rate / attraction);
    if (!(std::isfinite(v) && v > 0)) throw std::overflow_error("stationary variance out of range");
    return {optimum, v};
  }
};

namespace detail {
inline std::vector<int> order(const Tree& tree) {
  const auto n = tree.size();
  if (!tree.rooted || tree.root < 0 || std::size_t(tree.root) >= n || tree[tree.root].parent != -1)
    throw std::invalid_argument("expected a rooted tree");
  std::vector<bool> seen(n);
  std::vector<int> nodes{tree.root};
  seen[tree.root] = true;
  for (std::size_t k = 0; k < nodes.size(); ++k) {
    int parent = nodes[k];
    for (auto i : tree[parent].children) {
      if (i < 0 || std::size_t(i) >= n || seen[i] || tree[i].parent != parent)
        throw std::invalid_argument("inconsistent tree edges");
      if (!std::isfinite(tree[i].length) || tree[i].length < 0)
        throw std::invalid_argument("missing or negative branch length");
      seen[i] = true;
      nodes.push_back(i);
    }
  }
  if (nodes.size() != n) throw std::invalid_argument("unreachable tree node");
  return nodes;
}

inline void validate(Normal n) {
  if (!std::isfinite(n.mean) || !std::isfinite(n.variance) || n.variance < 0)
    throw std::invalid_argument("nonfinite trait or invalid variance");
}
inline double narrow(long double x) {
  if (!std::isfinite(x) || std::abs(x) > std::numeric_limits<double>::max())
    throw std::overflow_error("trait outside finite range");
  return double(x);
}

struct Step {
  long double a, b, w;
};
inline Step transition(Diffusion d, double time) {
  const long double t = time, k = d.attraction;
  if (!k) return {1, 0, d.rate * t};
  const auto moved = -std::expm1(-k * t);
  return {std::exp(-k * t), moved * d.optimum, d.rate * (-std::expm1(-2 * k * t)) / (2 * k)};
}

// On coordinates centred on their prior means the subtree likelihood is
// exp(c-(p*x-h)^2/2) or exp(c) delta(x-value) for an exact observation.
struct Likelihood {
  long double c = 0, h = 0, p = 0;
  std::optional<long double> point;
  long double log_at(long double x) const {
    const auto residual = p * x - h;
    return c - .5L * residual * residual;
  }
  void include(const Likelihood& other) {
    if (point && other.point) throw std::domain_error("singular exact observations on a deterministic branch");
    if (point)
      c += other.log_at(*point);
    else if (other.point) {
      c = other.c + log_at(*other.point);
      h = p = 0;
      point = other.point;
    } else {
      // Givens rotation of the two scalar residual rows avoids subtracting
      // two large log normalizers when measurements are nearly exact.
      const auto r = std::hypot(p, other.p);
      const auto cosine = r > 0 ? p / r : 1, sine = r > 0 ? other.p / r : 0;
      const auto orthogonal = cosine * other.h - sine * h;
      c += other.c - .5L * orthogonal * orthogonal;
      h = cosine * h + sine * other.h;
      p = r;
    }
  }
};

struct Update {
  Likelihood message;
  long double offset, gain, variance;
};

// Integrate x_child | x_parent and retain its conditional Gaussian.
inline Update integrate(const Likelihood& l, long double a, long double w) {
  if (l.point) {
    const long double v = *l.point;
    if (w == 0) {
      if (a != 1) throw std::domain_error("singular observation of a fixed root");
      return {l, 0, 1, 0};
    }
    const auto c = l.c - .5L * std::log(2 * std::numbers::pi_v<long double> * w);
    return {{c, v / std::sqrt(w), a / std::sqrt(w), {}}, v, 0, 0};
  }
  const auto s = std::hypot(1.L, std::sqrt(w) * l.p);
  const auto offset = w * (l.p / s) * (l.h / s);
  const auto gain = (a / s) / s;
  return {{l.c - std::log(s), l.h / s, a * (l.p / s), {}}, offset, gain, (w / s) / s};
}
} // namespace detail

class Posterior {
  struct Entry {
    Normal state;
    int parent;
    double length;
    double gain, variance;
  };
  std::vector<Entry> entries_;
  std::vector<int> order_;
  Diffusion model_;
  double log_likelihood_;

public:
  Posterior(const Tree& tree, std::span<const std::optional<Normal>> data, Diffusion model, Normal root)
      : entries_(tree.size()), order_(detail::order(tree)), model_(model) {
    using namespace detail;
    model.validate();
    validate(root);
    if (data.size() != tree.size()) throw std::invalid_argument("one observation slot per node required");
    std::vector<Step> branches(data.size());
    std::vector<long double> location(data.size()), conditional(data.size());
    std::vector<Likelihood> messages(data.size());
    std::vector<Update> updates(data.size());
    for (auto i : order_) {
      const int parent = tree[i].parent;
      entries_[i].parent = parent;
      entries_[i].length = parent < 0 ? 0 : tree[i].length;
      if (parent < 0) {
        location[i] = root.mean;
        branches[i] = {0, 0, root.variance};
      } else {
        const auto step = transition(model, tree[i].length);
        branches[i] = step;
        location[i] = step.a * location[parent] + step.b;
      }
      if (data[i]) {
        validate(*data[i]);
        const long double z = data[i]->mean - location[i], v = data[i]->variance;
        if (v == 0)
          messages[i].point = z;
        else
          messages[i] = {-.5L * std::log(2 * std::numbers::pi_v<long double> * v), z / std::sqrt(v), 1 / std::sqrt(v), {}};
      }
    }
    for (auto it = order_.rbegin(); it != order_.rend(); ++it) {
      const auto i = *it;
      updates[i] = integrate(messages[i], branches[i].a, branches[i].w);
      if (i != tree.root) messages[tree[i].parent].include(updates[i].message);
    }
    log_likelihood_ = narrow(updates[tree.root].message.log_at(0));
    for (auto i : order_) {
      auto& entry = entries_[i];
      const auto& u = updates[i];
      const auto parent = entry.parent;
      const long double parent_var = parent < 0 ? 0 : entries_[parent].state.variance;
      conditional[i] = u.offset + u.gain * (parent < 0 ? 0 : conditional[parent]);
      entry.gain = narrow(u.gain);
      entry.variance = narrow(u.variance);
      entry.state = {narrow(location[i] + conditional[i]), narrow(u.variance + u.gain * u.gain * parent_var)};
    }
  }
  double log_likelihood() const { return log_likelihood_; }
  Normal at(std::size_t i) const { return entries_.at(i).state; }
  double parent_covariance(std::size_t i) const {
    const auto& edge = entries_.at(i);
    if (edge.parent < 0) throw std::invalid_argument("root has no parent");
    return edge.gain * entries_[edge.parent].state.variance;
  }
  // One independent standard normal per vertex produces a joint conditional draw.
  std::vector<double> draw(std::span<const double> normals) const {
    if (normals.size() != entries_.size()) throw std::invalid_argument("normal vector size");
    std::vector<double> out(normals.size());
    for (auto i : order_) {
      const auto& e = entries_[i];
      if (!std::isfinite(normals[i])) throw std::invalid_argument("nonfinite draw");
      const auto p = e.parent;
      long double dx = p < 0 ? 0 : static_cast<long double>(out[p]) - entries_[p].state.mean;
      out[i] = detail::narrow(e.state.mean + e.gain * dx + std::sqrt(e.variance) * normals[i]);
    }
    return out;
  }
  // Marginal at time t after the parent, integrating both uncertain endpoints.
  Normal along(std::size_t i, double t) const {
    const auto& e = entries_.at(i);
    if (e.parent < 0 || !(t >= 0 && t <= e.length)) throw std::invalid_argument("outside branch");
    const auto& parent = entries_[e.parent].state;
    const auto& child = e.state;
    if (t == 0) return parent;
    if (t == e.length) return child;
    const auto left = detail::transition(model_, t), right = detail::transition(model_, e.length - t);
    const auto v = right.a * right.a * left.w + right.w;
    const auto u = left.a * right.w / v, w = right.a * left.w / v;
    const auto mean = (left.a * parent.mean + left.b) * right.w / v + w * (child.mean - right.b);
    const auto variance =
        left.w * right.w / v + u * u * parent.variance + w * w * child.variance + 2 * u * w * parent_covariance(i);
    return {detail::narrow(mean), detail::narrow(variance)};
  }
};

// Independent contrasts under Brownian motion, with branch times as
// variances for a unit rate. Missing tips are skipped in both passes.
using Trait = std::vector<std::optional<double>>;

struct Contrasts {
  std::vector<double> values;
  double root_mean;
  double root_variance_factor; // multiply by rate for the variance of the root estimate
  double sum_squares;
  double rate_ml, rate_reml;
};

inline Contrasts contrasts(const Tree& tree, std::span<const std::optional<double>> trait) {
  const auto order = detail::order(tree);
  if (trait.size() != tree.size()) throw std::invalid_argument("expected tip values indexed by node");
  struct Estimate {
    long double mean, variance;
  };
  std::vector<std::optional<Estimate>> summaries(tree.size());
  Contrasts out{};
  long double sum = 0;
  for (auto it = order.rbegin(); it != order.rend(); ++it) {
    const auto i = *it;
    auto& current = summaries[i];
    if (trait[i]) {
      if (!tree.is_leaf(i) || !std::isfinite(*trait[i])) throw std::invalid_argument("contrasts use finite tip values");
      current = Estimate{*trait[i], 0};
    }
    for (int j : tree[i].children)
      if (summaries[j]) {
        auto other = *summaries[j];
        other.variance += tree[j].length;
        if (!current) {
          current = other;
          continue;
        }
        const auto v = current->variance + other.variance;
        if (v <= 0) throw std::domain_error("zero contrast variance");
        const auto value = (current->mean - other.mean) / std::sqrt(v);
        sum += value * value;
        out.values.push_back(detail::narrow(value));
        const auto weight = current->variance / v;
        current->mean += weight * (other.mean - current->mean);
        current->variance = weight * other.variance;
      }
  }
  if (out.values.empty()) throw std::invalid_argument("at least two measured tips required");
  const auto estimate = *summaries[tree.root];
  out.root_mean = detail::narrow(estimate.mean);
  out.root_variance_factor = detail::narrow(estimate.variance);
  out.sum_squares = detail::narrow(sum);
  out.rate_ml = out.sum_squares / (out.values.size() + 1);
  out.rate_reml = out.sum_squares / out.values.size();
  return out;
}

struct Regression {
  double intercept, slope, residual_rate, slope_se;
  std::size_t observations;
};

// Generalized least squares with an intercept under Brownian residual
// covariance. Both contrast transforms must use exactly the same tips.
inline Regression brownian_regression(const Tree& tree, Trait x, Trait y) {
  if (x.size() != tree.size() || y.size() != tree.size()) throw std::invalid_argument("expected two node-indexed traits");
  for (std::size_t i = 0; i < x.size(); ++i)
    if (!x[i] || !y[i]) x[i] = y[i] = std::nullopt;
  const auto a = contrasts(tree, x), b = contrasts(tree, y);
  if (a.values.size() < 2 || !(a.sum_squares > 0))
    throw std::domain_error("need three paired tips and a varying predictor");
  long double xy = 0;
  for (std::size_t i = 0; i < a.values.size(); ++i)
    xy += static_cast<long double>(a.values[i]) * b.values[i];
  const auto slope = xy / a.sum_squares;
  long double residual = 0;
  for (std::size_t i = 0; i < a.values.size(); ++i) {
    const auto e = b.values[i] - slope * a.values[i];
    residual += e * e;
  }
  const auto rate = residual / (a.values.size() - 1);
  return {detail::narrow(b.root_mean - slope * a.root_mean), detail::narrow(slope), detail::narrow(rate),
          detail::narrow(std::sqrt(rate / a.sum_squares)), a.values.size() + 1};
}
} // namespace evolution::phylogeny::comparative
