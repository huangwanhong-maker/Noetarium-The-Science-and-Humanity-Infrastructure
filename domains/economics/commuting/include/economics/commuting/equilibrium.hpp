// A closed urban labour market with nested residence and job choices.
// The traded output price is the numeraire. See commuting/README.md.
#pragma once

#include "city.hpp"
#include <calx/solvers/systems.hpp>

namespace economics::commuting {

struct Options {
  double tolerance = 1.e-11;
  int maximum_iterations = 60;
  int stages = 1; // continuation steps
};

struct Welfare {
  double log_change = 0;                                 // group change in expected indirect log utility
  double wage = 0, commuting = 0, amenity = 0, rent = 0; // signed changes at final probabilities
  double job_penalty = 0, home_penalty = 0;              // relative entropies divided by the corresponding scales
  std::optional<double> fixed_pairs = 0;                 // change at original choices, absent after a closure
  double identity_error() const { return wage + commuting + amenity + rent - job_penalty - home_penalty - log_change; }
};

struct GroupOutcome {
  Table flow, job_share;              // post-shock workers, conditional workplace probability
  Vector home_share, access, utility; // post-shock home probability and log changes by residence
  Vector access_penalty;              // KL(job share || baseline) / job_scale at each home
  Welfare welfare;
};

struct Outcome {
  Vector wage_hat, rent_hat, housing_hat;
  Accounts accounts;
  std::vector<GroupOutcome> groups;
  std::size_t iterations = 0;
  double residual = 0; // maximum absolute log clearing error
};

// A tangent direction in the logs of the scenario multipliers. Closed pairs stay closed.
struct Direction {
  Vector productivity, stock;
  Table amenity;
  Tables commute;
};
inline Direction zero_direction(const City& b) {
  calibrate(b);
  const auto m = b.homes(), n = b.workplaces(), k = b.groups.size();
  return {Vector(n), Vector(m), Table(k, m), Tables(k, Table(m, n))};
}

struct Response {
  Vector wage, rent, housing, welfare; // log rates, welfare in log utility per unit change
  Tables flow;                         // workers per unit change
  Accounts accounts;                   // level rates
  double residual = 0;
};

namespace detail {
inline double route(double multiplier, double fraction, double scale) {
  if (multiplier > 0) return fraction * std::log(multiplier);
  // Reduce the benchmark probability weight linearly along a closure path.
  return fraction == 1 ? -std::numeric_limits<double>::infinity() : finite(std::log1p(-fraction) / scale);
}

inline Outcome evaluate(const City& b, const Scenario& s, const Accounts& base, const Vector& x, double fraction) {
  const auto m = b.homes(), n = b.workplaces();
  Outcome out;
  out.accounts = empty(b);
  Vector pay(n);
  for (std::size_t j = 0; j < n; ++j) {
    out.wage_hat.push_back(resolved(std::exp(x[j])));
    pay[j] = resolved(b.wage[j] * out.wage_hat.back());
  }
  for (std::size_t i = 0; i < m; ++i) {
    out.rent_hat.push_back(resolved(std::exp(x[n + i])));
    out.housing_hat.push_back(resolved(std::exp(fraction * std::log(s.stock_hat[i]) + b.supply[i] * x[n + i])));
  }
  for (std::size_t g = 0; g < b.groups.size(); ++g) {
    const auto& group = b.groups[g];
    GroupOutcome y{Table(m, n), Table(m, n), {}, Vector(m), Vector(m), Vector(m), {}};
    Vector mass(m), benefit(n);
    auto& w = y.welfare;
    const double total = base.population[g];
    for (std::size_t i = 0; i < m; ++i) {
      const auto row = group.workers.row(i);
      mass[i] = std::accumulate(row.begin(), row.end(), 0.);
      if (!mass[i]) continue;
      for (std::size_t j = 0; j < n; ++j) {
        if (!row[j]) continue;
        const double u = route(s.commute_hat[g](i, j), fraction, group.job_scale);
        benefit[j] = x[j] + u;
        if (!std::isfinite(u))
          w.fixed_pairs.reset();
        else if (w.fixed_pairs)
          *w.fixed_pairs += row[j] / total * benefit[j];
      }
      const auto jobs = choose(row, benefit, group.job_scale);
      y.access[i] = jobs.value;
      y.access_penalty[i] = jobs.penalty;
      const double local = fraction * std::log(s.amenity_hat(g, i)) - group.housing_share * x[n + i];
      y.utility[i] = finite(jobs.value + local);
      if (w.fixed_pairs) *w.fixed_pairs += mass[i] / total * local;
      for (std::size_t j = 0; j < n; ++j)
        y.job_share(i, j) = jobs.share[j];
    }
    auto home = choose(mass, y.utility, group.home_scale);
    w.log_change = home.value;
    w.home_penalty = home.penalty;
    y.home_share = std::move(home.share);
    for (std::size_t i = 0; i < m; ++i) {
      const double r = y.home_share[i];
      w.job_penalty += r * y.access_penalty[i];
      w.amenity += r * fraction * std::log(s.amenity_hat(g, i));
      w.rent -= r * group.housing_share * x[n + i];
      for (std::size_t j = 0; j < n; ++j) {
        if (!y.job_share(i, j)) continue;
        const double p = resolved(r * y.job_share(i, j));
        const double flow = y.flow(i, j) = resolved(total * p);
        add(out.accounts, b, pay, g, i, j, flow);
        w.wage += p * x[j];
        w.commuting += p * route(s.commute_hat[g](i, j), fraction, group.job_scale);
      }
    }
    finite(w.identity_error());
    out.groups.push_back(std::move(y));
  }
  check_totals(out.accounts);
  return out;
}

inline Vector balance(const City& b, const Scenario& s, const Accounts& base, const Vector& x, const Outcome& y,
                      double fraction) {
  const auto n = b.workplaces(), m = b.homes();
  Vector f(n + m);
  for (std::size_t j = 0; j < n; ++j)
    f[j] = finite(x[j] - fraction * std::log(s.productivity_hat[j]) +
                  b.inverse_demand[j] * std::log(y.accounts.labour[j] / base.labour[j]));
  for (std::size_t i = 0; i < m; ++i)
    f[n + i] = finite((1 + b.supply[i]) * x[n + i] + fraction * std::log(s.stock_hat[i]) -
                      std::log(y.accounts.rent_bill[i] / base.rent_bill[i]));
  return f;
}

// Forward differential at fixed benchmark counts and behavioural parameters.
// dx contains log wages and rents. d holds the exogenous log changes.
inline Response differential(const City& b, const Outcome& y, const Vector& dx, const Direction* d) {
  const auto m = b.homes(), n = b.workplaces();
  Response r;
  r.accounts = empty(b);
  r.wage.assign(dx.begin(), dx.begin() + n);
  r.rent.assign(dx.begin() + n, dx.end());
  for (std::size_t i = 0; i < m; ++i)
    r.housing.push_back(finite((d ? d->stock[i] : 0.) + b.supply[i] * r.rent[i]));
  for (std::size_t g = 0; g < b.groups.size(); ++g) {
    const auto& group = b.groups[g];
    const auto& post = y.groups[g];
    Vector dI(m), dH(m);
    double dU = 0;
    for (std::size_t i = 0; i < m; ++i) {
      for (std::size_t j = 0; j < n; ++j)
        dI[i] += post.job_share(i, j) * (dx[j] + (d ? d->commute[g](i, j) : 0.));
      dH[i] = dI[i] + (d ? d->amenity(g, i) : 0.) - group.housing_share * r.rent[i];
      dU += post.home_share[i] * dH[i];
    }
    r.welfare.push_back(finite(dU));
    auto& change = r.flow.emplace_back(m, n);
    for (std::size_t i = 0; i < m; ++i)
      for (std::size_t j = 0; j < n; ++j) {
        const double c = post.flow(i, j);
        if (!c) continue;
        const double v = change(i, j) = finite(
            c * (group.home_scale * (dH[i] - dU) + group.job_scale * (dx[j] + (d ? d->commute[g](i, j) : 0.) - dI[i])));
        r.accounts.population[g] += v;
        r.accounts.residents[i] += v;
        r.accounts.jobs[j] += v;
        r.accounts.labour[j] += group.efficiency * v;
        r.accounts.rent_bill[i] += group.efficiency * group.housing_share * b.wage[j] * y.wage_hat[j] * (v + c * dx[j]);
      }
  }
  for (const auto* v :
       {&r.accounts.residents, &r.accounts.jobs, &r.accounts.labour, &r.accounts.rent_bill, &r.accounts.population})
    for (double a : *v)
      finite(a);
  return r;
}

inline Vector linear_balance(const City& b, const Outcome& y, const Response& v, const Direction* d) {
  const auto m = b.homes(), n = b.workplaces();
  Vector f(n + m);
  for (std::size_t j = 0; j < n; ++j)
    f[j] = finite(v.wage[j] - (d ? d->productivity[j] : 0.) +
                  b.inverse_demand[j] * v.accounts.labour[j] / y.accounts.labour[j]);
  for (std::size_t i = 0; i < m; ++i)
    f[n + i] = finite(v.rent[i] + v.housing[i] - v.accounts.rent_bill[i] / y.accounts.rent_bill[i]);
  return f;
}
inline Table jacobian(const City& b, const Outcome& y) {
  const auto dim = b.homes() + b.workplaces();
  auto J = constant(dim, dim, 0);
  Vector e(dim);
  for (std::size_t a = 0; a < dim; ++a) {
    e[a] = 1;
    const auto column = linear_balance(b, y, differential(b, y, e, nullptr), nullptr);
    e[a] = 0;
    for (std::size_t i = 0; i < dim; ++i)
      J(i, a) = column[i];
  }
  return J;
}
inline calx::linalg::Qr identified(const Table& J) {
  auto q = calx::linalg::qr(J);
  if (q.rank != J.cols) throw std::runtime_error("commuting: rank-deficient equilibrium derivative");
  return q;
}
inline void check_direction(const City& b, const Scenario& s, const Direction& d) {
  const auto m = b.homes(), n = b.workplaces(), k = b.groups.size();
  require(d.productivity.size() == n && d.stock.size() == m && shape(d.amenity, k, m) && d.commute.size() == k,
          "commuting: direction dimensions disagree");
  for (const auto* v : {&d.productivity, &d.stock, &d.amenity.a})
    for (double a : *v)
      require(std::isfinite(a), "commuting: nonfinite log change");
  for (std::size_t g = 0; g < k; ++g) {
    require(shape(d.commute[g], m, n), "commuting: direction table dimensions disagree");
    for (std::size_t p = 0; p < m * n; ++p) {
      const double v = d.commute[g].a[p];
      require(std::isfinite(v) && (!v || (s.commute_hat[g].a[p] && b.groups[g].workers.a[p])),
              "commuting: route changes require a supported open pair");
    }
  }
}
} // namespace detail

// The benchmark and multipliers are owned by this solution. Response and
// incidence calculations always use the same inputs as the equilibrium.
class Equilibrium {
  City city_;
  Scenario shock_;
  Accounts base_;
  Outcome result_;
  Table J_;

public:
  Equilibrium(City b, Scenario shock, Options options = {})
      : city_(std::move(b)), shock_(std::move(shock)), base_(calibrate(city_)) {
    using namespace detail;
    check_shock(city_, shock_);
    require(positive(options.tolerance) && options.tolerance < 1 && options.maximum_iterations > 0 && options.stages > 0,
            "commuting: invalid solver controls");
    Vector x(city_.homes() + city_.workplaces());
    calx::solvers::SystemOptions opt;
    opt.residual = options.tolerance;
    opt.maximum_iterations = options.maximum_iterations;
    std::size_t iterations = 0;
    for (int stage = 0; stage < options.stages; ++stage) {
      const double h = (stage + 1.) / options.stages;
      const auto solve = calx::solvers::newton_system(
          [&](const Vector& v) { return balance(city_, shock_, base_, v, evaluate(city_, shock_, base_, v, h), h); },
          [&](const Vector& v) { return jacobian(city_, evaluate(city_, shock_, base_, v, h)); }, x, opt);
      if (!solve.converged || !(solve.norm <= opt.residual))
        throw std::runtime_error("commuting: market clearing failed, inspect shocks or increase continuation steps");
      iterations += solve.iterations;
      x = solve.x;
    }
    result_ = evaluate(city_, shock_, base_, x, 1.);
    result_.iterations = iterations;
    for (double error : balance(city_, shock_, base_, x, result_, 1.))
      result_.residual = std::max(result_.residual, std::abs(error));
    J_ = jacobian(city_, result_);
    identified(J_);
  }
  const City& city() const { return city_; }
  const Scenario& scenario() const { return shock_; }
  const Accounts& baseline() const { return base_; }
  const Outcome& outcome() const { return result_; }
  const Table& market_jacobian() const { return J_; }

  Response response(const Direction& direction) const {
    using namespace detail;
    check_direction(city_, shock_, direction);
    const auto d = &direction;
    auto rhs = linear_balance(city_, result_, differential(city_, result_, Vector(J_.rows), d), d);
    for (auto& x : rhs)
      x = -x;
    const auto dx = calx::linalg::least_squares(identified(J_), rhs);
    auto result = differential(city_, result_, dx, d);
    for (double e : linear_balance(city_, result_, result, d))
      result.residual = std::max(result.residual, std::abs(e));
    return result;
  }
};
} // namespace economics::commuting
