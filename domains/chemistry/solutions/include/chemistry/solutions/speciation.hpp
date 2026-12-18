// Closed aqueous ion association and pure mineral equilibria. Amounts in
// mol/kg solvent, activities dimensionless. See solutions/speciation.md.
#pragma once
#include <chemistry/solutions/aqueous.hpp>
#include <calx/linalg/dense.hpp>
#include <physis/units/constants.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <numeric>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace chemistry::solutions::speciation {
using Vector = std::vector<double>;

struct Component {
  std::string name;
  int charge;
  double dissolved; // initial analytical total in all aqueous forms
};
struct Complex {
  std::string name;
  std::vector<int> formula; // nonnegative component multiplicities
  int protons, charge;      // signed H+ on the left of the formation reaction
  double log_beta;          // log10(a_complex / product of reactant activities)
  friend bool operator==(const Complex&, const Complex&) = default;
};
struct Mineral {
  std::string name;
  std::vector<int> formula;
  int protons;
  double log_k; // log10 dissolution constant, with H+ on the product side
  double initial = 0;
  bool equilibrate = true; // false reports saturation without phase transfer
};
struct Problem {
  std::vector<Component> components;
  std::vector<Complex> complexes{};
  std::vector<Mineral> minerals{};
  double pkw = 14;
};
struct Settings {
  Model activity = Model::ideal;
  double tolerance = 1.e-10;        // scaled balances, natural-log saturation and strength
  std::size_t max_iterations = 160; // per fixed-activity-coefficient solve
  std::size_t max_strength_iterations = 100;
};
struct Species {
  std::string name;
  int charge;
  double molality, log_activity; // log10, -infinity for an absent component
};
struct Phase {
  std::string name;
  double amount, change, saturation_index; // SI = log10(IAP/K)
  double precipitation_gibbs_j_mol(double temperature_k) const {
    if (!(temperature_k > 0 && std::isfinite(temperature_k)))
      throw std::invalid_argument("speciation: invalid temperature");
    constexpr auto gas = physis::units::si::boltzmann * physis::units::si::avogadro;
    return -gas * temperature_k * std::numbers::ln10 * saturation_index;
  }
};
struct Equilibrium {
  double ph = 0, strength = 0, charge_residual = 0;
  std::vector<Species> aqueous; // free components, complexes, H+, OH-
  std::vector<Phase> minerals;
  Vector inventory, dissolved, residual; // residual = dissolved + solid - inventory
  std::size_t iterations = 0, strength_iterations = 0;
  const Species& at(const std::string& name) const {
    for (const auto& s : aqueous)
      if (s.name == name) return s;
    throw std::out_of_range("speciation: unknown aqueous species");
  }
};
struct Response {
  // Directional derivatives along a change of the dissolved input totals.
  double ph = 0, strength = 0;
  Vector aqueous, minerals;
};

namespace detail {
using calx::linalg::Matrix;
constexpr double ln10 = std::numbers::ln10;
constexpr double inf = std::numeric_limits<double>::infinity();

inline void require(bool ok, const std::string& msg) {
  if (!ok) throw std::invalid_argument("speciation: " + msg);
}
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::runtime_error("speciation: numerical range or rank loss");
  return x;
}
inline double dot(const Vector& a, const Vector& b) {
  long double v = 0;
  for (std::size_t i = 0; i < a.size(); ++i)
    v += static_cast<long double>(a[i]) * b[i];
  return static_cast<double>(v);
}

// x_i = ln(a_i) - z_i ln(a_H), x_H = ln(a_H).
// In these coordinates a species has row (formula, charge) and the
// charge balance is the last gradient component, with zero target.
// Neutral minerals have a zero final entry even in proton reactions.
struct Row {
  std::string name;
  Vector v;
  double constant; // ln beta for species, ln K for minerals
  bool possible = true;
};
struct System {
  std::size_t n; // components plus charge
  Vector total;
  std::vector<Row> solutes, solids;
  System(const Problem& p, const Settings& opt) : n(p.components.size() + 1), total(n) {
    require(opt.activity == Model::ideal || opt.activity == Model::davies, "unknown activity model");
    require(opt.tolerance > 0 && opt.tolerance < 1 && opt.max_iterations && opt.max_strength_iterations,
            "invalid controls");
    require(p.pkw > 0 && p.pkw < 40, "invalid pKw");
    std::set<std::string> names{"H+", "OH-"};
    const auto check_name = [&](const std::string& name) {
      require(!name.empty() && names.insert(name).second, "empty, reserved or duplicate species name");
    };
    for (std::size_t i = 0; i < n - 1; ++i) {
      const auto& c = p.components[i];
      check_name(c.name);
      require(c.dissolved >= 0 && std::isfinite(c.dissolved), "invalid analytical total for " + c.name);
      total[i] = c.dissolved;
    }
    const auto make = [&](const auto& term, double logk, int charge) {
      check_name(term.name);
      require(term.formula.size() == n - 1 && std::isfinite(logk), "invalid formula or log constant for " + term.name);
      Vector v(n);
      bool any = false;
      long double z = term.protons;
      for (std::size_t i = 0; i < n - 1; ++i) {
        require(term.formula[i] >= 0, "negative component coefficient");
        v[i] = term.formula[i];
        any = any || v[i] != 0;
        z += static_cast<long double>(v[i]) * p.components[i].charge;
      }
      require(any && z == charge, "empty or charge-inconsistent reaction for " + term.name);
      v.back() = charge;
      return Row{term.name, std::move(v), finite(ln10 * logk)};
    };
    for (const auto& m : p.minerals) {
      require(m.initial >= 0 && std::isfinite(m.initial) && (m.equilibrate || !m.initial), "invalid initial phase amount");
      solids.push_back(make(m, m.log_k, 0));
      for (std::size_t i = 0; i < n - 1; ++i)
        total[i] = finite(total[i] + m.initial * m.formula[i]);
    }
    for (std::size_t i = 0; i < n - 1; ++i) {
      Vector v(n);
      v[i] = 1;
      v.back() = p.components[i].charge;
      solutes.push_back({p.components[i].name, std::move(v), 0});
    }
    for (const auto& c : p.complexes)
      solutes.push_back(make(c, c.log_beta, c.charge));
    Vector h(n);
    h.back() = 1;
    solutes.push_back({"H+", h, 0});
    h.back() = -1;
    solutes.push_back({"OH-", h, -ln10 * p.pkw});
    for (auto* rows : {&solutes, &solids})
      for (auto& row : *rows)
        for (std::size_t i = 0; i < n - 1; ++i)
          if (!total[i] && row.v[i]) row.possible = false;
    for (std::size_t i = 0; i < solids.size(); ++i) {
      if (!p.minerals[i].equilibrate || !solids[i].possible) continue;
      for (std::size_t j = 0; j < i; ++j)
        if (p.minerals[j].equilibrate) {
          const auto& a = p.minerals[i];
          const auto& b = p.minerals[j];
          const int ga = std::accumulate(a.formula.begin(), a.formula.end(), 0, std::gcd<int, int>);
          const int gb = std::accumulate(b.formula.begin(), b.formula.end(), 0, std::gcd<int, int>);
          bool same = a.log_k / ga == b.log_k / gb;
          for (std::size_t l = 0; l < n - 1 && same; ++l)
            same = a.formula[l] / ga == b.formula[l] / gb;
          require(!same, "indistinguishable mineral amounts");
        }
    }
  }
};

inline double logg(const Row& r, double strength, const Settings& opt) {
  return ln10 * log_gamma(r.v.back(), strength, opt.activity);
}
struct State {
  Vector x, m, amount;
  std::vector<std::size_t> active;
  double strength = 0;
  std::size_t steps = 0;
  explicit State(const System& sys) : x(sys.n), m(sys.solutes.size()), amount(sys.solids.size()) {}
};

inline void initialize(const System& sys, const Problem& p, State& s) {
  auto& x = s.x;
  x.back() = -.5 * ln10 * p.pkw;
  for (std::size_t i = 0; i < sys.n - 1; ++i)
    if (sys.total[i]) x[i] = std::log(sys.total[i]) - sys.solutes[i].v.back() * x.back();
  // Lower primary activities so no complex alone requests more than the
  // inventory and the initial mineral inequalities are strictly feasible.
  // All component coefficients are nonnegative, preserving earlier bounds.
  const auto lower = [&](const Row& row, double cap) {
    const auto last = row.v.end() - 1;
    const auto i = static_cast<std::size_t>(std::max_element(row.v.begin(), last) - row.v.begin());
    const auto excess = dot(x, row.v) - cap;
    if (excess > 0) x[i] -= excess / row.v[i];
  };
  for (const auto& a : sys.solutes)
    if (a.possible) {
      double bound = inf;
      for (std::size_t i = 0; i < sys.n - 1; ++i)
        if (a.v[i]) bound = std::min(bound, std::log(sys.total[i]) - std::log(a.v[i]));
      if (bound < inf) lower(a, bound - a.constant);
    }
  for (std::size_t k = 0; k < sys.solids.size(); ++k)
    if (sys.solids[k].possible && p.minerals[k].equilibrate) lower(sys.solids[k], sys.solids[k].constant - .1);
}

// Hessian of sum(exp(ln beta + v*x - ln gamma)) - total*x at fixed I.
// Active mineral rows append equality constraints to the Newton system.
struct Linear {
  Matrix a;
  Vector rhs, scale;
  explicit Linear(std::size_t n) : a(n), rhs(n), scale(n, 1) {}
  Vector solve() {
    for (std::size_t i = 0; i < a.n; ++i) {
      rhs[i] *= scale[i];
      for (std::size_t j = 0; j < a.n; ++j)
        a(i, j) *= scale[i] * scale[j];
    }
    auto answer = calx::linalg::solve(std::move(a), std::move(rhs));
    for (std::size_t i = 0; i < answer.size(); ++i)
      answer[i] = finite(answer[i] * scale[i]);
    return answer;
  }
};

inline Linear equations(const System& sys, State& s, const Settings& opt, double strength, bool response = false) {
  const auto n = sys.n;
  const auto k = n + s.active.size();
  Linear eq(k + (response ? 1 : 0));
  std::vector<long double> gradient(n);
  for (std::size_t i = 0; i < n; ++i)
    gradient[i] = -sys.total[i];
  long double sum = 0;
  for (std::size_t j = 0; j < sys.solutes.size(); ++j) {
    const auto& a = sys.solutes[j];
    if (!a.possible) continue;
    const auto& v = a.v;
    const auto m = finite(std::exp(a.constant + dot(v, s.x) - logg(a, strength, opt)));
    s.m[j] = m;
    sum += .5L * m * v.back() * v.back();
    for (std::size_t i = 0; i < n; ++i)
      if (v[i]) {
        gradient[i] += static_cast<long double>(m) * v[i];
        for (std::size_t l = 0; l < n; ++l)
          eq.a(i, l) += v[i] * m * v[l];
      }
  }
  s.strength = finite(static_cast<double>(sum));
  for (std::size_t i = 0; i < n; ++i) {
    eq.rhs[i] = -static_cast<double>(gradient[i]);
    if (!sys.total[i] && i < n - 1) eq.a(i, i) = 1;
    eq.scale[i] = finite(1 / std::sqrt(eq.a(i, i)));
  }
  for (std::size_t j = 0; j < s.active.size(); ++j) {
    const auto& r = sys.solids[s.active[j]];
    const auto c = n + j;
    double norm = 0;
    for (std::size_t i = 0; i < n; ++i) {
      eq.a(c, i) = eq.a(i, c) = r.v[i];
      norm = std::hypot(norm, r.v[i] * eq.scale[i]);
    }
    eq.scale[c] = 1 / norm;
    eq.rhs[c] = r.constant - dot(r.v, s.x);
  }
  return eq;
}

inline double error(const System& sys, const State& s) {
  std::vector<long double> balance(sys.n);
  long double mass = 0;
  for (std::size_t j = 0; j < s.m.size(); ++j) {
    const auto& v = sys.solutes[j].v;
    for (std::size_t i = 0; i < sys.n; ++i)
      balance[i] += static_cast<long double>(s.m[j]) * v[i];
    mass += static_cast<long double>(s.m[j]) * std::abs(v.back());
  }
  double e = 0;
  for (const auto j : s.active) {
    const auto& row = sys.solids[j];
    e = std::max(e, std::abs(dot(row.v, s.x) - row.constant));
    for (std::size_t i = 0; i < sys.n - 1; ++i)
      balance[i] += static_cast<long double>(s.amount[j]) * row.v[i];
  }
  for (std::size_t i = 0; i < sys.n - 1; ++i)
    if (sys.total[i]) e = std::max(e, static_cast<double>(std::abs(balance[i] - sys.total[i]) / sys.total[i]));
  return std::max(e, finite(static_cast<double>(std::abs(balance.back()) / mass)));
}

inline void fixed_strength(const System& sys, const Problem& p, const Settings& opt, double strength, State& s) {
  const auto n = sys.n;
  for (std::size_t iteration = 0; iteration < opt.max_iterations; ++iteration) {
    ++s.steps;
    auto eq = equations(sys, s, opt, strength);
    auto direction = eq.solve();
    // At a stationary point the multipliers are mineral amounts. A
    // negative multiplier means the phase must leave the active set.
    std::fill(s.amount.begin(), s.amount.end(), 0);
    std::optional<std::size_t> release;
    for (std::size_t j = 0; j < s.active.size(); ++j) {
      const auto amount = direction[n + j];
      s.amount[s.active[j]] = amount;
      if (amount < 0 && (!release || amount < direction[n + *release])) release = j;
    }
    direction.resize(n);
    const auto residual = error(sys, s);
    // Dilute buffering can make pH sensitive even when the background
    // salt already balances to relative tolerance. Also inspect the
    // log-activity correction, stopping at the residual roundoff floor.
    const auto correction = std::abs(*std::max_element(direction.begin(), direction.end(),
                                                       [](double a, double b) { return std::abs(a) < std::abs(b); }));
    if (residual <= opt.tolerance &&
        (correction <= opt.tolerance || residual < 64 * std::numeric_limits<double>::epsilon())) {
      if (release) {
        s.active.erase(s.active.begin() + static_cast<std::ptrdiff_t>(*release));
        continue;
      }
      bool stable = true;
      for (std::size_t j = 0; j < sys.solids.size(); ++j) {
        const auto& a = sys.solids[j];
        if (a.possible && p.minerals[j].equilibrate && dot(a.v, s.x) - a.constant > opt.tolerance) stable = false;
      }
      if (stable) return;
      throw std::runtime_error("speciation: lost phase feasibility");
    }

    // Limit the accepted step to the nearest inactive phase boundary and
    // avoid uncontrolled growth in exponential concentrations.
    double step = 1;
    for (const auto& a : sys.solutes)
      if (a.possible) {
        const auto change = dot(a.v, direction);
        if (change > 4) step = std::min(step, 4 / change);
      }
    std::optional<std::size_t> enter;
    for (std::size_t j = 0; j < sys.solids.size(); ++j) {
      const auto& a = sys.solids[j];
      if (!a.possible || !p.minerals[j].equilibrate || std::find(s.active.begin(), s.active.end(), j) != s.active.end())
        continue;
      const auto rise = dot(a.v, direction), gap = a.constant - dot(a.v, s.x);
      if (rise > 0 && rise * step > gap + opt.tolerance * .1) {
        step = std::max(0., gap / rise);
        enter = j;
      }
    }
    // Armijo test on the Lagrangian at the new multipliers. By the
    // Newton equation its directional derivative is -d^T H d. This
    // avoids subtracting large cancelling mass and phase contributions.
    long double linear = 0;
    Vector change(s.m.size());
    for (std::size_t j = 0; j < s.m.size(); ++j) {
      change[j] = dot(sys.solutes[j].v, direction);
      linear -= static_cast<long double>(s.m[j]) * change[j] * change[j];
    }
    bool accepted = false;
    for (int backtrack = 0; backtrack < 64; ++backtrack) {
      long double remainder = 0;
      for (std::size_t j = 0; j < s.m.size(); ++j)
        if (s.m[j]) {
          const auto v = step * static_cast<long double>(change[j]);
          remainder += s.m[j] * (std::expm1(v) - v);
        }
      if (linear * step * .9999L + remainder <= 0) {
        accepted = true;
        break;
      }
      step *= .5;
      enter.reset();
    }
    if (!accepted) throw std::runtime_error("speciation: no descent step");
    for (std::size_t i = 0; i < n; ++i)
      s.x[i] = finite(s.x[i] + step * direction[i]);
    if (enter) s.active.push_back(*enter);
  }
  throw std::runtime_error("speciation: fixed-strength iteration limit");
}

struct Run {
  System sys;
  State s;
  double trial = 0;
  std::size_t iterations = 0;
  Run(const Problem& p, const Settings& opt) : sys(p, opt), s(sys) {
    initialize(sys, p, s);
    double lo = 0, hi = .5;
    for (; iterations < opt.max_strength_iterations;) {
      ++iterations;
      fixed_strength(sys, p, opt, trial, s);
      if (opt.activity == Model::ideal) return;
      const double diff = s.strength - trial;
      if (std::abs(diff) <= opt.tolerance * s.strength && s.strength <= .5) return;
      if (diff > 0)
        lo = trial;
      else
        hi = trial;
      if (lo >= .5) throw std::domain_error("speciation: outside Davies ionic strength range");
      // Reuse the current activities and phases. Try a fixed-point update
      // inside the bracket and bisect whenever it would leave the bracket.
      trial = (s.strength > lo && s.strength < hi) ? s.strength : std::midpoint(lo, hi);
      if (hi == .5 && diff > 0 && s.strength >= .5) trial = .5;
    }
    throw std::runtime_error("speciation: ionic strength iteration limit");
  }
};

inline double derivative(double z, double strength, Model model) {
  if (model == Model::ideal) return 0;
  const auto t = std::sqrt(strength);
  return -.509 * ln10 * z * z * (.5 / (t * (1 + t) * (1 + t)) - .3);
}
} // namespace detail

inline Equilibrium equilibrate(const Problem& p, Settings opt = {}) {
  const detail::Run run(p, opt);
  const auto& s = run.s;
  const auto& sys = run.sys;
  Equilibrium out;
  out.iterations = s.steps;
  out.strength_iterations = run.iterations;
  out.ph = -s.x.back() / detail::ln10;
  out.strength = s.strength;
  out.inventory.assign(sys.total.begin(), sys.total.end() - 1);
  out.dissolved.resize(sys.n - 1);
  std::vector<long double> sum(sys.n);
  for (std::size_t j = 0; j < s.m.size(); ++j) {
    const auto& a = sys.solutes[j];
    const double loga = a.possible ? (a.constant + detail::dot(a.v, s.x)) / detail::ln10 : -detail::inf;
    out.aqueous.push_back({a.name, static_cast<int>(a.v.back()), s.m[j], loga});
    for (std::size_t i = 0; i < sys.n; ++i)
      sum[i] += static_cast<long double>(s.m[j]) * a.v[i];
  }
  out.charge_residual = static_cast<double>(sum.back());
  for (std::size_t i = 0; i < sys.n - 1; ++i)
    out.dissolved[i] = static_cast<double>(sum[i]);
  for (std::size_t j = 0; j < sys.solids.size(); ++j) {
    const auto& a = sys.solids[j];
    const double si = a.possible ? (detail::dot(a.v, s.x) - a.constant) / detail::ln10 : -detail::inf;
    out.minerals.push_back({a.name, s.amount[j], s.amount[j] - p.minerals[j].initial, si});
    for (std::size_t i = 0; i < sys.n - 1; ++i)
      sum[i] += static_cast<long double>(s.amount[j]) * a.v[i];
  }
  for (std::size_t i = 0; i < sys.n - 1; ++i)
    out.residual.push_back(static_cast<double>(sum[i] - sys.total[i]));
  return out;
}

// Implicit differentiation at constant equilibrium constants. Re-solve
// the active mineral constraints together with the ionic-strength row.
inline Response sensitivity(const Problem& p, std::span<const double> delta, Settings opt = {}) {
  detail::require(delta.size() == p.components.size(), "wrong perturbation length");
  detail::Run run(p, opt);
  auto& s = run.s;
  const auto& sys = run.sys;
  const auto n = sys.n;
  const auto k = n + s.active.size();
  auto eq = detail::equations(sys, s, opt, run.trial, true);
  std::fill(eq.rhs.begin(), eq.rhs.end(), 0);
  for (std::size_t i = 0; i < delta.size(); ++i) {
    detail::require(std::isfinite(delta[i]), "invalid perturbation");
    if (!sys.total[i] && delta[i] != 0) throw std::domain_error("speciation: zero inventory boundary");
    eq.rhs[i] = delta[i];
  }
  for (std::size_t j = 0; j < sys.solids.size(); ++j) {
    const auto& phase = sys.solids[j];
    if (!p.minerals[j].equilibrate || !phase.possible) continue;
    double limit = detail::inf;
    for (std::size_t i = 0; i < n - 1; ++i)
      if (phase.v[i]) limit = std::min(limit, sys.total[i] / phase.v[i]);
    if (s.amount[j] <= opt.tolerance * limit && phase.constant - detail::dot(phase.v, s.x) <= opt.tolerance)
      throw std::domain_error("speciation: sensitivity at a phase boundary");
  }
  eq.a(k, k) = 1;
  for (std::size_t j = 0; j < s.m.size(); ++j) {
    const auto& v = sys.solutes[j].v;
    const auto z = v.back(), g = detail::derivative(z, run.trial, opt.activity);
    for (std::size_t i = 0; i < n; ++i) {
      eq.a(i, k) -= s.m[j] * v[i] * g;
      eq.a(k, i) -= .5 * s.m[j] * z * z * v[i];
    }
    eq.a(k, k) += .5 * s.m[j] * z * z * g;
  }
  const auto d = eq.solve();
  Response out;
  out.ph = -d[n - 1] / detail::ln10;
  out.strength = d[k];
  for (std::size_t j = 0; j < s.m.size(); ++j) {
    const auto& v = sys.solutes[j].v;
    out.aqueous.push_back(
        detail::finite(s.m[j] * (detail::dot(v, d) - detail::derivative(v.back(), run.trial, opt.activity) * d[k])));
  }
  out.minerals.resize(sys.solids.size());
  for (std::size_t i = 0; i < s.active.size(); ++i)
    out.minerals[s.active[i]] = d[n + i];
  return out;
}

// Two end members referenced to the same basis, constants and solvent.
// Carry analytical inventories and any entrained solids across the mix.
inline Problem mix(const Problem& a, const Problem& b, double fraction_b) {
  using detail::require;
  require(fraction_b >= 0 && fraction_b <= 1, "invalid solvent fraction");
  require(a.pkw == b.pkw && a.components.size() == b.components.size() && a.complexes == b.complexes &&
              a.minerals.size() == b.minerals.size(),
          "incompatible chemical systems");
  Problem result = a;
  const auto blend = [&](double x, double y) {
    require(x >= 0 && y >= 0 && std::isfinite(x) && std::isfinite(y), "invalid mixing inventory");
    return std::lerp(x, y, fraction_b);
  };
  for (std::size_t i = 0; i < result.components.size(); ++i) {
    auto& c = result.components[i];
    const auto& d = b.components[i];
    require(c.name == d.name && c.charge == d.charge, "incompatible components");
    c.dissolved = blend(c.dissolved, d.dissolved);
  }
  for (std::size_t i = 0; i < result.minerals.size(); ++i) {
    auto& c = result.minerals[i];
    const auto& d = b.minerals[i];
    require(c.name == d.name && c.formula == d.formula && c.protons == d.protons && c.log_k == d.log_k &&
                c.equilibrate == d.equilibrate,
            "incompatible minerals");
    c.initial = blend(c.initial, d.initial);
  }
  return result;
}

struct Crossing {
  double fraction_b, lower, upper;
  Equilibrium state; // target monitored without precipitation
};

// Locate one zero of the monitored saturation index in a sign bracket.
// Two undersaturated end members may have *two* crossings between them.
inline Crossing saturation_crossing(const Problem& a, const Problem& b, std::size_t phase, double lo, double hi,
                                    Settings opt = {}, double fraction_tolerance = 1e-10) {
  detail::require(lo >= 0 && lo < hi && hi <= 1 && fraction_tolerance > 0 && fraction_tolerance < 1,
                  "invalid saturation bracket or tolerance");
  detail::require(phase < a.minerals.size() && phase < b.minerals.size() && a.minerals[phase].initial == 0 &&
                      b.minerals[phase].initial == 0,
                  "need a target phase without initial stock");
  const auto at = [&](double f) {
    auto p = mix(a, b, f);
    p.minerals[phase].equilibrate = false;
    return equilibrate(p, opt);
  };
  const auto sign = [&](double f) {
    const double si = at(f).minerals[phase].saturation_index;
    if (si == 0) return 0;
    return si > 0 ? 1 : -1;
  };
  const int left = sign(lo), right = sign(hi);
  if (!left) return {lo, lo, lo, at(lo)};
  if (!right) return {hi, hi, hi, at(hi)};
  detail::require(left != right, "saturation crossing requires a sign change");
  while (hi - lo > fraction_tolerance) {
    const double mid = std::midpoint(lo, hi);
    if (mid == lo || mid == hi) throw std::runtime_error("speciation: fraction resolution exhausted");
    const int s = sign(mid);
    if (!s) return {mid, mid, mid, at(mid)};
    if (s == left)
      lo = mid;
    else
      hi = mid;
  }
  const auto mid = std::midpoint(lo, hi);
  return {mid, lo, hi, at(mid)};
}
} // namespace chemistry::solutions::speciation
