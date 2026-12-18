// Forward likelihood for a finite distribution of positive true parallaxes.
// Conditional on distance and kinematic component, the observation is Gaussian
// with an exactly linear mean. The observed information subtracts missing information.
#pragma once

#include <astronomy/moving_groups/catalogue.hpp>

namespace astronomy::moving_groups {

using Symmetric = std::array<Parameters, dimension>;

struct Posterior {
  double parallax, parallax_sd; // mas, conditional on the group parameters
  double distance, distance_sd; // pc
  double broad_probability, radial_outlier_probability;
  double radial, radial_sd;                                         // true stellar radial velocity, km/s
  double parallax_distance, parallax_radial, distance_radial;       // conditional cross covariances
  Parameters parallax_gradient, distance_gradient, radial_gradient; // derivatives of posterior means
};

struct Evaluation {
  double log_likelihood = 0; // normalized catalogue likelihood
  double objective = 0;      // log likelihood minus shared Gaussian penalties
  Parameters score{};
  Symmetric information{}; // negative observed Hessian including the penalties
  Symmetric complete{};    // expected conditional information
  std::vector<Posterior> stars;
};

namespace detail {
struct Component {
  double q, distance, k, dispersion2, pm_variance, log_prior;
  bool broad;
  double extra_variance = 0;
};

struct State {
  double log_weight;
  double p, e, n, r;        // whitened residuals
  double ie, ratio, in, ir; // lower triangular and radial whitening
};
struct Observation {
  Star star;
  Geometry g;
  AstrometricError error;
};

inline Observation prepare(const Star& s, const Vector& centre) {
  if (!std::isfinite(s.parallax) || !std::isfinite(s.pmra) || !std::isfinite(s.pmdec) || !std::isfinite(s.known_offset) ||
      (s.radial && (!positive(s.radial->error) || !std::isfinite(s.radial->velocity))))
    throw std::invalid_argument("moving groups: non-finite catalogue row or invalid radial error");
  return {s, geometry(s.direction, centre), conditional(s.error)};
}

inline void states(const Observation& o, const Parameters& p, std::span<const Component> nodes, std::span<State> out) {
  const auto& s = o.star;
  const auto& g = o.g;
  const auto& error = o.error;
  const double ue = dot(g.east, p), un = dot(g.north, p), ur = dot(g.radial, p);
  const Vector spin{p[spin_x], p[spin_y], p[spin_z]};
  const double base = s.parallax - s.known_offset - p[parallax_offset];
  const double east = s.pmra - dot(g.spin_east, spin), north = s.pmdec - dot(g.spin_north, spin);
  const double constant = (s.radial ? 2. : 1.5) * std::log(2 * std::numbers::pi) + std::log(s.error.parallax);
  for (std::size_t j = 0; j < nodes.size(); ++j) {
    const auto& c = nodes[j];
    const double dp = base - c.q;
    const double de = east - c.k * ue - error.east_on_parallax * dp;
    const double dn = north - c.k * un - error.north_on_parallax * dp;
    const double v = error.east_variance + c.pm_variance, ratio = error.covariance / v;
    const double u = error.north_variance + c.pm_variance - ratio * error.covariance;
    if (!positive(v) || !positive(u)) throw std::range_error("moving groups: singular proper-motion covariance");
    const double ie = 1 / std::sqrt(v), in = 1 / std::sqrt(u);
    const double z = dp / s.error.parallax, e = de * ie, n = (dn - ratio * de) * in;
    double r = 0, ir = 1;
    if (s.radial) {
      ir = 1 / std::sqrt(c.dispersion2 + c.extra_variance + s.radial->error * s.radial->error);
      r = (s.radial->velocity - ur - p[expansion] * c.distance - p[radial_offset]) * ir;
    }
    const double log_density =
        c.log_prior - constant + std::log(ie) + std::log(in) + std::log(ir) - .5 * (z * z + e * e + n * n + r * r);
    out[j] = {finite(log_density), z, e, n, r, ie, ratio, in, ir};
  }
}

// Lower-triangular whitening is equivalent to the full parallax/proper-motion covariance.
struct Derivatives {
  Parameters score{}, ap{}, ae{}, an{}, ar{}, radial{};
  double true_velocity = 0, conditional_variance = 0;
};
inline Derivatives derivatives(const Observation& o, const Parameters& p, const Component& c, const State& t,
                               std::span<const std::size_t> active) {
  const auto& g = o.g;
  Derivatives d;
  d.ap[parallax_offset] = 1 / o.star.error.parallax;
  d.radial = g.radial;
  d.radial[expansion] += c.distance;
  d.true_velocity = dot(d.radial, p);
  d.conditional_variance = c.dispersion2;
  double gain = 0;
  if (o.star.radial) {
    gain = c.dispersion2 * t.ir * t.ir;
    d.true_velocity += gain * (o.star.radial->velocity - p[radial_offset] - d.true_velocity);
    d.conditional_variance = gain * (o.star.radial->error * o.star.radial->error + c.extra_variance);
  }
  for (auto i : active) {
    double a = c.k * g.east[i], b = c.k * g.north[i];
    if (i >= spin_x && i <= spin_z) {
      a = g.spin_east[i - spin_x];
      b = g.spin_north[i - spin_x];
    }
    if (i == parallax_offset) {
      a = -o.error.east_on_parallax;
      b = -o.error.north_on_parallax;
    }
    d.ae[i] = a * t.ie;
    d.an[i] = (b - t.ratio * a) * t.in;
    if (o.star.radial) d.ar[i] = (d.radial[i] + (i == radial_offset)) * t.ir;
    d.score[i] = d.ap[i] * t.p + d.ae[i] * t.e + d.an[i] * t.n + d.ar[i] * t.r;
    d.radial[i] = (1 - gain) * d.radial[i] - gain * (i == radial_offset);
  }
  return d;
}

struct Average {
  long double x = 0, xx = 0;
  void add(double w, double delta, double variance = 0) {
    x += static_cast<long double>(w) * delta;
    xx += static_cast<long double>(w) * (delta * delta + variance);
  }
  double sd() const { return std::sqrt(std::max(0., finite(xx - x * x))); }
};

// Center both physical quantities and conditional scores at the most probable
// component to avoid subtracting large second moments for precise measurements.
inline Posterior accumulate(Evaluation& evaluation, const Observation& o, const Parameters& p,
                            std::span<const Component> nodes, std::span<const State> state,
                            std::span<const std::size_t> active, std::size_t anchor, double sum) {
  const auto reference = derivatives(o, p, nodes[anchor], state[anchor], active);
  Parameters change{}, gradient{}, q_gradient{}, d_gradient{};
  long double qd = 0, qr = 0, dr = 0;
  Average parallax, distance, radial;
  double wide = 0, extra = 0;
  for (std::size_t j = 0; j < nodes.size(); ++j) {
    const double w = std::exp(state[j].log_weight - state[anchor].log_weight) / sum;
    if (w == 0) continue;
    const auto& c = nodes[j];
    const auto d = derivatives(o, p, c, state[j], active);
    const double dv = d.true_velocity - reference.true_velocity;
    const double dq = c.q - nodes[anchor].q, dd = c.distance - nodes[anchor].distance;
    parallax.add(w, dq);
    distance.add(w, dd);
    qd += static_cast<long double>(w) * dq * dd;
    qr += static_cast<long double>(w) * dq * dv;
    dr += static_cast<long double>(w) * dd * dv;
    radial.add(w, dv, d.conditional_variance);
    if (c.broad) wide += w;
    if (c.extra_variance > 0) extra += w;
    for (auto a : active) {
      const double dg = d.score[a] - reference.score[a];
      change[a] += w * dg;
      q_gradient[a] += w * dq * dg;
      d_gradient[a] += w * dd * dg;
      gradient[a] += w * (d.radial[a] + dv * dg);
      for (auto b : active) {
        if (b > a) break;
        const double gram = d.ap[a] * d.ap[b] + d.ae[a] * d.ae[b] + d.an[a] * d.an[b] + d.ar[a] * d.ar[b];
        evaluation.complete[a][b] += w * gram;
        evaluation.information[a][b] += w * (gram - dg * (d.score[b] - reference.score[b]));
      }
    }
  }
  for (auto a : active) {
    evaluation.score[a] += reference.score[a] + change[a];
    q_gradient[a] = finite(q_gradient[a] - parallax.x * change[a]);
    d_gradient[a] = finite(d_gradient[a] - distance.x * change[a]);
    gradient[a] = finite(gradient[a] - radial.x * change[a]);
    for (auto b : active) {
      if (b > a) break;
      evaluation.information[a][b] += change[a] * change[b];
    }
  }
  return {finite(nodes[anchor].q + parallax.x),
          parallax.sd(),
          finite(nodes[anchor].distance + distance.x),
          distance.sd(),
          wide,
          extra,
          finite(reference.true_velocity + radial.x),
          radial.sd(),
          finite(qd - parallax.x * distance.x),
          finite(qr - parallax.x * radial.x),
          finite(dr - distance.x * radial.x),
          q_gradient,
          d_gradient,
          gradient};
}
} // namespace detail

class Likelihood {
  Model model_;
  std::vector<detail::Observation> stars_;
  std::vector<detail::Component> support_, spectroscopic_;
  std::vector<std::size_t> active_;
  Parameters penalty_{};

  Evaluation compute(const Parameters& p, bool derivatives) const {
    detail::validate(p, model_.centre_pc);
    for (std::size_t j = 0; j < dimension; ++j)
      if (p[j] != 0 && !std::binary_search(active_.begin(), active_.end(), j))
        throw std::invalid_argument("moving groups: inactive parameters must be zero");
    Evaluation out;
    if (derivatives) out.stars.reserve(stars_.size());
    std::vector<detail::State> storage(std::max(support_.size(), spectroscopic_.size()));
    long double log_likelihood = 0;
    for (const auto& row : stars_) {
      const auto& support = row.star.radial && !spectroscopic_.empty() ? spectroscopic_ : support_;
      std::span<detail::State> terms(storage.data(), support.size());
      detail::states(row, p, support, terms);
      std::size_t anchor = 0;
      for (std::size_t j = 1; j < terms.size(); ++j)
        if (terms[j].log_weight > terms[anchor].log_weight) anchor = j;
      double sum = 0;
      for (const auto& t : terms)
        sum += std::exp(t.log_weight - terms[anchor].log_weight);
      log_likelihood += terms[anchor].log_weight + std::log(sum);
      if (derivatives) out.stars.push_back(detail::accumulate(out, row, p, support, terms, active_, anchor, sum));
    }
    out.log_likelihood = detail::finite(log_likelihood);
    long double objective = log_likelihood;
    for (auto i : active_) {
      objective -= .5L * p[i] * p[i] * penalty_[i];
      out.score[i] = detail::finite(out.score[i] - p[i] * penalty_[i]);
      out.information[i][i] += penalty_[i];
      out.complete[i][i] += penalty_[i];
      for (auto j : active_) {
        if (j > i) break;
        out.information[j][i] = detail::finite(out.information[i][j]);
        out.complete[j][i] = detail::finite(out.complete[i][j]);
      }
    }
    out.objective = detail::finite(objective);
    return out;
  }

public:
  Likelihood(std::span<const Star> catalogue, const Model& model) : model_(model) {
    if (catalogue.empty() || model.grid.empty() || !detail::nonnegative(model.dispersion) ||
        !(model.broad_probability >= 0 && model.broad_probability < 1) || !detail::nonnegative(model.broad_dispersion) ||
        !(model.radial_outlier_probability >= 0 && model.radial_outlier_probability < 1) ||
        !detail::positive(model.radial_outlier_sd) ||
        (model.broad_probability > 0 && !(model.broad_dispersion > model.dispersion)))
      throw std::invalid_argument("moving groups: invalid catalogue or velocity mixture");
    detail::validate({}, model.centre_pc);
    active_ = {vx, vy, vz};
    if (model.fit_expansion) active_.push_back(expansion);
    const auto nuisance = [&](std::size_t j, double sd) {
      if (!detail::nonnegative(sd)) throw std::invalid_argument("moving groups: invalid calibration uncertainty");
      if (sd == 0) return;
      penalty_[j] = detail::finite(1 / sd / sd);
      if (!detail::positive(penalty_[j])) throw std::range_error("moving groups: calibration precision out of range");
      active_.push_back(j);
    };
    nuisance(parallax_offset, model.parallax_offset_sd);
    for (std::size_t j = spin_x; j <= spin_z; ++j)
      nuisance(j, model.spin_sd);
    nuisance(radial_offset, model.radial_offset_sd);
    long double total = 0;
    for (auto node : model.grid) {
      if (!detail::positive(node.parallax) || !detail::positive(node.weight))
        throw std::invalid_argument("moving groups: positive parallax and prior weight required");
      total += node.weight;
    }
    const auto component = [&](const Node& node, double mass, double dispersion, bool broad) {
      if (mass == 0) return;
      const double k = node.parallax / au_per_year_kms;
      const double s2 = detail::finite(dispersion * dispersion);
      const auto log_weight = detail::finite(std::log(node.weight) - std::log(total) + std::log(mass));
      support_.push_back(
          {node.parallax, detail::finite(1000 / node.parallax), k, s2, detail::finite(k * k * s2), log_weight, broad});
    };
    for (auto node : model.grid) {
      component(node, 1 - model.broad_probability, model.dispersion, false);
      component(node, model.broad_probability, model.broad_dispersion, true);
    }
    if (model.radial_outlier_probability > 0) {
      for (auto item : support_) {
        auto plain = item;
        plain.log_prior += std::log1p(-model.radial_outlier_probability);
        spectroscopic_.push_back(plain);
        item.log_prior += std::log(model.radial_outlier_probability);
        item.extra_variance = detail::finite(model.radial_outlier_sd * model.radial_outlier_sd);
        spectroscopic_.push_back(item);
      }
    }
    stars_.reserve(catalogue.size());
    for (const auto& star : catalogue)
      stars_.push_back(detail::prepare(star, model.centre_pc));
  }
  const Model& model() const noexcept { return model_; }
  std::span<const std::size_t> active() const noexcept { return active_; }
  std::size_t size() const noexcept { return stars_.size(); }
  const Star& star(std::size_t i) const { return stars_.at(i).star; }
  Evaluation evaluate(const Parameters& p) const { return compute(p, true); }
  double objective(const Parameters& p) const { return compute(p, false).objective; }
};
} // namespace astronomy::moving_groups
