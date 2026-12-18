// Local incidence in a commuting equilibrium. A transposed market solve
// maps a chosen outcome to all route, count and parameter sensitivities.
#pragma once

#include "equilibrium.hpp"
#include "modes.hpp"

namespace economics::commuting {

// Fixed weights on log changes. Residents and jobs are head counts.
struct Target {
  Vector wage, rent, residents, jobs, welfare;
  explicit Target(const City& b)
      : wage(b.workplaces()), rent(b.homes()), residents(b.homes()), jobs(b.workplaces()), welfare(b.groups.size()) {}
};

struct Gradient {
  Direction shock;         // derivatives in log multipliers
  Tables counts;           // derivative in each log benchmark pair count, holding support fixed
  Vector wage, efficiency; // log benchmark wage per unit of labour, log efficiency
  Vector inverse_demand, supply, housing_share, job_scale, home_scale; // level derivatives
  double residual = 0;
};

namespace detail {
inline void check_target(const City& b, const Target& t) {
  require(t.wage.size() == b.workplaces() && t.rent.size() == b.homes() && t.residents.size() == b.homes() &&
              t.jobs.size() == b.workplaces() && t.welfare.size() == b.groups.size(),
          "commuting: incompatible target");
  for (const auto* v : {&t.wage, &t.rent, &t.residents, &t.jobs, &t.welfare})
    for (double x : *v)
      require(std::isfinite(x), "commuting: target weights must be finite");
}

// Effect on a log sum of changing a log benchmark weight, including the
// probability normalization. In the fixed-residence limit this is the
// derivative of a weighted mean.
inline double composition(double before, double after, double scale, double delta) {
  if (!scale) return before * delta;
  if (std::abs(scale * delta) < .1) return before * (std::expm1(scale * delta) / scale);
  return (after - before) / scale;
}

struct Pullback {
  Gradient input;
  Vector prices; // log wages and log rents
};

// Differentiate target + z'F, where F contains all market residuals.
// Count changes recalibrate both baseline markets and all choice shares.
inline Pullback pullback(const Equilibrium& e, const Target& t, const Vector& z) {
  const auto& b = e.city();
  const auto& base = e.baseline();
  const auto& o = e.outcome();
  const auto& post = o.accounts;
  const auto& s = e.scenario();
  const auto m = b.homes(), n = b.workplaces(), k = b.groups.size();
  Pullback p{{zero_direction(b), Tables(k, Table(m, n)), Vector(n), Vector(k), Vector(n), Vector(m), Vector(k), Vector(k),
              Vector(k)},
             Vector(n + m)};
  auto& a = p.input;
  auto& d = a.shock;
  for (std::size_t j = 0; j < n; ++j) {
    p.prices[j] = t.wage[j] + z[j];
    d.productivity[j] = -z[j];
    a.inverse_demand[j] = z[j] * std::log(post.labour[j] / base.labour[j]);
  }
  for (std::size_t i = 0; i < m; ++i) {
    p.prices[n + i] = t.rent[i] + (1 + b.supply[i]) * z[n + i];
    d.stock[i] = z[n + i];
    a.supply[i] = z[n + i] * std::log(o.rent_hat[i]);
  }
  for (std::size_t g = 0; g < k; ++g) {
    const auto& group = b.groups[g];
    const auto& y = o.groups[g];
    const double alpha = group.housing_share, theta = group.job_scale, eta = group.home_scale;
    Table pair(m, n);
    Vector home(m), people(m);
    double total = 0;
    for (std::size_t i = 0; i < m; ++i)
      for (std::size_t j = 0; j < n; ++j) {
        const double c0 = group.workers(i, j), c = y.flow(i, j);
        if (!c0) continue;
        people[i] += c0;
        const double l = z[j] * b.inverse_demand[j] * group.efficiency;
        const double h = z[n + i] * alpha * group.efficiency * b.wage[j];
        const double bill = -h * o.wage_hat[j] * c / post.rent_bill[i], bill0 = h * c0 / base.rent_bill[i];
        const double labour = l * c / post.labour[j], labour0 = -l * c0 / base.labour[j];
        pair(i, j) = labour + bill + c * (t.residents[i] / post.residents[i] + t.jobs[j] / post.jobs[j]);
        a.counts[g](i, j) = labour0 + bill0 - c0 * (t.residents[i] / base.residents[i] + t.jobs[j] / base.jobs[j]);
        a.wage[j] += bill + bill0;
        a.efficiency[g] += bill + bill0 + labour + labour0;
        a.housing_share[g] += (bill + bill0) / alpha;
        p.prices[j] += bill;
        home[i] += pair(i, j);
      }
    for (double x : home)
      total += x;
    const double u = t.welfare[g];
    if (eta) a.home_scale[g] = u * y.welfare.home_penalty / eta;
    for (std::size_t i = 0; i < m; ++i) {
      if (!people[i]) continue;
      const double r = y.home_share[i], r0 = people[i] / base.population[g];
      const double hr = home[i] - r * total;
      const double H = eta * hr + u * r; // coefficient of the local inclusive value
      const double value = y.utility[i] - y.welfare.log_change;
      const double weight = r0 * total + hr + u * composition(r0, r, eta, value);
      a.home_scale[g] += hr * value;
      if (!eta) a.home_scale[g] += .5 * u * r * value * value;
      a.job_scale[g] += H * y.access_penalty[i] / theta;
      d.amenity(g, i) = H;
      p.prices[n + i] -= alpha * H;
      a.housing_share[g] -= std::log(o.rent_hat[i]) * H;
      for (std::size_t j = 0; j < n; ++j) {
        const double c0 = group.workers(i, j);
        if (!c0) continue;
        const double q = y.job_share(i, j), q0 = c0 / people[i];
        const double centered = pair(i, j) - q * home[i];
        const double v = q ? std::log(o.wage_hat[j]) + std::log(s.commute_hat[g](i, j)) - y.access[i]
                           : -std::numeric_limits<double>::infinity();
        if (q) a.job_scale[g] += centered * v;
        const double effect = theta * centered + q * H;
        d.commute[g](i, j) = effect;
        p.prices[j] += effect;
        a.counts[g](i, j) += centered + H * composition(q0, q, theta, v) + q0 * weight;
      }
    }
  }
  for (const auto* v : {&p.prices, &a.wage, &a.efficiency, &a.inverse_demand, &a.supply, &a.housing_share, &a.job_scale,
                        &a.home_scale, &d.productivity, &d.stock, &d.amenity.a})
    for (double x : *v)
      finite(x);
  for (const auto* tables : {&a.counts, &d.commute})
    for (const auto& table : *tables)
      for (double x : table.a)
        finite(x);
  return p;
}
} // namespace detail

inline double value(const Equilibrium& e, const Target& t) {
  detail::check_target(e.city(), t);
  const auto& y = e.outcome();
  const auto& a = e.baseline();
  double v = 0;
  for (std::size_t j = 0; j < t.wage.size(); ++j)
    v += t.wage[j] * std::log(y.wage_hat[j]) + t.jobs[j] * std::log(y.accounts.jobs[j] / a.jobs[j]);
  for (std::size_t i = 0; i < t.rent.size(); ++i)
    v += t.rent[i] * std::log(y.rent_hat[i]) + t.residents[i] * std::log(y.accounts.residents[i] / a.residents[i]);
  for (std::size_t g = 0; g < t.welfare.size(); ++g)
    v += t.welfare[g] * y.groups[g].welfare.log_change;
  return detail::finite(v);
}

inline Gradient gradient(const Equilibrium& e, const Target& t) {
  detail::check_target(e.city(), t);
  const auto& J = e.market_jacobian();
  auto rhs = detail::pullback(e, t, Vector(J.rows)).prices;
  for (auto& a : rhs)
    a = -a;
  const auto z = calx::linalg::least_squares(detail::identified(J.transpose()), rhs);
  auto p = detail::pullback(e, t, z);
  for (double v : p.prices)
    p.input.residual = std::max(p.input.residual, std::abs(v));
  return std::move(p.input);
}

struct ModeGradient {
  Tables counts, utility; // derivatives in log modal counts and log utility multipliers
  double mode_scale = 0;  // level derivative
};

// A mode count changes the aggregate worker count AND the conditional
// mix of modes. Rebuild both and check they match the solved market.
inline ModeGradient mode_gradient(const Equilibrium& e, const Target& t, std::size_t group, std::span<const Mode> modes,
                                  double mode_scale) {
  const auto& b = e.city();
  detail::require(group < b.groups.size(), "commuting: invalid mode group");
  const auto& g = b.groups[group];
  const auto a = mode_choice(modes, mode_scale, g.job_scale);
  const auto m = b.homes(), n = b.workplaces();
  detail::require(detail::shape(a.workers, m, n), "commuting: mode dimensions differ from city");
  const auto impact = gradient(e, t);
  ModeGradient out{Tables(modes.size(), Table(m, n)), Tables(modes.size(), Table(m, n))};
  const auto same = [](double x, double y) { return std::abs(x - y) <= 1.e-12 * std::max(x, y); };
  for (std::size_t p = 0; p < m * n; ++p) {
    detail::require(same(a.workers.a[p], g.workers.a[p]), "commuting: mode counts differ from benchmark");
    const double total = a.workers.a[p];
    if (!total) continue;
    const double u = a.commute_hat.a[p];
    detail::require(same(u, e.scenario().commute_hat[group].a[p]), "commuting: mode utilities differ from scenario");
    const double effect = impact.shock.commute[group].a[p];
    out.mode_scale += effect * a.penalty.a[p] / mode_scale;
    for (std::size_t k = 0; k < modes.size(); ++k) {
      const double share = modes[k].workers.a[p] / total, post = a.share[k].a[p];
      if (!share) continue;
      const double v = post ? std::log(modes[k].utility_hat.a[p]) - std::log(u) : -std::numeric_limits<double>::infinity();
      const double indirect = u ? effect * detail::composition(share, post, mode_scale, v) : 0.;
      out.counts[k].a[p] = detail::finite(share * impact.counts[group].a[p] + indirect);
      out.utility[k].a[p] = post * effect;
    }
  }
  detail::finite(out.mode_scale);
  return out;
}

struct CountUncertainty {
  Tables effects;                                   // signed change per one standard error in a benchmark cell
  double minimum = 0, independent = 0, maximum = 0; // first-order standard deviations
};

// Marginal standard errors in workers. The unknown correlations may
// range over the entire positive semidefinite correlation cone.
inline CountUncertainty count_uncertainty(const Equilibrium& e, const Target& t, const Tables& standard_errors) {
  const auto& b = e.city();
  detail::require(standard_errors.size() == b.groups.size(), "commuting: one error table per group required");
  CountUncertainty out{gradient(e, t).counts};
  double largest = 0;
  long double total = 0;
  for (std::size_t g = 0; g < b.groups.size(); ++g) {
    const auto& se = standard_errors[g];
    detail::require(detail::shape(se, b.homes(), b.workplaces()), "commuting: incompatible error dimensions");
    for (std::size_t r = 0; r < se.a.size(); ++r) {
      const double c = b.groups[g].workers.a[r], s = se.a[r];
      detail::require(detail::nonnegative(s) && (c || !s),
                      "commuting: invalid uncertainty or changing structural support");
      auto& term = out.effects[g].a[r];
      term = c ? detail::finite(term * (s / c)) : 0;
      largest = std::max(largest, std::abs(term));
      total += std::abs(term);
      out.independent = std::hypot(out.independent, term);
    }
  }
  out.maximum = detail::finite(double(total));
  out.minimum = std::max(0., double(2.L * largest - total));
  return out;
}
} // namespace economics::commuting
