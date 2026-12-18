// Molal strong-acid/base titration and implicit equilibrium sensitivities.
// One kg of initial solvent. Each dose is kg of added solvent per initial kg.
#pragma once
#include <chemistry/solutions/aqueous.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace chemistry::solutions {

struct CarbonateReservoir {
  double co2; // fixed neutral CO2* molality, including hydrated carbonic acid
  double pka1, pka2;
};

struct Conditions {
  Model model = Model::ideal;
  std::optional<CarbonateReservoir> reservoir = {};
};

struct BufferResponse {
  Solution solution;
  std::optional<std::array<double,3>> carbonate; // open CO2*, bicarbonate, carbonate
  double fixed_strength_capacity;               // mol/kg per pH
  double acid_capacity, base_capacity;          // directional, self-consistent I
  double dph_dsalt;                             // neutral 1:1 salt, no dilution
  std::vector<std::vector<double>> dph_dpka;    // same ordering as Mixture::acids
  std::optional<double> dph_dlog_co2;           // per log10 of reservoir molality
};

enum class Reagent { acid = -1, base = 1 };
struct Titrant {
  double molality; // positive monovalent strong acid/base equivalents per kg of stock solvent
  Reagent reagent;
};

struct TitrationPoint {
  BufferResponse buffer;
  double dose, dph_ddose, dstrength_ddose;
  std::optional<double> dynamic_capacity; // signed d(added base molality in mixture)/dpH
};

namespace titration_detail {
constexpr double ln10 = std::numbers::ln10;
constexpr double tolerance = 64 * std::numeric_limits<double>::epsilon();

inline void validate_conditions(const Conditions& c) {
  if (c.model != Model::ideal && c.model != Model::davies)
    throw std::invalid_argument("unknown activity model");
  if (c.reservoir) {
    auto [co2,k1,k2] = *c.reservoir;
    if (!(co2 > 0 && co2 <= 100 && std::abs(k1) <= 100 && std::abs(k2) <= 100))
      throw std::invalid_argument("invalid carbonate reservoir");
  }
}

inline std::array<double,3> open_species(const CarbonateReservoir& gas, double ph, double strength, Model model) {
  const double first = std::log10(gas.co2) + ph - gas.pka1;
  const double second = first + ph - gas.pka2;
  return {gas.co2, std::pow(10.,first - log_gamma(-1,strength,model)),
          std::pow(10.,second - log_gamma(-2,strength,model))};
}

// The fixed CO2* amount changes the charge balance but introduces no carbon
// conservation equation. All closed families use the existing normalized law.
inline Solution open_neutral(const Mixture& mix, const Conditions& c, double strength) {
  auto at = [&](double ph) {
    auto s = detail::evaluate(mix,ph,strength,c.model);
    const auto gas = open_species(*c.reservoir,ph,strength,c.model);
    s.charge_residual -= gas[1] + 2*gas[2];
    s.strength += .5*gas[1] + 2*gas[2];
    if (!std::isfinite(s.charge_residual) || !std::isfinite(s.strength))
      throw std::overflow_error("carbonate balance overflow");
    return s;
  };
  double lo = -30, hi = 50;
  if (at(lo).charge_residual < 0 || at(hi).charge_residual > 0)
    throw std::domain_error("reservoir pH outside search interval");
  for (int it = 0; it < 85; ++it) {
    const double mid = std::midpoint(lo,hi);
    if (mid == lo || mid == hi) break;
    if (at(mid).charge_residual > 0) lo = mid;
    else hi = mid;
  }
  return at(std::midpoint(lo,hi));
}

inline Solution equilibrium(const Mixture& mix, const Conditions& c) {
  if (!c.reservoir) return speciate(mix,c.model);
  detail::validate(mix);
  if (c.model == Model::ideal) return open_neutral(mix,c,0);
  double lo = 0, hi = .5;
  if (open_neutral(mix,c,hi).strength > hi)
    throw std::domain_error("open mixture exceeds Davies ionic strength limit");
  for (int it = 0; it < 110; ++it) {
    const double mid = std::midpoint(lo,hi);
    if (mid == lo || mid == hi) break;
    if (open_neutral(mix,c,mid).strength > mid) lo = mid;
    else hi = mid;
  }
  return open_neutral(mix,c,std::midpoint(lo,hi));
}

struct Moments {
  // For a closed family these are its total times Var(z), Cov(z,z²),
  // Var(z²). Water and the fixed-neutral reservoir use raw moments.
  double second = 0, third = 0, fourth = 0;
  void add(double amount, double z, double z2) {
    second += amount*z*z;
    third += amount*z*z2;
    fourth += amount*z2*z2;
  }
};

struct Change { double charge = 0, strength = 0; };

struct Jacobian {
  // Negative partial derivatives of (net charge, calculated I - input I)
  // with respect to (pH, input I), at the converged equilibrium.
  double a, b, c, d, determinant;
  double ph(Change change) const {
    return (d*change.charge-b*change.strength)/determinant;
  }
  double strength(Change change) const {
    return (a*change.strength-c*change.charge)/determinant;
  }
};

inline Jacobian jacobian(Moments moments, double strength, Model model) {
  double slope = 0;
  if (model == Model::davies) {
    const double u = std::sqrt(strength);
    slope = -.509*(.5/(u*(1+u)*(1+u))-.3);
  }
  const double a = ln10*moments.second, b = ln10*slope*moments.third;
  const double c = .5*ln10*moments.third, d = 1+.5*ln10*slope*moments.fourth;
  const double det = a*d-b*c;
  if (!(std::isfinite(det) && det > tolerance*(std::abs(a*d)+std::abs(b*c)) &&
        d-.5*std::abs(b) > tolerance*(std::abs(d)+std::abs(b))))
    throw std::domain_error("singular or nonmonotone buffer response");
  return {a,b,c,d,det};
}

struct Analysis {
  BufferResponse response;
  Jacobian matrix;
  Change closed; // amount subject to dilution, excluding water and reservoir
};

inline Analysis analyze(const Mixture& mix, const Conditions& conditions) {
  validate_conditions(conditions);
  BufferResponse result{};
  result.solution = equilibrium(mix,conditions);
  const auto& s = result.solution;
  Moments moments;
  moments.add(s.hydrogen,1,1);
  moments.add(s.hydroxide,-1,1);
  if (conditions.reservoir) {
    result.carbonate = open_species(*conditions.reservoir,s.ph,s.strength,conditions.model);
    moments.add((*result.carbonate)[1],-1,1);
    moments.add((*result.carbonate)[2],-2,4);
  }
  long double charge = 0, strength = 0;
  for (const auto& [m,z] : mix.spectators) {
    charge += m*z;
    strength += .5*m*z*z;
  }
  std::vector<std::vector<Change>> partials;
  for (std::size_t i = 0; i < mix.acids.size(); ++i) {
    const auto& family = mix.acids[i];
    const auto& amounts = s.populations[i];
    auto& derivatives = partials.emplace_back(family.pka.size());
    if (!family.total) continue;
    // Covariances as pair sums. This retains derivatives when a dominant
    // population rounds to the entire inventory. The pKa at index k
    // changes the relative log weight of j and l only if l <= k < j.
    for (std::size_t j = 0; j < amounts.size(); ++j) {
      const int z = family.charge - static_cast<int>(j);
      charge += amounts[j]*z;
      strength += .5*amounts[j]*z*z;
      for (std::size_t l = 0; l < j; ++l) {
        const int other = family.charge - static_cast<int>(l);
        const double dz = z-other, dz2 = z*z-other*other;
        const double weight = (amounts[l]/family.total)*amounts[j];
        moments.add(weight,dz,dz2);
        for (std::size_t k = l; k < j; ++k) {
          derivatives[k].charge -= ln10*weight*dz;
          derivatives[k].strength -= .5*ln10*weight*dz2;
        }
      }
    }
  }
  const auto matrix = jacobian(moments,s.strength,conditions.model);
  result.fixed_strength_capacity = matrix.a;
  result.acid_capacity = matrix.determinant/(matrix.d+.5*matrix.b);
  result.base_capacity = matrix.determinant/(matrix.d-.5*matrix.b);
  result.dph_dsalt = matrix.ph({0,1});
  for (const auto& family : partials) {
    auto& v = result.dph_dpka.emplace_back();
    for (auto change : family) v.push_back(matrix.ph(change));
  }
  if (result.carbonate) {
    const auto [neutral,hco3,co3] = *result.carbonate;
    result.dph_dlog_co2 = matrix.ph({-ln10*(hco3+2*co3),.5*ln10*(hco3+4*co3)});
  }
  return {std::move(result),matrix,{static_cast<double>(charge),static_cast<double>(strength)}};
}
} // namespace titration_detail

inline BufferResponse buffer_response(const Mixture& mix, Conditions conditions = {}) {
  return titration_detail::analyze(mix,conditions).response;
}

inline TitrationPoint titrate(const Mixture& initial, Titrant stock, double dose, Conditions conditions = {}) {
  using namespace titration_detail;
  detail::validate(initial);
  if (!(dose >= 0 && std::isfinite(dose) && stock.molality > 0 && std::isfinite(stock.molality)) ||
      (stock.reagent != Reagent::acid && stock.reagent != Reagent::base))
    throw std::invalid_argument("invalid titrant or solvent dose");
  const double dilution = 1/(1+dose);
  const int z = static_cast<int>(stock.reagent);
  Mixture mixture = initial;
  for (auto& a : mixture.acids) a.total *= dilution;
  for (auto& ion : mixture.spectators) ion.amount *= dilution;
  mixture.spectators.push_back({stock.molality*(dose*dilution),z});
  auto [response,j,closed] = analyze(mixture,conditions);
  // Direct dose derivative before the pH and ionic strength adjust.
  const Change source{z*stock.molality-closed.charge,.5*stock.molality-closed.strength};
  const double slope = dilution*j.ph(source), strength = dilution*j.strength(source);
  if (!(std::isfinite(slope) && std::isfinite(strength)))
    throw std::overflow_error("nonfinite titration sensitivity");
  std::optional<double> capacity;
  const double uncertainty = tolerance*((std::abs(closed.charge)+stock.molality)*std::abs(j.d)
                            +(closed.strength+.5*stock.molality)*std::abs(j.b));
  if (std::abs(j.d*source.charge-j.b*source.strength) > uncertainty && slope != 0) {
    const double value = z*stock.molality*dilution*dilution/slope;
    if (std::isfinite(value)) capacity = value;
  }
  return {std::move(response),dose,slope,strength,capacity};
}

// Supply a bracket for one continuous crossing, including either endpoint.
// A safeguarded Newton update uses the full dilution and activity derivative.
inline TitrationPoint endpoint(const Mixture& initial, Titrant stock, double target,
                               double low, double high, Conditions conditions = {}) {
  if (!(std::isfinite(target) && low >= 0 && high > low && std::isfinite(high)))
    throw std::invalid_argument("expected finite pH and increasing nonnegative dose bracket");
  auto at = [&](double x) { return titrate(initial,stock,x,conditions); };
  auto residual = [&](const TitrationPoint& p) { return p.buffer.solution.ph-target; };
  auto resolved = [&](const TitrationPoint& p) {
    const double scale = 1+std::abs(target)+std::abs(p.dph_ddose*p.dose);
    return std::abs(residual(p)) <= std::min(1e-9,8*std::numeric_limits<double>::epsilon()*scale);
  };
  auto lo = at(low), hi = at(high);
  if (resolved(lo)) return lo;
  if (resolved(hi)) return hi;
  if (std::signbit(residual(lo)) == std::signbit(residual(hi)))
    throw std::domain_error("target pH is not bracketed");
  for (int iteration = 0; iteration < 128; ++iteration) {
    const auto& best = std::abs(residual(lo)) < std::abs(residual(hi)) ? lo : hi;
    double x = std::midpoint(lo.dose,hi.dose);
    if (best.dph_ddose != 0) {
      const double trial = best.dose - residual(best)/best.dph_ddose;
      if (trial > lo.dose && trial < hi.dose && iteration % 4 != 3) x = trial;
    }
    if (!(x > lo.dose && x < hi.dose)) break;
    auto point = at(x);
    if (resolved(point)) return point;
    if (std::signbit(residual(point)) == std::signbit(residual(lo))) lo = std::move(point);
    else hi = std::move(point);
  }
  throw std::runtime_error("unresolved dose at the target pH");
}

} // namespace chemistry::solutions
