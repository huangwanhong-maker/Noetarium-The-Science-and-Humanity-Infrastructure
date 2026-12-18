// Peng–Robinson (1976) with classical mixing and two-phase isothermal flash.
// SI units, molar basis. See README.md for stability and phase-label limits.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/solvers/roots.hpp>
#include <physis/units/constants.hpp>

namespace chemistry::phases {
inline constexpr double gas_constant = physis::units::si::avogadro * physis::units::si::boltzmann;

struct Component {
  double critical_temperature;  // K
  double critical_pressure;     // Pa
  double acentric_factor;
};

enum class Branch { stable, liquid, vapor };

struct State {
  double z, molar_volume;             // compressibility, m³/mol
  double residual_gibbs, residual_enthalpy, residual_entropy;
  double phase_indicator;
  std::size_t roots;                  // distinct mechanically stable branches
  std::vector<double> log_phi;        // ln fugacity coefficient
  std::vector<double> fugacity;       // Pa
};

struct Flash {
  double vapor_fraction;
  std::vector<double> liquid, vapor;  // normalized compositions, empty for an absent phase
  double gibbs_change;                // final minus homogeneous G, J/mol of feed
  double min_tpd;                     // lowest trial tangent-plane distance divided by RT
  double max_log_fugacity_error;
  std::size_t iterations;
};

namespace detail {
inline void normalize(std::vector<double>& x) {
  double total = 0;
  for (double v : x) {
    if (!(v >= 0 && std::isfinite(v))) throw std::invalid_argument("phases: invalid mole amount");
    total += v;
  }
  if (!(total > 0 && std::isfinite(total))) throw std::invalid_argument("phases: invalid total moles");
  for (auto& v : x) {
    if (v > 0 && v / total == 0) throw std::range_error("phases: unresolved mole fraction");
    v /= total;
  }
}

// Solve the cubic in u = Z − B, where 0 < u < 1 for A,B > 0. Its stationary
// points isolate the branches. Keep only positive-slope crossings, equivalent
// to negative (∂p/∂V)_T. This avoids subtracting nearby roots in a cubic formula.
inline std::vector<double> volumes(double a, double b) {
  const auto polynomial = [&](double u) { return (u - 1) * (u*u + 4*b*u + 2*b*b) + a*u; };
  const double c = 4*b - 1, d = a - 4*b + 2*b*b;
  const double disc = c*c - 3*d;
  std::vector<double> cuts{0};
  if (disc > 0) {
    const double q = -c - std::copysign(std::sqrt(disc), c);
    for (double x : {q / 3, d / q}) if (x > 0 && x < 1) cuts.push_back(x);
  }
  cuts.push_back(1);
  std::sort(cuts.begin(), cuts.end());
  std::vector<double> values;
  for (std::size_t i = 1; i < cuts.size(); ++i) {
    const auto lo = cuts[i-1], hi = cuts[i];
    if (!(polynomial(lo) < 0 && polynomial(hi) > 0)) continue;
    const auto root = calx::solvers::brent(polynomial, lo, hi, 0);
    if (!root.converged || !(root.x > 0)) throw std::runtime_error("phases: unresolved cubic root");
    values.push_back(root.x);
  }
  if (values.empty()) throw std::runtime_error("phases: no resolved stable volume root");
  return values;
}

inline double logarithm_factor(double u, double b) {
  constexpr double r = std::numbers::sqrt2;
  return std::log1p(2*r*b / (u + (2-r)*b)) / (2*r*b);
}
}  // namespace detail

// Vapor fraction for fixed positive equilibrium ratios K_i = y_i/x_i.
// Endpoint values mean that no interior split is possible for these ratios.
inline double rachford_rice(std::span<const double> feed, std::span<const double> ratios) {
  if (feed.size() != ratios.size()) throw std::invalid_argument("flash: unmatched K values");
  std::vector<double> z(feed.begin(), feed.end());
  detail::normalize(z);
  bool distinct = false;
  for (std::size_t i = 0; i < z.size(); ++i) {
    const auto k = ratios[i];
    if (!(k > 0 && std::isfinite(k) && std::isfinite(1 / k))) throw std::invalid_argument("flash: invalid K value");
    distinct |= z[i] > 0 && k != 1;
  }
  if (!distinct) throw std::domain_error("flash: K values do not determine the phase fraction");
  const auto residual = [&](double beta) {
    double sum = 0;
    for (std::size_t i = 0; i < z.size(); ++i)
      sum += z[i] * (ratios[i] - 1) / ((1 - beta) + beta * ratios[i]);
    return sum;
  };
  if (residual(0) <= 0) return 0;
  if (residual(1) >= 0) return 1;
  const auto solve = calx::solvers::brent(residual, 0, 1);
  if (!solve.converged) throw std::runtime_error("flash: unresolved vapor fraction");
  return solve.x;
}

class PengRobinson {
 public:
  explicit PengRobinson(std::vector<Component> components, std::vector<std::vector<double>> interaction = {})
      : components_(std::move(components)), kij_(std::move(interaction)) {
    const auto n = components_.size();
    if (n == 0) throw std::invalid_argument("PengRobinson: no components");
    if (kij_.empty()) kij_.assign(n, std::vector<double>(n));
    if (kij_.size() != n) throw std::invalid_argument("PengRobinson: wrong interaction matrix size");
    for (std::size_t i = 0; i < n; ++i) {
      const auto [t, p, omega] = components_[i];
      if (!(t > 0 && p > 0 && std::isfinite(t) && std::isfinite(p) && std::isfinite(omega)))
        throw std::invalid_argument("PengRobinson: invalid critical properties");
      if (kij_[i].size() != n || kij_[i][i] != 0) throw std::invalid_argument("PengRobinson: invalid interaction row");
      for (std::size_t j = 0; j < i; ++j)
        if (!(kij_[i][j] == kij_[j][i] && std::isfinite(kij_[i][j]) && kij_[i][j] < 1))
          throw std::invalid_argument("PengRobinson: expected symmetric interactions below unity");
    }
  }

  State state(double temperature, double pressure, std::span<const double> amounts, Branch branch = Branch::stable) const {
    std::vector<double> x(amounts.begin(), amounts.end());
    detail::normalize(x);
    return evaluate(parameters(temperature, pressure), x, branch);
  }

  Flash flash(double temperature, double pressure, std::span<const double> feed) const;

  // A pure-fluid saturation point is defined by equal liquid and vapor
  // fugacities. Supply a pressure bracket inside the two-root interval.
  double saturation_pressure(double temperature, double lower, double upper) const {
    if (!(components_.size() == 1 && temperature > 0 && temperature < components_[0].critical_temperature &&
          lower > 0 && upper > lower && std::isfinite(upper)))
      throw std::invalid_argument("saturation_pressure: expected a subcritical pure fluid and pressure bracket");
    const auto difference = [&](double p) {
      const auto params = parameters(temperature, p);
      const auto l = evaluate(params, {1.}, Branch::liquid);
      if (l.roots != 2) throw std::domain_error("saturation_pressure: bracket extends beyond coexistence branches");
      return l.log_phi[0] - evaluate(params, {1.}, Branch::vapor).log_phi[0];
    };
    const auto result = calx::solvers::brent(difference, lower, upper, 0);
    if (!result.converged) throw std::runtime_error("saturation_pressure: fugacities did not converge");
    return result.x;
  }

 private:
  std::vector<Component> components_;
  std::vector<std::vector<double>> kij_;

  struct Parameters {
    double rt, p;
    std::vector<double> root_a, b, slope;
  };

  Parameters parameters(double t, double p) const {
    if (!(t > 0 && p > 0 && std::isfinite(t * gas_constant) && std::isfinite(p)))
      throw std::invalid_argument("PengRobinson: expected positive finite temperature and pressure");
    Parameters out{gas_constant * t, p, {}, {}, {}};
    for (const auto& [tc, pc, w] : components_) {
      const double k = .37464 + 1.54226*w - .26992*w*w;
      const double r = std::sqrt(t/tc), alpha = 1 + k*(1-r);
      if (!(alpha > 0)) throw std::domain_error("PengRobinson: outside the positive alpha branch");
      out.root_a.push_back(std::sqrt(.4572355289213822 * (p/pc)) * (tc/t) * alpha);
      out.b.push_back(.07779607390388846 * (p/pc) * (tc/t));
      out.slope.push_back(-k*r/alpha);  // T d ln(a_i α_i)/dT
    }
    return out;
  }

  State evaluate(const Parameters& q, const std::vector<double>& x, Branch branch) const {
    const auto n = components_.size();
    if (x.size() != n) throw std::invalid_argument("PengRobinson: expected one amount per component");
    double a = 0, b = 0, da = 0;
    std::vector<double> cross(n);
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j)
        cross[i] += x[j] * q.root_a[i] * q.root_a[j] * (1 - kij_[i][j]);
      a += x[i] * cross[i];
      b += x[i] * q.b[i];
      da += x[i] * cross[i] * q.slope[i];
    }
    if (!(a > 0 && b > 0 && std::isfinite(a) && std::isfinite(b*b) && b*b > 0 && std::isfinite(da)))
      throw std::range_error("PengRobinson: unresolved reduced parameters");
    const auto roots = detail::volumes(a, b);
    const auto g = [&](double u) { return (u-1) + b - std::log(u) - a * detail::logarithm_factor(u, b); };
    double u = roots.front();
    if (branch == Branch::vapor || (branch == Branch::stable && g(roots.back()) < g(u))) u = roots.back();
    const double z = u + b, l = detail::logarithm_factor(u, b);
    const double h = (u-1) + b + (da-a)*l;
    // Venkatarathnam–Oellrich phase indicator, with volume in RT/p units.
    const double d = u*u + 4*b*u + 2*b*b, derivative = 2*u + 4*b;
    const double pv = -1/(u*u) + a*derivative/(d*d);
    const double pvv = 2/(u*u*u) + 2*a*(d-derivative*derivative)/(d*d*d);
    const double pt = 1/u - da/d, pvt = -1/(u*u) + da*derivative/(d*d);
    const double indicator = z * (pvt/pt - pvv/pv);
    State s{z, z*q.rt/q.p, q.rt*g(u), q.rt*h, gas_constant*(std::log(u)+da*l), indicator, roots.size(), {}, {}};
    if (!(pv < 0 && std::isfinite(indicator) && std::isfinite(s.molar_volume) && std::isfinite(s.residual_gibbs)
          && std::isfinite(s.residual_enthalpy) && std::isfinite(s.residual_entropy)))
      throw std::domain_error("PengRobinson: degenerate fluid state");
    for (std::size_t i = 0; i < n; ++i) {
      const double ratio = q.b[i]/b;
      const double ln_phi = ratio * ((u-1)+b) - std::log(u) - (2*cross[i] - a*ratio)*l;
      const double f = x[i] == 0 ? 0 : std::exp(std::log(x[i]) + std::log(q.p) + ln_phi);
      if (!(std::isfinite(ln_phi) && std::isfinite(f))) throw std::range_error("PengRobinson: nonfinite fugacity");
      s.log_phi.push_back(ln_phi);
      s.fugacity.push_back(f);
    }
    return s;
  }
};

inline Flash PengRobinson::flash(double temperature, double pressure, std::span<const double> feed) const {
  const auto q = parameters(temperature, pressure);
  std::vector<double> z(feed.begin(), feed.end());
  detail::normalize(z);
  const auto base = evaluate(q, z, Branch::stable);
  const auto n = z.size();
  if (base.roots > 1) {
    const auto l = evaluate(q, z, Branch::liquid), v = evaluate(q, z, Branch::vapor);
    double diff = 0;
    for (std::size_t i = 0; i < n; ++i) if (z[i] > 0) diff = std::max(diff, std::abs(l.log_phi[i] - v.log_phi[i]));
    if (diff < 1e-11) throw std::domain_error("flash: fraction indeterminate at equal-composition coexistence");
  }
  std::vector<double> d(n), wilson(n);
  for (std::size_t i = 0; i < n; ++i) if (z[i] > 0) {
    d[i] = std::log(z[i]) + base.log_phi[i];
    const auto [tc, pc, w] = components_[i];
    wilson[i] = std::log(pc / pressure) + 5.373 * (1+w) * (1-tc/temperature);
    if (!(std::abs(wilson[i]) < 700)) throw std::range_error("flash: unresolved initial K values");
  }

  // Michelsen stability search using normalized successive substitutions.
  // Track actual tangent-plane distances even before a trial reaches a
  // stationary point. A negative value certifies a lower-energy perturbation.
  double minimum = 0;
  std::vector<double> seed(n);
  const auto tpd = [&](const std::vector<double>& composition, const State& state) {
    double distance = 0;
    for (std::size_t i = 0; i < n; ++i) if (composition[i] > 0)
      distance += composition[i] * (std::log(composition[i]) + state.log_phi[i] - d[i]);
    return distance;
  };
  bool unfinished = false;
  const auto search = [&](std::vector<double> trial) {
    detail::normalize(trial);
    for (int step = 0; step < 200; ++step) {
      const auto current = evaluate(q, trial, Branch::stable);
      const double distance = tpd(trial, current);
      if (distance < minimum) {
        minimum = distance;
        const double sign = current.z > base.z ? 1 : -1;
        for (std::size_t i = 0; i < n; ++i) if (z[i] > 0)
          seed[i] = sign * (base.log_phi[i] - current.log_phi[i]);
      }
      double peak = -std::numeric_limits<double>::infinity();
      for (std::size_t i = 0; i < n; ++i) if (z[i] > 0) peak = std::max(peak, d[i] - current.log_phi[i]);
      std::vector<double> next(n);
      for (std::size_t i = 0; i < n; ++i) if (z[i] > 0) next[i] = std::exp(d[i] - current.log_phi[i] - peak);
      detail::normalize(next);
      double change = 0;
      for (std::size_t i = 0; i < n; ++i) change = std::max(change, std::abs(next[i] - trial[i]));
      if (change < 1e-11) return;
      trial.swap(next);
    }
    unfinished = true;
  };
  for (const double sign : {-1., 1.}) {
    std::vector<double> start(n);
    for (std::size_t i = 0; i < n; ++i) start[i] = z[i] * std::exp(sign * wilson[i]);
    search(std::move(start));
  }
  for (std::size_t i = 0; i < n; ++i) if (z[i] > 0) {
    auto start = z;
    start[i] += 9;
    search(std::move(start));
  }
  if (minimum >= -1e-10) {
    if (unfinished) throw std::runtime_error("flash: stability iteration inconclusive");
    if (base.phase_indicator > 1) return {0, z, {}, 0, minimum, 0, 0};
    return {1, {}, z, 0, minimum, 0, 0};
  }

  // Split by material balance, then impose equality of component fugacities.
  // Endpoint iterates use normalized trial phases until an interior split is
  // found. Accept only a distinct, balanced, Gibbs-lowering phase pair.
  for (auto log_k : {seed, wilson}) {
    std::vector<double> x(n), y(n), k(n);
    for (std::size_t step = 1; step <= 300; ++step) {
      bool distinct = false;
      for (std::size_t i = 0; i < n; ++i) {
        k[i] = std::exp(log_k[i]);
        distinct |= z[i] > 0 && k[i] != 1;
      }
      if (!distinct) break;
      const double beta = rachford_rice(z, k);
      for (std::size_t i = 0; i < n; ++i) {
        x[i] = z[i] / ((1-beta) + beta*k[i]);
        y[i] = x[i]*k[i];
      }
      detail::normalize(x);
      detail::normalize(y);
      const auto liquid = evaluate(q, x, Branch::liquid), vapor = evaluate(q, y, Branch::vapor);
      double error = 0, balance = 0;
      for (std::size_t i = 0; i < n; ++i) if (z[i] > 0) {
        if (!(x[i] > 0 && y[i] > 0)) throw std::range_error("flash: unresolved phase abundance");
        const double update = liquid.log_phi[i] - vapor.log_phi[i];
        error = std::max(error, std::abs(update + std::log(x[i]) - std::log(y[i])));
        balance = std::max(balance, std::abs(std::lerp(x[i], y[i], beta) - z[i]));
        log_k[i] = update;
      }
      if (error < 1e-10 && balance < 1e-11 && beta > 0 && beta < 1 && vapor.z > liquid.z) {
        const double delta = std::lerp(tpd(x, liquid), tpd(y, vapor), beta);
        if (delta < 0) return {beta, x, y, q.rt*delta, minimum, error, step};
      }
    }
  }
  throw std::runtime_error("flash: unstable feed but no resolved vapor-liquid split");
}

// Critical parameters from the thermo/chemicals methane and ethane data.
inline PengRobinson methane_ethane() {
  return PengRobinson({{190.564, 4599200, .01142}, {305.322, 4872200, .0995}});
}

}  // namespace chemistry::phases
